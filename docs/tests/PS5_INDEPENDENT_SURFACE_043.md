# Test 043 — Independent surface qualification

Branch test/independent-surface-043, based on 5aeb905b494185f3c2f4ffa8addedb2234e47bd1.
Separate from Codex's broker work. Read AGENTS.md. No console run, renderer
deployment, or new native build. Preserve all prior titles.

## Readiness decision

Pinned HUD/DualSense Overlay v1.0.0:
https://github.com/erickdavestech/ps5-hud-dualsense-overlay/blob/f78c966885b1dbf028c9f8599ae82b4e5b2372d5/README.md
Reviewed README again: actual image sprites and changing controller artwork,
fixed position/size, tested Slim 13.60 with kstuff-lite only. Uses system UI
hooks, not a public independent presentation API. Warns about duplicate
overlays and unsafe asset loading. No verified Relapse compatibility,
supported arbitrary texture submission, display timing, or coexistence
with another overlay. **BLOCKED** for new renderer deployment. Do not copy
or implement hooks or change system protections. Only an already supported,
authorized existing surface can qualify for hardware tests. No new ELF.

## First implementation: independent evidence regions

Existing v0.22 marker and compare_feedback use one fixed region; a small
overlay needs a different region so original and output markers can coexist.
tools/ufg_surface_probe.py implements a distinct 408x36 pixel marker at
(96,756) in uncropped 1920x1080 normalized coordinates, disjoint from the
v0.22 source marker. Three rows contain black/white references, a fixed
32-bit signature, a nonzero uint32 run ID and its complement. Assets are
opaque grayscale PNGs for host fixtures, not a console installer.
At another display geometry scale both regions consistently and verify the
actual positions before decoding. No inference from crop or unreadable video.

Generate a local reference patch:
    python -m tools.ufg_surface_probe asset 0x43000001 surface.png

For an authorized future surface, collect independently observed display and
capture clips over the same interval. Separately collect a positive control
with the same marker embedded in the owned producer's test imagery or a
controlled capture-permitted fixture. Do not change any existing title.
Decode all three to tightly packed full-frame 1920x1080 NV12, preserving
cadence and verifying geometry, and run:
    python -m tools.ufg_surface_probe compare capture.nv12 display.nv12 calibration.nv12

Requires readable original markers (>=95%, at least two distinct IDs)
in all three streams, >=95% surface detection in display and calibration,
and calibration covering all displayed IDs. No-match is **only**
NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES; synchronized visual review and a
positive control in the same capture mode/geometry are mandatory. A match
indicates potential feedback; malformed markers, unrelated detected IDs,
truncation, inadequate controls are insufficient. Detection cannot prove
physical exclusion under arbitrary cropping/occlusion. Full-screen surfaces
can hide the source marker on the display, so this tool is scoped to small
overlay 043-A/D; full-screen needs a separate producer log/control. No
hardware cadence or latency inferred by this tool.

## Hardware gate order (proposed, all pending)

043-A: existing compatible authorized small image surface over v0.22
originals-only, baseline and active intervals >=20 s, source IDs/log,
controls and normal teardown. No other overlays.
043-B: full-screen surface only after A; source progress independent of
visible source marker, focus, normal exit, no suspension.
043-C: preloaded numbered image alternation only if supported; independent
display observation, low rate first then 30/60, target 60 s; distinguish
UI callbacks from actual visible frames.
043-D: compare actual same surface in native recording and qualified
live capture separately; native clip exclusion alone does not grant live
access. Prefer early static comparison after A before dynamic development.
No new LSFG integration until independent capture, present, non-feedback,
resource coexistence and passthrough are established.

Source research remains parallel: native recording/SceAvCapture, title-bound
live capture, documented resource ownership and timing. Stream8 remains
blocked pending compatible authorized setup. No speculative process access
or renderer modifications. No retries of PSCapture or posix_spawn.
