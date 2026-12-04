idf_component_register(
    SRCS "main.c"
    PRIV_REQUIRES can_echo rs485_echo board_rtc rtc_web wifi_ap esp_driver_gpio esp_driver_uart
                  esp_event esp_netif nvs_flash
)
