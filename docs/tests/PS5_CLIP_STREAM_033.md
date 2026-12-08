# Test 033 — Live transfer of PC clip frames

v0.28 PPSA99296 opens an authenticated TCP receiver only while the title uses CLIP PC. The PC sender transmits at most one unacknowledged numbered RGBA frame at a time. The receiver checks the token, sequence, phase and pixel bytes against the trusted preloaded fixture, and verifies that the accepted frame can satisfy an actual input request. DUSK and NIGHT use local inputs.

The sender targets 30 frames/s. The receiver makes bounded nonblocking reads in each input step, keeping a single cached version of each clip phase. When no matching phase has arrived, the title uses the existing preloaded image. Each closed CLIP PC segment logs received and rejected packets, fresh first uses, cached uses and fallback inputs. With LSFG active those input counters refer to its newly acquired source image for each pair. With originals only they refer to the displayed original input. Frame submissions and VideoOut cadence remain separate.

For the first test use TRIANGLE twice from DUSK in LIVE. The agent runs the sender from the PC while CLIP PC is active. Validate acknowledgements, fresh input use, fallbacks and VideoOut, then repeat with SQUARE. This is a cooperative transfer control for a known fixture. Arbitrary frame ingestion, remote game capture and independent PS5 presentation remain open.

The local WSL build from `28479c8675c26af47e539280882ef47eb34feaf0` passed native linking and packaging. Python, C, CPU Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48107668881) passed. The first SDK compile identified a missing socket-address include, which this revision corrects. A host socket test used the actual C++ receiver and the PC sender. It received eight confirmations, rejected three invalid inputs (token, phase and pixel data), and counted fresh, cached and fallback inputs separately.

The app ZIP at `build/v028-local/package` has SHA-256 `49123f773d67479ae5eeb0421d36dcd3ade4e6a0c70953cc3cf3d14cefb67900`. The two source images and session key were transferred separately via BFpilot and read back.

The agent verified all 32 app-file hashes and modes and the modes of nine directories after transfer. Console transport and input use are pending the owner's manual launch and entry into CLIP PC.

ShadowMountPlus returned HTTP 200 and `installed=true` for PPSA99296 version 01.000.028. The PC sender was armed with a bounded 300-second wait and local receipt logging. Console frame acknowledgements are pending.

## First PS5 run

BFpilot recovered the console log `PPSA99296-1796748116-0.log` and two app-buffer RESULTS images. The log SHA-256 is `1465669b566d357f645d691c126e4549651f5b224dbb5c6424135583aec44e7f`. The PC sender timed out while establishing TCP and received no acknowledgements. The console reported `listening=0` throughout CLIP PC, with zero accepted packets, rejects, fresh inputs and cached inputs. All 4,343 measured clip inputs came from the preloaded fallback.

| Segment | Mode | Fallback inputs | VideoOut observed / submitted | VideoOut observations/s |
|---:|---|---:|---:|---:|
| 3 | LSFG | 1,690 | 3,378 / 3,380 | 59.942 |
| 4 | Originals only | 937 | 936 / 937 | 30.004 |
| 5 | LSFG | 1,019 | 2,035 / 2,038 | 59.937 |
| 6 | Originals only | 697 | 696 / 697 | 30.014 |

The four CLIP PC segments had zero internal VideoOut sampling gaps and zero query errors. All 29 sampled LSFG outputs beat the repeat baseline. The final stop was recorded as CIRCLE. HDMI remains unmeasured.

The scene transition confirms that the clip loaded. The current native log cannot distinguish failure to read the 16-byte key from failure of `socket`, nonblocking configuration, `setsockopt`, `bind` or `listen`. Instrument the key-read outcome and first failing operation with its error code while keeping the key private. The next console gate is `listening=1`, a PC acknowledgement, and a matching fresh input recorded in a measured segment.

## Follow-up diagnostic build

BFpilot still reports the v0.28 key as a regular 16-byte file with mode `0644`. That checks the deployed file from BFpilot's process. v0.29 (`PPSA99297`) reads its own key when entering CLIP PC and persists `STREAM_START` immediately. It reports `key_open`, `key_read`, `key_size`, `socket`, `fcntl_getfl`, `fcntl_setfl`, `setsockopt_reuseaddr`, `bind`, `listen`, or `listening`, with the error number captured before cleanup. The report contains no key bytes. The clip remains the fallback if startup fails.

Source revision `4a33acaeba4f79f7c4a0c4728ec41f8007a7ac5a` passed all 34 Python tests, six CTest checks, five CPU Vulkan shader cases and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48111586952). On the PC, the receiver reported `bind` with `EADDRINUSE` for an occupied port and could start after the port was released. The existing protocol probe confirmed eight packets and rejected three malformed or unauthorized packets, with distinct fresh, cached, and fallback input counts.

WSL reused RADV at pinned revision `1ba9874f478657ccf6da72ce55f0260164cc0bd0`, passed the native link and staging checks, and verified the app ZIP and corresponding source checksums. The ZIP is in `build/v029-local/package`, SHA-256 `59732c55990b20168be1607d22b0f13461a4e6aba7f8a07b370cb52d89630042`.

BFpilot transfer and readback passed for all 32 title files and three inputs, with verified modes for those files and nine app directories. Registration and launch are manual. The next console check reads `STREAM_START` from a newly started CLIP PC segment and correlates it with the PC sender acknowledgements.

## v0.29 PS5 result

Recovered `PPSA99297-1796749264-0.log` and two app-buffer RESULTS images. The log SHA-256 is `46ca5853cd2be1b57c1c0a1ab6c5678546df9c2cd1ba57abc9da0a38ec5c9698`. All four CLIP PC segments reported `operation=fcntl_setfl errno=13` (`EACCES`). Key validation, `socket` and `F_GETFL` succeeded before `F_SETFL` failed. Listener setup stopped before `bind`. The run recorded 2,758 fallback inputs, zero accepted packets and zero fresh or cached inputs. VideoOut observed 59.943 and 59.937 flips/s for the two LSFG segments, with no internal observation gaps or query errors. HDMI was unmeasured.

## v0.30 socket change

Revision `f10adee6e14ad89f0411e4d007473850f4fbd16a` requests `SOCK_NONBLOCK` when creating the listener and uses `MSG_DONTWAIT` on peer reads and acknowledgements. The pinned SDK provides both flags. The title still reports the first startup error and falls back to the clip if startup fails. On the host, 34 Python tests, six CTest checks, five CPU Vulkan shader cases and TCP loopback passed. Loopback covered a busy port, restart, eight acknowledgements, three rejected inputs and the fresh/cache/fallback counters. The PS5 gate remains `listening`, PC acknowledgements and fresh measured inputs.

The WSL native link, private bundle and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48113609572) passed. The archive in `build/v030-local/package` has SHA-256 `ce4986440a6ac15b7b6ab0f3ffd13f923b9aabc98d4c42a5bb1e5a5fdb175653`. BFpilot verified transfer and readback for 32 app files, nine directory modes, and three separate inputs.

## v0.30 PS5 result

Five launches reported `STREAM_START operation=listening errno=0`. During the first launch, the PC received and validated all 300 acknowledgements in 20.166 seconds (about 14.9/s). The console's protocol sends the acknowledgement after validating the token, sequence, phase and pixel bytes and storing the frame in its cache. The last periodic sample from the first launch recorded 598 original and 598 generated submissions after 20.036 seconds, about 59.7 submissions/s. Four subsequent launches started CLIP PC after the sender finished, two with LSFG and two with originals only. All four logs ended before the first periodic sample of that scene. None of the five CLIP PC segments contains a stop record, final input-source counts, final VideoOut trace or RESULTS image. The test verifies transport and cache acceptance. It leaves sustained operation without a sender, frame consumption by LSFG, and final flip cadence open. The existing klog endpoint refused a connection, so no additional runtime log was available.

PC sender log SHA-256 `bc4baf6bbb9f90abb524b8890fef035eee444dfce9934cba479bff64732f30cc`. The first console log `PPSA99298-1796749674-0.log` has SHA-256 `fb9510d04efb23d35332cb3752362f808867d11b545f3c10d5d38fca54e13a6c`. The next two logs `PPSA99298-1796749717-0.log` and `PPSA99298-1796749735-0.log` have SHA-256 `8145dfc9b24f17129fa256e99235ece549199ef729a832066457a1d7f024a9d9` and `e7168597694f7ca727b82258031e8d793525b939fe959b9efd2891e1722d44c1`, respectively.

Logs `PPSA99298-1796749819-0.log` and `PPSA99298-1796749837-0.log` have SHA-256 `142094423a2f624d5bcaa15e883cf8f746beb4a25521caafa277367286ab3fb5` and `c6249b81d5b72a626286c300d2717083429ba9ae2d88312c780079205127eb56`, respectively.

The timing points to the no-peer or disconnect path as the next hypothesis. Use a readiness check with zero wait before `accept` and log periodic stream counters. Test the title with no sender, with an active sender and after the sender disconnects. Confirm a normal CIRCLE stop in each phase. Once stable, measure why the acknowledgement cadence fell below the 30/s target before changing the buffering protocol.

## v0.31 listener readiness and live evidence

Source revision `24df02e9ffd9da3f2c879bfa90ea16ea6a895f46` checks listener readability with a zero-timeout `poll` before calling `accept`. It records the current connection state, connection counts, and readiness errors alongside received, fresh, cached, and fallback counts. The first CLIP PC sample is due after one second and repeats every five seconds. The collector renders both periodic and stop records. The test packet format and sender acknowledgement pacing are unchanged.

The host regression forced a blocking listener by removing the creation flag in a test wrapper. Ten polls before connect and ten after disconnect issued no `accept` calls. One connection was accepted as soon as it was ready and its close was observed. Fallback was available before and after the connection. The loopback protocol test also passed with eight confirmations and three rejected packets.

All 34 Python tests, six CTest checks, five CPU Vulkan shader cases and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48115565484) passed. Local WSL completed the native RADV build, link and private bundle checks. The ZIP is in `build/v031-local/package`, SHA-256 `d61cc4d84b24d51786d0be2300e63ac4888a52387244284b64549237067a22d0`.

BFpilot transfer for `PPSA99299` was already underway when the owner deferred the hardware test. Readback verified 32 app files, nine directory modes and three separate inputs. No registration, launch, producer or v0.31 hardware test was initiated by the agent. The verified PC package remains available. The project moved to the independent Capture and Present research branch.

If the test is revisited, wait for an idle CLIP PC sample after six seconds, send 180 packets and disconnect. Validate fallback with no sender, fresh input use while connected, and a disconnected sample with advancing frame counters, followed by CIRCLE and the RESULTS image.
