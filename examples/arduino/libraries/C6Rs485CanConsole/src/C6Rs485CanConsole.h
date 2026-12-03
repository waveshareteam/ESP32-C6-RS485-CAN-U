/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

namespace C6Rs485CanConsole {
void beginAccessPoint(const char *ssid, const char *password);
void beginStation(const char *ssid, const char *password);
void handle();
}
