#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int uart_port;
    int tx_gpio;
    int rx_gpio;
    int rts_gpio;
    int baud_rate;
} rs485_echo_config_t;

esp_err_t rs485_echo_start(const rs485_echo_config_t *config);

#ifdef __cplusplus
}
#endif
