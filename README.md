# PS5 Universal Frame Generation (PS5-UFG)

Experimental research project aiming to enable automatic, game-independent frame interpolation on PlayStation 5 homebrew environments.

## Status: planning / host-side prototype

Target environment reported by the project owner: PS5 Slim, firmware 13.60, Relapse. **Hardware and jailbreak compatibility have not been independently validated.** No PS5 payload, installer or working console frame capture is included yet. No commercial games are certified compatible.

## Goals

- Automatic game detection and compatibility checks.
- Common frame capture and presentation backend, if feasible.
- Optical-flow-based interpolation without requiring game motion vectors.
- Start with 2x interpolation and measured 30-to-60 FPS output.
- Fail closed on unknown configurations; cleanly disable on errors.

Generated frames do not increase game simulation or input sampling rates.

## Host-side profile check

Requires Python 3. Run from the repository root:

```sh
python tools/check_profile.py --model slim --firmware 13.60 --environment relapse
```

This only checks the local profile registry. The expected initial result is `UNVERIFIED` and exit code 2; it never connects to or modifies a console.

## Roadmap

See [architecture and milestones](docs/ARCHITECTURE.md).

## References

- https://github.com/Swordpdf/ps5-mvfg/releases/tag/v0.9
- https://github.com/Swordpdf/ps5-framegen

References are for research; no third-party source or proprietary binaries are bundled. Verify upstream licenses before reuse. A distribution license for this project has not yet been selected.

Not affiliated with Sony Interactive Entertainment or the referenced projects.
