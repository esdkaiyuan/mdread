#!/usr/bin/env python3
"""Generate the small widget indicator bitmaps used by light.qss / dark.qss.

Qt style sheets cannot draw a tick, a chevron or a radio dot, so these few
16 px glyphs are shipped as PNG (plus an @2x copy for high-DPI screens).
PNG keeps the styling independent of the SVG image plugin.

Run after changing any glyph:
    python tools/generate_widget_icons.py
"""
from __future__ import annotations

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "resources" / "icons" / "ui"

LIGHT = {
    "chevron": (0x5A, 0x5E, 0x63),
    "chevron-up": (0x5A, 0x5E, 0x63),
    "close": (0x5A, 0x5E, 0x63),
    "check": (0xFF, 0xFF, 0xFF),
    "dash": (0xFF, 0xFF, 0xFF),
    "dot": (0xFF, 0xFF, 0xFF),
}
# On dark chrome the accent fill is a light blue, so marks flip to near-black.
DARK = {
    "chevron": (0xC9, 0xCD, 0xD2),
    "chevron-up": (0xC9, 0xCD, 0xD2),
    "close": (0xC9, 0xCD, 0xD2),
    "check": (0x14, 0x20, 0x2C),
    "dash": (0x14, 0x20, 0x2C),
    "dot": (0x14, 0x20, 0x2C),
}

# Strokes are polylines in a 0..1 box; circles are (cx, cy, r).
GLYPHS = {
    "chevron": [("stroke", [(0.26, 0.40), (0.50, 0.63), (0.74, 0.40)], 0.105)],
    "chevron-up": [("stroke", [(0.26, 0.63), (0.50, 0.40), (0.74, 0.63)], 0.105)],
    "check":   [("stroke", [(0.20, 0.52), (0.41, 0.73), (0.80, 0.28)], 0.115)],
    "dash":    [("stroke", [(0.28, 0.50), (0.72, 0.50)], 0.115)],
    "close":   [("stroke", [(0.31, 0.31), (0.69, 0.69)], 0.095),
                ("stroke", [(0.69, 0.31), (0.31, 0.69)], 0.095)],
    "dot":     [("circle", (0.50, 0.50, 0.215))],
}

SUPERSAMPLE = 8


def _dist_to_segment(px: float, py: float, ax: float, ay: float,
                     bx: float, by: float) -> float:
    dx, dy = bx - ax, by - ay
    length_sq = dx * dx + dy * dy
    if length_sq == 0.0:
        return ((px - ax) ** 2 + (py - ay) ** 2) ** 0.5
    t = ((px - ax) * dx + (py - ay) * dy) / length_sq
    t = max(0.0, min(1.0, t))
    cx, cy = ax + t * dx, ay + t * dy
    return ((px - cx) ** 2 + (py - cy) ** 2) ** 0.5


def coverage(size: int, name: str) -> list[list[float]]:
    """Render the glyph mask at `size` with 8x supersampling."""
    hi = size * SUPERSAMPLE
    mask = [[0.0] * hi for _ in range(hi)]

    for kind, *data in GLYPHS[name]:
        if kind == "stroke":
            points, width = data[0], data[1]
            half = width * hi / 2.0
            segs = [
                (points[i][0] * hi, points[i][1] * hi,
                 points[i + 1][0] * hi, points[i + 1][1] * hi)
                for i in range(len(points) - 1)
            ]
            # Bounds must consider both endpoints: a stroke may run backwards.
            xs = [s[0] for s in segs] + [s[2] for s in segs]
            ys = [s[1] for s in segs] + [s[3] for s in segs]
            x0 = max(0, int(min(xs) - half - 2))
            x1 = min(hi, int(max(xs) + half + 2))
            y0 = max(0, int(min(ys) - half - 2))
            y1 = min(hi, int(max(ys) + half + 2))
            for y in range(y0, y1):
                py = y + 0.5
                row = mask[y]
                for x in range(x0, x1):
                    px = x + 0.5
                    if min(_dist_to_segment(px, py, *s) for s in segs) <= half:
                        row[x] = 1.0
        else:  # circle
            cx, cy, r = data[0]
            cx, cy, r = cx * hi, cy * hi, r * hi
            x0, x1 = max(0, int(cx - r - 2)), min(hi, int(cx + r + 3))
            y0, y1 = max(0, int(cy - r - 2)), min(hi, int(cy + r + 3))
            for y in range(y0, y1):
                py = y + 0.5
                row = mask[y]
                for x in range(x0, x1):
                    if ((x + 0.5 - cx) ** 2 + (py - cy) ** 2) ** 0.5 <= r:
                        row[x] = 1.0

    # Box-filter down to the target size: gives clean anti-aliased edges.
    out: list[list[float]] = []
    area = SUPERSAMPLE * SUPERSAMPLE
    for y in range(size):
        row = []
        for x in range(size):
            total = 0.0
            for j in range(SUPERSAMPLE):
                src = mask[y * SUPERSAMPLE + j]
                base = x * SUPERSAMPLE
                total += sum(src[base:base + SUPERSAMPLE])
            row.append(total / area)
        out.append(row)
    return out


def encode_png(size: int, mask: list[list[float]], rgb: tuple[int, int, int]) -> bytes:
    r, g, b = rgb
    raw = bytearray()
    for row in mask:
        raw.append(0)  # filter type 0
        for alpha in row:
            raw += bytes((r, g, b, int(round(alpha * 255))))
    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n"
            + _chunk(b"IHDR", ihdr)
            + _chunk(b"IDAT", zlib.compress(bytes(raw), 9))
            + _chunk(b"IEND", b""))


def _chunk(tag: bytes, data: bytes) -> bytes:
    return (struct.pack(">I", len(data)) + tag + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    written = 0
    for theme, palette in (("light", LIGHT), ("dark", DARK)):
        for name in GLYPHS:
            for size, suffix in ((16, ""), (32, "@2x")):
                path = OUT_DIR / f"{name}-{theme}{suffix}.png"
                path.write_bytes(encode_png(size, coverage(size, name), palette[name]))
                written += 1
    print(f"generated {written} widget bitmaps in {OUT_DIR.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
