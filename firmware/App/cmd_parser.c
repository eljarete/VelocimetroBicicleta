#include "cmd_parser.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_config.h"
#include "speedometer.h"

static bool is_space_char(char c)
{
    return (c == ' ') || (c == '\t') || (c == '\r') || (c == '\n');
}

static bool str_ieq(const char *a, const char *b)
{
    while ((*a != '\0') && (*b != '\0'))
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
        {
            return false;
        }
        a++;
        b++;
    }
    return (*a == '\0') && (*b == '\0');
}

static bool str_istarts_with_word(const char *str, const char *word, const char **rest)
{
    size_t len = strlen(word);
    for (size_t i = 0U; i < len; ++i)
    {
        if ((str[i] == '\0') || (tolower((unsigned char)str[i]) != tolower((unsigned char)word[i])))
        {
            return false;
        }
    }

    if (str[len] == '\0')
    {
        if (rest != NULL)
        {
            *rest = &str[len];
        }
        return true;
    }

    if (is_space_char(str[len]))
    {
        const char *p = &str[len];
        while (is_space_char(*p))
        {
            p++;
        }
        if (rest != NULL)
        {
            *rest = p;
        }
        return true;
    }

    return false;
}

static bool parse_float_arg(const char *arg, float *out)
{
    if ((arg == NULL) || (*arg == '\0') || (out == NULL))
    {
        return false;
    }

    char *endptr = NULL;
    float value = strtof(arg, &endptr);
    if ((endptr == arg) || (*endptr != '\0'))
    {
        return false;
    }

    *out = value;
    return true;
}

void cmd_parser_process(const char *line,
                        uint32_t now_ms,
                        float temp_c,
                        bool temp_valid,
                        char *reply,
                        size_t reply_size,
                        cmd_action_t *action)
{
    if (action != NULL)
    {
        action->reset_wheel_sensor    = false;
        action->send_immediate_status = false;
        action->set_sim_rps           = false;
        action->sim_rps               = 0.0f;
    }

    if ((reply == NULL) || (reply_size == 0U))
    {
        return;
    }
    reply[0] = '\0';

    if (line == NULL)
    {
        return;
    }

    char buf[CMD_LINE_MAX_LEN];
    size_t src_len = strlen(line);
    if (src_len >= sizeof(buf))
    {
        src_len = sizeof(buf) - 1U;
    }
    memcpy(buf, line, src_len);
    buf[src_len] = '\0';

    /* Trim inicio */
    char *cmd = buf;
    while ((*cmd != '\0') && is_space_char(*cmd))
    {
        cmd++;
    }

    /* Trim final */
    size_t len = strlen(cmd);
    while ((len > 0U) && is_space_char(cmd[len - 1U]))
    {
        cmd[--len] = '\0';
    }

    if (len == 0U)
    {
        return;
    }

    const char *arg = NULL;

    if (str_istarts_with_word(cmd, "START", &arg))
    {
        if (*arg != '\0')
        {
            float diam_cm = 0.0f;
            if (!parse_float_arg(arg, &diam_cm) || !speedometer_set_diameter_cm(diam_cm))
            {
                snprintf(reply, reply_size, "ERR DIAM RANGE [%.1f..%.1f]\r\n",
                         MIN_WHEEL_DIAMETER_CM, MAX_WHEEL_DIAMETER_CM);
                return;
            }
        }

        if (!speedometer_start(now_ms))
        {
            snprintf(reply, reply_size, "ERR DISCONNECTED\r\n");
            return;
        }

        if (action != NULL)
        {
            action->reset_wheel_sensor = true;
        }

        speedo_metrics_t m;
        speedometer_get_metrics(&m);
        snprintf(reply, reply_size, "OK START DIAM=%.1f cm\r\n", m.wheel_diameter_cm);
    }
    else if (str_ieq(cmd, "STOP"))
    {
        speedometer_update(now_ms);
        speedo_metrics_t m;
        speedometer_get_metrics(&m);
        speedometer_stop();

        if (action != NULL)
        {
            action->set_sim_rps = true;
            action->sim_rps     = 0.0f;
        }

        snprintf(reply, reply_size, "OK STOP AVG=%.1f DIST=%.2f REVS=%lu\r\n",
                 m.avg_speed_kmh, m.distance_km, m.total_revs);
    }
    else if (str_istarts_with_word(cmd, "SIM", &arg))
    {
        float rps = 0.0f;
        if (!parse_float_arg(arg, &rps) || (rps < 0.0f) || (rps > SIM_MAX_RPS))
        {
            snprintf(reply, reply_size, "ERR SIM RANGE [0.0..%.1f]\r\n", SIM_MAX_RPS);
            return;
        }

        if (action != NULL)
        {
            action->set_sim_rps = true;
            action->sim_rps     = rps;
        }

        if (rps == 0.0f)
        {
            snprintf(reply, reply_size, "OK SIM OFF\r\n");
        }
        else
        {
            uint32_t period_ms = (uint32_t)((1000.0f / rps) + 0.5f);
            snprintf(reply, reply_size, "OK SIM %.2f rps (dt=%lu ms)\r\n", rps, period_ms);
        }
    }
    else if (str_istarts_with_word(cmd, "DIAM", &arg))
    {
        float diam_cm = 0.0f;
        if (!parse_float_arg(arg, &diam_cm) || !speedometer_set_diameter_cm(diam_cm))
        {
            snprintf(reply, reply_size, "ERR DIAM RANGE [%.1f..%.1f]\r\n",
                     MIN_WHEEL_DIAMETER_CM, MAX_WHEEL_DIAMETER_CM);
            return;
        }

        snprintf(reply, reply_size, "OK DIAM=%.1f cm\r\n", diam_cm);
    }
    else if (str_ieq(cmd, "STATUS"))
    {
        if (action != NULL)
        {
            action->send_immediate_status = true;
        }

        speedometer_update(now_ms);
        speedo_metrics_t m;
        speedometer_get_metrics(&m);

        char telem[96];
        speedometer_format_telemetry(telem, sizeof(telem), temp_c, temp_valid);
        snprintf(reply, reply_size, "DIAM=%.1f;%s", m.wheel_diameter_cm, telem);
    }
    else if (str_ieq(cmd, "HELP"))
    {
        snprintf(reply, reply_size,
                 "CMDS: START [cm] | STOP | DIAM <cm> | SIM <rps> | STATUS | HELP\r\n");
    }
    else
    {
        snprintf(reply, reply_size, "ERR UNKNOWN CMD (use HELP)\r\n");
    }
}
