#include "../main/gc2145_preview.h"
#include <array>
#include <cassert>
#include <cstring>

int main()
{
    const uint8_t white[] = {0xff, 0xff};
    const uint8_t black[] = {0x00, 0x00};
    const uint8_t gray[] = {0x84, 0x10};
    const uint8_t red_blue[] = {0xf8, 0x00, 0x00, 0x1f};
    assert(std::strcmp(read_rgb565(white, 1).status(), "white") == 0);
    assert(std::strcmp(read_rgb565(black, 1).status(), "dark") == 0);
    assert(std::strcmp(read_rgb565(gray, 1).status(), "flat") == 0);
    const auto mixed = read_rgb565(red_blue, 2);
    assert(std::strcmp(mixed.status(), "scene") == 0);
    assert(mixed.low == 29 && mixed.high == 77 && mixed.mean == 53);
    std::array<uint8_t, 200> clipped {};
    clipped.fill(0xff);
    clipped[0] = clipped[1] = clipped[2] = clipped[3] = 0;
    assert(std::strcmp(read_rgb565(clipped.data(), 100).status(), "white") == 0);
    clipped[4] = clipped[5] = 0;
    assert(std::strcmp(read_rgb565(clipped.data(), 100).status(), "scene") == 0);
}
