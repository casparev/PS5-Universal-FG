# Test 029 — Independent VideoOut sampler

v0.24 PPSA99292 keeps the readable counter and removes the black-and-white strip. Frame identity stays in the application and VideoOut logs.

The VideoOut sampler queries the title's own handle from a separate thread with a nominal 4 ms sleep between queries. It records query errors, unique flip arguments, internal gaps and the observed cadence for each segment. A query in progress when a segment ends is excluded. The query times are CPU observations and HDMI remains unmeasured.

Compare DUSK first against v0.23 Test 028, then repeat in NIGHT, keeping the 1440p mode. For each scene use originals only, LSFG x2, then originals only. Compare the observed/submitted ratio, skipped IDs and longest observation gap, average GPU time and submission rate. Results from different scenes or substantially different segment durations should be compared separately.

The local WSL build from `178fa1ed3d15099ae79eb537a7831ac62679b692` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48054349601) passed. The app ZIP at `build/v024-local/package` has SHA-256 `4762189aedaaf8e2640d0426300da1b2db91edcde51bb1b2951b4ca3ec7a0f33`.

The agent transferred the verified package over BFpilot. Console readback matched all 32 file hashes, and modes were verified for the files and nine directories.

## PS5 result

The agent retrieved the log and RESULTS image for `PPSA99292-1796731360-0` directly via BFpilot. The log SHA-256 is `3c2c60a3197f2780dd2e1e63443ffa80d939fdd25ebb60ce86664ee1f4100779`.

| Scene and build | Observed / submitted | Coverage | Internal observation gaps |
|---|---:|---:|---:|
| DUSK v0.23 | 3950 / 3973 | 99.42% | 17 |
| DUSK v0.24 | 3144 / 3148 | 99.87% | 0 |
| NIGHT v0.24 | 2295 / 2301 | 99.74% | 0 |

Across all six v0.24 segments, 27,541 queries had zero errors. All 10 unobserved IDs were at segment ends. VideoOut observed 59.386–59.457 flips/s with LSFG and 29.969–30.099 with originals only, with zero generated observations in originals-only segments. Mean GPU time was approximately 1.046 ms with LSFG, compared with about 1.047 ms in v0.23 DUSK. The RESULTS image shows the new HUD on NIGHT. The DUSK comparison comes from separate sessions and HDMI remains unmeasured.
