# Test 021 — frame generation A/B control and GPU presentation

PS5-UFG LSFG GPU Present uses PPSA99286 and version 01.000.018.

Press CROSS to start the moving 1440p scene. During the run SQUARE toggles
frame generation without recreating the swapchain. The OFF interval submits
originals only, paced at half the selected display refresh. In the 59.940 Hz
mode this targets 29.970 original submissions/s. Turning generation back on
primes fresh LSFG history with the last visible original and the next source
frame. Each toggle closes the preceding log segment and starts new counters.
CIRCLE stops and saves the usual log and capture. The owner can compare the
PerfBar reading in each mode on the same display.

On supported Vulkan formats the generated image is blitted from RGBA8 to
the BGRA8 swapchain and the two HUD rectangles are uploaded afterward.
The host readback is reserved for quality samples and RESULTS capture.
Devices without blit support use the existing CPU copy. The HUD identifies
the active path. The log measures preparation and presentation wall time
per input. Presentation wall time includes FIFO pacing and measures the
application, while scanout FPS remains unavailable.

## Verification and release

The WSL host test confirmed a 1440p GPU blit identical to the CPU channel
conversion, deferred capture, and correct LSFG output after original-only
rendering and re-priming history. The 30 Python tests and five C tests passed.
[Native adapter](https://github.com/casparev/PS5-Universal-FG/actions/runs/47926413216)
and [diagnostic](https://github.com/casparev/PS5-Universal-FG/actions/runs/47926413373)
workflows passed. The local WSL build of `a1aa141` passed native linking,
import checks and packaging. BFpilot verified 32 files and nine directory
modes on the owner's PS5. The package is in `build/v018-local/package`.
App ZIP SHA-256 `56dc0c137ee226d6f05c269f8e83ef38e86345cf3e73125d134d3307f0adadf9`.
Native blit selection, controller switching and the PerfBar comparison
await the owner's test.
