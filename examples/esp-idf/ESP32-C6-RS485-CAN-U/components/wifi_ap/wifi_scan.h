/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include "cJSON.h"
#include "esp_err.h"

esp_err_t wifi_ap_scan_init(void);
esp_err_t wifi_ap_scan_start(void);
cJSON *wifi_ap_scan_status_json(void);
