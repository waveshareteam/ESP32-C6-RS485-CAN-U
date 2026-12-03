idf_component_register(
    SRCS "board_rtc.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_i2c
)
