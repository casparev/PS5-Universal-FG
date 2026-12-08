# Test 028 — VideoOut observation cadence

v0.23 PPSA99291 combines the readable submission counter with title-owned VideoOut observations. The log reports observed flips per second between the first and last distinct observed flips, the largest interval between observations, and IDs missed strictly between two observations. These timestamps come from the observing thread. A missing observation cannot establish that the display dropped a frame. A segment with fewer than two observations reports an unavailable rate.

Use the same scene through SQUARE transitions with LSFG off, on, then off. Compare the submission rates, the observed rates and the coverage. Retrieve evidence from the PC with the existing collector. HDMI output is outside this measurement.

The local WSL build from `dda974c28d570533332c053b760bd60746923c55` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48052843904) passed. The app ZIP at `build/v023-local/package` has SHA-256 `860db5da71da050f789d9008339584b3c6866cf76f3f642ff193a9c3f59bf91c`. BFpilot verified 32 files and nine directory modes on the PS5. The first v0.23 hardware session is pending.
