#include "board_profile.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "pedestrian_detect.hpp"
#include <cmath>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "gc2145_preview.h"
#include "img_converters.h"
#include "jpeg_sink.h"
#include "nvs_flash.h"
#include "wifi_ap.h"
#include <algorithm>
#include <atomic>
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
static QueueHandle_t camera_requests;

static std::atomic<unsigned> sent{}, busy{}, failed{};

// HTTP is independent of the sensor queue. A serial snapshot remains
// available even when a client cannot reach the server.
static void health_snapshot(char (&body)[448])
{
    sprout_network_t net;
    sprout_wifi_stats(&net);
    constexpr auto internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    snprintf(body, sizeof(body),
             R"({"uptime_ms":%lld,"ap_up":%u,"starts":%u,"stops":%u,"joins":%u,"leaves":%u,)"
             R"("assignments":%u,"sa_timeouts":%u,"sent":%u,"busy":%u,"errors":%u,)"
             R"("internal":%u,"min_internal":%u,"largest_internal":%u,"psram":%u})",
             esp_timer_get_time()/1000, unsigned(net.up), net.starts, net.stops, net.joins, net.leaves,
             net.leases, net.timeouts, sent.load(), busy.load(), failed.load(),
             unsigned(heap_caps_get_free_size(internal)), unsigned(heap_caps_get_minimum_free_size(internal)),
             unsigned(heap_caps_get_largest_free_block(internal)), unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
}

static void report_health()
{
    char body[448];
    health_snapshot(body);
    ESP_LOGI("sprout", "health %s", body);
}

static esp_err_t health(httpd_req_t *req)
{
    char body[448];
    health_snapshot(body);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, body);
}

static bool valid_frame(const camera_fb_t *fb)
{
    return fb && fb->buf && fb->format == PIXFORMAT_RGB565 &&
           fb->width == 160 && fb->height == 120 && fb->len == 160 * 120 * 2;
}

// One worker owns the sensor, framebuffer and projection scratch space.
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

enum class Output { projection, people };
static Output projection = Output::projection;
static Output people = Output::people;

static int score_threshold(httpd_req_t *req)
{
    if (httpd_req_get_url_query_len(req) == 0) return 70;
    char query[48], value[3];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK ||
        httpd_query_key_value(query, "threshold", value, sizeof(value)) != ESP_OK ||
        value[0] < '2' || value[0] > '9' || value[1] < '0' || value[1] > '9') return -1;
    return 10 * (value[0] - '0') + value[1] - '0';
}

// Only the camera worker calls this. Encode detections in the JPEG response
// so clients never pair a new frame with coordinates from a previous request.
static bool detect_people(camera_fb_t *fb, int threshold, char *boxes, size_t capacity)
{
    static PedestrianDetect detector;
    detector.set_score_thr(threshold / 100.0f);
    const dl::image::img_t image = {
        fb->buf, static_cast<uint16_t>(fb->width), static_cast<uint16_t>(fb->height),
        dl::image::DL_IMAGE_PIX_TYPE_RGB565BE
    };
    size_t used = 1;
    boxes[0] = '[';
    for (const auto &person : detector.run(image)) {
        const auto &b = person.box;
        if (b.size() != 4 || b[0] < 0 || b[1] < 0 || b[2] >= image.width ||
            b[3] >= image.height || b[0] > b[2] || b[1] > b[3] ||
            !std::isfinite(person.score) || person.score < 0 || person.score > 1) return false;
        const int score = static_cast<int>(std::lround(person.score * 100));
        if (score < threshold) continue;
        const int n = snprintf(boxes + used, capacity - used, "%s[%d,%d,%d,%d,%d]",
                               used == 1 ? "" : ",", b[0], b[1], b[2], b[3], score);
        if (n < 0 || static_cast<size_t>(n) + 2 > capacity - used) return false;
        used += n;
    }
    boxes[used] = ']';
    boxes[used + 1] = 0;
    return true;
}

static esp_err_t frame(httpd_req_t *req)
{
    if (camera_status != ESP_OK)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(camera_status));
    const bool with_people = req->user_ctx == &people;
    const int threshold = with_people ? score_threshold(req) : 70;
    if (threshold < 20 || threshold > 95)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Use a threshold from 20 to 95");
    const int64_t started = esp_timer_get_time();
    auto *fb = esp_camera_fb_get();
    const int64_t captured = esp_timer_get_time();
    if (!valid_frame(fb)) {
        ESP_LOGW("sprout", "%s: %s after %lld ms", req->uri,
                 fb ? "invalid RGB565 frame" : "capture timeout", (captured - started) / 1000);
        if (fb) esp_camera_fb_return(fb);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No complete 160 x 120 RGB565 camera frame arrived");
    }
    const FrameReading reading = read_rgb565(fb->buf, fb->width * fb->height);
    const bool with_features = req->user_ctx == &projection;
    char boxes[256];
    const int64_t model_start = esp_timer_get_time();
    if (with_people && !detect_people(fb, threshold, boxes, sizeof(boxes))) {
        esp_camera_fb_return(fb);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Invalid detector output");
    }
    const size_t stride = fb->width * 2;
    const size_t crop = ((fb->height - 16) / 2) * stride + (fb->width - 16);

    if (with_features && lfm_project(weights, (uintptr_t)weights_end - (uintptr_t)weights,
                                    fb->buf + crop, fb->len - crop, stride,
                                    LFM_RGB565_BE, features, scratch) != 0) {
        esp_camera_fb_return(fb);
        ESP_LOGE("sprout", "Patch projection failed");
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Patch projection failed");
    }
    const int64_t model_end = esp_timer_get_time();
    // One lifetime buffer for the single worker, same capacity as frame2jpg.
    // Never fall back to internal RAM. Retry on the next frame after OOM.
    constexpr size_t capacity = 128 * 1024;
    static uint8_t *jpeg;
    if (!jpeg) jpeg = static_cast<uint8_t *>(
        heap_caps_malloc(capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    JpegSink sink{jpeg, capacity};
    const bool encoded = jpeg && frame2jpg_cb(fb, 75, JpegSink::append, &sink) && !sink.failed;
    const size_t size = sink.used;
    esp_camera_fb_return(fb);
    adjust_exposure(reading);
    if (!encoded || size < 4 || !jpeg || jpeg[0] != 255 || jpeg[1] != 216 ||
        jpeg[size-2] != 255 || jpeg[size-1] != 217) {
        ESP_LOGE("sprout", "Invalid JPEG (%u bytes)", (unsigned)size);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Frame encoding failed");
    }
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Frame-State", reading.status());
    char levels[48];
    snprintf(levels, sizeof(levels), "min %u, max %u, mean %u", reading.low, reading.high, reading.mean);
    httpd_resp_set_hdr(req, "X-Raw-Luma", levels);
    const int64_t prepared = esp_timer_get_time();
    if (with_people) httpd_resp_set_hdr(req, "X-People", boxes);
    char memory[32];
    snprintf(memory, sizeof(memory), "%u", (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    httpd_resp_set_hdr(req, "X-Min-Internal-Heap", memory);
    char timing[112];
    snprintf(timing, sizeof(timing), "capture;dur=%lld, process;dur=%lld, model;dur=%lld",
             (captured - started) / 1000, (prepared - captured) / 1000, (model_end - model_start) / 1000);
    httpd_resp_set_hdr(req, "Server-Timing", timing);
    httpd_resp_set_type(req, with_features ? "application/octet-stream" : "image/jpeg");
    esp_err_t err;
    if (with_features) {
        err = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(features), sizeof(features));
        if (err == ESP_OK) err = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(jpeg), size);
        if (err == ESP_OK) err = httpd_resp_send_chunk(req, nullptr, 0);
    } else {
        err = httpd_resp_send(req, reinterpret_cast<const char *>(jpeg), size);
    }
    if (err == ESP_OK) ++sent;
    static bool logged_preview, logged_features, logged_people;
    bool &logged = with_people ? logged_people : (with_features ? logged_features : logged_preview);
    if (err == ESP_OK && !logged) {
        ESP_LOGI("sprout", "%s sent %u JPEG bytes, %s, send %lld ms", req->uri,
                 (unsigned)size, timing, (esp_timer_get_time() - prepared) / 1000);
        logged = true;
    }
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
    if (!page(0))
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Sensor page select failed");
    const bool measured = write_checked(0x8c, 0xff, 0x09) &&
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

// Allocate camera interrupts from the camera core, away from Wi-Fi on CPU0.
static void camera_worker(void *parent)
{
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
    xTaskNotifyGive(static_cast<TaskHandle_t>(parent));
    httpd_req_t *req;
    for (;;) {
        // Leave the single slot occupied until the operation finishes. A slow
        // sensor test must not accumulate a backlog of obsolete preview requests.
        if (xQueuePeek(camera_requests, &req, portMAX_DELAY) != pdTRUE) continue;
        const unsigned before = sent.load();
        const bool test = req->method == HTTP_POST;
        const esp_err_t result = test ? sensor_test(req) : frame(req);
        if (!test && sent.load() == before) ++failed;
        if (result != ESP_OK) {
            ESP_LOGW("sprout", "Camera send failed: %s", esp_err_to_name(result));
            shutdown(httpd_req_to_sockfd(req), SHUT_RDWR);
        }
        xQueueReceive(camera_requests, &req, 0);
        ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_req_async_handler_complete(req));
        // Allow the idle task to run even with back-to-back HTTP clients.
        vTaskDelay(1);
    }
}

static esp_err_t request_camera(httpd_req_t *req)
{
    if (req->content_len)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Expected an empty request body");
    // The HTTP server task is the only producer.
    if (uxQueueSpacesAvailable(camera_requests) == 0) {
        ++busy;
        httpd_resp_set_status(req, "503 Service Unavailable");
        httpd_resp_set_hdr(req, "Retry-After", "1");
        return httpd_resp_sendstr(req, "Camera busy");
    }
    httpd_req_t *copy = nullptr;
    if (httpd_req_async_handler_begin(req, &copy) != ESP_OK) {
        ++failed;
        ESP_LOGE("sprout", "Camera request allocation failed");
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Camera request allocation failed");
    }
    if (xQueueSend(camera_requests, &copy, 0) != pdTRUE) {
        httpd_req_async_handler_complete(copy);
        return ESP_FAIL;
    }
    return ESP_OK;
}

static esp_err_t index_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, index_html);
}

extern "C" void app_main()
{
    if (ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_init()) != ESP_OK) return;
    // Probe camera DMA with the Wi-Fi radio already active.
    if (ESP_ERROR_CHECK_WITHOUT_ABORT(sprout_wifi_start()) != ESP_OK) return;
    camera_requests = xQueueCreate(1, sizeof(httpd_req_t *));
    if (!camera_requests || xTaskCreatePinnedToCore(camera_worker, "sprout_capture", 16384,
            xTaskGetCurrentTaskHandle(), 4, nullptr, 1) != pdPASS) {
        if (camera_requests) vQueueDelete(camera_requests);
        ESP_LOGE("sprout", "Insufficient memory for camera worker");
        sprout_wifi_button(report_health);
        return;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    httpd_config_t config_http = HTTPD_DEFAULT_CONFIG();
    config_http.lru_purge_enable = true;
    config_http.send_wait_timeout = 3;
    config_http.recv_wait_timeout = 3;
    httpd_handle_t server = nullptr;
    // Bound idle half-open sessions when a phone leaves without TCP FIN.
    config_http.keep_alive_enable = true;
    config_http.keep_alive_idle = 30;
    config_http.keep_alive_interval = 5;
    config_http.keep_alive_count = 3;
    if (ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_start(&server, &config_http)) != ESP_OK) {
        sprout_wifi_button(report_health);
        return;
    }
    const httpd_uri_t routes[] = {
        {.uri="/", .method=HTTP_GET, .handler=index_page, .user_ctx=nullptr},
        {.uri="/health", .method=HTTP_GET, .handler=health, .user_ctx=nullptr},
        {.uri="/capture.jpg", .method=HTTP_GET, .handler=request_camera, .user_ctx=nullptr},
        {.uri="/frame", .method=HTTP_GET, .handler=request_camera, .user_ctx=&projection},
        {.uri="/people.jpg", .method=HTTP_GET, .handler=request_camera, .user_ctx=&people},
        {.uri="/sensor-test", .method=HTTP_POST, .handler=request_camera, .user_ctx=nullptr}
    };
    bool ready = true;
    for (const auto &route : routes) {
        if (ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_register_uri_handler(server, &route)) != ESP_OK)
            ready = false;
    }
    if (ready) ESP_LOGI("sprout", "Dashboard ready");
    sprout_wifi_button(report_health);
}
