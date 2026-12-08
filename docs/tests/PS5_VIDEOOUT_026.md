# Test 026 — VideoOut trace

PS5-UFG VideoOut Trace v0.21 is the separate title PPSA99289. Use the same CROSS, SQUARE and CIRCLE controls as v0.20. The agent retrieves the log and images from BFpilot. Feedback or a phone recording is optional.

The linked diagnostic observes the pinned driver's successful flip arguments and queries the latest shown argument on the title's own VideoOut handle. The correspondence starts at ordinal 1 and includes READY and RESULTS submissions even though those are outside measured segments. A native submission failure or unexpected sequence disables the correspondence. Each segment reports distinct original and generated observations and the difference from successful queue submissions. That difference includes samples missed between queries and frames still pending at the segment boundary. HDMI and display FPS remain N/A.

Compare an originals-only segment, LSFG x2 and another originals-only segment. Confirm that originals-only segments have zero generated observations, that generated observations appear with LSFG, and that observations plus unobserved frames equal successful submissions. Hardware verification is pending.

The WSL build from `c2937ad0869c1645a31f09ac8ec7243b04a549cc` passed native linking and packaging. Disassembly confirmed the driver call sites reach both diagnostic wrappers. All 34 Python tests, six C tests and five host Vulkan fixtures passed. [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48050116746) passed.

The app ZIP remains in `build/v021-local/package` and has SHA-256 `979e1d664015b90a3e6ece396520507eca07a797fe2f52e81e389f54019d61b6`. The agent transferred it through BFpilot and verified 32 remote file hashes and modes, and nine directory modes. Registration and launch are manual.

The agent recovered the console log and two RESULTS images. Across five completed DUSK segments, VideoOut reported 7,232 distinct flips from 7,269 submissions. It observed 2,652 LSFG flips in the active segments and zero generated flips in both originals-only segments. The remaining 37 submissions were unobserved by the sampler. TV/HDMI output remained unmeasured.
