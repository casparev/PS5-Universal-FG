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

Scope: synthetic title-owned data first. No game executable changes, FPS unlocks, graphics overrides, resolution reductions or memory reservation changes. Future commercial-title telemetry requires independently validated sources; no claim of game capture or universal FG support. Gate: host unit tests for rate/counter semantics, native build, hardware photograph and corresponding diagnostic summary. No invented measurements or reporting target values as results.

## Manual continuous tests (owner requirement, 2026-12-07)
Future interactive synthetic benchmarks have no automatic frame/time limit. Explicit CROSS starts a fresh measurement, CIRCLE stops at the next complete pair and freezes results, CROSS starts again with zero counters. Initial ready screen, manual shell close only. No automatic exit request. Motion bounces without discontinuous reset while running. Rolling p95 last 120 dispatches, total-session mean/max/counters, 64-bit counters, bounded storage. Do not equate submissions to scanout. Controller disconnect/PS menu interception must not trigger unintended starts. Actual controller/presentation behaviour must be tested on PS5.
