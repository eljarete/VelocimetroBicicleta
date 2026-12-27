#include "main.h"
#include "env_sensor.h"
#include "wheel_sensor.h"
#include <stdio.h>

UART_HandleTypeDef huart1;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static const char *pulse_source_name(wheel_pulse_source_t src);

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

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART1_UART_Init();

    bool env_ok = env_sensor_init();
    wheel_sensor_init();

    printf("\r\n==============================================\r\n");
    printf("  Velocimetro Bicicleta — STM32 B-L475E-IOT01A1\r\n");
    printf("  Fase 1: Sensores locales | SYSCLK = %lu MHz\r\n", HAL_RCC_GetSysClockFreq() / 1000000UL);
    if (env_ok)
    {
        printf("  HTS221 (I2C2): OK | WHO_AM_I=0x%02X\r\n", env_sensor_get_id());
    }
    else
    {
        printf("  HTS221 (I2C2): ERROR\r\n");
    }
    printf("  KY-003 (Hall) -> D2 (PD14, EXTI14)\r\n");
    printf("  Simulador     -> Boton USER (PC13, EXTI13)\r\n");
    printf("==============================================\r\n");

    uint32_t last_report = HAL_GetTick();
    uint32_t led1_off_tick = 0U;
    bool led1_active = false;

    while (1)
    {
        uint32_t now = HAL_GetTick();
        wheel_pulse_event_t evt;

        if (wheel_sensor_take_event(&evt))
        {
            HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, GPIO_PIN_SET);
            led1_off_tick = now + PULSE_LED_DURATION_MS;
            led1_active = true;

            printf("[PULSE] src=%s | count=%lu | dt=%lu ms\r\n",
                   pulse_source_name(evt.source), evt.count, evt.period_ms);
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

            env_reading_t env;
            if (env_ok && env_sensor_read(&env))
            {
                printf("[SENS] t=%lu ms | T=%.2f C | RH=%.1f %% | pulses=%lu | last_dt=%lu ms\r\n",
                       now,
                       env.temperature_c,
                       env.humidity_pct,
                       wheel_sensor_get_count(),
                       wheel_sensor_get_last_period_ms());
            }
            else
            {
                printf("[SENS] t=%lu ms | T=ERR | RH=ERR | pulses=%lu | last_dt=%lu ms\r\n",
                       now,
                       wheel_sensor_get_count(),
                       wheel_sensor_get_last_period_ms());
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
