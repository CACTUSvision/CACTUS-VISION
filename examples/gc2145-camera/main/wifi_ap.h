#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the camera access point and DHCP server.
 */
esp_err_t sprout_wifi_start(void);
bool sprout_authenticated(const char *value);
void sprout_wifi_button(void);

#ifdef __cplusplus
}
#endif
