# Test 004 — independent native graphics baseline

Owner setup: PS5 Slim, firmware 13.60, Relapse. Tests 002/003 returned zero direct-memory capacity in the ELF loader process. Native notifications and TCP logs worked. No game patches, memory reservation changes, graphics overrides or automatic activation.

## Upstream evidence

- https://github.com/cobanov/PS5LM/blob/main/docs/CONSOLE.md explains zero direct memory in elfldr's process budget and reports GPU operation from a native title. This is a plausible explanation of our result, not proof of Relapse's exact implementation.
- https://github.com/mihawk-99/PS5_VulkanTemplate/blob/91179df760df1e6c6f2d4d172bc435319d79ff3c/ps5/README.md documents native RADV, compute shaders and own-image presentation. The README announces release v1.000.000; GitHub's release API returned an empty list and the tag release endpoint returned 404 during this check. Do not invent a download.
- Alternative baseline: BlackBearRevived/ps5-fsr4 v01.000.012, native title PPSA99011, release ZIP metadata verified via GitHub API and corroborated by the store listing. This is a separate graphics showcase, not a frame generation backend, and does not change commercial-game settings.

## Manual test only

Download the original ZIP from https://github.com/BlackBearRevived/ps5-fsr4/releases/tag/v01.000.012 . File: ps5-fsr4-showcase-01.000.012-PPSA99011.zip. SHA-256: 3441ac0e0214c4e9c2c3019054695c8d6023c70fb69fd9577624d12bcd259386. Verify locally before extracting. Use only a homebrew installation mechanism already available and trusted on the console, following the author's README. If not available, stop; no new payload or privilege changes required by this test plan. Close commercial games. Start the native showcase from the home screen and choose native rendering if available, observe the scene and any performance display, then exit normally. Record whether it launches, draws, responds to input and closes; note any errors and displayed resolution/FPS without treating them as independently measured. No need to enable FSR4 or reduce resolution. No forced close or automated installation.

PASS requires native app launches, renders and exits normally on the owner's hardware. It does not prove Vulkan RADV specifically (showcase has its own driver), direct-memory capacity, LSFG, commercial game capture, or frame generation. The app is experimental, third-party and not hardware-tested by this project. The upstream binary has not been downloaded or scanned by us. No redistribution of the binary or proprietary material. Next gate: build our own native test with a bounded owned-image workload, explicit synchronization and measured timing, using a pinned open-source graphics stack with licence review.

## Owner-provided photo, 2026-12-07

The installed showcase is visibly rendering its city scene and settings overlay on the owner's reported PS5 Slim 13.60 with ShadowMountPlus. Visible settings: version 01.000.012; Custom; output 2560x1440; Native AA 1x; Compare FSR 4; Lens Off; RCAS Off; dynamic resolution Off; Cinematic camera; animation Running; full on-screen display. HUD reports FSR 4 4.84 ms, scene 2.21 ms, 60 fps. These are displayed instantaneous values, not independently measured averages or frame-generation metrics. Native AA is FSR4 at unity scale, not a bypass of FSR4.

Verdict: native rendering/presentation baseline confirmed by photo. Controller responsiveness, normal exit, sustained benchmark and 4K rendering not yet confirmed. No claim of RADV initialization, available direct-memory budget, LSFG support or access to commercial-game frames. Next: benchmark the same settings, confirm clean exit; optionally repeat at 3840x2160 in the demo only. No commercial-game changes.
