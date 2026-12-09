# Test 045 — native clip availability (closed)

**Closed by owner decision.** The monitor and its fixture tests were removed from the active branch. The results below are retained for provenance. The original implementation is in [commit `1fbe1f6`](https://github.com/casparev/PS5-Universal-FG/commit/1fbe1f6).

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

The monitor sampled file names and sizes in a single directory over BFpilot.
It did not inspect video contents or recurse through title directories.
Nine synthetic unit tests passed for the isolated historical implementation.

## 045-iPhone owner evidence — 2026-12-08

Received and inspected owner JSON `UFG045_20261208_234748_839809.json`.
SHA-256 computed from actual supplied bytes:
`157704fcf88c9362044aa5eb2bb1c13086bd71bceedc53ddb77fe6e1ee15306b`.
34 samples: 4 baseline (0.000–3.089 s), 20 recording
(13.624–33.099 s), 10 after-stop (41.728–50.959 s).
All files maps empty, no reported request errors; observed request durations
14–22 ms. User-confirmed phase boundaries; gaps unobserved.
Result `NO_NEW_FILE_OBSERVED`. The report omits the monitored path and the
saved file was absent from the sample, leaving no positive control.
No live capture or decodability conclusion. The private raw report was kept
out of Git.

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
