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

## Local release

The WSL build of `bef5478` reused pinned RADV and verified linking, imports,
container integrity and the two-file installer. The local BMP test verified
dimensions, payload size and color conversion. On PS5, BFpilot verified
32 files and nine directory modes. The ZIP, installer and source archive
are in `build/v017-local/package`. App ZIP SHA-256
`ae34ddf523c37270d55c4c291def97e890a1c9b789f5b9fd5cb82e679b01aee3`.
The [native adapter](https://github.com/casparev/PS5-Universal-FG/actions/runs/47923508392)
and [diagnostic](https://github.com/casparev/PS5-Universal-FG/actions/runs/47923508281)
workflows passed.

## Owner hardware result

BFpilot retrieved one log and three 1280×720 RESULTS BMPs directly from the
console. The log shows three LSFG sessions with fresh counters and successful
stops. The third screenshot was opened and matched the third stop report.

| Session | Elapsed (s) | Original + generated | Total submissions/s | Mean GPU (ms) | Quality ties or losses |
|---|---:|---:|---:|---:|---:|
| 1 | 24.860 | 745 + 745 | 59.936 | 1.060 | 0/8 |
| 2 | 9.147 | 274 + 274 | 59.912 | 1.059 | 0/3 |
| 3 | 46.907 | 1,406 + 1,406 | 59.949 | 1.058 | 0/15 |

The longest session reported 1.063 ms rolling p95 and 1.066 ms maximum
GPU pipeline time. Its last sample reached 0.083915 RGB MAE against a
0.379033 repeat baseline. The display mode was 59.940 Hz. Scanout and
HDMI remained N/A. The owner independently reported a 60 FPS PerfBar
reading in the v0.17 test. The reading is an external overlay observation.
Local evidence is under `build/v017-local/evidence`.
