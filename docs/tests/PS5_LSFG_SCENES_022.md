# Test 022 — 1440p layered scene and controlled cuts

PS5-UFG LSFG Scenes uses PPSA99287 and version 01.000.019.
The live scene combines a scrolling city, a faster moving panel, a foreground
post that occludes the panel, and fixed text. Both modes use the same scene.
The analytic midpoint provides the reference for periodic RGB error samples.
Watch the foreground post for trails and the fixed sign for instability.

CROSS starts, SQUARE toggles between LSFG and originals, TRIANGLE cuts between
DUSK and NIGHT, and CIRCLE stops and saves RESULTS. A cut starts a new log
segment. With LSFG active it primes the backend twice from the new scene before
submitting an interpolated image. The swapchain stays open. Use the same
sequence with generation on and off for a visual comparison.

Run each scene through several passes of the foreground post. Try
DUSK → NIGHT with LSFG active, then repeat with FG disabled and re-enable it.
Read PerfBar if available. BFpilot can retrieve the app log and capture after
the stop. The HUD reports submissions and the log retains the scene name,
quality checks, cut boundaries and separate timing for preparation and presents.

## Verification and release

The WSL 1440p run passed the startup, live, blit, A/B resume and scene cut
checks. The first sampled NIGHT output after a cut had RGB MAE 0.1237
against the better repeated-original baseline of 0.3585.
The [native adapter](https://github.com/casparev/PS5-Universal-FG/actions/runs/47929321500)
and [diagnostic](https://github.com/casparev/PS5-Universal-FG/actions/runs/47929321859)
workflows passed. WSL build `46ff303` passed native linking and packaging.
BFpilot verified 32 files and nine directory modes on PS5. The local package
is in `build/v019-local/package`. App ZIP SHA-256
`21f6b8dad952027a1254b8f7dfc7aa9ed8bf07eb3a76444bd1cceeb74fcc55b1`.

## Owner hardware result

BFpilot retrieved three logs and three RESULTS captures. The logs show
19 completed DUSK segments, including 16 A/B toggles. The longest LSFG
segment ran for 81.711 seconds with 2,430 originals and 2,430 generated
frames at 59.478 total submissions/s. GPU BLIT was active. Mean GPU time
was 1.051 ms, p95 was 1.055 ms and maximum was 1.060 ms. The longest OFF
segment recorded 30.115 original submissions/s with zero generated frames.
Across the logs, all 41 sampled generated outputs beat the repeat baseline.
The longest session's last RGB MAE was 0.114961 versus 0.246810.

The inspected RESULTS capture matched the longest segment. Evidence is
under `build/v019-local/evidence`. The initial logs covered DUSK.

## NIGHT and live cut follow-up

A subsequent PS5 log recorded three TRIANGLE scene cuts and four SQUARE
toggles across eight segments. The cut sequence was DUSK → NIGHT → DUSK →
NIGHT, and LSFG generated outputs in the new scene after each cut. The
longest NIGHT segment recorded 305 originals and 305 generated frames at
59.370 total submissions/s over 10.275 seconds, with 1.051 ms mean GPU time
and GPU BLIT. The longest NIGHT originals-only segment reached 30.205
submissions/s with zero generated frames. All 11 sampled outputs in the
follow-up beat the repeat baseline.

The recovered RESULTS image shows the NIGHT sign and the moving panel partly
occluded by the post. It matches the final resumed LSFG segment. Actual
scanout and the duration of the pause during a scene cut remain unmeasured.
