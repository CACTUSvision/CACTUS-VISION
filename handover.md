# Cactus Vision Sprout handover

**15 December 2026 · ESP32-S3 N16R8 · GC2145**

**Current source** adds opt-in ESPDet-Pico person detection across the whole frame, plus a separate central-patch projection mode. The detector build passed ESP32-S3 compilation and simulated browser checks. Live person detection, exposure, timing and sustained use still require a board trial. For current installation and access, use the [camera installation guide](firmware/CAMERA.md). Tap BOOT after startup to read the private Wi-Fi key. The current firmware generates a new key on upgrade.

**Latest board test** — The Mac operator backed up the layout and app, then flashed the packaged camera app at `0x10000`. The 3,108,928-byte write passed esptool hash verification. Earlier serial evidence from `bdf58eb` shows a camera frame and dashboard startup followed by a [Wi-Fi disconnect](https://github.com/CACTUSvision/CACTUS-VISION/issues/7). Recheck stability after installation. See the [trial log](docs/verified-trials.md).

<details>
<summary>Historical instructions for the earlier board build (ELF prefix e6554bb33)</summary>


1. Leave the current firmware installed. Open a serial monitor at 115200 baud, 8N1, and press RST once. On macOS, find the current port with `ls /dev/cu.*`. Close the browser flasher before opening the port. In the ESP-IDF Python environment, run `python -m serial.tools.miniterm "$PORT" 115200` with `PORT` set to the device path. Exit with Ctrl+].
2. Read the `Direct Wi-Fi` and `Wi-Fi password` lines privately. Join `Cactus-Vision-XXXX` and stay connected when the client reports no internet service. The local build generates a per-board key on first boot and stores it in NVS. It supports two clients. Start with one.
3. After `Dashboard ready`, open [the dashboard](http://192.168.4.1/) and [a snapshot](http://192.168.4.1/capture.jpg). Use plain HTTP. Expand **Sprout model output** to request `/frame`.
4. If the log repeatedly shows `Joining configured router` and reason `201`, check the ELF identifier below. That behaviour belongs to the station build when it cannot find the configured access point.

</details>

## Firmware history

| Image | Purpose and provenance | Flash location |
| --- | --- | --- |
| [Current camera package](firmware/CAMERA.md) | `bdf58eb` · camera dashboard with optional ESPDet-Pico | App verified at `0x10000` |
| Earlier `sprout_camera.bin` | Standalone hotspot build from the local working tree based on `7305862`. Board reported `7305862-dirty` and ELF prefix `e6554bb33`. | Application only at `0x10000` on the tested board |
| [Camera example at 7305862](https://github.com/CACTUSvision/CACTUS-VISION/tree/730586262a89abdec5f0b13ab9833da731edc200/examples/gc2145-camera) | Historical router build. Rebuilding this revision requires provisioned station credentials and produces different network behaviour. | Application at `0x10000` |
| [Published Sprout self-test](firmware/FLASHING.md) | Merged image for a fixed 16 × 16 patch. Flashing it replaces the camera application. | Merged image at `0x0` |

The earlier binary predates the source commit. A rebuild can have different timestamps, revision metadata and hashes.

| Earlier application reference | Value |
| --- | --- |
| Local application size | 2,100,624 bytes |
| Local BIN SHA-256 | `029350598d43d758fb2818d5b94083d572ff91657cac5632dc06ef9d655bb080` |
| Local ELF SHA-256 | `e6554bb333d0cda5cc8bd61bcee2b35485aad2e126ee6a3f6152f27ce42f43ee` |

The board printed the ELF prefix. The full hashes come from the local build files. Use `shasum -a 256 build/sprout_camera.bin` from the camera example to check a retained copy.

**Flash layout.** The physical boot log shows a 3 MiB factory partition at `0x10000` and a 24 KiB NVS partition at `0x9000`. The current camera partition table matches the 3 MiB layout. The historical camera example used a 4 MiB factory partition. For an update on this board, flash only the matching application at `0x10000` with whole-chip erase disabled. A fresh installation needs the matching ESP32-S3 bootloader at `0x0`, partition table at `0x8000` and application at `0x10000`. An upgrade can generate a new hotspot key even if NVS is preserved.

## Verified installations and trials

| Stage | Evidence and outcome |
| --- | --- |
| Development environment | macOS, ESP-IDF 5.5.6, Python 3.12, esptool 4.14.0 and serial monitoring worked. The root self-test and camera application compiled for ESP32-S3. The camera build used local copies of esp32-camera 2.2.0 and esp_jpeg 1.3.2 because automatic component resolution was blocked. |
| S3 Vision V1 | A verified 4,695,280-byte merged flash served the dashboard with a camera-unavailable message. A separate sensor test identified GC2145 in RGB565 mode. |
| Early access-point builds | DHCP worked during a capture timeout with DMA EOF overflow. A later verified 2,160,320-byte direct-DMA image produced a decodable, nearly white preview. |
| Router trial | Three boots yielded full 38,400-byte frames. Two obtained router leases. The later station build with ELF prefix `3a5dfb847` repeatedly reported reason 201 with the router unavailable. [Issue #1](https://github.com/CACTUSvision/CACTUS-VISION/issues/1) tracks station-mode stalls separately. |
| Standalone hotspot installation | Physical ESP32-S3 rev 0.2 booted at 240 MHz with 16 MiB DIO flash at 80 MHz. The 8 MiB octal PSRAM passed its memory test. SoftAP and DHCP started at `192.168.4.1`. GC2145 responded at SCCB `0x3c` with PID `0x2145`. PSRAM DMA enabled, camera initialization returned `ESP_OK`, and the 160 × 120 RGB565 boot frame had luma 0–53. The server reported ready about 2.18 seconds after reset. |
| Model and software checks | Five host projection fixtures and four invalid-input checks passed. The recorded QEMU self-test passed all 768 features with maximum error 3.93391 × 10⁻⁶. The RGB565 statistics test and local simulated dashboard tests passed, including stalled responses, retries, paired data, malformed payloads and sensor-test recovery. |

See the [earlier trial record](docs/verified-trials.md), [host results](host-tests.txt), [emulator log](target-test.log) and [model notes](docs/model-port.md). Sprout projects the central 16 × 16 patch into 768 numerical features. Person detection and bounding boxes are implemented and await a live trial.

## Supervised next steps

Record the operator, date, board revision, build identifier, observed result and supporting evidence for each check. Remove passwords, device identifiers and private scene content from shared evidence.

- [ ] **Board operator — verify access.** Confirm a client receives a DHCP lease and both `/` and `/capture.jpg` return HTTP 200. Decode the JPEG at 160 × 120. Record the first response time and any serial errors.
- [ ] **Camera operator — verify motion and exposure.** Use a well-lit scene, move a coloured target and cover then uncover the lens. Confirm distinct frames and changing brightness. Check red and blue channel order. If frames stay flat, run **Test camera signal** and confirm that normal preview resumes.
- [ ] **Model reviewer — verify paired output.** Save one `/frame` response locally. Check the first 3,072 bytes as 768 finite little-endian float32 values. Decode the remaining bytes as a JPEG. Change the centre patch and compare successive vectors. Use the original RGB565 crop for numerical reference comparisons because JPEG compression changes pixel values.
- [ ] **Test operator — verify recovery.** Repeat after three cold boots, reconnect the client and toggle model output. Run a proposed ten-minute preview test. Record frame rate, timeouts, resets, capture and processing times from `Server-Timing`, and any failed sends. Retain a redacted log for each failure.
- [ ] **Detection reviewer — test off-centre subjects.** Keep the camera fixed. With consent, test a person on the left, centre and right, then empty scenes containing chairs, posters and shadows. Include bright and dim scenes. Record false positives, missed people, and whether boxes move with their subjects.
- [ ] **Demo operator — verify controls.** Tap BOOT for the key after startup. Join the hotspot, change the score while a response is in flight, switch to the patch view, and disconnect and rejoin. Confirm old boxes disappear. Check key rotation on a dedicated test board.
- [ ] **Project lead — confirm competition hardware.** The ESP32-P4X-EYE proposal requires a separate camera, radio and board port. The current pin map, application and test results apply to ESP32-S3 N16R8 with GC2145.

## Scoring a supervised trial

Use [the benchmark](examples/gc2145-camera/tests/bench_camera.py) for transport and per-frame presence checks. Record the firmware revision, threshold, location in frame, lighting and number of independent scenes. Keep the test threshold fixed for held-out scenes. Run `--mode people` separately for each labelled scene. Use only valid responses for the following counts and report failures separately.

| Ground truth | At least one box | Zero boxes |
| --- | --- | --- |
| Person present | True positive (TP) | False negative (FN) |
| Empty | False positive (FP) | True negative (TN) |

For frame-level presence, report precision = TP / (TP + FP) and recall = TP / (TP + FN). Mark a zero denominator as undefined. Consecutive frames from one scene are correlated. For localisation, annotate reference boxes on independent frames and match predictions one-to-one at intersection over union ≥ 0.5. Report unmatched predictions and unmatched references separately. Measure power with a USB meter during idle, preview and detection before making energy claims.

## Build evidence

A managed ESP-IDF 5.5.6 build resolved all six pinned components and produced a 3,108,928-byte application with 36,800 bytes of space in the 3 MiB slot. This is a build measurement and may change with toolchain or revision. The S3 model comes from the component's `models/s3` directory. ESP-DL warned that the model lacks embedded target metadata, so its automatic target check was skipped. Confirm the first inference on hardware. The local build used a temporary host-side component-manager adjustment to read the parent process ID on macOS, where process enumeration was restricted.
