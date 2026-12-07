# Native probe v0.2 (host development)

Primary game candidate is now God of War Ragnarök; Cyberpunk 2077 PPSA04029 v02.120 is secondary. Both target PS5 Slim 13.60 Relapse. No game patches, memory reservation modifications, graphics changes or FPS unlocks.

## Verified host component
Portable C11 functions calculate minimum RGBA8 storage for three images, enforce a cumulative allocation cap without integer overflow, and convert hardware timestamp ticks to milliseconds, including wraparound for a measurement shorter than one wrap. Eleven assertions passed with GCC and undefined-behavior sanitizer; the existing six Python tests also passed.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Standalone Vulkan experiment (Linux software driver verified)
Requires Vulkan development headers, loader and an actual compatible driver.

```sh
cmake -S . -B build-vk -DUFG_VULKAN_PROBE=ON
cmake --build build-vk
./build-vk/ufg_vulkan_probe
```

Creates its own Vulkan instance, device and three 1920x1080 RGBA8 images, checks actual allocation requirements against a 128 MiB cap, allocates device-local memory, clears images in a command buffer, reads GPU timestamps and cleans up. This is a conservative independent test, not a measure of game GPU headroom or LSFG performance. The queue wait is blocking and should only be used in a controlled diagnostic process.

The environment used for development lacked Vulkan headers, a usable driver, and the PS5 SDK. The local environment could not compile or execute Vulkan; the subsequent GitHub Actions run did both successfully on Linux llvmpipe. It is not a PS5 ELF. No console integration, swapchain, frame capture or interpolation is implemented, and automatic activation remains disabled. The next step is to compile the standalone Vulkan experiment and validate it in an authorized homebrew renderer before considering console integration.

No proprietary DLL or shader data is included.


## Toolchain milestone v0.3

Public SDK v0.50 is pinned to its release archive and SHA-256, as reported by the upstream GitHub release. See [SDK documentation](https://github.com/ps5-payload-dev/sdk) and [release](https://github.com/ps5-payload-dev/sdk/releases/tag/v0.50).

On Ubuntu 24.04 or compatible Linux:

```sh
sudo apt-get update
sudo apt-get install clang-18 lld-18 curl unzip make binutils
bash tools/setup_ps5_sdk.sh "$HOME/ufg-sdk-v0.50"
export PS5_PAYLOAD_SDK="$HOME/ufg-sdk-v0.50"
make -C native/ps5
```

The target is build/UniversalFrameProbe.elf. The executable is only a smoke test of the toolchain and portable arithmetic: no Vulkan, frame capture, game access or installation. Its source was compiled on Linux with GCC, warnings as errors and undefined-behavior sanitizer; the matching Git blob hashes were verified. Output: UFG_SMOKE_OK rgba8_bytes=24883200 synthetic_ms=0.010000. This is not a PS5 binary or hardware result.

The Diagnostic builds workflow builds the standalone Vulkan probe on a Linux software Vulkan driver and attempts SDK cross-compilation in a separate job. A successful cross-compile would provide an untested artifact, not proof of runtime compatibility. Do not autoload it. No PS5 execution or driver integration has been validated. The local development container has no working external GitHub DNS, so it cannot download the SDK itself.

The upstream ps5-mvfg driver is not a generic desktop Vulkan loader. Its archive, module toolchain and platform-specific dependencies require separate validation. No upstream driver code or proprietary assets are included.

## Verified CI build

[Run 47780268600](https://github.com/casparev/PS5-Universal-FG/actions/runs/47780268600) completed with both host and PS5 toolchain jobs successful. Artifact `ps5-toolchain-smoke-untested` contains the standalone ELF and checksum. This does not validate PS5 runtime compatibility, GPU integration or LSFG. No autoload.
