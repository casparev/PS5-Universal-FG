import socket
import time
import unittest

from tools.ufg_capture_probe import (
    CaptureStats, FRAME_BYTES, HEADER, ProtocolError, WindowEnd, probe, read_frame,
)


class CaptureProbeTests(unittest.TestCase):
    def test_fragmented_header_and_payload(self):
        class Fragmented:
            def __init__(self, data):
                self.data = bytearray(data)

            def settimeout(self, timeout):
                self.timeout = timeout

            def recv_into(self, target):
                count = min(3, len(target), len(self.data))
                target[:count] = self.data[:count]
                del self.data[:count]
                return count

        data = b"abc123"
        wire = HEADER.pack(b"AVS2", 7, len(data)) + data
        self.assertEqual(read_frame(Fragmented(wire), time.monotonic() + 1, len(data)),
                         (7, data))

    def test_invalid_headers_and_truncation(self):
        cases = [
            (HEADER.pack(b"NOPE", 1, 4), "magic"),
            (HEADER.pack(b"AVS2", 1, 1000000000), "size"),
            (HEADER.pack(b"AVS2", 1, 4) + b"x", "closed"),
        ]
        for wire, message in cases:
            with self.subTest(message=message):
                reader, writer = socket.socketpair()
                with reader, writer:
                    writer.sendall(wire)
                    writer.shutdown(socket.SHUT_WR)
                    with self.assertRaisesRegex(ProtocolError, message):
                        read_frame(reader, time.monotonic() + 1, 4)

    def test_expired_deadline(self):
        reader, writer = socket.socketpair()
        with reader, writer:
            with self.assertRaises(WindowEnd):
                read_frame(reader, time.monotonic() - 1, 4)

    def test_content_changes_not_unique_flips(self):
        stats = CaptureStats()
        for i, content in enumerate((b"a", b"a", b"b", b"a")):
            stats.add(i, content, 1_000_000_000 + i * 100_000_000)
        report = stats.report()
        self.assertEqual(report["complete_wire_frames"], 4)
        self.assertEqual(report["distinct_payload_sha256"], 2)
        self.assertEqual(report["adjacent_identical_payloads"], 1)
        self.assertEqual(report["adjacent_payload_changes"], 2)
        self.assertAlmostEqual(report["wire_frames_per_second"], 10)
        self.assertAlmostEqual(report["payload_changes_per_second"], 20 / 3)
        self.assertEqual(report["unique_source_flips"], "N/A")

    def test_gap_duplicate_backward_and_wrap(self):
        stats = CaptureStats()
        for i, serial in enumerate((0xFFFFFFFF, 0, 2, 2, 1)):
            stats.add(serial, b"frame", i + 1)
        self.assertEqual(stats.missing, 1)
        self.assertEqual(stats.sequence_errors, 2)

    def test_empty_and_one_frame_do_not_invent_rates(self):
        stats = CaptureStats()
        self.assertIsNone(stats.report()["wire_frames_per_second"])
        stats.add(10, b"a", 1)
        self.assertIsNone(stats.report()["arrival_interval_p95_ms"])

    def test_eof_is_reported_as_transport_failure(self):
        reader, writer = socket.socketpair()
        with reader, writer:
            writer.shutdown(socket.SHUT_WR)
            report = probe(reader, 1, 2)
        self.assertFalse(report["transport_valid"])
        self.assertEqual(report["stop_reason"], "receive_error")
        self.assertEqual(report["hardware_capture_gate"], "UNASSESSED")

    def test_real_frame_size(self):
        self.assertEqual(FRAME_BYTES, 3110400)


if __name__ == "__main__":
    unittest.main()
