# Required on-screen telemetry

Owner requirement, 2026-12-07: subsequent graphical UFG test builds must have a readable live overlay and final results on the television, showing original and generated frame statistics separately. This is a release acceptance requirement, not a feature already implemented in v0.9.

## Display fields
- Source/render resolution, generated buffer resolution, presentation swapchain resolution, and actual HDMI output resolution when independently queryable. Mark unknown values N/A; never assume swapchain size equals HDMI mode.
- Original unique frames produced and submitted; generated unique frames produced and submitted; total present submissions. Track each category over the same monotonic time window and show corresponding FPS. Do not equate submit calls with actual display flips or unique scanout frames.
- Selected refresh rate in Hz (millihertz converted to Hz); measured output refresh and measured scanout FPS separately when supported. Otherwise N/A.
- FG algorithm/status (OFF, known-motion synthetic, future LSFG if actually active), requested multiplier and observed output/source ratio. No fabricated generated FPS when FG inactive.
- GPU interpolation time (latest, mean, p95, max); wall-clock frame times and pacing; missed deadlines, dropped/repeated frames only when independently observable. Mark uninstrumented fields N/A.
- Test progress and validation errors. Results screen persists after measurement, until user exit or bounded timeout; exclude results screen and warm-up from benchmark counters.

## Engineering
Render overlay after interpolation, in the title-owned output path, to avoid feeding text into the interpolation or pixel oracle. Avoid per-frame logging, allocations and unnecessary readbacks in performance mode. Update text at a modest rate (e.g. twice per second) and measure overhead. Save the same summary to a local app-owned log where available; also emit klog. Do not require manual file permission changes; retain standalone verified transfer with legacy BFpilot support. Keep working Compute and Sequence titles unchanged while testing new versions.

Scope: synthetic title-owned data first. No game executable changes, FPS unlocks, graphics overrides, resolution reductions or memory reservation changes. Future commercial-title telemetry requires independently validated sources; no claim of game capture or universal FG support. The gate includes host unit tests for rate/counter semantics, a native build, and the corresponding evidence collected directly from the console. Owner recordings and feedback are optional.

## Evidence collection

The coding agent runs `python -m tools.ufg_collect_evidence PPSA99288` on the shared PC, substituting the current test title ID. The command can also watch an active test for a bounded time with `--watch-seconds`. It reads only matching logs and complete RESULTS images from BFpilot, and writes a local report with segment rates, submitted ID ranges and image links. An unfinished log line and an incomplete BMP are deferred to a later poll.

RESULTS images come from the title's own buffer. Counters and IDs in the report measure submissions. Actual HDMI output requires a verified display-side source, and its status stays N/A when none is available. The pinned PS5 VideoOut WSI uses the last shown flip argument internally for buffer reuse, but its Vulkan present-wait path waits on the swapchain semaphore. A future title-owned VideoOut probe must correlate the observed arguments to app IDs before treating them as display completion.

## External FPS references

- Common FPS v1.2.6 uses DCE flip-rate samples or HEN-shared FPS samples. Its reported hardware validation for that release is on firmware 13.0. The value is filtered and capped at 120 FPS. It cannot identify UFG's original and generated frame IDs. Keep this as an optional second measurement if a supported setup is independently verified on the owner's firmware 13.60. Use the existing title-owned VideoOut observations and app logs for every run. [Release evidence](https://github.com/porhe911/Common-FPS-for-PS5/releases/tag/v1.2.6) · [DCE sampler source](https://github.com/porhe911/Common-FPS-for-PS5/blob/849a3a0d086291cae5a82d2fd5e6f3d44d438b5f/src/ps5/dce_fps_sampler.cpp)
- OnionHEN documents an FPS and system-statistics overlay. The public main branch declares the project closed-source, and the linked public overlay repository is empty. The available documentation gives no usable interface for game pixel buffers, generated-frame submission, or independently collected per-frame measurements. [OnionHEN documentation](https://github.com/aydencharles/onionHEN/blob/f02cce259f22c1b98ceca4a9dda91579ebf839e5/README.md) · [Overlay repository](https://github.com/OnionBuddies/onionHEN-overlay-plugin)

For independent capture research, record encoded PTS, receiver arrival timestamps and advancing source IDs as separate measurements. A valid marker can correlate decoded frames to one completed originals-only source segment. Preserve repeats, unreadable frames, order changes and gaps as separate values. Verify the actual scale and crop before decoding. The existing v0.22 marker observer assumes fullscreen 1440p scaled to 1080p NV12 and reports arrival-based cadence. Offline clips require frame PTS for their playback cadence. A synchronized display-side capture would provide separate output evidence. [Capture readiness and offline control](tests/PS5_CAPTURE_PATH_COMPARISON_036C.md#offline-control-completed)

## Manual continuous tests (owner requirement, 2026-12-07)
Future interactive synthetic benchmarks have no automatic frame/time limit. Explicit CROSS starts a fresh measurement, CIRCLE stops at the next complete pair and freezes results, CROSS starts again with zero counters. Initial ready screen, manual shell close only. No automatic exit request. Motion bounces without discontinuous reset while running. Rolling p95 last 120 dispatches, total-session mean/max/counters, 64-bit counters, bounded storage. Do not equate submissions to scanout. Controller disconnect/PS menu interception must not trigger unintended starts. Actual controller/presentation behaviour must be tested on PS5.
