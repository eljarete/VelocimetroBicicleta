#include "speedometer.h"

#include <stdio.h>
#include "app_config.h"

#define SPEEDO_PI 3.14159265f

static speedo_state_t s_state = SPEEDO_STATE_DISCONNECTED;
static float s_diameter_cm = DEFAULT_WHEEL_DIAMETER_CM;
static float s_circumference_m = 0.0f;
static float s_circumference_km = 0.0f;

static float s_speed_kmh = 0.0f;
static float s_avg_speed_kmh = 0.0f;
static float s_distance_km = 0.0f;
static uint32_t s_total_revs = 0U;
static uint32_t s_start_time_ms = 0U;
static uint32_t s_last_pulse_ms = 0U;
static uint32_t s_elapsed_ms = 0U;

static float s_ma_buf[SPEED_MA_WINDOW_SIZE];
static uint8_t s_ma_idx = 0U;
static uint8_t s_ma_count = 0U;

static void ma_reset(void)
{
    for (uint8_t i = 0U; i < SPEED_MA_WINDOW_SIZE; ++i)
    {
        s_ma_buf[i] = 0.0f;
    }
    s_ma_idx = 0U;
    s_ma_count = 0U;
}

static float ma_push(float sample)
{
    s_ma_buf[s_ma_idx] = sample;
    s_ma_idx = (uint8_t)((s_ma_idx + 1U) % SPEED_MA_WINDOW_SIZE);
    if (s_ma_count < SPEED_MA_WINDOW_SIZE)
    {
        s_ma_count++;
    }

    float sum = 0.0f;
    for (uint8_t i = 0U; i < s_ma_count; ++i)
    {
        sum += s_ma_buf[i];
    }
    return sum / (float)s_ma_count;
}

static void update_circumference(float diameter_cm)
{
    s_diameter_cm      = diameter_cm;
    s_circumference_m  = SPEEDO_PI * (diameter_cm / 100.0f);
    s_circumference_km = s_circumference_m / 1000.0f;
}

void speedometer_init(void)
{
    s_state         = SPEEDO_STATE_DISCONNECTED;
    s_speed_kmh     = 0.0f;
    s_avg_speed_kmh = 0.0f;
    s_distance_km   = 0.0f;
    s_total_revs    = 0U;
    s_start_time_ms = 0U;
    s_last_pulse_ms = 0U;
    s_elapsed_ms    = 0U;

    update_circumference(DEFAULT_WHEEL_DIAMETER_CM);
    ma_reset();
}

void speedometer_set_connected(bool connected)
{
    if (connected)
    {
        if (s_state == SPEEDO_STATE_DISCONNECTED)
        {
            s_state = SPEEDO_STATE_IDLE;
        }
    }
    else
    {
        s_state     = SPEEDO_STATE_DISCONNECTED;
        s_speed_kmh = 0.0f;
        ma_reset();
    }
}

bool speedometer_set_diameter_cm(float diameter_cm)
{
    if ((diameter_cm < MIN_WHEEL_DIAMETER_CM) || (diameter_cm > MAX_WHEEL_DIAMETER_CM))
    {
        return false;
    }

    update_circumference(diameter_cm);
    return true;
}

bool speedometer_start(uint32_t now_ms)
{
    if (s_state == SPEEDO_STATE_DISCONNECTED)
    {
        return false;
    }

    s_total_revs    = 0U;
    s_distance_km   = 0.0f;
    s_speed_kmh     = 0.0f;
    s_avg_speed_kmh = 0.0f;
    s_elapsed_ms    = 0U;
    s_start_time_ms = now_ms;
    s_last_pulse_ms = now_ms;
    ma_reset();

    s_state = SPEEDO_STATE_RUNNING;
    return true;
}

void speedometer_stop(void)
{
    if (s_state == SPEEDO_STATE_RUNNING)
    {
        s_speed_kmh = 0.0f;
        ma_reset();
        s_state = SPEEDO_STATE_IDLE;
    }
}

void speedometer_on_pulse(uint32_t period_ms, uint32_t now_ms)
{
    if (s_state != SPEEDO_STATE_RUNNING)
    {
        return;
    }

    s_total_revs++;
    s_last_pulse_ms = now_ms;
    s_distance_km   = (float)s_total_revs * s_circumference_km;

    /* Solo incluir periodos válidos (ignorar primer pulso y reinicios tras parada) */
    if ((period_ms > 0U) && (period_ms < SPEED_STOP_TIMEOUT_MS))
    {
        float v_raw = (s_circumference_m * 3600.0f) / (float)period_ms;
        if ((v_raw >= 0.0f) && (v_raw <= SPEED_MAX_VALID_KMH))
        {
            s_speed_kmh = ma_push(v_raw);
        }
    }
}

void speedometer_update(uint32_t now_ms)
{
    if (s_state != SPEEDO_STATE_RUNNING)
    {
        return;
    }

    s_elapsed_ms = now_ms - s_start_time_ms;

    if ((s_total_revs == 0U) || ((now_ms - s_last_pulse_ms) >= SPEED_STOP_TIMEOUT_MS))
    {
        s_speed_kmh = 0.0f;
        ma_reset();
    }

    if (s_elapsed_ms > 0U)
    {
        float elapsed_hours = (float)s_elapsed_ms / 3600000.0f;
        s_avg_speed_kmh = s_distance_km / elapsed_hours;
    }
    else
    {
        s_avg_speed_kmh = 0.0f;
    }
}

void speedometer_get_metrics(speedo_metrics_t *out)
{
    if (out == NULL)
    {
        return;
    }

    out->state             = s_state;
    out->wheel_diameter_cm = s_diameter_cm;
    out->speed_kmh         = s_speed_kmh;
    out->avg_speed_kmh     = s_avg_speed_kmh;
    out->distance_km       = s_distance_km;
    out->total_revs        = s_total_revs;
    out->elapsed_ms        = s_elapsed_ms;
}

const char *speedometer_state_str(speedo_state_t state)
{
    switch (state)
    {
        case SPEEDO_STATE_DISCONNECTED:
            return "DISC";
        case SPEEDO_STATE_IDLE:
            return "IDLE";
        case SPEEDO_STATE_RUNNING:
            return "RUN";
        default:
            return "UNK";
    }
}

int speedometer_format_telemetry(char *buf, size_t buf_size, float temp_c, bool temp_valid)
{
    if ((buf == NULL) || (buf_size == 0U))
    {
        return 0;
    }

    char temp_str[16];
    if (temp_valid)
    {
        snprintf(temp_str, sizeof(temp_str), "%.1f", temp_c);
    }
    else
    {
        snprintf(temp_str, sizeof(temp_str), "ERR");
    }

    if (s_state == SPEEDO_STATE_RUNNING)
    {
        uint32_t total_sec = s_elapsed_ms / 1000U;
        uint32_t hours     = total_sec / 3600U;
        uint32_t mins      = (total_sec % 3600U) / 60U;
        uint32_t secs      = total_sec % 60U;

        return snprintf(buf, buf_size,
                        "STATE=RUN;V=%.1f;AVG=%.1f;DIST=%.2f;TIME=%02lu:%02lu:%02lu;TEMP=%s\r\n",
                        s_speed_kmh,
                        s_avg_speed_kmh,
                        s_distance_km,
                        hours, mins, secs,
                        temp_str);
    }

    return snprintf(buf, buf_size,
                    "STATE=%s;TEMP=%s\r\n",
                    speedometer_state_str(s_state),
                    temp_str);
}
