#include "wifi_ap.h"

#include <cstdio>
#include <atomic>
#include "ap_recovery.h"
#include "esp_check.h"
#include "esp_timer.h"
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

static constexpr char tag[] = "sprout_wifi";

// Older builds printed their key automatically. Retire that key on upgrade.
static constexpr char key_name[] = "private_v2";

static esp_err_t load_ap_key(uint32_t (&key)[2])
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("sprout_ap", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    size_t size = sizeof(key);
    err = nvs_get_blob(handle, key_name, key, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        // Enable the S3 entropy source only before radio and camera setup.
        bootloader_random_enable();
        esp_fill_random(key, sizeof(key));
        bootloader_random_disable();
        err = nvs_set_blob(handle, key_name, key, sizeof(key));
        if (err == ESP_OK) err = nvs_commit(handle);
    } else if (err == ESP_OK && size != sizeof(key)) {
        err = ESP_ERR_INVALID_SIZE;
    }
    nvs_close(handle);
    return err;
}

// The default event loop serializes callbacks. No radio operations, heap
// walks, NVS writes or delays in the callback. Never log station addresses.
static std::atomic<bool> ap_up{false};
static std::atomic<unsigned> starts{}, stops{}, joins{}, leaves{}, leases{}, timeouts{};

static void network_event(void *, esp_event_base_t base, int32_t id, void *data)
{
    const auto ms = esp_timer_get_time() / 1000;
    if (base == IP_EVENT && id == IP_EVENT_AP_STAIPASSIGNED) {
        ++leases;
        ESP_LOGI(tag, "t=%lld ms DHCP assignment #%u", ms, leases.load());
    } else if (base == WIFI_EVENT) {
        switch (id) {
        case WIFI_EVENT_AP_START:
            ap_up = true;
            ++starts;
            ESP_LOGI(tag, "t=%lld ms AP start #%u", ms, starts.load());
            break;
        case WIFI_EVENT_AP_STOP:
            ap_up = false;
            ++stops;
            ESP_LOGW(tag, "t=%lld ms AP stop #%u", ms, stops.load());
            break;
        case WIFI_EVENT_AP_STACONNECTED:
            ++joins;
            ESP_LOGI(tag, "t=%lld ms station join #%u", ms, joins.load());
            break;
        case WIFI_EVENT_AP_STADISCONNECTED: {
            const auto reason = static_cast<wifi_event_ap_stadisconnected_t *>(data)->reason;
            if (reason == WIFI_REASON_SA_QUERY_TIMEOUT) ++timeouts;
            ++leaves;
            ESP_LOGW(tag, "t=%lld ms station leave #%u reason=%u SA_timeouts=%u",
                     ms, leaves.load(), unsigned(reason), timeouts.load());
            break;
        }
        default: break;
        }
    }
}

void sprout_wifi_stats(sprout_network_t *out)
{
    *out = {ap_up.load(), starts.load(), stops.load(), joins.load(), leaves.load(),
            leases.load(), timeouts.load()};
}

esp_err_t sprout_wifi_start()
{
    ESP_LOGI(tag, "Reset reason=%d", int(esp_reset_reason()));
    uint32_t key[2];
    ESP_RETURN_ON_ERROR(load_ap_key(key), tag, "load_ap_key failed");
    ESP_RETURN_ON_ERROR(esp_netif_init(), tag, "esp_netif_init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), tag, "esp_event_loop_create_default failed");
    auto *netif = esp_netif_create_default_wifi_ap();
    if (!netif) return ESP_ERR_NO_MEM;

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init), tag, "esp_wifi_init failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), tag, "esp_wifi_set_storage failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), tag, "esp_wifi_set_mode failed");

    uint8_t mac[6];
    ESP_RETURN_ON_ERROR(esp_wifi_get_mac(WIFI_IF_AP, mac), tag, "esp_wifi_get_mac failed");
    wifi_config_t config = {};
    auto &ap = config.ap;
    snprintf(reinterpret_cast<char *>(ap.ssid), sizeof(ap.ssid),
             "Cactus-Vision-%02X%02X", mac[4], mac[5]);
    snprintf(reinterpret_cast<char *>(ap.password), sizeof(ap.password),
             "%08x%08x", (unsigned)key[0], (unsigned)key[1]);
    ap.authmode = WIFI_AUTH_WPA2_PSK;
    ap.channel = 1;
    ap.max_connection = 2;
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &config), tag, "esp_wifi_set_config failed");
    // IDF's default PMF Optional negotiates protection with capable peers.
    // Set width before AP start to avoid changing an active BSS.
#if CONFIG_SPROUT_HT20
    ESP_RETURN_ON_ERROR(esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20), tag, "set AP width");
#endif
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                        network_event, nullptr), tag, "Wi-Fi events");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED,
                        network_event, nullptr), tag, "DHCP events");
    // A transient start error uses the same bounded retry path as AP_STOP.
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_start());
    wifi_bandwidth_t width;
    const esp_err_t result = esp_wifi_get_bandwidth(WIFI_IF_AP, &width);
    if (result == ESP_OK)
        ESP_LOGI(tag, "AP channel=%u bandwidth=%s", unsigned(ap.channel),
                 width == WIFI_BW_HT20 ? "HT20" : "HT40");
    else
        ESP_LOGW(tag, "AP width readback: %s", esp_err_to_name(result));

    esp_netif_ip_info_t ip = {};
    ESP_RETURN_ON_ERROR(esp_netif_get_ip_info(netif, &ip), tag, "esp_netif_get_ip_info failed");
    ESP_LOGI(tag, "Direct Wi-Fi: %s", ap.ssid);

    ESP_LOGI(tag, "Dashboard: http://" IPSTR "/", IP2STR(&ip.ip));
    return ESP_OK;
}

// The tested S3 carrier has an active-low BOOT switch on GPIO0.
// Sample only after startup so reset strapping remains under user control.
void sprout_wifi_button(void (*report_health)(void))
{
    constexpr auto button = GPIO_NUM_0;
    ESP_ERROR_CHECK(gpio_set_direction(button, GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(button, GPIO_PULLUP_ONLY));
    ESP_LOGI(tag, "Tap BOOT for Wi-Fi password. Hold 3 seconds and release to rotate and reboot.");
    unsigned held = 0;
    ApRecovery recovery;
    int64_t last_report = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(50));
        const int64_t now = esp_timer_get_time() / 1000;
        if (recovery.due(ap_up.load(), now) && !ap_up.load()) {
            ESP_LOGW(tag, "AP down, start attempt %u/3", recovery.attempt());
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_start());
        }
        if (now - last_report >= 30000) {
            last_report = now;
            report_health();
        }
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
            ESP_ERROR_CHECK(nvs_commit(handle));
            nvs_close(handle);
            esp_restart();
        }
        wifi_config_t current = {};
        if (esp_wifi_get_config(WIFI_IF_AP, &current) == ESP_OK)
            printf("Wi-Fi password: %s\n", current.ap.password);
    }
}
