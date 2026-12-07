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
