/* SPDX-License-Identifier: Apache-2.0 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "rtc_web.h"
#include "board_rtc.h"
#include "board_time.h"
#include "cJSON.h"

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

static esp_err_t clock_handler(httpd_req_t *request)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return send_json(request, NULL);
    }
    board_datetime_t rtc = {0};
    const esp_err_t rtc_error = board_rtc_read(&rtc);
    const bool rtc_read_ok = rtc_error == ESP_OK;
    const bool rtc_valid = rtc_read_ok && rtc.calendar_valid && !rtc.oscillator_stopped && !rtc.stopped;
    char rtc_text[32] = "";
    if (rtc_read_ok) {
        snprintf(rtc_text, sizeof(rtc_text), "%04u-%02u-%02uT%02u:%02u:%02u",
                 (unsigned)rtc.year, rtc.month, rtc.day, rtc.hour, rtc.minute, rtc.second);
    }
    cJSON_AddBoolToObject(root, "rtcReadOk", rtc_read_ok);
    cJSON_AddStringToObject(root, "rtcStartupAction", board_rtc_startup_action());
    cJSON_AddStringToObject(root, "rtcReadError", esp_err_to_name(rtc_error));
    cJSON_AddBoolToObject(root, "rtcCalendarValid", rtc_read_ok && rtc.calendar_valid);
    cJSON_AddBoolToObject(root, "rtcOscillatorStopped", rtc.oscillator_stopped);
    cJSON_AddBoolToObject(root, "rtcStopped", rtc.stopped);
    cJSON_AddBoolToObject(root, "rtcValid", rtc_valid);
    cJSON_AddStringToObject(root, "rtc", rtc_text);
    cJSON_AddNumberToObject(root, "rtcWeekday", rtc.weekday);
    char registers[33] = "";
    if (rtc_read_ok) {
        for (unsigned i = 0; i < sizeof(rtc.registers); ++i) {
            snprintf(registers + i * 3, sizeof(registers) - i * 3, "%02X%s", rtc.registers[i], i == 10 ? "" : " ");
        }
    }
    cJSON_AddStringToObject(root, "rtcRegisters", registers);
    board_time_status_t clock;
    board_time_get_status(&clock);
    cJSON_AddStringToObject(root, "timeSource", clock.source);
    cJSON_AddStringToObject(root, "timeError", esp_err_to_name(clock.last_error));
    cJSON_AddStringToObject(root, "lastSync", clock.last_sync_rtc);
    return send_json(request, root);
}

static esp_err_t browser_time_handler(httpd_req_t *request)
{
    char body[32];
    if (request->content_len <= 0 || request->content_len >= sizeof(body)) {
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Expected UTC epoch seconds");
    }
    size_t used = 0;
    while (used < request->content_len) {
        int count = httpd_req_recv(request, body + used, request->content_len - used);
        if (count <= 0) {
            return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Incomplete time request");
        }
        used += (size_t)count;
    }
    body[used] = '\0';
    for (size_t i = 0; i < used; ++i) {
        if (body[i] < '0' || body[i] > '9') {
            return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Expected UTC epoch seconds");
        }
    }
    char *end;
    errno = 0;
    const long long epoch = strtoll(body, &end, 10);
    if (errno != 0 || *end != '\0' || epoch < 1577836800LL || epoch > 3155759999LL) {
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Supported years: 2020..2069");
    }
    const esp_err_t err = board_time_set_from_browser((time_t)epoch);
    if (err != ESP_OK) {
        return httpd_resp_send_err(request, err == ESP_ERR_INVALID_ARG ? HTTPD_400_BAD_REQUEST :
                                   HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
    }
    cJSON *root = cJSON_CreateObject();
    if (root != NULL) {
        cJSON_AddBoolToObject(root, "ok", true);
    }
    return send_json(request, root);
}

const httpd_uri_t rtc_web_handlers[] = {
    {.uri = "/api/status", .method = HTTP_GET, .handler = clock_handler},
    {.uri = "/api/time", .method = HTTP_POST, .handler = browser_time_handler},
};

const size_t rtc_web_handler_count = sizeof(rtc_web_handlers) / sizeof(rtc_web_handlers[0]);

esp_err_t rtc_web_init(void)
{
    return board_time_init();
}
