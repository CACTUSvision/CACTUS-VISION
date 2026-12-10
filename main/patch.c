#include "patch.h"
#include <string.h>
static float bf16_value(const uint8_t *p) {
    uint32_t bits = ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 24);
    float value;
    memcpy(&value, &bits, 4);
    return value;
}
static float channel(unsigned value) {
    float f = (float)value * (2.0f / 255.0f) - 1.0f;
    uint32_t bits;
    memcpy(&bits, &f, 4);
    bits = (bits + 0x7fff + ((bits >> 16) & 1u)) & 0xffff0000u;
    memcpy(&f, &bits, 4);
    return f;
}
int lfm_project(const uint8_t *weights, size_t weight_bytes, const uint8_t *pixels,
                size_t available, size_t stride, lfm_format format,
                float out[LFM_FEATURES], float scratch[LFM_FEATURES]) {
    if (!weights || weight_bytes != LFM_WEIGHT_BYTES || !pixels || !out || !scratch ||
        out == scratch || (unsigned)format > LFM_RGB565_LE) return -1;
    size_t bpp = format == LFM_RGB888 ? 3 : 2;
    size_t row = 16 * bpp;
    if (stride < row || available < row || stride > (available - row) / 15) return -1;
    for (unsigned y = 0; y < 16; ++y) {
        const uint8_t *p = pixels + y * stride;
        for (unsigned x = 0; x < 16; ++x, p += bpp) {
            unsigned r, g, b;
            if (format == LFM_RGB888) {
                r = p[0]; g = p[1]; b = p[2];
            } else {
                unsigned word = format == LFM_RGB565_BE ? (p[0] << 8) | p[1] : (p[1] << 8) | p[0];
                r = word >> 11; g = (word >> 5) & 63; b = word & 31;
                r = (r << 3) | (r >> 2); g = (g << 2) | (g >> 4); b = (b << 3) | (b >> 2);
            }
            float *rgb = scratch + (y * 16 + x) * 3;
            rgb[0] = channel(r); rgb[1] = channel(g); rgb[2] = channel(b);
        }
    }
    const uint8_t *matrix = weights + 2 * LFM_FEATURES;
    for (unsigned i = 0; i < LFM_FEATURES; ++i) {
        float dot = bf16_value(weights + i * 2);
        for (unsigned j = 0; j < LFM_FEATURES; ++j, matrix += 2)
            dot += bf16_value(matrix) * scratch[j];
        out[i] = dot;
    }
    return 0;
}
