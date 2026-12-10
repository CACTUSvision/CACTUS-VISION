#pragma once
#include "driver/ledc.h"
#include "esp_camera.h"

// Configuration used on the tested dual-USB N16R8 carrier. Check other PCB revisions.
#define S3_VISION_CAM_PIN_PWDN  (-1)
#define S3_VISION_CAM_PIN_RESET (-1)
#define S3_VISION_CAM_PIN_XCLK  (15)
#define S3_VISION_CAM_PIN_SIOD  (4)
#define S3_VISION_CAM_PIN_SIOC  (5)

#define S3_VISION_CAM_PIN_D7    (16)
#define S3_VISION_CAM_PIN_D6    (17)
#define S3_VISION_CAM_PIN_D5    (18)
#define S3_VISION_CAM_PIN_D4    (12)
#define S3_VISION_CAM_PIN_D3    (10)
#define S3_VISION_CAM_PIN_D2    (8)
#define S3_VISION_CAM_PIN_D1    (9)
#define S3_VISION_CAM_PIN_D0    (11)

#define S3_VISION_CAM_PIN_VSYNC (6)
#define S3_VISION_CAM_PIN_HREF  (7)
#define S3_VISION_CAM_PIN_PCLK  (13)

#define S3_VISION_CAM_XCLK_HZ       10000000
#define S3_VISION_CAM_LEDC_TIMER    LEDC_TIMER_0
#define S3_VISION_CAM_LEDC_CHANNEL  LEDC_CHANNEL_0
#define S3_VISION_CAM_PIXEL_FORMAT  PIXFORMAT_RGB565
#define S3_VISION_CAM_FRAME_SIZE    FRAMESIZE_QQVGA   /* 160x120 */
#define S3_VISION_CAM_JPEG_QUALITY  12               /* 0..63, lower = higher quality */
#define S3_VISION_CAM_FB_COUNT      1
#define S3_VISION_CAM_FB_LOCATION   CAMERA_FB_IN_PSRAM
#define S3_VISION_CAM_GRAB_MODE     CAMERA_GRAB_WHEN_EMPTY
#define S3_VISION_CAM_SCCB_PORT     0                /* Default I2C port if SDA == -1 */

static inline camera_config_t board_profile_camera_config(void)
{
    camera_config_t cfg = {};
    cfg.pin_pwdn = S3_VISION_CAM_PIN_PWDN;
    cfg.pin_reset = S3_VISION_CAM_PIN_RESET;
    cfg.pin_xclk = S3_VISION_CAM_PIN_XCLK;
    cfg.pin_sccb_sda = S3_VISION_CAM_PIN_SIOD;
    cfg.pin_sccb_scl = S3_VISION_CAM_PIN_SIOC;
    cfg.pin_d7 = S3_VISION_CAM_PIN_D7;
    cfg.pin_d6 = S3_VISION_CAM_PIN_D6;
    cfg.pin_d5 = S3_VISION_CAM_PIN_D5;
    cfg.pin_d4 = S3_VISION_CAM_PIN_D4;
    cfg.pin_d3 = S3_VISION_CAM_PIN_D3;
    cfg.pin_d2 = S3_VISION_CAM_PIN_D2;
    cfg.pin_d1 = S3_VISION_CAM_PIN_D1;
    cfg.pin_d0 = S3_VISION_CAM_PIN_D0;
    cfg.pin_vsync = S3_VISION_CAM_PIN_VSYNC;
    cfg.pin_href = S3_VISION_CAM_PIN_HREF;
    cfg.pin_pclk = S3_VISION_CAM_PIN_PCLK;
    cfg.xclk_freq_hz = S3_VISION_CAM_XCLK_HZ;
    cfg.ledc_timer = S3_VISION_CAM_LEDC_TIMER;
    cfg.ledc_channel = S3_VISION_CAM_LEDC_CHANNEL;
    cfg.pixel_format = S3_VISION_CAM_PIXEL_FORMAT;
    cfg.frame_size = S3_VISION_CAM_FRAME_SIZE;
    cfg.jpeg_quality = S3_VISION_CAM_JPEG_QUALITY;
    cfg.fb_count = S3_VISION_CAM_FB_COUNT;
    cfg.fb_location = S3_VISION_CAM_FB_LOCATION;
    cfg.grab_mode = S3_VISION_CAM_GRAB_MODE;
    cfg.sccb_i2c_port = S3_VISION_CAM_SCCB_PORT;
    cfg.jpeg_buffer_size = 0;
    return cfg;
}
