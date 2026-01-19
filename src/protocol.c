/**
 * protocol.c - COBS-based inter-chip protocol with ACK/retry.
 * 
 * Refactored: Integrated with component API, added retry task.
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"

#include "internal.h"           // For callbacks, globals
#include "cobs.h"
#include "uart_driver.h"        // For uart_send_packet (internal)
#include "protocol_types.h"
#include "config.h"

static const char *TAG = "INTERCHIP_PROTOCOL";

// Globals
static pending_ack_t *pending_list = NULL;
static uint8_t current_seq = 0;
interchip_packet_callback_t user_cb = NULL;
void *user_ctx = NULL;

// ─────────────────────────────────────────────────────────────────────────────
//                          ACK MANAGER
// ─────────────────────────────────────────────────────────────────────────────

void ack_manager_init(void) {
    pending_list = NULL;
    current_seq = (uint8_t)esp_random();
}

void ack_manager_process_ack(uint8_t seq, uint8_t error_code) {
    pending_ack_t **pp = &pending_list;
    while (*pp) {
        if ((*pp)->seq == seq) {
            pending_ack_t *cur = *pp;
            if (error_code == ERR_OK) {
                if (cur->on_success) cur->on_success(seq, cur->user_ctx);
            } else {
                if (cur->on_nack) cur->on_nack(seq, error_code, cur->user_ctx);
            }
            *pp = cur->next;
            free(cur);
            return;
        }
        pp = &(*pp)->next;
    }
}

// Retry task (periodic check for timeouts)
static void ack_retry_task(void *arg) {
    while (1) {
        uint32_t now = esp_timer_get_time() / 1000;

        pending_ack_t **pp = &pending_list;
        while (*pp) {
            pending_ack_t *cur = *pp;
            if (now - cur->last_sent_time_ms > ACK_TIMEOUT_MS) {
                if (cur->retries_left > 0) {
                    cur->retries_left--;
                    cur->last_sent_time_ms = now;
                    uart_send_packet(cur->target_device, cur->msg_type, cur->seq,
                                     cur->payload, cur->payload_len);
                    if (cur->on_timeout) cur->on_timeout(cur->seq, cur->retries_left, cur->user_ctx);
                    pp = &cur->next;
                } else {
                    // Max retries exceeded
                    if (cur->on_timeout) cur->on_timeout(cur->seq, 0, cur->user_ctx);
                    *pp = cur->next;
                    free(cur);
                }
            } else {
                pp = &cur->next;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));  // Check every 100ms
    }
}

void ack_manager_start_retry_task(void) {
    xTaskCreate(ack_retry_task, "ack_retry", 2048, NULL, 5, NULL);
}

// ─────────────────────────────────────────────────────────────────────────────
//                          PACKET HANDLER
// ─────────────────────────────────────────────────────────────────────────────

void protocol_handle_cobs_packet(const uint8_t *encoded, size_t enc_len)
{
    uint8_t decoded[HEADER_SIZE + MAX_PAYLOAD];
    size_t dec_len = cobs_decode(encoded, enc_len, decoded);

    if (dec_len < HEADER_SIZE) {
        ESP_LOGW(TAG, "Invalid decode len: %zu", dec_len);
        return;
    }

    packet_header_t *h = (packet_header_t *)decoded;

    // Drop if not for us (unless broadcast)
    if (h->target != DEVICE_OWN_ID && h->target != 0xFF) return;

    // Ignore self-sent
    if (h->source == DEVICE_OWN_ID) {
        ESP_LOGD(TAG, "Ignoring self-packet (seq=%u)", h->seq);
        return;
    }

    ESP_LOGI(TAG, "RX: from %02X → %02X | type 0x%02X | seq %u | len %u",
             h->source, h->target, h->type, h->seq, h->payload_len);

    // Handle ACK/NACK
    if (h->type == MSG_ACK || h->type == MSG_NACK) {
        if (h->payload_len >= sizeof(ack_nack_t)) {
            const ack_nack_t *ack = (const ack_nack_t *)(decoded + HEADER_SIZE);
            ack_manager_process_ack(ack->seq, ack->error_code);
        }
        return;
    }

    // Forward to user callback
    if (user_cb) {
        user_cb(h->source, h->type, h->seq,
                decoded + HEADER_SIZE, h->payload_len,
                user_ctx);
    } else {
        ESP_LOGW(TAG, "No user callback registered");
    }
}