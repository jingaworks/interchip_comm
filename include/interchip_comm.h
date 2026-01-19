#ifndef INTERCHIP_COMM_H
#define INTERCHIP_COMM_H

#include <esp_err.h>
#include <stdint.h>
#include "protocol_types.h"  // For msg_type_e, error_code_e, structs

/**
 * @brief Callback type for received valid packets.
 * 
 * @param source_device Source device ID.
 * @param msg_type Message type.
 * @param seq_number Sequence number.
 * @param payload Payload data (may be NULL if payload_len=0).
 * @param payload_len Payload length.
 * @param user_ctx User context passed during registration.
 */
typedef void (*interchip_packet_callback_t)(
    uint8_t source_device,
    uint8_t msg_type,
    uint8_t seq_number,
    const uint8_t *payload,
    uint8_t payload_len,
    void *user_ctx
);

/**
 * @brief Initialize the interchip communication component.
 * 
 * Configures UART based on Kconfig, starts RX task, and initializes ACK manager.
 * 
 * @return ESP_OK on success, error code otherwise.
 */
esp_err_t interchip_init(void);

/**
 * @brief Register a callback for received packets.
 * 
 * The callback will be invoked for valid, non-self packets (after ACK/NACK handling).
 * 
 * @param cb Callback function.
 * @param user_ctx Optional user context.
 */
void interchip_register_callback(interchip_packet_callback_t cb, void *user_ctx);

/**
 * @brief Send a packet to a target device.
 * 
 * Encodes with COBS and sends via UART. Supports broadcast (target=0xFF).
 * 
 * @param target Target device ID (or 0xFF for broadcast).
 * @param msg_type Message type.
 * @param seq Sequence number (auto-generated if 0).
 * @param payload Payload data (NULL if payload_len=0).
 * @param payload_len Payload length (max INTERCHIP_MAX_PAYLOAD).
 */
void interchip_send(uint8_t target, uint8_t msg_type, uint8_t seq,
                    const void *payload, uint8_t payload_len);

// Convenience macro for notifications (optional)
#define INTERCHIP_SEND_NOTIFY(target, severity, duration, title, msg) do { \
    notification_t n = { .severity = severity, .duration_sec = duration, \
                         .title = title, .message = msg }; \
    interchip_send(target, MSG_NOTIFICATION, 0, &n, sizeof(n)); \
} while(0)

#endif // INTERCHIP_COMM_H