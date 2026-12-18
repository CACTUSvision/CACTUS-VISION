#pragma once
#include <cstddef>
#include <array>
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

// Exact RGB565 expansion, precomputed at compile time.
template<unsigned max> constexpr auto expand_channel()
{
    std::array<uint8_t, max+1> result{};
    for (unsigned i=0; i<=max; ++i) result[i] = (i*255 + max/2) / max;
    return result;
}

inline FrameReading read_rgb565(const uint8_t *buf, size_t pixels)
{
    static constexpr auto channel5 = expand_channel<31>();
    static constexpr auto channel6 = expand_channel<63>();
    unsigned sum = 0, low = 255, high = 0, white = 0;
    for (size_t i = 0; i < pixels; ++i) {
        const unsigned word = (buf[2*i] << 8) | buf[2*i+1];
        const unsigned r = channel5[word >> 11];
        const unsigned g = channel6[(word >> 5) & 63];
        const unsigned b = channel5[word & 31];
        const unsigned y = (77*r + 150*g + 29*b + 128) >> 8;
        sum += y;
        if (y < low) low = y;
        if (y > high) high = y;
        if (r >= 240 && g >= 240 && b >= 240) ++white;
    }
    return {static_cast<unsigned>(sum / pixels), low, high, static_cast<unsigned>(100 * white / pixels)};
}
