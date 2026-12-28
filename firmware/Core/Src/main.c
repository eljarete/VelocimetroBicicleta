#include "main.h"
#include "ble_service.h"
#include "cmd_parser.h"
#include "env_sensor.h"
#include "speedometer.h"
#include "wheel_sensor.h"
#include <stdio.h>
#include <string.h>

UART_HandleTypeDef huart1;

static char s_rx_accum[CMD_LINE_MAX_LEN];
static volatile uint16_t s_rx_len = 0U;
static char s_rx_ready_line[CMD_LINE_MAX_LEN];
static volatile bool s_rx_line_ready = false;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static const char *pulse_source_name(wheel_pulse_source_t src);
static bool take_uart_cmd_line(char *out, size_t out_size);
static void handle_command(const char *cmd_line,
                           bool from_ble,
                           uint32_t now,
                           float temp_c,
                           bool temp_valid,
                           uint32_t *sim_period_ms,
                           uint32_t *sim_last_tick);

/* Redirección de printf() al Virtual COM Port del ST-LINK (USART1) */
int __io_putchar(int ch)
{
    uint8_t byte = (uint8_t)ch;
    HAL_UART_Transmit(&huart1, &byte, 1U, HAL_MAX_DELAY);
    return ch;
}

/* Callback HAL invocado desde EXTI15_10_IRQHandler */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    wheel_sensor_on_exti(GPIO_Pin);
}

/* Recepción RXNE directa sin usar huart1.Lock (evita colisión con printf bloqueante) */
void app_uart_rx_irq_handler(void)
{
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE))
    {
        __HAL_UART_CLEAR_OREFLAG(&huart1);
    }
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_FE))
    {
        __HAL_UART_CLEAR_FEFLAG(&huart1);
    }
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_NE))
    {
        __HAL_UART_CLEAR_NEFLAG(&huart1);
    }

    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE))
    {
        uint8_t ch = (uint8_t)(DEBUG_UART_INSTANCE->RDR & 0xFFU);

        if ((ch == '\r') || (ch == '\n'))
        {
            if ((s_rx_len > 0U) && !s_rx_line_ready)
            {
                s_rx_accum[s_rx_len] = '\0';
                memcpy(s_rx_ready_line, s_rx_accum, (size_t)s_rx_len + 1U);
                s_rx_line_ready = true;
            }
            s_rx_len = 0U;
        }
        else if (!s_rx_line_ready && (s_rx_len < (CMD_LINE_MAX_LEN - 1U)))
        {
            if ((ch >= 0x20U) && (ch <= 0x7EU))
            {
                s_rx_accum[s_rx_len++] = (char)ch;
            }
        }
    }
}

static bool take_uart_cmd_line(char *out, size_t out_size)
{
    bool got = false;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (s_rx_line_ready)
    {
        size_t len = strlen(s_rx_ready_line);
        if (len >= out_size)
        {
            len = out_size - 1U;
        }
        memcpy(out, s_rx_ready_line, len);
        out[len] = '\0';
        s_rx_line_ready = false;
        got = true;
    }

    if (primask == 0U)
    {
        __enable_irq();
    }
    return got;
}

static void handle_command(const char *cmd_line,
                           bool from_ble,
                           uint32_t now,
                           float temp_c,
                           bool temp_valid,
                           uint32_t *sim_period_ms,
                           uint32_t *sim_last_tick)
{
    char reply[128];
    cmd_action_t action;

    if (from_ble)
    {
        printf("[BLE RX] %s\r\n", cmd_line);
    }

    cmd_parser_process(cmd_line, now, temp_c, temp_valid, reply, sizeof(reply), &action);

    if (action.reset_wheel_sensor)
    {
        wheel_sensor_reset();
    }

    if (action.set_sim_rps && (sim_period_ms != NULL) && (sim_last_tick != NULL))
    {
        if (action.sim_rps > 0.0f)
        {
            *sim_period_ms = (uint32_t)((1000.0f / action.sim_rps) + 0.5f);
            *sim_last_tick = now;
        }
        else
        {
            *sim_period_ms = 0U;
        }
    }

    if (reply[0] != '\0')
    {
        printf("%s", reply);
        if (from_ble && ble_service_is_notify_enabled())
        {
            ble_service_send(reply, strlen(reply));
        }
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART1_UART_Init();

    bool env_ok = env_sensor_init();
    wheel_sensor_init();
    speedometer_init();
    /* Mantener enlace local activo para pruebas simultáneas por Serial Monitor */
    speedometer_set_connected(true);

    bool ble_ok = ble_service_init();
    ble_info_t ble_info;
    ble_service_get_info(&ble_info);

    env_reading_t last_env = {0};
    bool last_temp_valid = false;
    if (env_ok && env_sensor_read(&last_env))
    {
        last_temp_valid = true;
    }

    printf("\r\n==============================================\r\n");
    printf("  Velocimetro Bicicleta — STM32 B-L475E-IOT01A1\r\n");
    printf("  Fase 5: Velocimetro BLE NUS + Calibracion | SYSCLK = %lu MHz\r\n",
           HAL_RCC_GetSysClockFreq() / 1000000UL);
    if (env_ok)
    {
        printf("  HTS221 (I2C2): OK | WHO_AM_I=0x%02X\r\n", env_sensor_get_id());
    }
    else
    {
        printf("  HTS221 (I2C2): ERROR\r\n");
    }
    if (ble_ok)
    {
        printf("  SPBTLE-RF: OK | FW=0x%04X | MAC=%02X:%02X:%02X:%02X:%02X:%02X\r\n",
               ble_info.fw_build,
               ble_info.bdaddr[5], ble_info.bdaddr[4], ble_info.bdaddr[3],
               ble_info.bdaddr[2], ble_info.bdaddr[1], ble_info.bdaddr[0]);
        printf("  BLE Name : %s (Nordic UART Service)\r\n", BLE_DEVICE_NAME);
    }
    else
    {
        printf("  SPBTLE-RF: ERROR (verifica SPI3/PA8/PD13/PE6)\r\n");
    }
    printf("  KY-003 (Hall) -> D2 (PD14, EXTI14)\r\n");
    printf("  Simulador     -> Boton USER (PC13, EXTI13) | SIM <rps>\r\n");
    printf("  Comandos      -> START [cm] | STOP | DIAM <cm> | SIM <rps> | STATUS | HELP\r\n");
    printf("==============================================\r\n");

    uint32_t last_report = HAL_GetTick();
    uint32_t led1_off_tick = 0U;
    bool led1_active = false;
    uint32_t sim_period_ms = 0U;
    uint32_t sim_last_tick = 0U;

    while (1)
    {
        uint32_t now = HAL_GetTick();

        ble_service_poll();

        bool ble_now_connected = false;
        if (ble_service_take_conn_change(&ble_now_connected))
        {
            ble_service_get_info(&ble_info);
            if (ble_now_connected)
            {
                printf("[BLE] Cliente conectado (handle=0x%04X)\r\n", ble_info.conn_handle);
                speedometer_set_connected(true);
            }
            else
            {
                printf("[BLE] Cliente desconectado -> deteniendo entrenamiento y reanudando advertising\r\n");
                sim_period_ms = 0U;
                speedometer_stop();
            }
        }

        char cmd_line[CMD_LINE_MAX_LEN];
        if (take_uart_cmd_line(cmd_line, sizeof(cmd_line)))
        {
            handle_command(cmd_line, false, now, last_env.temperature_c, last_temp_valid,
                           &sim_period_ms, &sim_last_tick);
        }

        if (ble_service_take_rx_cmd(cmd_line, sizeof(cmd_line)))
        {
            handle_command(cmd_line, true, now, last_env.temperature_c, last_temp_valid,
                           &sim_period_ms, &sim_last_tick);
        }

        /* Generador de pulsos de calibración (SIM <rps>) */
        if ((sim_period_ms > 0U) && ((now - sim_last_tick) >= sim_period_ms))
        {
            if ((now - sim_last_tick) >= (sim_period_ms * 2U))
            {
                sim_last_tick = now;
            }
            else
            {
                sim_last_tick += sim_period_ms;
            }

            speedo_metrics_t m_sim;
            speedometer_get_metrics(&m_sim);
            if (m_sim.state == SPEEDO_STATE_RUNNING)
            {
                HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, GPIO_PIN_SET);
                led1_off_tick = now + PULSE_LED_DURATION_MS;
                led1_active = true;
                speedometer_on_pulse(sim_period_ms, now);
            }
        }

        wheel_pulse_event_t evt;
        if (wheel_sensor_take_event(&evt))
        {
            HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, GPIO_PIN_SET);
            led1_off_tick = now + PULSE_LED_DURATION_MS;
            led1_active = true;

            speedo_metrics_t m_before;
            speedometer_get_metrics(&m_before);

            if (m_before.state == SPEEDO_STATE_RUNNING)
            {
                speedometer_on_pulse(evt.period_ms, evt.timestamp_ms);
                speedo_metrics_t m_after;
                speedometer_get_metrics(&m_after);

                printf("[PULSE] src=%s | rev=%lu | dt=%lu ms | V=%.1f km/h\r\n",
                       pulse_source_name(evt.source),
                       m_after.total_revs,
                       evt.period_ms,
                       m_after.speed_kmh);
            }
            else
            {
                printf("[PULSE] IGNORED (%s) — envia START\r\n",
                       speedometer_state_str(m_before.state));
            }
        }

        if (led1_active && ((int32_t)(now - led1_off_tick) >= 0))
        {
            HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, GPIO_PIN_RESET);
            led1_active = false;
        }

        if ((now - last_report) >= TELEMETRY_PERIOD_MS)
        {
            last_report = now;
            HAL_GPIO_TogglePin(LED2_GPIO_PORT, LED2_PIN);

            if (env_ok && env_sensor_read(&last_env))
            {
                last_temp_valid = true;
            }
            else
            {
                last_temp_valid = false;
            }

            speedometer_update(now);

            char telem[96];
            int n = speedometer_format_telemetry(telem, sizeof(telem),
                                                 last_env.temperature_c, last_temp_valid);
            if (n > 0)
            {
                printf("%s", telem);
                if (ble_service_is_notify_enabled())
                {
                    ble_service_send(telem, (size_t)n);
                }
            }
        }
    }
}

static const char *pulse_source_name(wheel_pulse_source_t src)
{
    switch (src)
    {
        case WHEEL_SRC_HALL:
            return "HALL";
        case WHEEL_SRC_BUTTON:
            return "USER_BTN";
        default:
            return "NONE";
    }
}

/**
 * @brief Configura el reloj del sistema a 80 MHz usando MSI (4 MHz) -> PLL.
 *        Flash latency: 4 Wait States (requerido para 80 MHz en STM32L4).
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef rcc_osc = {0};
    RCC_ClkInitTypeDef rcc_clk = {0};

    rcc_osc.OscillatorType      = RCC_OSCILLATORTYPE_MSI;
    rcc_osc.MSIState            = RCC_MSI_ON;
    rcc_osc.MSIClockRange       = RCC_MSIRANGE_6; /* 4 MHz */
    rcc_osc.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
    rcc_osc.PLL.PLLState        = RCC_PLL_ON;
    rcc_osc.PLL.PLLSource       = RCC_PLLSOURCE_MSI;
    rcc_osc.PLL.PLLM            = 1U;
    rcc_osc.PLL.PLLN            = 40U;            /* 4 MHz * 40 = 160 MHz VCO */
    rcc_osc.PLL.PLLR            = RCC_PLLR_DIV2;  /* 160 / 2 = 80 MHz SYSCLK */
    rcc_osc.PLL.PLLP            = RCC_PLLP_DIV7;
    rcc_osc.PLL.PLLQ            = RCC_PLLQ_DIV4;

    if (HAL_RCC_OscConfig(&rcc_osc) != HAL_OK)
    {
        Error_Handler();
    }

    rcc_clk.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                             RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
    rcc_clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    rcc_clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    rcc_clk.APB1CLKDivider = RCC_HCLK_DIV1;
    rcc_clk.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&rcc_clk, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Estado inicial apagado para LED1 y LED2 */
    HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, GPIO_PIN_RESET);

    gpio.Pin   = LED1_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED1_GPIO_PORT, &gpio);

    gpio.Pin   = LED2_PIN;
    HAL_GPIO_Init(LED2_GPIO_PORT, &gpio);
}

static void MX_USART1_UART_Init(void)
{
    huart1.Instance                    = DEBUG_UART_INSTANCE;
    huart1.Init.BaudRate               = DEBUG_UART_BAUDRATE;
    huart1.Init.WordLength             = UART_WORDLENGTH_8B;
    huart1.Init.StopBits               = UART_STOPBITS_1;
    huart1.Init.Parity                 = UART_PARITY_NONE;
    huart1.Init.Mode                   = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling           = UART_OVERSAMPLING_16;
    huart1.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
    huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
        /* Parpadeo rápido de LED1 indicando error crítico */
        HAL_GPIO_TogglePin(LED1_GPIO_PORT, LED1_PIN);
        for (volatile uint32_t i = 0; i < 400000U; ++i)
        {
            __NOP();
        }
    }
}
