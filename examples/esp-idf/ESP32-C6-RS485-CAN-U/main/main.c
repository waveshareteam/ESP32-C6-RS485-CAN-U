/* SPDX-License-Identifier: Apache-2.0 */
#include "board_config.h"
#include "board_rtc.h"
#include "can_echo.h"
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "rs485_echo.h"
#include "rtc_web.h"
#include "wifi_ap.h"

static const char *TAG = "board_demo";

static esp_err_t start_rtc(void)
{
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = RTC_I2C_PORT,
        .sda_io_num = RTC_I2C_SDA_GPIO,
        .scl_io_num = RTC_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&bus_config, &bus);
    return err == ESP_OK ? board_rtc_start(bus, RTC_I2C_FREQ_HZ) : err;
}

static esp_err_t start_ap(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS erase failed");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "NVS initialization failed");
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "Failed to initialize TCP/IP");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "Failed to create event loop");

    wifi_ap_settings_t ap = {
        .ssid = CONFIG_BOARD_AP_SSID,
        .password = CONFIG_BOARD_AP_PASSWORD,
        .device_label = BOARD_AP_LABEL,
        .channel = BOARD_AP_CHANNEL,
        .max_clients = BOARD_AP_MAX_CLIENTS,
    };
    err = rtc_web_init();
    ESP_ERROR_CHECK_WITHOUT_ABORT(err);
    if (err == ESP_OK) {
        ap.extra_handlers = rtc_web_handlers;
        ap.extra_handler_count = rtc_web_handler_count;
    }
    return wifi_ap_start(&ap);
}

void app_main(void)
{
    ESP_LOGI(TAG, "%s starting", BOARD_NAME);
    const rs485_echo_config_t rs485 = {
        .uart_port = RS485_UART_PORT,
        .tx_gpio = RS485_TX_GPIO,
        .rx_gpio = RS485_RX_GPIO,
        .rts_gpio = RS485_RTS_GPIO,
        .baud_rate = RS485_BAUD_RATE,
    };
    const can_echo_config_t can = {
        .tx_gpio = CAN_TX_GPIO,
        .rx_gpio = CAN_RX_GPIO,
        .bitrate = CAN_BITRATE,
    };
    ESP_ERROR_CHECK_WITHOUT_ABORT(rs485_echo_start(&rs485));
    ESP_ERROR_CHECK_WITHOUT_ABORT(can_echo_start(&can));
    ESP_ERROR_CHECK_WITHOUT_ABORT(start_rtc());
    ESP_ERROR_CHECK_WITHOUT_ABORT(start_ap());
}
