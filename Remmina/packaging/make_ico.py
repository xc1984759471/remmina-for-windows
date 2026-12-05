#!/usr/bin/env python3
"""Build a multi-size Windows .ico from Remmina's PNG icons.

ICO (Vista+) can embed PNG-compressed images directly, so no image library is
needed: we just write the ICONDIR / ICONDIRENTRY headers around the raw PNG
bytes. Run from the repository root.
"""
import os
import struct
import sys

SRC = "data/desktop/{size}x{size}/apps/org.remmina.Remmina.png"
SIZES = [16, 24, 32, 48, 64, 128, 256]
OUT = sys.argv[1] if len(sys.argv) > 1 else "packaging/remmina.ico"

images = []
for s in SIZES:
    p = SRC.format(size=s)
    if not os.path.isfile(p):
        print("skip (missing):", p)
        continue
    with open(p, "rb") as fh:
        data = fh.read()
    # ICONDIRENTRY: width/height byte, 0 means 256
    w = 0 if s == 256 else s
    h = 0 if s == 256 else s
    images.append((w, h, data))
    print("added", s, "x", s, "->", len(data), "bytes")

if not images:
    sys.exit("no PNG icons found")

# ICONDIR: reserved=0, type=1 (icon), count=N
out = bytearray()
out += struct.pack("<HHH", 0, 1, len(images))

# ICONDIRENTRY array (16 bytes each); offsets assigned after the table.
offset = 6 + 16 * len(images)
entries = bytearray()
for w, h, data in images:
    entries += struct.pack(
        "<BBBBHHII",
        w, h,       # width, height
        0,          # color count (0 = >=256)
        0,          # reserved
        1,          # planes
        32,         # bit count
        len(data),  # bytes in resource
        offset,     # image offset
    )
    offset += len(data)
out += entries

# Image data
for _w, _h, data in images:
    out += data

with open(OUT, "wb") as fh:
    fh.write(out)
print("wrote", OUT, "->", len(out), "bytes,", len(images), "images")
