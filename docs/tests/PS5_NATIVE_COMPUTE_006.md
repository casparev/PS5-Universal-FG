# Native compute adapter — v0.7

Goal: port the exact 2560x1440 midpoint oracle to a standalone native PS5 title, separate from the ELF loader. Owner environment: PS5 Slim 13.60, Relapse, ShadowMountPlus. No commercial game access or configuration changes.

## Implementation
- native/vulkan_midpoint.c exports ufg_midpoint_run(shader_path). Host uses Vulkan loader; optional volk dispatch loads instance/device functions after successful creation.
- native/ps5/title_main.c is the native entrypoint, initializing volk from the statically linked RADV vk_icdGetInstanceProcAddr. Shader path /app0/shaders/glsl/ufg/midpoint.spv. Logs go to stderr (the upstream platform layer routes this to klog). Native notification reports success or failure separately.
- tools/build_native_objects.sh compiles the five relocatable objects and shader. It requires the exact template commit 91179df760df1e6c6f2d4d172bc435319d79ff3c and SDK fork commit 611893fc25ef3e138f5bc2c90d829d8b58174cd2.
- .github/workflows/native-adapter.yml tests the volk dispatch path on CPU Vulkan and builds native objects against the pinned SDK.

## Build evidence and limits
Native adapter CI: https://github.com/casparev/PS5-Universal-FG/actions/runs/47797390161 .
Previous direct Vulkan CI: https://github.com/casparev/PS5-Universal-FG/actions/runs/47794457786 (PASS, zero mismatches, llvmpipe 85.726013 ms; not PS5 timing).

The artifact is relocatable objects only, not executable, and not a PS5 installable application. The native RADV archive, final link, title packaging, complete-source/licence notices and hardware test remain separate gates. The upstream platform and driver include GPL-3.0-or-later code; comply with corresponding-source and licence requirements before distributing any linked title. Do not copy or bundle Lossless.dll.

## Future hardware acceptance
Only after successful native link and packaging, execute manually as its own homebrew title with commercial games closed. Expected UFG_NATIVE_BEGIN, device identity, allocation bytes, dispatch ms, mismatch_pixels=0, UFG_NATIVE_COMPUTE_OK and notification. This tests one offscreen pair only. No sustained frame rate or output presentation verified by that marker. If device lacks required buffer features or timestamps, stop rather than override capabilities. No automatic retry.

## CI result (verified)

Run 47797390161, adapter job 146554471111: success. The host volk path produced `device=llvmpipe (LLVM 20.1.2, 256 bits) size=2560x1440 allocation_bytes=44236800 dispatch_ms=77.435074 mismatch_pixels=0` and `UFG_MIDPOINT_OK known motion only; no presentation or LSFG`. All five native objects reported ELF REL x86-64; `UFG_NATIVE_OBJECTS_OK` was printed. Artifact 16049846597 is named native-adapter-objects-NOT-INSTALLABLE. No RADV static archive, final link, native application or PS5 hardware result in this run. Host timing is not PS5 timing.
