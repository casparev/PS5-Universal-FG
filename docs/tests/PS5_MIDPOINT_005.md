# UFG 1440p midpoint reference — v0.6

Owner selected 2560x1440 for the controlled homebrew prototype only; commercial-game graphics stay unchanged. Target sequence: 30 original frames/s, 30 interpolated frames/s, 60 presented frames/s. The current implementation executes ONE midpoint pair offscreen; it does not yet pace or present a stream.

## Implemented
- native/shaders/midpoint.comp: Vulkan compute, two packed RGBA8 input buffers, one output, known horizontal displacement (8 pixels per 1/30 s nominal input interval). Each sample is warped by half the known displacement and averaged.
- native/vulkan_midpoint.c: synthetic rectangle on solid background, 2560x1440, validates every output pixel against the analytical midpoint, with fence, host-read barrier, timestamp and bounded memory. Three logical buffers total 44,236,800 bytes (42.1875 MiB), allocation requirements capped at 64 MiB (not including driver overhead). No proprietary code, no capture or game hooks.
- CI compiles GLSL to SPIR-V and runs on Mesa lavapipe (CPU Vulkan). Build run: https://github.com/casparev/PS5-Universal-FG/actions/runs/47794457786

A passing run requires UFG_MIDPOINT_OK and mismatch_pixels=0. CPU driver timings are not PS5 GPU timings. Known motion is an oracle to verify plumbing, not optical flow, LSFG or generalized image interpolation. One pair is not proof of 60 FPS.

## Native PS5 port gate
The owner's FSR4 showcase photo confirms native graphics output at 1440p60; direct ELF capacity remains zero. Do not retry allocation from the loader or alter memory budgets. Use a separate native homebrew title, not a loader ELF. Reference: PS5_VulkanTemplate revision 91179df760df1e6c6f2d4d172bc435319d79ff3c (native RADV, volk, display). No verified release binary for that template was available in prior research. Build dependency integration and licence review are outstanding; no native package yet.

Port the compute shader and owned buffer test through the template's native Vulkan dispatch; confirm actual device, timestamps and pixel correctness. Then add owned-image rendering and a 60 Hz presentation loop with independent 30 Hz source and generated-frame counters, normal exit, log and notification. Require sustained unique output, no GPU faults, no game access. Only then evaluate an authorized LSFG backend. No game patches, FPS unlocks, resolution reduction or reservations changed.
