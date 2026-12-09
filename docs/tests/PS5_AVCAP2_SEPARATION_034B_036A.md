# Test 034-B / 036-A — hardware observations and separation gate

Date: 2026-12-08, owner-controlled PS5 Slim 13.60 Relapse.
Evidence supplied by the owner from the PS5 and iPhone; cloud agent inspected
the screenshots and upstream code. No new console execution by the agent.
Raw images remain outside Git. Hashes refer to the received attachments, not
original console buffers or an independently verified capture recording.

## Hardware observations

| Observation | Evidence / result |
| --- | --- |
| PSCapture v0.1.0, owner-extracted ELF | BFpilot screenshot of /data/pscapture.log shows repeated "avstream: partenza", pmap/pml4 values, "verifica del modulo: FALLITA". No stream notification; no received frames. FAIL at initialization. |
| PBS Studio | Owner confirms PBS works. First screenshot shows hardware H.264, 2560x1440, 60.4 fps, 19706 kbit/s, playback buffer 86 ms; PS Control Center appears in video. |
| PBS Studio + installed PrefBar | Owner confirms PrefBar visible both on TV and iPhone. Second screenshot shows its statistics and debug toast inside the captured video, 2560x1440, 60.0 fps, 31976 kbit/s, playback buffer 100 ms. |
| Exact binary hashes / logs / sustained original cadence | N/A. Owner used recommended PBS beta.11 workflow; actual loaded ELF digest and complete logs not recovered. PrefBar version unknown. |

Attachment SHA-256:
- PSCapture log photo: 8805c92a516333eca0b4f8eeef775317f119776ece9670d93d3ac9d1b508d841
- PBS with Control Center: f58c7d6d4c1a8ed34a0561618927e41671add0e5363c6d0acc00743e6af3bb9a
- PBS with PrefBar: 2225d3054389fdd4b805aeb3874c1b4ce1fe7a1ec661347c89201e04c46b340b

The owner observations establish visual capture of an independent foreground
scene and some system/third-party overlays, at the reported encoded stream
rate. They do not prove source frame uniqueness, source-native resolution,
capture timestamp, latency, sustained load, GPU memory headroom or HDMI
scanout. Playback buffer is not end-to-end latency. Concurrent PBS/PrefBar
was observed, not a long-duration stability or resource benchmark.
No controlled ImageBox test was performed. No LSFG with PBS.

## Runtime logs recovered in read-only mode

BFpilot recovered the existing `/data/pbs/inject.txt` and `/data/pscapture.log` without running either application. The raw files remain on the PC under `build/capture-research/evidence`.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| PBS `inject.txt` | 62,520 | `3eef1708bd05da4444f09512e7819b28012680214d092c0b2a6da8bd99779428` |
| PSCapture `pscapture.log` | 552 | `5f0f0cbaa66c64e5cfe6badce7bb8b6e7904cccc3d8d934047a8c38191acc3f3` |

PSCapture recorded six starts and six failed module checks. This corroborates the initialization failure. PBS recorded eight 2560×1440 capture attempts with an H.264 path and a metrics summary for each.

| PBS attempt | Measured seconds | Logged FPS | Logged Mbps | Reads in final summary |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 105.108 | 58.740 | 5.807 | 6,174 |
| 2 | 26.501 | 55.017 | 28.949 | 1,458 |
| 3 | 147.677 | 59.075 | 5.611 | 8,724 |
| 4 | 69.518 | 58.071 | 11.676 | 4,037 |
| 5 | 208.630 | 59.330 | 5.484 | 12,378 |
| 6 | 658.989 | 59.749 | 8.409 | 39,374 |
| 7 | 717.831 | 59.766 | 5.045 | 42,902 |
| 8 | 4.363 | 31.171 | 1.627 | 136 |

In the pinned source, the FPS summary divides the internal capture frame count by the measured elapsed time. The longest attempts substantiate sustained compressed capture according to the application log. They do not measure identity or order of source frames, successful delivery to the viewer, or HDMI scanout. BFpilot reported that the logged `/data/pbs/h264.stream` path was absent at retrieval. There is no matching media for the offline marker analyzer, no proof these exact attempts correspond to the earlier screenshots, and no loaded binary digest in the retrieved evidence. PBS remains a compressed observation reference. The native separation gate still needs side-by-side evidence for the actual UFG surface. [Pinned metrics implementation](https://github.com/seregonwar/PBS-Payload/blob/b45ad67da864476f1c58b4a4f543e7932ea827a5/payload/src/platform/ps5/main.c)

## Source findings (pinned, read-only)

PBS-Payload v0.4.0-beta.11 tag resolves to
b45ad67da864476f1c58b4a4f543e7932ea827a5.
[Release](https://github.com/seregonwar/PBS-Payload/releases/tag/v0.4.0-beta.11)
published 2026-11-29. Published PS5 ELF SHA-256:
3986700ed0f2f93c126f06966ba0c128b685026a0ca58cc7018484d73ded8bbd.
Not verified against the owner's loaded file.

[PS5 main.c at pinned revision](https://github.com/seregonwar/PBS-Payload/blob/b45ad67da864476f1c58b4a4f543e7932ea827a5/payload/src/platform/ps5/main.c):
- capture_stream (lines 446–465) resolves Start/Stop/ReadVideo and
  allocates a 2 MiB staging buffer. It is not a GPU image export.
- Lines 484–509 obtain non-VCL SPS/PPS metadata for H.264.
- Lines 560–588 read video, copy a returned byte count into a CPU buffer,
  and publish it as H.264. Published PTS is computed from a local clock,
  not a verified producer timestamp.
- The ImagePaste comment around line 1062 describes a full output rectangle
  and all surface masks. This is a clue consistent with observed PrefBar
  inclusion, NOT evidence of a documented selectable layer or safe
  alternate capture configuration.
- No verified raw image handle, producer-only capture API, GPU import
  contract or layer exclusion was found in the inspected PS5 capture path.

[Architecture](https://github.com/seregonwar/PBS-Payload/blob/b45ad67da864476f1c58b4a4f543e7932ea827a5/docs/ARCHITECTURE.md)
separates capture from HTTP/media transport. Do not equate transport
changes with changes to the capture tap. PBS uses system-process operations;
do not reproduce privilege manipulation or undocumented parameter writes.
No upstream code or payload binaries copied into UFG.

PSCapture source d292d0fbf7434d1aeda50103911e4d2a18266b85 has hard-coded
process/address/layout assumptions, invasive memory mapping and process
termination logic. Its module check stops before serving; exact reason on
owner hardware remains unknown. Preserve observer code as historical;
do not weaken the check, adapt kernel offsets or relaunch PSCapture.

## Decision matrix: separation before implementation

| Candidate | Evidence | Gate / decision |
| --- | --- | --- |
| Existing PBS H.264 + ordinary captured ShellUI overlay | Foreground, Control Center and PrefBar captured | Reject as an unqualified closed-loop design; same-level overlay can feed back. |
| Pre-encoding Avcap2 image | Not exposed by inspected ReadVideo path | BLOCKED pending a documented authorized image resource and sync contract; even raw may contain composite. |
| Producer-only capture before composition | Owned Vulkan image already validated in UFG; no independent producer interface demonstrated | Investigate supported producer export/capture contracts. A separate consenting homebrew can establish cooperative ownership, but cannot prove universality. |
| Surface demonstrably excluded from capture | No such surface established; PrefBar counterexample | Require actual supported layer contract or distinct candidate and independent TV vs capture evidence. Do not infer exclusion by name. |
| ImageBox | Upstream static sprites; PrefBar is a different renderer | Only test if a specific distinction could change separation decision. No full-screen dynamic implementation yet. |
| Decode H.264 locally | Compressed stream exists; console decode-to-Vulkan and cost unverified | Possible diagnostic fallback only; decoding cannot remove already-composited overlay. Do not prioritize until separation is established. |

## Next action

### PC live input check

The exact PBS beta.11 revision documents a read-only H.264 media endpoint
at `GET /video.h264` and a JSON status endpoint at `GET /status.json`.
From the shared PC the viewer on port 7520 did not accept a connection;
the existing BFpilot service was reachable. This attempt collected no media.
[Pinned PBS HTTP contract](https://github.com/seregonwar/PBS-Payload/blob/b45ad67da864476f1c58b4a4f543e7932ea827a5/README.md#http-api)

Once an existing PBS session is reachable, collect roughly 20 seconds of
the live feed on the PC with v0.22 running in originals-only mode. Retrieve
the completed source log over BFpilot. Decode to 1920×1080 NV12 with no
crop or frame-rate conversion, then use the existing marker analyzer to
compare readable originals against the matching session. Record repeats,
missing IDs and out-of-order steps separately. Annex B carries no capture
PTS in this HTTP route. Leave capture cadence unmeasured unless separately
timed evidence is available. This determines whether the known encoded
stream can supply advancing originals to a PC client. Native image import,
pre-composition access and output exclusion remain separate gates.

### Native source options

**Native live input remains blocked on access to the producer.** Read-only
inspection of the installed title SDK at `611893fc25ef3e138f5bc2c90d829d8b58174cd2`
found a VideoOut API for the caller's registered buffers and flip status.
The inspected Remote Play stubs cover session control and state; they
provide no frame-read contract. Sony documents Share Screen for viewers,
with no local frame API in the published instructions. Stub names alone
do not establish permission, image layout, synchronization or lifetime.
[VideoOut header](https://github.com/mihawk-99/PS5_PayloadSDK/blob/611893fc25ef3e138f5bc2c90d829d8b58174cd2/platform/include/ps5platform/videoout.h) ·
[Sony Share Screen](https://www.playstation.com/en-gb/support/games/ps5-share-screen/)

PS5 homebrew has evidence of local H.264 decoding via `libSceVideodec2`
from already supplied media. That establishes a decoder candidate if a
permitted live bitstream becomes available to a local consumer while the
game keeps running. It establishes neither that consumer lifecycle nor
direct access to the game's source buffers. The reviewed screenshot
work provides individual stills and the reviewed recording project
writes encoded gameplay to storage. Neither provides a continuous local
frame API for UFG. [Native decoder](https://github.com/MisterTemaki/MediaPlayerClassicPS5#hardware-decoding-hdr-and-surround) ·
[Screenshot limits](https://github.com/griches/PS5_DevLoop) ·
[Recorder](https://github.com/Diner0l/BVRE-PS5)

ProsperoSunshine documents an encoded H.264/HEVC network stream into a
paired Moonlight client. Its firmware matrix lists 13.60 user diagnostics;
its extended end-to-end measurements were on 13.00. Pulsar documents PS5
host and client roles across two devices. These provide additional evidence
for console-origin live video and PS5-side decoding of incoming streams.
The reviewed documentation gives no example of a local consumer acquiring
its own console's game stream during foreground gameplay. Same-console
capture remains unverified. [ProsperoSunshine firmware matrix](https://github.com/Darkatek7/ProsperoSunshine#what-is-verified) ·
[Pulsar connection model](https://pulsardesk.com/docs/en)

### Pre-composition image access

AMD documents `HUDLessColor` as an image provided by the renderer to
frame generation. This demonstrates the producer-side integration model.
It supplies no cross-title capture interface. Reinspection of the local
pinned PS5 Mesa winsys confirmed `has_external_fd = false`. Even a driver
with external-memory support would require the producer to export an image
and define when a consumer can read and release it. Glint on 13.60 is
another encoded H.264 consumer. Streaming service internals and display
scanout capture do not establish an export before composition.
[AMD FSR3 integration](https://gpuopen.com/manuals/fidelityfx_sdk/techniques/super-resolution-interpolation/) ·
[Pinned driver evidence](PS5_EXTERNAL_SOURCE_031.md) ·
[Glint data flow](https://github.com/hobby-lc/Glint#how-it-works)

**Decision:** no qualifying live export from an unmodified commercial game
was identified. A candidate qualifies by delivering advancing image IDs,
pixel format and a completion/reuse contract from a consenting producer.
The smallest validation reads those IDs before composition and puts a
distinct marker on the final image only. A positive control must confirm
that the capture can read that marker when the producer deliberately
places it in the source image. Compare the source and final image during
the same interval. A cooperative pass only covers the tested producer.

Search for supported/authorized interfaces with explicit source/layer
selection, image ownership, lifetime, color format and synchronization.
Do not treat guessed symbols, privilege changes, memory offsets, masks
or private daemon access as a usable interface. If no documented candidate
exists, record BLOCKED for the universal route rather than creating another
payload on speculation. If a distinct safe candidate is identified,
design one discriminating experiment on the owned foreground homebrew,
with a unique source marker, separate on-TV evidence and a visible test
pattern. Only after non-feedback and real local image access are
established, proceed to cadence, texture lifetime, GPU coexistence,
passthrough and LSFG. No repeat of PBS/PrefBar screenshots solely to
reconfirm what is already known. Do not alter commercial titles or
bypass content protections.

Verdicts: 034-A FAIL; 034-B PASS for visual compressed-stream feasibility
only / PARTIAL for universal capture; 035-A visual third-party overlay
coexistence observed / ImageBox-specific gate not run; 036-A PrefBar
feedback positive / proposed closed-loop separation not passed.
No native build, transfer, new CI result or new hardware evidence claimed
for this documentation/source-review increment.
