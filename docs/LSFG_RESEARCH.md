# LSFG-first feasibility notes

Primary game candidate: God of War Ragnarök PPSA08330 v6.006.00 (owner reported; build fingerprint unverified); secondary candidate: Cyberpunk 2077 PPSA04029 v02.120. Target: PS5 Slim 13.60 Relapse (owner reported). Display supports up to 4K120; start with 60 Hz SDR. No game patches, memory reservation modifications, graphics overrides or FPS unlocks.

## Findings from upstream documentation

- [ps5-mvfg v0.9 technical notes](https://github.com/Swordpdf/ps5-mvfg/blob/v0.9/docs/technical.md) distinguish game-specific display integration from reusable Vulkan, LSFG and pacing components. The project requires additional memory and documents a GPU memory reservation reduction on base PS5. We cannot assume its full payload is compatible with our no-patch constraint.
- [LPZ-Framegen](https://github.com/Lilpez/LPZ-Framegen) documents development on base PS5 13.60, but also changes internal resolution and other game settings. Not a drop-in backend for our scope.
- [ps5-framegen](https://github.com/Swordpdf/ps5-framegen) provides a renderer-integrated, image-only optical-flow alternative and a host test approach. This demonstrates homebrew integration, not universal commercial game access.
- [ps5-mvfg build notes](https://github.com/Swordpdf/ps5-mvfg/blob/v0.9/BUILD.md) describe the GPL-3.0-or-later driver and a separate user-provided Lossless.dll. Verify licensing before any reuse. No upstream code or proprietary assets are copied in this milestone.

## Frame sources in ports, recompilations and emulators

| Project | Where the original frame comes from | What transfers to UFG |
| --- | --- | --- |
| ProsperoEden on PS5 | The emulator renders the guest game through its own Vulkan backend and uses Eden's LSFG presentation path. | The closest PS5 reference for presentation and frame pacing with a game renderer that already supplies its images. [PS5 integration](https://github.com/mihawk-99/PS5_ProsperoEden/commit/f107023aacd415df14980ae4c18319291e5b89a0) |
| Peanuts Native on Android | Its graphics runtime hands the game's already-rendered texture, crop and completion value directly to the presentation thread. | An example of a producer handing an image to LSFG with explicit synchronization. [Presentation call](https://github.com/igawa6/peanuts-native/blob/663e598b3c9381410eae6ba66be1afe7dbf587ce/dm/gfx/vk_android/vka_present.c#L1168-L1181) · [LSFG input contract](https://github.com/igawa6/peanuts-native/blob/663e598b3c9381410eae6ba66be1afe7dbf587ce/dm/gfx/vk_android/vka_framegen.c#L1-L7) |
| DroidDeck on Android | The app owns the compositor and interpolates Gamescope's final output. | An example of applying LSFG at a display stage shared by several games whose output is supplied to that compositor. [DroidDeck release notes](https://github.com/Droid-Deck/DroidDeck/blob/89d10cd9f5d2af983199858bffdc14e4b8914ff3/docs/releases/0.1.0.md#frame-generation) |
| AnyPS5 on PC | The ported executable presents through AnyPS5's host runtime. Its F12 screenshot reads from the game's display buffer at its own resolution. | A reference for identifying the game's final image and separating it from viewer scaling. The documented evidence is a PC screenshot. [AnyPS5 usage](https://github.com/boykopovar/AnyPS5/blob/main/docs/user/USAGE.md) |

UFG already packages a pinned PS5 LSFG backend and has measured the image-to-image handoff and presentation with its own image source on PS5. The missing integration for Ragnarök is an authorized producer that supplies successive completed images to UFG on the same retail console while the unmodified game keeps focus. Renderer pacing and synchronization patterns become directly applicable once that interface is established. [Existing hardware result](tests/PS5_OWNED_CAPTURE_030.md#completed-ps5-run) · [Ragnarök test](tests/GOD_OF_WAR_RAGNAROK.md#two-day-decision-plan)

## Host frame probe v0.1

```sh
python tools/frame_probe.py --synthetic
python -m unittest discover -s tests -v
```

For external measurements, pass --trace PATH with a JSON array of strictly increasing real-frame timestamps in milliseconds. Use --width and --height for actual capture dimensions. The tool calculates cadence, p95, refresh compatibility, and illustrative RGBA8 storage for three images. It does not measure free PS5 memory or GPU execution time.

Synthetic ideal 4K 30-to-60 timing: 33.333 ms cadence; three tightly packed RGBA8 images use 99,532,800 bytes (94.92 MiB), excluding driver, optical flow and swapchain resources. This is not a hardware measurement. Six unit tests passed on a host Python runtime.

Thresholds are provisional: 3% rate deviation, 10% p95 tolerance, and near-integer fixed refresh ratio. They are diagnostic heuristics, not an activation guarantee. VRR and nonuniform display cadence are out of scope.

## Next milestone

Validate an authorized homebrew Vulkan capture/presentation test with independently owned image resources; measure actual allocation and GPU timing. Then evaluate legitimate user-owned LSFG assets in that environment. Investigate game-independent access separately. If the hardware cannot expose frames or allocate resources within the no-patch constraint, keep native output and report unsupported.

A standalone toolchain smoke-test ELF has been cross-compiled; no console capture, LSFG payload or automatic activation exists at this stage.
