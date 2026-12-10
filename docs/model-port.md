# Cactus Vision Sprout

ESP32-S3 N16R8 · Vision patch encoder · Self-test firmware

This project runs the first learned image projection from Liquid AI's original LFM2-VL-450M vision encoder on the ESP32-S3 instruction set. Input is a 16 × 16 RGB patch. Output is 768 numeric features before positional embeddings. It is a partial port. Captions, question answering, person detection, camera initialization, and a web dashboard are outside this executable. The included image boots directly into a deterministic self-test.

## Source trace and memory assessment

Reviewed cactus-compute/cactus-react-native at commit 8822fedfd7d3f52cce10b4a8c38689aef213354b. The image picker in example/src/VisionScreen.tsx supplies a URI in the message's images field. src/classes/CactusLM.ts resolves and downloads a checkpoint using src/modelRegistry.ts, initializes the native model path, and forwards completion. cpp/HybridCactus.cpp passes serialized messages to cactus_complete. Those calls depend on an external engine and checkpoint.

Liquid AI's reference implementation normalizes pixels, rearranges them into patches in row/column/RGB order, projects each patch, adds positional embeddings, and runs a 12-layer SigLIP2 vision tower. A multimodal projector maps those outputs into the language model's embedding space. The 16-layer language backbone generates response tokens. Porting the mobile wrapper alone would implement none of that computation.

The original safetensors header at revision d355d88bf86e5c7054230232120e573ca2238286 lists 351 tensors and 450,822,656 stored values. These comprise 85,843,200 vision-tower values, 10,495,488 multimodal-projector values, and 354,483,968 language-model values. Ideal densely packed 4-bit storage is 214.97 MiB. Even allocating one bit to each value takes 53.74 MiB before firmware, tokenizer, quantization metadata, activations, or inference caches. The target has 16 MiB flash and 8 MiB PSRAM. Running the complete published checkpoint from the board's internal storage is infeasible. These figures do not establish accuracy for any proposed quantization.

## What was extracted

main/projection.bin is a new raw container extracted from LiquidAI/LFM2-VL-450M, covered by the enclosed LFM Open License. It contains the original little-endian BF16 patch_embedding.bias followed by patch_embedding.weight, unchanged in value, with all other tensors and the safetensors header omitted. The source file is model.safetensors at the revision above. Its data region starts at byte 47,104. Absolute file bytes 730,006,016 through 731,187,199 inclusive contain these two tensors. The extracted file is 1,181,184 bytes. Its SHA-256 is recorded in host-tests.txt. The mobile runtime's quantized package can produce different numerical results.

## Firmware integration

Build the standalone example with ESP-IDF 5.5.6 and an active IDF shell:

    idf.py set-target esp32s3
    idf.py build

For an existing firmware, reuse main/patch.c, main/patch.h and main/projection.bin. Register the blob via EMBED_FILES as shown in main/CMakeLists.txt. Allocate separate scratch and output arrays of 768 floats each (6 KiB together) outside a small task stack. The weights are read directly from mapped flash. Use main/main.c for the linker symbols and error handling.

Pass the address of the top-left pixel of an in-bounds 16 × 16 crop, the remaining valid byte length, and the full frame's byte stride to lfm_project. Select LFM_RGB888, LFM_RGB565_BE, or LFM_RGB565_LE according to the actual frame encoding. For RGB565, confirm byte order on a known red/blue target. Supply an already prepared image when matching upstream resizing or tiling. The function expands RGB565, normalizes channels to the model's range, rounds inputs to BF16, and evaluates the learned affine projection with FP32 accumulation and FP32 output. Downstream model stages would need their own numerical validation.

## Reproduce the tests

Run python3 tests/reference.py on macOS or Linux with a C compiler. The script builds and loads the C implementation and compares all channels with an independent Python dot product using the extracted weights. Fixtures cover RGB888 black, white, and a spatial pattern, both RGB565 byte orders with padded rows, and four malformed inputs. The acceptance threshold is absolute error below 0.0001 for each feature.

ESP-IDF built the target binary. Espressif QEMU 9.2.2 (esp-develop-9.2.2-20260417) booted the merged binary with an ESP32-S3 machine and a 16 MiB flash image. The firmware validated all 768 output values against the stored reference. See target-test.log. The emulator time is not a hardware performance measurement. No physical device was available for verification.

The optional firmware/Cactus-Vision-Sprout-Selftest.bin is a full flash image at offset 0. Flashing it replaces the project's bootloader, partition table, and app. It is intended for a separate self-test board or after backing up the working firmware. UART0 at 115200 prints PATCH SELF-TEST PASS on success. To run the test from the source build with Espressif QEMU installed, use idf.py qemu monitor.

## Upstream sources

- React Native SDK: https://github.com/cactus-compute/cactus-react-native/tree/8822fedfd7d3f52cce10b4a8c38689aef213354b
- Model and license: https://huggingface.co/LiquidAI/LFM2-VL-450M/tree/d355d88bf86e5c7054230232120e573ca2238286
- Model implementation: https://github.com/huggingface/transformers/tree/v4.57.1/src/transformers/models/lfm2_vl
- Vision embedding implementation: https://github.com/huggingface/transformers/blob/v4.57.1/src/transformers/models/siglip2/modeling_siglip2.py
