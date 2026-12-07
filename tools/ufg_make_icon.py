#!/usr/bin/env python3
"""Generate an original 512x512 RGB PNG launcher icon for PS5-UFG."""
import argparse
import struct
import zlib
from pathlib import Path


def chunk(kind, data):
    return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff)


def icon_bytes():
    n = 512
    rows = bytearray()
    for y in range(n):
        rows.append(0)
        for x in range(n):
            c = (12 + y//32, 24 + y//24, 42 + y//16)
            for i, (left, color) in enumerate(((54,(89,166,255)), (190,(76,231,173)), (326,(89,166,255)))):
                if left <= x < left+132 and 128 <= y < 376:
                    if x < left+6 or x >= left+126 or y < 134 or y >= 370:
                        c = color
                    elif left+20+i*9 <= x < left+72+i*9 and 208 <= y < 280:
                        c = color
                    else:
                        c = (23,39,61)
            if 54 <= x < 458 and 406 <= y < 414:
                c = (76,231,173)
            rows.extend(c)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB',n,n,8,2,0,0,0)) + chunk(b'IDAT',zlib.compress(rows,9)) + chunk(b'IEND',b'')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    a.output.parent.mkdir(parents=True, exist_ok=True)
    with a.output.open('xb') as f:
        f.write(icon_bytes())
    print('UFG_ICON_OK 512x512 RGB PNG', a.output)


if __name__ == '__main__':
    main()
