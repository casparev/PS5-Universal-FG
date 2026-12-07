# Native title staging — v0.8

This step prepares a separate homebrew title for the already validated 1440p single-pair compute test. No commercial games are accessed or modified. No installation or launch is performed.

## Implemented
- tools/native_title_metadata.py: writes a new sce_sys/param.json; refuses overwrite, commercial IDs and known upstream test IDs. Requests standard display attributes and does not request a flexible-memory override. The example candidate PPSA99276 is not a globally allocated title ID: check the console for collisions before any installation.
- tests/test_native_title_metadata.py: checks metadata shape, rejection of known IDs and no memory-budget override.
- tools/stage_native_title.sh: local-only staging recipe. Repeats final RADV link validation, verifies hashes, rebuilds the upstream clean-room runtime, uses the pinned upstream native title tool, validates containers and records build provenance. Does not publish files or access the console.

Expected local structure:
    PPSA99xxx/
      eboot.bin
      sce_sys/param.json
      sce_module/libc.prx
      shaders/glsl/ufg/midpoint.spv
      BUILD_PROVENANCE.txt
      SHA256SUMS

## Preconditions
The RADV compilation and import verification must succeed. Build 47798473539 was still compiling the driver at the last check; no final ELF is available from the diagnostic artifact. The new staging script has not been run end to end. Its local output is not yet a distributable release: source/licence review, title ID availability, icon/metadata acceptance by the installed manager, and hardware validation remain open. No proprietary LSFG material is included.

Once the link gate passes, the next CI iteration can run the local staging recipe in the same workspace as the driver build, with a collision-checked title ID, and publish only after corresponding-source and licence requirements are met. Do not send this folder via ELF loader. Native logs use the title's klog path, not the payload TCP stdout; log retrieval from the native app must be tested separately.

## Acceptance
Native app launch and one 2560x1440 midpoint dispatch; zero pixel mismatches; notification; normal exit. No claim of 60 FPS presentation, LSFG support, or game capture from this diagnostic.

## Staging CI failure and correction (2026-12-07)

Run 47799909265: RADV archive, final link and deterministic libc.prx verification succeeded. Converter stopped with `no public SDK stub exports required symbol radv_EnumeratePhysicalDevices`. Mesa's pinned vk_entrypoints_gen.py documents missing weak implementations as NULL, and vk_instance.c supplies vk_common_EnumeratePhysicalDevices. Earlier import gate used nm uppercase U only, missing weak undefined imports. Local Clang/LLD 17 reproduction confirms hidden weak declaration resolves to zero, leaves a required dynamic import intact and introduces no relocation for the optional pointer. Updated check_native_link.sh generates hidden declarations only for undefined default-visible weak entries in the actual generated Mesa dispatch tables, repeats link, compares all remaining imports and checks SDK exports including weak imports. No dummy functions, no bypass of required import checks. Regression tests added. Native packaging must be revalidated in CI; no package available at this stage.
