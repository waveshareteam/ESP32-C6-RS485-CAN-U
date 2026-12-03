idf_component_register(
    SRCS "rs485_echo.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_uart
)
