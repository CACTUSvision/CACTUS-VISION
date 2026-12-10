#include "board_profile.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "gc2145_preview.h"
#include "img_converters.h"
#include "nvs_flash.h"
#include "wifi_station.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
#include "patch.h"
}

extern const uint8_t weights[] asm("_binary_projection_bin_start");
extern const uint8_t weights_end[] asm("_binary_projection_bin_end");
extern const char index_html[] asm("_binary_index_html_start");

static float features[LFM_FEATURES], scratch[LFM_FEATURES];
static esp_err_t camera_status;
static sensor_t *sensor;
static int manual_lines;
static unsigned white_run, settling;

static bool valid_frame(const camera_fb_t *fb)
{
    return fb && fb->buf && fb->format == PIXFORMAT_RGB565 &&
           fb->width == 160 && fb->height == 120 && fb->len == 160 * 120 * 2;
}

// All camera requests run on the same esp_http_server task.
static bool write_checked(int reg, int mask, int value)
{
    return sensor->set_reg(sensor, reg, mask, value) == 0 &&
           sensor->get_reg(sensor, reg, mask) == (value & mask);
}

static bool page(int number)
{
    // Only the low page-select bits are set; the upper bits are reset strobes.
    return sensor->set_reg(sensor, 0xfe, 0xff, number) == 0;
}

static bool configure_metering()
{
    // GC2145 page 1 measures in units of 8 pixels. Keep both windows within QQVGA.
    const uint8_t window[] = {1, 19, 1, 14, 5, 15, 4, 11};
    bool ok = page(1);
    for (unsigned i = 0; ok && i < sizeof(window); ++i)
        ok = write_checked(0x01 + i, 0xff, window[i]);
    const bool restored = page(0);
    return restored && ok && write_checked(0xb6, 0x01, 1);
}

static void adjust_exposure(const FrameReading &reading)
{
    if (!sensor || sensor->id.PID != GC2145_PID) return;
    if (settling) { --settling; return; }
    int next = manual_lines;
    if (!manual_lines) {
        white_run = reading.white_percent >= 98 ? white_run + 1 : 0;
        if (white_run < 3 || !page(0)) return;
        white_run = 0;
        const int hi = sensor->get_reg(sensor, 0x03, 0x1f);
        const int lo = sensor->get_reg(sensor, 0x04, 0xff);
        if (hi < 0 || lo < 0) return;
        next = std::clamp(((hi << 8) | lo) / 4, 1, 200);
        if (!write_checked(0xb6, 1, 0)) return;
    } else if (reading.mean > 185 || reading.mean < 55) {
        next = std::clamp(static_cast<int>(manual_lines * 110 /
                          std::max(reading.mean, 1u)), std::max(1, manual_lines/4),
                          std::min(1100, manual_lines*4));
    }
    if (next == manual_lines) return;
    if (write_checked(0x03, 0x1f, next >> 8) && write_checked(0x04, 0xff, next & 255)) {
        manual_lines = next;
        settling = 2;
        ESP_LOGI("sprout", "Exposure %d lines, prior mean %u/255", next, reading.mean);
    } else {
        manual_lines = 0;
        settling = 5;
        write_checked(0xb6, 1, 1);
        ESP_LOGW("sprout", "Exposure write failed readback; returning to sensor auto exposure");
    }
}

static bool discard_frames(unsigned count)
{
    while (count--) {
        auto *fb = esp_camera_fb_get();
        if (!fb) return false;
        esp_camera_fb_return(fb);
    }
    return true;
}

static esp_err_t frame(httpd_req_t *req)
{
    if (camera_status != ESP_OK)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(camera_status));
    auto *fb = esp_camera_fb_get();
    if (!valid_frame(fb)) {
        if (fb) esp_camera_fb_return(fb);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No complete 160 x 120 RGB565 camera frame arrived");
    }
    const FrameReading reading = read_rgb565(fb->buf, fb->width * fb->height);
    const bool with_features = req->user_ctx != nullptr;
    const size_t stride = fb->width * 2;
    const size_t crop = ((fb->height - 16) / 2) * stride + (fb->width - 16);
    uint8_t *jpeg = nullptr;
    size_t size = 0;
    const bool encoded = (!with_features ||
            lfm_project(weights, weights_end - weights, fb->buf + crop, fb->len - crop,
                        stride, LFM_RGB565_BE, features, scratch) == 0) &&
            frame2jpg(fb, 75, &jpeg, &size);
    esp_camera_fb_return(fb);
    adjust_exposure(reading);
    if (!encoded || size < 4 || !jpeg || jpeg[0] != 255 || jpeg[1] != 216 ||
        jpeg[size-2] != 255 || jpeg[size-1] != 217) {
        free(jpeg);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Frame encoding failed");
    }
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Frame-State", reading.status());
    char levels[48];
    snprintf(levels, sizeof(levels), "min %u, max %u, mean %u", reading.low, reading.high, reading.mean);
    httpd_resp_set_hdr(req, "X-Raw-Luma", levels);
    httpd_resp_set_type(req, with_features ? "application/octet-stream" : "image/jpeg");
    esp_err_t err;
    if (with_features) {
        err = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(features), sizeof(features));
        if (err == ESP_OK) err = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(jpeg), size);
        if (err == ESP_OK) err = httpd_resp_send_chunk(req, nullptr, 0);
    } else {
        err = httpd_resp_send(req, reinterpret_cast<const char *>(jpeg), size);
    }
    free(jpeg);
    return err;
}

static bool pattern_mean(int code, unsigned *mean)
{
    if (!write_checked(0x8d, 0xff, code) || !discard_frames(2)) return false;
    auto *fb = esp_camera_fb_get();
    const bool valid = valid_frame(fb);
    if (valid) *mean = read_rgb565(fb->buf, fb->width * fb->height).mean;
    if (fb) esp_camera_fb_return(fb);
    return valid;
}

static esp_err_t sensor_test(httpd_req_t *req)
{
    if (camera_status != ESP_OK || !sensor || sensor->id.PID != GC2145_PID)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "GC2145 unavailable");
    unsigned black = 0, white = 0;
    const bool measured = page(0) && write_checked(0x8c, 0xff, 0x09) &&
                          pattern_mean(0x08, &black) && pattern_mean(0x48, &white);
    // Attempt both writes even after a failed capture. Drain queued diagnostic frames.
    const bool off = write_checked(0x8c, 0xff, 0);
    const bool normal = write_checked(0x8d, 0xff, 0);
    if (!off || !normal) {
        camera_status = ESP_FAIL;
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Sensor did not exit test mode. Reset the board.");
    }
    if (!discard_frames(2) || !measured)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Incomplete sensor test");
    char report[192];
    snprintf(report, sizeof(report), "Sensor black %u/255, white %u/255. %s", black, white,
            white > black + 64 ? "Sensor data changes between test patterns."
                               : "No clear response to sensor patterns. Check the ribbon seating and camera data-pin map.");
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, report);
}

static esp_err_t index_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, index_html);
}

extern "C" void app_main()
{
    ESP_ERROR_CHECK(nvs_flash_init());
    auto config = board_profile_camera_config();
    camera_status = esp_camera_init(&config);
    ESP_LOGI("sprout", "Camera initialization: %s", esp_err_to_name(camera_status));
    if (camera_status == ESP_OK) {
        sensor = esp_camera_sensor_get();
        if (sensor && sensor->id.PID == GC2145_PID && !configure_metering())
            ESP_LOGW("sprout", "Could not verify GC2145 metering settings");
        auto *probe = esp_camera_fb_get();
        if (valid_frame(probe)) {
            const auto reading = read_rgb565(probe->buf, probe->width * probe->height);
            ESP_LOGI("sprout", "Boot RGB565: %s, luma %u..%u", reading.status(), reading.low, reading.high);
        } else {
            ESP_LOGW("sprout", "Boot probe returned no complete frame");
        }
        if (probe) esp_camera_fb_return(probe);
    }
    ESP_ERROR_CHECK(sprout_wifi_start());
    httpd_config_t config_http = HTTPD_DEFAULT_CONFIG();
    config_http.stack_size = 8192;
    httpd_handle_t server = nullptr;
    ESP_ERROR_CHECK(httpd_start(&server, &config_http));
    static bool include_features = true;
    const httpd_uri_t routes[] = {
        {.uri="/", .method=HTTP_GET, .handler=index_page, .user_ctx=nullptr},
        {.uri="/capture.jpg", .method=HTTP_GET, .handler=frame, .user_ctx=nullptr},
        {.uri="/frame", .method=HTTP_GET, .handler=frame, .user_ctx=&include_features},
        {.uri="/sensor-test", .method=HTTP_POST, .handler=sensor_test, .user_ctx=nullptr}
    };
    for (const auto &route : routes) ESP_ERROR_CHECK(httpd_register_uri_handler(server, &route));
}
