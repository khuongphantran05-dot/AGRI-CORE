/**
 * @file    app_main_esp32s3.c
 * @brief   AGRI-CORE Telemetry Co-Processor Firmware (ESP32-S3-WROOM-2-N32R16V).
 *          - Receives CRC-16 binary telemetry frames from STM32H563 over UART/SPI
 *          - Buffers up to 256 packets in static offline ring buffer during Wi-Fi outage
 *          - Drives D608 (Wi-Fi Green IO1), D609 (BLE Blue IO2), reads SW601 (IO4)
 *          - Completely decoupled from real-time safety: Wi-Fi hang NEVER affects irrigation!
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "../core/agricore_link_proto.h"
#include "../stm32h563/board_pinmux.h"

#define ESP_OFFLINE_RING_CAP    (256U)
#define ESP_EXPECTED_FRAME_LEN  (40U)  /* 8-byte header+CRC + 32-byte telemetry payload */

typedef struct {
    agri_telemetry_pkt_t items[ESP_OFFLINE_RING_CAP];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
    uint32_t crc_error_count;
    uint32_t rx_valid_count;
} esp_telemetry_ring_t;

static esp_telemetry_ring_t g_ring;
static uint8_t  g_rx_buf[AGRI_LINK_MAX_FRAME];
static size_t   g_rx_pos = 0U;

/* Platform callbacks (ESP-IDF UART/MQTT/GPIO bindings) */
extern bool esp_bsp_wifi_connected(void);
extern bool esp_bsp_mqtt_publish_telemetry(const agri_telemetry_pkt_t *pkt);
extern void esp_bsp_gpio_write(int gpio_num, bool high);

void esp_app_init(void)
{
    memset(&g_ring, 0, sizeof(g_ring));
    g_rx_pos = 0U;
    esp_bsp_gpio_write(ESP_PIN_LED_WIFI, false);
    esp_bsp_gpio_write(ESP_PIN_LED_BLE,  false);
}

static void ring_push_overwrite(const agri_telemetry_pkt_t *pkt)
{
    g_ring.items[g_ring.head] = *pkt;
    g_ring.head = (uint16_t)((g_ring.head + 1U) % ESP_OFFLINE_RING_CAP);
    if (g_ring.count < ESP_OFFLINE_RING_CAP) {
        g_ring.count++;
    } else {
        /* Buffer full: advance tail (drop oldest) */
        g_ring.tail = (uint16_t)((g_ring.tail + 1U) % ESP_OFFLINE_RING_CAP);
    }
}

/** Byte-by-byte stream parser for STM32H563 USART6 link (safe against framing slip) */
void esp_app_on_uart_byte(uint8_t byte)
{
    if (g_rx_pos == 0U) {
        if (byte == AGRI_LINK_SYNC0) { g_rx_buf[g_rx_pos++] = byte; }
        return;
    }
    if (g_rx_pos == 1U) {
        if (byte == AGRI_LINK_SYNC1) {
            g_rx_buf[g_rx_pos++] = byte;
        } else {
            g_rx_pos = (byte == AGRI_LINK_SYNC0) ? 1U : 0U;
        }
        return;
    }

    if (g_rx_pos < ESP_EXPECTED_FRAME_LEN) {
        g_rx_buf[g_rx_pos++] = byte;
    }

    if (g_rx_pos == ESP_EXPECTED_FRAME_LEN) {
        uint16_t seq = 0U;
        agri_telemetry_pkt_t pkt;
        if (agri_link_decode_telemetry(g_rx_buf, ESP_EXPECTED_FRAME_LEN, &seq, &pkt)) {
            g_ring.rx_valid_count++;
            ring_push_overwrite(&pkt);
        } else {
            g_ring.crc_error_count++;
        }
        g_rx_pos = 0U;
    }
}

/** Flush queued offline packets whenever Wi-Fi/MQTT link is up */
void esp_app_telemetry_flush_task(void)
{
    bool wifi_up = esp_bsp_wifi_connected();
    esp_bsp_gpio_write(ESP_PIN_LED_WIFI, wifi_up);

    while (wifi_up && g_ring.count > 0U) {
        const agri_telemetry_pkt_t *oldest = &g_ring.items[g_ring.tail];
        if (!esp_bsp_mqtt_publish_telemetry(oldest)) {
            break; /* Retry next cycle; keep packet safely in ring buffer */
        }
        g_ring.tail = (uint16_t)((g_ring.tail + 1U) % ESP_OFFLINE_RING_CAP);
        g_ring.count--;
    }
}
