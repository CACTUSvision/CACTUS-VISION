#include "wifi_ap.h"

#include <cstdio>
#include "bootloader_random.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "nvs.h"

static constexpr char tag[] = "sprout_wifi";

static esp_err_t load_ap_key(uint32_t (&key)[2])
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("sprout_ap", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    size_t size = sizeof(key);
    err = nvs_get_blob(handle, "key", key, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        // Enable the S3 entropy source only before radio and camera setup.
        bootloader_random_enable();
        esp_fill_random(key, sizeof(key));
        bootloader_random_disable();
        err = nvs_set_blob(handle, "key", key, sizeof(key));
        if (err == ESP_OK) err = nvs_commit(handle);
    } else if (err == ESP_OK && size != sizeof(key)) {
        err = ESP_ERR_INVALID_SIZE;
    }
    nvs_close(handle);
    return err;
}

esp_err_t sprout_wifi_start()
{
    uint32_t key[2];
    ESP_ERROR_CHECK(load_ap_key(key));
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    auto *netif = esp_netif_create_default_wifi_ap();
    if (!netif) return ESP_ERR_NO_MEM;

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));

    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_wifi_get_mac(WIFI_IF_AP, mac));
    wifi_config_t config = {};
    auto &ap = config.ap;
    snprintf(reinterpret_cast<char *>(ap.ssid), sizeof(ap.ssid),
             "Cactus-Vision-%02X%02X", mac[4], mac[5]);
    snprintf(reinterpret_cast<char *>(ap.password), sizeof(ap.password),
             "%08x%08x", (unsigned)key[0], (unsigned)key[1]);
    ap.authmode = WIFI_AUTH_WPA2_PSK;
    ap.channel = 1;
    ap.max_connection = 2;
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
    ESP_ERROR_CHECK(esp_wifi_start());

    esp_netif_ip_info_t ip = {};
    ESP_ERROR_CHECK(esp_netif_get_ip_info(netif, &ip));
    ESP_LOGI(tag, "Direct Wi-Fi: %s", ap.ssid);
    ESP_LOGI(tag, "Wi-Fi password: %s", ap.password);
    ESP_LOGI(tag, "Dashboard: http://" IPSTR "/", IP2STR(&ip.ip));
    return ESP_OK;
}
