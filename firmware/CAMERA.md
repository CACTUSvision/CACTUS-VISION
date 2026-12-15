# Sprout camera installation

[Download the camera ZIP](Sprout-GC2145.zip?raw=true) and extract it. Use the **GC2145** package for the camera dashboard. The separate `Selftest.bin` runs a numerical test and has no camera dashboard.

## Before connecting

- Match the [camera pin map](../examples/gc2145-camera/README.md#hardware) and ESP32-S3 N16R8 (16 MiB flash, 8 MiB octal PSRAM). These images are for boards without secure boot or flash encryption.
- Connect the UART bridge with a USB data cable. Close any serial monitor or other flasher using that port.
- Back up any data you need. A full install replaces the bootloader, partition table, saved settings and app even when **Erase All** is off.

## Install from a browser

1. In desktop Chrome or Edge, open [Espressif's flasher](https://espressif.github.io/esptool-js/). Choose **Connect**, then the board's serial port.
2. Choose exactly one row below. Leave **Erase All** off and select **Program**.
3. Wait for verification, disconnect the flasher and [open the dashboard](#open-the-dashboard).

| When to use it | File in the extracted folder | Address |
| --- | --- | --- |
| First install or deliberate replacement of the existing layout and settings | `Sprout-Full-0x0.bin` | `0x0` |
| Update a compatible Sprout installation while preserving the bootloader, partition table and NVS | `Sprout-App-0x10000.bin` | `0x10000` |

The full image already includes the files under `parts/`. If you are unsure about an existing installation, check the partition table below before writing.

## Open the dashboard

Open the same UART port at **115200 baud** in Arduino Serial Monitor or another serial terminal. On macOS, run `ls /dev/cu.*` and use the port that appears when you plug in the board. Replace the example name below.

```sh
screen /dev/cu.usbmodemXXXX 115200
```

1. Tap **RESET** (EN) once. Look for `Camera initialization: ESP_OK` and `Dashboard ready`.
2. Briefly tap **BOOT** to display the password privately. A long press of three seconds or more rotates the key and restarts the board on release.
3. Join the network shown beside `Direct Wi-Fi`. Choose to stay connected without internet. If the saved password fails, forget the network and reconnect with the displayed password.
4. Open [the dashboard](http://192.168.4.1/) and [one camera frame](http://192.168.4.1/capture.jpg). Check that the image changes when you move something in view. Then try **Detect people**.

To close screen, press **Ctrl+A**, then **K**, then **Y**.

## Optional Mac terminal update

Use an environment with esptool 4.x, such as an activated ESP-IDF 5.5.6 environment. These commands use the syntax tested with esptool 4.14.0. Open Terminal in the extracted folder. Replace the example port before running the block.

```sh
PORT=/dev/cu.usbmodemXXXX
shasum -a 256 -c SHA256SUMS &&
python -m esptool --chip esp32s3 -p "$PORT" read_flash 0x8000 0xc00 board-table.bin &&
cmp board-table.bin parts/partition-table.bin && echo "Partition table matches"
```

Only continue if you see **Partition table matches** and the board already boots Sprout. A difference means you should stop and check the existing layout. The following saves the current 3 MiB app in a new private directory and writes the update only after the backup succeeds. The backup covers the application partition alone.

```sh
shasum -a 256 -c SHA256SUMS &&
cmp board-table.bin parts/partition-table.bin &&
backup_dir=$(mktemp -d "$HOME/sprout-backup.XXXXXX") &&
echo "Saving app in $backup_dir" &&
python -m esptool --chip esp32s3 -p "$PORT" read_flash 0x10000 0x300000 "$backup_dir/app.bin" &&
python -m esptool --chip esp32s3 -p "$PORT" write_flash 0x10000 Sprout-App-0x10000.bin
```

Wait for `Hash of data verified`, then [open the dashboard](#open-the-dashboard).

## Troubleshooting

- **Stuck on Connecting** — Hold BOOT, tap RESET, release BOOT and retry. Check the cable and UART port.
- **Port busy or blank monitor** — Disconnect the browser flasher first. Run `screen -ls` to find an existing session and `screen -r SESSION_ID` to resume a detached session. Tap RESET after opening the monitor.
- **Wi-Fi drops** — Keep the serial monitor open. Record whether the board reboots or logs a disconnect. Add the client type, elapsed time and redacted logs to [issue #7](https://github.com/CACTUSvision/CACTUS-VISION/issues/7). A verified flash alone cannot establish network stability.

## Package details

[Source at bdf58eb](https://github.com/CACTUSvision/CACTUS-VISION/tree/bdf58ebc9ea756dcc0075be5cb90763a0a1ef424/examples/gc2145-camera) · [Trial record](../docs/verified-trials.md) · [Model license](../LICENSE-model.txt)

ZIP SHA-256 `7483ef443a02f590dfed6b1a42f27d85d09023bc88a6e576cea8b6f60615a546`. The extracted folder includes SHA256SUMS for the binaries. Keep the license files and notices with copies you share.
