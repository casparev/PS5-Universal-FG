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
Console quality, timing and live cut behavior await owner evidence.
