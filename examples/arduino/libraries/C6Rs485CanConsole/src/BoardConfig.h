/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/uart.h>

#if !CONFIG_IDF_TARGET_ESP32C6
#error "Select ESP32C6 Dev Module for ESP32-C6-RS485-CAN-U."
#endif

namespace Board {
constexpr char Name[] = "ESP32-C6-RS485-CAN-U";
constexpr uint8_t ApChannel = 6;
constexpr uint8_t ApMaxClients = 4;

constexpr uart_port_t Rs485Port = UART_NUM_1;
constexpr gpio_num_t Rs485Tx = GPIO_NUM_3;
constexpr gpio_num_t Rs485Rx = GPIO_NUM_2;
constexpr gpio_num_t Rs485Rts = GPIO_NUM_20;
constexpr uint32_t Rs485Bitrate = 115200;

constexpr gpio_num_t CanTx = GPIO_NUM_23;
constexpr gpio_num_t CanRx = GPIO_NUM_15;
constexpr uint32_t CanBitrate = 250000;

constexpr int RtcSda = 4;
constexpr int RtcScl = 5;
constexpr uint32_t RtcClock = 100000;
}
