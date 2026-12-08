# Test 045 — native clip availability (ABANDONED)

**Closed by owner decision. Historical diagnostic only. Do not execute or extend.**

Owner requested withdrawal of upstream question; issue 2 was closed and
title/body replaced with Withdrawn. Permanent deletion unavailable; previous
revision may remain. No further outreach authorized.

Source review: PShare at 45c1cc5f4e220a2328640bd478999edb70ae0cff,
https://github.com/StonedModder/PShare/blob/45c1cc5f4e220a2328640bd478999edb70ae0cff/src/pshare/core/watcher.cpp
waits for unchanged file size and mtime over a settling interval before
handing off media. This shows a finalized-file-oriented workflow, not a
live capture interface. It does NOT prove that files cannot grow while
recording. The PS5 native clip excluded the owner-observed overlay, so
one bounded check of that particular capture path is justified.

The PC agent can use tools/ufg_native_clip_watch.py via the existing
authorized BFpilot read-only directory listing interface. First identify
the exact accessible folder of the owner's new recording using ordinary
gallery access; do not broaden permissions, search unrelated folders or
read hidden temporary buffers. If the directory is not accessible, stop.
No console code or new installation. Do not copy entire growing clips.
Only name/size of MP4/WebM files in the chosen directory are logged locally.
Do not commit private recording filenames or raw logs.

Run from repository root on LAN PC:
    python -m tools.ufg_native_clip_watch "EXACT_OWNER_CAPTURE_FOLDER" --seconds 45 > clip-watch.jsonl
The operator records actual start and stop relative to the monitor epoch,
with baseline before start, one recording only, and samples after stop.
Analyze:
    python -m tools.ufg_native_clip_watch --analyze clip-watch.jsonl --start ACTUAL_START_S --stop ACTUAL_STOP_S

The command only observes metadata. If the new file is first seen after
stop, deprioritize this folder/file route for live capture; this is not a
negative result for all capture APIs. Growth during the recording is only
a candidate for a subsequent authorized decodability/latency test.
No live decoding, source timing, independent surface or LSFG demonstrated.
Avoid further tests on this path if growth is absent or access blocked.

Nine local synthetic unit tests passed (isolated module, not full suite);
CI and hardware remain unverified at commit time. No console access from
cloud. Test 044 programmable independent present remains blocked.

## 045-iPhone owner evidence — 2026-12-08

Received and inspected owner JSON `UFG045_20261208_234748_839809.json`.
SHA-256 computed from actual supplied bytes:
`157704fcf88c9362044aa5eb2bb1c13086bd71bceedc53ddb77fe6e1ee15306b`.
34 samples: 4 baseline (0.000–3.089 s), 20 recording
(13.624–33.099 s), 10 after-stop (41.728–50.959 s).
All files maps empty, no reported request errors; observed request durations
14–22 ms. User-confirmed phase boundaries; gaps unobserved.
Result NO_NEW_FILE_OBSERVED; inconclusive as no positive saved-file control.
Report omits selected directory, so cannot establish exact monitored path.
Before repeating, verify the saved clip exists in Media Gallery and identify
its ordinary authorized accessible folder with a positive control. No
hidden temporary files, broader permissions, or new native build.
No live capture or decodability conclusion. No private raw report committed.
Earlier upstream issue was withdrawn and closed at owner's request;
no further outreach.

## Final decision — ABANDONED

Owner confirmed the clip exists in Media Gallery and that the monitored
folder was the top-level video directory. Ordinary browsing showed nested
title/clip directories, including one with a saved video. The single-folder
monitor had no recursive coverage. Thus the original negative result is
inconclusive about live file availability. No further recursive monitor,
file-tail decoder, or repeat recording is authorized or planned. Even a
positive result would leave compression, storage, decoding and latency
barriers; this route does not directly serve real-time native FG.
This was the cloud agent's own experiment inspired by PShare, not a Codex
proposal. Retain historical evidence only; remove it from active priorities.
The earlier visual exclusion observations remain separate and useful.
Focus on documented authorized direct image-source and presentation
interfaces; no speculative hooks, new standalone tests or external outreach.
