#include "ble_service.h"

#include <string.h>
#include "app_config.h"
#include "ble_lib.h"
#include "ble_transport.h"

/* Nordic UART Service (NUS) — UUIDs de 128 bits en orden little-endian */
static const uint8_t NUS_SERVICE_UUID[16] = {
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
    0x93, 0xF3, 0xA3, 0xB5, 0x01, 0x00, 0x40, 0x6E
};
static const uint8_t NUS_RX_CHAR_UUID[16] = {
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
    0x93, 0xF3, 0xA3, 0xB5, 0x02, 0x00, 0x40, 0x6E
};
static const uint8_t NUS_TX_CHAR_UUID[16] = {
    0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
    0x93, 0xF3, 0xA3, 0xB5, 0x03, 0x00, 0x40, 0x6E
};

static ble_info_t s_info;
static uint16_t s_nus_svc_handle = 0U;
static uint16_t s_nus_rx_char_handle = 0U;
static uint16_t s_nus_tx_char_handle = 0U;

static bool s_conn_changed = false;
static bool s_restart_adv_pending = false;

static char s_rx_cmd_buf[CMD_LINE_MAX_LEN];
static bool s_rx_cmd_ready = false;

static bool start_advertising(void)
{
    uint8_t scan_resp[18];
    scan_resp[0] = 17U;
    scan_resp[1] = AD_TYPE_128_BIT_SERV_UUID_CMPLT_LIST;
    memcpy(&scan_resp[2], NUS_SERVICE_UUID, 16U);

    hci_le_set_scan_resp_data(sizeof(scan_resp), scan_resp);

    size_t name_len = strlen(BLE_DEVICE_NAME);
    if (name_len > 20U)
    {
        name_len = 20U;
    }

    char local_name_ad[22];
    local_name_ad[0] = (char)AD_TYPE_COMPLETE_LOCAL_NAME;
    memcpy(&local_name_ad[1], BLE_DEVICE_NAME, name_len);

    /* Intervalo de advertising: 100 ms (0x00A0) .. 200 ms (0x0140) */
    tBleStatus st = aci_gap_set_discoverable(ADV_IND,
                                             0x00A0U, 0x0140U,
                                             PUBLIC_ADDR,
                                             NO_WHITE_LIST_USE,
                                             (uint8_t)(1U + name_len),
                                             local_name_ad,
                                             0U, NULL,
                                             0U, 0U);
    return (st == BLE_STATUS_SUCCESS);
}

static void on_hci_event(const uint8_t *pkt, uint16_t len)
{
    if (len < 3U)
    {
        return;
    }

    uint8_t evt_code = pkt[1];
    uint8_t plen     = pkt[2];
    const uint8_t *payload = &pkt[3];

    if (len < (uint16_t)(3U + plen))
    {
        return;
    }

    switch (evt_code)
    {
        case EVT_LE_META_EVENT:
            if (plen >= 1U)
            {
                const evt_le_meta_event *meta = (const evt_le_meta_event *)payload;
                if ((meta->subevent == EVT_LE_CONN_COMPLETE) &&
                    (plen >= (1U + EVT_LE_CONN_COMPLETE_SIZE)))
                {
                    const evt_le_connection_complete *cc = (const evt_le_connection_complete *)meta->data;
                    if (cc->status == BLE_STATUS_SUCCESS)
                    {
                        s_info.conn_handle       = cc->handle;
                        s_info.connected         = true;
                        s_info.tx_notify_enabled = false;
                        s_conn_changed           = true;
                    }
                }
            }
            break;

        case EVT_DISCONN_COMPLETE:
            s_info.connected         = false;
            s_info.tx_notify_enabled = false;
            s_info.conn_handle       = 0xFFFFU;
            s_conn_changed           = true;
            s_restart_adv_pending    = true;
            break;

        case EVT_VENDOR:
            if (plen >= 2U)
            {
                const evt_blue_aci *blue = (const evt_blue_aci *)payload;
                if (blue->ecode == EVT_BLUE_GATT_ATTRIBUTE_MODIFIED)
                {
                    const evt_gatt_attr_modified *am = (const evt_gatt_attr_modified *)blue->data;
                    uint16_t tx_cccd_handle = (uint16_t)(s_nus_tx_char_handle + 2U);
                    uint16_t rx_val_handle  = (uint16_t)(s_nus_rx_char_handle + 1U);

                    if ((am->attr_handle == tx_cccd_handle) && (am->data_length >= 1U))
                    {
                        s_info.tx_notify_enabled = ((am->att_data[0] & 0x01U) != 0U);
                    }
                    else if ((am->attr_handle == rx_val_handle) && (am->data_length > 0U))
                    {
                        size_t n = am->data_length;
                        if (n >= sizeof(s_rx_cmd_buf))
                        {
                            n = sizeof(s_rx_cmd_buf) - 1U;
                        }
                        memcpy(s_rx_cmd_buf, am->att_data, n);
                        while ((n > 0U) &&
                               ((s_rx_cmd_buf[n - 1U] == '\r') || (s_rx_cmd_buf[n - 1U] == '\n')))
                        {
                            n--;
                        }
                        s_rx_cmd_buf[n] = '\0';
                        if (n > 0U)
                        {
                            s_rx_cmd_ready = true;
                        }
                    }
                }
            }
            break;

        default:
            break;
    }
}

bool ble_service_init(void)
{
    memset(&s_info, 0, sizeof(s_info));
    s_info.conn_handle    = 0xFFFFU;
    s_conn_changed        = false;
    s_restart_adv_pending = false;
    s_rx_cmd_ready        = false;

    if (!ble_transport_init(on_hci_event))
    {
        return false;
    }

    if (hci_reset() != 0)
    {
        return false;
    }
    HAL_Delay(5U);

    uint16_t fw_build = 0U;
    if (aci_hal_get_fw_build_number(&fw_build) != BLE_STATUS_SUCCESS)
    {
        return false;
    }
    s_info.fw_build = fw_build;

    /* Dirección BD_ADDR única derivada del UID del STM32L475 */
    uint32_t uid0 = HAL_GetUIDw0();
    uint32_t uid1 = HAL_GetUIDw1();
    s_info.bdaddr[0] = (uint8_t)(uid0 & 0xFFU);
    s_info.bdaddr[1] = (uint8_t)((uid0 >> 8) & 0xFFU);
    s_info.bdaddr[2] = (uint8_t)((uid0 >> 16) & 0xFFU);
    s_info.bdaddr[3] = (uint8_t)(uid1 & 0xFFU);
    s_info.bdaddr[4] = (uint8_t)((uid1 >> 8) & 0xFFU);
    s_info.bdaddr[5] = (uint8_t)(0xC0U | ((uid1 >> 16) & 0x3FU));

    aci_hal_write_config_data(CONFIG_DATA_PUBADDR_OFFSET, CONFIG_DATA_PUBADDR_LEN, s_info.bdaddr);

    /* Modo 2: peripheral/central, 1 conexión, RAM1 + RAM2 */
    uint8_t mode = 0x02U;
    aci_hal_write_config_data(CONFIG_DATA_MODE_OFFSET, CONFIG_DATA_MODE_LEN, &mode);

    if (aci_gatt_init() != BLE_STATUS_SUCCESS)
    {
        return false;
    }

    uint16_t gap_svc_handle = 0U;
    uint16_t dev_name_handle = 0U;
    uint16_t appearance_handle = 0U;
    size_t name_len = strlen(BLE_DEVICE_NAME);

    if (aci_gap_init(GAP_PERIPHERAL_ROLE,
                     PRIVACY_DISABLED,
                     (uint8_t)name_len,
                     &gap_svc_handle,
                     &dev_name_handle,
                     &appearance_handle) != BLE_STATUS_SUCCESS)
    {
        return false;
    }

    aci_gatt_update_char_value(gap_svc_handle, dev_name_handle, 0U, (uint8_t)name_len, BLE_DEVICE_NAME);

    /* IO Capability: NoInputNoOutput (Just Works, sin PIN) */
    aci_gap_set_io_capability(0x03U);

    /* Sin MITM, sin OOB, sin PIN fijo (0x01 = DONOT_USE_FIXED_PIN), sin bonding */
    uint8_t oob_data[16] = {0};
    aci_gap_set_auth_requirement(0x00U, 0x00U, oob_data, 7U, 16U, 0x01U, 0U, 0x00U);

    /* Potencia de transmisión estable (high power=1, pa_level=4 => ~0 dBm) */
    aci_hal_set_tx_power_level(1U, 4U);

    /* Crear servicio Nordic UART Service (NUS): 1 svc + 2 chars (2+3 recs) = 7 */
    if (aci_gatt_add_serv(UUID_TYPE_128,
                          NUS_SERVICE_UUID,
                          PRIMARY_SERVICE,
                          7U,
                          &s_nus_svc_handle) != BLE_STATUS_SUCCESS)
    {
        return false;
    }

    /* Característica RX (Write / Write Without Resp): comandos desde el móvil/PC */
    if (aci_gatt_add_char(s_nus_svc_handle,
                          UUID_TYPE_128,
                          NUS_RX_CHAR_UUID,
                          BLE_NUS_MAX_CHUNK_LEN,
                          CHAR_PROP_WRITE | CHAR_PROP_WRITE_WITHOUT_RESP,
                          ATTR_PERMISSION_NONE,
                          GATT_NOTIFY_ATTRIBUTE_WRITE,
                          16U,
                          1U,
                          &s_nus_rx_char_handle) != BLE_STATUS_SUCCESS)
    {
        return false;
    }

    /* Característica TX (Notify): telemetría y respuestas hacia el móvil/PC */
    if (aci_gatt_add_char(s_nus_svc_handle,
                          UUID_TYPE_128,
                          NUS_TX_CHAR_UUID,
                          BLE_NUS_MAX_CHUNK_LEN,
                          CHAR_PROP_NOTIFY,
                          ATTR_PERMISSION_NONE,
                          GATT_DONT_NOTIFY_EVENTS,
                          16U,
                          1U,
                          &s_nus_tx_char_handle) != BLE_STATUS_SUCCESS)
    {
        return false;
    }

    if (!start_advertising())
    {
        return false;
    }

    s_info.initialized = true;
    return true;
}

void ble_service_poll(void)
{
    if (!s_info.initialized)
    {
        return;
    }

    ble_transport_poll();

    if (s_restart_adv_pending)
    {
        s_restart_adv_pending = false;
        start_advertising();
    }
}

bool ble_service_is_connected(void)
{
    return s_info.connected;
}

bool ble_service_is_notify_enabled(void)
{
    return s_info.connected && s_info.tx_notify_enabled;
}

void ble_service_get_info(ble_info_t *out)
{
    if (out != NULL)
    {
        *out = s_info;
    }
}

bool ble_service_take_conn_change(bool *now_connected)
{
    if (!s_conn_changed)
    {
        return false;
    }

    s_conn_changed = false;
    if (now_connected != NULL)
    {
        *now_connected = s_info.connected;
    }
    return true;
}

bool ble_service_take_rx_cmd(char *out, size_t out_size)
{
    if (!s_rx_cmd_ready || (out == NULL) || (out_size == 0U))
    {
        return false;
    }

    size_t len = strlen(s_rx_cmd_buf);
    if (len >= out_size)
    {
        len = out_size - 1U;
    }
    memcpy(out, s_rx_cmd_buf, len);
    out[len] = '\0';
    s_rx_cmd_ready = false;
    return true;
}

bool ble_service_send(const char *data, size_t len)
{
    if (!s_info.initialized || !s_info.connected || !s_info.tx_notify_enabled ||
        (data == NULL) || (len == 0U))
    {
        return false;
    }

    size_t offset = 0U;
    while (offset < len)
    {
        size_t chunk_len = len - offset;
        if (chunk_len > BLE_NUS_MAX_CHUNK_LEN)
        {
            chunk_len = BLE_NUS_MAX_CHUNK_LEN;
        }

        tBleStatus st = BLE_STATUS_FAILED;
        for (uint8_t retry = 0U; retry < 5U; ++retry)
        {
            st = aci_gatt_update_char_value(s_nus_svc_handle,
                                            s_nus_tx_char_handle,
                                            0U,
                                            (uint8_t)chunk_len,
                                            (const uint8_t *)(data + offset));
            if (st == BLE_STATUS_SUCCESS)
            {
                break;
            }
            if ((st == BLE_STATUS_INSUFFICIENT_RESOURCES) || (st == BLE_STATUS_BUSY))
            {
                HAL_Delay(12U);
                continue;
            }
            return false;
        }

        if (st != BLE_STATUS_SUCCESS)
        {
            return false;
        }

        offset += chunk_len;
    }

    return true;
}
