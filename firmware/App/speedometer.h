#ifndef SPEEDOMETER_H
#define SPEEDOMETER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
    SPEEDO_STATE_DISCONNECTED = 0,
    SPEEDO_STATE_IDLE,
    SPEEDO_STATE_RUNNING
} speedo_state_t;

typedef struct
{
    speedo_state_t state;
    float wheel_diameter_cm;
    float speed_kmh;
    float avg_speed_kmh;
    float distance_km;
    uint32_t total_revs;
    uint32_t elapsed_ms;
} speedo_metrics_t;

void speedometer_init(void);
void speedometer_set_connected(bool connected);
bool speedometer_set_diameter_cm(float diameter_cm);
bool speedometer_start(uint32_t now_ms);
void speedometer_stop(void);
void speedometer_on_pulse(uint32_t period_ms, uint32_t now_ms);
void speedometer_update(uint32_t now_ms);
void speedometer_get_metrics(speedo_metrics_t *out);
const char *speedometer_state_str(speedo_state_t state);
int speedometer_format_telemetry(char *buf, size_t buf_size, float temp_c, bool temp_valid);

#endif /* SPEEDOMETER_H */
