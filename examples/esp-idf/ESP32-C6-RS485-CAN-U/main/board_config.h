#pragma once

#include "sdkconfig.h"
#include "driver/gpio.h"

#if !CONFIG_IDF_TARGET_ESP32C6
#error "Select esp32c6 with idf.py set-target esp32c6"
#endif

#define BOARD_NAME                  "ESP32-C6-RS485-CAN-U"

// ESP32-OnBoard-Test-Clean, ESP32-C6-RS485-CAN-U board profile.
#define RS485_UART_PORT             UART_NUM_1
#define RS485_TX_GPIO               GPIO_NUM_3
#define RS485_RX_GPIO               GPIO_NUM_2
#define RS485_RTS_GPIO              GPIO_NUM_20
#define RS485_BAUD_RATE             115200

#define CAN_TX_GPIO                 GPIO_NUM_23
#define CAN_RX_GPIO                 GPIO_NUM_15
#define CAN_BITRATE                 250000

#define RTC_I2C_PORT                I2C_NUM_0
#define RTC_I2C_SDA_GPIO            GPIO_NUM_4
#define RTC_I2C_SCL_GPIO            GPIO_NUM_5
#define RTC_I2C_FREQ_HZ             100000

#define BOARD_AP_LABEL              "ESP32-C6"
#define BOARD_AP_CHANNEL            6
#define BOARD_AP_MAX_CLIENTS        4
