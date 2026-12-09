# Test 044 — programmable independent surface readiness

Date: 2026-12-08. Owner requests fast progress and elects not to repeat
PBS with DualSense. PBS inclusion of DualSense is a working hypothesis,
NOT measured. Preserve the earlier owner-reported native clip result;
continuous on-screen visibility and responsiveness still not separately
confirmed, original recording not inspected.

## Actual interface review

- DualSense Overlay v1.0.1, e1de419707860a8da01d3604b0b5632771159756:
  https://github.com/erickdavestech/ps5-dualsense-overlay/blob/e1de419707860a8da01d3604b0b5632771159756/src/ps5/shellui_payload/commonfps_shellui.cpp
  The existing ImageBox path loads URI-based assets asynchronously and
  changes sprite properties. It does not expose a documented external
  buffer/texture submission API or synchronization contract. The observed
  system-process rendering is not a general independent GPU surface.
  No repeated PNG loading at frame rate, no speculative system hooks.
- ProsperoMenu fc509dfeead14205364e2a851477f74283d96807:
  https://github.com/StonedModder/Prospero-Menu/blob/fc509dfeead14205364e2a851477f74283d96807/docs/OVERLAYS.md
  https://github.com/StonedModder/Prospero-Menu/blob/fc509dfeead14205364e2a851477f74283d96807/sdk/include/pmo.h
  New useful lead: documented separate process/provider interface. API 1
  supports menu rows, text, toggles, sliders, page patches and notifications;
  no arbitrary image, pixel buffer or texture submission. Menu visibility
  and focus lifecycle are not continuous game presentation. Reject as
  current UFG Present backend. Do not install merely to test menu rows.
  https://github.com/StonedModder/Prospero-Menu/blob/fc509dfeead14205364e2a851477f74283d96807/src/boot-animation.mjs
  Separately documents preview of prerecorded MP4/H264+AAC via bundled
  boot-animation ELF / InitialBootPlayer. This suggests a system media
  presentation use case, not an external live frame API. Source for that
  bundled component was not established in this review. No live frame
  import, coexistence, timing, capture exclusion or safe game-time use
  demonstrated. Do not launch it as a UFG test.
- Kabuki: previous 043 review; documented template provider but 10/s tile
  rate limit, panel focus and no proven arbitrary texture API. No native
  plugin development inside system processes.
- PS5_VulkanTemplate 1cefee86164f28cb866f98083ef6fb4baf817009:
  https://github.com/D3ATHLY/PS5_VulkanTemplate/blob/1cefee86164f28cb866f98083ef6fb4baf817009/examples/uioverlay/uioverlay.cpp
  Its named UI overlay is drawn together with the example's own model
  before submitFrame. Not evidence of rendering alongside another title.
  Do not repeat existing UFG standalone demonstration.
- PlayBridge 49c82890d8bb4fd41cf392faae7015fd91e3aa44:
  https://github.com/ramalhoboss/PlayBridge/blob/49c82890d8bb4fd41cf392faae7015fd91e3aa44/README.md
  Another encoded streaming/PC interpolation path. Author reports a
  duplicated capture of 30fps originals at 60 encoded fps. Does not
  provide local PS5-native raw input or independent local output.
  Not the target; no new streaming tests.

## Decision and minimum interface acceptance

BLOCKED: no suitable documented programmable independent surface API
identified in reviewed sources. Do not create a mock PS5 renderer, repeat
the GPU broker same-process work, or assert a working hardware implementation.
Native capture clean-live and raw access also remain blocked; existing
owner observations do not establish which physical layer or tap is used.

To accept a candidate, require documented, authorized:
- independent surface lifetime while another consenting owned title runs,
  with retained gameplay focus and normal close;
- arbitrary image upload/import, dimensions, format, stride, ownership,
  explicit completion/reuse semantics, bounded buffers and cleanup;
- actual display timing measurement, not UI callback counts;
- compatibility with Slim 13.60 Relapse/KStuff-ng without runtime changes;
- small custom image and negative feedback evidence with the actual
  selected live source, then 1080p60 full-screen qualification.
Keep Capture and Present separate; don't implement a new LSFG engine.

If a maintainer can identify a supported extension/API, implement the
smallest image-submission adapter against that documented interface.
Otherwise stop and report the blocker. No console access from cloud.
No new code/CI/native build or deployment in this source review.

## Questions ready for upstream maintainer review (not sent)

DualSense Overlay / compatible surface maintainer:
Does the project expose a supported provider API for displaying arbitrary
in-memory images or updating one persistent texture, rather than loading
PNG assets repeatedly? Is it usable from a separate consenting homebrew
producer while a foreground title retains input and rendering? Are
buffer ownership, synchronization, update frequency and normal cleanup
documented? Is firmware 13.60 with existing KStuff-ng known to work?
We are not requesting system-process hooks, access to another process's
memory, proprietary SDK files or privilege modifications.

Capture maintainer:
Is there an already supported local image-source API that returns
capture-permitted foreground images continuously, before encoding or
after supported decoding, with documented lifetime and timestamps, and
excludes an independent overlay? Does any supported configuration
preserve the native recording's overlay-exclusion behavior? An encoded
viewer alone is not sufficient.

## Upstream outreach — 2026-12-08

Public technical question posted to DualSense Overlay maintainer:
https://github.com/erickdavestech/ps5-dualsense-overlay/issues/2
Requests a documented external image provider/persistent texture contract,
including ownership, synchronization, visible cadence, cleanup and foreground
input focus. No private repository, logs or proprietary files disclosed.
Issue opened successfully; no maintainer response at creation. No new API
or implementation established. Test 044 remains BLOCKED pending a supported
interface. No additional native build or hardware result.

## Consolidated decision

Research from `test/independent-surface-043` through `adc19cc` is now in
`test/universal-capture-034`. The DualSense observation supports sprite
exclusion from a saved recording in the owner's session. The recording
itself was unavailable to inspect, and the owner skipped the PBS comparison.
The saved-file experiment is closed. [Test 043](PS5_INDEPENDENT_SURFACE_043.md) ·
[Test 045](PS5_NATIVE_CLIP_AVAILABILITY_045.md)

| Candidate | What the interface provides | Decision for UFG |
|---|---|---|
| DualSense Overlay | Project-owned sprite assets and state changes | No external live-image provider contract documented |
| ProsperoMenu API 1 and Kabuki provider | Menu rows and rate-limited template data | No per-frame image submission with buffer reuse and timing |
| MihawkOS graphics broker | Cooperating clients supply images to the owner, which holds VideoOut | Cooperative only. The documented desktop/child workflow shares one broker-owned display |
| Swordpdf `ps5-framegen` | A generator called by an owned Vulkan renderer using the renderer's input and presentation loop | Valid reference for a consenting renderer. Capture and presentation remain the caller's responsibility |

Swordpdf `ps5-mvfg` also documents stock-cadence LSFG for a specific game on
PS5 Pro. Its in-process design is outside this project's independent route.
Neither that result nor the cooperative broker qualifies a live source or
surface for UFG on the owner's Slim. [MihawkOS graphics contract](https://github.com/mihawk-99/PS5_MihawkOS/blob/main/docs/GRAPHICS_PROCESS_BROKER.md) ·
[Owned Vulkan renderer](https://github.com/Swordpdf/ps5-framegen/blob/main/README.md) ·
[Game-specific release history](https://github.com/Swordpdf/ps5-mvfg/releases)

**First discriminating test once an interface qualifies.** A live source
must let UFG recover advancing original IDs from an owned foreground title.
A programmable surface must visibly advance its own numbered images while
that title retains input and keeps rendering. Qualify either independently.
If both work, collect simultaneous source and display evidence for the same
interval plus a positive marker control in the same capture mode. The test
passes only if the output marker is visible on the display, the producer
continues advancing, and the capture excludes that marker with the positive
control readable. Use the existing Test 043 comparator for the small-marker
case. Timed passthrough and X2 belong after this result. The current native
path remains blocked and no console test is scheduled.

Consolidation passed 55 Python tests (including the five dual-marker
controls), six CTest checks, and five diagnostic shader fixtures on WSL
CPU Vulkan. No native package or PS5 measurement was produced by those checks.
