# interchip_comm - ESP-IDF Component for Inter-Chip Communication

## Overview

The `interchip_comm` component provides a robust, COBS-framed UART-based protocol for reliable communication between multiple ESP32 chips in a multi-chip system. It is designed for scenarios like a three-chip setup:
- **Chip A (Main-WiFi)**: Acts as the central hub, handling WiFi connectivity and coordinating data.
- **Chip B (ESPNOW)**: Manages ESP-NOW peer communication for low-power sensor/relay networks.
- **Chip C (Display)**: Processes touch events and displays notifications/status updates.

Key features include packet framing with COBS, ACK/NACK with automatic retries, sequence numbering, and support for various message types (e.g., touch events, ESP-NOW data, notifications). The component is refactored for reusability across projects, with configurable options via Kconfig for easy adaptation per chip.

This component is built for ESP-IDF v5.2.2 and integrates seamlessly with the VS Code ESP-IDF extension, ensuring a clean, professional, and commercial-product-ready implementation.

## Features
- **COBS Framing**: Reliable packet delimitation without STX/ETX or CRC (COBS ensures framing integrity).
- **Protocol Support**: Header with target/source IDs, message types, sequence numbers, and variable payloads (up to configurable max).
- **ACK/NACK & Retries**: Automatic handling with timeouts and retries for reliable delivery.
- **Configurable via Kconfig**: UART pins, baud rate, device ID, payload size, timeouts, and log levels.
- **Thread-Safe**: Uses FreeRTOS queues for TX and tasks for RX/retry.
- **Callback-Based**: Register custom handlers for received packets.
- **Broadcast Support**: Target ID `0xFF` for broadcasting messages.
- **Unit Tests**: Included for COBS and protocol logic using Unity framework.
- **Message Types**: Predefined for status updates, touch events, ESP-NOW commands/data, notifications, etc. (see `protocol_types.h`).

## Requirements
- ESP-IDF v5.2.2 (or compatible).
- ESP32 hardware with UART connectivity between chips.
- FreeRTOS, driver, esp_timer, and esp_common (required via CMake).

## Installation
1. **Add as a Git Submodule** (Recommended for Reusability):
   - In your project directory:
git submodule add https://github.com/yourusername/interchip_comm.git components/interchip_comm
git commit -m "Added interchip_comm submodule"
text2. **Update CMakeLists.txt**:
- In your project's root `CMakeLists.txt`, add:
list(APPEND EXTRA_COMPONENT_DIRS components/interchip_comm)
text3. **Configure**:
- Run `idf.py menuconfig` to set options like device ID, UART pins, etc.

## Usage
- Include the header: `#include "interchip_comm.h"`
- Initialize: `ESP_ERROR_CHECK(interchip_init());`
- Register callback: `interchip_register_callback(your_callback, NULL);`
- Send packet: `interchip_send(target_id, msg_type, seq, payload, len);`

Example callback in `main.c`:
static void your_callback(uint8_t source, uint8_t type, uint8_t seq, const uint8_t *payload, uint8_t len, void *ctx) {
// Handle based on type
}
text## Testing
- Build and run tests: `idf.py test` (requires pytest-embedded).
- Monitor output for Unity results.

## License
MIT License (or specify your preferred license).

## Contributing
Pull