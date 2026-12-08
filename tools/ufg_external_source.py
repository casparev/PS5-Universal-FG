"""Generate the startup frame and prerendered clip for the PS5 test."""
import hashlib
import struct
from pathlib import Path


TITLE = "PPSA99296"
WIDTH, HEIGHT, MARGIN = 2560, 1440, 64
NAME = f"{TITLE}-source.rgba"
CLIP_NAME = f"{TITLE}-clip.rgba"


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


def build_clip():
    width, height, phases = 320, 180, 32
    data = bytearray(b"UFGCLP01")
    for phase in range(phases):
        frame = bytearray(width * height * 4)

        def rectangle(x, y, w, h, color):
            row = bytes((*color, 255)) * w
            for iy in range(y, y + h):
                position = (iy * width + x) * 4
                frame[position:position + len(row)] = row

        for y in range(height):
            shade = y // 6
            rectangle(0, y, width, 1, (24 + shade, 53 + shade, 93 + shade))
        for i in range(10):
            x = 6 + 31*i
            top = 36 + (i*19) % 50
            rectangle(x, top, 24, 127-top, (43, 61+i*3, 83))
            for y in range(top+7, 120, 10):
                rectangle(x+4, y, 5, 5, (245, 196, 126))
                rectangle(x+14, y, 5, 5, (141, 206, 225))
        rectangle(0, 127, width, 53, (30, 36, 44))
        for x in range(10, width-12, 24):
            rectangle(x, 153, 12, 2, (189, 195, 205))
        x = 65 + min(phase, phases-phase)*3
        rectangle(x, 110, 82, 38, (17, 132, 113))
        rectangle(x+6, 116, 68, 13, (125, 219, 205))
        for wheel in (x+10, x+60):
            rectangle(wheel, 143, 13, 9, (14, 23, 31))
        rectangle(151, 92, 12, 74, (100, 103, 113))
        data.extend(frame)
    return data


if __name__ == "__main__":
    directory = Path("build/v028-local/source")
    directory.mkdir(parents=True, exist_ok=True)
    for name, payload in ((NAME, build_source()), (CLIP_NAME, build_clip())):
        destination = directory / name
        with destination.open("xb") as file:
            file.write(payload)
        print(hashlib.sha256(payload).hexdigest(), destination)
