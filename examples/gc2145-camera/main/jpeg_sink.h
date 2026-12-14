#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// The camera component ignores short callback writes. Latch any overflow,
// reject non-contiguous chunks and never return a partial JPEG as success.
struct JpegSink {
    uint8_t *buffer;
    size_t capacity;
    size_t used = 0;
    bool failed = false;

    static size_t append(void *arg, size_t index, const void *data, size_t len)
    {
        auto &s = *static_cast<JpegSink *>(arg);
        if (s.failed || index != s.used || len > s.capacity - s.used || (len && !data)) {
            s.failed = true;
            return 0;
        }
        if (len) std::memcpy(s.buffer + index, data, len);
        s.used += len;
        return len;
    }
};
