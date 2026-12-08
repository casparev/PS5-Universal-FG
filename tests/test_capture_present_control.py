"""Cooperative two-process frame handoff on the host."""
import multiprocessing
import struct
import sys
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
    verify_window = False

    def run_handoff(self, receive_delay):
        window = None
        if self.verify_window:
            window = WindowsFrameWindow()
            self.addCleanup(window.close)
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
                    rgba = record[HEADER.size:]
                    self.assertEqual(rgba, pixels(sequence))
                    if frames:
                        self.assertGreater(sequence, frames[-1][0])
                        self.assertGreater(timestamp, frames[-1][1])
                    if window is not None:
                        window.show(self, sequence, rgba)
                    frames.append((sequence, timestamp))
                    if receive_delay:
                        time.sleep(receive_delay)
                    conn.send_bytes(ACK.pack(sequence))
                worker.join(3)
                self.assertEqual(worker.exitcode, 0)
                self.assertEqual(produced, FRAMES)
                self.assertEqual(produced, len(frames) + dropped)
                self.assertEqual(frames[0][0], 0)
                sink = "window" if window is not None else "pipe"
                print(f"{sink} delay={receive_delay:.3f}s produced={produced} "
                      f"received={len(frames)} dropped={dropped}", flush=True)
                if window is not None:
                    print("client surface sequence:", *(sequence for sequence, _ in frames),
                          flush=True)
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


class WindowsFrameWindow:
    """Draw to an owned window and sample its client surface via GDI."""

    scale = 4

    def __init__(self):
        import ctypes
        from ctypes import wintypes
        import tkinter as tk

        self.user32 = ctypes.windll.user32
        self.user32.GetDC.argtypes = [wintypes.HWND]
        self.user32.GetDC.restype = wintypes.HDC
        self.user32.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
        self.get_pixel = ctypes.windll.gdi32.GetPixel
        self.get_pixel.argtypes = [wintypes.HDC, ctypes.c_int, ctypes.c_int]
        self.get_pixel.restype = wintypes.DWORD

        self.root = tk.Tk()
        self.root.title("PS5-UFG — Windows frame presentation test")
        self.root.resizable(False, False)
        self.image = tk.Label(self.root, borderwidth=0, highlightthickness=0)
        self.image.pack()
        self.caption = tk.Label(self.root, width=30)
        self.caption.pack()
        self.photo_image = tk.PhotoImage
        # Map and size the window before the producer starts the timed run.
        self.photo = self.photo_image(width=WIDTH * self.scale, height=HEIGHT * self.scale)
        self.image.configure(image=self.photo)
        self.root.update()

    def show(self, test, sequence, rgba):
        rgb = bytearray(WIDTH * HEIGHT * 3)
        for channel in range(3):
            rgb[channel::3] = rgba[channel::4]
        ppm = f"P6\n{WIDTH} {HEIGHT}\n255\n".encode() + rgb
        source = self.photo_image(data=ppm, format="PPM")
        self.photo = source.zoom(self.scale)
        self.image.configure(image=self.photo)
        self.caption.configure(text=f"Frame {sequence:02d}")
        self.root.update()
        test.assertTrue(self.image.winfo_viewable())

        hwnd = self.image.winfo_id()
        dc = self.user32.GetDC(hwnd)
        test.assertTrue(dc, "could not read the window client surface")
        try:
            for x, y in ((5, 5), (WIDTH - 6, HEIGHT - 6)):
                offset = (y * WIDTH + x) * 4
                expected = int.from_bytes(rgba[offset:offset + 3], "little")
                actual = self.get_pixel(dc, x * self.scale + 1, y * self.scale + 1)
                test.assertEqual(actual, expected, f"frame {sequence}, pixel ({x}, {y})")
        finally:
            self.user32.ReleaseDC(hwnd, dc)

    def close(self):
        self.root.destroy()


if __name__ == "__main__":
    if "--window" in sys.argv:
        if sys.platform != "win32":
            sys.exit("--window requires a Windows desktop")
        sys.argv.remove("--window")
        CooperativeHandoff.verify_window = True
    unittest.main()
