#!/usr/bin/env python3
"""Checks that the repository's line endings are the ones it says they are.

The rule is written down in .gitattributes: text is stored with LF and checked
out with LF, except for Windows batch files, which are checked out with CRLF
because cmd.exe misreads a label in a file whose lines end with LF alone.

A file that breaks the rule is not a cosmetic problem. A CRLF line in an XAML
file and an LF line in the next one make the file's own bytes depend on which
machine checked it out, so the build reads different text on different
computers and a diff shows a whole file as rewritten for no reason.

Usage:
    python tools/line_endings.py           # check the working tree
    python tools/line_endings.py --index   # check what is staged for commit

Exit code is 1 when something is wrong, so a build script can rely on it.
"""

import argparse
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Files whose endings are decided by .gitattributes rather than by this script.
# The batch file is the one that must be CRLF in the working tree.
CRLF_EXCEPTIONS = {".bat"}

# The suffixes that are pictures and fonts. They are never text.
BINARY_SUFFIXES = {
    ".png", ".jpg", ".jpeg", ".gif", ".ico", ".bmp",
    ".woff", ".woff2", ".ttf", ".otf", ".eot",
    ".pdf", ".zip", ".dll", ".exe", ".so", ".dylib", ".pdb",
}


def tracked_files(index_only: bool) -> list[str]:
    """The files git knows about, in the working tree or in the index."""
    args = ["git", "ls-files"]
    if index_only:
        args.append("--cached")
    result = subprocess.run(args, capture_output=True, text=True, cwd=ROOT)
    if result.returncode != 0:
        print("git ls-files failed:", result.stderr.strip())
        raise SystemExit(2)
    return [line for line in result.stdout.splitlines() if line]


def is_binary(path: pathlib.Path) -> bool:
    """True when the file is not text we should be checking."""
    if path.suffix.lower() in BINARY_SUFFIXES:
        return True
    try:
        head = path.read_bytes()[:8000]
    except OSError:
        return True
    return b"\x00" in head


def endings(data: bytes) -> str:
    """Names the ending style of a file's lines."""
    crlf = data.count(b"\r\n")
    lf = data.count(b"\n")
    if crlf == 0:
        return "LF"
    if crlf == lf:
        return "CRLF"
    return "MIXED"


def check(index_only: bool) -> int:
    problems = 0
    counts: dict[str, int] = {}

    for name in tracked_files(index_only):
        path = ROOT / name

        if index_only:
            blob = subprocess.run(
                ["git", "show", f":{name}"], capture_output=True, cwd=ROOT
            ).stdout
        else:
            if not path.exists():
                continue
            blob = path.read_bytes()

        if not blob:
            continue

        if is_binary(path) and b"\x00" in blob[:8000]:
            counts["binary"] = counts.get("binary", 0) + 1
            continue

        style = endings(blob)
        counts[style] = counts.get(style, 0) + 1

        if path.suffix.lower() in CRLF_EXCEPTIONS:
            # In the working tree the batch file is CRLF; in the index it is
            # stored as LF, the same as everything else.
            wanted = "LF" if index_only else "CRLF"
        else:
            wanted = "LF"

        if style != wanted:
            problems += 1
            where = "the index" if index_only else "the working tree"
            print(f"{name}: {style} in {where}, expected {wanted}")

    summary = ", ".join(f"{k} {v}" for k, v in sorted(counts.items()))
    print(f"{len(tracked_files(index_only))} files checked: {summary}")
    print(f"{problems} problem(s)")

    return 1 if problems else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--index",
        action="store_true",
        help="check what is staged for commit instead of the working tree",
    )
    args = parser.parse_args()
    return check(args.index)


if __name__ == "__main__":
    sys.exit(main())
