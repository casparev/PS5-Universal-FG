import io
import struct
import unittest
import zlib

from tools.ufg_capture_marker import WIDTH
from tools.ufg_surface_probe import (
    X, Y, CELL, COLS, ROWS, analyze, asset_png, compare, decode_surface, marker_rows,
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
