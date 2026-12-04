/* SPDX-License-Identifier: Apache-2.0 */
#include "rs485_echo.h"
#include "driver/uart.h"
#include "EchoLog.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define RX_FIFO_THRESHOLD 16
#define ECHO_MAX_BYTES 512
#define ECHO_MIN_IDLE_MS 20

typedef struct {
    QueueHandle_t events;
    uart_port_t port;
    TickType_t idle_ticks;
    TickType_t tx_timeout_ticks;
} echo_context_t;

static echo_context_t s_echo;
static const char *TAG = "rs485_echo";

static void echo_task(void *arg)
{
    const echo_context_t *echo = arg;
    QueueHandle_t events = echo->events;
    const uart_port_t port = echo->port;
    uint8_t burst[ECHO_MAX_BYTES];
    uint8_t discard[128];
    size_t used = 0;
    bool invalid = false;

    for (;;) {
        uart_event_t event;
        // Group UART DATA events until the sender releases the half-duplex bus.
        const TickType_t wait = used || invalid ? echo->idle_ticks : portMAX_DELAY;
        if (xQueueReceive(events, &event, wait) != pdTRUE) {
            size_t unread = 0;
            if (uart_get_buffered_data_len(port, &unread) != ESP_OK || unread != 0) {
                // DATA events can be lost on queue overflow. Drop the incomplete burst.
                invalid = true;
                uart_flush_input(port);
                xQueueReset(events);
            }
            if (invalid) {
                board_echo_log(TAG, "Skipped burst: RX error or longer than %u bytes", (unsigned)sizeof(burst));
            } else if (used) {
                int written = uart_write_bytes(port, burst, used);
                esp_err_t err = uart_wait_tx_done(port, echo->tx_timeout_ticks);
                if (written == (int)used && err == ESP_OK) {
                    board_echo_log(TAG, "Echoed %u bytes", (unsigned)used);
                } else {
                    board_echo_log(TAG, "TX incomplete: %d/%u bytes (%s)", written, (unsigned)used, esp_err_to_name(err));
                }
            }
            used = 0;
            invalid = false;
            continue;
        }

        if (event.type == UART_DATA) {
            size_t remaining = event.size;
            while (remaining) {
                const size_t space = sizeof(burst) - used;
                uint8_t *destination = space && !invalid ? burst + used : discard;
                size_t capacity = destination == discard ? sizeof(discard) : space;
                size_t count = remaining < capacity ? remaining : capacity;
                int received = uart_read_bytes(port, destination, count, pdMS_TO_TICKS(20));
                if (received <= 0) {
                    invalid = true;
                    uart_flush_input(port);
                    xQueueReset(events);
                    break;
                }
                if (destination == discard) {
                    invalid = true;
                } else {
                    used += (size_t)received;
                }
                remaining -= (size_t)received;
            }
        } else if (event.type == UART_FIFO_OVF || event.type == UART_BUFFER_FULL) {
            invalid = true;
            uart_flush_input(port);
            xQueueReset(events);
        } else if (event.type == UART_FRAME_ERR || event.type == UART_PARITY_ERR || event.type == UART_BREAK) {
            invalid = true;
        }
    }
}

esp_err_t rs485_echo_start(const rs485_echo_config_t *settings)
{
    if (settings == NULL || settings->uart_port < 0 || settings->uart_port >= UART_NUM_MAX ||
        settings->baud_rate <= 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_echo.events != NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    const uart_port_t port = settings->uart_port;
    const uart_config_t config = {
        .baud_rate = settings->baud_rate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    QueueHandle_t events;
    esp_err_t err = uart_driver_install(port, 4096, 0, 32, &events, 0);
    if (err != ESP_OK) {
        return err;
    }

    if ((err = uart_param_config(port, &config)) != ESP_OK ||
        (err = uart_set_pin(port, settings->tx_gpio, settings->rx_gpio,
                            settings->rts_gpio, UART_PIN_NO_CHANGE)) != ESP_OK ||
        (err = uart_set_mode(port, UART_MODE_RS485_HALF_DUPLEX)) != ESP_OK ||
        (err = uart_set_rx_full_threshold(port, RX_FIFO_THRESHOLD)) != ESP_OK ||
        (err = uart_set_rx_timeout(port, 3)) != ESP_OK) {
        uart_driver_delete(port);
        return err;
    }

    // Cover one FIFO event interval plus four 8N1 characters at lower baud rates.
    const unsigned baud = settings->baud_rate;
    const unsigned min_idle_ms = ((RX_FIFO_THRESHOLD + 4) * 10000U + baud - 1) / baud;
    const unsigned idle_ms = min_idle_ms > ECHO_MIN_IDLE_MS ? min_idle_ms : ECHO_MIN_IDLE_MS;
    const unsigned tx_margin_ms = (ECHO_MAX_BYTES * 10000U + baud - 1) / baud;
    s_echo = (echo_context_t){
        .events = events,
        .port = port,
        .idle_ticks = pdMS_TO_TICKS(idle_ms) + 1,
        .tx_timeout_ticks = pdMS_TO_TICKS(tx_margin_ms + 200),
    };
    if (xTaskCreate(echo_task, "rs485_echo", 4096, &s_echo, 8, NULL) != pdPASS) {
        s_echo.events = NULL;
        uart_driver_delete(port);
        return ESP_ERR_NO_MEM;
    }
    board_echo_log(TAG, "UART%d ready: %d 8N1, TX=%d RX=%d RTS=%d", port, settings->baud_rate,
             settings->tx_gpio, settings->rx_gpio, settings->rts_gpio);
    return ESP_OK;
}
