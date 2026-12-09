import io
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.ufg_capture_marker import (
    BROKER_HEADER, BROKER_HEADER_BYTES, BROKER_MAGIC, BROKER_PAGE_BYTES, MarkerStats,
    attach_clip_timestamps, compare_feedback, compare_raw_pair, compare_session, decode_marker,
    report_broker_pages, report_nv12,
)


def fixture(frame_id, kind=0, black=16, white=235):
    """Render the published v0.22 layout at its 1080p scaled positions."""
    width, height = 1920, 1080
    frame = bytearray([90]) * (width * height) + bytearray([128]) * (width * height // 2)
    for row in range(2):
        for col in range(35):
            bit = col if col < 2 else ((kind >> row) & 1 if col == 2
                                       else (frame_id >> (32 * row + col - 3)) & 1)
            x0, x1 = (1300 + col * 18) * 3 // 4, (1300 + (col + 1) * 18) * 3 // 4
            y0, y1 = (106 + row * 18) * 3 // 4, (106 + (row + 1) * 18) * 3 // 4
            for y in range(y0, y1):
                frame[y * width + x0:y * width + x1] = bytes([white if bit else black]) * (x1 - x0)
    return frame


class MarkerTests(unittest.TestCase):
    def test_raw_pair_requires_two_consecutive_originals_in_one_session(self):
        stride = 2560 * 4 + 16
        log = "UFG_CONTINUOUS_STOP session=1 real=4 generated=0 frame_id_first=11 frame_id_last=14 frame_order=O"

        def raw(frame_id, kind=0):
            image = bytearray(stride * 1440)
            for row in range(2):
                for col in range(35):
                    bit = col if col < 2 else ((kind >> row) & 1 if col == 2
                                               else (frame_id >> (32 * row + col - 3)) & 1)
                    pixel = bytes([255 if bit else 0] * 3 + [255])
                    for y in range(106 + row * 18, 106 + (row + 1) * 18):
                        start = y * stride + (1300 + col * 18) * 4
                        image[start:start + 72] = pixel * 18
            return image

        with TemporaryDirectory() as directory:
            first, second = [Path(directory) / f"{index}.bgra" for index in range(2)]
            first.write_bytes(raw(12))
            second.write_bytes(raw(13))
            result = compare_raw_pair([first, second], stride, log, 1)
            self.assertEqual(result["raw_pair"], "CONSECUTIVE_ORIGINALS")
            self.assertEqual(result["marker_ids"], [12, 13])
            self.assertIsNone(result["observed_original_advances_per_second"])
            for frame_id, kind in ((12, 0), (11, 0), (14, 0), (13, 1)):
                with self.subTest(frame_id=frame_id, kind=kind):
                    second.write_bytes(raw(frame_id, kind))
                    self.assertEqual(compare_raw_pair([first, second], stride, log, 1)["raw_pair"], "REJECTED")
            for invalid in (b"short", raw(13) + b"x"):
                second.write_bytes(invalid)
                with self.assertRaisesRegex(ValueError, "expected exactly"):
                    compare_raw_pair([first, second], stride, log, 1)

    def test_broker_snapshot_decodes_padded_bgra_and_rejects_unfinished_pages(self):
        stride = 1920 * 4 + 4
        pixels = fixture(0xBEEF000000000001, kind=2)
        page = bytearray(BROKER_PAGE_BYTES)
        BROKER_HEADER.pack_into(page, 0, BROKER_MAGIC, 2, 1920, 1080, stride, 0, 0, 7, 1200)
        for y in range(1080):
            row = pixels[y * 1920:(y + 1) * 1920]
            start = BROKER_HEADER_BYTES + y * stride
            for channel in range(3):
                page[start + channel:start + 1920 * 4:4] = row

        result = report_broker_pages([page])
        self.assertEqual(result["broker_page_metadata"], [{"sequence": 2, "frames": 7, "time_ns": 1200}])
        record, = result["source_marker"]["records"]
        self.assertEqual((record["frame_id"], record["kind"]), (0xBEEF000000000001, "synthetic"))
        self.assertIsNone(record["arrival_ns"])
        with self.assertRaises(ValueError):
            report_broker_pages([page[:-1]])
        BROKER_HEADER.pack_into(page, 0, BROKER_MAGIC, 3, 1920, 1080, stride, 0, 0, 7, 1200)
        with self.assertRaisesRegex(ValueError, "unfinished"):
            report_broker_pages([page])
        BROKER_HEADER.pack_into(page, 0, BROKER_MAGIC, 4, 1920, 1080, stride * 2, 0, 0, 8, 1300)
        with self.assertRaisesRegex(ValueError, "geometry"):
            report_broker_pages([page])

    def test_clip_timestamps_keep_the_index_of_unreadable_frames(self):
        frames = fixture(11) + bytes(len(fixture(1))) + fixture(11) + fixture(12)
        report = report_nv12(io.BytesIO(frames))

        def probe(*values):
            return {"frames": [{"best_effort_timestamp_time": value} for value in values]}

        for invalid in (probe("0", "0.01"), probe("0", "0.01", "0.01", "0.10"),
                        probe("0", "N/A", "0.03", "0.10")):
            with self.assertRaises(ValueError):
                attach_clip_timestamps(report, invalid)

        attach_clip_timestamps(report, probe("0", "0.01", "0.03", "0.10"))
        self.assertEqual(report["decoded_frames_per_clip_second"], 30)
        marker = report["source_marker"]
        self.assertEqual([frame["clip_pts_seconds"] for frame in marker["records"]], [0, 0.03, 0.10])
        self.assertEqual(marker["observed_original_advances_per_clip_second"], 10)
        self.assertIsNone(marker["observed_original_advances_per_second"])

    def test_nv12_report_counts_frames_without_inventing_timing(self):
        capture = fixture(11) + fixture(12)
        result = report_nv12(io.BytesIO(capture))
        self.assertTrue(result["transport_valid"])
        self.assertEqual(result["complete_wire_frames"], 2)
        self.assertEqual(result["source_marker"]["distinct_original_ids"], 2)
        self.assertIsNone(result["source_marker"]["observed_original_advances_per_second"])
        self.assertEqual(compare_feedback(result, report_nv12(io.BytesIO(fixture(100, kind=2))))
                         ["feedback_marker_result"], "NO_MATCH_IN_SUPPLIED_FRAMES")

        truncated = report_nv12(io.BytesIO(capture + b"incomplete"))
        self.assertFalse(truncated["transport_valid"])
        self.assertEqual(truncated["complete_wire_frames"], 2)
        self.assertEqual(truncated["trailing_bytes"], 10)
        self.assertFalse(report_nv12(io.BytesIO())["transport_valid"])
    def test_feedback_requires_matching_output_identity_and_readable_controls(self):
        def report(*frames):
            stats = MarkerStats()
            for i, frame in enumerate(frames):
                stats.add(i, frame, i + 1)
            return {"transport_valid": True, "complete_wire_frames": len(frames), "source_marker": stats.report()}

        tag = fixture(0xBEEF000000000001, kind=2)
        output = report(tag)
        clean = report(fixture(1))
        self.assertEqual(compare_feedback(clean, output)["feedback_marker_result"], "NO_MATCH_IN_SUPPLIED_FRAMES")
        feedback = compare_feedback(report(fixture(1), tag), output)
        self.assertEqual(feedback["feedback_marker_result"], "MATCHED_OUTPUT_MARKER")
        self.assertEqual(feedback["matched_output_ids"], [0xBEEF000000000001])
        for ambiguous in (report(b"short"), report(fixture(2, kind=2))):
            self.assertEqual(compare_feedback(ambiguous, output)["feedback_marker_result"], "INSUFFICIENT_EVIDENCE")
        self.assertEqual(compare_feedback(clean, clean)["feedback_marker_result"], "INSUFFICIENT_EVIDENCE")
    def test_all_kinds_and_64_bit_identifier(self):
        for k, label in enumerate(("original", "lsfg", "synthetic")):
            for levels in ((16, 235), (0, 255)):
                value = 0x940CAFE0ABC90201
                self.assertEqual(decode_marker(fixture(value, k, *levels)), (value, label))

    def test_invalid_missing_or_ambiguous_marker(self):
        self.assertIsNone(decode_marker(bytes(1920 * 1080 * 3 // 2)))
        self.assertIsNone(decode_marker(fixture(0)))
        self.assertIsNone(decode_marker(fixture(7, 3)))
        frame = fixture(7)
        frame[86 * 1920 + 981] = 120
        self.assertIsNone(decode_marker(frame))
        self.assertIsNone(decode_marker(b"short"))

    def test_correlation_separates_repeated_and_missing_ids(self):
        stats = MarkerStats()
        for i, frame_id in enumerate((101, 101, 102, 104)):
            stats.add(i, fixture(frame_id), 1_000_000_000 + i * 50_000_000)
        marker = stats.report()
        self.assertEqual(marker["adjacent_original_repeats"], 1)
        self.assertEqual(marker["forward_original_id_gaps"], 1)
        report = {"transport_valid": True, "complete_wire_frames": 4, "source_marker": marker}
        log = "UFG_CONTINUOUS_STOP session=2 real=10 generated=0 frame_id_first=100 frame_id_last=109 frame_order=O"
        result = compare_session(report, log, 2)
        self.assertEqual(result["id_correlation"], "CONSISTENT")
        self.assertEqual(result["distinct_matching_source_ids"], 3)
        self.assertEqual(result["missing_within_observed_range"], 1)
        self.assertEqual(result["hardware_capture_gate"], "REQUIRES_VISUAL_AND_CADENCE_REVIEW")
        with self.assertRaises(ValueError):
            compare_session(report, log.replace("frame_order=O", "frame_order=O_L"), 2)
        report["transport_valid"] = False
        self.assertEqual(compare_session(report, log, 2)["id_correlation"],
                         "INSUFFICIENT_OR_INCONSISTENT")

    def test_backward_or_nonoriginal_does_not_correlate(self):
        stats = MarkerStats()
        for i, (frame_id, kind) in enumerate(((103, 0), (102, 0), (104, 1))):
            stats.add(i, fixture(frame_id, kind), i + 1)
        report = {"transport_valid": True, "complete_wire_frames": 3, "source_marker": stats.report()}
        log = "UFG_CONTINUOUS_STOP session=2 real=10 generated=0 frame_id_first=100 frame_id_last=109 frame_order=O"
        self.assertEqual(compare_session(report, log, 2)["id_correlation"],
                         "INSUFFICIENT_OR_INCONSISTENT")


if __name__ == "__main__":
    unittest.main()
