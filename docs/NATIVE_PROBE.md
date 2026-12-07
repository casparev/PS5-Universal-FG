# Native probe v0.2 (host development)

Target remains Cyberpunk 2077 PPSA04029 v02.120 on PS5 Slim 13.60 Relapse. No game patches, memory reservation modifications, graphics changes or FPS unlocks.

## Verified host component
Portable C11 functions calculate minimum RGBA8 storage for three images, enforce a cumulative allocation cap without integer overflow, and convert hardware timestamp ticks to milliseconds, including wraparound for a measurement shorter than one wrap. Eleven assertions passed with GCC and undefined-behavior sanitizer; the existing six Python tests also passed.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Standalone Vulkan experiment (uncompiled and untested)
Requires Vulkan development headers, loader and an actual compatible driver.

```sh
cmake -S . -B build-vk -DUFG_VULKAN_PROBE=ON
cmake --build build-vk
./build-vk/ufg_vulkan_probe
```

Creates its own Vulkan instance, device and three 1920x1080 RGBA8 images, checks actual allocation requirements against a 128 MiB cap, allocates device-local memory, clears images in a command buffer, reads GPU timestamps and cleans up. This is a conservative independent test, not a measure of game GPU headroom or LSFG performance. The queue wait is blocking and should only be used in a controlled diagnostic process.

The environment used for development lacked Vulkan headers, a usable driver, and the PS5 SDK. The Vulkan source was therefore not compiled or executed. It is not a PS5 ELF. No console integration, swapchain, frame capture or interpolation is implemented, and automatic activation remains disabled. The next step is to compile the standalone Vulkan experiment and validate it in an authorized homebrew renderer before considering console integration.

No proprietary DLL or shader data is included.
