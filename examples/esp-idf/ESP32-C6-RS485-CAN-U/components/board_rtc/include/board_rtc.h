#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "esp_err.h"

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t weekday;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    bool oscillator_stopped;
    bool stopped;
    bool calendar_valid;
    uint8_t registers[11];
} board_datetime_t;

// The caller owns the I2C bus and keeps it available for the RTC.
esp_err_t board_rtc_start(i2c_master_bus_handle_t bus, uint32_t frequency_hz);
esp_err_t board_rtc_read(board_datetime_t *datetime);
esp_err_t board_rtc_set(const board_datetime_t *datetime);
const char *board_rtc_startup_action(void);
void board_datetime_format(const board_datetime_t *datetime, char *buffer, size_t size);
