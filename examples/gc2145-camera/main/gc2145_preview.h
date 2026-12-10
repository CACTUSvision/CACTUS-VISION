#pragma once
#include <cstddef>
#include <cstdint>

struct FrameReading {
    unsigned mean;
    unsigned low;
    unsigned high;
    unsigned white_percent;
    const char *status() const {
        if (white_percent >= 98) return "white";
        if (high <= 8) return "dark";
        if (high - low <= 4) return "flat";
        return "scene";
    }
};

inline FrameReading read_rgb565(const uint8_t *buf, size_t pixels)
{
    unsigned sum = 0, low = 255, high = 0, white = 0;
    for (size_t i = 0; i < pixels; ++i) {
        const unsigned word = (buf[2*i] << 8) | buf[2*i+1];
        const unsigned r = ((word >> 11) * 255 + 15) / 31;
        const unsigned g = (((word >> 5) & 63) * 255 + 31) / 63;
        const unsigned b = ((word & 31) * 255 + 15) / 31;
        const unsigned y = (77*r + 150*g + 29*b + 128) >> 8;
        sum += y;
        if (y < low) low = y;
        if (y > high) high = y;
        if (r >= 240 && g >= 240 && b >= 240) ++white;
    }
    return {static_cast<unsigned>(sum / pixels), low, high, static_cast<unsigned>(100 * white / pixels)};
}
