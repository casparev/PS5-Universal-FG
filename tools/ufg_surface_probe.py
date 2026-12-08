"""Offline independent-surface marker assets and NV12 evidence (Test 043).

No console access. Assumes verified uncropped 1920x1080 geometry.
"""
import argparse
import json
import math
import struct
import zlib
from pathlib import Path

from tools.ufg_capture_marker import WIDTH, HEIGHT, FRAME_BYTES, decode_marker

X, Y, CELL = 96, 756, 12
COLS, ROWS = 34, 3
MAGIC = 0x55464743
MASK = 0xffffffff


def marker_rows(frame_id):
    if not 1 <= frame_id <= MASK:
        raise ValueError("surface ID must be a nonzero uint32")
    return [[0, 1] + [(word >> i) & 1 for i in range(32)]
            for word in (MAGIC, frame_id, frame_id ^ MASK)]


def asset_png(frame_id):
    """Opaque grayscale PNG patch, to be positioned at X,Y in a reference fixture."""
    width, height = COLS * CELL, ROWS * CELL
    raw = b"".join((b"\x00" + b"".join(bytes([255 * bit]) * CELL for bit in row)) * CELL
                   for row in marker_rows(frame_id))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 0, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def decode_surface(frame):
    """Return (status, ID); not_detected is not proof of optical absence."""
    if len(frame) != FRAME_BYTES:
        return "invalid", None

    def row_word(row):
        cells = []
        for col in range(COLS):
            x = X + col * CELL + CELL // 2
            y = Y + row * CELL + CELL // 2
            patch = [frame[(y + dy) * WIDTH + x + dx]
                     for dy in (-2, 0, 2) for dx in (-2, 0, 2)]
            cells.append((min(patch), max(patch)))
        black, white = cells[:2]
        if black[1] > 55 or white[0] < 195 or white[0] - black[1] < 140:
            return None
        word = 0
        for i, (low, high) in enumerate(cells[2:]):
            if high <= black[1] + 30:
                continue
            if low >= white[0] - 30:
                word |= 1 << i
            else:
                return None
        return word

    if row_word(0) != MAGIC:
        return "not_detected", None
    frame_id, inverse = row_word(1), row_word(2)
    if not frame_id or inverse is None or frame_id ^ inverse != MASK:
        return "malformed", None
    return "detected", frame_id


def analyze(stream):
    """Keep both independent regions for each complete frame."""
    records = []
    while True:
        frame = stream.read(FRAME_BYTES)
        if len(frame) != FRAME_BYTES:
            break
        source = decode_marker(frame)
        status, surface_id = decode_surface(frame)
        records.append({"source_id": source[0] if source and source[1] == "original" else None,
                        "surface_status": status, "surface_id": surface_id})
    return {"valid": bool(records) and not frame, "trailing_bytes": len(frame), "records": records}


def attach_timestamps(report, probe):
    """Attach clip PTS by frame index. These are not source or HDMI timestamps."""
    frames = probe.get("frames") if isinstance(probe, dict) else None
    if not report["valid"] or not isinstance(frames, list) or len(frames) != len(report["records"]):
        raise ValueError("timestamp count must match complete decoded frames")
    try:
        pts = [float(frame["best_effort_timestamp_time"]) for frame in frames]
    except (TypeError, KeyError, ValueError, OverflowError) as exc:
        raise ValueError("finite video timestamps required") from exc
    if (not all(math.isfinite(t) for t in pts)
            or any(b <= a for a, b in zip(pts, pts[1:]))
            or not math.isfinite(pts[-1] - pts[0])):
        raise ValueError("timestamps must be finite and strictly increasing")
    for record, t in zip(report["records"], pts):
        record["clip_pts_seconds"] = t
    span = pts[-1] - pts[0]
    transitions = sum(a["surface_status"] == b["surface_status"] == "detected"
                      and a["surface_id"] != b["surface_id"]
                      for a, b in zip(report["records"], report["records"][1:]))
    report["clip_timing"] = {
        "span_seconds": span,
        "decoded_frames_per_clip_second": (len(pts) - 1) / span if span > 0 else None,
        "observed_adjacent_surface_transitions": transitions,
        "observed_adjacent_surface_transitions_per_clip_second": transitions / span if span > 0 else None,
        "physical_refresh_hz": None,
    }


def compare(capture, display, calibration):
    """Require positive detection control; never assert physical separation."""
    def stats(report):
        records = report["records"]
        total = len(records)
        ids = {r["surface_id"] for r in records if r["surface_status"] == "detected"}
        source_sequence = [r["source_id"] for r in records if r["source_id"] is not None]
        sources = set(source_sequence)
        return {"frames": total, "source_ids": len(sources),
                "backward_source_steps": sum(b < a for a, b in zip(source_sequence, source_sequence[1:])),
                "clip_timing": report.get("clip_timing"),
                "source_readable": sum(r["source_id"] is not None for r in records) / max(total, 1),
                "surface_readable": sum(r["surface_status"] == "detected" for r in records) / max(total, 1),
                "malformed": sum(r["surface_status"] == "malformed" for r in records),
                "ids": sorted(ids)}

    c, d, k = map(stats, (capture, display, calibration))
    # Correlate by producer identity, not clip start time or receiver clock.
    # This still requires the operator to establish a common source session.
    def source_ids(report):
        return {r["source_id"] for r in report["records"] if r["source_id"] is not None}

    c_ids, d_ids = source_ids(capture), source_ids(display)
    common = c_ids & d_ids
    coverage = min(len(common) / max(len(c_ids), 1), len(common) / max(len(d_ids), 1))
    marked_display_ids = {r["source_id"] for r in display["records"]
                          if r["source_id"] is not None and r["surface_status"] == "detected"}
    marked_common = common & marked_display_ids
    marked_coverage = len(marked_common) / max(len(common), 1)
    matched = sorted(set(c["ids"]) & set(d["ids"]))
    if matched:
        verdict = "MATCHED_SURFACE_MARKER"
    elif (not all(r["valid"] for r in (capture, display, calibration))
          or any(s["source_readable"] < .95 or s["source_ids"] < 2
                 or s["backward_source_steps"] for s in (c, d, k))
          or len(common) < 2 or coverage < .95 or marked_coverage < .95
          or d["surface_readable"] < .95 or k["surface_readable"] < .95
          or not set(d["ids"]).issubset(k["ids"]) or c["ids"] or c["malformed"]):
        verdict = "INSUFFICIENT_EVIDENCE"
    else:
        verdict = "NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES"
    return {"verdict": verdict, "matched_ids": matched,
            "shared_source_ids": len(common), "shared_source_coverage": coverage,
            "shared_source_ids_with_display_marker_fraction": marked_coverage,
            "capture": c, "display": d,
            "calibration": k, "hardware_gate": "REQUIRES_SYNCHRONIZED_VISUAL_REVIEW"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="command", required=True)
    asset = subs.add_parser("asset")
    asset.add_argument("id", type=lambda s: int(s, 0))
    asset.add_argument("path", type=Path)
    review = subs.add_parser("compare")
    for name in ("capture", "display", "calibration"):
        review.add_argument(name, type=Path)
        review.add_argument(f"--{name}-pts", type=Path, help="ffprobe per-frame timestamp JSON")
    args = parser.parse_args()
    try:
        if args.command == "asset":
            with args.path.open("xb") as f:
                f.write(asset_png(args.id))
            return 0
        reports = []
        for name in ("capture", "display", "calibration"):
            path = getattr(args, name)
            with path.open("rb") as stream:
                report = analyze(stream)
            pts_path = getattr(args, name + "_pts")
            if pts_path:
                attach_timestamps(report, json.loads(pts_path.read_text(encoding="utf-8-sig")))
            reports.append(report)
        result = compare(*reports)
        print(json.dumps(result, indent=2))
        return 0 if result["verdict"] == "NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES" else 2
    except (OSError, ValueError) as exc:
        parser.exit(2, str(exc) + "\n")


if __name__ == "__main__":
    raise SystemExit(main())
