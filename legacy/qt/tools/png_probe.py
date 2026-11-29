#!/usr/bin/env python3
"""Minimal PNG reader/writer for inspecting rendered screenshots.

No third-party imaging library is available in this environment, and the
question being asked of the screenshots ("what colour is that strip") does not
need one. Supports 8-bit RGB/RGBA, non-interlaced files, which is what Qt
writes.

Usage:
  png_probe.py info  <file>
  png_probe.py pixel <file> x,y [x,y ...]
  png_probe.py crop  <file> <out> x,y,w,h [scale]
  png_probe.py row   <file> y [step]
"""
import struct
import sys
import zlib


def read_png(path):
    with open(path, "rb") as handle:
        data = handle.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit("not a PNG: %s" % path)

    pos = 8
    width = height = depth = colour = None
    idat = bytearray()
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, colour, _, _, interlace = struct.unpack(
                ">IIBBBBB", body)
            if depth != 8 or colour not in (2, 6) or interlace:
                raise SystemExit("unsupported PNG format")
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break

    channels = 3 if colour == 2 else 4
    raw = zlib.decompress(bytes(idat))
    stride = width * channels
    rows = []
    previous = bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        filter_type = raw[start]
        line = bytearray(raw[start + 1:start + 1 + stride])
        if filter_type == 1:
            for i in range(channels, stride):
                line[i] = (line[i] + line[i - channels]) & 0xFF
        elif filter_type == 2:
            for i in range(stride):
                line[i] = (line[i] + previous[i]) & 0xFF
        elif filter_type == 3:
            for i in range(stride):
                left = line[i - channels] if i >= channels else 0
                line[i] = (line[i] + ((left + previous[i]) >> 1)) & 0xFF
        elif filter_type == 4:
            for i in range(stride):
                a = line[i - channels] if i >= channels else 0
                b = previous[i]
                c = previous[i - channels] if i >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                if pa <= pb and pa <= pc:
                    pred = a
                elif pb <= pc:
                    pred = b
                else:
                    pred = c
                line[i] = (line[i] + pred) & 0xFF
        rows.append(line)
        previous = line
    return width, height, channels, rows


def write_png(path, width, height, rows):
    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body
                + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    raw = bytearray()
    for row in rows:
        raw.append(0)
        raw += row
    with open(path, "wb") as handle:
        handle.write(b"\x89PNG\r\n\x1a\n")
        handle.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height,
                                                8, 2, 0, 0, 0)))
        handle.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        handle.write(chunk(b"IEND", b""))


def pixel(rows, channels, x, y):
    row = rows[y]
    return tuple(row[x * channels:x * channels + 3])


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)
    command, path = argv[1], argv[2]
    width, height, channels, rows = read_png(path)

    if command == "info":
        print("%s %dx%d channels=%d" % (path, width, height, channels))
        return

    if command == "pixel":
        for spec in argv[3:]:
            x, y = (int(v) for v in spec.split(","))
            print("%s #%02X%02X%02X" % (spec, *pixel(rows, channels, x, y)))
        return

    if command == "row":
        y = int(argv[3])
        step = int(argv[4]) if len(argv) > 4 else 10
        seen = []
        for x in range(0, width, step):
            colour = pixel(rows, channels, x, y)
            if not seen or seen[-1][1] != colour:
                seen.append((x, colour))
        for x, colour in seen:
            print("x=%-5d #%02X%02X%02X" % (x, *colour))
        return

    if command == "crop":
        out = argv[3]
        x, y, w, h = (int(v) for v in argv[4].split(","))
        scale = int(argv[5]) if len(argv) > 5 else 1
        cropped = []
        for row_index in range(h):
            source = rows[y + row_index]
            line = bytearray()
            for column in range(w):
                triple = source[(x + column) * channels:(x + column) * channels + 3]
                line += triple * scale
            cropped.extend([line] * scale)
        write_png(out, w * scale, h * scale, cropped)
        print("wrote %s (%dx%d)" % (out, w * scale, h * scale))
        return

    raise SystemExit("unknown command: %s" % command)


if __name__ == "__main__":
    main(sys.argv)
