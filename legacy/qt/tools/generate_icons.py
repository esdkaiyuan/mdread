#!/usr/bin/env python3
"""Generate MDRead's ribbon icon set, app SVG and Windows ICO/PNG.

The ribbon SVGs use a %%COLOR%% placeholder so IconProvider can tint them
for light/dark themes at runtime. Re-run this file after changing any glyph.
No third-party dependencies (stdlib only).
"""
from __future__ import annotations

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICON_DIR = ROOT / "resources" / "icons"
ICO_PATH = ROOT / "installer" / "windows" / "MDRead.ico"

SVG_HEAD = (
    '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" '
    'width="24" height="24" fill="none" stroke="%%COLOR%%" '
    'stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">'
)
SVG_TAIL = "</svg>"


def txt(ch: str, size: int = 15, weight: str = "600", style: str = "normal") -> str:
    return (
        f'<text x="12" y="17.5" text-anchor="middle" fill="%%COLOR%%" stroke="none" '
        f'font-family="Segoe UI, Helvetica, Arial, sans-serif" font-size="{size}" '
        f'font-weight="{weight}" font-style="{style}">{ch}</text>'
    )


def paths(*items: str) -> str:
    return "".join(f'<path d="{d}"/>' for d in items)


MAGNIFIER = (
    "M10.5 4a6.5 6.5 0 1 0 0 13 6.5 6.5 0 0 0 0-13z",
    "M15.5 15.5L21 21",
)

GLYPHS: dict[str, str] = {
    # Home / Clipboard & formatting
    "cut": paths("M7 4l10 16 M17 4L7 20", "M6.5 7a2.5 2.5 0 1 0 0-.01", "M17.5 7a2.5 2.5 0 1 0 0-.01"),
    "copy": paths("M8 8h11a1 1 0 0 1 1 1v11a1 1 0 0 1-1 1H8a1 1 0 0 1-1-1V9a1 1 0 0 1 1-1z", "M5 16H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1h11a1 1 0 0 1 1 1v1"),
    "paste": paths("M8 4h8v4H8z", "M6 6h2 M16 6h2", "M7 8h10v12H7z", "M10 12h4 M10 16h4"),
    "bold": txt("B", 16, "700") + paths("M4 20h16"),
    "italic": txt("I", 16, "700", "italic") + paths("M4 20h16"),
    "strikethrough": txt("S", 14, "600") + paths("M3 12h18"),
    "code": paths("M9 7l-5 5 5 5", "M15 7l5 5-5 5"),
    "heading": txt("H", 15, "700") + paths("M18 7v10 M18 12h2.5"),
    "bullet-list": paths("M9 6h11 M9 12h11 M9 18h11", "M4 6h1 M4 12h1 M4 18h1"),
    "numbered-list": paths("M10 6h10 M10 12h10 M10 18h10")
    + '<text x="3" y="8.5" fill="%%COLOR%%" stroke="none" font-size="7" font-family="Segoe UI, Arial">1</text>'
    + '<text x="3" y="14.5" fill="%%COLOR%%" stroke="none" font-size="7" font-family="Segoe UI, Arial">2</text>'
    + '<text x="3" y="20.5" fill="%%COLOR%%" stroke="none" font-size="7" font-family="Segoe UI, Arial">3</text>',
    "task-list": paths("M3.5 5.5h3v3h-3z M3.5 10.5h3v3h-3z M3.5 15.5h3v3h-3z",
                       "M4.3 7l.8.8 1.5-1.6", "M4.3 12l.8.8 1.5-1.6", "M10 7h10 M10 12h10 M10 17h10"),
    "quote": paths("M4 6v12", "M8 8h12 M8 12h12 M8 16h9"),
    # Insert
    "link": paths("M10 13.5a4 4 0 0 0 6 .5l2-2a4 4 0 0 0-5.7-5.7l-1.1 1.1",
                 "M14 10.5a4 4 0 0 0-6-.5l-2 2A4 4 0 0 0 11.7 17.7l1.1-1.1"),
    "image": paths("M3 5h18v14H3z", "M4 17l5-5 4 4 3-3 4 4", "M8.5 10a1.2 1.2 0 1 0 0-.01"),
    "table": paths("M3 5h18v14H3z", "M3 10h18 M3 15h18 M9 5v14 M15 5v14"),
    "horizontal-rule": paths("M3 12h18", "M5 7h14 M5 17h14"),
    "code-block": paths("M3 5h18v14H3z", "M9 10l-2 2 2 2 M15 10l2 2-2 2"),
    "math": paths("M18 5H7l5.5 7L7 19h11"),
    # View
    "editor": paths("M3 4h18v16H3z", "M6 8h12 M6 12h12 M6 16h8"),
    "preview": paths("M2 12s3.7-6 10-6 10 6 10 6-3.7 6-10 6-10-6-10-6z", "M12 9.5a2.5 2.5 0 1 0 0 5 2.5 2.5 0 0 0 0-5z"),
    "split-horizontal": paths("M3 4h18v16H3z", "M12 4v16"),
    "split-vertical": paths("M3 4h18v16H3z", "M3 12h18"),
    "folder": paths("M3 6a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"),
    "outline": paths("M4 6h16 M4 11h16 M7 16h13 M7 20h13", "M4 16h1 M4 20h1"),
    "find": paths(*MAGNIFIER),
    "find-all": paths(*MAGNIFIER, "M3 5h4 M3 8h3"),
    "zoom-in": paths(*MAGNIFIER, "M10.5 7.5v6 M7.5 10.5h6"),
    "zoom-out": paths(*MAGNIFIER, "M7.5 10.5h6"),
    "zoom-reset": paths(*MAGNIFIER, "M7 10.5h3.5"),
    # Export / Tools
    "export": paths("M12 3v12", "M8 7l4-4 4 4", "M4 15v4a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-4"),
    "print": paths("M6 9V3h12v6", "M6 18H4a2 2 0 0 1-2-2v-5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2",
                   "M6 14h12v7H6z"),
    "language": paths("M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z", "M3 12h18",
                      "M12 3c3 3 3 15 0 18 M12 3c-3 3-3 15 0 18"),
    "settings": paths("M4 7h16 M4 12h16 M4 17h16",
                       "M9 5v4 M15 10v4 M8 15v4"),
    "palette": paths("M12 3a9 9 0 1 0 0 18h1.5a2 2 0 0 0 1.4-3.4 1.8 1.8 0 0 1 1.3-3.1H18a3 3 0 0 0 3-3 9 9 0 0 0-9-8.5z",
                     "M7.5 10h.01 M10 7h.01 M14.5 7.5h.01 M7 14h.01"),
    "word-count": paths("M5 3h11l3 3v15H5z", "M8 9h8 M8 13h8 M8 17h5"),
    "about": paths("M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z", "M12 11v6", "M12 7.5h.01"),
    # Quick access toolbar
    "new": paths("M6 3h8l4 4v14H6z", "M14 3v4h4", "M12 11v6 M9 14h6"),
    "open": paths("M3 6a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v2", "M3 8h18v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z",
                  "M14 12l4 3-4 3"),
    "save": paths("M4 4h13l3 3v13H4z", "M8 4v6h8V4", "M8 20v-6h8v6"),
    "undo": paths("M9 7L4 12l5 5", "M4 12h10a5 5 0 0 1 0 9h-2"),
    "redo": paths("M15 7l5 5-5 5", "M20 12H10a5 5 0 0 0 0 9h2"),
}

BRAND_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">
  <rect x="3" y="3" width="58" height="58" rx="13" fill="#2B579A"/>
  <rect x="3" y="3" width="58" height="58" rx="13" fill="none" stroke="#1E3F6F" stroke-width="1.5"/>
  <path d="M16 45V20h6l10 14 10-14h6v25" fill="none" stroke="#FFFFFF"
        stroke-width="4.6" stroke-linecap="round" stroke-linejoin="round"/>
  <path d="M38 12h14v14" fill="none" stroke="#8FB4E3" stroke-width="3"
        stroke-linecap="round" stroke-linejoin="round"/>
</svg>
"""


def write_svgs() -> list[str]:
    ICON_DIR.mkdir(parents=True, exist_ok=True)
    names: list[str] = []
    for name, body in sorted(GLYPHS.items()):
        (ICON_DIR / f"{name}.svg").write_text(SVG_HEAD + body + SVG_TAIL, encoding="utf-8")
        names.append(name)
    (ICON_DIR / "mdread.svg").write_text(BRAND_SVG, encoding="utf-8")
    names.append("mdread")
    return names


# ---------- tiny PNG / ICO encoder (no Pillow) ----------

BLUE = (43, 87, 154)
BLUE_EDGE = (30, 63, 111)
WHITE = (255, 255, 255)


def raster(size: int) -> bytes:
    """Draw the app mark into an RGBA scanline buffer."""
    px = [[(0, 0, 0, 0)] * size for _ in range(size)]
    s = size / 64.0
    r = 13 * s

    def put(x: int, y: int, c: tuple[int, int, int, int]) -> None:
        if 0 <= x < size and 0 <= y < size:
            px[y][x] = c

    def rect(x0: float, y0: float, x1: float, y1: float, c) -> None:
        for y in range(int(y0 * s), int(y1 * s) + 1):
            for x in range(int(x0 * s), int(x1 * s) + 1):
                put(x, y, c)

    def line(x0: float, y0: float, x1: float, y1: float, width: float, c) -> None:
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * s * 2) + 1
        half = width * s / 2
        for i in range(steps + 1):
            t = i / steps
            cx, cy = (x0 + (x1 - x0) * t) * s, (y0 + (y1 - y0) * t) * s
            for yy in range(int(cy - half), int(cy + half + 1) + 1):
                for xx in range(int(cx - half), int(cx + half + 1) + 1):
                    put(xx, yy, c)

    # rounded blue tile
    for y in range(size):
        for x in range(size):
            dx = min(x, size - 1 - x)
            dy = min(y, size - 1 - y)
            inside = dx >= r or dy >= r or (dx - r) ** 2 + (dy - r) ** 2 <= r * r
            if inside and 0 < x < size - 1 and 0 < y < size - 1:
                px[y][x] = (*BLUE, 255)

    # white "M"
    line(17, 45, 17, 20, 4.6, (*WHITE, 255))
    line(17, 20, 32, 34, 4.6, (*WHITE, 255))
    line(32, 34, 47, 20, 4.6, (*WHITE, 255))
    line(47, 20, 47, 45, 4.6, (*WHITE, 255))

    raw = bytearray()
    for row in px:
        raw.append(0)
        for (red, green, blue, alpha) in row:
            raw += bytes((red, green, blue, alpha))
    return bytes(raw)


def png_chunk(tag: bytes, data: bytes) -> bytes:
    return (struct.pack(">I", len(data)) + tag + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def make_png(size: int) -> bytes:
    sig = b"\x89PNG\r\n\x1a\n"
    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (sig + png_chunk(b"IHDR", ihdr)
            + png_chunk(b"IDAT", zlib.compress(raster(size), 9))
            + png_chunk(b"IEND", b""))


def make_ico(sizes: tuple[int, ...] = (16, 32, 48)) -> bytes:
    blobs = [make_png(s) for s in sizes]
    header = struct.pack("<HHH", 0, 1, len(sizes))
    offset = 6 + 16 * len(sizes)
    entries = bytearray()
    for size, blob in zip(sizes, blobs):
        w = 0 if size >= 256 else size
        entries += struct.pack("<BBBBHHII", w, w, 0, 0, 1, 32, len(blob), offset)
        offset += len(blob)
    return header + bytes(entries) + b"".join(blobs)


def main() -> None:
    names = write_svgs()
    ICO_PATH.parent.mkdir(parents=True, exist_ok=True)
    ICO_PATH.write_bytes(make_ico())
    (ICON_DIR / "app_icon.png").write_bytes(make_png(128))
    print(f"generated {len(names)} SVG icons, app_icon.png and MDRead.ico")


if __name__ == "__main__":
    main()
