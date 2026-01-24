// protocol_types.h
#pragma once

#include <stdint.h>

// Device IDs (do NOT define DEVICE_OWN_ID here!)
#define DEVICE_WIFI       0x01
#define DEVICE_ESPNOW     0x02
#define DEVICE_DISPLAY    0x03


// Message types
enum msg_type_e {
    MSG_STATUS_UPDATE    = 0x01,
    MSG_TOUCH_EVENT      = 0x02,
    MSG_ESPNOW_COMMAND   = 0x03,
    MSG_ESPNOW_DATA      = 0x04,
    MSG_PEER_MANAGEMENT  = 0x05,
    MSG_ACK              = 0x10,
    MSG_NACK             = 0x11,
    MSG_NOTIFICATION     = 0x20,
};


// Error codes for NACK
enum error_code_e {
    ERR_OK                    = 0x00,
    ERR_INVALID_TARGET        = 0x01,
    ERR_INVALID_SOURCE        = 0x02,
    ERR_UNKNOWN_TYPE          = 0x03,
    ERR_BUSY                  = 0x04,
    ERR_INVALID_DATA          = 0x05,
    ERR_NOT_IMPLEMENTED       = 0x06,
    ERR_PEER_NOT_FOUND        = 0x07,
};

// Binary structures
// Inner packet header (5 bytes)
typedef struct __attribute__((packed)) {
    uint8_t  target;
    uint8_t  source;
    uint8_t  type;
    uint8_t  seq;
    uint8_t  payload_len;
    // payload follows immediately
} packet_header_t;

typedef struct __attribute__((packed)) {
    uint8_t     event_type;
    uint16_t    x;
    uint16_t    y;
    uint32_t    timestamp_ms;
    uint8_t     widget_id[8];
} touch_event_t;

typedef struct __attribute__((packed)) {
    uint8_t     mac[6];
    uint8_t     command_id;
    uint8_t     relay_id;
    uint8_t     value;
    uint8_t     duration_sec;
} espnow_command_t;

typedef struct __attribute__((packed)) {
    uint8_t     mac[6];
    uint8_t     device_type;
    uint8_t     sensor_type;
    int16_t     value_main;
    int16_t     value_secondary;
    uint16_t    battery_mv;
    int8_t      rssi;
    uint8_t     flags;
} espnow_data_t;

// Peer Management (WiFi → ESPNOW)
typedef struct __attribute__((packed)) {
    uint8_t     operation;          // 1=add, 2=remove, 3=update LMK, 4=list request
    uint8_t     mac[6];
    uint8_t     lmk[16];            // only used for add/update
    uint8_t     device_type;        // 0=room, 1=sensor, 2=relay
    char        name[16];           // optional short name (null-terminated)
} peer_mgmt_t;

typedef struct __attribute__((packed)) {
    uint8_t     seq;
    uint8_t     error_code;
} ack_nack_t;

// 6. Notification / Popup (WiFi → Display, ESPNOW → Display)
typedef struct __attribute__((packed)) {
    uint8_t     severity;           // 0=info, 1=warning, 2=error, 3=critical
    uint8_t     duration_sec;       // auto-dismiss after X seconds (0=manual)
    char        title[32];          // short title (null-terminated)
    char        message[128];       // message body (null-terminated)
} notification_t;
// ─────────────────────────────────────────────────────────────────────────────
//                        Helper / Status structures
// ─────────────────────────────────────────────────────────────────────────────

// Compact status summary (can be used inside STATUS_UPDATE binary mode)
typedef struct __attribute__((packed)) {
    uint8_t     room_count;
    uint8_t     online_rooms;
    uint8_t     sensor_count;
    uint8_t     relay_count;
    uint8_t     alerts_active;      // number of current alerts/notifications
    int8_t      avg_rssi;           // average network RSSI
    uint16_t    uptime_minutes;     // system uptime
} system_summary_t;



typedef struct __attribute__((packed)) {
    int16_t temp_min_c;  // e.g., 1800 for 18.00°C
    int16_t temp_max_c;
    uint8_t humid_min_pct;
    uint8_t humid_max_pct;
    uint8_t schedule_count;  // up to 8 daily slots
    struct { uint16_t start_min; uint16_t end_min; } schedules[8];  // Minutes since midnight
    uint8_t flags;  // bit0: enabled, bit1: auto-humid, etc.
} room_program_t;

typedef struct __attribute__((packed)) {
    uint8_t candidate_count;
    struct { uint8_t mac[6]; uint8_t type; } candidates[10];  // Max 10 per scan
} peer_candidates_t;