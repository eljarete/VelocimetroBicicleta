#include "ble_transport.h"

#include <string.h>
#include "app_config.h"
#include "hci_const.h"
#include "hci_tl_io.h"

#define BNRG_HEADER_SIZE        5U
#define BNRG_READY_STATE        0x02U
#define BNRG_WRITE_CMD          0x0AU
#define BNRG_READ_CMD           0x0BU

#define BNRG_RESET_TIMEOUT_MS   500U
#define BNRG_WRITE_TIMEOUT_MS   200U
#define BNRG_CMD_TIMEOUT_MS     1000U
#define BNRG_SPI_TIMEOUT_MS     100U

#define HCI_EVT_MAX_LEN         128U
#define HCI_EVT_QUEUE_DEPTH     8U

typedef struct
{
    uint16_t len;
    uint8_t data[HCI_EVT_MAX_LEN];
} hci_evt_slot_t;

static SPI_HandleTypeDef s_hspi3;
static ble_hci_evt_cb_t s_evt_cb = NULL;
static bool s_in_hci_req = false;

static hci_evt_slot_t s_evt_queue[HCI_EVT_QUEUE_DEPTH];
static uint8_t s_evt_q_head = 0U;
static uint8_t s_evt_q_tail = 0U;
static uint8_t s_evt_q_count = 0U;

static uint8_t s_rx_buf[260];
static uint16_t s_rx_len = 0U;

static inline void cs_low(void)
{
    HAL_GPIO_WritePin(BLE_CS_GPIO_PORT, BLE_CS_PIN, GPIO_PIN_RESET);
}

static inline void cs_high(void)
{
    HAL_GPIO_WritePin(BLE_CS_GPIO_PORT, BLE_CS_PIN, GPIO_PIN_SET);
}

static inline bool irq_is_high(void)
{
    return (HAL_GPIO_ReadPin(BLE_IRQ_GPIO_PORT, BLE_IRQ_PIN) == GPIO_PIN_SET);
}

static void delay_us_approx(uint32_t us)
{
    /* A 80 MHz, ~20 iteraciones ≈ 1 us */
    for (volatile uint32_t i = 0; i < (us * 20U); ++i)
    {
        __NOP();
    }
}

static void queue_push(const uint8_t *pkt, uint16_t len)
{
    if (s_evt_q_count >= HCI_EVT_QUEUE_DEPTH)
    {
        return;
    }

    uint16_t copy_len = (len > HCI_EVT_MAX_LEN) ? HCI_EVT_MAX_LEN : len;
    s_evt_queue[s_evt_q_tail].len = copy_len;
    memcpy(s_evt_queue[s_evt_q_tail].data, pkt, copy_len);
    s_evt_q_tail = (uint8_t)((s_evt_q_tail + 1U) % HCI_EVT_QUEUE_DEPTH);
    s_evt_q_count++;
}

static bool queue_pop(hci_evt_slot_t *out)
{
    if (s_evt_q_count == 0U)
    {
        return false;
    }

    *out = s_evt_queue[s_evt_q_head];
    s_evt_q_head = (uint8_t)((s_evt_q_head + 1U) % HCI_EVT_QUEUE_DEPTH);
    s_evt_q_count--;
    return true;
}

static void ble_hw_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_SPI3_CLK_ENABLE();

    /* CS (PD13) — activo a nivel bajo, reposo HIGH */
    HAL_GPIO_WritePin(BLE_CS_GPIO_PORT, BLE_CS_PIN, GPIO_PIN_SET);
    gpio.Pin   = BLE_CS_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(BLE_CS_GPIO_PORT, &gpio);

    /* RESET (PA8) — activo a nivel bajo */
    HAL_GPIO_WritePin(BLE_RESET_GPIO_PORT, BLE_RESET_PIN, GPIO_PIN_SET);
    gpio.Pin   = BLE_RESET_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BLE_RESET_GPIO_PORT, &gpio);

    /* IRQ (PE6) — entrada con pull-down */
    gpio.Pin  = BLE_IRQ_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(BLE_IRQ_GPIO_PORT, &gpio);

    /* SPI3 SCK/MISO/MOSI (PC10/PC11/PC12, AF6) */
    gpio.Pin       = BLE_SPI_SCK_PIN | BLE_SPI_MISO_PIN | BLE_SPI_MOSI_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = BLE_SPI_AF;
    HAL_GPIO_Init(BLE_SPI_SCK_PORT, &gpio);

    /* PCLK1 = 80 MHz => prescaler 16 => 5.0 MHz (BlueNRG-MS max 8 MHz) */
    s_hspi3.Instance               = BLE_SPI_INSTANCE;
    s_hspi3.Init.Mode              = SPI_MODE_MASTER;
    s_hspi3.Init.Direction         = SPI_DIRECTION_2LINES;
    s_hspi3.Init.DataSize          = SPI_DATASIZE_8BIT;
    s_hspi3.Init.CLKPolarity       = SPI_POLARITY_LOW;
    s_hspi3.Init.CLKPhase          = SPI_PHASE_1EDGE;
    s_hspi3.Init.NSS               = SPI_NSS_SOFT;
    s_hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    s_hspi3.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    s_hspi3.Init.TIMode            = SPI_TIMODE_DISABLE;
    s_hspi3.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    s_hspi3.Init.CRCPolynomial     = 7U;
    s_hspi3.Init.CRCLength         = SPI_CRC_LENGTH_DATASIZE;
    s_hspi3.Init.NSSPMode          = SPI_NSS_PULSE_DISABLE;

    HAL_SPI_Init(&s_hspi3);
}

/**
 * Lee un fragmento SPI desde BlueNRG-MS si IRQ (PE6) está activo y acumula
 * bytes hasta completar un paquete HCI_EVENT_PKT completo.
 * Devuelve true cuando hay un paquete HCI completo en (s_rx_buf, s_rx_len).
 */
static bool spi_read_event(uint16_t *out_len)
{
    if (!irq_is_high())
    {
        return false;
    }

    uint8_t tx_hdr[BNRG_HEADER_SIZE] = {BNRG_READ_CMD, 0x00, 0x00, 0x00, 0x00};
    uint8_t rx_hdr[BNRG_HEADER_SIZE] = {0};

    cs_low();
    delay_us_approx(2U);

    if (HAL_SPI_TransmitReceive(&s_hspi3, tx_hdr, rx_hdr, BNRG_HEADER_SIZE, BNRG_SPI_TIMEOUT_MS) != HAL_OK)
    {
        cs_high();
        return false;
    }

    if (rx_hdr[0] != BNRG_READY_STATE)
    {
        cs_high();
        return false;
    }

    uint16_t avail = (uint16_t)rx_hdr[3] | ((uint16_t)rx_hdr[4] << 8);
    if (avail == 0U)
    {
        cs_high();
        return false;
    }

    uint16_t space = (uint16_t)(sizeof(s_rx_buf) - s_rx_len);
    uint16_t to_read = (avail < space) ? avail : space;
    uint8_t dummy = 0xFFU;

    for (uint16_t i = 0U; i < to_read; ++i)
    {
        uint8_t byte = 0U;
        if (HAL_SPI_TransmitReceive(&s_hspi3, &dummy, &byte, 1U, BNRG_SPI_TIMEOUT_MS) != HAL_OK)
        {
            break;
        }
        s_rx_buf[s_rx_len++] = byte;
    }

    cs_high();
    delay_us_approx(2U);

    /* Verificar si el paquete HCI está completo */
    if (s_rx_len == 0U)
    {
        return false;
    }

    if (s_rx_buf[0] != HCI_EVENT_PKT)
    {
        /* Descartar trama inesperada */
        s_rx_len = 0U;
        return false;
    }

    if (s_rx_len >= 3U)
    {
        uint16_t expected = (uint16_t)3U + (uint16_t)s_rx_buf[2];
        if (s_rx_len >= expected)
        {
            *out_len = expected;
            return true;
        }
    }

    return false;
}

static bool spi_write_packet(const uint8_t *data, uint16_t len)
{
    uint32_t start = HAL_GetTick();
    uint8_t tx_hdr[BNRG_HEADER_SIZE] = {BNRG_WRITE_CMD, 0x00, 0x00, 0x00, 0x00};
    uint8_t rx_hdr[BNRG_HEADER_SIZE] = {0};

    while ((HAL_GetTick() - start) < BNRG_WRITE_TIMEOUT_MS)
    {
        cs_low();
        delay_us_approx(2U);

        if (HAL_SPI_TransmitReceive(&s_hspi3, tx_hdr, rx_hdr, BNRG_HEADER_SIZE, BNRG_SPI_TIMEOUT_MS) != HAL_OK)
        {
            cs_high();
            HAL_Delay(1U);
            continue;
        }

        uint16_t wr_buf = (uint16_t)rx_hdr[1] | ((uint16_t)rx_hdr[2] << 8);
        if ((rx_hdr[0] == BNRG_READY_STATE) && (wr_buf >= len))
        {
            HAL_StatusTypeDef st = HAL_SPI_Transmit(&s_hspi3, (uint8_t *)data, len, BNRG_SPI_TIMEOUT_MS);
            cs_high();
            delay_us_approx(2U);
            return (st == HAL_OK);
        }

        cs_high();
        delay_us_approx(50U);
    }

    return false;
}

static void consume_rx_packet(uint16_t pkt_len)
{
    if (pkt_len < s_rx_len)
    {
        memmove(s_rx_buf, &s_rx_buf[pkt_len], (size_t)(s_rx_len - pkt_len));
        s_rx_len = (uint16_t)(s_rx_len - pkt_len);
    }
    else
    {
        s_rx_len = 0U;
    }
}

bool ble_transport_init(ble_hci_evt_cb_t evt_cb)
{
    s_evt_cb = evt_cb;
    s_in_hci_req = false;
    s_evt_q_head = 0U;
    s_evt_q_tail = 0U;
    s_evt_q_count = 0U;
    s_rx_len = 0U;

    ble_hw_init();

    /* Reset hardware del módulo SPBTLE-RF */
    cs_high();
    HAL_GPIO_WritePin(BLE_RESET_GPIO_PORT, BLE_RESET_PIN, GPIO_PIN_RESET);
    HAL_Delay(5U);
    HAL_GPIO_WritePin(BLE_RESET_GPIO_PORT, BLE_RESET_PIN, GPIO_PIN_SET);

    /* Esperar a que BlueNRG-MS active IRQ con el evento inicial */
    uint32_t start = HAL_GetTick();
    while (!irq_is_high())
    {
        if ((HAL_GetTick() - start) >= BNRG_RESET_TIMEOUT_MS)
        {
            return false;
        }
    }

    /* Drenar evento inicial EVT_BLUE_HAL_INITIALIZED */
    start = HAL_GetTick();
    while (irq_is_high() && ((HAL_GetTick() - start) < 100U))
    {
        uint16_t pkt_len = 0U;
        if (spi_read_event(&pkt_len))
        {
            consume_rx_packet(pkt_len);
            break;
        }
        HAL_Delay(1U);
    }

    return true;
}

void ble_transport_poll(void)
{
    if (s_in_hci_req)
    {
        return;
    }

    /* Primero drenar eventos asíncronos encolados durante hci_send_req */
    hci_evt_slot_t slot;
    while (queue_pop(&slot))
    {
        if (s_evt_cb != NULL)
        {
            s_evt_cb(slot.data, slot.len);
        }
    }

    /* Luego leer cualquier evento nuevo pendiente en el SPBTLE-RF */
    uint8_t max_reads = 8U;
    while (irq_is_high() && (max_reads-- > 0U))
    {
        uint16_t pkt_len = 0U;
        if (spi_read_event(&pkt_len))
        {
            uint8_t local_pkt[HCI_EVT_MAX_LEN];
            uint16_t copy_len = (pkt_len > HCI_EVT_MAX_LEN) ? HCI_EVT_MAX_LEN : pkt_len;
            memcpy(local_pkt, s_rx_buf, copy_len);
            consume_rx_packet(pkt_len);

            if (s_evt_cb != NULL)
            {
                s_evt_cb(local_pkt, copy_len);
            }
        }
        else
        {
            break;
        }
    }
}

/**
 * Implementación de hci_send_req() requerida por BlueNRG-MS ble_core.
 */
int32_t hci_send_req(struct hci_request *r, uint8_t async)
{
    if ((r == NULL) || (r->clen > 255U))
    {
        return -1;
    }

    uint16_t opcode = cmd_opcode_pack(r->ogf, r->ocf);
    uint8_t cmd_buf[4U + 255U];
    cmd_buf[0] = HCI_COMMAND_PKT;
    cmd_buf[1] = (uint8_t)(opcode & 0xFFU);
    cmd_buf[2] = (uint8_t)((opcode >> 8) & 0xFFU);
    cmd_buf[3] = (uint8_t)r->clen;
    if ((r->clen > 0U) && (r->cparam != NULL))
    {
        memcpy(&cmd_buf[4], r->cparam, r->clen);
    }

    s_in_hci_req = true;

    if (!spi_write_packet(cmd_buf, (uint16_t)(4U + r->clen)))
    {
        s_in_hci_req = false;
        return -1;
    }

    if (async)
    {
        s_in_hci_req = false;
        return 0;
    }

    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < BNRG_CMD_TIMEOUT_MS)
    {
        uint16_t pkt_len = 0U;
        if (!spi_read_event(&pkt_len))
        {
            delay_us_approx(50U);
            continue;
        }

        uint8_t evt_code = s_rx_buf[1];
        uint8_t plen     = s_rx_buf[2];
        const uint8_t *payload = &s_rx_buf[3];

        if ((evt_code == EVT_CMD_COMPLETE) && (plen >= 3U))
        {
            uint16_t resp_op = (uint16_t)payload[1] | ((uint16_t)payload[2] << 8);
            if (resp_op == opcode)
            {
                if ((r->rparam != NULL) && (r->rlen > 0U))
                {
                    uint16_t avail = (uint16_t)(plen - 3U);
                    uint16_t copy_len = (avail < r->rlen) ? avail : r->rlen;
                    memcpy(r->rparam, &payload[3], copy_len);
                }
                consume_rx_packet(pkt_len);
                s_in_hci_req = false;
                return 0;
            }
        }
        else if ((evt_code == EVT_CMD_STATUS) && (plen >= 4U))
        {
            uint16_t resp_op = (uint16_t)payload[2] | ((uint16_t)payload[3] << 8);
            if (resp_op == opcode)
            {
                uint8_t status = payload[0];
                if ((r->event == 0U) || (r->event == EVT_CMD_STATUS) || (status != 0U))
                {
                    if ((r->rparam != NULL) && (r->rlen > 0U))
                    {
                        *((uint8_t *)r->rparam) = status;
                    }
                    consume_rx_packet(pkt_len);
                    s_in_hci_req = false;
                    return 0;
                }
                consume_rx_packet(pkt_len);
                continue;
            }
        }
        else if ((r->event != 0U) && (evt_code == r->event))
        {
            if ((r->rparam != NULL) && (r->rlen > 0U))
            {
                uint16_t copy_len = (plen < r->rlen) ? plen : r->rlen;
                memcpy(r->rparam, payload, copy_len);
            }
            consume_rx_packet(pkt_len);
            s_in_hci_req = false;
            return 0;
        }

        /* Evento asíncrono: encolar para ble_transport_poll() */
        queue_push(s_rx_buf, pkt_len);
        consume_rx_packet(pkt_len);
    }

    s_in_hci_req = false;
    return -1;
}

int hci_reset(void)
{
    struct hci_request rq;
    uint8_t status = 0xFFU;

    memset(&rq, 0, sizeof(rq));
    rq.ogf    = OGF_HOST_CTL;
    rq.ocf    = OCF_RESET;
    rq.rparam = &status;
    rq.rlen   = 1U;

    if (hci_send_req(&rq, 0U) < 0)
    {
        return -1;
    }
    return (int)status;
}

int hci_le_set_scan_resp_data(uint8_t length, const uint8_t data[])
{
    struct hci_request rq;
    le_set_scan_response_data_cp cp;
    uint8_t status = 0xFFU;

    memset(&cp, 0, sizeof(cp));
    cp.length = (length > 31U) ? 31U : length;
    if ((cp.length > 0U) && (data != NULL))
    {
        memcpy(cp.data, data, cp.length);
    }

    memset(&rq, 0, sizeof(rq));
    rq.ogf    = OGF_LE_CTL;
    rq.ocf    = OCF_LE_SET_SCAN_RESPONSE_DATA;
    rq.cparam = &cp;
    rq.clen   = LE_SET_SCAN_RESPONSE_DATA_CP_SIZE;
    rq.rparam = &status;
    rq.rlen   = 1U;

    if (hci_send_req(&rq, 0U) < 0)
    {
        return -1;
    }
    return (int)status;
}
