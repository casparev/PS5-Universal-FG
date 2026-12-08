"""Cooperative two-process frame handoff on the host."""
import multiprocessing
import struct
import time
import unittest


WIDTH, HEIGHT = 64, 36
FRAME_BYTES = WIDTH * HEIGHT * 4
FRAMES = 36
PERIOD = 1 / 30
HEADER = struct.Struct("!cQQ")
ACK = struct.Struct("!Q")


def pixels(sequence):
    row = bytes((x + sequence) % 256 for x in range(WIDTH))
    return b"".join(bytes((red, sequence, 73, 255)) for red in row) * HEIGHT


def receive_record(conn, max_length):
    if not conn.poll(4):
        raise TimeoutError("timed out waiting for a record")
    return conn.recv_bytes(max_length)


def acknowledge(conn, expected):
    if ACK.unpack(receive_record(conn, ACK.size))[0] != expected:
        raise ValueError("acknowledgment refers to another frame")


def produce(conn):
    with conn:
        outstanding = None
        dropped = 0
        started = time.monotonic()
        for sequence in range(FRAMES):
            time.sleep(max(0, started + sequence * PERIOD - time.monotonic()))
            if outstanding is not None and conn.poll():
                acknowledge(conn, outstanding)
                outstanding = None
            # One frame in flight. Drop a new sample if the consumer still owns the slot.
            if outstanding is not None:
                dropped += 1
                continue
            conn.send_bytes(HEADER.pack(b"F", sequence, time.monotonic_ns()) + pixels(sequence))
            outstanding = sequence
        if outstanding is not None:
            acknowledge(conn, outstanding)
        conn.send_bytes(HEADER.pack(b"E", FRAMES, dropped))


class CooperativeHandoff(unittest.TestCase):
    def run_handoff(self, receive_delay):
        context = multiprocessing.get_context("spawn")
        conn, producer_conn = context.Pipe()
        with conn, producer_conn:
            worker = context.Process(target=produce, args=(producer_conn,))
            worker.start()
            producer_conn.close()
            try:
                frames = []
                while True:
                    record = receive_record(conn, HEADER.size + FRAME_BYTES)
                    kind, sequence, timestamp = HEADER.unpack_from(record)
                    if kind == b"E":
                        self.assertEqual(len(record), HEADER.size)
                        produced, dropped = sequence, timestamp
                        break
                    self.assertEqual(kind, b"F")
                    self.assertLess(sequence, FRAMES)
                    self.assertEqual(record[HEADER.size:], pixels(sequence))
                    if frames:
                        self.assertGreater(sequence, frames[-1][0])
                        self.assertGreater(timestamp, frames[-1][1])
                    frames.append((sequence, timestamp))
                    if receive_delay:
                        time.sleep(receive_delay)
                    conn.send_bytes(ACK.pack(sequence))
                worker.join(3)
                self.assertEqual(worker.exitcode, 0)
                self.assertEqual(produced, FRAMES)
                self.assertEqual(produced, len(frames) + dropped)
                self.assertEqual(frames[0][0], 0)
                print(f"pipe delay={receive_delay:.3f}s produced={produced} "
                      f"received={len(frames)} dropped={dropped}", flush=True)
                return frames, dropped
            finally:
                if worker.is_alive():
                    worker.terminate()
                    worker.join()
                worker.close()

    def test_normal_receiver(self):
        frames, _ = self.run_handoff(0)
        self.assertGreaterEqual(len(frames), FRAMES - 3)

    def test_slow_receiver(self):
        frames, dropped = self.run_handoff(0.08)
        self.assertGreater(dropped, 0)
        self.assertGreater(len(frames), 2)
        self.assertGreaterEqual(frames[-1][0], FRAMES - 4)


if __name__ == "__main__":
    unittest.main()
