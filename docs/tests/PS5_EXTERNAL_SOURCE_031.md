# Test 031 — External startup image

v0.26 PPSA99294 uses a fixture generated on the PC and transferred separately by BFpilot. The title reads only its versioned source file at startup. It checks size and format, computes its SHA-256, copies an image derived from it into the LSFG input, reads the copy back and checks all pixels. Four LSFG startup outputs must beat their repeat baselines. READY shows the last startup output and saves an app-buffer image. Startup and file transfer are outside the continuous timing window.

The PC compares the source SHA-256 with the title log and checks the READY image. The continuous DUSK/NIGHT run still tests the owned local scene. This control uses a file and a GPU copy, with BFpilot as the separate transport process.

The pinned PS5 Mesa winsys disables external file descriptors. The Vulkan external host memory extension is an import path. The current VideoOut WSI exposes one opaque plane. These interfaces leave zero-copy sharing between two PS5 titles and simultaneous independent presentation unresolved.

The local WSL build from `19d8fb7c9283bfd633b4e0edcc3fec3e207bf9fe` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48098662250) passed. The app ZIP at `build/v026-local/package` has SHA-256 `c84600f0c190e2321e0fe7a4d5fdb236cd4f108ac3ecc1050e59b526b6b07684`. The external source at `build/v026-local/source` has SHA-256 `6aa4eb9eb87f32a84db58621e811c23159d453f531dc8857287d616cc400bca5`. The agent checked its header, exact size, and 64 reference pixels covering the startup translations. BFpilot readback matched the uploaded source.

The agent transferred the app after the source and verified all 32 remote file hashes and modes, plus nine directory modes.

## PS5 result

The agent retrieved two launch logs and their READY BMPs via BFpilot. Both launches logged `EXTERNAL_SOURCE capture=EXACT lsfg_outputs=4` with the same SHA-256 as the PC source, and `EXTERNAL_READY_FRAME OK`. Both app-buffer READY images had SHA-256 `a9c2a4b2e67ea1591c4dc3e1bd44b9f343eba31e0e5d20fc69de2fd8d87f2f0e`. The owner also supplied a photograph showing the generated test pattern on READY.

- `PPSA99294-1796745338-0.log` SHA-256 `63bc9780e036fd62ce0ced89533bcb3f902e3369104117950222fc1549546c51`.
- `PPSA99294-1796745382-0.log` SHA-256 `05081ff9acd775faf9fbac7e5e3a8b6fce138e8ed00f2f1456a4d1c47e377126`.

The first launch also ran the local DUSK scene. VideoOut sampled 1,714 of 1,721 submitted frames with zero internal gaps and no query errors. The longest LSFG segment sustained 59.368 observed flips/s and originals-only measured 30.037. These cadence measurements are for the local live scene. The external fixture was used during startup.
