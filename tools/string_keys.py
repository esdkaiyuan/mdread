"""Checks that every UI string a view asks for exists in both dictionaries.

A missing key does not throw: Localizer.T returns the key itself, so the app
quietly renders "Grp.ViewMode" where a caption belongs. That is the kind of
defect a screenshot only catches if you happen to open that tab, which is why
it is checked here instead.

Usage:
    python tools/string_keys.py           # report and exit 1 on any problem
"""

import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "src", "MDRead.App")
DICTS = {
    "en": os.path.join(APP, "Strings", "Strings.en.axaml"),
    "zh": os.path.join(APP, "Strings", "Strings.zh.axaml"),
}

# Only these prefixes are UI text. Everything else that appears in a
# DynamicResource is a colour, a size or a style, and lives in Tokens.axaml.
UI_PREFIXES = (
    "Tab.", "Grp.", "Btn.", "Dlg.", "Panel.", "Status.", "Editor.",
    "FilePicker.", "App.", "Menu.",
)

DEF_RE = re.compile(r'x:Key="([^"]+)"')


def defined(path):
    return set(DEF_RE.findall(io.open(path, encoding="utf-8").read()))


def wanted():
    """Every string key the code and the views mention, with its source file.

    The scan takes every string literal in the C# files rather than only the
    ones passed straight to Localizer.T, because a good share of the keys reach
    it through a helper argument or a lookup table. Erring towards "mentioned"
    keeps the unused list honest: a key that only shows up as a literal in a
    switch arm is still in use.
    """
    found = {}
    literal = re.compile(r'"([A-Za-z][A-Za-z0-9_.]*)"')
    dynamic = re.compile(r'\{DynamicResource\s+([A-Za-z0-9_.]+)\}')

    for base, _, files in os.walk(APP):
        if os.sep + "obj" in base or os.sep + "bin" in base:
            continue
        for name in files:
            if not name.endswith((".cs", ".axaml")):
                continue
            path = os.path.join(base, name)
            text = io.open(path, encoding="utf-8").read()
            for pattern in (literal, dynamic):
                for key in pattern.findall(text):
                    if not key.startswith(UI_PREFIXES):
                        continue
                    found.setdefault(key, os.path.relpath(path, ROOT).replace(os.sep, "/"))

    return found


def main():
    keys = wanted()
    dictionaries = {code: defined(path) for code, path in DICTS.items()}

    problems = 0
    for key in sorted(keys):
        missing = [code for code, have in dictionaries.items() if key not in have]
        if missing:
            problems += 1
            print(f"missing in {', '.join(missing)}: {key}  ({keys[key]})")

    for code, have in dictionaries.items():
        used = set(keys)
        unused = sorted(k for k in have if k.startswith(UI_PREFIXES) and k not in used)
        for key in unused:
            problems += 1
            print(f"unused in code: {key}  ({code})")

    print(f"{len(keys)} keys used, {problems} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
