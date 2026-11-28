#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Divestan - procedural textures (PNG, no external libraries).

Creates tileable mud-brick, stone, wood and Persian-carpet textures.
Output: ArtSource/Textures/*.png
"""

import math
import os
import struct
import zlib


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "ArtSource", "Textures")
SIZE = 512


def _hash2(x, y, seed):
    n = (x * 374761393 + y * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) & 0xFFFFFFFF
    n = (n * 1274126177) & 0xFFFFFFFF
    n = (n ^ (n >> 16)) & 0xFFFFFFFF
    return n / 0xFFFFFFFF


def _smooth(t):
    return t * t * (3.0 - 2.0 * t)


def value_noise(x, y, seed):
    xi, yi = int(math.floor(x)), int(math.floor(y))
    xf, yf = x - xi, y - yi
    u, v = _smooth(xf), _smooth(yf)
    a = _hash2(xi, yi, seed)
    b = _hash2(xi + 1, yi, seed)
    c = _hash2(xi, yi + 1, seed)
    d = _hash2(xi + 1, yi + 1, seed)
    return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v


def fbm(x, y, seed=0, octaves=4):
    total = 0.0
    amp = 0.5
    freq = 1.0
    for i in range(octaves):
        total += value_noise(x * freq, y * freq, seed + i * 17) * amp
        amp *= 0.5
        freq *= 2.0
    return total


def write_png(name, pixels):
    """pixels: list of rows, each row a list of (r,g,b) ints."""
    os.makedirs(OUT, exist_ok=True)
    raw = bytearray()
    for row in pixels:
        raw.append(0)
        for (r, g, b) in row:
            raw += bytes((max(0, min(255, int(r))), max(0, min(255, int(g))), max(0, min(255, int(b)))))
    data = zlib.compress(bytes(raw), 9)

    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    png = (b"\x89PNG\r\n\x1a\n" +
           chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)) +
           chunk(b"IDAT", data) +
           chunk(b"IEND", b""))
    path = os.path.join(OUT, name)
    with open(path, "wb") as f:
        f.write(png)
    print(f"  {name:24s} {len(png)/1024:6.1f} KB")


def mud_brick():
    rows = []
    for y in range(SIZE):
        row = []
        brick_h = 64
        brick_w = 128
        row_index = y // brick_h
        offset = (brick_w // 2) if row_index % 2 else 0
        for x in range(SIZE):
            xx = (x + offset) % SIZE
            bx, by = xx % brick_w, y % brick_h
            mortar = bx < 5 or by < 4
            n = fbm(x / 42.0, y / 42.0, 5)
            grain = fbm(x / 7.0, y / 7.0, 9, 3)
            if mortar:
                base = 58 + n * 14
            else:
                tint = _hash2(xx // brick_w, row_index, 3) * 18
                base = 96 + tint + n * 28 + grain * 10
                if grain > 0.72:
                    base *= 0.88
            row.append((base * 1.05, base * 0.83, base * 0.63))
        rows.append(row)
    return rows


def stone():
    rows = []
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            n = fbm(x / 55.0, y / 55.0, 21)
            cracks = fbm(x / 12.0, y / 12.0, 33, 5)
            base = 58 + n * 42
            if cracks > 0.70:
                base *= 0.55
            if cracks < 0.20:
                base *= 1.12
            row.append((base * 0.95, base * 0.96, base * 1.02))
        rows.append(row)
    return rows


def wood():
    rows = []
    plank_w = 86
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            px = x % plank_w
            seam = px < 3
            grain = math.sin((x * 0.14) + fbm(x / 30.0, y / 120.0, 44) * 9.0)
            base = 48 + grain * 12 + fbm(x / 20.0, y / 60.0, 47) * 26
            if seam:
                base *= 0.35
            row.append((base * 1.25, base * 0.86, base * 0.52))
        rows.append(row)
    return rows


def carpet():
    rows = []
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            cx, cy = x - SIZE / 2, y - SIZE / 2
            edge = max(abs(cx), abs(cy))
            n = fbm(x / 22.0, y / 22.0, 77)
            base = (58, 18, 22)  # deep madder red

            # border bands
            if edge > 214:
                base = (22, 20, 38)
            elif edge > 200:
                base = (142, 108, 54)
            elif edge > 186:
                base = (40, 30, 62)

            # central medallion (eight-point star)
            diamond = abs(cx) * 0.82 + abs(cy)
            if diamond < 150 and abs(cx) < 130:
                if diamond < 60:
                    base = (150, 116, 62)
                elif diamond < 74:
                    base = (28, 26, 52)
                elif diamond < 138:
                    base = (92, 26, 30)
            # small corner motifs
            if 130 < abs(cx) < 165 and 130 < abs(cy) < 165:
                if (abs(cx) + abs(cy)) % 42 < 16:
                    base = (168, 136, 78)

            jitter = (n - 0.5) * 22
            row.append((base[0] + jitter, base[1] + jitter * 0.7, base[2] + jitter * 0.6))
        rows.append(row)
    return rows


def main():
    os.makedirs(OUT, exist_ok=True)
    print("Generating Divestan textures:")
    write_png("T_MudBrick.png", mud_brick())
    write_png("T_Stone.png", stone())
    write_png("T_Wood.png", wood())
    write_png("T_Carpet.png", carpet())
    print("Done.")


if __name__ == "__main__":
    main()
