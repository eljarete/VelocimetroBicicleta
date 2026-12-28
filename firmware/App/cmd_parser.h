#ifndef CMD_PARSER_H
#define CMD_PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct
{
    bool reset_wheel_sensor;
    bool send_immediate_status;
    bool set_sim_rps;
    float sim_rps;
} cmd_action_t;

void cmd_parser_process(const char *line,
                        uint32_t now_ms,
                        float temp_c,
                        bool temp_valid,
                        char *reply,
                        size_t reply_size,
                        cmd_action_t *action);

#endif /* CMD_PARSER_H */
