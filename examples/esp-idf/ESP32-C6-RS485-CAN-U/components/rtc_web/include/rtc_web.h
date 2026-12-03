#pragma once

#include "esp_http_server.h"

extern const httpd_uri_t rtc_web_handlers[];
extern const size_t rtc_web_handler_count;

esp_err_t rtc_web_init(void);
