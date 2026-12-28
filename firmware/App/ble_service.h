#ifndef BLE_SERVICE_H
#define BLE_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct
{
    bool initialized;
    bool connected;
    bool tx_notify_enabled;
    uint16_t fw_build;
    uint16_t conn_handle;
    uint8_t bdaddr[6];
} ble_info_t;

bool ble_service_init(void);
void ble_service_poll(void);
bool ble_service_is_connected(void);
bool ble_service_is_notify_enabled(void);
void ble_service_get_info(ble_info_t *out);
bool ble_service_take_conn_change(bool *now_connected);
bool ble_service_take_rx_cmd(char *out, size_t out_size);
bool ble_service_send(const char *data, size_t len);

#endif /* BLE_SERVICE_H */
