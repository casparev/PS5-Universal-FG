"""Decode the v0.22 owned-title marker from NV12 and raw BGRA images."""
import argparse
import json
import math
import struct
from pathlib import Path

WIDTH, HEIGHT = 1920, 1080
FRAME_BYTES = WIDTH * HEIGHT * 3 // 2
SOURCE_WIDTH, SOURCE_HEIGHT = 2560, 1440
X, Y, CELL = 1300, 106, 18
KINDS = ("original", "lsfg", "synthetic")
BROKER_HEADER_BYTES = 16384
BROKER_PAGE_BYTES = 8323072
BROKER_MAGIC = 0x50574652
BROKER_HEADER = struct.Struct("<IIIIIiiIQ")


def decode_marker(frame, *, bgra_stride=None, width=WIDTH, height=HEIGHT):
    """Read the marker in fullscreen 1440p or its full-screen 1080p scaling."""
    if bgra_stride is None and (width, height) != (WIDTH, HEIGHT):
        return None
    if bgra_stride is None and len(frame) != FRAME_BYTES:
        return None
    if bgra_stride is not None and (bgra_stride < width * 4 or len(frame) < height * bgra_stride):
        return None

    def luma(x, y):
        if bgra_stride is None:
            return frame[y * WIDTH + x]
        index = y * bgra_stride + 4 * x
        blue, green, red = frame[index:index + 3]
        return (19 * blue + 183 * green + 54 * red) // 256

    bits = []
    for row in range(2):
        cells = []
        for col in range(35):
            x = int((X + (col + 0.5) * CELL) * width / SOURCE_WIDTH)
            y = int((Y + (row + 0.5) * CELL) * height / SOURCE_HEIGHT)
            patch = [luma(x + dx, y + dy)
                     for dy in (-2, 0, 2) for dx in (-2, 0, 2)]
            cells.append((min(patch), max(patch)))
        black, white = cells[:2]
        if black[1] > 55 or white[0] < 195 or white[0] - black[1] < 140:
            return None
        row_bits = []
        for low, high in cells:
            if high <= black[1] + 30:
                row_bits.append(0)
            elif low >= white[0] - 30:
                row_bits.append(1)
            else:
                return None
        bits.append(row_bits)
    kind = bits[0][2] | bits[1][2] << 1
    frame_id = sum(bit << (row * 32 + col)
                   for row in range(2) for col, bit in enumerate(bits[row][3:]))
    if kind >= len(KINDS) or frame_id == 0:
        return None
    return frame_id, KINDS[kind]


class MarkerStats:
    def __init__(self):
        self.records = []
        self.unreadable = 0

    def add(self, sequence, frame, arrival_ns=None, *, bgra_stride=None, width=WIDTH, height=HEIGHT):
        marker = decode_marker(frame, bgra_stride=bgra_stride, width=width, height=height)
        if marker is None:
            self.unreadable += 1
        else:
            frame_id, kind = marker
            self.records.append({"wire_sequence": sequence, "frame_id": frame_id,
                                 "kind": kind, "arrival_ns": arrival_ns})

    def report(self):
        records = self.records
        originals = [r for r in records if r["kind"] == "original"]
        ids = [r["frame_id"] for r in originals]
        changes = sum(b > a for a, b in zip(ids, ids[1:]))
        repeated = sum(b == a for a, b in zip(ids, ids[1:]))
        backward = sum(b < a for a, b in zip(ids, ids[1:]))
        gaps = sum(max(0, b - a - 1) for a, b in zip(ids, ids[1:]))
        span = ((originals[-1]["arrival_ns"] - originals[0]["arrival_ns"]) / 1e9
                if len(originals) >= 2 and all(r["arrival_ns"] is not None for r in originals)
                else 0)
        return {
            "layout": "PPSA99290-v0.22-fullscreen",
            "decoded": len(records), "unreadable": self.unreadable,
            "nonoriginal": len(records) - len(originals),
            "distinct_original_ids": len(set(ids)),
            "adjacent_original_repeats": repeated,
            "backward_original_ids": backward,
            "forward_original_id_gaps": gaps,
            "observed_original_advances_per_second": changes / span if span > 0 else None,
            "records": records,
        }


def report_nv12(stream):
    """Measure marker identity in a local decoded file without inventing timestamps."""
    marker = MarkerStats()
    complete = 0
    while True:
        frame = stream.read(FRAME_BYTES)
        if len(frame) != FRAME_BYTES:
            break
        marker.add(complete, frame)
        complete += 1
    return {
        "input_format": "nv12-1920x1080",
        "transport_valid": complete > 0 and not frame,
        "complete_wire_frames": complete,
        "trailing_bytes": len(frame),
        "source_marker": marker.report(),
    }


def report_broker_pages(pages):
    """Analyze snapshots copied by the broker owner after its sequence check."""
    marker = MarkerStats()
    metadata = []
    for index, page in enumerate(pages):
        if len(page) != BROKER_PAGE_BYTES:
            raise ValueError(f"broker page {index}: unexpected snapshot size")
        magic, sequence, width, height, stride, _, _, frames, time_ns = BROKER_HEADER.unpack_from(page)
        if magic != BROKER_MAGIC or sequence & 1:
            raise ValueError(f"broker page {index}: invalid header or unfinished publication")
        if ((width, height) != (WIDTH, HEIGHT) or stride < width * 4
                or BROKER_HEADER_BYTES + stride * height > len(page)):
            raise ValueError(f"broker page {index}: unsupported full-frame BGRA geometry")
        marker.add(index, memoryview(page)[BROKER_HEADER_BYTES:], bgra_stride=stride)
        metadata.append({"sequence": sequence, "frames": frames, "time_ns": time_ns})
    return {
        "input_format": "ps5-gpu-broker-bgra-snapshot",
        "transport_valid": bool(metadata),
        "complete_wire_frames": len(metadata),
        "broker_page_metadata": metadata,
        "source_marker": marker.report(),
    }


def compare_raw_pair(paths, stride, log_text, session):
    """Verify two raw 1440p BGRA snapshots against an originals-only session."""
    if len(paths) != 2:
        raise ValueError("two raw snapshots required")
    if stride < SOURCE_WIDTH * 4 or stride % 4:
        raise ValueError("unsupported byte stride for 1440p BGRA")
    frame_bytes = stride * SOURCE_HEIGHT
    stats = MarkerStats()
    for index, path in enumerate(paths):
        with path.open("rb") as stream:
            frame = stream.read(frame_bytes + 1)
        if len(frame) != frame_bytes:
            raise ValueError(f"{path.name}: expected exactly {frame_bytes} bytes")
        stats.add(index, frame, bgra_stride=stride, width=SOURCE_WIDTH, height=SOURCE_HEIGHT)
    marker = stats.report()
    report = {"transport_valid": True, "complete_wire_frames": 2, "source_marker": marker}
    result = compare_session(report, log_text, session)
    verified = result["id_correlation"] == "CONSISTENT" and marker["forward_original_id_gaps"] == 0
    result["raw_pair"] = "CONSECUTIVE_ORIGINALS" if verified else "REJECTED"
    result["marker_ids"] = [record["frame_id"] for record in marker["records"]]
    return result


def read_broker_pages(paths):
    for path in paths:
        with path.open("rb") as stream:
            yield stream.read(BROKER_PAGE_BYTES + 1)


def attach_clip_timestamps(report, probe):
    """Associate ffprobe frame timestamps by index after checking the whole clip."""
    frames = probe.get("frames") if isinstance(probe, dict) else None
    if (not report["transport_valid"] or not isinstance(frames, list)
            or len(frames) != report["complete_wire_frames"]):
        raise ValueError("timestamp count must match a complete NV12 file")
    try:
        timestamps = [float(frame["best_effort_timestamp_time"]) for frame in frames]
    except (TypeError, KeyError, ValueError) as exc:
        raise ValueError("each video frame needs a best-effort timestamp in seconds") from exc
    span = timestamps[-1] - timestamps[0]
    if (not all(math.isfinite(value) for value in timestamps) or not math.isfinite(span)
            or any(later <= earlier for earlier, later in zip(timestamps, timestamps[1:]))):
        raise ValueError("video timestamps must be finite and strictly increasing")

    marker = report["source_marker"]
    for record in marker["records"]:
        record["clip_pts_seconds"] = timestamps[record["wire_sequence"]]
    originals = [record for record in marker["records"] if record["kind"] == "original"]
    original_span = originals[-1]["clip_pts_seconds"] - originals[0]["clip_pts_seconds"] if originals else 0
    advances = sum(later["frame_id"] > earlier["frame_id"] for earlier, later in zip(originals, originals[1:]))
    marker["observed_original_advances_per_clip_second"] = (
        advances / original_span if original_span > 0 and not marker["backward_original_ids"] else None
    )
    report["decoded_frames_per_clip_second"] = (len(timestamps) - 1) / span if span > 0 else None


def compare_session(report, log_text, session):
    """Correlate captured IDs with one completed originals-only source segment."""
    marker = report.get("source_marker", {})
    if not isinstance(marker, dict):
        raise ValueError("missing marker report")
    records = marker.get("records", [])
    matches = []
    for line in log_text.splitlines():
        if not line.startswith("UFG_CONTINUOUS_STOP "):
            continue
        fields = dict(part.split("=", 1) for part in line.split()[1:] if "=" in part)
        if fields.get("session") == str(session):
            matches.append(fields)
    if len(matches) != 1:
        raise ValueError("expected exactly one matching completed session")
    fields = matches[0]
    if fields.get("frame_order") != "O" or int(fields["generated"]) != 0:
        raise ValueError("source segment must be originals-only")
    first, last = int(fields["frame_id_first"]), int(fields["frame_id_last"])
    if first < 1 or last < first or last - first + 1 != int(fields["real"]):
        raise ValueError("inconsistent source frame range")
    ids = [r["frame_id"] for r in records if r["kind"] == "original"]
    inside = [i for i in ids if first <= i <= last]
    distinct = sorted(set(inside))
    total_wire = report.get("complete_wire_frames", 0)
    coverage = len(records) / total_wire if total_wire else 0
    consistent = (bool(report.get("transport_valid")) and len(distinct) >= 2
                  and len(inside) == len(records) and len(records) <= total_wire
                  and marker.get("backward_original_ids") == 0)
    return {
        "source_session": session, "source_first_id": first, "source_last_id": last,
        "decoded_fraction": coverage,
        "outside_or_nonoriginal": len(records) - len(inside),
        "distinct_matching_source_ids": len(distinct),
        "missing_within_observed_range": (distinct[-1] - distinct[0] + 1 - len(distinct)
                                          if distinct else None),
        "observed_original_advances_per_second": marker.get("observed_original_advances_per_second"),
        "observed_original_advances_per_clip_second": marker.get("observed_original_advances_per_clip_second"),
        "id_correlation": "CONSISTENT" if consistent else "INSUFFICIENT_OR_INCONSISTENT",
        "hardware_capture_gate": "REQUIRES_VISUAL_AND_CADENCE_REVIEW",
        "hdmi_scanout": "N/A",
    }


def compare_feedback(capture_report, output_report):
    """Look for the dedicated synthetic output IDs in independently acquired input."""
    def markers(report):
        records = report["source_marker"]["records"]
        total = report["complete_wire_frames"]
        if total < len(records):
            raise ValueError("marker count exceeds complete frame count")
        tagged = {record["frame_id"] for record in records if record["kind"] == "synthetic"}
        return tagged, len(records) / total if total else 0

    captured, capture_readable = markers(capture_report)
    displayed, output_readable = markers(output_report)
    matched = sorted(captured & displayed)
    valid = capture_report.get("transport_valid") and output_report.get("transport_valid")
    if matched:
        verdict = "MATCHED_OUTPUT_MARKER"
    elif captured or not displayed or not valid or min(capture_readable, output_readable) < 0.95:
        verdict = "INSUFFICIENT_EVIDENCE"
    else:
        verdict = "NO_MATCH_IN_SUPPLIED_FRAMES"
    return {
        "feedback_marker_result": verdict,
        "matched_output_ids": matched,
        "capture_tagged_ids": len(captured),
        "display_tagged_ids": len(displayed),
        "capture_readable_fraction": capture_readable,
        "display_readable_fraction": output_readable,
        "hardware_separation_gate": "REQUIRES_SYNCHRONIZED_VISUAL_REVIEW",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--source-log", type=Path)
    mode.add_argument("--output-report", type=Path)
    mode.add_argument("--nv12", type=Path, help="local tightly packed 1920x1080 NV12 file")
    mode.add_argument("--broker-page", type=Path, nargs="+", help="local BGRA snapshots copied by the broker owner")
    parser.add_argument("--ffprobe-frames", type=Path, help="per-frame timestamp JSON for the same clip")
    parser.add_argument("--session", type=int)
    parser.add_argument("--raw-pair", type=Path, nargs=2, metavar=("FIRST", "SECOND"),
                        help="two linear 2560x1440 BGRA files to compare with --source-log")
    parser.add_argument("--raw-stride", type=int, help="BGRA row stride in bytes (default: 10240)")
    args = parser.parse_args()
    if (args.source_log is None) != (args.session is None):
        parser.error("--source-log and --session must be supplied together")
    if args.raw_pair and (args.source_log is None or args.report is not None):
        parser.error("--raw-pair requires --source-log and replaces --report")
    if args.raw_stride is not None and not args.raw_pair:
        parser.error("--raw-stride requires --raw-pair")
    if not args.raw_pair and (args.report is None) == (args.nv12 is None and args.broker_page is None):
        parser.error("provide --report for comparison modes or use --nv12 or --broker-page")
    if args.ffprobe_frames and not args.nv12:
        parser.error("--ffprobe-frames requires --nv12")
    try:
        if args.raw_pair:
            stride = args.raw_stride if args.raw_stride is not None else SOURCE_WIDTH * 4
            result = compare_raw_pair(args.raw_pair, stride, args.source_log.read_text(encoding="utf-8"), args.session)
            print(json.dumps(result, indent=2))
            return 0 if result["raw_pair"] == "CONSECUTIVE_ORIGINALS" else 2
        if args.broker_page:
            result = report_broker_pages(read_broker_pages(args.broker_page))
            print(json.dumps(result, indent=2))
            return 0
        if args.nv12:
            with args.nv12.open("rb") as stream:
                result = report_nv12(stream)
            if args.ffprobe_frames:
                attach_clip_timestamps(result, json.loads(args.ffprobe_frames.read_text(encoding="utf-8-sig")))
            print(json.dumps(result, indent=2))
            return 0 if result["transport_valid"] else 2
        report = json.loads(args.report.read_text(encoding="utf-8"))
        if args.output_report:
            result = compare_feedback(report, json.loads(args.output_report.read_text(encoding="utf-8")))
        else:
            result = compare_session(report, args.source_log.read_text(encoding="utf-8"), args.session)
    except (OSError, ValueError, KeyError) as exc:
        parser.exit(2, str(exc) + "\n")
    print(json.dumps(result, indent=2))
    if args.output_report:
        return 0 if result["feedback_marker_result"] == "NO_MATCH_IN_SUPPLIED_FRAMES" else 2
    return 0 if result["id_correlation"] == "CONSISTENT" else 2


if __name__ == "__main__":
    raise SystemExit(main())
