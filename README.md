# PS5 Universal Frame Generation (PS5-UFG)

Experimental research project aiming to enable automatic, game-independent frame interpolation on PlayStation 5 homebrew environments.

## Current research status

LSFG X2 and title-owned VideoOut observations have been verified in the standalone UFG homebrew on the owner's PS5 Slim 13.60. The current research tests whether UFG can acquire frames from an independent producer and present its own sequence while that producer continues running. The owner observed that PBS includes PrefBar in its H.264 stream and that native recording omitted it while it remained visible on the TV. Stream8 readiness, access to local image resources and independent presentation remain unresolved. No commercial-game frame generation is validated. [Current handoff](docs/CODEX_HANDOFF.md) · [Capture comparison](docs/tests/PS5_CAPTURE_PATH_COMPARISON_036C.md)

## Goals

- Automatic game detection and compatibility checks.
- Common frame capture and presentation backend, if feasible.
- Optical-flow-based interpolation without requiring game motion vectors.
- Start with 2x interpolation and measured 30-to-60 FPS output.
- Fail closed on unknown configurations; cleanly disable on errors.

Generated frames do not increase game simulation or input sampling rates.

## Scope: frame generation only

No FPS unlocks, game patches, dynamic resolution overrides, graphics quality changes, or modified game executables. Preserve the game's native rendering settings and simulation rate. Frame capture and presentation integration must be validated separately; game-specific compatibility metadata is allowed, but must not contain gameplay patches.

LSFG is the first planned generator. MihawkGen and image-only optical-flow interpolation are later optional backends. Begin with 2x at stock 30 FPS on a 60 Hz display, subject to GPU headroom and measured latency.

Lossless Scaling is proprietary: require a legitimately obtained user copy and verify applicable terms before integration or distribution. Do not bundle its DLL, extracted shaders, or private packs.

## First game candidate

[God of War Ragnarök](docs/tests/GOD_OF_WAR_RAGNAROK.md) is the primary commercial-game LSFG target (Favor Quality, 2160p/30 FPS target). [Cyberpunk 2077](docs/tests/CYBERPUNK2077.md) is retained as a secondary candidate. Both are unverified and automatic activation remains disabled.

## Host-side profile check

Requires Python 3. Run from the repository root:

```sh
python tools/check_profile.py --model slim --firmware 13.60 --environment relapse
```

This only checks the local profile registry. The expected initial result is `UNVERIFIED` and exit code 2; it never connects to or modifies a console.

## Roadmap

See [architecture and milestones](docs/ARCHITECTURE.md) and [LSFG feasibility notes](docs/LSFG_RESEARCH.md).

The first offline frame-timing probe is available: `python tools/frame_probe.py --synthetic`. It analyzes timing and illustrative image storage, not real PS5 capture. Run its six host-side tests with `python -m unittest discover -s tests -v`.

## Native diagnostic v0.3

The portable C11 probe core and host tests are now available. See [native probe instructions and limitations](docs/NATIVE_PROBE.md). The standalone Vulkan experiment passed on Linux llvmpipe; the separate PS5 SDK smoke-test cross-compile also passed in [GitHub Actions run 47780268600](https://github.com/casparev/PS5-Universal-FG/actions/runs/47780268600). The resulting ELF is not an LSFG implementation or a hardware-tested payload.

## References

- https://github.com/Swordpdf/ps5-mvfg/releases/tag/v0.9
- https://github.com/Swordpdf/ps5-framegen
- https://github.com/Lilpez/LPZ-Framegen
- https://github.com/gangouskhan/gk-lzp-lsfg
- https://lsfg-vk.dev/
- https://github.com/mihawk-99/PS5_MihawkGen

References are for research; no third-party source or proprietary binaries are bundled. Verify upstream licenses before reuse. A distribution license for this project has not yet been selected.

Not affiliated with Sony Interactive Entertainment or the referenced projects.
