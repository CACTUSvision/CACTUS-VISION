# Contributing to Sprout

You can work on the dashboard, image processing and reference tests with a laptop. Hardware reports are welcome even if you have no code changes.

[Find a first issue](https://github.com/CACTUSvision/CACTUS-VISION/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22) · [Report a problem](https://github.com/CACTUSvision/CACTUS-VISION/issues/new/choose)

## Run the host checks

Clone your fork and open its root directory. On macOS or Linux, use Python 3, a C11 compiler, a C++17 compiler and Node.js 22 or newer. These checks run locally without an ESP-IDF installation or npm packages.

```sh
sh tools/check-host.sh
```

Expect five projection fixtures, invalid-input checks, RGB565 statistics and the simulated dashboard to pass. The script exits at the first failure. To isolate a failure, run the corresponding command in [the script](tools/check-host.sh).

## Find the relevant code

| Change | Files | How to check |
| --- | --- | --- |
| Patch projection | [Shared implementation](main/) | Run the host suite. Explain numerical changes before updating golden data. |
| Camera and hotspot | [Device code](examples/gc2145-camera/main/) | Build with [ESP-IDF 5.5.6](examples/gc2145-camera/#build) and report binary size. |
| Browser controls | [Dashboard](examples/gc2145-camera/main/index.html) | Run the host suite. Use synthetic imagery for screenshots and keep assets offline. |
| Performance measurements | [Camera tests](examples/gc2145-camera/tests/) | Follow the [measurement guide](examples/gc2145-camera/#measure-a-physical-board). Install Pillow before joining the hotspot. |

The camera has a 3 MiB application slot. The first managed detector build left 36,800 bytes free. Report the size of your own build when changing dependencies or embedded assets.

## Submit a change

1. Search existing issues. For larger changes, describe your approach on the issue so others can coordinate.
2. Create a branch from current main in your fork. Keep each pull request focused on one problem.
3. Include a regression test for a fix where possible. Run the relevant checks and `git diff --check`. Leave local builds, credentials and generated configuration out of commits.
4. Open a pull request against main. Link the issue, describe the result and distinguish host, emulator and physical-board evidence. List any tests you could not run.

## Share a board result

Use the [hardware report](https://github.com/CACTUSvision/CACTUS-VISION/issues/new?template=hardware.md) or comment on the matching issue. Include the revision, board, sensor, build mode and aggregate measurements. For a startup failure, include a short redacted UART excerpt.

Remove Wi-Fi keys, SSIDs, IP and MAC addresses, device identifiers and identifying images. Get consent before including people in a test. Report counts and timings without uploading camera frames.

## Licensing

Keep attribution for external code and models. Read the [notices](NOTICE.md) before changing weights or redistributing firmware. To reproduce the standalone self-test archive, run `python3 tools/package_firmware.py` from the root.
