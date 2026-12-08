# Test 024 — Numbered frames in an owned Windows window

Base commit `194f00b`. This extends the two-process control from [Test 023](PS5_CAPTURE_PRESENT_023.md). The consumer opens and sizes a Tk window before the producer starts. For each frame it verifies the complete RGBA payload, draws the pixels and frame number, processes paint events, then verifies two points on the window client surface with GDI. Both points carry the producer's sequence in the green channel. The consumer acknowledges the frame only after readback passes.

| Consumer delay after readback | Scheduled | Verified on client surface | Dropped | Verified IDs |
|---|---:|---:|---:|---|
| 0 ms | 36 | 36 | 0 | All IDs from 0 to 35 |
| 80 ms | 36 | 12 | 24 | 0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33 |

Five consecutive Windows runs gave these results with zero byte, readback or ordering errors. The initial prototype opened the window during the measurement and verified 19 of 36 frames at zero injected delay. Opening the window before starting timed production removed this startup effect. Reproduce with `python tests/test_capture_present_control.py --window -v`. The client-surface measurement ends at GDI. Compositor presentation, monitor scanout and PS5 output remain unmeasured.

## Next PS5 hardware test

1. Add a visible frame ID and an original/LSFG marker to the owned homebrew's final output. Draw the marker after interpolation so it tracks the presented image without entering LSFG history. Log the same ID only after a successful queue submission for presentation.
2. Record a 60 Hz session independently, with a capture path that can resolve consecutive output frames. Use SQUARE to compare originals-only, LSFG x2 and originals-only within the same continuous scene. Match visible IDs and frame types to the log and count sequence gaps and repetitions separately. Keep CROSS, CIRCLE and manual close as in v0.19.
3. Check whether the pinned title-owned WSI can report completed flip IDs. The current `native/display_fifo.h` records successful `vkQueuePresentKHR` calls. Keep scanout FPS at N/A until either the completion mapping is verified or independent capture supports the measurement.
