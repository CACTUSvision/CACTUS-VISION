#include "wifi_station.h"

#include <cstring>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "mdns.h"
#include "nvs.h"

static constexpr char hostname[] = "sprout-camera";
static constexpr char tag[] = "sprout_wifi";
static EventGroupHandle_t network_events;

static void station_event(void *, esp_event_base_t base, int32_t id, void *data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        auto *lease = static_cast<ip_event_got_ip_t *>(data);
        ESP_LOGI(tag, "Dashboard: http://" IPSTR "/", IP2STR(&lease->ip_info.ip));
        xEventGroupSetBits(network_events, BIT0);
        return;
    }
    if (base != WIFI_EVENT) return;
    if (id == WIFI_EVENT_STA_DISCONNECTED) {
        auto *event = static_cast<wifi_event_sta_disconnected_t *>(data);
        ESP_LOGW(tag, "Disconnected (reason %u), reconnecting", event->reason);
        xEventGroupClearBits(network_events, BIT0);
    }
    if (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_connect());
    }
}

static esp_err_t load_station_config(wifi_config_t *cfg)
{
    nvs_handle_t handle;
    esp_err_t error = nvs_open("sprout_wifi", NVS_READONLY, &handle);
    if (error != ESP_OK) return error;
    char ssid[sizeof(cfg->sta.ssid) + 1] = {};
    char pass[sizeof(cfg->sta.password) + 1] = {};
    size_t ssid_size = sizeof(ssid);
    size_t pass_size = sizeof(pass);
    error = nvs_get_str(handle, "ssid", ssid, &ssid_size);
    if (error == ESP_OK) error = nvs_get_str(handle, "password", pass, &pass_size);
    nvs_close(handle);
    if (error != ESP_OK) return error;
    if (ssid_size < 2 || pass_size < 9) return ESP_ERR_INVALID_ARG;
    memcpy(cfg->sta.ssid, ssid, ssid_size - 1);
    memcpy(cfg->sta.password, pass, pass_size - 1);
    cfg->sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    cfg->sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    return ESP_OK;
}

esp_err_t sprout_wifi_start()
{
    wifi_config_t cfg = {};
    ESP_ERROR_CHECK(load_station_config(&cfg));
    network_events = xEventGroupCreate();
    if (!network_events) return ESP_ERR_NO_MEM;
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    auto *netif = esp_netif_create_default_wifi_sta();
    if (!netif) return ESP_ERR_NO_MEM;
    ESP_ERROR_CHECK(esp_netif_set_hostname(netif, hostname));
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, station_event, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, station_event, nullptr));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    ESP_LOGI(tag, "Joining configured router");
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    xEventGroupWaitBits(network_events, BIT0, pdFALSE, pdTRUE, portMAX_DELAY);

    esp_err_t mdns_error = mdns_init();
    if (mdns_error == ESP_OK) mdns_error = mdns_hostname_set(hostname);
    if (mdns_error == ESP_OK) {
        ESP_LOGI(tag, "Local name: http://%s.local/", hostname);
        ESP_ERROR_CHECK_WITHOUT_ABORT(mdns_service_add("Cactus Vision Sprout", "_http", "_tcp", 80, nullptr, 0));
    } else {
        ESP_LOGW(tag, "mDNS unavailable (%s), use the dashboard IP", esp_err_to_name(mdns_error));
    }
    return ESP_OK;
}
