idf_component_register(
    SRCS "src/cobs.c" "src/uart_driver.c" "src/protocol.c" "src/interchip_comm.c"
    INCLUDE_DIRS "include"
    REQUIRES driver freertos esp_timer esp_common
)