idf_component_register(
    SRCS "main.c" "can_master.c" "uart_bridge.c" "wifi_bridge.c"
    INCLUDE_DIRS "../Inc"
    REQUIRES driver esp_timer esp_wifi esp_event esp_netif nvs_flash lwip
)
