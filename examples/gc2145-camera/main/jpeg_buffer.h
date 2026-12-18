#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

// The camera library ignores short writes. Latch any error until the next frame.
struct JpegBuffer {
    uint8_t *data;
    size_t capacity;
    size_t size = 0;
    bool failed = false;

    static size_t append(void *ctx, size_t index, const void *src, size_t count)
    {
        auto &out = *static_cast<JpegBuffer *>(ctx);
        if (out.failed || !out.data || index != out.size || count > out.capacity - out.size ||
            (count && !src)) {
            out.failed = true;
            return 0;
        }
        if (count) std::memcpy(out.data + index, src, count);
        out.size += count;
        return count;
    }

    bool complete() const
    {
        return !failed && size >= 4 && data[0] == 0xff && data[1] == 0xd8 &&
               data[size-2] == 0xff && data[size-1] == 0xd9;
    }
};
