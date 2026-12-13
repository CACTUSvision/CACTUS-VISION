# Sprout verification record

Each row identifies what was actually observed and the evidence for that result. The downloadable root firmware is the patch self-test. The GC2145 example is a separate hardware trial.

| Trial | Verified result | Evidence and scope |
| --- | --- | --- |
| S3 Vision V1 access-point bring-up | The merged image wrote 4,695,280 bytes at offset zero and esptool reported a verified hash. Merged image SHA-256 `5807d4da5978ae3d72ffea5950e67dd40f7222f1127a807b0ba16727e429b7ee`. The wireless dashboard rendered its camera-unavailable state. | Physical S3 board, serial flash transcript and dashboard screenshot. Establishes flashing and basic web UI only. |
| GC2145 RGB565 bring-up | The onboard sensor initialized in RGB565 and reported PID `0x2145`. | Physical-board status reported a successful initialization and was still waiting for a capture. |
| Sprout projection self-test | Five host fixtures passed, including RGB565 in both byte orders, and four invalid-input checks passed. ESP32-S3 QEMU checked all 768 features with maximum error 0.00000393391. | [Host results](../host-tests.txt), [target log](../target-test.log), [published binary and checksum](../firmware/). QEMU is the target evidence for this version. |
| Sprout camera access-point trial | The AP provided DHCP and its dashboard reported a camera capture timeout. | The board reported successful sensor initialization and a DMA EOF overflow. The network start is verified; frame delivery for that run remains unresolved. |
| Sprout direct-DMA access-point image | esptool wrote 2,160,320 bytes at offset zero and verified them. In the associated trial the web page displayed a decoded, nearly white preview. | Image SHA-256 `215af2d0367f5d885fec909f97544d8215e016aaf45ebdea7f1744a36843660e` identifies the merged BIN. A successful flash and a decodable frame do not establish usable optics or changing video. |
| GC2145 camera and router trial | On three physical-board boots, the camera returned a complete 38,400-byte RGB565 frame. Two boots reached router association, received DHCP and logged a dashboard URL. | [Station example at the archived revision](https://github.com/CACTUSvision/CACTUS-VISION/tree/730586262a89abdec5f0b13ab9833da731edc200/examples/gc2145-camera) and redacted observations below. JPEG encoding was also checked on synthetic RGB565 fixtures, separately from the physical board. Live viewing and paired feature delivery on the LAN remain open in [issue #1](https://github.com/CACTUSvision/CACTUS-VISION/issues/1). |

## Standalone hotspot trial and detector build

On 13 December 2026, the board running the [standalone source baseline](https://github.com/CACTUSvision/CACTUS-VISION/tree/35af8dfe99547fad420b6593b158220691689909/examples/gc2145-camera) reported the ELF prefix `e6554bb33`, started DHCP, detected the GC2145, enabled direct PSRAM DMA and returned a complete RGB565 boot frame with luma 0–53. The HTTP server reported ready at 2.18 seconds. The [handover](../handover.md) contains the build fingerprints and follow-up tests. The subsequent detector build has separate host and compile evidence.

## Identifying the earlier physical router trial

The board reported ESP-IDF 5.5.6, application name `sprout_camera`, ELF digest prefix `8820b4a3b` and 8 MiB PSRAM. The application image in that flash was 2,132,400 bytes, SHA-256 `e69736be254999522041644e2c5d6051ef2f0a2c7a2abca90038ef8f70cf8645`. This digest identifies the application at offset `0x10000`. A fresh source build may produce a different digest. Network settings occupy a separate NVS partition.

Selected device observations from three boots, with local network identifiers removed:

```text
camera: Camera PID=0x2145 VER=0x00 MIDL=0x00 MIDH=0x00
camera: Detected camera at address=0x3c
cam_hal: PSRAM DMA mode enabled
sprout: Camera initialization: ESP_OK
sprout: Boot RGB565: scene, luma 193..254
sprout: Boot RGB565: scene, luma 169..255
sprout: Boot RGB565: scene, luma 214..255
sprout_wifi: Dashboard: http://<DHCP-IP>/
sprout_wifi: Local name: http://sprout-camera.local/
```

The three brightness ranges describe three separate boot frames, each captured before Wi-Fi started. An HTTP 404 for the browser's favicon confirms one HTTP request reached the board. Continuous camera playback, browser inference output and a root cause for the stalls still need a physical reproduction.
