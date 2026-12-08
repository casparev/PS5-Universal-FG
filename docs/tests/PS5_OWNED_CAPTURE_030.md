# Test 030 — Capture from a title-owned image

v0.25 PPSA99293 keeps the v0.24 controller and VideoOut behavior. The scene renderer still produces its pixels on the CPU. The fixture uploads them to a dedicated GPU image. The capture step copies that image to the LSFG input, which is a separate Vulkan image. A startup check copies the input back before running LSFG and compares every pixel against the known pattern. This validates the owned image handoff. The originals-only display path remains the v0.24 control.

Run OFF → ON → OFF in one 1440p scene. Each LSFG segment logs the range of measured captures and the corresponding generated submission IDs in order, at a step of two. Warmup captures are excluded. Compare the ranges with VideoOut and compare copy GPU time, LSFG GPU time and submission cadence with the v0.24 baseline. The capture timer brackets the image-to-image copy and excludes the initial scene upload. The launch requires the existing private LSFG input for the capture backend.

The local WSL build from `0871e397044ee96ae446421ec0a5c4a180a37c30` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48056371374) passed. The app ZIP at `build/v025-local/package` has SHA-256 `4ae4593ca3344d61e1ac970d6ff40406aaca6b7078fd87506d9d9648b31fc5ec`. The new pixel oracle runs in the title at startup. The general host fixtures do not exercise that PS5 capture path.

The agent transferred the package over BFpilot and verified 32 remote file hashes and modes, plus nine directory modes. Hardware capture verification is pending.
