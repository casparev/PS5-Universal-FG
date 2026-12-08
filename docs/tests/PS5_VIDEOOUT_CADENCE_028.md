# Test 028 — VideoOut observation cadence

v0.23 PPSA99291 combines the readable submission counter with title-owned VideoOut observations. The log reports observed flips per second between the first and last distinct observed flips, the largest interval between observations, and IDs missed strictly between two observations. These timestamps come from the observing thread. A missing observation cannot establish that the display dropped a frame. A segment with fewer than two observations reports an unavailable rate.

Use the same scene through SQUARE transitions with LSFG off, on, then off. Compare the submission rates, the observed rates and the coverage. Retrieve evidence from the PC with the existing collector. HDMI output is outside this measurement.
