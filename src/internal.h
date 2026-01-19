#ifndef INTERNAL_H
#define INTERNAL_H

#include <stdint.h>
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "protocol_types.h"
#include "interchip_comm.h"  // For callback type
#include <config.h>

// Header size constant
#define HEADER_SIZE 5

// Callback types for ACK (optional, can be NULL)
typedef void (*ack_success_cb_t)(uint8_t seq, void *user_ctx);
typedef void (*ack_timeout_cb_t)(uint8_t seq, uint8_t retries_left, void *user_ctx);
typedef void (*ack_nack_cb_t)(uint8_t seq, uint8_t error_code, void *user_ctx);

// TX packet struct for queue
typedef struct {
    packet_header_t header;
    uint8_t payload[MAX_PAYLOAD];
} tx_packet_t;

// Pending ACK struct (from original protocol.h)
typedef struct pending_ack {
    uint8_t                     seq;
    uint8_t                     target_device;
    uint8_t                     msg_type;
    uint8_t                     payload[MAX_PAYLOAD];
    uint8_t                     payload_len;
    uint32_t                    last_sent_time_ms;
    uint8_t                     retries_left;
    ack_success_cb_t            on_success;
    ack_timeout_cb_t            on_timeout;
    ack_nack_cb_t               on_nack;
    void                       *user_ctx;
    struct pending_ack         *next;
} pending_ack_t;

// Internal functions (declared for src/ files)
esp_err_t uart_driver_init(void);
void uart_driver_start_rx_task(void);
void uart_driver_start_tx_task(void);
void uart_send_packet(uint8_t target, uint8_t msg_type, uint8_t seq,
                      const void *payload, uint8_t payload_len);

void ack_manager_init(void);
void ack_manager_process_ack(uint8_t seq, uint8_t error_code);
void ack_manager_start_retry_task(void);

void protocol_handle_cobs_packet(const uint8_t *encoded, size_t enc_len);

// Globals (extern for sharing between src files)
extern interchip_packet_callback_t user_cb;
extern void *user_ctx;

#endif // INTERNAL_H