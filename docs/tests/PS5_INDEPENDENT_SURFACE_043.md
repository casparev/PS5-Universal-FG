# Test 043 — Independent surface qualification

Branch test/independent-surface-043, based on 5aeb905b494185f3c2f4ffa8addedb2234e47bd1.
Separate from Codex's broker work. Read AGENTS.md. No console run, renderer
deployment, or new native build. Preserve all prior titles.

## Readiness decision

Pinned HUD/DualSense Overlay v1.0.0:
https://github.com/erickdavestech/ps5-hud-dualsense-overlay/blob/f78c966885b1dbf028c9f8599ae82b4e5b2372d5/README.md
Reviewed README again: actual image sprites and changing controller artwork,
fixed position/size, tested Slim 13.60 with kstuff-lite only. Uses system UI
hooks, not a public independent presentation API. Warns about duplicate
overlays and unsafe asset loading. No verified Relapse compatibility,
supported arbitrary texture submission, display timing, or coexistence
with another overlay. **BLOCKED** for new renderer deployment. Do not copy
or implement hooks or change system protections. Only an already supported,
authorized existing surface can qualify for hardware tests. No new ELF.

## First implementation: independent evidence regions

Existing v0.22 marker and compare_feedback use one fixed region; a small
overlay needs a different region so original and output markers can coexist.
tools/ufg_surface_probe.py implements a distinct 408x36 pixel marker at
(96,756) in uncropped 1920x1080 normalized coordinates, disjoint from the
v0.22 source marker. Three rows contain black/white references, a fixed
32-bit signature, a nonzero uint32 run ID and its complement. Assets are
opaque grayscale PNGs for host fixtures, not a console installer.
At another display geometry scale both regions consistently and verify the
actual positions before decoding. No inference from crop or unreadable video.

Generate a local reference patch:
    python -m tools.ufg_surface_probe asset 0x43000001 surface.png

For an authorized future surface, collect independently observed display and
capture clips over the same interval. Separately collect a positive control
with the same marker embedded in the owned producer's test imagery or a
controlled capture-permitted fixture. Do not change any existing title.
Decode all three to tightly packed full-frame 1920x1080 NV12, preserving
cadence and verifying geometry, and run:
    python -m tools.ufg_surface_probe compare capture.nv12 display.nv12 calibration.nv12

Requires readable original markers (>=95%, at least two distinct IDs)
in all three streams, >=95% surface detection in display and calibration,
and calibration covering all displayed IDs. No-match is **only**
NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES; synchronized visual review and a
positive control in the same capture mode/geometry are mandatory. A match
indicates potential feedback; malformed markers, unrelated detected IDs,
truncation, inadequate controls are insufficient. Detection cannot prove
physical exclusion under arbitrary cropping/occlusion. Full-screen surfaces
can hide the source marker on the display, so this tool is scoped to small
overlay 043-A/D; full-screen needs a separate producer log/control. No
hardware cadence or latency inferred by this tool.

## Hardware gate order (proposed, all pending)

043-A: existing compatible authorized small image surface over v0.22
originals-only, baseline and active intervals >=20 s, source IDs/log,
controls and normal teardown. No other overlays.
043-B: full-screen surface only after A; source progress independent of
visible source marker, focus, normal exit, no suspension.
043-C: preloaded numbered image alternation only if supported; independent
display observation, low rate first then 30/60, target 60 s; distinguish
UI callbacks from actual visible frames.
043-D: compare actual same surface in native recording and qualified
live capture separately; native clip exclusion alone does not grant live
access. Prefer early static comparison after A before dynamic development.
No new LSFG integration until independent capture, present, non-feedback,
resource coexistence and passthrough are established.

Source research remains parallel: native recording/SceAvCapture, title-bound
live capture, documented resource ownership and timing. Stream8 remains
blocked pending compatible authorized setup. No speculative process access
or renderer modifications. No retries of PSCapture or posix_spawn.

## Evidence alignment and cadence (second increment)

Initial commit 2e6db9a7535d45d7004d82ec30cfb64ee97a30bd passed both
host and PS5 diagnostic jobs:
https://github.com/casparev/PS5-Universal-FG/actions/runs/48173112180
This is not a native surface build or hardware result.

The negative comparison now requires at least two common original IDs,
>=95% common-ID coverage in both clips, >=95% of common original IDs
observed with the surface marker in the display clip, and no backwards
source-ID steps. This rejects disjoint and reordered clips, and tolerates
different duplication rates. An exact common ID is not a global timestamp:
the operator must verify the same completed source session, not merely
similar ID ranges from different launches. These strict thresholds can
return insufficient even for valid captures; never loosen them to force a
PASS. Repeat only to correct the identified evidence gap.

Optional --capture-pts, --display-pts and --calibration-pts accept ffprobe
per-frame best-effort timestamps from the same clips. They report decoded
cadence and adjacent readable surface-ID transitions, not physical refresh.
Repeated IDs do not count as transitions; unreadable intervening frames
do not create a counted transition. Use actual TV recording for independent
display evidence, and calibrate geometry before applying the fixed decoder.
For 043-C, consecutive unique IDs are needed for meaningful transition
measurements. This tool is not a high-speed camera calibration system.

Remaining blocking issue is the real independent surface, not more marker
features. No extra native test or payload is authorized by this increment.

## Alternative surface interface: Kabuki (read-only research)

Pinned upstream stupiditytries/kabuki-ps5
187180b39c5490c1cbc1ed5979bd8d8f9ea6e9a1:
- https://github.com/stupiditytries/kabuki-ps5/blob/187180b39c5490c1cbc1ed5979bd8d8f9ea6e9a1/README.md
- https://github.com/stupiditytries/kabuki-ps5/blob/187180b39c5490c1cbc1ed5979bd8d8f9ea6e9a1/protocol/PROTOCOL.md
- https://github.com/stupiditytries/kabuki-ps5/blob/187180b39c5490c1cbc1ed5979bd8d8f9ea6e9a1/sdk/plugin/kabuki_plugin.h

A documented local provider broker accepts data for template media/list
cards, rather than requiring providers to supply their own renderer.
The protocol explicitly limits updates to 10/s per tile (latest retained).
This could inform a low-rate static artwork experiment if the renderer
were already installed and authorized, but cannot serve as a 60 Hz
full-frame presentation contract. Native plugins run unsandboxed inside
ShellUI; their frame callback and image widget creation do not establish
persistent texture upload, actual display cadence or independent
full-screen presentation. The panel manages controller focus, another
limitation for continuous gameplay. Do not write a native plugin.

The original README reports 13.20 testing, not 13.60. The 13.60-targeted
fork pinned 7778a51f4730fd838fd441555e3715fb9dc139dc explicitly says
its changes have not been confirmed on-console:
https://github.com/kalkleven/kabuki-ps5-13.60/blob/7778a51f4730fd838fd441555e3715fb9dc139dc/README.md
No evidence of Slim 13.60 Relapse compatibility, clean capture,
persistent full-frame display or 60 Hz surface updates. GPL-3.0-or-later.
No new installation, integration code or assets copied.
Verdict: informative provider/renderer separation; not an eligible
hardware candidate now, and reject template protocol for dynamic UFG.

HUD/DualSense remains the stronger image-overlay reference for static
qualification on the same console model/firmware, but its tested
configuration is kstuff-lite, not verified Relapse. No extra hardware
attempt should precede compatibility evidence. Prefer an upstream
maintainer confirmation of supported use and lifecycle, or an already
working supported configuration. Stop speculative builds here.

## 043-A0 — existing image-only reference, before custom renderer work

Second diagnostic commit f65b3ad0d1ac1d560fad157636a4d7b6159071ce:
https://github.com/casparev/PS5-Universal-FG/actions/runs/48173578749
CI completed successfully. No hardware evidence from this run.

Prefer the narrower standalone DualSense Overlay v1.0.1 over the combined
HUD release for an initial static/animated sprite comparison. Its renderer
shows recognizable embedded controller artwork; ordinary input changes the
sprite states. This provides a natural visual discriminator without adding
a renderer, custom asset, privileged code or telemetry sampling.
Release published 2026-10-04. Tag resolves to
e1de419707860a8da01d3604b0b5632771159756.
https://github.com/erickdavestech/ps5-dualsense-overlay/releases/tag/v1.0.1
https://github.com/erickdavestech/ps5-dualsense-overlay/blob/e1de419707860a8da01d3604b0b5632771159756/README.md
Published ELF SHA-256:
3790c590088b275a8d803c7c46394af6c7e0d8ede2546c0507a05a246fbf9747.
Cloud download failed due to DNS; this is release metadata, not an
independently verified binary digest. No binary has been copied into UFG.

Upstream tested CFI-2015 13.60 with kstuff-lite. Relapse is the owner's
entry environment; the precise active homebrew runtime has not been
confirmed. Do not equate firmware match with runtime match. No independent
Relapse-specific compatibility report found. Do not change runtime or
install a new enabler to satisfy this gate. If the owner already uses a
compatible authorized setup, verify upstream provenance and binary locally
and proceed only with a deliberate owner-controlled decision, preserving
normal shutdown and avoiding all competing overlays. Otherwise BLOCKED.

In a compatible existing configuration, observe the existing artwork
over the owned foreground title with PBS and PrefBar inactive. With the
original-only scene moving, vary an ordinary directional or stick input
that visibly changes the artwork; record a short external TV clip and a
native Create-button clip during the same interval. Confirm the artwork
remained visible during recording. Do not use a system menu as the marker.
On playback distinguish live overlay from recorded pixels. Determine:
1. Artwork visible and changes while original producer runs.
2. Same artwork present/absent in saved native gameplay clip.
3. Normal controls and shutdown.
If artwork is not visible on the owned title or runtime compatibility
is uncertain, mark BLOCKED/INCONCLUSIVE. No repeat blind loads.
This visual screen is prior to 043-A/D and does not use the machine-readable
marker (fixed upstream artwork). No proof of 60 Hz updates, dynamic image
upload, full-screen texture, live access or universal presentation.
If native recording excludes the changing image sprites, prioritize an
authorized programmable image surface with that same capture behavior.
If it includes them, reject this particular image surface/native-capture
combination for separation; do not assume all ShellUI widgets behave alike.
No console execution, native build or changes to Codex's branch.

## Runtime clarification — owner report

Owner confirmed PS5 Slim 13.60 Relapse with KStuff-ng, not kstuff-lite.
Exact KStuff-ng release unspecified. This is a new configuration fact,
not confirmation of DualSense Overlay compatibility. Upstream explicitly
states its tested runtime is kstuff-lite. A separate KStuff-ng issue reports
instability on 13.60, with mixed hardware reports; this does not establish
an overlay-specific defect or predict this owner's result:
https://github.com/EchoStretch/kstuff-ng/issues/37
No runtime changes or automatic installation. Test 043-A0 remains BLOCKED
until compatibility is confirmed. Cloud agent cannot reach the local PS5.
If the renderer is already working in a supported configuration, the
owner can compare its visible sprite states with a native recording as
specified above. Otherwise seek maintainer compatibility confirmation.
No hardware result claimed.

## 043-A0 — preliminary owner hardware result

Owner reports completing the DualSense Overlay test and states that the
controller artwork does not appear in the native saved recording. This is
positive preliminary evidence for image-sprite exclusion on the owner's
Slim 13.60 Relapse / KStuff-ng configuration, supplementing the earlier
PrefBar exclusion observation. Owner-reported, not independently verified.
Exact loaded release/digest, foreground title, recording mode/duration,
continuous visibility and sprite response during the saved interval,
normal teardown and the original clip remain unverified. Confirm that
the artwork was visible and reacted to input throughout the recording;
otherwise the comparison is inconclusive. The earlier readiness block
is superseded only for the owner-reported observation, not general runtime
compatibility or programmable surface support.

Next gate: review documented, supported image-surface interfaces for
persistent dynamic updates and safe resource lifetime; qualify a small
independent programmable surface only if an authorized interface exists.
No system-process hook changes, speculative injection, or bypasses.
Use independent display observation and the existing dual-region marker
controls when the surface supports custom imagery. Native recording
exclusion does not establish a live source, 60 Hz presentation, full-screen
output, GPU interop, or non-feedback for any other surface/capture pair.
No deployment or build by the cloud agent. No clip or attachment hashes
claimed. Keep Codex's branch unchanged.

## Owner decision and next gate

PBS/DualSense comparison skipped by owner. Inclusion remains hypothesis. See [Test 044 programmable surface readiness](PS5_PROGRAMMABLE_SURFACE_044.md). No supported API identified yet.
