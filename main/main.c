#include <math.h>
#include "esp_log.h"
#include "patch.h"
#include "golden.h"
extern const uint8_t start[] asm("_binary_projection_bin_start");
extern const uint8_t end[] asm("_binary_projection_bin_end");
static uint8_t pixels[768];
static float out[768], scratch[768];
void app_main(void) {
    for (unsigned i = 0; i < sizeof(pixels); ++i) pixels[i] = (i * 37u + i / 13u) & 255;
    if (lfm_project(start, (uintptr_t)end - (uintptr_t)start, pixels, sizeof pixels, 48, LFM_RGB888, out, scratch)) {
        ESP_LOGE("Cactus Vision Sprout", "Self-test input or weight length failed");
        return;
    }
    float largest = 0;
    for (unsigned i = 0; i < 768; ++i) {
        float error = fabsf(out[i] - golden[i]);
        if (!isfinite(error) || error > 0.0001f) {
            ESP_LOGE("Cactus Vision Sprout", "Self-test failed at %u: error %g", i, (double)error);
            return;
        }
        if (error > largest) largest = error;
    }
    ESP_LOGI("Cactus Vision Sprout", "PATCH SELF-TEST PASS: 768 features; max error %g", (double)largest);
}
