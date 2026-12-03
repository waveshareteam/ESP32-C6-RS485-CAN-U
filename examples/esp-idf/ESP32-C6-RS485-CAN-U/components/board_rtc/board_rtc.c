/* SPDX-License-Identifier: Apache-2.0 */
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "board_rtc.h"

static const char *TAG = "board_rtc";

#define RTC_CTRL_1_REG              0x00
#define RTC_SECONDS_REG             0x04
#define RTC_CTRL_1_CAP_SEL          0x01
#define RTC_YEAR_OFFSET             1970
#define RTC_IO_TIMEOUT_MS           1000
#define PCF85063_I2C_ADDRESS         0x51

static i2c_master_dev_handle_t s_rtc_device;
static bool s_rtc_ready;
static SemaphoreHandle_t s_rtc_lock;
static const char *s_rtc_startup_action = "read-failed";

static uint8_t bcd_to_decimal(uint8_t value)
{
    return (uint8_t)(((value >> 4) * 10U) + (value & 0x0FU));
}

static uint8_t decimal_to_bcd(uint8_t value)
{
    return (uint8_t)(((value / 10U) << 4) | (value % 10U));
}

static bool datetime_is_valid(const board_datetime_t *datetime)
{
    if (datetime == NULL || datetime->year < 1970 || datetime->year > 2069 ||
        datetime->month < 1 || datetime->month > 12 || datetime->weekday > 6 ||
        datetime->hour > 23 || datetime->minute > 59 || datetime->second > 59) {
        return false;
    }
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    unsigned maximum = days[datetime->month - 1];
    const unsigned year = datetime->year;
    if (datetime->month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) {
        ++maximum;
    }
    return datetime->day >= 1 && datetime->day <= maximum;
}

static esp_err_t rtc_write_registers(uint8_t start_register, const uint8_t *data, size_t length)
{
    if (!s_rtc_ready || data == NULL || length == 0 || length > 7) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t tx_buffer[8] = {start_register};
    memcpy(&tx_buffer[1], data, length);
    return i2c_master_transmit(s_rtc_device, tx_buffer, length + 1, RTC_IO_TIMEOUT_MS);
}

static esp_err_t rtc_read_registers(uint8_t start_register, uint8_t *data, size_t length)
{
    if (!s_rtc_ready || data == NULL || length == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    return i2c_master_transmit_receive(
        s_rtc_device, &start_register, 1, data, length, RTC_IO_TIMEOUT_MS);
}

static bool rtc_bcd_valid(uint8_t value)
{
    return (value & 0x0FU) <= 9 && (value >> 4) <= 9;
}

static bool rtc_raw_bcd_valid(const uint8_t *raw, bool mode_12h)
{
    return rtc_bcd_valid(raw[0] & 0x7FU) && rtc_bcd_valid(raw[1] & 0x7FU) &&
           rtc_bcd_valid(raw[2] & (mode_12h ? 0x1FU : 0x3FU)) &&
           rtc_bcd_valid(raw[3] & 0x3FU) && (raw[4] & 0x07U) <= 6 &&
           rtc_bcd_valid(raw[5] & 0x1FU) && rtc_bcd_valid(raw[6]);
}

static esp_err_t rtc_initialize(i2c_master_bus_handle_t bus, uint32_t frequency_hz)
{
    if (bus == NULL || frequency_hz == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_rtc_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = PCF85063_I2C_ADDRESS,
        .scl_speed_hz = frequency_hz,
    };
    s_rtc_lock = xSemaphoreCreateMutex();
    if (s_rtc_lock == NULL) {
        return ESP_ERR_NO_MEM;
    }
    esp_err_t err = i2c_master_bus_add_device(bus, &device_config, &s_rtc_device);
    if (err != ESP_OK) {
        vSemaphoreDelete(s_rtc_lock);
        s_rtc_lock = NULL;
        return err;
    }
    /* Register initialization is decided by the chip's OS/calendar state below. */
    s_rtc_ready = true;
    return ESP_OK;
}

esp_err_t board_rtc_read(board_datetime_t *datetime)
{
    if (!s_rtc_ready || datetime == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t registers[11] = {0};
    xSemaphoreTake(s_rtc_lock, portMAX_DELAY);
    esp_err_t err = rtc_read_registers(0x00, registers, sizeof(registers));
    xSemaphoreGive(s_rtc_lock);
    if (err != ESP_OK) {
        return err;
    }
    memcpy(datetime->registers, registers, sizeof(registers));
    const uint8_t *raw = &registers[4];
    const bool mode_12h = (registers[0] & 0x02U) != 0;
    datetime->oscillator_stopped = (raw[0] & 0x80U) != 0;
    datetime->stopped = (registers[0] & 0x20U) != 0;
    datetime->second = bcd_to_decimal(raw[0] & 0x7FU);
    datetime->minute = bcd_to_decimal(raw[1] & 0x7FU);
    datetime->hour = bcd_to_decimal(raw[2] & (mode_12h ? 0x1FU : 0x3FU));
    bool hour_valid = true;
    if (mode_12h) {
        hour_valid = datetime->hour >= 1 && datetime->hour <= 12;
        datetime->hour = (uint8_t)(datetime->hour % 12U + ((raw[2] & 0x20U) ? 12U : 0U));
    }
    datetime->day = bcd_to_decimal(raw[3] & 0x3FU);
    datetime->weekday = raw[4] & 0x07U;
    datetime->month = bcd_to_decimal(raw[5] & 0x1FU);
    datetime->year = (uint16_t)(RTC_YEAR_OFFSET + bcd_to_decimal(raw[6]));
    datetime->calendar_valid = rtc_raw_bcd_valid(raw, mode_12h) && hour_valid && datetime_is_valid(datetime);
    /* Successful I2C reads are displayable even with OS=1 or an unset calendar. */
    return ESP_OK;
}

esp_err_t board_rtc_set(const board_datetime_t *datetime)
{
    if (!s_rtc_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!datetime_is_valid(datetime)) {
        return ESP_ERR_INVALID_ARG;
    }
    /* An explicit time write selects normal 24-hour operation and starts the RTC. */
    const uint8_t control_1 = RTC_CTRL_1_CAP_SEL;
    xSemaphoreTake(s_rtc_lock, portMAX_DELAY);
    esp_err_t err = rtc_write_registers(RTC_CTRL_1_REG, &control_1, 1);
    if (err != ESP_OK) {
        xSemaphoreGive(s_rtc_lock);
        return err;
    }
    const uint8_t raw[7] = {
        decimal_to_bcd(datetime->second),
        decimal_to_bcd(datetime->minute),
        decimal_to_bcd(datetime->hour),
        decimal_to_bcd(datetime->day),
        decimal_to_bcd(datetime->weekday),
        decimal_to_bcd(datetime->month),
        decimal_to_bcd((uint8_t)(datetime->year - RTC_YEAR_OFFSET)),
    };
    err = rtc_write_registers(RTC_SECONDS_REG, raw, sizeof(raw));
    xSemaphoreGive(s_rtc_lock);
    return err;
}

const char *board_rtc_startup_action(void) { return s_rtc_startup_action; }

static esp_err_t rtc_initialize_lost_time(void)
{
    /* PCF85063A oscillator stabilization can take 2 seconds after complete power loss.
       This fixed baseline is never a saved calibration or a browser/network time. */
    vTaskDelay(pdMS_TO_TICKS(2200));
    const board_datetime_t baseline = {
        .year = 1970, .month = 1, .day = 1, .weekday = 4,
        .hour = 0, .minute = 0, .second = 0,
    };
    esp_err_t err = board_rtc_set(&baseline);
    board_datetime_t readback = {0};
    if (err == ESP_OK) err = board_rtc_read(&readback);
    if (err == ESP_OK && (!readback.calendar_valid || readback.oscillator_stopped || readback.stopped)) err = ESP_ERR_INVALID_STATE;
    s_rtc_startup_action = err == ESP_OK ? "initialized-1970" : "initialization-failed";
    return err;
}

void board_datetime_format(const board_datetime_t *datetime, char *buffer, size_t size)
{
    if (datetime == NULL || buffer == NULL || size == 0) {
        return;
    }
    snprintf(buffer, size, "%04u/%02u/%02u Week:%u %02u:%02u:%02u%s",
             (unsigned)datetime->year, datetime->month, datetime->day,
             datetime->weekday, datetime->hour, datetime->minute, datetime->second,
             datetime->oscillator_stopped ? " oscillator-stop" : "");
}

esp_err_t board_rtc_start(i2c_master_bus_handle_t bus, uint32_t frequency_hz)
{
    esp_err_t err = rtc_initialize(bus, frequency_hz);
    if (err != ESP_OK) {
        return err;
    }

    board_datetime_t startup = {0};
    err = board_rtc_read(&startup);
    if (err != ESP_OK) {
        return err;
    }

    if (startup.oscillator_stopped || !startup.calendar_valid) {
        ESP_LOGW(TAG, "RTC time lost; initializing the 1970 baseline.");
        return rtc_initialize_lost_time();
    }
    s_rtc_startup_action = "retained";
    return ESP_OK;
}
