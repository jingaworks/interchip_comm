/**
 * uart_driver.c
 * Clean COBS-only UART driver for interchip communication.
 * 
 * Refactored for component: uses Kconfig for params, TX queue for non-blocking.
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "esp_log.h"

#include "internal.h"           // For globals, helpers
#include "cobs.h"
#include "protocol_types.h"
#include "config.h"

static const char *TAG = "INTERCHIP_UART";

// TX queue (for non-blocking sends)
static QueueHandle_t tx_queue = NULL;

// RX state
static struct {
    uint8_t buf[HEADER_SIZE + MAX_PAYLOAD + 10];  // Extra for safety
    size_t pos;
} rx_state;

// ─────────────────────────────────────────────────────────────────────────────
//                          INIT
// ─────────────────────────────────────────────────────────────────────────────

esp_err_t uart_driver_init(void)
{
    uart_config_t cfg = {
        .baud_rate   = CONFIG_INTERCHIP_UART_BAUD,
        .data_bits   = UART_DATA_8_BITS,
        .parity      = UART_PARITY_DISABLE,
        .stop_bits   = UART_STOP_BITS_1,
        .flow_ctrl   = UART_HW_FLOWCTRL_DISABLE,
        .source_clk  = UART_SCLK_APB,
    };

    uart_port_t port = (uart_port_t)CONFIG_INTERCHIP_UART_PORT;

    esp_err_t ret = uart_driver_install(port, 2048, 0, 0, NULL, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "uart_driver_install failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = uart_set_pin(port, CONFIG_INTERCHIP_UART_TX_PIN, CONFIG_INTERCHIP_UART_RX_PIN,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (ret != ESP_OK) return ret;

    ret = uart_param_config(port, &cfg);
    if (ret != ESP_OK) return ret;

    rx_state.pos = 0;
    tx_queue = xQueueCreate(10, sizeof(tx_packet_t));
    if (!tx_queue) {
        ESP_LOGE(TAG, "Failed to create TX queue");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "UART ready: port=%d, baud=%d, TX=%d, RX=%d",
             port, cfg.baud_rate, CONFIG_INTERCHIP_UART_TX_PIN, CONFIG_INTERCHIP_UART_RX_PIN);
    return ESP_OK;
}

// ─────────────────────────────────────────────────────────────────────────────
//                          SEND (queued)
// ─────────────────────────────────────────────────────────────────────────────

void uart_send_packet(uint8_t target, uint8_t msg_type, uint8_t seq,
                      const void *payload, uint8_t payload_len)
{
    if (payload_len > MAX_PAYLOAD) {
        ESP_LOGE(TAG, "Payload too large: %u > %d", payload_len, MAX_PAYLOAD);
        return;
    }

    tx_packet_t pkt;
    pkt.header.target = target;
    pkt.header.source = DEVICE_OWN_ID;
    pkt.header.type = msg_type;
    pkt.header.seq = seq;
    pkt.header.payload_len = payload_len;
    if (payload_len > 0 && payload) {
        memcpy(pkt.payload, payload, payload_len);
    }

    if (xQueueSend(tx_queue, &pkt, pdMS_TO_TICKS(10)) != pdTRUE) {
        ESP_LOGW(TAG, "TX queue full, dropping packet");
    }
}

// TX task to process queue
static void uart_tx_task(void *arg)
{
    tx_packet_t pkt;
    uint8_t raw[HEADER_SIZE + MAX_PAYLOAD];
    uint8_t encoded[HEADER_SIZE + MAX_PAYLOAD + 10];  // COBS overhead
    uart_port_t port = (uart_port_t)CONFIG_INTERCHIP_UART_PORT;

    while (1) {
        if (xQueueReceive(tx_queue, &pkt, portMAX_DELAY) == pdTRUE) {
            memcpy(raw, &pkt.header, HEADER_SIZE);
            memcpy(raw + HEADER_SIZE, pkt.payload, pkt.header.payload_len);

            size_t enc_len = cobs_encode(raw, HEADER_SIZE + pkt.header.payload_len, encoded);
            encoded[enc_len++] = 0x00;

            int wr = uart_write_bytes(port, encoded, enc_len);
            if (wr < 0) {
                ESP_LOGE(TAG, "TX failed");
            } else if ((size_t)wr != enc_len) {
                ESP_LOGW(TAG, "Partial TX: %d/%zu", wr, enc_len);
            }
            uart_wait_tx_done(port, pdMS_TO_TICKS(50));
        }
    }
}

void uart_driver_start_tx_task(void)
{
    xTaskCreate(uart_tx_task, "interchip_tx", 2048, NULL, 5, NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
//                          RECEIVE TASK
// ─────────────────────────────────────────────────────────────────────────────

static void uart_rx_task(void *arg)
{
    uint8_t rx[256];
    uart_port_t port = (uart_port_t)CONFIG_INTERCHIP_UART_PORT;

    while (1) {
        int len = uart_read_bytes(port, rx, sizeof(rx), pdMS_TO_TICKS(20));
        if (len <= 0) continue;

        for (int i = 0; i < len; i++) {
            uint8_t b = rx[i];

            if (b == 0x00) {
                // End of COBS packet
                if (rx_state.pos >= HEADER_SIZE) {
                    protocol_handle_cobs_packet(rx_state.buf, rx_state.pos);
                }
                rx_state.pos = 0;
            } else {
                if (rx_state.pos < sizeof(rx_state.buf)) {
                    rx_state.buf[rx_state.pos++] = b;
                } else {
                    ESP_LOGW(TAG, "RX overflow, resetting");
                    rx_state.pos = 0;
                }
            }
        }
    }
}

void uart_driver_start_rx_task(void)
{
    xTaskCreate(uart_rx_task, "interchip_rx", 4096, NULL, 10, NULL);
}