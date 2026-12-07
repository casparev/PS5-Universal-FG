# Cyberpunk 2077 — first LSFG target

Status: planned; no PS5 hardware tests performed. Target: PS5 Slim, firmware 13.60, Relapse (owner-reported).

## Baseline
- Native PS5 edition; record the exact installed title ID, application version and edition. The Italian PlayStation Store lists PPSA04029, but the installed ID must be confirmed.
- Select Ray Tracing mode in the game. Keep native graphics settings and frame cap.
- Start at 60 Hz SDR, without VRR, and target 2x interpolation from stock 30 FPS.
- Record baseline frame timing, actual render FPS, and output refresh separately.

## Prerequisites and validation gates
1. Establish an authorized homebrew frame capture and presentation path; validate with a controlled test app before trying the game.
2. Evaluate LSFG compatibility using a legitimate user-supplied Lossless Scaling 3.2.2.0 DLL. The supplied DLL's local version metadata matches 3.2.2.0; this is not proof of authenticity or runtime compatibility. Do not commit the binary or derived proprietary assets.
3. Prove capture and synchronization without changing game graphics, executable or timing settings.
4. Evaluate GPU headroom and 2x interpolation under sustained load; retain native output if the backend cannot keep up.
5. Keep automatic activation disabled until title/build, stability, latency and resource lifetime have been verified on hardware.

## Test scenes
- Static menu and HUD (ghosting and text stability).
- Slow and rapid camera pans in Night City (motion artifacts).
- Driving and combat (latency, occlusions, pacing).
- Crowded streets (GPU headroom and frame drops).
- Pause/resume, loading screens and game exit (clean teardown).

Report real FPS, generated FPS, output FPS, frame-time percentiles, latency method, artifacts, and errors separately. A 60 Hz signal alone is not evidence of 60 distinct frames.

## References
- https://www.cyberpunk.net/en/news/41435/patch-1-5-next-generation-update-list-of-changes
- https://store.playstation.com/it-it/product/EP4497-PPSA04029_00-0000000000000N22
- https://github.com/Swordpdf/ps5-mvfg/releases/tag/v0.9

No FPS unlocks, game patches, or forced render resolution changes.
