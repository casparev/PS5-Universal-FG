# Test 018 — continuous LSFG in homebrew

PS5-UFG LSFG Live uses PPSA99283 and version 01.000.015. At startup the app
validates four LSFG outputs at 1440p. If the startup test succeeds, the app
keeps that backend for the live test. The app reads the owner's existing
Lossless.dll from the same runtime location as Test 017.

CROSS starts a new session and resets LSFG history. Two warmup inputs run
before timing starts. Each subsequent iteration feeds one new frame and
submits the preceding original followed by the generated midpoint. CIRCLE
stops and freezes results. CROSS starts again with fresh history and counters.
The first generated frame in each session is checked against the known
midpoint. The Vulkan GPU timestamps bracket the backend compute commands.
The submission rate also includes staging, readback, pixel conversion, HUD
and presentation overhead.

The READY and LIVE screens identify the active backend. A missing runtime
or unsupported startup falls back to the synthetic benchmark. A live
failure stops the test and reports details to the title log. Scanout FPS and
HDMI remain unavailable.

The local WSL host gate passed 30 Python tests and five C tests. The shared
1440p live path produced four outputs over two resets with positive Vulkan
timestamps. Each output beat both repeated-original baselines. This run used
the CPU Vulkan driver and provides host-only timing.

## Console check

Scan in ShadowMountPlus and launch PS5-UFG LSFG Live. Confirm the startup result
and the LSFG X2 line on READY. Press CROSS, run for 30 seconds, press CIRCLE and
capture RESULTS. Press CROSS a second time and check that the counters restart.
Report the submission rates and GPU mean, p95 and maximum. Close from the PS menu.
