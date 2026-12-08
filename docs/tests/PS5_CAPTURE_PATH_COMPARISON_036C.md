# Test 036-C — compare title-bound live capture with native recording

Scope of this report is source review and offline host checks. The owner previously reported that native Create recording
omits PrefBar while it remains visibly active on TV. PBS includes PrefBar
and Control Center. This is a behavioral difference, not proof of distinct
physical capture taps. See Test 036-B.

## PC readiness decision

The PC review started from research commit `34715b9526855614bf395e5c5c1cf8463d582ed9` and the supplied REV4 plan, SHA-256 `206d11d4d4fd7a63733ba7cfbb25ea0063cebdf921a2f50f1d55ce12b8805b6c`. The historical capture and marker CI runs [48134243543](https://github.com/casparev/PS5-Universal-FG/actions/runs/48134243543) and [48134750705](https://github.com/casparev/PS5-Universal-FG/actions/runs/48134750705) were both checked as successful.

**BLOCKED before hardware execution.** The Stream8 v0.4.2 tag resolves to reviewed source commit `0d15bebafe188a603a9bcd6de62d52ade32d87f9`. The repository documents 13.60, compressed title-bound gameplay output and a separate NineS dependency. No authorized, supported deployment for this Slim 13.60 Relapse setup was established. Stream8 was not run and PrefBar exclusion remains unknown. The ELF digest was checked as published metadata. The ELF itself and its binary-to-source equivalence remain unverified. [Upstream requirements](https://github.com/lescanotomas/ps5-stream8#requirements) · [Release](https://github.com/lescanotomas/ps5-stream8/releases/tag/v0.4.2)

The PBS beta.11 and ImageBox reference revisions and published ELF digests matched their GitHub release metadata. The PBS binary loaded on the owner's console and ImageBox compatibility on Relapse remain unverified. The project still needs an authorized image resource contract and a separately verified presentation surface that the capture path excludes. [PBS beta.11](https://github.com/seregonwar/PBS-Payload/releases/tag/v0.4.0-beta.11) · [HUD/DualSense Overlay v1.0.0](https://github.com/erickdavestech/ps5-hud-dualsense-overlay/releases/tag/v1.0.0)

### Supported observation paths

| Path | Contribution | Remaining limit |
| --- | --- | --- |
| Native Media Gallery export | Original saved clip for offline review of the owner-reported exclusion, codec and PTS | The clip was absent from the shared chat attachments and local build evidence. File export provides offline evidence. [Sony Media Gallery](https://www.playstation.com/en-gb/support/games/ps5-media-gallery-view-screenshots/) |
| PlayStation Share Screen | Official live control for what a viewer receives. Sony describes sharing gameplay and audio and excluding other screens | PrefBar behavior and availability in the owner's setup are unknown. The public feature documentation gives no local raw-frame API or presentation interface. [Sony Share Screen](https://www.playstation.com/en-gb/support/games/ps5-share-screen/) |
| PS Remote Play on PC | Official viewing client for a possible PC-side comparison when already supported and configured | The public client documentation gives no local PS5 raw-image or independent-present contract. Its inclusion or exclusion of PrefBar remains untested. [Sony Remote Play](https://www.playstation.com/en-ca/support/games/playstation-remote-play-on-pc-and-mac/) |

### Offline control completed

The PC copy of `PPSA99290` v0.22 verified against ZIP SHA-256 `cc5c62bfc46479ba6581c2490a4624ece9b7a47556a5b82a8786a18dc0793b6a`. The local hardware source log `PPSA99290-1796730022-0.log` matched SHA-256 `68bc1a436898fe999c89470153c9906a307dca4db10ca8aa1da6aff48c9b53bd`. In session 2 it records 713 originals over IDs 1311–2023. The host control decoded four synthetic NV12 frames carrying IDs `1311, 1311, 1312, 1314` and correlated them to that source range. It found four readable markers, three distinct originals, one consecutive repeat and one missing ID. All 46 Python tests passed in WSL, including the 12 capture and marker checks. No actual captured video was used in this control.

The current decoder assumes a tightly packed 1920×1080 NV12 frame with uncropped scaling from the 2560×1440 v0.22 layout. The existing reporter times arrivals, so a saved file needs decoded presentation timestamps for cadence. Use the actual video geometry before applying the marker thresholds. If a normal export of the existing clip becomes available, inspect codec, dimensions and PTS offline. Run marker correlation only if the clip contains the v0.22 marker and has a matching completed originals-only log. Do not infer this from the known local source log alone.

## Live frame interface identified

**Remote Play with chiaki-ng gives the PC access to decoded live images.** The client passes compressed video samples to its FFmpeg decoder. `chiaki_ffmpeg_decoder_pull_frame` returns a `ChiakiFfmpegFrame` with an `AVFrame`, presentation time and duration. UFG could consume those frames before the client draws them and present the processed sequence in a separate PC window or through the PC's HDMI output. This topology excludes the PC's output from the PS5-origin Remote Play input. Frame timestamps describe the decoded stream. Unique console originals, PrefBar inclusion, latency and Remote Play availability on the owner's setup still need measurement. [Client integration](https://github.com/chiaki-ng/chiaki-ng/blob/main/gui/src/streamsession.cpp) · [Decoder interface](https://github.com/chiaki-ng/chiaki-ng/blob/main/lib/include/chiaki/ffmpegdecoder.h) · [DXGI presentation](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model)

The minimum PC qualification uses a normally paired Remote Play session with an owned, capture-permitted marker producer. For at least 20 seconds, collect decoded timing, arrival timing and visible source IDs. Then display original-only frames in an owned PC window with a distinct marker, and check its absence from incoming frames before attempting interpolation. Test 024 already verifies numbered delivery inside an owned Windows surface. The actual console stream and display output need their own evidence. [Test 024](PS5_WINDOW_PRESENT_024.md)

**PS5-native path remains blocked.** MihawkOS documents a cooperative GPU broker that displays images from its own clients through the broker owner's VideoOut. This is relevant evidence for two cooperating producers within one stack. Its published test scope does not establish access to a separately launched PS5 game's images or a simultaneous independent surface on that game's display. Leave the native presentation gate open. [MihawkOS graphics broker](https://github.com/mihawk-99/PS5_MihawkOS/blob/main/docs/GRAPHICS_PROCESS_BROKER.md)

## Native cooperative broker contract

Reviewed the local checkout of PS5_Vulkan at the project's existing pin `7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc`. The broker starts inside one owner title, which explicitly supplies an endpoint to each trusted client. `PwFramePage` describes cooperating client window images in BGRA with dimensions, stride, frame count and timestamp. The reader keeps a copied image only if the sequence remains even and unchanged through the copy. The page has capacity for a 1920×1080 image. This is a concrete native source contract for a client that publishes to the broker. Its lifetime and ownership are controlled by that client and the owner. [Broker contract](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/README.md) · [Frame page](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/frame_page.h)

`ps5_gpu_broker_capture_next` schedules a single PPM from the broker's output path. Use it as diagnostic output evidence. It does not expose a continuous pre-composition image stream. Although the header describes `ps5_gpu_broker_flips` as shown frames, the display implementation increments its serial before `sceVideoOutSubmitFlip`. Preserve the distinction between that serial and the separately queried VideoOut shown argument. The broker holds new work and presents when its owner goes away from the foreground. This does not establish a second persistent presentation surface beside another PS5 title. [Display implementation](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/display.cpp) · [Server lifecycle](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/server.cpp)

The upstream ASan/UBSan host check passed in WSL for descriptor transfer, signaling and truncation cleanup. It does not exercise console GPU images, presentation or timing. A scoped cooperative hardware experiment could use a consenting producer's advancing marker in the frame page and a separate output marker visible through the owner's presenter. It would establish ownership and source-to-output ordering inside the broker. The universal gate remains blocked pending access to images and a presentation surface outside that cooperating stack. No native build or hardware test was started for this review.

### Cooperative host evidence adapter

The host analyzer accepts `python -m tools.ufg_capture_marker --broker-page page-001.bin page-002.bin`. It reads complete, stable snapshot files exported by the broker owner after its existing sequence check. It validates the pinned `PwFramePage` header, full-frame dimensions and row stride, rejects an odd sequence or truncated page, and decodes marker pixels directly from BGRA. The report retains the page sequence, frame counter and producer time without treating them as receiver arrival or display timing. An even sequence in a file cannot prove that a live exporter copied the page consistently. Host fixtures cover padded rows, exact marker identity, unfinished publication and invalid layout. [Pinned page definition](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/frame_page.h)

A read-only check of the previous PBS viewer endpoint returned a refused connection, and the owner confirmed that the payload was inactive. There are also no broker snapshots from the owner's console yet. All 50 Python tests passed on WSL. The broker host fixtures verify the evidence adapter only.

### Native probe reuse decision

The pinned PS5_Vulkan checkout provides the broker client build recipe and a standalone host transport test. It does not contain a standalone native owner-and-producer sample for the shared frame page. MihawkOS revision `d95a9e7a224e0ea1bd75070cecbcf6b751a56491` contains a synthetic broker probe, a Vulkan image readback probe and a separate Windows composition probe. The server probe depends on the MihawkOS launch and display code, Wine process I/O and its memory guard. The Vulkan probe checks its own GPU pixels. These sources document useful oracles, but they are not a ready owner/client test under the existing UFG title and permissions. [Server probe](https://github.com/mihawk-99/PS5_MihawkOS/blob/d95a9e7a224e0ea1bd75070cecbcf6b751a56491/native/proton_gpu_server_probe.cpp) · [Vulkan readback probe](https://github.com/mihawk-99/PS5_MihawkOS/blob/d95a9e7a224e0ea1bd75070cecbcf6b751a56491/native/proton_gpu_vulkan_probe.c)

The minimal eligible cooperative test needs a documented way to start a producer owned by the test and give it the broker endpoint within the same title lifecycle, using the existing permissions and resource budget. Once available, the producer publishes marked BGRA frames. The owner saves a stable page snapshot, passes an original through to its own presenter with an output-only marker, and observes its VideoOut argument. Compare page sequence, the source marker and the independently observed output marker. Stop the producer and verify that the owner releases the endpoint. This proves cooperative in-title acquisition and present. It leaves access to separately launched titles and simultaneous presentation outside the owner unresolved. No suitable native launch setup was established by this review.

### Standard POSIX launch control

The public SDK pin `611893fc25ef3e138f5bc2c90d829d8b58174cd2` declares `posix_spawn` and its file actions and contains dynamic import stubs for them. The PC control at `build/cooperative-process-check/spawn_probe.c` spawned a copy of its own test executable on WSL, inherited one Unix socket endpoint, received the expected three bytes and reaped the child with `waitpid`. The same source compiled and linked as a generic PS5 SDK ELF with explicit `libSceLibcInternal` linkage. The resulting dynamic table lists `libSceLibcInternal`, `libkernel_web` and `libSceNet`. This was a toolchain check, outside the UFG title's signed package and runtime.

The practical gate stays open. SDK symbols and ELF linkage cannot verify that the native title permits this operation, that a packaged helper can start under its existing permissions, or that its descriptor remains valid on hardware. If a supported native title path is established, the first console test should be a bounded handshake and clean child lifecycle with the owned helper. GPU and display are separate subsequent checks. No ELF was transferred or run on PS5. [Pinned SDK](https://github.com/mihawk-99/PS5_PayloadSDK/tree/611893fc25ef3e138f5bc2c90d829d8b58174cd2)

### Same-process owner link check

After the separate-process failure in [Test 042](PS5_COOPERATIVE_PROCESS_042.md), the broker compositor was checked directly. Its existing `ps5_gpu_broker_frame_attach` accepts a caller-owned shared-memory file descriptor. The compositor maps it read-only, copies the BGRA pixels only when the sequence remains even and unchanged, and calls the owner's VideoOut presenter. The compositor requires `stride == width * 4`, even though the offline analyzer can read padded snapshots. A same-process publisher can use this page with the owner's PID and without creating a child. [Broker implementation at the pinned revision](https://github.com/mihawk-99/PS5_Vulkan/blob/7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc/tooling/gpu-broker/server.cpp)

On the PC, the original broker server, display and packet code compiled. The link used the existing SDK and RADV pins, plus the original window scene, effects, direct-present, pacing, compose and page implementations from MihawkOS `d95a9e7a224e0ea1bd75070cecbcf6b751a56491`. The RADV archive checksum and generated weak dispatch checks passed. Required imports were checked against the existing allowed title stubs. The native ELF conversion succeeded with SHA-256 `0c5feca4ae301229c6e2812a7a055c545bed2586bd92eb7f4962aa3a026ec165`. The ELF is a link control that references broker startup. It does not publish images and has not been packaged, transferred or run on PS5.

The next console-facing probe can keep the producer and broker in a single owner title. Publish full-frame tightly packed BGRA with an advancing source marker, retain a stable input snapshot, queue an output evidence image and observe the actual VideoOut argument. Use a distinct output marker and keep the original-only mode for the first pass. Hardware startup, native presentation, and operation beside an independently running PS5 title remain separate gates.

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

## Codex takeover — PC-side readiness (2026-12-08)

The owner is handing the next phase to the PC-side Codex agent. Stream8 has
NOT been run on the owner's console. Status: BLOCKED pending compatibility
and authorized setup review; not a failed hardware run. Do not treat the
official release as a standalone ELF comparable to PBS.

- Upstream v0.4.2 (2026-10-17) specifies firmware 13.60, 1080p60 H.264
  and AAC-LC, Windows/Python/browser bridge and a separate NineS dependency.
  NineS is not bundled. Exact compatibility with Slim 13.60 Relapse and
  the owner's setup remains unverified. Review the upstream requirements,
  provenance and license without reproducing injection or modifying
  protections. Do not acquire or run another loader to force this test.
- Agent owns PC-side setup, checks, transfer and evidence under AGENTS.md.
  Owner controls normal console startup and interactive testing.
  No automatic deployment, duplicate resident payloads, or concurrent
  PBS/native recording/Stream8 sessions. Existing PrefBar is the control.
  If safe authorized compatibility cannot be established, stop and
  report BLOCKED. No changes to firmware, commercial titles or budgets.
- If an already compatible authorized configuration is available, compare
  the same capture-permitted owned moving foreground title with PrefBar
  continuously visible on the TV against the live stream, after PBS
  stops. Capture a simultaneous display/stream comparison; record
  exact versions, title, mode, evidence hashes and normal teardown.
  If PrefBar is present, reject the proposed combination for non-feedback.
  If absent, qualify only the clean compressed-stream lead, then test
  actual UFG surface exclusion separately. If uncertain, mark PARTIAL.
- Independently recover the existing native clip by ordinary export
  if available; inspect resolution, codec and timestamps. Do not
  repeat the owner-confirmed native exclusion experiment solely to
  reconstruct missing details. No clip was supplied to the cloud agent.
- Reuse the existing v0.22 marker/log correlation when a candidate
  passes the visual comparison. Test >=20 seconds with a 30 fps original
  source, aim >=29 original advances/s and >=95% readable marker frames
  (proposed thresholds, not hardware results). Adapt image geometry
  and decode H.264 frames; do not use the historical AVS2 receiver.
  Measure arrival, encoded PTS and source IDs separately.
- A clean stream alone does not establish local GPU input, presentation
  or resource coexistence. Investigate documented local image ownership,
  format, synchronization, latency and independent presentation before
  new native code. No LSFG integration, 4K or streaming optimization
  until justified by the gates. Preserve the known-good titles.

Handoff order: verify HEAD/local changes and AGENTS.md, read 034-B/036-A,
036-B and this report, assess Stream8 readiness, report the exact blocker
or one justified discriminating test. No new build, CI, console deployment
or hardware PASS is claimed by this documentation change.
