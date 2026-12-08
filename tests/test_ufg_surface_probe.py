import io
import struct
import unittest
import zlib

from tools.ufg_capture_marker import WIDTH
from tools.ufg_surface_probe import (
    X, Y, CELL, COLS, ROWS, analyze, asset_png, attach_timestamps, compare, decode_surface, marker_rows,
)
from test_ufg_capture_marker import fixture


def tagged(source_id, surface_id):
    frame = fixture(source_id)
    for row, bits in enumerate(marker_rows(surface_id)):
        for col, bit in enumerate(bits):
            for y in range(Y + row * CELL, Y + (row + 1) * CELL):
                start = y * WIDTH + X + col * CELL
                frame[start:start + CELL] = bytes([235 if bit else 16]) * CELL
    return frame


def report(*frames):
    return analyze(io.BytesIO(b"".join(frames)))


class SurfaceTests(unittest.TestCase):
    def test_independent_regions_and_malformed(self):
        frame = tagged(11, 0x1234)
        result = report(frame)
        self.assertEqual(result["records"][0]["source_id"], 11)
        self.assertEqual(decode_surface(frame), ("detected", 0x1234))
        for y in range(Y + CELL, Y + 2 * CELL):
            start = y * WIDTH + X + 2 * CELL
            frame[start:start + CELL] = bytes([235]) * CELL
        self.assertEqual(decode_surface(frame), ("malformed", None))
        self.assertEqual(decode_surface(fixture(11)), ("not_detected", None))

    def test_positive_and_negative_controls(self):
        clean = report(fixture(11), fixture(12))
        display = report(tagged(11, 42), tagged(12, 42))
        calibration = report(tagged(1, 42), tagged(2, 42))
        self.assertEqual(compare(clean, display, calibration)["verdict"],
                         "NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES")
        self.assertEqual(compare(display, display, calibration)["verdict"],
                         "MATCHED_SURFACE_MARKER")
        self.assertEqual(compare(clean, display, clean)["verdict"], "INSUFFICIENT_EVIDENCE")
        foreign = report(tagged(11, 43), tagged(12, 43))
        self.assertEqual(compare(foreign, display, calibration)["verdict"], "INSUFFICIENT_EVIDENCE")
        partial = report(fixture(11), b"x")
        self.assertFalse(partial["valid"])
        self.assertEqual(compare(partial, display, calibration)["verdict"], "INSUFFICIENT_EVIDENCE")

    def test_disjoint_or_reordered_original_ids_are_inconclusive(self):
        clean = report(fixture(11), fixture(12))
        calibration = report(tagged(1, 42), tagged(2, 42))
        wrong_interval = report(tagged(21, 42), tagged(22, 42))
        result = compare(clean, wrong_interval, calibration)
        self.assertEqual(result["verdict"], "INSUFFICIENT_EVIDENCE")
        self.assertEqual(result["shared_source_ids"], 0)
        partial = report(tagged(12, 42), tagged(13, 42))
        self.assertEqual(compare(clean, partial, calibration)["verdict"], "INSUFFICIENT_EVIDENCE")
        reverse = report(tagged(12, 42), tagged(11, 42))
        self.assertEqual(compare(clean, reverse, calibration)["verdict"], "INSUFFICIENT_EVIDENCE")
        repeated = report(tagged(11, 42), tagged(11, 42), tagged(12, 42))
        self.assertEqual(compare(clean, repeated, calibration)["verdict"],
                         "NO_MARKER_DETECTED_IN_SUPPLIED_FRAMES")

    def test_pts_measure_observed_transitions_not_refresh(self):
        result = report(tagged(11, 41), tagged(11, 42), tagged(12, 42))
        def probe(*values):
            return {"frames": [{"best_effort_timestamp_time": t} for t in values]}
        for invalid in (probe(0, .02), probe(0, .02, .02), probe(0, .02, "nan")):
            with self.assertRaises(ValueError):
                attach_timestamps(result, invalid)
        attach_timestamps(result, probe(0, .02, .04))
        timing = result["clip_timing"]
        self.assertEqual(timing["decoded_frames_per_clip_second"], 50)
        self.assertEqual(timing["observed_adjacent_surface_transitions"], 1)
        self.assertEqual(timing["observed_adjacent_surface_transitions_per_clip_second"], 25)
        self.assertIsNone(timing["physical_refresh_hz"])

    def test_asset_png_matches_pattern(self):
        png = asset_png(42)
        self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
        size = struct.unpack_from(">I", png, 8)[0]
        self.assertEqual(struct.unpack_from(">II", png, 16), (COLS * CELL, ROWS * CELL))
        offset = 8 + 12 + size
        length = struct.unpack_from(">I", png, offset)[0]
        self.assertEqual(png[offset+4:offset+8], b"IDAT")
        raw = zlib.decompress(png[offset+8:offset+8+length])
        expected = b"".join((b"\x00" + b"".join(bytes([bit*255])*CELL for bit in row))*CELL
                            for row in marker_rows(42))
        self.assertEqual(raw, expected)
        with self.assertRaises(ValueError):
            asset_png(0)
