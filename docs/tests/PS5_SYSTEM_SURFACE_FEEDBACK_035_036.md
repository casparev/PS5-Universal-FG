# Tests 035 and 036 — independent overlay and capture feedback

Status 2026-12-08: owner confirmed PBS captures both Control Center and
PrefBar; PrefBar is visible on the TV as well. ImageBox-specific test not run.
PSCapture failed initialization. See [Current hardware evidence and separation decision](PS5_AVCAP2_SEPARATION_034B_036A.md).
The original PSCapture protocol below is historical; do not execute as written.
Prioritize separation of capture/present. Only revisit ImageBox if it tests
an explicitly distinct layer candidate. No speculative ShellUI implementation.

The owner reported PrefBar visible throughout native recording and absent from the saved clip. Live Stream8 036-C is blocked at readiness. Neither result qualifies the proposed UFG surface. Check the same visible UFG pattern on the display and in the selected capture before 037/038. [Native recording](PS5_NATIVE_CAPTURE_LAYER_036B.md) · [PC readiness decision](PS5_CAPTURE_PATH_COMPARISON_036C.md#pc-readiness-decision)

## Offline UFG output marker control

For a future supported test, keep the producer originals-only with the readable source marker. Use the `synthetic` marker kind on the test surface, with a fresh ID range reserved for that run. Acquire the selected source and the actual display independently over the same interval. Keep the display evidence for the before, during and after intervals and confirm that the marker was clearly visible. Feed the two decoded marker reports from the during interval to the existing host tool.

```text
python -m tools.ufg_capture_marker --report capture-markers.json --output-report display-markers.json
```

Each JSON report uses `complete_wire_frames`, `transport_valid` and `source_marker.records`, with a `kind` and `frame_id` per readable marker. A matching output ID flags potential feedback for visual confirmation. With missing display tags, unidentified capture tags, invalid transport, or less than 95% readable frames on either side, the result stays insufficient. A clean comparison reports no match only in the supplied frames. It still requires synchronized visual review and a verified mapping of the marker region. Host fixtures cover matching, clean and inconclusive cases. The native source and surface are still awaiting a compatible authorized path.

When using exported video, isolate the same interval on both sides and decode it to tightly packed 1920×1080 NV12, preserving the full marker geometry. Strip padding only after confirming the layout. Generate each input report with `python -m tools.ufg_capture_marker --nv12 capture.nv12 > capture-markers.json` and the same command for the display file. The importer keeps a zero-based frame index and flags an empty input or partial final frame. Raw NV12 has no timestamps. Retain the original clips and their presentation timestamps separately for alignment and cadence. Raw frame geometry must be verified before analysis because the format carries no dimension metadata.

For a clip already trimmed to the intended interval and with the verified full-frame geometry, use the same video stream for both commands. The passthrough frame mode preserves each decoded frame instead of converting the cadence to a constant frame rate. [FFmpeg frame modes](https://ffmpeg.org/ffmpeg.html) · [ffprobe per-frame reporting](https://ffmpeg.org/ffprobe.html)

```text
ffmpeg -i capture.mp4 -map 0:v:0 -vf scale=1920:1080 -pix_fmt nv12 -fps_mode passthrough -f rawvideo capture.nv12
ffprobe -v error -select_streams v:0 -show_frames -show_entries frame=best_effort_timestamp_time -of json capture.mp4 > capture-pts.json
python -m tools.ufg_capture_marker --nv12 capture.nv12 --ffprobe-frames capture-pts.json > capture-markers.json
```

The importer requires one finite, strictly increasing timestamp per complete decoded frame. It keeps marker records at their original frame indices even when some markers are unreadable. It reports decoded frames and observed original-ID advances separately per second of clip time. Timestamps from different recordings still need a shared event to establish the common interval. The rates do not measure transport arrival, producer simulation or scanout.

## Critical question

Can an image surface coexist with the independently rendering owned
foreground title, and does the capture tap include that surface? A positive
answer to the second question rules out naive recursive LSFG on that same
capture path; it is not evidence that every capture path includes overlays.

## Source evidence and pinned reference

Reference: PS5 HUD and DualSense Controller Overlay, upstream GPL-3.0
v1.0.0 (tag resolves to commit
f78c966885b1dbf028c9f8599ae82b4e5b2372d5).
- Release: https://github.com/erickdavestech/ps5-hud-dualsense-overlay/releases/tag/v1.0.0
- Published ELF asset digest (GitHub metadata; actual binary not downloaded
  or verified here): SHA-256
  616f67eb96b560992689658cd68d10316ff49f68ec246014a487b545869d9e3e.
- README at pinned commit:
  https://github.com/erickdavestech/ps5-hud-dualsense-overlay/blob/f78c966885b1dbf028c9f8599ae82b4e5b2372d5/README.md
- Renderer at pinned commit:
  https://github.com/erickdavestech/ps5-hud-dualsense-overlay/blob/f78c966885b1dbf028c9f8599ae82b4e5b2372d5/src/ps5/shellui_payload/commonfps_shellui.cpp

Source inspection:
- create_imagebox (lines 1232–1276) creates a managed PUI UI2 ImageBox,
  sets dimensions and position and uses LoadAsync with an image URI.
- make_sprite and widget setters (lines 1420–1460) append image widgets
  and adjust visibility, position, height and opacity.
- README describes Application.Update, a fallback guard, assets staged
  under /Temp, and widget recreation when the game scene changes.
- Upstream reports testing PS5 Slim 13.60 with kstuff-lite, not Relapse.
  It filters foreground titles; support for our owned homebrew is unproven.
- It is a system-process renderer, not a pure public native app interface.
  Do not assume compatibility or safe cleanup. Upstream explicitly warns
  against concurrent overlays from its family and duplicate loads.
- The observed source does not establish a persistent GPU texture import,
  guaranteed render frequency, physical surface resolution, synchronization
  with LSFG or safe coexistence with PSCapture.
- No upstream code or assets are copied. Any future reuse requires license
  review, notices and corresponding source as applicable.

## Gate 035: independent image overlay (capture disabled)

Prerequisites:
- Review AGENTS.md and finish Test 034 hardware capture evidence.
- PC-side agent checks environment, provenance, asset digest and compatibility
  with the owner's existing setup. If unresolved, mark BLOCKED; do not change
  firmware, enabler, security settings or install an autoloader.
- Use only a trusted, owner-approved existing reference configuration.
  No automatic installation, injection or launch. Never load a second
  overlay or alter an existing title. If a third-party component cannot
  safely run on the current environment, stop instead of forcing it.
- Reuse the already verified PPSA99290 v0.22 native title, originals-only.
  No LSFG and no modification to the source producer.

Procedure:
1. Baseline: run the moving title alone for at least 20 s, save its normal
   completed segment log, cadence and VideoOut evidence. Note whether
   controller controls and normal exit work.
2. With the approved reference overlay present and PSCapture inactive,
   observe the foreground title and a clearly visible image sprite
   (controller artwork, not just telemetry text). Verify the scene still
   moves, controls respond and the image is distinct from the producer.
   Collect another completed >=20 s original-only source segment.
3. Confirm normal title close and stable system UI. Verify the sprite
   disappears or lifecycle behavior matches the reference documentation.
   If a normal reboot is needed, the owner decides; never attempt an
   undocumented forced removal or reload. Record failure as evidence.

PASS: independently visible image while the owned title continues
rendering, with stable controls and no material unexplained cadence
regression versus baseline. Record the baseline and measured difference;
do not infer compositor FPS from source cadence. A photo/video of the
actual display or independent observer confirmation is needed to establish
that the image is visible separately from the captured stream. If the
overlay ignores the homebrew, mark BLOCKED for this test configuration.
No commercial title fallback and no forced scene attachment.

## Gate 036: static capture feedback (only after 034 and 035)

Use the same owned title, video mode, reference overlay and PSCapture
version. Check that concurrent use is supported and safe; otherwise mark
BLOCKED, not PASS. No LSFG, custom hooks or dynamic textures.

A. Overlay absent: collect a recognizable baseline in the captured
   NV12 images while the producer displays a stable pattern (a frozen
   results screen is acceptable for this visual comparison, not for FPS).
   Keep the output mode and framing fixed; document the regions used.
B. Overlay present: in the same source condition, confirm independently
   on the TV that the sprite is visible, in a known region of the image.
   Collect the captured image concurrently. If the underlying scene is
   not identical, compare visually distinctive sprite features rather than
   using whole-frame subtraction or interpreting hashes as proof.
C. Repeat A/B using the approved lifecycle and normal owner controls.
   Verify foreground stability and the expected source content each time.
   Keep the two raw samples per run local with their hashes and timestamps.
   Do not collect protected material. Do not rely on a software screenshot
   from the same capture tap to prove the overlay is visible on the TV.

Existing receiver (from PC):

    python -m tools.ufg_capture_probe --host OWNED_CONSOLE_ADDRESS --seconds 10 --samples NEW_LOCAL_DIRECTORY

Run once per condition, with new evidence paths. The optional v0.22 marker
decoder is useful for a moving corroboration segment, not the frozen screen
(which has no measured marker). If samples do not overlap the confirmed
visibility window, repeat a bounded observation or mark inconclusive.

## Decision matrix (do not skip)

| Result | Next action |
| --- | --- |
| 035 PASS, 036 overlay definitely visible in capture | Reject naive closed-loop design with this tap and surface. Seek an authorized producer-only/pre-composition path with the upstream author. Do not integrate LSFG or attempt masking as proof of a clean original. |
| 035 PASS, 036 overlay absent from capture while visibly present on TV and foreground image confirmed | Candidate separation for this configuration only. Repeat with controlled moving owned content before Test 037 animated-surface cadence. |
| 035 or 036 inconclusive (geometry, source mismatch, visibility, timing) | Resolve that specific evidence gap; do not infer absence from an invalid capture. |
| Either test blocked/unstable | Stop this path; preserve known-good baseline and document reason. No speculative hooks or repeated blind payload variants. |

## Evidence report

Fill locally from actual console observations; commit only report,
source/asset hashes, and sanitized results. Keep raw logs and images
local. For each run record firmware/enabler, title and build, upstream
revision, artifact SHA, active components, mode, start/end, source
submission and VideoOut cadence (not HDMI), capture validity, visual
observations, cleanup outcome, and a distinct verdict for each gate.
Record actual overlay visibility and whether the same sprite appears
inside capture, not just generic image similarity.

## Next step only if justified

Test 037: preloaded numbered image alternation and independently observed
presentation cadence. A UI callback counter alone is not physical output.
Test 038: persistent dynamic image update only after the presentation
path and capture feedback have been characterized. No assumption of a
GPU-sharing API, full-screen 4K or 120 Hz. Do not invest in LSFG integration
until capture, independent presentation, feedback and coexistence pass.
