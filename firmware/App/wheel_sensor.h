#ifndef WHEEL_SENSOR_H
#define WHEEL_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    WHEEL_SRC_NONE = 0,
    WHEEL_SRC_HALL,
    WHEEL_SRC_BUTTON
} wheel_pulse_source_t;

typedef struct
{
    uint32_t count;
    uint32_t period_ms;
    uint32_t timestamp_ms;
    wheel_pulse_source_t source;
} wheel_pulse_event_t;

void wheel_sensor_init(void);
void wheel_sensor_reset(void);
void wheel_sensor_on_exti(uint16_t gpio_pin);
bool wheel_sensor_take_event(wheel_pulse_event_t *evt);
uint32_t wheel_sensor_get_count(void);
uint32_t wheel_sensor_get_last_tick_ms(void);
uint32_t wheel_sensor_get_last_period_ms(void);

#endif /* WHEEL_SENSOR_H */
