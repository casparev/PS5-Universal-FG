# Test 032 — PC clip in the live test

v0.27 PPSA99295 keeps the independent VideoOut sampler and the existing DUSK and NIGHT controls. TRIANGLE cycles DUSK, NIGHT and CLIP PC. The last scene uses a clip prerendered on the PC and transferred separately via BFpilot. The title validates its header and length, logs the SHA-256 and loads it before LIVE. The 320×180 clip has 32 phases, including reference frames between adjacent originals. Both modes use the same clip and expand it to the 1440p title size with nearest-neighbor sampling. SQUARE switches between originals-only and LSFG. The test continues until CIRCLE or manual close.

Enter LIVE, press TRIANGLE twice from DUSK, then compare LSFG on and off in CLIP PC. Verify that clip capture ranges map to LSFG submission IDs, compare the motion oracle against repeats, and report cadence and gaps from VideoOut. The clip is preloaded. This test measures continuous use of externally produced frames inside the owned title. The network transport is outside LIVE timing and GPU sharing with another PS5 title remains open.

The local WSL build from `fca11d2c9ca99193b1400b49628154df0ff81431` passed native linking and packaging. Python, C and CPU Vulkan fixtures passed. The app ZIP at `build/v027-local/package` has SHA-256 `367dee8c54e8ff18a3fd8e83fefddbdc22d7216c625196ae8fe6d84327d05917`.

The PC checked all 32 movement phases and the wrap back to phase zero. BFpilot readback matched the startup file SHA-256 `6aa4eb9eb87f32a84db58621e811c23159d453f531dc8857287d616cc400bca5` and the clip SHA-256 `fd5c4f9eaab21e35ca7557ad4f44ad00572e48d2ea3964f5aaa38ca23b4b0890`.

The agent transferred the app after both assets and verified 32 remote file hashes and modes, plus nine directory modes. Local checks are complete. The [independent GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48100419386) and the first hardware test are tracked separately.

## Registration diagnosis

The owner reported that v0.27 did not install. The agent reread all 32 title files and found matching SHA-256 values, metadata and file modes. The nine source directories currently show 0777, as does the working v0.26 source root. The v0.27 binary has the same dynamic imports as v0.26. ShadowMountPlus returned 404 for PPSA99295 in its title-info API and returned an installed record for PPSA99294. Neither the title evidence directory nor the available manager logs showed a v0.27 launch or registration attempt. The latest mount errors in the checked log referred to PPSA99294.

The verified v0.27 source remains at `/data/homebrew/PPSA99295`. The outstanding step is manual registration of this exact source through ShadowMountPlus, followed by checking its title record and logs.
