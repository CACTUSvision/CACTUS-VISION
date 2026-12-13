#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the standalone camera access point and DHCP server.
 */
esp_err_t sprout_wifi_start(void);
void sprout_wifi_button(void);

#ifdef __cplusplus
}
#endif
