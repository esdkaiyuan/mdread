#!/usr/bin/env python3
"""Draws the application icon and writes it as a multi-size .ico plus a PNG.

The icon is not a photograph and not a font glyph, so it is computed rather than
loaded: a rounded dark tile with a white M made of four round-capped strokes.
Everything is grey, which is the whole point — the application is black and
white, and an icon with a colour in it would be the one coloured pixel on the
taskbar.

Only the standard library is used. There is no image library in this
repository's tool chain, and adding one to draw six squares would be silly.

Usage:
    python tools/make_icon.py [--out-dir src/MDRead.App/Assets]

Writes MDRead.ico (16, 24, 32, 48, 64, 128, 256) and MDRead.png (256).
"""

import argparse
import pathlib
import struct
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent

# The tile and the glyph, as grey levels. No hue anywhere.
TILE = 0x16
GLYPH = 0xFF

# Geometry in a 256-unit box; every size is the same drawing scaled down.
BOX = 256.0
TILE_INSET = 16.0
TILE_RADIUS = 44.0
STROKE = 26.0
M_POINTS = (
    ((86.0, 86.0), (86.0, 166.0)),    # left stem
    ((86.0, 86.0), (128.0, 138.0)),   # left diagonal
    ((170.0, 86.0), (128.0, 138.0)),  # right diagonal
    ((170.0, 86.0), (170.0, 166.0)),  # right stem
)

# Supersampling per axis. Four is enough for a shape with no fine detail, and
# the cost is quadratic, so a finer grid buys nothing visible.
SAMPLES = 4

ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)


def rounded_box_distance(x: float, y: float) -> float:
    """Signed distance to the tile: negative inside it."""
    half = BOX / 2.0 - TILE_INSET
    radius = TILE_RADIUS
    # Distance to a box with the corner radius taken off, the usual trick for
    # a rounded rectangle.
    dx = abs(x - BOX / 2.0) - (half - radius)
    dy = abs(y - BOX / 2.0) - (half - radius)
    outside = (max(dx, 0.0) ** 2 + max(dy, 0.0) ** 2) ** 0.5
    inside = min(max(dx, dy), 0.0)
    return outside + inside - radius


def segment_distance(x: float, y: float, a, b) -> float:
    """Distance from a point to a line segment."""
    ax, ay = a
    bx, by = b
    vx, vy = bx - ax, by - ay
    wx, wy = x - ax, y - ay
    length = vx * vx + vy * vy
    t = 0.0 if length == 0.0 else max(0.0, min(1.0, (wx * vx + wy * vy) / length))
    px, py = ax + t * vx, ay + t * vy
    return ((x - px) ** 2 + (y - py) ** 2) ** 0.5


def glyph_distance(x: float, y: float) -> float:
    """Signed distance to the M: negative inside a stroke."""
    return min(segment_distance(x, y, a, b) for a, b in M_POINTS) - STROKE / 2.0


def coverage(size: int):
    """Renders the icon at a size, returning RGBA rows as bytes."""
    scale = BOX / size
    step = scale / SAMPLES
    rows = []

    for py in range(size):
        row = bytearray()
        for px in range(size):
            tile_hits = 0
            glyph_hits = 0
            for sy in range(SAMPLES):
                y = (py + (sy + 0.5) / SAMPLES) * scale
                for sx in range(SAMPLES):
                    x = (px + (sx + 0.5) / SAMPLES) * scale
                    if rounded_box_distance(x, y) <= 0.0:
                        tile_hits += 1
                        if glyph_distance(x, y) <= 0.0:
                            glyph_hits += 1

            total = SAMPLES * SAMPLES
            alpha = tile_hits / total
            if alpha == 0.0:
                row += bytes((0, 0, 0, 0))
                continue

            # The glyph sits on the tile, so its share of the covered samples
            # decides how much white shows through.
            white = glyph_hits / tile_hits
            level = round(TILE + (GLYPH - TILE) * white)
            row += bytes((level, level, level, round(alpha * 255)))
        rows.append(bytes(row))

    return rows


def png_chunk(kind: bytes, body: bytes) -> bytes:
    body = kind + body
    return struct.pack(">I", len(body) - 4) + body + struct.pack(">I", zlib.crc32(body))


def encode_png(rows, size: int) -> bytes:
    """Encodes RGBA rows as a PNG."""
    raw = b"".join(b"\x00" + row for row in rows)
    header = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"IDAT", zlib.compress(raw, 9))
        + png_chunk(b"IEND", b"")
    )


def encode_dib(rows, size: int) -> bytes:
    """Encodes RGBA rows as the BMP form an .ico entry uses.

    Small sizes are stored this way rather than as PNG because every Windows
    version that reads .ico files understands it, and the installer icon is
    one of the sizes nobody can afford to have fail to load.
    """
    header = struct.pack(
        "<IiiHHIIiiII",
        40,            # header size
        size,
        size * 2,      # height counts the XOR and the AND mask together
        1,             # planes
        32,            # bits per pixel
        0,             # BI_RGB
        size * size * 4,
        0, 0, 0, 0,
    )

    pixels = bytearray()
    for row in reversed(rows):
        for i in range(0, len(row), 4):
            r, g, b, a = row[i:i + 4]
            pixels += bytes((b, g, r, a))

    # The AND mask says which pixels are transparent. Alpha already carries
    # that, so every bit is zero and the mask is only here to be complete.
    mask_stride = ((size + 31) // 32) * 4
    mask = bytes(mask_stride * size)

    return header + bytes(pixels) + mask


def encode_ico(images) -> bytes:
    """Packs (size, data) pairs into an .ico file."""
    count = len(images)
    out = bytearray(struct.pack("<HHH", 0, 1, count))
    offset = 6 + 16 * count

    for size, data in images:
        out += struct.pack(
            "<BBBBHHII",
            0 if size >= 256 else size,
            0 if size >= 256 else size,
            0, 0, 1, 32, len(data), offset,
        )
        offset += len(data)

    for _, data in images:
        out += data

    return bytes(out)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--out-dir",
        default=str(ROOT / "src" / "MDRead.App" / "Assets"),
        help="where to write MDRead.ico and MDRead.png",
    )
    args = parser.parse_args()

    out_dir = pathlib.Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    images = []
    for size in ICO_SIZES:
        rows = coverage(size)
        # 256 is stored as PNG, which is what Windows expects for the large
        # frame; everything smaller is a BMP for compatibility.
        data = encode_png(rows, size) if size >= 256 else encode_dib(rows, size)
        images.append((size, data))

    (out_dir / "MDRead.ico").write_bytes(encode_ico(images))

    # The window icon is a PNG because Avalonia loads it as a bitmap.
    (out_dir / "MDRead.png").write_bytes(encode_png(coverage(256), 256))

    print(f"wrote {out_dir / 'MDRead.ico'} ({', '.join(str(s) for s in ICO_SIZES)})")
    print(f"wrote {out_dir / 'MDRead.png'} (256)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
