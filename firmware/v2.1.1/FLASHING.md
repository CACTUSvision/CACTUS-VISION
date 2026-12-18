# SPROUT 2.1.1 · Standalone Wi-Fi camera

For the ESP32-S3 N16R8 (16 MB flash, 8 MB octal PSRAM) with the GC2145
and the [SPROUT pin map](https://github.com/CACTUSvision/CACTUS-VISION/tree/v2.1.1/examples/gc2145-camera).
The board creates its own WPA2 network. No router, cloud account or internet is required.

## Smoother live preview

- The dashboard now counts capture and rendering time toward the next frame, removing the old 100 ms pause after every frame.
- The ESP32 reuses a JPEG buffer in PSRAM. The preview keeps its 160 × 120 resolution and JPEG quality.
- Tracking skips poor matches earlier. The dashboard keeps the last frame visible while the camera is busy.
- Colour learning, target selection and on-device person detection remain available.

If you used the router version, export your colour lessons before switching. Import them at the hotspot address after the upgrade.

## Choose one installation method

Back up your device first. Extract SPROUT-2.1.1-ESP32S3.zip. Open the
[Espressif web flasher](https://espressif.github.io/esptool-js/) in desktop Chrome
or Edge and connect to the serial port. Use DIO, 80 MHz, 16 MB and leave
full erase off. Enter the hexadecimal address next to the selected file.

| Installation | File | Address |
| --- | --- | --- |
| Upgrade from SPROUT 2.0 or 2.1.0 with the same factory layout | SPROUT-2.1.1-app-0x10000.bin | 0x10000 |
| Fresh install on a blank board | SPROUT-2.1.1-full-0x0.bin | 0x0 |

**Do not flash both.** The app-only upgrade preserves NVS, including the
existing hotspot key and dashboard password. The full image overwrites
the bootloader, partition table, NVS and app. It resets device keys even
if full erase is off. Never write the app-only image at zero.

Alternatively, for a three-file installation, select bootloader.bin at
0x0, partition-table.bin at 0x8000 and SPROUT-2.1.1-app-0x10000.bin at
0x10000. This skips NVS. Use this layout only with the specified board.
On macOS, verify the extracted binaries with `shasum -a 256 -c SHA256SUMS`.

## Connect

1. After programming, disconnect the web flasher. Open the USB serial
   monitor at 115200 baud, then tap RESET. Use the UART bridge if needed.
2. Wait for "Dashboard ready". Briefly tap BOOT. The monitor prints the
   Wi-Fi password and the separate camera login. Keep this output private.
3. Join **Cactus-Vision-XXXX** and stay connected when prompted about
   no internet. Open [the dashboard](http://192.168.4.1/) in your browser.
   Sign in as **sprout** with the camera password. The old router IP is inactive.
4. Tap a distinctive edge to track it. Turn on Detect people for on-board
   ESPDet-Pico inference. In [Colour lab](http://192.168.4.1/learn), tap
   to freeze a sample, name the colour, then choose Teach Sprout and Resume.
   Tracking and colour classification run in your browser. Lessons stay
   per browser and address.

To rotate both device keys, hold BOOT for at least three seconds while the
app is running, then release it. After reboot tap BOOT for the new keys.
Forget the previous saved Wi-Fi network if prompted. HTTP is unencrypted.
Only share the hotspot with trusted clients. Up to two clients can join.

Built with ESP-IDF 5.5.6. Host tests and image validation passed. Physical
testing of this exact release remains pending. Keep the bundled notices
and licences with redistributed firmware.
