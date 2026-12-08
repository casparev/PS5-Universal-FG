# Test 032 — PC clip in the live test

v0.27 PPSA99295 keeps the independent VideoOut sampler and the existing DUSK and NIGHT controls. TRIANGLE cycles DUSK, NIGHT and CLIP PC. The last scene uses a clip prerendered on the PC and transferred separately via BFpilot. The title validates its header and length, logs the SHA-256 and loads it before LIVE. The 320×180 clip has 32 phases, including reference frames between adjacent originals. Both modes use the same clip and expand it to the 1440p title size with nearest-neighbor sampling. SQUARE switches between originals-only and LSFG. The test continues until CIRCLE or manual close.

Enter LIVE, press TRIANGLE twice from DUSK, then compare LSFG on and off in CLIP PC. Verify that clip capture ranges map to LSFG submission IDs, compare the motion oracle against repeats, and report cadence and gaps from VideoOut. The clip is preloaded. This test measures continuous use of externally produced frames inside the owned title. The network transport is outside LIVE timing and GPU sharing with another PS5 title remains open.

The local WSL build from `fca11d2c9ca99193b1400b49628154df0ff81431` passed native linking and packaging. Python, C and CPU Vulkan fixtures passed. The app ZIP at `build/v027-local/package` has SHA-256 `367dee8c54e8ff18a3fd8e83fefddbdc22d7216c625196ae8fe6d84327d05917`.

The PC checked all 32 movement phases and the wrap back to phase zero. BFpilot readback matched the startup file SHA-256 `6aa4eb9eb87f32a84db58621e811c23159d453f531dc8857287d616cc400bca5` and the clip SHA-256 `fd5c4f9eaab21e35ca7557ad4f44ad00572e48d2ea3964f5aaa38ca23b4b0890`.

The agent transferred the app after both assets and verified 32 remote file hashes and modes, plus nine directory modes. Local checks and [independent GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48100419386) passed. The first hardware test is pending.

## Registration diagnosis

The owner reported that v0.27 did not install. The agent reread all 32 title files and found matching SHA-256 values, metadata and file modes. The nine source directories currently show 0777, as does the working v0.26 source root. The v0.27 binary has the same dynamic imports as v0.26. ShadowMountPlus returned 404 for PPSA99295 in its title-info API and returned an installed record for PPSA99294. Neither the title evidence directory nor the available manager logs showed a v0.27 launch or registration attempt. The latest mount errors in the checked log referred to PPSA99294.

The owner added `/data/homebrew/PPSA99295` to the manual source list. ShadowMountPlus 1.7beta12 logged the successful addition, and its installation browser identified the folder as installable, including the correct title ID, version and icon. The title-info endpoint still returned 404 and the checked logs showed no registration attempt after the addition. The storage-job endpoint was idle. A fresh readback matched the SHA-256 of all 32 title files and both external assets.

The manager repeatedly logged `Device busy` while preparing the previous title, PPSA99294, which still appeared mounted after its runtime preparation timed out. The stall is consistent with a pending scan blocked by a prepared runtime. The empty custom scan-path list uses defaults. No package defect was found, so both versions and the manual source entry were preserved. After a normal console restart and manager availability, recheck title registration by API and inspect the new log. [ShadowMountPlus API behavior](https://github.com/drakmor/ShadowMountPlus/blob/1.7/docs/api.md#responses) · [Similar upstream mount stall](https://github.com/drakmor/ShadowMountPlus/issues/194)

## Recovery

After the owner restarted the PS5, ShadowMountPlus returned HTTP 200 and `installed=true` for PPSA99295 version 01.000.027. The app launched from the same verified files. The agent recovered the READY image and log `PPSA99295-1796746885-0.log` (snapshot SHA-256 `aaa4a7a60a4d9181b160359a857015d440d13b57c4ae3617ce809f3838df58a6`). Both source hashes matched. The first completed DUSK segments yielded 59.342 observed flips/s with LSFG and 29.982 with originals only, with no internal observation gaps. CLIP PC playback verification is pending in this snapshot.

## Completed CLIP PC comparison

The agent recovered the finished DUSK log (SHA-256 `630281db8d5ce04917ebc176eb1146f44b418604c9e9e4f310b0df6e37129cc0`) and a second 19-segment run, `PPSA99295-1796747213-0.log` (SHA-256 `d80e6a7338b1096fd8a6adc9205a97aa6d63b7ce9a83374b762db307f554ecb2`).

CLIP PC ran for nine segments. Its two longest LSFG segments measured 59.940 and 59.958 observed flips/s, and its two longest originals-only segments measured 30.092 and 30.147. VideoOut observed 1,804 of 1,822 clip submissions, including 628 generated frames. All 18 unobserved IDs were at the ends of segments. All 9,603 status queries succeeded. The 637 LSFG captures matched generated submission IDs, and all nine sampled LSFG outputs beat the repeat baseline. The dedicated image copy averaged about 0.053 ms.

This verifies the continuous preloaded PC clip path with the existing scene switch and FG toggle. The saved final RESULTS image is NIGHT. The clip result comes from the console log.
