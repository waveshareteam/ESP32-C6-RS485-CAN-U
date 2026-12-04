/* SPDX-License-Identifier: Apache-2.0 */
#include <C6Rs485CanConsole.h>

const char AP_SSID[] = "ESP32-C6-RS485-CAN-U";
const char AP_PASSWORD[] = "12345678";

void setup() {
  Serial.begin(115200);
  C6Rs485CanConsole::beginAccessPoint(AP_SSID, AP_PASSWORD);
}

void loop() {
  C6Rs485CanConsole::handle();
}
