#!/usr/bin/env python3
"""Layout conformance checks for MDRead.

The design tokens in src/ui/DesignTokens.h are only useful if nothing bypasses
them. This script enforces four things:

1. No numeric literal reaches setContentsMargins() or setSpacing(). Zero is
   allowed (it means "no margin"), anything else must be a token.
2. Every dialog uses the shared scaffold in ui/dialogs/DialogKit.h.
3. The token relationships that make the ribbon work still hold
   (three small rows == one large button, pane tall enough to hold them).
4. The generated QSS still carries the control metrics the tokens promise.

Run from the project root; exits non-zero on the first category of failure.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
THEMES = ROOT / "resources" / "themes"

failures: list[str] = []
checks = 0


def check(condition: bool, message: str) -> None:
    global checks
    checks += 1
    if not condition:
        failures.append(message)


# ─── 1. No raw metrics in layout calls ──────────────────────────────────
CALL_RE = re.compile(r"\b(setContentsMargins|setSpacing)\s*\(([^;]*)\)")
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def strip_comments(text: str) -> str:
    """Blank out comments while preserving line numbers for diagnostics."""
    return COMMENT_RE.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)


for path in sorted(SRC.rglob("*")):
    if path.suffix not in {".cpp", ".h"}:
        continue
    text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))
    for match in CALL_RE.finditer(text):
        call, args = match.group(1), match.group(2)
        if "tokens::" in args:
            continue
        numbers = [a.strip() for a in args.split(",")]
        if all(re.fullmatch(r"0", a) for a in numbers if a):
            continue
        line = text[: match.start()].count("\n") + 1
        failures.append(
            f"{path.relative_to(ROOT)}:{line}: {call}({args.strip()}) "
            f"uses a literal; use tokens:: instead"
        )
        checks += 1

# ─── 2. Dialog scaffold ────────────────────────────────────────────────
DIALOG_DIR = SRC / "ui" / "dialogs"
# About shows a single affirmative button, so it opts out of the button box.
CUSTOM_BUTTON_ROW = {"AboutDialog.cpp"}

for path in sorted(DIALOG_DIR.glob("*.cpp")):
    text = path.read_text(encoding="utf-8")
    check('"DialogKit.h"' in text,
          f"{path.name}: does not include DialogKit.h")
    check("ui::dialogLayout(" in text,
          f"{path.name}: does not use ui::dialogLayout() for its root layout")
    if path.name not in CUSTOM_BUTTON_ROW:
        check("ui::dialogButtons(" in text,
              f"{path.name}: does not use ui::dialogButtons() for its button row")

# ─── 3. Token invariants ───────────────────────────────────────────────
token_text = (SRC / "ui" / "DesignTokens.h").read_text(encoding="utf-8")


def token(name: str) -> int:
    match = re.search(rf"inline constexpr int {name}\s*=\s*([^;]+);", token_text)
    if not match:
        raise SystemExit(f"token {name} not found in DesignTokens.h")
    expr = match.group(1).strip()
    # Resolve simple arithmetic over previously defined tokens.
    for ref in re.findall(r"[A-Za-z_][A-Za-z0-9_]*", expr):
        if ref == name:
            continue
        try:
            expr = re.sub(rf"\b{ref}\b", str(token(ref)), expr)
        except SystemExit:
            pass
    return int(eval(expr, {"__builtins__": {}}, {}))  # noqa: S307 - local file


small = token("RibbonSmallHeight")
large = token("RibbonLargeHeight")
rows = token("ControlHeightDefault")  # documented as three rows per column
check(small * 3 == large,
      f"ribbon: three small rows ({small} x 3 = {small * 3}) must equal one "
      f"large button ({large})")
check(rows > 0, "ribbon: control height token must be positive")

pane = token("RibbonPaneHeight")
min_pane = large + token("RibbonGroupCaption") + token("RibbonGroupMarginTop") \
    + token("RibbonGroupMarginBottom") + token("Space2")
check(pane >= min_pane,
      f"ribbon: pane {pane}px cannot hold a {large}px command area plus a "
      f"caption (needs {min_pane}px)")

compact = token("ControlHeightCompact")
default = token("ControlHeightDefault")
check(compact < default,
      "controls: the compact height must be shorter than the default height")
check(token("IconSmall") < token("IconLarge"),
      "icons: the small icon must be smaller than the large icon")

# ─── 4. QSS matches the tokens ─────────────────────────────────────────
INPUT_SELECTOR = "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextBrowser"

for theme in ("light", "dark"):
    qss = (THEMES / f"{theme}.qss").read_text(encoding="utf-8")
    check("#statusSeparator" in qss,
          f"{theme}.qss: missing #statusSeparator (status bar hairlines)")
    check("min-height: 26px" in qss,
          f"{theme}.qss: status bar must reserve 26px")
    check("padding: 4px 14px" in qss,
          f"{theme}.qss: push buttons must use the 28px control metric")

    block = re.search(re.escape(INPUT_SELECTOR) + r"\s*\{(.*?)\}", qss, re.S)
    check(block is not None, f"{theme}.qss: input selector block missing")
    if block:
        body = block.group(1)
        check("min-height: 18px" in body,
              f"{theme}.qss: inputs must reserve 18px of content (28px total)")
        check("padding: 4px 8px" in body,
              f"{theme}.qss: inputs must use 4px vertical padding")

print(f"OK - {checks} layout checks passed" if not failures else "", end="")
if failures:
    print(f"FAILED - {len(failures)} layout problems\n")
    for failure in failures:
        print(f"  - {failure}")
    sys.exit(1)
print()
