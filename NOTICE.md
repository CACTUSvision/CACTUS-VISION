# Third-party notices

Liquid AI, Inc. supplies the LFM2-VL-450M model. Sprout extracts the patch projection bias and weights from revision `d355d88bf86e5c7054230232120e573ca2238286` and repackages those unchanged BF16 values into `main/projection.bin`. The same extracted values are embedded in the merged firmware. The configuration and tensor inventory under `provenance/` document the upstream model. The [LFM Open License](LICENSE-model.txt) applies to the model materials. [Upstream model](https://huggingface.co/LiquidAI/LFM2-VL-450M/tree/d355d88bf86e5c7054230232120e573ca2238286).

The prebuilt firmware includes components of Espressif ESP-IDF v5.5.6. Its main license is [Apache 2.0](licenses/ESP-IDF.txt). Individual upstream components can carry additional terms. [ESP-IDF source and component notices](https://github.com/espressif/esp-idf/tree/v5.5.6).

Cactus Vision Sprout is an independent ESP32-S3 port. Liquid AI and Cactus Compute are credited for their respective upstream work.
