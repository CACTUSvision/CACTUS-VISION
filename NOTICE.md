# Third-party notices

Liquid AI, Inc. supplies the LFM2-VL-450M model. Sprout extracts the patch projection bias and weights from revision `d355d88bf86e5c7054230232120e573ca2238286` and repackages those unchanged BF16 values into `main/projection.bin`. The same extracted values are embedded in the merged firmware. The configuration and tensor inventory under `provenance/` document the upstream model. The [LFM Open License](LICENSE-model.txt) applies to the model materials. [Upstream model](https://huggingface.co/LiquidAI/LFM2-VL-450M/tree/d355d88bf86e5c7054230232120e573ca2238286).

The prebuilt firmware includes components from ESP-IDF v5.5.6 and the Xtensa toolchain. The release archive includes the applicable license texts. [Firmware component notices](THIRD_PARTY_NOTICES.md)

Cactus Vision Sprout is an independent ESP32-S3 project. Liquid AI supplied the model weights. Cactus Compute’s React Native SDK was studied as a reference for the mobile integration. Product and company names identify their respective upstream projects.

## Camera example

The optional person detection mode uses Espressif's [pedestrian_detect 0.3.4](https://github.com/espressif/esp-dl/tree/17a7e66c9fe91912b4dcd9df799a0bb48455264d/models/pedestrian_detect) PICO_S8_V1 model and [ESP-DL 3.3.16](https://github.com/espressif/esp-dl/tree/1fedcc4a67ce1dcedb7132526df2e089d2d6f798/esp-dl). Espressif supplies the pretrained detector and inference runtime under the MIT license. The camera example resolves them through the [component lock](examples/gc2145-camera/dependencies.lock). The merged projection self-test in `firmware/` uses only the Liquid AI projection. Retain the managed components' license files when distributing builds of the camera application.
