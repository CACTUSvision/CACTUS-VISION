#pragma once

#include "esp_err.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the standalone camera access point and DHCP server.
 */
esp_err_t sprout_wifi_start(void);
typedef struct {
    bool up;
    unsigned starts, stops, joins, leaves, leases, timeouts;
} sprout_network_t;
void sprout_wifi_stats(sprout_network_t *out);
void sprout_wifi_button(void (*report_health)(void));

#ifdef __cplusplus
}
#endif
