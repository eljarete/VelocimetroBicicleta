#ifndef BLE_TRANSPORT_H
#define BLE_TRANSPORT_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Callback invocado para eventos HCI asíncronos (EVT_LE_META_EVENT,
 * EVT_DISCONN_COMPLETE, EVT_VENDOR / BlueNRG ACI, etc.).
 * evt_pkt[0] = 0x04 (HCI_EVENT_PKT), [1] = evt_code, [2] = plen, [3..] = payload.
 */
typedef void (*ble_hci_evt_cb_t)(const uint8_t *evt_pkt, uint16_t len);

bool ble_transport_init(ble_hci_evt_cb_t evt_cb);
void ble_transport_poll(void);

#endif /* BLE_TRANSPORT_H */
