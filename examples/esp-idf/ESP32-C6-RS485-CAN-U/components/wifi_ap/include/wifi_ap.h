#pragma once

#include <stdint.h>
#include "esp_http_server.h"

typedef struct {
    const char *ssid;
    const char *password;
    const char *device_label;
    uint8_t channel;
    uint8_t max_clients;
    // Optional app routes, for example the RTC status and calibration handlers.
    const httpd_uri_t *extra_handlers;
    size_t extra_handler_count;
} wifi_ap_settings_t;

// Initialize NVS, esp-netif and the default event loop in the application first.
esp_err_t wifi_ap_start(const wifi_ap_settings_t *settings);
