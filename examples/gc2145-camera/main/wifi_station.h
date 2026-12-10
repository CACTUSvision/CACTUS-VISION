#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Join the provisioned Wi-Fi network and wait for its first DHCP lease.
 */
esp_err_t sprout_wifi_start(void);

#ifdef __cplusplus
}
#endif
