#include "../main/jpeg_buffer.h"
#include <cassert>
int main() {
    uint8_t data[5] = {0,0,0,0,42};
    const uint8_t jpeg[] = {255,216,255,217};
    JpegBuffer out{data,4};
    assert(!out.complete());
    assert(out.append(&out,0,jpeg,2)==2);
    assert(!out.complete());
    assert(out.append(&out,2,jpeg+2,2)==2);
    assert(out.append(&out,4,nullptr,0)==0 && out.complete());
    assert(out.append(&out,4,jpeg,1)==0 && !out.complete() && data[4]==42);
    out={data,4};
    assert(out.append(&out,1,jpeg,3)==0 && out.failed);
    out={data,4};
    assert(out.append(&out,0,nullptr,4)==0 && out.failed);
    out={data,4};
    assert(out.append(&out,0,jpeg,4)==4 && out.complete());
}
