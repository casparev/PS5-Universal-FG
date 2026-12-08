# Test 036-C — compare title-bound live capture with native recording

Date: 2026-12-08. Source review only; no new console run, executable, transfer
or CI result. Previous evidence: owner confirmed native Create recording
omits PrefBar while it remains visibly active on TV. PBS includes PrefBar
and Control Center. This is a behavioral difference, not proof of distinct
physical capture taps. See Test 036-B.

## Pinned references

| Path | Context / data | Evidence |
| --- | --- | --- |
| Native recording | SceAvCapture / libSceVenc (third-party research); saved clip | Owner confirms PrefBar absent while visible on TV. Live interface unknown. |
| PBS beta.11 | SceRemotePlay / Avcap2 / H.264 | 1440p/~60 encoded FPS and PrefBar included on owner console. |
| Stream8 v0.4.2 | SceGameLiveStreaming / Avcap2 / H.264 | Upstream reports title-bound 1080p60, no system menu capture, firmware 13.60. PrefBar behavior unknown. |
| ps5-web-stream | Native Avcap2 / encoded bytes | Upstream capture notes document encoder timestamps; no raw image export established. |

PBS pinned b45ad67da864476f1c58b4a4f543e7932ea827a5:
https://github.com/seregonwar/PBS-Payload/blob/b45ad67da864476f1c58b4a4f543e7932ea827a5/payload/src/platform/ps5/main.c
The source identifies SceRemotePlay as the serving context and returns H.264.

Stream8 main snapshot 0d15bebafe188a603a9bcd6de62d52ade32d87f9:
https://github.com/lescanotomas/ps5-stream8/blob/0d15bebafe188a603a9bcd6de62d52ade32d87f9/README.md
https://github.com/lescanotomas/ps5-stream8/blob/0d15bebafe188a603a9bcd6de62d52ade32d87f9/src/stream8_server.c
https://github.com/lescanotomas/ps5-stream8/blob/0d15bebafe188a603a9bcd6de62d52ade32d87f9/docs/STREAM_FORMAT.md
https://github.com/lescanotomas/ps5-stream8/releases/tag/v0.4.2
Release asset SHA-256 from GitHub metadata:
3b059dda9333b7f615d7ac9138d74a2563ea617e1f2872a19a6a984aebc458ed.
Asset not downloaded, inspected or verified locally. Source snapshot
review does not establish binary equivalence. README describes an independent
title-bound live capture context and says system menu capture is not supported.
Source uses Avcap2 capture and describes distinct request contexts. Neither
proves that PrefBar or an arbitrary ImageBox layer is excluded. Transport
remains compressed Annex B H.264/AAC; PC bridge does not transcode.
MIT license. Deployment requires separate firmware-specific system-process
integration; existing release is not a standalone iPhone-ready solution.
Do not attempt injection, privilege changes, undocumented masks, or forced
recovery. A compatible authorized configuration must already exist before
a hardware comparison is considered.

Hush source documentation pinned 7b197a4603c4dd1112af3d8ce1a81146d724573a:
https://github.com/disco-trooper/hush/blob/7b197a4603c4dd1112af3d8ce1a81146d724573a/README.md
Reports SceAvCapture using libSceVenc for continuous recent-gameplay
encoding. This is an independent research clue, not official API
documentation. Do not use Hush: it disables recording and does not provide
a capture interface. Do not reproduce its process modifications.

ps5-web-stream pinned da5ec16d0316e3c92f051a749dd3b5d2a772361c:
https://github.com/heydemoura/ps5-web-stream/blob/da5ec16d0316e3c92f051a749dd3b5d2a772361c/docs/AVCAP2.md
Documentation describes encoded record metadata and native timing, including
an observed 60-fps interval of ~16.68 ms. Encoder timestamps are better
than receiver arrival timestamps for output cadence but are NOT proof of
unique source flips or exact production timestamps. This does not expose
pre-encoder surfaces.

## Compressed fallback is not yet a solution

ytps5 hardware decode status pinned 9d507d8ab79cd52c7bd2f4725aa013609f96ce25:
https://github.com/haasele/ytps5/blob/9d507d8ab79cd52c7bd2f4725aa013609f96ce25/docs/HARDWARE_DECODE.md
Reports prior H.264 decoding to NV12 on firmware 12.70; its own decoder
surface import into GL is still unresolved, with software fallback.
This supports investigation of fixed-function decode, not proven Vulkan
import on 13.60, concurrent encoding, memory ownership or latency.
Keep separate from the capture separation gate.

## Decision and next test

Prioritize determining whether a title-bound LIVE path also omits PrefBar.
Stream8 is the strongest candidate found in this increment, but only
advance if a safe and authorized compatible setup can be identified under
AGENTS.md. Do not develop or deploy system-process hooks. If the required
setup is unavailable, mark this hardware test BLOCKED, rather than switching
firmware or installing speculative components.

A valid test requires: same capture-permitted owned foreground title,
PrefBar visibly active on TV, PBS stopped, an independently observed
live title-bound video stream, and an unambiguous comparison of the
same visible sprite region. A missing system menu alone is not a pass.
Record whether PrefBar is present/absent. If absent, repeat on moving
owned content with known original frame marker, distinguish encoder
cadence from original-ID cadence; validate clip/stream quality and
foreground stability. Even PASS only qualifies a clean compressed
capture candidate, not raw GPU access, arbitrary overlay exclusion,
or universal presentation.

A low-risk complementary test: retrieve the already-recorded native clip
from the owner's own media gallery (ordinary export), inspect codec,
dimensions, PTS and the existing v0.22 binary marker if that title was used.
No assumption of live file access. Do not automate recurring clip saves,
read private ring buffers, or regard file export as a real-time solution.

Remain blocked on local authorized image resource and synchronization,
independent presentation, and non-feedback for our actual output. No
additional LSFG or streaming variants until these interfaces are justified.
