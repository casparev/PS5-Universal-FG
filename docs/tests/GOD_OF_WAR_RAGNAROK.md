# God of War Ragnarök — primary commercial-game LSFG candidate

Status: planned, unverified. Target PS5 Slim 13.60 Relapse (owner reported). Replaces Cyberpunk 2077 as first commercial-game candidate; controlled homebrew validation remains a prerequisite.

## Configuration
- Native PS5 edition; installed title ID PPSA08330 and application version 6.006.00 as reported by owner. Build fingerprint and runtime compatibility remain unverified.
- Favor Quality (official 2160p / 30 FPS target on base PS5).
- HFR, VRR and HDR off for initial 60 Hz SDR test. Display capability reported: up to 4K120.
- LSFG 2x, target 30 real plus 30 generated frames per second, with no game patches, memory reservation modifications or forced changes to internal resolution.
- Only consider HFR 40 FPS or 120 Hz output after the initial test passes. X4 is experimental and backend capability unverified.

## Validation gates
1. Confirm toolchain smoke-test runtime on target hardware independently of the game.
2. Validate capture, synchronization, presentation and resource budget in a controlled homebrew renderer; no access to the commercial game until a suitable authorized integration path is established.
3. Evaluate legitimately obtained LSFG assets in the test renderer. Do not bundle proprietary assets.
4. Confirm the reported title ID and exact game version at runtime, record baseline frame pacing, GPU cost, latency and artifacts. Keep automatic activation disabled.
5. Reject configurations that require game patches or exceed available resources.

## Proposed game test scenes
- Static menu and HUD, subtitles and inventory.
- Slow and rapid camera movement, foliage and fine geometry.
- Combat, particles, occlusion and character silhouette.
- Transitions, pause/resume and game exit.
- Compare stock Quality output and experimental FG output; count unique presented frames, not just HDMI refresh rate.

## Sources
- https://www.playstation.com/en-us/games/god-of-war-ragnarok/
- https://www.pushsquare.com/news/2022/11/official-god-of-war-ragnarok-ps5-ps4-graphics-modes-revealed
