"""Test 034: observe an already-running PSCapture AVS2 stream, without deploying it."""
import argparse
import hashlib
import json
import math
import socket
import struct
import time
from pathlib import Path

from .ufg_capture_marker import MarkerStats

WIDTH, HEIGHT = 1920, 1080
FRAME_BYTES = WIDTH * HEIGHT * 3 // 2
HEADER = struct.Struct("<4sII")


class ProtocolError(Exception):
    pass


class WindowEnd(Exception):
    pass


def read_exact(connection, size, deadline, idle_timeout=3.0):
    data = bytearray(size)
    view = memoryview(data)
    used = 0
    while used < size:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise WindowEnd()
        connection.settimeout(min(remaining, idle_timeout))
        try:
            count = connection.recv_into(view[used:])
        except socket.timeout as exc:
            if time.monotonic() >= deadline:
                raise WindowEnd() from exc
            raise ProtocolError("idle timeout during record") from exc
        if not count:
            raise ProtocolError("peer closed before complete record")
        used += count
    return data


def read_frame(connection, deadline, frame_bytes=FRAME_BYTES):
    magic, sequence, size = HEADER.unpack(read_exact(connection, HEADER.size, deadline))
    if magic != b"AVS2":
        raise ProtocolError("unexpected stream magic")
    if size != frame_bytes:
        raise ProtocolError("unexpected NV12 payload size")
    return sequence, read_exact(connection, size, deadline)


class CaptureStats:
    def __init__(self):
        self.first = self.last = self.previous_sequence = self.previous_hash = None
        self.frames = self.repeats = self.changes = self.missing = 0
        self.sequence_errors = 0
        self.hashes = set()
        self.intervals = []

    def add(self, sequence, payload, arrival_ns):
        if self.last is not None and arrival_ns <= self.last:
            raise ValueError("non-increasing monotonic timestamp")
        digest = hashlib.sha256(payload).hexdigest()
        self.hashes.add(digest)
        if self.last is None:
            self.first = arrival_ns
        else:
            self.intervals.append((arrival_ns - self.last) / 1e6)
            delta = (sequence - self.previous_sequence) & 0xFFFFFFFF
            if delta == 0 or delta >= 0x80000000:
                self.sequence_errors += 1
            elif delta > 1:
                self.missing += delta - 1
            if digest == self.previous_hash:
                self.repeats += 1
            else:
                self.changes += 1
        self.last = arrival_ns
        self.previous_sequence = sequence
        self.previous_hash = digest
        self.frames += 1
        return digest

    def report(self):
        elapsed = (self.last - self.first) / 1e9 if self.frames >= 2 else 0
        intervals = sorted(self.intervals)
        p95 = intervals[math.ceil(0.95 * len(intervals)) - 1] if intervals else None
        return {
            "complete_wire_frames": self.frames,
            "distinct_payload_sha256": len(self.hashes),
            "adjacent_identical_payloads": self.repeats,
            "adjacent_payload_changes": self.changes,
            "sequence_missing": self.missing,
            "sequence_duplicate_or_backward": self.sequence_errors,
            "arrival_span_seconds": elapsed,
            "wire_frames_per_second": (self.frames - 1) / elapsed if elapsed else None,
            "payload_changes_per_second": self.changes / elapsed if elapsed else None,
            "arrival_interval_p95_ms": p95,
            "arrival_interval_max_ms": max(intervals) if intervals else None,
            "source_capture_timestamps": "N/A",
            "unique_source_flips": "N/A",
            "hdmi_scanout": "N/A",
        }


def probe(connection, seconds, max_frames, sample_dir=None, marker_v022=False):
    stats = CaptureStats()
    marker = MarkerStats() if marker_v022 else None
    first_sample = last_sample = None
    deadline = time.monotonic() + seconds
    reason, error = "frame_limit", None
    try:
        while stats.frames < max_frames:
            sequence, payload = read_frame(connection, deadline)
            arrival = time.monotonic_ns()
            digest = stats.add(sequence, payload, arrival)
            if marker is not None:
                marker.add(sequence, payload, arrival)
            if sample_dir is not None:
                last_sample = (sequence, digest, payload)
                if first_sample is None:
                    first_sample = last_sample
    except WindowEnd:
        reason = "duration_limit"
    except (ProtocolError, OSError, ValueError) as exc:
        reason, error = "receive_error", str(exc)

    report = stats.report()
    report.update({
        "test": "034", "protocol": "PSCapture AVS2",
        "width": WIDTH, "height": HEIGHT, "format": "NV12",
        "bytes_per_frame": FRAME_BYTES, "stop_reason": reason, "error": error,
        "transport_valid": error is None and stats.frames >= 2
            and stats.missing == 0 and stats.sequence_errors == 0,
        "hardware_capture_gate": "UNASSESSED",
        "samples": [],
    })
    if marker is not None:
        report["source_marker"] = marker.report()
    if sample_dir is not None and first_sample is not None:
        sample_dir.mkdir(parents=True, exist_ok=False)
        for label, sample in (("first", first_sample), ("last", last_sample)):
            sequence, digest, payload = sample
            name = label + ".nv12"
            with (sample_dir / name).open("xb") as file:
                file.write(payload)
            report["samples"].append({"file": name, "sequence": sequence, "sha256": digest})
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", required=True, help="explicit address of the owned console")
    parser.add_argument("--port", type=int, default=5599)
    parser.add_argument("--seconds", type=float, default=20)
    parser.add_argument("--max-frames", type=int, default=1800)
    parser.add_argument("--samples", type=Path, help="optional NEW local directory for two raw frames")
    parser.add_argument("--marker-v022", action="store_true",
                        help="decode the existing PPSA99290 full-screen frame marker")
    args = parser.parse_args()
    if not (1 <= args.port <= 65535 and 1 <= args.seconds <= 60
            and 2 <= args.max_frames <= 3600):
        parser.error("port, duration or frame bound outside supported range")
    if args.samples is not None and args.samples.exists():
        parser.error("sample directory already exists")
    try:
        with socket.create_connection((args.host, args.port), timeout=3) as connection:
            report = probe(connection, args.seconds, args.max_frames, args.samples, args.marker_v022)
    except OSError as exc:
        print(json.dumps({"test": "034", "transport_valid": False,
                          "hardware_capture_gate": "UNASSESSED", "error": str(exc)}))
        return 2
    print(json.dumps(report, indent=2))
    return 0 if report["transport_valid"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
