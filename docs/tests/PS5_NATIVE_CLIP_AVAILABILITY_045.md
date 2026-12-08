# Test 045 — native clip availability (read-only PC gate)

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
