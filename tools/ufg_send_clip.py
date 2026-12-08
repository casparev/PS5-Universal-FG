"""Send the owned PC clip to the connected PS5 test title."""
import argparse
import socket
import struct
import time
from pathlib import Path

from .ufg_transfer import PS5_HOST


PORT = 5946
FRAME_BYTES = 320 * 180 * 4
PHASES = 32
HEADER = struct.Struct("!16sII")
ACK = struct.Struct("!I")


def connect(host, port, wait):
    deadline = time.monotonic() + wait
    while True:
        try:
            return socket.create_connection((host, port), timeout=1)
        except OSError:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise
            time.sleep(min(0.5, remaining))


def transmit(connection, key, image, count, fps):
    if len(key) != 16 or len(image) != 8 + PHASES * FRAME_BYTES or image[:8] != b"UFGCLP01":
        raise ValueError("unexpected key or clip format")
    connection.settimeout(4)
    with connection.makefile("rb") as reader:
        started = time.monotonic()
        for serial in range(1, count + 1):
            time.sleep(max(0, started + (serial-1) / fps - time.monotonic()))
            phase = (2 * (serial-1)) % PHASES
            start = 8 + phase * FRAME_BYTES
            connection.sendall(HEADER.pack(key, serial, phase) + image[start:start+FRAME_BYTES])
            receipt = reader.read(ACK.size)
            if len(receipt) != ACK.size or ACK.unpack(receipt)[0] != serial:
                raise RuntimeError(f"invalid or missing confirmation for frame {serial}")
            if serial == 1 or serial % 30 == 0:
                print(f"acknowledged_frames={serial} elapsed_seconds={time.monotonic()-started:.3f}", flush=True)
    print(f"completed_frames={count} elapsed_seconds={time.monotonic()-started:.3f}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = Path("build/v028-local/source")
    parser.add_argument("--clip", type=Path, default=source/"PPSA99296-clip.rgba")
    parser.add_argument("--key", type=Path, default=source/"PPSA99296-stream.key")
    parser.add_argument("--host", default=PS5_HOST)
    parser.add_argument("--port", type=int, default=PORT)
    parser.add_argument("--wait", type=float, default=90)
    parser.add_argument("--frames", type=int, default=600)
    parser.add_argument("--fps", type=int, default=30)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535 or not 1 <= args.frames <= 100000 or not 1 <= args.fps <= 30 or not 0 <= args.wait <= 600:
        parser.error("invalid port, frame count, FPS or wait")
    image = args.clip.read_bytes()
    key = args.key.read_bytes()
    print(f"Waiting for the CLIP PC receiver on port {args.port}.", flush=True)
    with connect(args.host,args.port,args.wait) as connection:
        transmit(connection,key,image,args.frames,args.fps)


if __name__ == "__main__":
    main()
