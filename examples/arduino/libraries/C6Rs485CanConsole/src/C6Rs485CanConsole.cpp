/* SPDX-License-Identifier: Apache-2.0 */
#include "C6Rs485CanConsole.h"

#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>
#include <cstdarg>
#include <esp_timer.h>
#include <esp_wifi.h>

#include "BoardConfig.h"
#include "BoardRtc.h"
#include "EchoLog.h"
#include "WebAssets.h"
#include "WifiScan.h"
#include "can_echo.h"
#include "rs485_echo.h"

// Route the bus-task logs to the same USB serial output as the Arduino sketch.
extern "C" void board_echo_log(const char *tag, const char *format, ...) {
  if (!Serial) {
    return;
  }
  char line[160];
  const int prefix = snprintf(line, sizeof(line), "[%s] ", tag);
  va_list args;
  va_start(args, format);
  vsnprintf(line + prefix, sizeof(line) - prefix, format, args);
  va_end(args);
  Serial.println(line);
}

namespace {
constexpr uint32_t StaRetryInterval = 15000;
WebServer server(80);
bool serverStarted = false;
bool accessPoint = false;
const char *stationSsid = nullptr;
const char *stationPassword = nullptr;
uint32_t lastStaAttempt = 0;
IPAddress lastStaAddress;

void sendJson(int code, const JsonDocument &json) {
  String body;
  if (json.overflowed() || !body.reserve(measureJson(json)) || !serializeJson(json, body)) {
    server.send(500, "text/plain", "JSON allocation failed");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json; charset=utf-8", body);
}

void sendPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
}

void sendWifiStatus() {
  JsonDocument json;
  json["deviceLabel"] = Board::Name;
  json["mode"] = accessPoint ? "ap" : "sta";
  json["channel"] = WiFi.channel();
  json["uptime"] = esp_timer_get_time() / 1000000;
  if (accessPoint) {
    json["ssid"] = WiFi.softAPSSID();
    json["ip"] = WiFi.softAPIP().toString();
    JsonArray clients = json["clients"].to<JsonArray>();
    wifi_sta_list_t stations = {};
    if (esp_wifi_ap_get_sta_list(&stations) == ESP_OK) {
      for (int i = 0; i < stations.num; ++i) {
        const wifi_sta_info_t &station = stations.sta[i];
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                 station.mac[0], station.mac[1], station.mac[2],
                 station.mac[3], station.mac[4], station.mac[5]);
        JsonObject client = clients.add<JsonObject>();
        client["mac"] = String(mac);
        client["rssi"] = station.rssi;
      }
    }
  } else {
    json["ssid"] = WiFi.SSID();
    json["ip"] = WiFi.localIP().toString();
    json["rssi"] = WiFi.RSSI();
  }
  sendJson(200, json);
}

void startServer() {
  server.on("/", HTTP_GET, sendPage);
  server.on("/WiFi_Test", HTTP_GET, sendPage);
  server.on("/style.css", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/css; charset=utf-8", PAGE_CSS);
  });
  server.on("/app.js", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "application/javascript; charset=utf-8", PAGE_JS);
  });
  server.on("/api/wifi", HTTP_GET, sendWifiStatus);
  server.on("/api/wifi/scan", HTTP_GET, [] {
    JsonDocument json;
    NearbyScan::appendStatus(json);
    sendJson(200, json);
  });
  server.on("/api/wifi/scan", HTTP_POST, [] {
    if (!NearbyScan::start()) {
      server.send(409, "text/plain", "Scan already running");
      return;
    }
    JsonDocument json;
    NearbyScan::appendStatus(json);
    sendJson(202, json);
  });
  server.on("/api/status", HTTP_GET, [] {
    JsonDocument json;
    BoardRtc::appendStatus(json);
    sendJson(200, json);
  });
  server.on("/api/time", HTTP_POST, [] {
    if (server.header("X-RTC-Source") != "browser") {
      server.send(400, "text/plain", "Expected browser time");
      return;
    }
    JsonDocument result;
    const bool valid = BoardRtc::syncFromBrowser(server.arg("plain"), result);
    if (!valid) {
      server.send(400, "text/plain", "Expected UTC epoch seconds for local years 2020 through 2069");
    } else if (!result["ok"].as<bool>()) {
      server.send(500, "text/plain", "RTC write or readback failed");
    } else {
      sendJson(200, result);
    }
  });
  const char *headers[] = {"X-RTC-Source"};
  server.collectHeaders(headers, 1);
  server.begin();
  serverStarted = true;
}

void startPeripherals() {
  Serial.printf("%s starting\n", Board::Name);
  const rs485_echo_config_t rs485 = {
    .uart_port = Board::Rs485Port,
    .tx_gpio = Board::Rs485Tx,
    .rx_gpio = Board::Rs485Rx,
    .rts_gpio = Board::Rs485Rts,
    .baud_rate = Board::Rs485Bitrate,
  };
  const can_echo_config_t can = {
    .tx_gpio = Board::CanTx,
    .rx_gpio = Board::CanRx,
    .bitrate = Board::CanBitrate,
  };
  Serial.printf("RS485: %s\n", esp_err_to_name(rs485_echo_start(&rs485)));
  Serial.printf("CAN: %s\n", esp_err_to_name(can_echo_start(&can)));
  BoardRtc::begin();
}
}

namespace C6Rs485CanConsole {
void beginAccessPoint(const char *ssid, const char *password) {
  startPeripherals();
  accessPoint = true;
  WiFi.persistent(false);
  // The station interface is used only for background scans.
  if (!WiFi.mode(WIFI_AP_STA) ||
      !WiFi.softAP(ssid, password, Board::ApChannel, false, Board::ApMaxClients)) {
    Serial.println("SoftAP start failed");
    return;
  }
  startServer();
  Serial.printf("AP SSID: %s | http://%s/\n", ssid, WiFi.softAPIP().toString().c_str());
}

void beginStation(const char *ssid, const char *password) {
  startPeripherals();
  if (!ssid[0]) {
    Serial.println("Set WIFI_SSID and WIFI_PASSWORD at the top of the STA sketch.");
    return;
  }
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("Station start failed");
    return;
  }
  WiFi.setAutoReconnect(true);
  stationSsid = ssid;
  stationPassword = password;
  lastStaAttempt = millis();
  WiFi.begin(ssid, password);
  Serial.printf("Connecting to %s\n", ssid);
}

void handle() {
  if (stationSsid) {
    if (WiFi.status() == WL_CONNECTED) {
      const IPAddress address = WiFi.localIP();
      if (address != lastStaAddress) {
        lastStaAddress = address;
        if (!serverStarted) {
          startServer();
        }
        Serial.printf("STA SSID: %s | http://%s/\n", stationSsid, address.toString().c_str());
      }
    } else {
      lastStaAddress = IPAddress();
      if (millis() - lastStaAttempt >= StaRetryInterval) {
        lastStaAttempt = millis();
        Serial.printf("Retrying %s (Wi-Fi status %d)\n", stationSsid, WiFi.status());
        WiFi.begin(stationSsid, stationPassword);
      }
    }
  }
  if (serverStarted) {
    NearbyScan::poll();
    server.handleClient();
  }
  delay(1);
}
}
