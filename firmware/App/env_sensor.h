#ifndef ENV_SENSOR_H
#define ENV_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    float temperature_c;
    float humidity_pct;
} env_reading_t;

bool env_sensor_init(void);
bool env_sensor_read(env_reading_t *out);
uint8_t env_sensor_get_id(void);

#endif /* ENV_SENSOR_H */
