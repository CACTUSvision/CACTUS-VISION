# CACTUS VISION · Sprout

<img src="assets/sprout-mascot.png" alt="Sprout, a green pixel-art cactus waving with one camera-lens eye" width="160" height="160">

Cactus Vision is an offline camera experiment for an ESP32-S3 N16R8 with a GC2145 sensor. A phone connected to the board's own Wi-Fi can request a camera preview, full-frame person detection, or a numerical inspection of a small image patch.

## Install the camera

Use an **ESP32-S3 N16R8** with the [GC2145 M21-45 wiring](examples/gc2145-camera/README.md#hardware), a USB data cable and desktop Chrome or Edge. No compiler or ESP-IDF setup is needed.

1. **[Download Sprout-GC2145.zip](firmware/Sprout-GC2145.zip?raw=true)** and unzip it. Connect the board's **USB-UART** port and close other serial monitors.
2. Open [Espressif’s web flasher](https://espressif.github.io/esptool-js/), click **Connect** and select the board. Add **one** file from the table below. Leave **Erase All** off.
3. Click **Program**, wait for verification and disconnect the flasher. Open a serial monitor at **115200 baud** and tap **RESET**.
4. When you see `Dashboard ready`, tap **BOOT** briefly for the password. Join `Cactus-Vision-XXXX`, stay connected without internet and open **[192.168.4.1](http://192.168.4.1/)**.

| Your board | Select this file | Address |
| --- | --- | --- |
| New board or intentional reinstall that replaces firmware **and settings** | `Sprout-Full-0x0.bin` | `0x0` |
| Existing Sprout camera with a matching 3 MiB factory slot | `Sprout-App-0x10000.bin` | `0x10000` |

Back up any firmware and settings you need first. Use these images only with secure boot and flash encryption disabled. If unsure which layout you have, see the [install guide](firmware/CAMERA.md) for a read-only check, Mac commands and troubleshooting.

**Test status** — The app write passed hash verification on an ESP32-S3 using macOS. The full image was checked offline. [Wi-Fi stability](https://github.com/CACTUSvision/CACTUS-VISION/issues/7), sustained preview and live detection still need confirmation.

## What the camera does

**Detect people** runs Espressif's pretrained ESPDet-Pico on the entire 160 × 120 frame. The dashboard displays a box and score for each returned detection. **Sprout centre patch** uses Liquid AI's LFM2-VL-450M patch projection to convert the central 16 × 16 pixels into 768 features. These are independent modes. The project implements the camera pipeline, embedded projection, request handling, visualisation and validation tools. Both sets of weights come from upstream providers.

See the [handover](handover.md) for the supervised demo protocol and [trial history](docs/verified-trials.md) for earlier results.

[Build the camera from source](examples/gc2145-camera/README.md#build) · [Camera firmware notices](NOTICE.md) · [Model license](LICENSE-model.txt)

## Optional projection self-test

<details>
<summary>Show the standalone numerical test instructions (replaces the camera app)</summary>


These instructions apply only to the self-test. Flashing the merged self-test replaces an installed camera application.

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

## License and contributions

Original Sprout implementation and documentation are released under the [MIT License](LICENSE). The extracted model tensors are from Liquid AI and carry the [LFM Open License v1.0](LICENSE-model.txt). See the [model attribution](NOTICE.md) and [firmware component notices](THIRD_PARTY_NOTICES.md). Maintainers can reproduce the standalone self-test ZIP from the repository root with `python3 tools/package_firmware.py`.

Board test reports and pull requests are welcome. For a hardware report, include your board revision, USB interface, firmware checksum, and serial output with Wi-Fi passwords and device identifiers removed.
