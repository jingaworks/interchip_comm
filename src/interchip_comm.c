#include "interchip_comm.h"
#include "internal.h"
#include "esp_log.h"
#include "esp_random.h"
#include "config.h"

esp_err_t interchip_init(void) {
    esp_err_t ret = uart_driver_init();
    if (ret != ESP_OK) return ret;

    ack_manager_init();
    uart_driver_start_tx_task();
    uart_driver_start_rx_task();
    ack_manager_start_retry_task();

    ESP_LOGI("INTERCHIP", "Initialized with ID=0x%02X", DEVICE_OWN_ID);
    return ESP_OK;
}

void interchip_register_callback(interchip_packet_callback_t cb, void *user_ctx_in) {
    user_cb = cb;
    user_ctx = user_ctx_in;
}

void interchip_send(uint8_t target, uint8_t msg_type, uint8_t seq,
                    const void *payload, uint8_t payload_len) {
    if (seq == 0) {
        seq = (uint8_t)esp_random();  // Auto-generate if not provided
    }
    uart_send_packet(target, msg_type, seq, payload, payload_len);
}