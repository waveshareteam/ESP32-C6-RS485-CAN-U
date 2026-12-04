/* SPDX-License-Identifier: Apache-2.0 */
#include <C6Rs485CanConsole.h>

// Fill in the SSID and password of your 2.4 GHz network before uploading.
const char WIFI_SSID[] = "";
const char WIFI_PASSWORD[] = "";

void setup() {
  Serial.begin(115200);
  C6Rs485CanConsole::beginStation(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  C6Rs485CanConsole::handle();
}
