<img src="assets/sprout-mascot.png" alt="Sprout, the project mascot" align="right" width="136">

# CACTUS VISION · Sprout

**Offline computer vision on an ESP32-S3.** Connect a phone to the camera’s own Wi-Fi and open the dashboard in a browser. The board handles capture and inference locally.

[Build the camera](examples/gc2145-camera/) · [Contribute](CONTRIBUTING.md) · [Open issues](https://github.com/CACTUSvision/CACTUS-VISION/issues) · [Test history](docs/verified-trials.md)

## Choose a starting point

| Goal | Start here | What to expect |
| --- | --- | --- |
| Explore without hardware | [Run the host checks](CONTRIBUTING.md#run-the-host-checks) | Projection fixtures, RGB565 statistics and a simulated dashboard |
| Use a GC2145 camera | [Camera project](examples/gc2145-camera/) | Preview, person detection and feature inspection |
| Verify the projection on an S3 | [Flash the standalone self-test](firmware/FLASHING.md) | A single pass or fail message over UART |

> [!IMPORTANT]
> The root build and the ZIP in `firmware/` run the **self-test**. Flashing the merged image replaces the camera app. For the dashboard, build from `examples/gc2145-camera/`.

## Try the camera

Use an ESP32-S3 N16R8 with 16 MiB flash, 8 MiB octal PSRAM and a GC2145 matching the [pin map](examples/gc2145-camera/#hardware). From the repository root in an ESP-IDF 5.5.6 shell, run

```sh
cd examples/gc2145-camera
idf.py set-target esp32s3
idf.py build
idf.py -p YOUR_SERIAL_PORT flash monitor
```

Replace `YOUR_SERIAL_PORT` with the board’s serial device. After **Dashboard ready**, tap **BOOT** to read the private key over UART at 115200 baud. Join `Cactus-Vision-XXXX` and open [192.168.4.1](http://192.168.4.1/). Keep the connection when your phone reports no internet.

- **Detect people** runs Espressif’s ESPDet-Pico on the full 160 × 120 frame and draws boxes with scores.
- **Sprout centre patch** projects the middle 16 × 16 pixels into 768 features using Liquid AI’s LFM2-VL-450M weights. This mode inspects features independently of the detector.

**Validation status.** The detector firmware compiles for ESP32-S3 and the simulated dashboard tests pass. An earlier hotspot build captured a frame and started the server on hardware. First inference and sustained streaming on the current build still need [physical testing](handover.md).

## Help build Sprout

| Area | Contribution | Hardware |
| --- | --- | --- |
| Python | [Test the benchmark with synthetic images](https://github.com/CACTUSvision/CACTUS-VISION/issues/2) | None |
| Browser UI | [Check detection labels on narrow screens](https://github.com/CACTUSvision/CACTUS-VISION/issues/4) | None |
| Embedded vision | [Measure detection on a real camera](https://github.com/CACTUSvision/CACTUS-VISION/issues/3) | S3 + GC2145 |

Read the [contributor guide](CONTRIBUTING.md) for setup, tests and reporting. The [model notes](docs/model-port.md) cover the projection and memory budget.

## Standalone self-test reference

<details>
<summary>Downloads, browser and terminal flashing, build instructions and troubleshooting</summary>

## Standalone projection self-test

The remaining instructions on this page apply to the self-test. Flashing the merged self-test replaces an installed camera application.

| Release detail | Value |
| --- | --- |
| Target | ESP32-S3 N16R8 · 16 MiB flash, 8 MiB PSRAM |
| Firmware | Standalone patch-projection self-test |
| Merged binary address | `0x0` |
| Test output | UART0 at 115200 baud |
| Verification | Five host image fixtures and an ESP32-S3 QEMU boot. Physical-board validation is pending. |
| Licensing | MIT for original Sprout code. LFM Open License v1.0 for Liquid AI weights, including the copy in the firmware. |

This release exercises the same projection you can call from your own firmware. It runs entirely on the board. A live camera feed, dashboard, object detector, and caption generator are outside the scope of this build.

## Quick start · Flash from your browser

You need the S3 board, a USB **data** cable, and desktop Chrome or Edge. On a dual-USB board, use the port wired to the USB-to-UART bridge to see the self-test output. The actual port name depends on your board.

**Commercial use.** The Sprout code is MIT-licensed. The included weights, including those in the flash image, use Liquid AI’s LFM Open License v1.0. Section 5 sets a US$10 million annual-revenue threshold for commercial use. If your legal entity is at or above that threshold, confirm licensing with Liquid AI before shipping. The license defines the entity and explains the qualified nonprofit provision. [Model license](LICENSE-model.txt) · [Liquid AI’s licensing guide](https://www.liquid.ai/lfm-license)

1. Download and extract [Cactus-Vision-Sprout-ESP32S3.zip](https://raw.githubusercontent.com/CACTUSvision/CACTUS-VISION/main/firmware/Cactus-Vision-Sprout-ESP32S3.zip). It includes the firmware, checksum, flashing instructions, and license texts. Keep the notices with copies you share. Select `firmware/Cactus-Vision-Sprout-Selftest.bin` inside the extracted folder when the flasher asks for a file.
2. Connect the board and close other serial monitors. Open [Espressif’s web flasher](https://espressif.github.io/esptool-js/), select **Connect**, and choose the board’s USB port. Start at **115200 baud**.
3. Add the downloaded binary as **one file** and set its flash address to **`0x0`**. Programming replaces the board’s bootloader, partition table, and application. Use a spare board or back up firmware you need. A full-chip erase is unnecessary.
4. Select **Program** and wait for successful verification. Disconnect the flasher to release the serial port.
5. Open a serial monitor on the same UART port at **115200**, then tap **EN/RST**. Look for `Cactus Vision Sprout: PATCH SELF-TEST PASS: 768 features`. The numerical error follows the message. The test runs once per boot.

## Flash from a terminal

From the repository root or the extracted release folder containing `firmware/`, install esptool in a virtual environment. Python 3.11 or 3.12 is a suitable choice. The commands below use esptool 5 and pySerial.

**macOS or Linux**

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "esptool>=5,<6" pyserial
python -m serial.tools.list_ports -v
```

Set the port to the one you found. On Linux it might be `/dev/ttyACM0` or `/dev/ttyUSB0`.

```sh
PORT=/dev/cu.usbmodem101
python -m esptool --chip esp32s3 --port "$PORT" --baud 115200 write-flash 0x0 firmware/Cactus-Vision-Sprout-Selftest.bin
python -m serial.tools.miniterm "$PORT" 115200
```

**Windows PowerShell**

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install "esptool>=5,<6" pyserial
.\.venv\Scripts\python.exe -m serial.tools.list_ports -v
$port = "COM5"   # Replace with the board's port
.\.venv\Scripts\python.exe -m esptool --chip esp32s3 --port $port --baud 115200 write-flash 0x0 firmware/Cactus-Vision-Sprout-Selftest.bin
.\.venv\Scripts\python.exe -m serial.tools.miniterm $port 115200
```

Tap **EN/RST** after opening the monitor. Press **Ctrl+]** to exit miniterm. With an existing esptool 4.x environment, the equivalent subcommand is `write_flash`.

## Other ESP32 tools

| Tool | How to use it |
| --- | --- |
| ESP-IDF terminal or Espressif IDE | Open the repository root as an ESP-IDF project. Use the source build instructions below. |
| VS Code with the Espressif extension | Open the root folder, select target **esp32s3**, select the serial port, then use **Build, Flash and Monitor**. |
| Arduino IDE | Use **Tools → Port** and **Serial Monitor** at 115200 to read the result after flashing. The source project uses ESP-IDF and provides a merged binary for the browser or esptool. |
| Espressif Flash Download Tool for Windows | Select **ESP32-S3**, enable one binary row, select the merged file, enter **0x0**, choose the COM port, and start programming. The tested image uses DIO, 80 MHz flash, and 16 MiB flash. |

## Build from source

Open an **ESP-IDF 5.5.6** shell in the repository root. The weights are already included. The default configuration and partition table are checked in.

```sh
idf.py set-target esp32s3
idf.py build
idf.py -p YOUR_SERIAL_PORT flash monitor
```

Replace `YOUR_SERIAL_PORT` with your board’s port. Exit the IDF monitor with **Ctrl+]**. To produce a new merged image for the web flasher, run `idf.py merge-bin` and use `build/merged-binary.bin` at `0x0`.

## Use the layer in a camera project

`main/patch.h` exposes `lfm_project`. Pass a valid 16 × 16 crop, its actual row stride in bytes, the bytes available from the crop origin, and an explicit format: RGB888, RGB565 big-endian, or RGB565 little-endian. Allocate separate arrays of 768 floats for output and scratch. The weights stay in mapped flash. For the GC2145, confirm byte order using a known red or blue target. The output is a feature vector before positional embeddings. See [the integration notes and memory budget](docs/model-port.md) and [the working caller](main/main.c).

## Verify and troubleshoot

- **Check the download.** From the repository root on macOS run `(cd firmware && shasum -a 256 -c SHA256SUMS)`. On Linux use `sha256sum -c SHA256SUMS` inside `firmware/`. Windows users can compare `Get-FileHash firmware/Cactus-Vision-Sprout-Selftest.bin -Algorithm SHA256` with the [published checksum](firmware/SHA256SUMS).
- **Run the reference tests.** On macOS or Linux with Python 3 and a C compiler, run `python3 tests/reference.py`. Expected results and the emulator boot output are recorded in the [host test log](host-tests.txt) and [target test log](target-test.log).
- **No USB port, or a port disappears.** Try a data cable, reconnect directly, and list the ports again. macOS device names can change after reconnecting.
- **Flasher stays at “Connecting”.** Hold **BOOT**, tap **EN/RST**, release **BOOT**, then retry. Close any program that holds the serial port.
- **Write succeeded but the monitor is blank.** Release the flashing port, open UART0 through the board’s serial bridge at 115200, and tap reset. On a dual-port board the native USB-JTAG port and the UART bridge can appear as different devices.

</details>

## Credits and licensing

Original code and documentation use the [MIT license](LICENSE). The projection weights use the [LFM Open License v1.0](LICENSE-model.txt), which includes commercial terms. See [model credits](NOTICE.md) and [firmware component notices](THIRD_PARTY_NOTICES.md). Keep applicable notices with redistributed builds.
