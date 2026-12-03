#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int tx_gpio;
    int rx_gpio;
    uint32_t bitrate;
} can_echo_config_t;

esp_err_t can_echo_start(const can_echo_config_t *config);

#ifdef __cplusplus
}
#endif
