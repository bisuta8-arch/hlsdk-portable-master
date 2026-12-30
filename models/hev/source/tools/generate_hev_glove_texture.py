#!/usr/bin/env python3
"""Generate a procedural 256x256 24-bit BMP texture for the HEV glove blockout.

Run from this directory:
    python tools/generate_hev_glove_texture.py
The output is hev_glove.bmp, ready for the GoldSrc StudioMDL QC file.
"""
from pathlib import Path
import struct

W = H = 256
pixels = bytearray(W * H * 3)

def clamp(v):
    return max(0, min(255, int(v)))

def put(x, y, rgb):
    if 0 <= x < W and 0 <= y < H:
        i = (y * W + x) * 3
        pixels[i:i+3] = bytes((rgb[2], rgb[1], rgb[0]))  # BMP stores BGR

def rect(x0, y0, x1, y1, color):
    for y in range(max(0, y0), min(H, y1)):
        for x in range(max(0, x0), min(W, x1)):
            put(x, y, color)

def line(x0, y0, x1, y1, color, width=1):
    dx, dy = abs(x1-x0), abs(y1-y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx-dy
    while True:
        rect(x0-width//2, y0-width//2, x0+(width+1)//2, y0+(width+1)//2, color)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2*err
        if e2 > -dy:
            err -= dy
            x0 += sx
        if e2 < dx:
            err += dx
            y0 += sy

# Base rubberized olive fabric with subtle deterministic grain.
for y in range(H):
    for x in range(W):
        n = ((x * 17 + y * 31 + (x*y) % 19) % 9) - 4
        put(x, y, (clamp(72+n), clamp(78+n), clamp(57+n)))

# Reinforced dorsal armor panels.
rect(18, 18, 238, 94, (46, 54, 43))
rect(22, 22, 234, 90, (91, 99, 72))
rect(28, 28, 228, 84, (69, 78, 58))
line(30, 31, 226, 31, (133, 139, 105), 2)
line(30, 81, 226, 81, (35, 42, 33), 2)

# Central HEV-style amber identification panel.
rect(82, 43, 174, 72, (28, 32, 28))
rect(86, 46, 170, 69, (188, 126, 34))
rect(91, 50, 165, 65, (226, 177, 65))
for x in range(94, 164, 10):
    line(x, 52, x, 63, (90, 67, 35), 1)

# Palm grip field and segmented rubber ribs.
rect(18, 112, 238, 238, (39, 45, 37))
rect(24, 118, 232, 232, (83, 89, 65))
for y in range(132, 225, 12):
    line(36, y, 220, y, (47, 55, 43), 3)
    line(36, y+3, 220, y+3, (111, 116, 82), 1)

# Perimeter seams, stitch marks, and fasteners.
for x in range(30, 228, 12):
    rect(x, 98, x+3, 101, (177, 151, 88))
    rect(x, 242, x+3, 245, (177, 151, 88))
for y in range(34, 80, 9):
    rect(10, y, 14, y+3, (160, 151, 104))
    rect(242, y, 246, y+3, (160, 151, 104))

# Yellow/black caution strip on cuff area.
for x in range(24, 232):
    for y in range(248, 256):
        if ((x + y) // 8) % 2:
            put(x, y, (214, 164, 43))
        else:
            put(x, y, (28, 31, 27))

# A few panel seams and raised reinforcement edges.
line(18, 108, 238, 108, (24, 30, 25), 2)
line(18, 110, 238, 110, (132, 136, 96), 1)
line(42, 124, 42, 226, (132, 136, 96), 1)
line(214, 124, 214, 226, (132, 136, 96), 1)

# Write bottom-up, padded 24-bit BMP.
row_bytes = W * 3
padding = (4 - row_bytes % 4) % 4
image_size = (row_bytes + padding) * H
file_size = 14 + 40 + image_size
with Path("hev_glove.bmp").open("wb") as f:
    f.write(b"BM")
    f.write(struct.pack("<IHHI", file_size, 0, 0, 54))
    f.write(struct.pack("<IIIHHIIIIII", 40, W, H, 1, 24, 0, image_size,
                        2835, 2835, 0, 0))
    pad = bytes(padding)
    for y in range(H-1, -1, -1):
        start = y * row_bytes
        f.write(pixels[start:start+row_bytes])
        f.write(pad)
print("Wrote hev_glove.bmp (256x256, 24-bit RGB).")
