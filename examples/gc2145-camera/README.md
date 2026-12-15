# Offline person detection on ESP32-S3 N16R8

**Installing on a board?** [Download the prebuilt camera firmware and follow the setup guide](../../firmware/CAMERA.md). The build steps below are for developers.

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

The BOOT control assumes an active-low switch on GPIO0. Use a USB data cable and a phone or laptop with Wi-Fi.

## Build

Clone the full repository. The example links the same patch projection and weights as the root self-test. In an activated ESP-IDF 5.5.6 environment, run these commands from this example directory. IDF Component Manager resolves the versions pinned in `main/idf_component.yml`.

```sh
idf.py set-target esp32s3
idf.py build
```

The build targets a 3 MiB factory app at `0x10000` and a 24 KiB NVS partition at `0x9000`. It includes the GC2145 sensor driver, selects size optimisation and strips ESP-DL operators using the selected model. Start in a fresh checkout or regenerate the example sdkconfig with `idf.py set-target esp32s3` after saving custom settings. The component manager reads [dependencies.lock](dependencies.lock). If the size check fails, check the generated sdkconfig against [sdkconfig.defaults](sdkconfig.defaults) before programming.

## Connect directly

1. Set `PORT` to the board's serial device. For an existing compatible Sprout installation use `idf.py -p "$PORT" app-flash monitor`. A web flasher can write just `build/sprout_camera.bin` at `0x10000` with full erase disabled. For a fresh board use `idf.py -p "$PORT" flash monitor` to install the bootloader, table and application together.
2. Read `Direct Wi-Fi` and `Dashboard ready` at 115200 baud. After startup, briefly press and release **BOOT** to print the password privately. This version creates a fresh key on first upgrade. Forget the previous network on clients that saved the old key. To rotate the key, hold **BOOT** for at least three seconds while the application is running and release it. The board restarts. Tap **BOOT** again after startup for the new key.
3. Join `Cactus-Vision-XXXX`, stay connected without internet and open [the dashboard](http://192.168.4.1/). WPA2 controls network access. Both connected clients share the same HTTP camera controls. Keep the password private and remove it from any shared serial transcript.
4. Start with a moving target in good light. Enable **Detect people** and move from one edge of the view to the other. Adjust the minimum score between 20% and 95%. The count applies to the displayed frame and can vary with lighting, pose and distance. Opening **Sprout centre patch** switches to inspecting the central square.

## Data and timing

| GET route | Response |
| --- | --- |
| `/capture.jpg` | A 160 × 120 JPEG |
| `/people.jpg?threshold=70` | JPEG with `X-People` JSON from the same capture. Each entry is `[left,top,right,bottom,scorePercent]` in inclusive source pixels. The detector returns up to ten boxes. The default score threshold is 70%. |
| `/frame` | 768 little-endian float32 values followed by the corresponding JPEG at byte 3,072 |

Espressif's [pedestrian detector](https://github.com/espressif/esp-dl/tree/17a7e66c9fe91912b4dcd9df799a0bb48455264d/models/pedestrian_detect) preprocesses the full RGB565 image for the 224 × 224 model. The first request includes model loading. The detector and the [Sprout projection](../../docs/model-port.md) run on demand. One worker owns the sensor. A simultaneous camera request can return HTTP 503 with a one-second retry interval. The client clears stale boxes on mode changes and retries interrupted requests.

`Server-Timing` reports capture wait, processing (including the model and JPEG conversion), and model duration in milliseconds. The dashboard estimates displayed FPS from successive decoded frames. `X-Min-Internal-Heap` is the low-water mark in bytes for internal 8-bit heap since boot.

## Measure a physical board

Install Pillow on the host before joining the hotspot. Close other camera tabs, join the hotspot and run from this directory.

```sh
python3 -m pip install Pillow
python3 tests/bench_camera.py --samples 30
python3 tests/bench_camera.py --mode people --samples 100 --threshold 70
```

The benchmark decodes JPEGs, checks feature and detection formats and prints aggregate JSON. It saves no photos. Validated FPS includes HTTP and host validation time. A nonzero exit status indicates a failed request or invalid response. Repeat with a labelled empty scene and a consenting person in view. See the [test plan](../../handover.md) for accuracy scoring.

## Host checks

From this example directory, run the RGB565 statistics regression. From the repository root, run `python3 tests/reference.py` to validate the model output against reference fixtures.

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_reading.cpp -o /tmp/sprout-frame-reading
/tmp/sprout-frame-reading
node tests/dashboard.mjs
```

The original Sprout source uses the [project license](../../LICENSE). The [model license](../../LICENSE-model.txt) covers the embedded projection weights. See the [model credits](../../NOTICE.md) and the licenses in the managed component directories.
