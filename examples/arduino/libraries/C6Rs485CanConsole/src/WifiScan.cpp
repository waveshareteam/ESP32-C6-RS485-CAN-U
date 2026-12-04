/* SPDX-License-Identifier: Apache-2.0 */
#include "WifiScan.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <algorithm>
#include <cstring>

namespace {
constexpr uint8_t ScanLimit = 24;
constexpr uint32_t ChannelPause = 180;
constexpr uint32_t ScanTimeout = 2500;

enum class ScanState { Idle, Scanning, Done, Error };
constexpr const char *StateNames[] = {"idle", "scanning", "done", "error"};

struct ScanNetwork {
  char ssid[33];
  uint8_t bssid[6];
  int32_t rssi;
  uint8_t channel;
  bool open;
};

ScanState state = ScanState::Idle;
const char *error = "";
ScanNetwork networks[ScanLimit];
uint8_t count = 0;
uint8_t channel = 0;
uint8_t total = 0;
uint8_t progress = 0;
bool channelRunning = false;
uint32_t lastChannelDone = 0;

void mergeNetwork(int16_t row) {
  String ssid = WiFi.SSID(row);
  const uint8_t *bssid = WiFi.BSSID(row);
  if (ssid.isEmpty() || !bssid) {
    return;
  }
  const int32_t rssi = WiFi.RSSI(row);
  auto *end = networks + count;
  auto *entry = std::find_if(networks, end, [bssid](const ScanNetwork &candidate) {
    return memcmp(candidate.bssid, bssid, sizeof(candidate.bssid)) == 0;
  });
  if (entry == end) {
    if (count < ScanLimit) {
      ++count;
    } else {
      entry = end - 1;
      if (rssi <= entry->rssi) {
        return;
      }
    }
  }
  ssid.toCharArray(entry->ssid, sizeof(entry->ssid));
  for (char *ch = entry->ssid; *ch; ++ch) {
    const uint8_t byte = *ch;
    if (byte < 32 || byte == 127) {
      *ch = '?';
    }
  }
  memcpy(entry->bssid, bssid, sizeof(entry->bssid));
  entry->rssi = rssi;
  entry->channel = WiFi.channel(row);
  entry->open = WiFi.encryptionType(row) == WIFI_AUTH_OPEN;
  std::sort(networks, networks + count, [](const ScanNetwork &a, const ScanNetwork &b) {
    return a.rssi > b.rssi;
  });
}

void finishScan(const char *reason) {
  state = reason ? ScanState::Error : ScanState::Done;
  error = reason ? reason : "";
  channelRunning = false;
  channel = 0;
  WiFi.scanDelete();
  if (reason) {
    Serial.printf("Wi-Fi scan failed: %s\n", reason);
    return;
  }
  Serial.printf("Wi-Fi scan: %u networks\n", count);
  for (unsigned i = 0; i < count; ++i) {
    const ScanNetwork &network = networks[i];
    Serial.printf("SSID=%s | CH=%u | RSSI=%ld dBm | %s\n", network.ssid,
                  network.channel, (long)network.rssi, network.open ? "open" : "secured");
  }
}
}

namespace NearbyScan {
bool start() {
  if (state == ScanState::Scanning) {
    return false;
  }
  count = 0;
  progress = 0;
  total = 0;
  error = "";
  wifi_country_t country = {};
  if (esp_wifi_get_country(&country) != ESP_OK || country.schan < 1 || country.schan > 14 || !country.nchan) {
    finishScan("Channel list unavailable");
    return true;
  }
  channel = country.schan;
  total = std::min<unsigned>(country.nchan, 15U - channel);
  WiFi.setScanActiveMinTime(25);
  WiFi.setScanTimeout(ScanTimeout);
  lastChannelDone = millis() - ChannelPause;
  state = ScanState::Scanning;
  return true;
}

void poll() {
  if (state != ScanState::Scanning) {
    return;
  }
  if (!channelRunning) {
    if (millis() - lastChannelDone >= ChannelPause) {
      channelRunning = WiFi.scanNetworks(true, false, false, 50, channel) == WIFI_SCAN_RUNNING;
      if (!channelRunning) {
        finishScan("Unable to start channel scan");
      }
    }
    return;
  }

  const int16_t rows = WiFi.scanComplete();
  if (rows == WIFI_SCAN_RUNNING) {
    return;
  }
  if (rows < 0) {
    esp_wifi_scan_stop();
    finishScan("Channel scan timed out");
    return;
  }
  for (int16_t row = 0; row < rows; ++row) {
    mergeNetwork(row);
  }
  WiFi.scanDelete();
  channelRunning = false;
  if (++progress == total) {
    finishScan(nullptr);
  } else {
    ++channel;
    lastChannelDone = millis();
  }
}

void appendStatus(JsonDocument &json) {
  json["state"] = StateNames[static_cast<unsigned>(state)];
  json["error"] = error;
  json["channel"] = channel;
  json["progress"] = progress;
  json["total"] = total;
  json["limit"] = ScanLimit;
  JsonArray items = json["networks"].to<JsonArray>();
  for (unsigned i = 0; i < count; ++i) {
    const ScanNetwork &network = networks[i];
    JsonObject item = items.add<JsonObject>();
    item["ssid"] = network.ssid;
    item["rssi"] = network.rssi;
    item["channel"] = network.channel;
    item["open"] = network.open;
  }
}
}
