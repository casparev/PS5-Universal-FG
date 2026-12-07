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
