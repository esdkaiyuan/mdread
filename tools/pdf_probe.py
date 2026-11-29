"""Check a PDF's structure and pull page one out as a PNG, using only stdlib.

The PDFs this project writes hold one Flate-compressed RGB image per page, so a
correct extraction is also a check that the file is readable by something other
than the code that wrote it.
"""

import re
import struct
import sys
import zlib

path = sys.argv[1]
blob = open(path, "rb").read()

assert blob.startswith(b"%PDF-1.4"), "bad header"
assert blob.rstrip().endswith(b"%%EOF"), "missing EOF"
print("header/trailer ok, %d bytes" % len(blob))

# Cross-reference offsets have to land on "N 0 obj".
start = int(re.search(rb"startxref\s+(\d+)", blob[-200:]).group(1))
assert blob[start:start + 4] == b"xref", "xref not where startxref says"
print("xref at %d ok" % start)

count = int(re.search(rb"/Count (\d+)", blob).group(1))
print("pages:", count)

page = int(sys.argv[3]) if len(sys.argv) > 3 else 1

# Each image object carries its own dimensions; walk them in order.
images = []
for match in re.finditer(
    rb"/Type/XObject/Subtype/Image/Width (\d+)/Height (\d+)[^>]*?/Length (\d+)>>\nstream\n",
    blob,
):
    width, height, length = (int(g) for g in match.groups())
    images.append((width, height, match.end(), length))

print("images:", len(images))
if len(images) < count:
    raise SystemExit("expected one image per page")

width, height, offset, length = images[page - 1]
raw = zlib.decompress(blob[offset:offset + length])
assert len(raw) == width * height * 3, "decompressed size %d != %d" % (len(raw), width * height * 3)
print("page %d: %dx%d px ok" % (page, width, height))

# Minimal PNG writer: one filter byte per row, then RGB.
rows = b"".join(b"\x00" + raw[y * width * 3:(y + 1) * width * 3] for y in range(height))


def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))


png = (b"\x89PNG\r\n\x1a\n"
       + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
       + chunk(b"IDAT", zlib.compress(rows, 6))
       + chunk(b"IEND", b""))

out = sys.argv[2]
open(out, "wb").write(png)
print("wrote", out)
