#!/usr/bin/env python3
"""Read pixels out of a PNG without any third-party library.

Screenshots are evidence, but only if the numbers behind them can be checked.
Looking at a picture tells you a card is "there"; sampling a pixel tells you the
scrim behind it is 40% black and not, say, missing.

Usage:
    python tools/png_probe.py info  <file>
    python tools/png_probe.py pixel <file> <x> <y> [x y ...]
    python tools/png_probe.py row   <file> <y> [step]
    python tools/png_probe.py crop  <file> <out> <x> <y> <w> <h> [scale]
    python tools/png_probe.py chroma <file> [tolerance]
"""

import struct
import sys
import zlib

CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def read_png(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path}: not a PNG")

    pos, idat, palette = 8, bytearray(), None
    width = height = depth = colour = None

    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length

        if kind == b"IHDR":
            width, height, depth, colour, comp, filt, interlace = struct.unpack(">IIBBBBB", body)
            if interlace:
                raise SystemExit("interlaced PNGs are not supported")
            if depth != 8:
                raise SystemExit(f"only 8-bit channels are supported, got {depth}")
        elif kind == b"PLTE":
            palette = body
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break

    channels = CHANNELS[colour]
    stride = width * channels
    raw = zlib.decompress(bytes(idat))

    pixels = bytearray(stride * height)
    prev = bytearray(stride)
    offset = 0

    for y in range(height):
        method = raw[offset]
        offset += 1
        line = bytearray(raw[offset:offset + stride])
        offset += stride

        for i in range(stride):
            a = line[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0

            if method == 1:
                line[i] = (line[i] + a) & 0xFF
            elif method == 2:
                line[i] = (line[i] + b) & 0xFF
            elif method == 3:
                line[i] = (line[i] + (a + b) // 2) & 0xFF
            elif method == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[i] = (line[i] + pred) & 0xFF

        pixels[y * stride:(y + 1) * stride] = line
        prev = line

    return width, height, channels, palette, pixels


def pixel_at(image, x, y):
    width, height, channels, palette, pixels = image
    if not (0 <= x < width and 0 <= y < height):
        raise SystemExit(f"({x}, {y}) is outside {width}x{height}")

    i = (y * width + x) * channels
    if channels == 1 and palette:
        p = pixels[i] * 3
        return tuple(palette[p:p + 3])
    if channels == 1:
        return (pixels[i],) * 3
    if channels == 3:
        return tuple(pixels[i:i + 3])
    return tuple(pixels[i:i + 3])  # ignore alpha for the comparison at hand


def write_png(path, width, height, rgb):
    """Writes a truecolour PNG, one filter byte per row."""
    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)
        raw += rgb[y * stride:(y + 1) * stride]

    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body
                + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    with open(path, "wb") as out:
        out.write(b"\x89PNG\r\n\x1a\n")
        out.write(chunk(b"IHDR", header))
        out.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        out.write(chunk(b"IEND", b""))


def crop(image, x, y, w, h, scale):
    width, height, _, _, _ = image
    w = min(w, width - x)
    h = min(h, height - y)

    out = bytearray()
    for row in range(h):
        line = bytearray()
        for col in range(w):
            r, g, b = pixel_at(image, x + col, y + row)
            line += bytes((r, g, b)) * scale
        out += line * scale

    return w * scale, h * scale, out


def chroma(image, tolerance):
    """Counts pixels that carry a hue.

    A monochrome interface is one where the red, green and blue channels of
    every pixel agree. Two kinds of pixel break that, and they are not equally
    serious:

    * Text drawn with subpixel antialiasing fringes every stroke with its own
      colour, so a line of grey text throws off a rainbow of one-pixel pixels.
      Those are a property of the font rasteriser, not of the palette.
    * A genuinely coloured object — a colour emoji, a blue button — leaves a
      patch of pixels that all lean the same way.

    The two are told apart by looking at a small neighbourhood rather than at
    single pixels. A rasteriser fringe is one pixel tall and alternates
    direction from stroke to stroke, so no two neighbouring pixels of a letter
    lean the same way for long. A coloured object is a field: its pixels lean
    the same way in every direction.
    """
    width, height, channels, palette, pixels = image
    coloured = {}
    histogram = {}

    def signature(r, g, b):
        """Which way this pixel leans: red over green, and green over blue."""
        return (r > g, g > b)

    for y in range(height):
        for x in range(width):
            r, g, b = pixel_at(image, x, y)
            histogram[(r, g, b)] = histogram.get((r, g, b), 0) + 1
            if max(r, g, b) - min(r, g, b) > tolerance:
                coloured[(x, y)] = signature(r, g, b)

    # A pixel belongs to a coloured object when most of its neighbours are
    # coloured too and they all lean the same way.
    objects = set()
    for (x, y), sig in coloured.items():
        same = 0
        near = 0
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dx == 0 and dy == 0:
                    continue
                neighbour = coloured.get((x + dx, y + dy))
                if neighbour is None:
                    continue
                near += 1
                if neighbour == sig:
                    same += 1
        if near >= 4 and same >= 4:
            objects.add((x, y))

    # Group the object pixels into blocks so the report says where they are.
    blocks = {}
    for (x, y) in objects:
        blocks.setdefault((x // 16, y // 16), []).append((x, y))

    patches = []
    for (bx, by), pts in sorted(blocks.items()):
        if len(pts) < 12:
            continue
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        patches.append((min(xs), min(ys), max(xs), max(ys), len(pts)))

    return coloured, histogram, objects, patches


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)

    command, path = argv[1], argv[2]
    image = read_png(path)
    width, height, channels, _, _ = image

    if command == "info":
        print(f"{path}: {width}x{height}, {channels} channel(s)")
        return

    if command == "chroma":
        tolerance = int(argv[3]) if len(argv) > 3 else 2
        coloured, histogram, objects, patches = chroma(image, tolerance)
        total = width * height
        print(f"{path}: {total} pixels, tolerance {tolerance}")
        print(f"  pixels with a hue: {len(coloured)} ({len(coloured) * 100.0 / total:.4f}%)")
        print(f"  pixels in a coloured patch: {len(objects)}")
        print(f"  coloured patches: {len(patches)}")
        for (x0, y0, x1, y1, n) in patches[:20]:
            r, g, b = pixel_at(image, x0, y0)
            print(f"    ({x0},{y0})-({x1},{y1}) = #{r:02X}{g:02X}{b:02X}  {n} px")

        print("  most common saturated colours:")
        saturated = {c: n for c, n in histogram.items() if max(c) - min(c) > tolerance}
        for (r, g, b), count in sorted(saturated.items(), key=lambda kv: -kv[1])[:8]:
            print(f"    #{r:02X}{g:02X}{b:02X} x{count}")

        if "--strict" in argv:
            # A patch of colour on the screen is a colour in the interface.
            # Stray pixels are the font rasteriser and are not counted.
            print(f"  verdict: {'FAIL' if patches else 'PASS'}")
            raise SystemExit(1 if patches else 0)

        return

    if command == "pixel":
        numbers = [int(v) for v in argv[3:]]
        for x, y in zip(numbers[0::2], numbers[1::2]):
            r, g, b = pixel_at(image, x, y)
            print(f"({x},{y}) = #{r:02X}{g:02X}{b:02X}")
        return

    if command == "row":
        y = int(argv[3])
        step = int(argv[4]) if len(argv) > 4 else 40
        for x in range(0, width, step):
            r, g, b = pixel_at(image, x, y)
            print(f"  x={x:4d} #{r:02X}{g:02X}{b:02X}")
        return

    if command == "crop":
        out_path = argv[3]
        x, y, w, h = (int(v) for v in argv[4:8])
        scale = int(argv[8]) if len(argv) > 8 else 1
        cw, ch, rgb = crop(image, x, y, w, h, scale)
        write_png(out_path, cw, ch, rgb)
        print(f"wrote {cw}x{ch} -> {out_path}")
        return

    raise SystemExit(__doc__)


if __name__ == "__main__":
    main(sys.argv)
