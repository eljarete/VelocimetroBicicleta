#include "wheel_sensor.h"

#include <stddef.h>
#include "app_config.h"

static volatile uint32_t s_pulse_count = 0U;
static volatile uint32_t s_last_pulse_tick_ms = 0U;
static volatile uint32_t s_last_period_ms = 0U;
static volatile bool s_has_prev_pulse = false;
static volatile bool s_new_pulse_flag = false;
static volatile wheel_pulse_source_t s_last_source = WHEEL_SRC_NONE;

static inline uint32_t enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void exit_critical(uint32_t primask)
{
    if (primask == 0U)
    {
        __enable_irq();
    }
}

void wheel_sensor_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* Sensor Hall KY-003 en Arduino D2 (PD14, 5V-tolerant FT), flanco de bajada */
    gpio.Pin  = HALL_SENSOR_PIN;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(HALL_SENSOR_GPIO_PORT, &gpio);

    /* Botón azul USER en PC13 (pull-up externo en placa), flanco de bajada */
    gpio.Pin  = USER_BTN_PIN;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(USER_BTN_GPIO_PORT, &gpio);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

    wheel_sensor_reset();
}

void wheel_sensor_reset(void)
{
    uint32_t primask = enter_critical();

    s_pulse_count        = 0U;
    s_last_pulse_tick_ms = 0U;
    s_last_period_ms     = 0U;
    s_has_prev_pulse     = false;
    s_new_pulse_flag     = false;
    s_last_source        = WHEEL_SRC_NONE;

    exit_critical(primask);
}

void wheel_sensor_on_exti(uint16_t gpio_pin)
{
    wheel_pulse_source_t source;
    uint32_t debounce_ms;

    if (gpio_pin == HALL_SENSOR_PIN)
    {
        source      = WHEEL_SRC_HALL;
        debounce_ms = HALL_DEBOUNCE_MS;
    }
    else if (gpio_pin == USER_BTN_PIN)
    {
        source      = WHEEL_SRC_BUTTON;
        debounce_ms = BTN_DEBOUNCE_MS;
    }
    else
    {
        return;
    }

    uint32_t now = HAL_GetTick();

    if (s_has_prev_pulse && ((now - s_last_pulse_tick_ms) < debounce_ms))
    {
        return;
    }

    s_last_period_ms     = s_has_prev_pulse ? (now - s_last_pulse_tick_ms) : 0U;
    s_last_pulse_tick_ms = now;
    s_has_prev_pulse     = true;
    s_pulse_count++;
    s_last_source        = source;
    s_new_pulse_flag     = true;
}

bool wheel_sensor_take_event(wheel_pulse_event_t *evt)
{
    bool has_event = false;
    uint32_t primask = enter_critical();

    if (s_new_pulse_flag)
    {
        if (evt != NULL)
        {
            evt->count        = s_pulse_count;
            evt->period_ms    = s_last_period_ms;
            evt->timestamp_ms = s_last_pulse_tick_ms;
            evt->source       = s_last_source;
        }
        s_new_pulse_flag = false;
        has_event = true;
    }

    exit_critical(primask);
    return has_event;
}

uint32_t wheel_sensor_get_count(void)
{
    return s_pulse_count;
}

uint32_t wheel_sensor_get_last_tick_ms(void)
{
    return s_last_pulse_tick_ms;
}

uint32_t wheel_sensor_get_last_period_ms(void)
{
    return s_last_period_ms;
}
