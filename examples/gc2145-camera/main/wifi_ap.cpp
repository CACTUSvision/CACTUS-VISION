#include "wifi_ap.h"

#include <cstdio>
#include "bootloader_random.h"
#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "nvs.h"

#include "mbedtls/base64.h"
#include <cstring>

static char camera_password[17];
static char authorization[48] = "Basic ";

bool sprout_authenticated(const char *value)
{
    if (!value || !authorization[6] || strlen(value) != strlen(authorization)) return false;
    volatile unsigned difference = 0;
    for (size_t i = 0; authorization[i]; i++) difference = difference | (value[i] ^ authorization[i]);
    return difference == 0;
}

static constexpr char tag[] = "sprout_wifi";

// Older builds printed their key automatically. Retire that key on upgrade.
static constexpr char key_name[] = "private_v2";

static esp_err_t load_key(const char *name, uint32_t (&key)[2])
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("sprout_ap", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    size_t size = sizeof(key);
    err = nvs_get_blob(handle, name, key, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        // Enable the S3 entropy source only before radio and camera setup.
        bootloader_random_enable();
        esp_fill_random(key, sizeof(key));
        bootloader_random_disable();
        err = nvs_set_blob(handle, name, key, sizeof(key));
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
    ESP_ERROR_CHECK(load_key(key_name, key));
    uint32_t login[2];
    ESP_ERROR_CHECK(load_key("camera_v2", login));
    snprintf(camera_password, sizeof(camera_password), "%08x%08x", (unsigned)login[0], (unsigned)login[1]);
    char plain[24];
    snprintf(plain, sizeof(plain), "sprout:%s", camera_password);
    size_t written = 0;
    if (mbedtls_base64_encode(reinterpret_cast<unsigned char *>(authorization+6),
                              sizeof(authorization)-6, &written,
                              reinterpret_cast<unsigned char *>(plain), strlen(plain)) != 0)
        return ESP_FAIL;
    authorization[6+written] = 0;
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

    ESP_LOGI(tag, "Dashboard: http://" IPSTR "/", IP2STR(&ip.ip));
    return ESP_OK;
}

// The tested S3 carrier has an active-low BOOT switch on GPIO0.
// Sample only after startup so reset strapping remains under user control.
void sprout_wifi_button()
{
    constexpr auto button = GPIO_NUM_0;
    ESP_ERROR_CHECK(gpio_set_direction(button, GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(button, GPIO_PULLUP_ONLY));
    ESP_LOGI(tag, "Tap BOOT for direct Wi-Fi and camera login. Hold 3 seconds and release to rotate and reboot.");
    unsigned held = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(50));
        if (!gpio_get_level(button)) {
            if (held < 60) ++held;
            continue;
        }
        if (!held) continue;
        const bool rotate = held >= 60;
        held = 0;
        if (rotate) {
            nvs_handle_t handle;
            ESP_ERROR_CHECK(nvs_open("sprout_ap", NVS_READWRITE, &handle));
            ESP_ERROR_CHECK(nvs_erase_key(handle, key_name));
            ESP_ERROR_CHECK(nvs_erase_key(handle, "camera_v2"));
            ESP_ERROR_CHECK(nvs_commit(handle));
            nvs_close(handle);
            esp_restart();
        }
        wifi_config_t current = {};
        if (esp_wifi_get_config(WIFI_IF_AP, &current) == ESP_OK)
            printf("Direct Wi-Fi password: %s\n", current.ap.password);
        printf("Camera login: sprout / %s\nDashboard: http://192.168.4.1/\n", camera_password);
    }
}
