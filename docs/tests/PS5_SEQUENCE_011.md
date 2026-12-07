# Test 011 — synthetic 1440p sequence and FIFO presentation (v0.9)

## Baseline
Owner confirmed PS5 Slim 13.60 native Compute title PPSA99276 success notification after manual permission repair. Keep that title installed unchanged.

## Implementation
- 120 consecutive source pairs, translating rectangle by 8 px per pair, midpoint by 4 px. Reuses three bounded coherent storage buffers and the known-motion shader. Every generated pixel compared to CPU oracle. Per-dispatch timestamp mean/p95/max and counts above 16.67/33.33 ms.
- Optional title-owned display surface VK_KHR_surface + VK_KHR_display, exact 2560x1440 near 60 Hz mode, opaque alpha, graphics/compute/present queue, B8G8R8A8_UNORM, FIFO. Surface usage TRANSFER_DST + COLOR_ATTACHMENT must be advertised. Swapchain images are acquired and copied from A then midpoint; fence protects source buffer reuse and present semaphores indexed by swapchain image. Fail closed if capability or operation fails. Colors are interpreted in BGRA byte order on display; oracle remains exact. No commercial app buffers.
- Counts 120 original and 120 generated successful queue-present submissions, and measures wall throughput (includes CPU oracle, uploads and wait). No independently measured scanout, displayed unique FPS or 30 Hz source capture. Serial readback/verification may miss refresh deadlines. Swapchain allocations additional to 64 MiB cap for own buffers; no memory-budget changes.
- New provisional PPSA99277, PS5-UFG Sequence 01.000.009, preserves known-good Compute title. Check for title ID conflicts. Private ZIP includes ufg_transfer.py for automatic upload, actual file modes and remote checksums. No manual chmod 0777. BFpilot API still hardware unverified.

## Verified host result
Run 47826290092, job 146653370088: all 19 Python tests passed (including 4 transfer tests), offscreen 120-pair Vulkan llvmpipe reference passed. UFG_SEQUENCE_METRICS pairs=120 generated=120 mean_ms=35.768323 p95_ms=43.771469 max_ms=53.420516 over_16_67=120 over_33_33=97. CPU driver performance not PS5 GPU timing. Native adapter run 47826282448 completed success, cross-compile only. No display calls executed by host reference. Full private sequence build 47826495962 in progress at last check; do not install until verified artifact and source archive available. Collect kernel log after launch, including UFG_SEQUENCE_METRICS, UFG_PRESENT_SUBMITTED, UFG_PRESENT_WALL, and UFG_NATIVE_SEQUENCE_OK or failure marker. Existing native log helper recognizes older single-pair markers and is not sufficient for sequence verdict.

Reference: pinned VulkanTemplate skills/ps5-homebrew/references/vulkan-on-radv.md and pinned Mesa src/vulkan/wsi/wsi_common_videoout.c. Actual console WSI behaviour remains untested. Not LSFG.
