# GC2145 camera trial on ESP32-S3 N16R8

The camera creates its own WPA2 network at startup. An earlier router-based build captured complete 160 × 120 RGB565 frames on three boots. See the [trial record](../../docs/verified-trials.md) for that hardware history.

## Hardware

The tested carrier had 16 MiB flash, 8 MiB octal PSRAM and an M21-45 camera flex. SCCB returned PID `0x2145` at `0x3c`. Match the connector layout and wiring before using another carrier.

| Signal | GPIO |
| --- | --- |
| XCLK | 15 |
| SCCB SDA / SCL | 4 / 5 |
| D0 through D7 | 11, 9, 8, 10, 12, 18, 17, 16 |
| VSYNC / HREF / PCLK | 6 / 7 / 13 |
| Sensor reset / power down | Unassigned |

## Build

Clone the full repository. The example links the same patch projection and weights as the root self-test. In an activated ESP-IDF 5.5.6 environment, run these commands from this example directory. IDF Component Manager resolves the versions pinned in `main/idf_component.yml`.

```sh
idf.py set-target esp32s3
idf.py build
```

## Connect directly

1. Set `PORT` to the board's serial device. For an existing Sprout installation with a compatible partition table, use `idf.py -p "$PORT" app-flash monitor`. For a fresh board, use `idf.py -p "$PORT" flash monitor`.
2. At 115200 baud, read the `Direct Wi-Fi` and `Wi-Fi password` lines. Press reset to print them again. The board creates its own key on first boot and saves it in NVS. Remove the password from shared logs.
3. Join `Cactus-Vision-XXXX` and stay connected when your device reports no internet access. Wait for `Dashboard ready`, then open `http://192.168.4.1/`. The AP allows two clients and serves DHCP.
4. Try `/capture.jpg` for a single image. Expand **Sprout model output** to request `/frame`, which contains 768 little-endian float32 features from the centre 16 × 16 patch followed by the corresponding JPEG.

## Host checks

From this example directory, run the RGB565 statistics regression. From the repository root, run `python3 tests/reference.py` to validate the model output against reference fixtures.

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_reading.cpp -o /tmp/sprout-frame-reading
/tmp/sprout-frame-reading
node tests/dashboard.mjs
```

The original Sprout source uses the [project license](../../LICENSE). The [model license](../../LICENSE-model.txt) and [attribution](../../NOTICE.md) cover the embedded projection weights. ESP32 Camera and ESP JPEG are Espressif components resolved by the build.
