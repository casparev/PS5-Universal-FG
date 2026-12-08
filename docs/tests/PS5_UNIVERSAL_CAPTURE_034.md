# Test 034 — Universal Capture: first decisive gate

Status: initial observer CI passed (run 48134243543); marker correlation CI passed
(run 48134750705 at d2866db42061f337b6541941c11c7d0a87d66a55).
Hardware update 2026-12-08: PSCapture initialization FAIL on owner console;
PBS visual compressed capture works; raw/unique-source capture is not proven.
See [Current hardware evidence and separation decision](PS5_AVCAP2_SEPARATION_034B_036A.md).
The PSCapture procedure below is historical and suspended. Do not rerun it. Base: codex/ps5-next-tests at
24df02e9ffd9da3f2c879bfa90ea16ea6a895f46. This is a separate research branch.
Read AGENTS.md first. Do not merge or modify existing native test releases.

## Objective

Verify whether a capture producer independent of an owned foreground homebrew
can provide correct, changing images at a useful cadence on the owner's
PS5 Slim 13.60 Relapse. No LSFG, no ShellUI changes, no game patches,
no graphics or memory budget changes, no automatic deployment or autoload.

The existing 1440p LSFG, VideoOut and owned capture path are reference
controls, not proof of cross-process capture. Tests 029–030 and 033 distinguish
presentation, owned image copies and transport from actual producer access.
Do not spend this phase optimizing the PC clip stream or rebuilding LSFG.

## Upstream and limits

- PSCapture: https://github.com/fstat13/PSCapture/tree/d292d0fbf7434d1aeda50103911e4d2a18266b85
- Public documentation: https://fstat13.github.io/PSCapture/
- Protocol inspected in payload/main.c and pc/pscapture.c at that revision:
  AVS2, 12-byte header, little-endian 32-bit sender counter and payload size,
  followed by 3,110,400 bytes of tightly packed 1920x1080 NV12.
  The counter tracks transmitted records, not original game flips; no source
  timestamp is transmitted. P010 is upstream internal input, not wire format.
- PSCapture is source-available, not an unrestricted open-source dependency.
  https://github.com/fstat13/PSCapture/blob/d292d0fbf7434d1aeda50103911e4d2a18266b85/LICENSE
  Review written permission before reusing its implementation or modifying /
  redistributing its payload within UFG. No upstream code or binary is copied
  here. The original host observer implements only the interoperable wire
  format and does not send commands, deploy payloads or access console memory.
- PSCapture's documented scan-out path may include the final composition.
  Capture of protected material, overlays, native resolution, latency,
  GPU sharing and 4K are not established. Do not bypass protections.

## Run order (shared PC and owner-controlled console)

1. Run the existing host gate, including:
   python -m unittest discover -s tests -p test_ufg_capture_probe.py -v
2. Use only a trusted, authorized, already-running PSCapture instance on the
   owner's console; confirm compatibility and license before any deployment.
   Do not use the upstream installer/autoloader automatically. Coordinate
   manually with the owner. Stop any competing stream client gracefully so
   the observer can be the sole receiver.
3. Launch a previously verified owned homebrew with a moving scene and
   LSFG OFF (originals only); keep its independent frame IDs and logs.
   No commercial game at this gate. First collect a static control, then
   a moving segment of at least 20 seconds, then a repeat. Keep configuration
   constant, no overlay injection. Run from the shared PC:
   python -m tools.ufg_capture_probe --host OWNED_CONSOLE_ADDRESS --seconds 25
   Save JSON locally in the versioned evidence directory. Optionally add
   --samples NEW_LOCAL_DIRECTORY to retain exactly two raw NV12 samples.
   Do not upload captured images without explicit authorization. A local
   rawvideo viewer can open these as 1920x1080 NV12; verify orientation,
   recognizable content, chroma and no visible corruption.
4. Correlate moving content and source marker with the homebrew log.
   If a short capture only provides insufficient evidence, use a single
   bounded diagnostic recording of the owned test pattern under owner control
   to resolve it. A hash change alone does NOT prove a distinct source flip.
   Record transport count, exact distinct hashes, adjacent changes, gaps,
   duplicates, p95/max arrival spacing, source rate if independently known.
   Record any visible ghosting, tearing or distortion. Record console log
   read/conversion timings if the authorized instance exposes them. Arrival
   cadence is not capture cadence or end-to-end latency.
5. Record hardware environment, upstream revision, exact command, report,
   sample hashes, source evidence, observed failures and verdict in this file.
   No hardware PASS from host fixtures or successful connection alone.

## Decision gate

- PASS (initial independent capture): recognizable correct foreground images
  from the owned moving producer; repeatable capture of advancing content
  independently correlated to source evidence; no unexplained corruption or
  wire sequence errors; normal foreground behavior. Compare moving and static
  controls; do not treat compression/noise or repeated packets as new originals.
  Target approximately 30 distinct originals/s for X2; report actual rate.
- PARTIAL: transport and images valid but unique source cadence, correspondence,
  or sustained 30 Hz not established. Determine the first bottleneck only.
- FAIL/BLOCKED: unsupported firmware/environment, source access unavailable,
  license/permission unresolved, instability, invalid or unusable images.
  Stop rather than invent platform APIs, modify other titles, or weaken checks.

The current independent surface and feedback gates are in [Tests 035–036](PS5_SYSTEM_SURFACE_FEEDBACK_035_036.md) and [036-C readiness](PS5_CAPTURE_PATH_COMPARISON_036C.md#pc-readiness-decision). A static surface test is useful when it can distinguish that surface from the PrefBar control. A successful
1080p wire control does not validate local P010, 1440p/4K, source timestamps,
texture sharing, compositor behavior or scanout. Once justified, ask the
upstream author for a permitted local capture-only instrumentation path
without network conversion and without changing producer resources.


## Decisive source-ID control without a native rebuild

Prefer the existing hardware-tested PPSA99290 v0.22 (Test 027), if retained
on the console or in the verified PC packages. Its two-row marker encodes
the full submitted frame ID and kind. Later builds removed the strip, so
do not enable this decoder for them. Do not reinstall or rebuild just for
a static control if the existing build is available. If absent, report
the blocker and recover the verified package before considering a new build.

Keep the producer at full-screen 1440p SDR and use originals-only for the
entire measured moving segment. The optional fixed-coordinate decoder
assumes a full-frame scale to 1920x1080 without crop or letterbox. It checks
black/white reference cells, rejects ambiguous cells and invalid kinds,
and records the decoded ID and wire arrival time. It does not infer a
capture timestamp or automatically correct image geometry. Verify a sample
visually; if the mapping is wrong, stop and diagnose the geometry.

On the shared PC, after the source begins LIVE originals-only:

    python -m tools.ufg_capture_probe --host OWNED_CONSOLE_ADDRESS --seconds 25 --marker-v022 --samples NEW_LOCAL_DIRECTORY > capture034.json

Stop the source with CIRCLE after the receiver completes; collect its
completed log using the existing evidence collector for PPSA99290.
Select the corresponding originals-only session from that single launch:

    python -m tools.ufg_capture_marker --report capture034.json --source-log SOURCE_LOG --session SESSION_NUMBER

Retain both JSON reports with the source log, raw sample hashes and
configuration. Check at least 20 s of valid moving evidence, decoded
fraction (aim >=95%), distinct matching source IDs, gaps and repeats,
original advances per second (aim >=29/s), and image quality. Correlation
must be consistent with a single completed source segment. These are
provisional research gates, not guarantees. A stable repeated marker
despite changing hashes is not a new original. A valid marker alone does
not prove tear-free images, exact acquisition timing or HDMI scanout.
Do not declare hardware PASS without the console and visual evidence.
