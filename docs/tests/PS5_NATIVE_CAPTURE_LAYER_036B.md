# Test 036-B — discriminate native gameplay capture from PBS composition

Date: 2026-12-08. Status: positive owner-reported visual comparison;
raw video and controlled conditions not independently verified. No new
payload, native build or console modification by the agent. Preserve
existing validated titles.

## Owner hardware result — 2026-12-08

The owner reported: "Confermo, nellla registrazione non appare prefbar".
Combined with the earlier PBS screenshot and owner confirmation that
PrefBar was visible on both TV and PBS, this establishes an observed
difference in the two capture behaviors on the owner's environment.
The owner subsequently explicitly confirmed that PrefBar remained active
and visible on the TV throughout native recording. This rules against
simple temporary overlay disappearance according to the owner's observation.
The native clip itself was not supplied; exact title, recording mode,
duration, and simultaneous visibility were not independently checked. No clip hash or cadence measurement available.
Do not claim proof of the capture tap location, raw image access,
live frame access, or exclusion of arbitrary future ImageBox surfaces.

Verdict: positive preliminary separation lead for native recording;
universal capture/present gate still PARTIAL. Continuous visibility has now been confirmed by the owner; do not repeat
that question. Next: investigate documented/authorized live capture interfaces with
matching exclusion behavior and image ownership/synchronization.
Do not repeat PBS/PrefBar tests just to confirm the previous screenshot.

## Why this test is decisive

The owner's PBS stream includes PrefBar and the PS Control Center; see
[034-B / 036-A](PS5_AVCAP2_SEPARATION_034B_036A.md). Ordinary ShellUI
presentation therefore has a feedback risk with that exact capture path.
That observation does not establish that all recording paths capture the
same composition.

New references (external research, not local hardware evidence):
- Sony Share Screen documentation:
  https://www.playstation.com/en-gb/support/games/ps5-share-screen/
  It describes gameplay-only sharing and exclusion of other screens.
  This may be a policy gate rather than a separate image tap.
- PrefBar release discussion:
  https://www.reddit.com/r/PS5_Jailbreak/comments/1xki1pv/release_prefbar_v020_complete_redesign/
  Search result includes a community report that built-in video capture
  does not record the overlay. Full thread could not be retrieved; treat
  this as an unverified lead, not a result or source-level contract.
- Sony local recording documentation:
  https://www.playstation.com/en-us/support/games/capture-ps5-gameplay-screenshots/
  Provides a local, user-controlled comparison without another payload.

## Procedure (owner, phone + console only)

1. Stop PBS through its existing UI, or use a normal restart if needed.
   Do not run competing capture sessions. Keep only the existing PrefBar
   configuration, no new overlay. If unavailable, mark blocked.
2. Open an owned, capture-permitted moving homebrew scene; preferably
   existing v0.22 originals-only. If the official capture feature is not
   supported by this title, report unsupported rather than bypassing it.
3. Confirm PrefBar is actually visible while gameplay is moving. Take a
   native screenshot using Create; optionally observe TV with the phone.
4. Save a short native gameplay video clip (about 10–20 s). Keep PrefBar
   visible during the recorded interval; verify again at the end. Use
   ordinary owner controls, no new installation, no account/PSN dependency.
5. Play the saved clip in Media Gallery. Disable/hide the live PrefBar
   overlay for playback so it cannot be confused with pixels recorded in
   the video. Inspect several frames, including the region where PrefBar
   appeared. If necessary use a separate phone photo of the actual display.
   Do not share private/blocked material.
6. If the clip is missing, black, paused, shows unrelated gameplay, or
   PrefBar visibility during recording was uncertain, mark inconclusive.
   Record the exact title and capture mode, actual outcome and whether the
   screenshot agrees. No inference of raw access, latency, or 60 distinct
   originals per second from this visual test.

## Interpretation

- Valid moving clip excludes PrefBar while the TV showed it: evidence of
  different capture/visibility behavior. Could result from layer selection,
  overlay suppression, or policy. Qualifies a research direction, not a
  callable game-only real-time capture API. Verify on exact target config
  before designing another component.
- Valid clip includes PrefBar: no clean separation demonstrated by this
  native recording mode; do not assume Share Screen uses the same path.
- Screenshot only excludes PrefBar: still-image evidence only, not a
  continuous capture result.

## Parallel source review — no console modifications

- OpenAGC pinned 3c7e8072f0d7684e930454794fd5c02056946d73:
  https://github.com/OpenAGC/OpenAGC/blob/3c7e8072f0d7684e930454794fd5c02056946d73/include/agc_videoout.h
  Interface registers caller-owned direct-memory buffers with main display.
  This is not a documented independently composited overlay or exclusion
  contract. Source implementation includes a firmware-specific registration
  patch; not a candidate to adopt under current constraints.
- PS5 Moonlight research:
  https://github.com/br1cks4t1ts/ps5-moonlight/blob/main/docs/RESEARCH.md
  Describes standalone full-screen presentation from an ordinary payload,
  not verified concurrent presentation with the original foreground game.
  It is not proof of Universal Present; do not take over a game's display
  or alter its resources.
- Hardware video decoding research:
  https://github.com/blackbearreloaded/ps5-hardware-video-decoding-research/blob/main/docs/architecture.md
  https://github.com/blackbearreloaded/ps5-hardware-video-decoding-research/blob/main/docs/codecs-and-resolutions.md
  Indexed documentation reports caller-owned Videodec2 output consumed by
  AGC in the same process, and H.264 controlled decode at 9.405 ms mean
  including flush in a specific workload. Direct source retrieval failed;
  these are provisional leads, not reproduced measurements. AGC pointer
  identity is not Vulkan interop, cross-process sharing, or proof of
  simultaneous encoder/decoder use. No evidence that raw pre-encoding
  surfaces are accessible through PBS. Decode may be a fallback only if
  separation is solved and quality/latency/ownership gates pass.
- Existing in-game frame generation projects (e.g. ps5-mvfg) use an
  integration specific to the game and do not establish the external
  universal path; preserve the owner's no game modifications constraint.

## Architecture invariant

True midpoint interpolation requires two clean originals O[n], O[n+1].
Output must be ordered O[n], G[n,n+1], O[n+1]. A generated frame captured
again cannot be treated as an original. Alternating overlay visibility
alone cannot recover clean originals at arbitrary timing or guarantee
ordered 30-to-60 midpoint interpolation. No speculative temporal masking.
Use source identity, a bounded queue, timestamp provenance, and explicit
resource/sync ownership if an authorized interface is later found.
At 30 fps the source interval is 33.33 ms, at 60 Hz output interval
16.67 ms; interpolation needs a later original and some controlled delay.

## Decision

The local native clip comparison produced a positive owner-reported
result. Investigate the supported capture interface/ownership contract,
not private offsets or guessed layer masks. If no authorized
live source exists, record the universal native route as blocked and
retain cooperative owned-homebrew LSFG. No further TCP/HUD or arbitrary
new payload variants. No new CI or independently verified hardware result
is claimed by this documentation update.
