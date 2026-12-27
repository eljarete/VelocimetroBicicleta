#include "env_sensor.h"

#include <stddef.h>
#include "stm32l475e_iot01_tsensor.h"
#include "stm32l475e_iot01_hsensor.h"

static bool s_initialized = false;
static uint8_t s_sensor_id = 0U;

bool env_sensor_init(void)
{
    s_initialized = false;
    s_sensor_id = 0U;

    /* Inicializa bus I2C2 (PB10/PB11) y configura HTS221 (ODR 1 Hz, BDU activo) */
    if (BSP_TSENSOR_Init() != TSENSOR_OK)
    {
        return false;
    }

    /* Verifica WHO_AM_I == 0xBC (HTS221_WHO_AM_I_VAL) y habilita lectura de humedad */
    if (BSP_HSENSOR_Init() != HSENSOR_OK)
    {
        return false;
    }

    s_sensor_id = BSP_HSENSOR_ReadID();
    s_initialized = true;
    return true;
}

bool env_sensor_read(env_reading_t *out)
{
    if (!s_initialized || (out == NULL))
    {
        return false;
    }

    out->temperature_c = BSP_TSENSOR_ReadTemp();
    out->humidity_pct  = BSP_HSENSOR_ReadHumidity();
    return true;
}

uint8_t env_sensor_get_id(void)
{
    return s_sensor_id;
}
