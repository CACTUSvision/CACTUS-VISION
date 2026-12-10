# Third-party notices

Liquid AI, Inc. supplies the LFM2-VL-450M model. Sprout extracts the patch projection bias and weights from revision `d355d88bf86e5c7054230232120e573ca2238286` and repackages those unchanged BF16 values into `main/projection.bin`. The same extracted values are embedded in the merged firmware. The configuration and tensor inventory under `provenance/` document the upstream model. The [LFM Open License](LICENSE-model.txt) applies to the model materials. [Upstream model](https://huggingface.co/LiquidAI/LFM2-VL-450M/tree/d355d88bf86e5c7054230232120e573ca2238286).

The prebuilt firmware includes components from ESP-IDF v5.5.6 and the Xtensa toolchain. The release archive includes the applicable license texts. [Firmware component notices](THIRD_PARTY_NOTICES.md)

Cactus Vision Sprout is an independent ESP32-S3 project. Liquid AI supplied the model weights. Cactus Compute’s React Native SDK was studied as a reference for the mobile integration. Product and company names identify their respective upstream projects.
