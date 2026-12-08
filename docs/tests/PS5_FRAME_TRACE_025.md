# Test 025 — Frame trace on PS5

PS5-UFG Frame Trace uses PPSA99288 and version 01.000.020. It keeps the 1440p DUSK/NIGHT demo, existing LSFG paths and live controller behavior from v0.19.

The final output HUD shows a launch-local frame number and the type `ORIGINAL`, `LSFG` or `SYNTHETIC`. The ID advances after each successful live `vkQueuePresentKHR` call. It stays sequential across SQUARE toggles, TRIANGLE cuts and CROSS restarts, then starts over on a new app launch. READY and RESULTS carry no measured frame ID. The GPU blit path copies the HUD rectangle after blitting the generated image.

The app's log in `/data/ufg-lsfg/PPSA99288-*.log` records the successful submission range at each segment stop. The range is inclusive. `frame_order=O` means every ID is original. `O_L` and `O_S` mean original then LSFG or synthetic, alternating from the first ID. Timed samples include the latest submitted ID so partial logs remain interpretable. These are queue submissions. Scanout FPS remains N/A in the app.

## Procedure for the owner

1. Once the coding agent confirms the transfer and readback verification, scan and open the new title manually in ShadowMountPlus.
2. Press CROSS, then SQUARE to begin an originals-only segment if LSFG started active. Press SQUARE for LSFG, then SQUARE for the second originals-only segment. Let the moving scene run for several passes per segment. Press CIRCLE to save RESULTS and close manually using the PS menu. The coding agent retrieves the log and images directly via BFpilot.
3. Optional corroboration includes PerfBar feedback or a separate recording that resolves frame IDs at the display. Align any such recording to the app log by the top-right IDs. The proof of app behavior uses the automatically collected files.

This test uses the owned homebrew. Commercial-game capture and independent presentation remain unresolved.

## Build evidence

- Packaged locally in WSL from clean source revision `ad4ddcb180b212a6ed45c276f4252962812acec0`. The pinned RADV archive matched SHA-256 `cd97516336f811d09a5f683edcf18bc04a9ab2c572302c7db0195ae9669d1807`. Native object compilation, verified link, staging and both package checks passed.
- All 32 Python tests, five C tests and five CPU Vulkan shader fixtures passed. [GitHub diagnostics for the packaged source](https://github.com/casparev/PS5-Universal-FG/actions/runs/48044863008) also passed. Hardware execution and observed frame order are pending.
- The private output is in `build/v020-local/package`. App ZIP SHA-256 is `62ebbdd8802ce85afe2aa25b8787ffc6bc40d6838e3a5540681e717a99682d1d`. Installer SHA-256 is `3f8a5c48f1614296cbabb5e72fa8b3c51487256d1f90e72d344f310a7cf7b3b5`. The separate corresponding-source archive SHA-256 is `d7be58e263a2894f6fa3d08163f6f6a2adb16d73b248eff7a0b22c9351d2ebf9`. The Windows copy passed hash and installer binding checks.
- The coding agent transferred the verified package from the PC to the previously absent `/data/homebrew/PPSA99288` using BFpilot. Console readback matched SHA-256 for all 33 files. File modes and nine directory modes were verified, with registration metadata uploaded last.

## Console evidence

The agent ran the PC collector against BFpilot and recovered the full log and all four RESULTS BMPs in `build/v020-local/evidence`. A second poll found no changed files. Log `PPSA99288-1796728219-0.log` has SHA-256 `f94748e710a8d6bdb2ff65c8c1daec05639be17491774ba7ce439e8b567c0058`. All 18 completed segments had contiguous submission ID ranges, 1–14,792, consistent with the number and types of frames submitted. The longest LSFG segment used GPU BLIT and measured 59.381 submissions/s over 152.068 s. All 47 sampled outputs beat the repeat baseline in that segment. The longest originals-only segment measured 29.995 submissions/s over 34.439 s.

The Windows device inventory showed no HDMI capture input and the documented PrefBar Web Control Center was unreachable during the check. The screenshots and log come directly from the homebrew. TV/HDMI output is unmeasured.
