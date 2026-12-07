# Test 016 — LSFG host execution and PS5 cross-compilation

On 2026-12-07 the C++20 backend ran in Ubuntu 24.04 on WSL with the llvmpipe CPU Vulkan driver (LLVM 20.1.2). The test read the owner's Steam Lossless.dll 3.2.2.0 as data, verified its SHA-256, and created 25 shader modules in memory. The repository and CI need only public sources to compile. Running the image test locally also requires the matching owner-supplied DLL.

## Image test

The fixture translates a textured image by eight pixels per input. The reference is the same texture shifted halfway between successive inputs. Two sessions run in opposite directions with a history reset between them. Each session feeds four inputs and requires the backend to start generating on the third. The test reads the image back and checks each output against both repeated-input baselines. Errors are mean absolute RGB differences on a 0–255 scale over the full image.

| Resolution | Inputs | Outputs | Generated error | Previous or next input error |
|---|---:|---:|---:|---:|
| 320×192 | 8 | 4 | 1.35–2.01 | 18.00–18.99 |
| 2560×1440 | 8 | 4 | 1.16–3.70 | 18.26–18.34 |

Both runs used full-resolution flow and R8 flow storage. At 1440p VMA reported 107,131,904 allocated bytes across 171 allocations in 234,881,024 bytes of allocator blocks immediately after backend creation. This includes the host staging buffer. It measures the host driver at one point in time. Console memory, input latency, display rate and frame budget remain unmeasured.

## Reproduce locally

In Ubuntu install the host Vulkan development libraries, Mesa CPU driver, C++20 toolchain, Git, CMake, Ninja and libssl-dev. From the repository root run:

```sh
bash tools/build_lsfg_backend.sh
export MESA_SHADER_CACHE_DISABLE=true
export VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json
build/lsfg-host/bin/ufg_lsfg_host "/path/to/Lossless.dll" --1440p
```

Omit `--1440p` for the smaller case. The test accepts the observed 3.2.2.0 file hash. The measured runs also requested the Khronos validation layer.

## Native build and remaining checks

Commit `3ffe4d0` passed [native adapter compilation](https://github.com/casparev/PS5-Universal-FG/actions/runs/47914200753) and [host and toolchain diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/47914200832). The four-output 1440p run was repeated locally on this commit. CI compiled the LSFG test with public dependencies and had no private shader input.

`bash tools/build_lsfg_backend.sh --ps5-objects /path/to/PS5_VulkanTemplate` builds a static archive with the same backend sources, the pinned PS5 title SDK, Volk and VMA. The local archive contained 14 relocatable objects. The host runner uses the system Vulkan loader. The static archive still needs to be linked into a native title and exercised on the console.

The actual modules require `shaderStorageImageWriteWithoutFormat` in addition to FP16 and extended storage formats. Verify and enable that feature on the title's device before pipeline creation. Test native allocator block sizes, reset, synchronization, image quality and presentation independently. The last hardware evidence remains the five v0.13 diagnostic shaders in Test 015.

The backend snapshot declares GPL-3.0-or-later with the lsfg-vk and Eden notices. VMA is MIT-licensed. Exact revisions are pinned in the build script. Any future linked owner bundle needs the corresponding sources and notices. No DLL, translated modules or private shader pack belongs in a build artifact. [Backend provenance](https://github.com/Swordpdf/ps5-mvfg/tree/539b15eb988d03ecdd8a14791e70eae454975cdc/third_party/lsfg-vk) · [VMA source](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/tree/c788c52156f3ef7bc7ab769cb03c110a53ac8fcb)
