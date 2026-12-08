# Test 023 — Cooperative frame handoff on Windows

Base commit `c21c3d1` (v0.19). This test runs in two cooperating Python processes on the PC. A duplex OS pipe carries a sequence number, monotonic timestamp and pixels for each synthetic RGBA8 frame (64 × 36). The producer schedules 36 samples at 30 Hz and allows one unacknowledged frame. When that slot is occupied, it drops the new sample. The consumer validates every received pixel, checks sequence and timestamp order, then acknowledges the frame. The producer checks the acknowledgement refers to the pending frame.

| Consumer delay per frame | Scheduled | Received | Dropped | Byte or ordering errors |
|---|---:|---:|---:|---:|
| 0 ms | 36 | 36 | 0 | 0 |
| 80 ms | 36 | 12 | 24 | 0 |

These counts repeated in the full 32-test Python suite and three focused reruns on Windows. The sandbox denied TCP loopback, so the control uses a local pipe. Reproduce with `python -m unittest discover -s tests -p test_capture_present_control.py -v`.

The test verifies CPU frame handoff and bounded backpressure. GPU image sharing, game-frame acquisition, LSFG and display timing remain unmeasured by this test.

## Next tests

1. Use a renderer we control to export numbered originals, then show them in a consumer with its own window. Verify presentation order and count drops separately from submissions.
2. In the owned PS5 homebrew, validate completed flips against submitted original and generated frame IDs. Keep the existing live A/B control and record the displayed sequence using independent evidence where available.
3. Keep independent PS5 capture and presentation on hold until supported interfaces are identified for both game-frame access and a separately owned presentation target that can coexist with the foreground title.
