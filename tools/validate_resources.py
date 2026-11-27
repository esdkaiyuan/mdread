#!/usr/bin/env python3
"""Static consistency checks for MDRead resources and build inputs.

Run after editing resources.qrc, CMakeLists.txt, the icon set or the themes:
    python tools/validate_resources.py
"""
from __future__ import annotations

import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ERRORS: list[str] = []
CHECKS = 0


def check(condition: bool, message: str) -> None:
    global CHECKS
    CHECKS += 1
    if not condition:
        ERRORS.append(message)


def main() -> int:
    # 1. Every QRC entry exists on disk and its XML is valid.
    qrc = ROOT / "resources" / "resources.qrc"
    tree = ET.parse(qrc)
    qrc_files = [e.text.strip() for e in tree.iter("file") if e.text]
    check(len(qrc_files) > 0, "resources.qrc declares no files")
    for rel in qrc_files:
        check((ROOT / "resources" / rel).is_file(), f"QRC entry missing: resources/{rel}")

    qrc_names = {Path(p).name for p in qrc_files}

    # 2. Every SVG parses as XML and the %%COLOR%% marker is present where expected.
    svg_dir = ROOT / "resources" / "icons"
    for svg in sorted(svg_dir.glob("*.svg")):
        try:
            ET.parse(svg)
        except ET.ParseError as exc:
            ERRORS.append(f"invalid SVG {svg.name}: {exc}")
        text = svg.read_text(encoding="utf-8")
        if svg.name != "mdread.svg":
            check("%%COLOR%%" in text, f"{svg.name} has no %%COLOR%% marker")
        check(svg.name in qrc_names, f"icon not listed in resources.qrc: {svg.name}")

    # 3. Icon names referenced from C++ exist in the icon set.
    src_text = "\n".join(
        p.read_text(encoding="utf-8", errors="ignore") for p in (ROOT / "src").rglob("*.cpp")
    )
    used = set(re.findall(r'RibbonButton\(QStringLiteral\("([^"]+)"\)', src_text))
    used |= set(re.findall(r'addNamedAction\(QStringLiteral\("([^"]+)"\)', src_text))
    used |= set(re.findall(r'\.icon\(QStringLiteral\("([^"]+)"\)\)', src_text))
    for name in sorted(used):
        check((svg_dir / f"{name}.svg").is_file(), f"C++ references missing icon: {name}")
    print(f"  icons: {len(list(svg_dir.glob('*.svg')))} generated, {len(used)} referenced by C++")

    # 4. Every source file listed in CMakeLists exists.
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for rel in sorted(set(re.findall(r"\b(src/[A-Za-z0-9_./-]+\.(?:cpp|h))\b", cmake))):
        check((ROOT / rel).is_file(), f"CMakeLists references missing source: {rel}")

    # 5. Light/dark QSS share the same selector structure and resolved tokens.
    def normalise(path: Path) -> str:
        text = path.read_text(encoding="utf-8")
        check("$" not in text, f"unresolved template token in {path.name}")
        check(text.count("{") == text.count("}"), f"unbalanced braces in {path.name}")
        text = re.sub(r"MDRead (?:light|dark) theme", "MDRead THEME theme", text)
        return re.sub(r"#[0-9A-Fa-f]{6}", "#COLOR", text)

    light = normalise(ROOT / "resources" / "themes" / "light.qss")
    dark = normalise(ROOT / "resources" / "themes" / "dark.qss")
    check(light == dark, "light.qss and dark.qss selector structures differ")

    # 6. Key object names used by QSS are actually assigned in C++.
    for object_name in (
        "ribbonBar", "quickAccessToolbar", "ribbonTabWidget", "ribbonTabBar",
        "ribbonButton", "ribbonGroupTitle", "mdStatusBar", "editorTabWidget",
        "editorTabBar", "sidePanel", "panelTitle", "hintLabel", "errorLabel",
    ):
        check(object_name in (ROOT / "resources" / "themes" / "light.qss").read_text(encoding="utf-8"),
              f"QSS missing selector for #{object_name}")
        check(f'QStringLiteral("{object_name}")' in src_text,
              f"no C++ widget sets objectName {object_name}")

    if ERRORS:
        print(f"\nFAILED - {len(ERRORS)} problem(s):")
        for err in ERRORS:
            print(f"  - {err}")
        return 1

    print(f"OK - {CHECKS} checks passed, {len(qrc_files)} QRC entries valid")
    return 0


if __name__ == "__main__":
    sys.exit(main())
