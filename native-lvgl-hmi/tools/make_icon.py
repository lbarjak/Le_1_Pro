#!/usr/bin/env python3
"""Deterministic stdlib-only generator for the temporary Le 1 Pro LVGL HMI launcher icon.

Original simple dark panel with stacked red/yellow/green indicator bands. No external
artwork/dependencies. Usage: make_icon.py [--check] [--out-dir DIR].
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import zlib

DENSITIES = {
    "mdpi": 48,
    "hdpi": 72,
    "xhdpi": 96,
    "xxhdpi": 144,
    "xxxhdpi": 192,
}


def blend(bg, fg, alpha):
    return tuple((bg[i] * (255 - alpha) + fg[i] * alpha + 127) // 255 for i in range(3)) + (255,)


def rounded_rect_alpha(x, y, x0, y0, x1, y1, radius, size):
    # Return fractional coverage 0..255 for an axis-aligned rounded rectangle.
    if x < x0 - 1 or x >= x1 + 1 or y < y0 - 1 or y >= y1 + 1:
        return 0
    cx = min(max(x + 0.5, x0 + radius), x1 - radius)
    cy = min(max(y + 0.5, y0 + radius), y1 - radius)
    dx = x + 0.5 - cx
    dy = y + 0.5 - cy
    dist2 = dx * dx + dy * dy
    r = float(radius)
    if dist2 <= (r - 0.7) ** 2:
        alpha = 255
    elif dist2 >= (r + 0.7) ** 2:
        alpha = 0
    else:
        alpha = int(max(0, min(255, (r + 0.7 - dist2 ** 0.5) / 1.4 * 255)))
    if x0 <= x + 0.5 <= x1 and y0 <= y + 0.5 <= y1:
        return max(alpha, 255 if dist2 <= (r - 0.7) ** 2 else alpha)
    return alpha


def render(size: int) -> bytes:
    bg = (15, 16, 24)
    border = (210, 216, 232)
    colors = [(226, 38, 38), (238, 204, 36), (38, 190, 72)]
    s = float(size)
    margin = max(2.0, s * 0.08)
    inner_x0, inner_y0, inner_x1, inner_y1 = margin, margin, s - margin, s - margin
    radius = s * 0.16
    gap = s * 0.045
    band_h = (inner_y1 - inner_y0 - 2 * gap - 2 * (s * 0.035)) / 3.0
    rows = []
    for y in range(size):
        row = bytearray([0])  # PNG filter type 0
        for x in range(size):
            a_panel = rounded_rect_alpha(x, y, inner_x0, inner_y0, inner_x1, inner_y1, radius, size)
            pixel = (0, 0, 0, 0)
            if a_panel > 0:
                # outer border ring + dark panel
                a_border = rounded_rect_alpha(x, y, inner_x0, inner_y0, inner_x1, inner_y1, radius, size)
                a_inner = rounded_rect_alpha(x, y, inner_x0 + s * 0.035, inner_y0 + s * 0.035,
                                             inner_x1 - s * 0.035, inner_y1 - s * 0.035,
                                             max(1.0, radius - s * 0.03), size)
                fill = border if a_inner < 255 else bg
                pixel = fill + (255,)
                bx0 = inner_x0 + s * 0.10
                bx1 = inner_x1 - s * 0.10
                for idx, col in enumerate(colors):
                    y0 = inner_y0 + s * 0.035 + idx * (band_h + gap)
                    y1 = y0 + band_h
                    a_band = rounded_rect_alpha(x, y, bx0, y0, bx1, y1, max(1.0, s * 0.055), size)
                    if a_band > 0:
                        # circular indicator on left + band fill; use band rounded rectangle
                        pixel = col + (255,)
                        break
            row.extend(pixel)
        rows.append(bytes(row))
    raw = b"".join(rows)

    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)  # RGBA 8-bit
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")


def png_size(path: str) -> int:
    with open(path, "rb") as f:
        data = f.read(33)
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        return -1
    return struct.unpack(">II", data[16:24])[0]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out-dir", default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "res"))
    args = ap.parse_args()
    for density, size in DENSITIES.items():
        path = os.path.join(args.out_dir, f"mipmap-{density}", "ic_launcher.png")
        expected = render(size)
        if args.check:
            if not os.path.isfile(path):
                print(f"missing icon: {path}", file=sys.stderr)
                return 1
            with open(path, "rb") as f:
                actual = f.read()
            if actual != expected or png_size(path) != size:
                print(f"icon mismatch/regeneration drift: {path}", file=sys.stderr)
                return 1
        else:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(expected)
    return 0


if __name__ == "__main__":
    sys.exit(main())
