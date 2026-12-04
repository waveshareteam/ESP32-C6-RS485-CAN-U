/* SPDX-License-Identifier: Apache-2.0 */
#include <stdio.h>
#include <string.h>

#include "wifi_ap.h"
#include "wifi_scan.h"
#include "cJSON.h"
#include "esp_check.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"

static const char *TAG = "wifi_ap";
static esp_netif_t *s_ap_netif;
static char s_device_label[48];

extern const unsigned char index_start[] asm("_binary_index_html_start");
extern const unsigned char index_end[] asm("_binary_index_html_end");
extern const unsigned char css_start[] asm("_binary_style_css_start");
extern const unsigned char css_end[] asm("_binary_style_css_end");
extern const unsigned char js_start[] asm("_binary_app_js_start");
extern const unsigned char js_end[] asm("_binary_app_js_end");

static esp_err_t send_asset(httpd_req_t *request, const char *type,
                             const unsigned char *start, const unsigned char *end)
{
    httpd_resp_set_type(request, type);
    httpd_resp_set_hdr(request, "Cache-Control", "no-store, max-age=0");
    return httpd_resp_send(request, (const char *)start, (ssize_t)(end - start - 1));
}

static esp_err_t css_handler(httpd_req_t *request)
{
    return send_asset(request, "text/css; charset=utf-8", css_start, css_end);
}

static esp_err_t js_handler(httpd_req_t *request)
{
    return send_asset(request, "application/javascript; charset=utf-8", js_start, js_end);
}

static esp_err_t send_json(httpd_req_t *request, cJSON *object)
{
    if (object == NULL) {
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }
    char *json = cJSON_PrintUnformatted(object);
    cJSON_Delete(object);
    if (json == NULL) {
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }
    httpd_resp_set_type(request, "application/json; charset=utf-8");
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    esp_err_t err = httpd_resp_sendstr(request, json);
    cJSON_free(json);
    return err;
}

static esp_err_t root_handler(httpd_req_t *request)
{
    return send_asset(request, "text/html; charset=utf-8", index_start, index_end);
}

static esp_err_t wifi_status_handler(httpd_req_t *request)
{
    wifi_config_t ap;
    wifi_sta_list_t stations = {0};
    esp_netif_ip_info_t ip = {0};
    if (esp_wifi_get_config(WIFI_IF_AP, &ap) != ESP_OK ||
        esp_netif_get_ip_info(s_ap_netif, &ip) != ESP_OK ||
        esp_wifi_ap_get_sta_list(&stations) != ESP_OK) {
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Unable to read AP status");
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return send_json(request, NULL);
    }
    char ip_text[16];
    snprintf(ip_text, sizeof(ip_text), IPSTR, IP2STR(&ip.ip));
    char ssid[sizeof(ap.ap.ssid) + 1] = {0};
    memcpy(ssid, ap.ap.ssid, sizeof(ap.ap.ssid));
    cJSON_AddStringToObject(root, "ssid", ssid);
    cJSON_AddStringToObject(root, "deviceLabel", s_device_label);
    cJSON_AddStringToObject(root, "ip", ip_text);
    cJSON_AddNumberToObject(root, "channel", ap.ap.channel);
    cJSON_AddNumberToObject(root, "uptime", esp_timer_get_time() / 1000000);
    cJSON *clients = cJSON_AddArrayToObject(root, "clients");
    if (clients == NULL) {
        cJSON_Delete(root);
        return send_json(request, NULL);
    }
    for (int i = 0; i < stations.num; ++i) {
        cJSON *client = cJSON_CreateObject();
        if (client == NULL) {
            cJSON_Delete(root);
            return send_json(request, NULL);
        }
        char mac[18];
        snprintf(mac, sizeof(mac), MACSTR, MAC2STR(stations.sta[i].mac));
        cJSON_AddStringToObject(client, "mac", mac);
        cJSON_AddNumberToObject(client, "rssi", stations.sta[i].rssi);
        cJSON_AddItemToArray(clients, client);
    }
    return send_json(request, root);
}

static esp_err_t scan_status_handler(httpd_req_t *request)
{
    return send_json(request, wifi_ap_scan_status_json());
}

static esp_err_t scan_start_handler(httpd_req_t *request)
{
    const esp_err_t err = wifi_ap_scan_start();
    if (err == ESP_ERR_INVALID_STATE) {
        httpd_resp_set_status(request, "409 Conflict");
        return httpd_resp_sendstr(request, "A Wi-Fi scan is already running");
    }
    if (err != ESP_OK) {
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
    }
    httpd_resp_set_status(request, "202 Accepted");
    return scan_status_handler(request);
}

static esp_err_t start_http_server(const httpd_uri_t *extra_handlers, size_t extra_count)
{
    const httpd_uri_t handlers[] = {
        {.uri = "/", .method = HTTP_GET, .handler = root_handler},
        {.uri = "/WiFi_Test", .method = HTTP_GET, .handler = root_handler},
        {.uri = "/style.css", .method = HTTP_GET, .handler = css_handler},
        {.uri = "/app.js", .method = HTTP_GET, .handler = js_handler},
        {.uri = "/api/wifi", .method = HTTP_GET, .handler = wifi_status_handler},
        {.uri = "/api/wifi/scan", .method = HTTP_GET, .handler = scan_status_handler},
        {.uri = "/api/wifi/scan", .method = HTTP_POST, .handler = scan_start_handler},
    };
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    const size_t handler_count = sizeof(handlers) / sizeof(handlers[0]);
    config.max_uri_handlers = handler_count + extra_count;
    config.stack_size = 8192;
    config.lru_purge_enable = true;
    httpd_handle_t server;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        return err;
    }
    for (size_t i = 0; i < handler_count + extra_count; ++i) {
        const httpd_uri_t *handler = i < handler_count ? &handlers[i] : &extra_handlers[i - handler_count];
        err = httpd_register_uri_handler(server, handler);
        if (err != ESP_OK) {
            httpd_stop(server);
            return err;
        }
    }
    return ESP_OK;
}

esp_err_t wifi_ap_start(const wifi_ap_settings_t *settings)
{
    ESP_RETURN_ON_FALSE(settings && settings->ssid && settings->password && settings->device_label &&
                        (settings->extra_handler_count == 0 || settings->extra_handlers != NULL),
                        ESP_ERR_INVALID_ARG, TAG, "Missing AP settings");
    ESP_RETURN_ON_FALSE(settings->channel >= 1 && settings->channel <= 14 && settings->max_clients > 0,
                        ESP_ERR_INVALID_ARG, TAG, "Invalid 2.4 GHz channel or client limit");
    const size_t ssid_length = strlen(settings->ssid);
    const size_t password_length = strlen(settings->password);
    wifi_config_t ap = {0};
    ESP_RETURN_ON_FALSE(ssid_length > 0 && ssid_length <= sizeof(ap.ap.ssid) &&
                        password_length >= 8 && password_length < sizeof(ap.ap.password),
                        ESP_ERR_INVALID_ARG, TAG, "Invalid AP SSID or WPA2 password length");
    memcpy(ap.ap.ssid, settings->ssid, ssid_length);
    memcpy(ap.ap.password, settings->password, password_length);
    ap.ap.ssid_len = ssid_length;
    ap.ap.channel = settings->channel;
    ap.ap.max_connection = settings->max_clients;
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;

    s_ap_netif = esp_netif_create_default_wifi_ap();
    ESP_RETURN_ON_FALSE(s_ap_netif != NULL, ESP_FAIL, TAG, "Failed to create AP interface");
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init), TAG, "Wi-Fi initialization failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "Wi-Fi storage setup failed");
    // The station interface is used for scanning only. SoftAP is the only network interface.
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_APSTA), TAG, "Failed to enable AP and scan interfaces");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &ap), TAG, "AP configuration failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "Wi-Fi power-save configuration failed");
    ESP_RETURN_ON_ERROR(wifi_ap_scan_init(), TAG, "Wi-Fi scan initialization failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "AP start failed");
    snprintf(s_device_label, sizeof(s_device_label), "%s", settings->device_label);
    ESP_RETURN_ON_ERROR(start_http_server(settings->extra_handlers, settings->extra_handler_count),
                        TAG, "HTTP server start failed");

    esp_netif_ip_info_t ip;
    ESP_RETURN_ON_ERROR(esp_netif_get_ip_info(s_ap_netif, &ip), TAG, "Unable to read AP IP");
    ESP_LOGI(TAG, "SoftAP %s ready: http://" IPSTR "/", settings->ssid, IP2STR(&ip.ip));
    return ESP_OK;
}
