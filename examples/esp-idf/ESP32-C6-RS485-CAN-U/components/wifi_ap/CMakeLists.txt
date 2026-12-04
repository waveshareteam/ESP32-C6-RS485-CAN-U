idf_component_register(
    SRCS "wifi_ap.c" "wifi_scan.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_http_server
    PRIV_REQUIRES esp_wifi esp_netif esp_timer
    EMBED_TXTFILES "web/index.html" "web/style.css" "web/app.js"
)
