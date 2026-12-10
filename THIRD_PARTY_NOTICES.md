# Third-party notices for the Sprout self-test firmware

These notices accompany the merged ESP32-S3 self-test image whose SHA-256 is `a9375e8d659f41f4a2a98a2cebe403f16094170104aa2cc0cdbf48b9dee8e6cb`. The license inventory was checked against the application and bootloader linker maps for that image. If you rebuild with different components, review the new maps before distributing the resulting binary.

| Material in this distribution | Attribution and terms |
| --- | --- |
| Sprout patch projection implementation, self-test and documentation | Copyright 2026 Cactus Vision contributors. [MIT](LICENSE) |
| LFM2-VL-450M patch weights and bias | Liquid AI, Inc. Sprout extracted two BF16 tensors and repacked them without changing their values. The same values are embedded in the firmware. [Change and origin notice](NOTICE.md) · [LFM Open License v1.0](LICENSE-model.txt) |
| ESP-IDF bootloader, platform code and Espressif driver implementations | Espressif Systems and contributors. Built from tag `v5.5.6`, commit `880a203ae603d08a94d06aa01e0d6761958e5e9e`. [Apache License 2.0](licenses/ESP-IDF.txt) |
| FreeRTOS kernel and Xtensa port | Copyright 2017, 2021 Amazon.com, Inc. or its affiliates. Xtensa port portions copyright 2015–2019 Cadence Design Systems, Inc., with Espressif contributions. [MIT](licenses/FreeRTOS.txt) |
| Newlib C runtime and ESP-IDF integration | Newlib has multiple authors and file-specific terms. Both upstream notice sets are included. [ESP-IDF Newlib notices](licenses/Newlib-IDF.txt) · [Toolchain Newlib notices](licenses/Newlib-toolchain.txt) |
| Mbed TLS crypto library | The Mbed TLS Contributors and Arm Limited. This distribution uses the upstream Apache-2.0 option for dual-licensed files. Espressif hardware adaptations also carry Apache-2.0 notices. [Upstream license](licenses/Mbed-TLS.txt) |
| TLSF heap allocator | Copyright 2006–2016 and 2024 Matthew Conte. [BSD 3-Clause](licenses/TLSF.txt) |
| Xtensa HAL, configuration headers and interrupt code | Tensilica Inc. and Cadence Design Systems, Inc., with Espressif contributions. [MIT notices and attributions](licenses/Xtensa.txt) |
| UBSan runtime | Copyright 2016 Linaro Limited. HelenOS modifications by Jiří Zárevúcky. ESP-IDF adaptations copyright 2020 Espressif Systems (Shanghai) Co. Ltd. [BSD 2-Clause](licenses/UBSan.txt) |
| GCC runtime and C++ support | Free Software Foundation, Inc. and contributors. The build used `libgcc` and `libstdc++` from Espressif’s Xtensa GCC 14.2.0 toolchain, release `esp-14.2.0_20260121`. [GPL v3](licenses/GCC-GPL-3.txt) · [GCC Runtime Library Exception v3.1](licenses/GCC-runtime-exception.txt) |

Copies of the license texts in this archive can be read offline. For the upstream inventories, see [Espressif’s release-specific copyright guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/COPYRIGHT.html), the [ESP-IDF source](https://github.com/espressif/esp-idf/tree/v5.5.6), and [GCC’s runtime licensing documentation](https://gcc.gnu.org/onlinedocs/libstdc++/manual/license.html).
