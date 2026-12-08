# Test 033 — Live transfer of PC clip frames

v0.28 PPSA99296 opens an authenticated TCP receiver only while the title uses CLIP PC. The PC sender transmits at most one unacknowledged numbered RGBA frame at a time. The receiver checks the token, sequence, phase and pixel bytes against the trusted preloaded fixture, and verifies that the accepted frame can satisfy an actual input request. DUSK and NIGHT use local inputs.

The sender targets 30 frames/s. The receiver makes bounded nonblocking reads in each input step, keeping a single cached version of each clip phase. When no matching phase has arrived, the title uses the existing preloaded image. Each closed CLIP PC segment logs received and rejected packets, fresh first uses, cached uses and fallback inputs. With LSFG active those input counters refer to its newly acquired source image for each pair. With originals only they refer to the displayed original input. Frame submissions and VideoOut cadence remain separate.

For the first test use TRIANGLE twice from DUSK in LIVE. The agent runs the sender from the PC while CLIP PC is active. Validate acknowledgements, fresh input use, fallbacks and VideoOut, then repeat with SQUARE. This is a cooperative transfer control for a known fixture. Arbitrary frame ingestion, remote game capture and independent PS5 presentation remain open.

The local WSL build from `28479c8675c26af47e539280882ef47eb34feaf0` passed native linking and packaging. Python, C, CPU Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48107668881) passed. The first SDK compile identified a missing socket-address include, which this revision corrects. A host socket test used the actual C++ receiver and the PC sender. It received eight confirmations, rejected three invalid inputs (token, phase and pixel data), and counted fresh, cached and fallback inputs separately.

The app ZIP at `build/v028-local/package` has SHA-256 `49123f773d67479ae5eeb0421d36dcd3ade4e6a0c70953cc3cf3d14cefb67900`. The two source images and session key were transferred separately via BFpilot and read back.

The agent verified all 32 app-file hashes and modes and the modes of nine directories after transfer. Console transport and input use are pending the owner's manual launch and entry into CLIP PC.

ShadowMountPlus returned HTTP 200 and `installed=true` for PPSA99296 version 01.000.028. The PC sender was armed with a bounded 300-second wait and local receipt logging. Console frame acknowledgements are pending.
