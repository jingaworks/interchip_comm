#ifndef CONFIG_H
#define CONFIG_H

// Include generated config from sdkconfig.h (Kconfig)
#include <sdkconfig.h>

#define DEVICE_OWN_ID   CONFIG_INTERCHIP_DEVICE_OWN_ID
#define MAX_PAYLOAD     CONFIG_INTERCHIP_MAX_PAYLOAD
#define ACK_TIMEOUT_MS  CONFIG_INTERCHIP_ACK_TIMEOUT_MS
#define MAX_RETRIES     CONFIG_INTERCHIP_MAX_RETRIES

// Log level (map to ESP_LOG_LEVEL if needed; 0=none, 1=error, 2=warn, 3=info, 4=debug)
#define LOG_LEVEL       CONFIG_INTERCHIP_LOG_LEVEL_VALUE

#endif // CONFIG_H