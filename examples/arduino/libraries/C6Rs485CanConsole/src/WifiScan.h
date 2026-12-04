/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <ArduinoJson.h>

namespace NearbyScan {
bool start();
void poll();
void appendStatus(JsonDocument &json);
}
