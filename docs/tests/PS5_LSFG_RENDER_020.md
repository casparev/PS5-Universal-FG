# Test 020 — render cost and session evidence

PS5-UFG LSFG Motion v0.17 uses PPSA99285 and version 01.000.017.
The owner's v0.16 LIVE photo shows 1,526 originals and 1,526 generated
submissions, 27.90 total submissions/s and 1.088 ms mean GPU pipeline time.
The latest RGB MAE was 0.062 against a repeat baseline of 0.379, with
zero ties or losses in 16 sampled checks. Scanout, HDMI and displayed FPS
were N/A. Low GPU dispatch time alongside slow submissions indicates a
bottleneck elsewhere in the frame path.

The renderer caches the static grid and the moving panel outside the timed
session. The live path copies the background and overlays the translated
panel, preserving the original pixels. Six 1440p renders at varied positions
matched the v0.16 renderer byte-for-byte in WSL. In that run the scene
rendering loop took 84.4 ms total before and 7.3 ms after caching. This
measurement covers scene painting on the PC. PS5 submission rates remain
to be measured. Ten interpolated 1440p outputs passed the host comparison.

## Evidence retrieval

The title writes a timestamped log in the existing `/data/ufg-lsfg` directory.
The log captures start and stop markers and samples every five seconds,
including submitted pair count, rate, GPU timing and image quality.
CIRCLE freezes the result and writes a 1280×720 BMP of the app buffer
including the HUD. Retrieve `PPSA99285-*.log` and
`PPSA99285-*-results-*.bmp` via BFpilot after stopping. The BMP records the
app's submitted image. Actual scanout remains unmeasured.
