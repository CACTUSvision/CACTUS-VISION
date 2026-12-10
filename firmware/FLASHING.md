# Flash CACTUS VISION Sprout

This bundle contains the patch-projection self-test for ESP32-S3 N16R8. Programming it replaces the current bootloader, partition table and application. Back up any firmware you want to keep.

1. Extract the ZIP. Open the `firmware` folder. On macOS run `shasum -a 256 -c SHA256SUMS` there. On Linux run `sha256sum -c SHA256SUMS`. On Windows compare `Get-FileHash .\Cactus-Vision-Sprout-Selftest.bin -Algorithm SHA256` with `SHA256SUMS`.
2. Connect the board with a USB data cable. Open [Espressif’s web flasher](https://espressif.github.io/esptool-js/) in desktop Chrome or Edge and select the board’s serial port.
3. Select the extracted `Cactus-Vision-Sprout-Selftest.bin`, set the address to **0x0**, and program the board. After verification, disconnect the flasher.
4. Open a serial monitor on UART0 at **115200 baud** and tap **EN/RST**. On a dual-USB board, use the USB-to-UART bridge. Look for `PATCH SELF-TEST PASS: 768 features`.

The extracted bundle includes the MIT license, Liquid AI’s model license, and firmware component notices. Keep those files with redistributed copies. For terminal commands, source builds and troubleshooting, see the [project README](https://github.com/CACTUSvision/CACTUS-VISION#readme).
