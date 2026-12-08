# Test 029 — Independent VideoOut sampler

v0.24 PPSA99292 keeps the readable counter and removes the black-and-white strip. Frame identity stays in the application and VideoOut logs.

The VideoOut sampler queries the title's own handle from a separate thread with a nominal 4 ms sleep between queries. It records query errors, unique flip arguments, internal gaps and the observed cadence for each segment. A query in progress when a segment ends is excluded. The query times are CPU observations and HDMI remains unmeasured.

Compare DUSK first against v0.23 Test 028, then repeat in NIGHT, keeping the 1440p mode. For each scene use originals only, LSFG x2, then originals only. Compare the observed/submitted ratio, skipped IDs and longest observation gap, average GPU time and submission rate. Results from different scenes or substantially different segment durations should be compared separately.

The local WSL build from `178fa1ed3d15099ae79eb537a7831ac62679b692` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48054349601) passed. The app ZIP at `build/v024-local/package` has SHA-256 `4762189aedaaf8e2640d0426300da1b2db91edcde51bb1b2951b4ca3ec7a0f33`.

The agent transferred the verified package over BFpilot. Console readback matched all 32 file hashes, and modes were verified for the files and nine directories. Hardware sampling results are pending.
