"""Generate the frame for the PC-to-PS5 startup test."""
import hashlib
import struct
from pathlib import Path


TITLE = "PPSA99294"
WIDTH, HEIGHT, MARGIN = 2560, 1440, 64
NAME = f"{TITLE}-source.rgba"


def build_source():
    # Margin allows the console to translate the supplied image during LSFG startup.
    xs = range(4096 - MARGIN, 4096 + WIDTH + MARGIN)
    span = [(u, (u // 31) * 37) for u in xs]
    stride = len(span) * 4
    data = bytearray(b"UFGSRC01") + bytearray(stride * HEIGHT)
    pixel = struct.Struct("<BBBB")
    for y in range(HEIGHT):
        tile_y = (y // 27) * 59
        at = 8 + y * stride
        for u, tile_x in span:
            tile = tile_x + tile_y
            pixel.pack_into(data, at, (tile + 2*u + y) & 255,
                            (3*tile + u + 2*y) & 255, (7*tile + u + y) & 255, 255)
            at += pixel.size
    return data


if __name__ == "__main__":
    destination = Path("build/v026-local/source") / NAME
    destination.parent.mkdir(parents=True, exist_ok=True)
    payload = build_source()
    with destination.open("xb") as file:
        file.write(payload)
    print(hashlib.sha256(payload).hexdigest(), destination)
