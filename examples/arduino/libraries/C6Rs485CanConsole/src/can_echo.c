/* SPDX-License-Identifier: Apache-2.0 */
#include <inttypes.h>
#include <stdatomic.h>

#include "can_echo.h"
#include "esp_attr.h"
#include "EchoLog.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define CAN_RX_QUEUE_DEPTH 32
#define CAN_STATUS_INTERVAL_MS 100

typedef struct {
    twai_frame_header_t header;
    uint8_t data[TWAI_FRAME_MAX_LEN];
} can_packet_t;

static const char *TAG = "can_echo";
static QueueHandle_t s_rx_queue;
static atomic_bool s_tx_acked;
static atomic_uint s_rx_queue_full;

static bool IRAM_ATTR on_rx(twai_node_handle_t node, const twai_rx_done_event_data_t *event, void *arg)
{
    (void)event;
    (void)arg;
    can_packet_t packet = {0};
    twai_frame_t rx = {.buffer = packet.data, .buffer_len = sizeof(packet.data)};
    if (twai_node_receive_from_isr(node, &rx) != ESP_OK || rx.header.rtr || rx.header.fdf ||
        rx.header.dlc > TWAI_FRAME_MAX_DLC) {
        return false;
    }
    packet.header = rx.header;
    BaseType_t wake = pdFALSE;
    if (xQueueSendFromISR(s_rx_queue, &packet, &wake) != pdTRUE) {
        atomic_store(&s_rx_queue_full, 1);
    }
    return wake == pdTRUE;
}

static bool IRAM_ATTR on_tx(twai_node_handle_t node, const twai_tx_done_event_data_t *event, void *arg)
{
    (void)node;
    (void)arg;
    atomic_store(&s_tx_acked, event->is_tx_success);
    return false;
}

static bool bus_off(twai_node_handle_t node, bool *recovering)
{
    twai_node_status_t status;
    if (twai_node_get_info(node, &status, NULL) != ESP_OK || status.state != TWAI_ERROR_BUS_OFF) {
        *recovering = false;
        return false;
    }
    if (!*recovering && twai_node_recover(node) == ESP_OK) {
        *recovering = true;
        board_echo_log(TAG, "Bus off, waiting for recovery");
    }
    return true;
}

static void echo_task(void *arg)
{
    twai_node_handle_t node = arg;
    bool recovering = false;
    for (;;) {
        can_packet_t packet;
        bool received = xQueueReceive(s_rx_queue, &packet, pdMS_TO_TICKS(CAN_STATUS_INTERVAL_MS)) == pdTRUE;
        bool offline = bus_off(node, &recovering);
        if (atomic_exchange(&s_rx_queue_full, 0)) {
            board_echo_log(TAG, "RX queue full, data frames dropped");
        }
        if (!received || offline) {
            continue;
        }

        twai_frame_t tx = {
            .header = {.id = packet.header.id, .ide = packet.header.ide, .dlc = packet.header.dlc},
            .buffer = packet.data,
            .buffer_len = packet.header.dlc,
        };
        atomic_store(&s_tx_acked, false);
        esp_err_t err = twai_node_transmit(node, &tx, 0);
        if (err != ESP_OK) {
            board_echo_log(TAG, "TX submit failed: %s", esp_err_to_name(err));
            continue;
        }

        // The driver owns these pointers until all pending TX completes.
        while (twai_node_transmit_wait_all_done(node, CAN_STATUS_INTERVAL_MS) != ESP_OK) {
            if (bus_off(node, &recovering)) {
                vTaskDelay(pdMS_TO_TICKS(CAN_STATUS_INTERVAL_MS));
            }
        }
        if (atomic_load(&s_tx_acked)) {
            board_echo_log(TAG, "Echo ACK: ID=0x%" PRIX32 " %s DLC=%u", packet.header.id,
                     packet.header.ide ? "EXT" : "STD", (unsigned)packet.header.dlc);
        } else {
            board_echo_log(TAG, "Echo TX failed: ID=0x%" PRIX32, packet.header.id);
        }
    }
}

esp_err_t can_echo_start(const can_echo_config_t *settings)
{
    if (settings == NULL || settings->bitrate == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_rx_queue != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    const twai_onchip_node_config_t config = {
        .io_cfg = {.tx = settings->tx_gpio, .rx = settings->rx_gpio,
                   .quanta_clk_out = GPIO_NUM_NC, .bus_off_indicator = GPIO_NUM_NC},
        .bit_timing.bitrate = settings->bitrate,
        .fail_retry_cnt = 0,
        .tx_queue_depth = 1,
        .flags.no_receive_rtr = true,
    };
    const twai_mask_filter_config_t filter = {.id = 0, .mask = 0, .no_fd = true};
    const twai_event_callbacks_t callbacks = {.on_rx_done = on_rx, .on_tx_done = on_tx};

    s_rx_queue = xQueueCreate(CAN_RX_QUEUE_DEPTH, sizeof(can_packet_t));
    if (s_rx_queue == NULL) {
        return ESP_ERR_NO_MEM;
    }
    twai_node_handle_t node = NULL;
    esp_err_t err = twai_new_node_onchip(&config, &node);
    if (err == ESP_OK) {
        err = twai_node_config_mask_filter(node, 0, &filter);
    }
    if (err == ESP_OK) {
        err = twai_node_register_event_callbacks(node, &callbacks, NULL);
    }
    if (err == ESP_OK) {
        err = twai_node_enable(node);
    }
    if (err == ESP_OK) {
        if (xTaskCreate(echo_task, "can_echo", 4096, node, 8, NULL) == pdPASS) {
            board_echo_log(TAG, "Classic CAN ready: %" PRIu32 " bit/s, TX=%d RX=%d",
                     settings->bitrate, settings->tx_gpio, settings->rx_gpio);
            return ESP_OK;
        }
        err = ESP_ERR_NO_MEM;
        if (twai_node_disable(node) != ESP_OK) {
            return err; // ISR may still access the queue.
        }
    }
    if (node != NULL && twai_node_delete(node) != ESP_OK) {
        return err; // Keep ISR resources alive if deletion failed.
    }
    vQueueDelete(s_rx_queue);
    s_rx_queue = NULL;
    return err;
}
