#include "../main/jpeg_sink.h"
#include <cassert>

int main()
{
    uint8_t buffer[5] = {0, 0, 0, 0, 42};
    const uint8_t jpeg[] = {255, 216, 255, 217};
    for (int i = 0; i < 10000; ++i) {
        JpegSink s{buffer, 4};
        assert(s.append(&s, 0, jpeg, 2) == 2);
        assert(s.append(&s, 2, jpeg + 2, 2) == 2);
        assert(s.append(&s, 4, nullptr, 0) == 0);
        assert(!s.failed && s.used == 4 && !memcmp(buffer, jpeg, 4));
        assert(s.append(&s, 4, jpeg, 1) == 0 && s.failed && buffer[4] == 42);
    }
    JpegSink s{buffer, 4};
    assert(s.append(&s, 1, jpeg, 3) == 0 && s.failed);
    assert(s.append(&s, 0, jpeg, 4) == 0 && s.used == 0);
    JpegSink large{buffer, 4};
    assert(large.append(&large, 0, jpeg, SIZE_MAX) == 0 && large.failed);
    JpegSink empty{buffer, 4};
    assert(empty.append(&empty, 0, nullptr, 4) == 0 && empty.failed);
}
