/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <ArduinoJson.h>

namespace BoardRtc {
void begin();
void appendStatus(JsonDocument &json);
bool syncFromBrowser(const String &body, JsonDocument &result);
}
