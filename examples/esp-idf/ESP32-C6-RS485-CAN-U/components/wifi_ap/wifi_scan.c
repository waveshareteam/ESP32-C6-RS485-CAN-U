/* SPDX-License-Identifier: Apache-2.0 */
#include "wifi_scan.h"

#include <stdlib.h>
#include <string.h>

#include "esp_log.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define SCAN_LIMIT 24
#define AP_SERVICE_INTERVAL_MS 180

typedef enum {
    SCAN_IDLE,
    SCAN_RUNNING,
    SCAN_DONE,
    SCAN_ERROR,
} scan_state_t;

typedef struct {
    char ssid[33];
    uint8_t bssid[6];
    uint8_t channel;
    int8_t rssi;
    bool open;
} scan_network_t;

typedef struct {
    scan_state_t state;
    esp_err_t error;
    unsigned channel;
    unsigned progress;
    unsigned total;
    unsigned count;
    scan_network_t networks[SCAN_LIMIT];
} scan_status_t;

static const char *TAG = "wifi_scan";
static SemaphoreHandle_t s_lock;
static scan_status_t s_status;

static int stronger_first(const void *a, const void *b)
{
    const scan_network_t *first = a;
    const scan_network_t *second = b;
    return (int)second->rssi - first->rssi;
}

static void merge_networks(const wifi_ap_record_t *records, uint16_t count)
{
    for (uint16_t n = 0; n < count; ++n) {
        const wifi_ap_record_t *record = &records[n];
        if (record->ssid[0] == 0) {
            continue;
        }
        unsigned index = 0;
        while (index < s_status.count && memcmp(s_status.networks[index].bssid, record->bssid, 6) != 0) {
            ++index;
        }
        if (index == s_status.count) {
            if (s_status.count < SCAN_LIMIT) {
                ++s_status.count;
            } else {
                index = SCAN_LIMIT - 1;
                if (record->rssi <= s_status.networks[index].rssi) {
                    continue;
                }
            }
        }
        scan_network_t *network = &s_status.networks[index];
        memcpy(network->bssid, record->bssid, sizeof(network->bssid));
        memcpy(network->ssid, record->ssid, sizeof(network->ssid) - 1);
        network->ssid[sizeof(network->ssid) - 1] = '\0';
        // Control characters in SSIDs must not be sent to the serial terminal.
        for (char *ch = network->ssid; *ch; ++ch) {
            if ((unsigned char)*ch < 32 || *ch == 127) {
                *ch = '?';
            }
        }
        network->channel = record->primary;
        network->rssi = record->rssi;
        network->open = record->authmode == WIFI_AUTH_OPEN;
        qsort(s_status.networks, s_status.count, sizeof(s_status.networks[0]), stronger_first);
    }
}

static void scan_task(void *arg)
{
    (void)arg;
    wifi_ap_record_t *records = calloc(SCAN_LIMIT, sizeof(*records));
    wifi_country_t country = {0};
    esp_err_t err = records ? esp_wifi_get_country(&country) : ESP_ERR_NO_MEM;
    unsigned first = country.schan;
    unsigned end = first + country.nchan;
    if (end > 15) {
        end = 15;
    }
    if (err == ESP_OK && (first == 0 || first >= end)) {
        err = ESP_ERR_INVALID_STATE;
    }
    if (err == ESP_OK) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_status.total = end - first;
        xSemaphoreGive(s_lock);
        ESP_LOGI(TAG, "Scanning 2.4 GHz, channels %u-%u", first, end - 1);
    }

    for (unsigned channel = first; err == ESP_OK && channel < end; ++channel) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_status.channel = channel;
        xSemaphoreGive(s_lock);

        // Match the relay demo's short channel scan and AP service interval.
        const wifi_scan_config_t config = {
            .channel = channel,
            .scan_type = WIFI_SCAN_TYPE_ACTIVE,
            .scan_time.active = {.min = 25, .max = 50},
            .home_chan_dwell_time = 150,
            .coex_background_scan = true,
        };
        err = esp_wifi_scan_start(&config, true);
        uint16_t count = SCAN_LIMIT;
        if (err == ESP_OK) {
            err = esp_wifi_scan_get_ap_records(&count, records);
        }
        if (err != ESP_OK) {
            if (err == ESP_ERR_WIFI_TIMEOUT) {
                esp_wifi_scan_stop();
            }
            esp_wifi_clear_ap_list();
            break;
        }

        xSemaphoreTake(s_lock, portMAX_DELAY);
        merge_networks(records, count);
        ++s_status.progress;
        xSemaphoreGive(s_lock);
        vTaskDelay(pdMS_TO_TICKS(AP_SERVICE_INTERVAL_MS));
    }
    free(records);

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_status.state = err == ESP_OK ? SCAN_DONE : SCAN_ERROR;
    s_status.error = err;
    s_status.channel = 0;
    const scan_status_t result = s_status;
    xSemaphoreGive(s_lock);

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Scan failed: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "Scan results: %u networks", result.count);
    for (unsigned n = 0; n < result.count; ++n) {
        const scan_network_t *network = &result.networks[n];
        ESP_LOGI(TAG, "SSID=%s | CH=%u | RSSI=%d dBm | %s", network->ssid,
                 (unsigned)network->channel, network->rssi, network->open ? "open" : "secured");
    }
    vTaskDelete(NULL);
}

esp_err_t wifi_ap_scan_init(void)
{
    s_lock = xSemaphoreCreateMutex();
    return s_lock ? ESP_OK : ESP_ERR_NO_MEM;
}

esp_err_t wifi_ap_scan_start(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_status.state == SCAN_RUNNING) {
        xSemaphoreGive(s_lock);
        return ESP_ERR_INVALID_STATE;
    }
    s_status = (scan_status_t){.state = SCAN_RUNNING};
    xSemaphoreGive(s_lock);

    if (xTaskCreate(scan_task, "wifi_scan", 4096, NULL, 3, NULL) != pdPASS) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_status.state = SCAN_ERROR;
        s_status.error = ESP_ERR_NO_MEM;
        xSemaphoreGive(s_lock);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

cJSON *wifi_ap_scan_status_json(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const scan_status_t snapshot = s_status;
    xSemaphoreGive(s_lock);

    static const char *const states[] = {"idle", "scanning", "done", "error"};
    cJSON *root = cJSON_CreateObject();
    cJSON *networks = cJSON_AddArrayToObject(root, "networks");
    if (networks == NULL) {
        cJSON_Delete(root);
        return NULL;
    }
    cJSON_AddStringToObject(root, "state", states[snapshot.state]);
    cJSON_AddStringToObject(root, "error", esp_err_to_name(snapshot.error));
    cJSON_AddNumberToObject(root, "channel", snapshot.channel);
    cJSON_AddNumberToObject(root, "progress", snapshot.progress);
    cJSON_AddNumberToObject(root, "total", snapshot.total);
    cJSON_AddNumberToObject(root, "limit", SCAN_LIMIT);
    for (unsigned i = 0; i < snapshot.count; ++i) {
        const scan_network_t *network = &snapshot.networks[i];
        cJSON *item = cJSON_CreateObject();
        if (item == NULL) {
            cJSON_Delete(root);
            return NULL;
        }
        cJSON_AddStringToObject(item, "ssid", network->ssid);
        cJSON_AddNumberToObject(item, "channel", network->channel);
        cJSON_AddNumberToObject(item, "rssi", network->rssi);
        cJSON_AddBoolToObject(item, "open", network->open);
        cJSON_AddItemToArray(networks, item);
    }
    return root;
}
