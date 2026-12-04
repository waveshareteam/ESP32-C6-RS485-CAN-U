/* SPDX-License-Identifier: Apache-2.0 */
#include "BoardRtc.h"

#include <Arduino.h>
#include <RtcDrv.hpp>
#include <Wire.h>
#include <ctime>

#include "BoardConfig.h"

namespace {
constexpr int YearOffset = 1970;  // Keep the same register layout as the ESP-IDF example.
constexpr int UtcOffsetSeconds = 8 * 60 * 60;
constexpr uint8_t Control1 = 0x00;
constexpr uint8_t Seconds = 0x04;
constexpr uint8_t Control24HourRunning = 0x01;

struct RtcStatus {
  uint8_t registers[11] = {};
  tm calendar = {};
  bool calendarValid = false;
  bool oscillatorStopped = false;
  bool stopped = false;

  bool valid() const {
    return calendarValid && !oscillatorStopped && !stopped;
  }
};

class BoardClock : public SensorPCF85063 {
 public:
  int readClock(RtcStatus &status) {
    const int error = readRegBuff(Control1, status.registers, sizeof(status.registers));
    if (error != SENSOR_OK) {
      return error;
    }
    const uint8_t *raw = status.registers + Seconds;
    const bool mode12Hour = status.registers[0] & 0x02;
    status.oscillatorStopped = raw[0] & 0x80;
    status.stopped = status.registers[0] & 0x20;

    const uint8_t seconds = raw[0] & 0x7F;
    const uint8_t minutes = raw[1] & 0x7F;
    const uint8_t hours = raw[2] & (mode12Hour ? 0x1F : 0x3F);
    const uint8_t day = raw[3] & 0x3F;
    const uint8_t weekday = raw[4] & 0x07;
    const uint8_t month = raw[5] & 0x1F;
    const int year = YearOffset + BCD2DEC(raw[6]);

    tm &date = status.calendar;
    date.tm_sec = BCD2DEC(seconds);
    date.tm_min = BCD2DEC(minutes);
    date.tm_hour = BCD2DEC(hours);
    date.tm_mday = BCD2DEC(day);
    date.tm_wday = weekday;
    date.tm_mon = BCD2DEC(month) - 1;
    date.tm_year = year - 1900;
    const bool hourValid = mode12Hour ? date.tm_hour >= 1 && date.tm_hour <= 12 : date.tm_hour <= 23;
    if (mode12Hour) {
      date.tm_hour = (date.tm_hour % 12) + (raw[2] & 0x20 ? 12 : 0);
    }

    status.calendarValid =
      validBcd(seconds) && validBcd(minutes) && validBcd(hours) && validBcd(day) &&
      validBcd(month) && validBcd(raw[6]) && hourValid && date.tm_sec <= 59 &&
      date.tm_min <= 59 && weekday <= 6 && date.tm_mon >= 0 && date.tm_mon < 12 &&
      date.tm_mday >= 1 && date.tm_mday <= getDaysInMonth(date.tm_mon + 1, year);
    return SENSOR_OK;
  }

  bool writeClock(const tm &date) {
    uint8_t calendar[] = {
      DEC2BCD(date.tm_sec), DEC2BCD(date.tm_min), DEC2BCD(date.tm_hour),
      DEC2BCD(date.tm_mday), DEC2BCD(date.tm_wday), DEC2BCD(date.tm_mon + 1),
      DEC2BCD(date.tm_year + 1900 - YearOffset),
    };
    return writeReg(Control1, Control24HourRunning) == SENSOR_OK &&
           writeRegBuff(Seconds, calendar, sizeof(calendar)) == SENSOR_OK;
  }

 private:
  // SensorLib's default initialization changes hour format and starts the RTC.
  // Preserve the existing register state until the caller decides to set the clock.
  bool initImpl(uint8_t) override {
    return true;
  }

  static bool validBcd(uint8_t value) {
    return (value & 0x0F) <= 9 && (value >> 4) <= 9;
  }
};

BoardClock clockDevice;
const char *startupAction = "read-failed";
const char *timeSource = "rtc";
const char *timeError = "";
char lastSync[24] = "";

bool matches(const tm &first, const tm &second) {
  return first.tm_year == second.tm_year && first.tm_mon == second.tm_mon &&
         first.tm_mday == second.tm_mday && first.tm_hour == second.tm_hour &&
         first.tm_min == second.tm_min && first.tm_sec == second.tm_sec &&
         first.tm_wday == second.tm_wday;
}

bool setAndVerify(time_t localSeconds, const tm &date, tm &readback) {
  if (!clockDevice.writeClock(date)) {
    return false;
  }
  RtcStatus status;
  if (clockDevice.readClock(status) != SENSOR_OK || !status.valid()) {
    return false;
  }
  readback = status.calendar;
  tm next = {};
  ++localSeconds;
  return matches(readback, date) ||
         (gmtime_r(&localSeconds, &next) && matches(readback, next));
}
}

namespace BoardRtc {
void begin() {
  if (!Wire.begin(Board::RtcSda, Board::RtcScl, Board::RtcClock)) {
    Serial.println("RTC I2C start failed");
    return;
  }
  Wire.setTimeOut(50);
  Wire.setTimeout(50);
  if (!clockDevice.begin(Wire)) {
    Serial.println("RTC driver initialization failed");
    return;
  }
  clockDevice.setAck(false);

  RtcStatus initial;
  const int error = clockDevice.readClock(initial);
  if (error != SENSOR_OK) {
    Serial.printf("RTC read failed: %d\n", error);
    return;
  }
  if (!initial.calendarValid || initial.oscillatorStopped) {
    // Allow the oscillator to stabilize after complete power loss.
    delay(2200);
    constexpr time_t baseline = 0;
    tm date = {};
    tm verified = {};
    gmtime_r(&baseline, &date);
    startupAction = setAndVerify(baseline, date, verified) ? "initialized-1970" : "initialization-failed";
  } else {
    startupAction = "retained";
  }
  Serial.printf("RTC startup: %s\n", startupAction);
}

void appendStatus(JsonDocument &json) {
  RtcStatus state;
  const int error = clockDevice.readClock(state);
  const bool readOk = error == SENSOR_OK;
  char date[24] = "";
  char registers[33] = "";
  if (readOk) {
    if (state.calendarValid) {
      strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%S", &state.calendar);
    }
    for (unsigned i = 0; i < sizeof(state.registers); ++i) {
      snprintf(registers + i * 3, sizeof(registers) - i * 3, "%02X%s",
               state.registers[i], i + 1 == sizeof(state.registers) ? "" : " ");
    }
  }
  json["rtcReadOk"] = readOk;
  json["rtcReadError"] = readOk ? String("OK") : String(error);
  json["rtcStartupAction"] = startupAction;
  json["rtcCalendarValid"] = state.calendarValid;
  json["rtcOscillatorStopped"] = state.oscillatorStopped;
  json["rtcStopped"] = state.stopped;
  json["rtcValid"] = readOk && state.valid();
  json["rtc"] = String(date);
  json["rtcWeekday"] = state.calendar.tm_wday;
  json["rtcRegisters"] = String(registers);
  json["timeSource"] = timeSource;
  json["timeError"] = timeError;
  json["lastSync"] = lastSync;
}

bool syncFromBrowser(const String &body, JsonDocument &result) {
  if (body.length() != 10) {
    return false;
  }
  uint64_t utcSeconds = 0;
  for (unsigned i = 0; i < body.length(); ++i) {
    const char digit = body[i];
    if (digit < '0' || digit > '9') {
      return false;
    }
    utcSeconds = utcSeconds * 10 + (digit - '0');
  }
  const time_t localSeconds = utcSeconds + UtcOffsetSeconds;
  tm date = {};
  if (!gmtime_r(&localSeconds, &date) || date.tm_year < 120 || date.tm_year > 169) {
    return false;
  }
  tm readback = {};
  const bool written = setAndVerify(localSeconds, date, readback);
  result["ok"] = written;
  timeError = written ? "" : "RTC write or readback failed";
  if (written) {
    timeSource = "browser";
    strftime(lastSync, sizeof(lastSync), "%Y-%m-%d %H:%M:%S", &readback);
    Serial.printf("RTC synchronized: %s (UTC+8)\n", lastSync);
  }
  return true;
}
}
