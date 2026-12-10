"""Run from any directory. With --golden, regenerate the target self-test vector."""
import ctypes as C
import hashlib
import math
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
raw = (root / "main/projection.bin").read_bytes()
assert len(raw) == 1181184
def bf(v):
    return struct.unpack("<f", struct.pack("<I", v << 16))[0]

params = [bf(v) for (v,) in struct.iter_unpack("<H", raw)]
bias, weights = params[:768], params[768:]
def normalized(v):
    bits, = struct.unpack("<I", struct.pack("<f", (v / 255 - .5) / .5))
    return bf((bits + 32767 + ((bits >> 16) & 1)) >> 16)
def reference(rgb):
    x = list(map(normalized, rgb))
    return [b + math.fsum(a * v for a, v in zip(weights[i*768:(i+1)*768], x))
            for i, b in enumerate(bias)]

rgb = bytes((i * 37 + i // 13) % 256 for i in range(768))
expected = reference(rgb)
if "--golden" in sys.argv:
    (root / "main/golden.h").write_text("static const float golden[768] = {\n" +
        ",\n".join(format(v, ".12e") + "f" for v in expected) + "\n};\n")

with tempfile.TemporaryDirectory() as tmp:
    lib = Path(tmp) / "libpatch.so"
    subprocess.run(["cc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-shared",
                    "-fPIC", str(root / "main/patch.c"), "-o", str(lib)], check=True)
    run = C.CDLL(str(lib)).lfm_project
    run.argtypes = [C.c_char_p,C.c_size_t,C.c_char_p,C.c_size_t,C.c_size_t,C.c_int,
                    C.POINTER(C.c_float),C.POINTER(C.c_float)]
    out, scratch = (C.c_float*768)(), (C.c_float*768)()
    def check(data, stride, fmt, want):
        assert run(raw,len(raw),data,len(data),stride,fmt,out,scratch)==0
        error = max(abs(a-b) for a,b in zip(out,want))
        assert all(math.isfinite(a) for a in out) and error < .0001, error
        print(f"PASS format={fmt} stride={stride} max_absolute_error={error:.8g}")
    check(rgb,48,0,expected)
    check(bytes(768),48,0,reference(bytes(768)))
    check(bytes([255])*768,48,0,reference(bytes([255])*768))
    words = [(i * 2909 + 71) % 65536 for i in range(256)]
    unpacked = []
    for word in words:
        r,g,b = word>>11,(word>>5)&63,word&31
        unpacked.extend([(r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2)])
    for fmt, order in [(1,"big"),(2,"little")]:
        rows = [b"".join(v.to_bytes(2,order) for v in words[y:y+16]) for y in range(0,256,16)]
        check(b"pad".join(rows),35,fmt,reference(unpacked))
    for length,available,stride,fmt in [(len(raw)-1,768,48,0),(len(raw),767,48,0),
                                        (len(raw),768,47,0),(len(raw),768,48,3)]:
        assert run(raw,length,rgb,available,stride,fmt,out,scratch)==-1
    print("PASS invalid arguments (4 cases)")
print("Weights SHA-256", hashlib.sha256(raw).hexdigest())
