idf_component_register(
    SRCS "rtc_web.c" "board_time.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_http_server
    PRIV_REQUIRES board_rtc
)
