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

## Sequence log collector
Updated tools/ufg_native_log.py (9b2b233d4ad0ffa4dbef8152d6781f2c49ce1010) and its regression tests (53eaa6f991b2f6f9e811a2e564c7eedb299575be). It accepts live optional klog or --input existing log, recognizes v0.9 and requires 120 zero-error pair records, metrics, 120+120 successful present submissions, near-60 Hz mode, wall throughput and exit request before reporting SEQUENCE_SUBMITTED_EXIT_REQUESTED. Missing records give INCOMPLETE; any pixel mismatch remains FAIL. This tool is a separate repository helper, newer than the running native build; no change to the executable or transfer tool. Successful submissions are not proof of actual scanout or sustained 60 FPS. Tests pending CI verification at time of writing.

## Complete private build verified
Run 47826495962 job 146654081961 completed success on 2026-12-07. Native link and staging passed, eboot.bin 24,361,005 bytes. Log UFG_ARCHIVE_MODES_OK, PS5-UFG-PPSA99277.zip: OK, corresponding-source.tar.gz: OK, ufg_transfer.py: OK, UFG_PRIVATE_TEST_BUNDLE_OK. Owner artifact 16061904716 (340,529,995 bytes), PS5-UFG-sequence-v09-UNTESTED. Source and transfer helper included. Host log parser regression job 146657602704 passed all 22 tests. No hardware verification of sequence or automatic transfer yet.

## Owner hardware observation
Owner reports that after using the standalone transfer correction, PS5-UFG Sequence launches, displays a moving square and then closes. This is positive evidence of title-owned visible presentation on PS5 Slim 13.60. It is not proof of completion of all 120 pairs, successful exit status, unique displayed 60 FPS, or measured GPU timing; the completion notification and kernel metrics have not yet been supplied. The transfer correction apparently allowed installation; no UFG_TRANSFER_OK transcript or actual mode listing was supplied, so automatic mode/hash verification is not independently confirmed. Keep the known-good titles unchanged. Next obtain kernel log for the launch with UFG_SEQUENCE_METRICS, UFG_PRESENT_SUBMITTED, UFG_PRESENT_WALL, UFG_NATIVE_SEQUENCE_OK and exit status; distinguish measured submission throughput from scanout. No changes to application binary in this step.

## ShadowMountPlus logs — owner archive bfpilot-download(3).tar
Inspected both members directly: debug.log (127113 bytes), debug.log.1 (97862 bytes). No kernel log or UFG_SEQUENCE_METRICS, UFG_PRESENT_SUBMITTED, UFG_PRESENT_WALL, UFG_NATIVE_SEQUENCE_OK records. debug.log lines 1202–1209 show successful installation of PPSA99277 at 14:39:46 from /data/homebrew/PPSA99277, bridge result 0x00000000. Lines 1216–1232: started pid 194 at 14:39:54, stopped 14:39:59, runtime release completed 14:40:00. Lines 1241–1257: started pid 196 at 14:40:30, stopped 14:40:35, runtime release completed 14:40:36. Two reproducible roughly five-second process lifetimes plus owner's moving-square observation confirm visible title execution; no exact exit code, completed pair count, GPU timing or scanout FPS proven. Do not divide expected frame count by process lifetime to claim FPS. Obtain ShadowMountPlus View Kernel Log immediately after a run. Owner requests mandatory on-screen telemetry in all subsequent graphical test builds; see docs/TELEMETRY.md.

## Hardware kernel evidence — 2026-12-07
Owner supplied kernel snapshot with two v0.9 sessions on PS5 Slim 13.60, native title PPSA99277, pids 196 and 198. Both show device=PlayStation 5 GPU (RADV NAVI21), UFG_DISPLAY_MODE 2560x1440 refresh_millihz=59940 and five registered videoout framebuffers (0–4). Individual shown pair records report mismatch_pixels=0. Exact summary records:

```
UFG_SEQUENCE_METRICS pairs=120 generated=120 mean_ms=0.244400 p95_ms=0.248400 max_ms=0.334640 over_16_67=0 over_33_33=0
UFG_PRESENT_SUBMITTED real=120 generated=120 total=240 refresh_millihz=59940
UFG_PRESENT_WALL elapsed_s=3.978075 submitted_per_s=60.331 (not measured scanout)
UFG_PRESENT_SEQUENCE_OK submitted only; not verified scanout or LSFG
UFG_NATIVE_SEQUENCE_OK (present submitted, not measured scanout)
```

```
UFG_SEQUENCE_METRICS pairs=120 generated=120 mean_ms=0.243579 p95_ms=0.247320 max_ms=0.249160 over_16_67=0 over_33_33=0
UFG_PRESENT_SUBMITTED real=120 generated=120 total=240 refresh_millihz=59940
UFG_PRESENT_WALL elapsed_s=3.978725 submitted_per_s=60.321 (not measured scanout)
UFG_PRESENT_SEQUENCE_OK submitted only; not verified scanout or LSFG
```

Aggregate 480 successful present submissions in 7.956800 s = 60.325759/s, evenly divided between original and generated. Three image allocations total 44,236,800 bytes (42.1875 MiB), excluding swapchain and driver resources. GPU dispatch time is only known-motion synthetic interpolation, not total pipeline latency or LSFG performance. Do not equate submit throughput with measured scanout. Kernel reports DMEM 0x300000000 (12 GiB) and FMEM 0x1c000000 (448 MiB) for the second native app launch; these are budgets/sizes, not free memory or permission to access other apps.

### Exit defect — still open
After both successful presentation summaries, sceApplicationExitSpawn3 is called and the first process terminates; subsequent spawn of ELF path=exit fails with 0x80aa001a errno=22, followed by CRASH KILL_END and completed EndAppMount. This is separate from the prior initial-exec errno=13 defect and from GPU work. First session contains UFG_NATIVE_SEQUENCE_OK; second does not, so no confirmed clean exit or notification success. Race between termination and logging is plausible but not proven. The existing strict log parser's exit gate is not met. Verdict: hardware compute/present-submission PASS, clean exit FAIL/OPEN, physical scanout NOT MEASURED. Next version must retain final telemetry screen and investigate normal exit lifecycle using supported title APIs; no changes to memory budgets, system services or commercial games. Keep v0.9 as reference. No new binary produced in this documentation step.
