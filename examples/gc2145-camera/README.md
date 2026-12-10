# GC2145 camera trial on ESP32-S3 N16R8

A physical dual-USB S3 board detected its onboard GC2145, captured a complete 160 × 120 RGB565 frame on three boots and obtained a router IPv4 address on two. The source here preserves the frame handler, sensor settings, station-mode Wi-Fi and page used in that trial. The dashboard can stall after association. Contributors can reproduce it using [issue #1](https://github.com/CACTUSvision/CACTUS-VISION/issues/1). See the [trial record](../../docs/verified-trials.md) for the limits of each result.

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

## Provision a test board

The application expects the NVS namespace `sprout_wifi` with two string keys named `ssid` and `password`. An already provisioned board with this example's partition table can be updated with `idf.py -p "$PORT" app-flash monitor`. For a fresh, dedicated test board, set `PORT` to its USB serial device and use the steps below. Flashing replaces its firmware. Writing the generated NVS partition replaces existing NVS settings.

1. Create a local, ignored credentials file. The generator reads the password from the terminal with echo disabled. Run in the activated ESP-IDF shell.

   ```sh
   umask 077
   mkdir -p private
   python -c 'import csv
   from getpass import getpass
   ssid = input("Wi-Fi SSID: ")
   password = getpass("Wi-Fi password: ")
   with open("private/wifi.csv", "w", newline="") as stream:
       csv.writer(stream).writerows([
           ("key", "type", "encoding", "value"),
           ("sprout_wifi", "namespace", "", ""),
           ("ssid", "data", "string", ssid),
           ("password", "data", "string", password),
       ])'
   python "$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" \
     generate private/wifi.csv private/wifi.bin 0x6000
   ```

2. In the same POSIX shell, flash the application, bootloader and table, then write the dedicated NVS partition and monitor the next boot.

   ```sh
   idf.py -p "$PORT" flash
   python "$IDF_PATH/components/partition_table/parttool.py" --port "$PORT" \
     write_partition --partition-name nvs --input private/wifi.bin
   idf.py -p "$PORT" monitor
   ```

3. On a client connected to the same LAN, open the numeric URL printed after `Dashboard`. Try `/capture.jpg` for a single JPEG. Expand **Sprout model output** to request `/frame`, which contains 768 little-endian float32 features followed by a JPEG from the same capture. The board's input is the central 16 × 16 patch. The local name is `sprout-camera.local` on networks that support mDNS.

## Host checks

From this example directory, run the RGB565 statistics regression. From the repository root, run `python3 tests/reference.py` to validate the model output against reference fixtures.

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_reading.cpp -o /tmp/sprout-frame-reading
/tmp/sprout-frame-reading
```

The original Sprout source uses the [project license](../../LICENSE). The [model license](../../LICENSE-model.txt) and [attribution](../../NOTICE.md) cover the embedded projection weights. ESP32 Camera, ESP JPEG and mDNS are Espressif components resolved by the build.
