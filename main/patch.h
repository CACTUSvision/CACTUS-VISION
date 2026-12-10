#pragma once
#include <stddef.h>
#include <stdint.h>
#define LFM_FEATURES 768
#define LFM_WEIGHT_BYTES (2u * (LFM_FEATURES + LFM_FEATURES * LFM_FEATURES))
typedef enum { LFM_RGB888, LFM_RGB565_BE, LFM_RGB565_LE } lfm_format;
/* A 16 by 16 crop in a caller-owned image. Output and scratch each require
 * 768 floats, disjoint from one another and from both input buffers.
 * stride is in bytes and available counts bytes from the crop's top-left. */
int lfm_project(const uint8_t *weights, size_t weight_bytes, const uint8_t *pixels,
                size_t available, size_t stride, lfm_format format,
                float out[LFM_FEATURES], float scratch[LFM_FEATURES]);
