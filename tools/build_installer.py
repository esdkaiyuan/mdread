#!/usr/bin/env python3
"""Publishes the desktop head and builds the Windows installer from it.

The two steps belong together: an installer built from a stale publish
directory looks fine and installs last week's application. Publishing here
rather than by hand means the package always contains the code that is in the
working tree right now.

Usage:
    python tools/build_installer.py                # publish, then build
    python tools/build_installer.py --skip-publish # reuse artifacts/publish

The version comes from Directory.Build.props, so there is one number to change
and both the assembly and the installer pick it up.

Exit code is 1 when any step fails, so a build script can rely on it.
"""

import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PROJECT = ROOT / "src" / "MDRead.Desktop" / "MDRead.Desktop.csproj"
PUBLISH_DIR = ROOT / "artifacts" / "publish" / "win-x64"
INSTALLER_DIR = ROOT / "artifacts" / "installer"
SCRIPT = ROOT / "installer" / "MDRead.iss"
ICON = ROOT / "src" / "MDRead.App" / "Assets" / "MDRead.ico"

# Self-contained, so the person installing does not need a .NET runtime.
RUNTIME = "win-x64"


def fail(message: str) -> int:
    print(f"error: {message}", file=sys.stderr)
    return 1


def read_version() -> str:
    """The single version number, as declared for the whole repository."""
    text = (ROOT / "Directory.Build.props").read_text(encoding="utf-8")
    match = re.search(r"<Version>([^<]+)</Version>", text)
    if not match:
        raise SystemExit("Directory.Build.props has no <Version>")
    return match.group(1).strip()


def find_iscc() -> pathlib.Path | None:
    """Looks for the Inno Setup command-line compiler."""
    from_env = os.environ.get("INNO_SETUP_PATH")
    if from_env:
        candidate = pathlib.Path(from_env)
        if candidate.is_dir():
            candidate = candidate / "ISCC.exe"
        if candidate.exists():
            return candidate

    program_files = [
        pathlib.Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")),
        pathlib.Path(os.environ.get("ProgramFiles", r"C:\Program Files")),
        pathlib.Path(os.environ.get("LOCALAPPDATA", "")) / "Programs",
    ]
    for base in program_files:
        candidate = base / "Inno Setup 6" / "ISCC.exe"
        if candidate.exists():
            return candidate

    found = shutil.which("ISCC") or shutil.which("iscc")
    return pathlib.Path(found) if found else None


def run(args: list[str], what: str) -> int:
    print(f"==> {what}")
    print("    " + " ".join(args))
    result = subprocess.run(args, cwd=ROOT)
    return result.returncode


def publish() -> int:
    if PUBLISH_DIR.exists():
        shutil.rmtree(PUBLISH_DIR)

    return run(
        [
            "dotnet", "publish", str(PROJECT),
            "-c", "Release",
            "-r", RUNTIME,
            "--self-contained", "true",
            "-o", str(PUBLISH_DIR),
            # A released build carries no debug symbols; they would only make
            # the installer larger.
            "-p:DebugType=none",
            "-p:DebugSymbols=false",
            "--nologo",
            "-v", "minimal",
        ],
        f"publishing {RUNTIME} (self-contained)",
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--skip-publish",
        action="store_true",
        help="build from the existing artifacts/publish directory",
    )
    args = parser.parse_args()

    version = read_version()

    if not args.skip_publish:
        code = publish()
        if code != 0:
            return fail("publish failed")

    executable = PUBLISH_DIR / "MDRead.exe"
    if not executable.exists():
        return fail(f"{executable} is missing; run without --skip-publish")

    if not ICON.exists():
        return fail(f"{ICON} is missing; run python tools/make_icon.py")

    iscc = find_iscc()
    if iscc is None:
        return fail(
            "Inno Setup 6 was not found. Install it with\n"
            "    winget install --id JRSoftware.InnoSetup\n"
            "or set INNO_SETUP_PATH to the folder that holds ISCC.exe."
        )

    INSTALLER_DIR.mkdir(parents=True, exist_ok=True)

    # The compiler resolves a relative path against the folder holding the
    # script, so the defines are written relative to installer\. That keeps
    # non-ASCII characters out of the command line, which matters because a
    # checkout path is not always plain ASCII.
    def relative(path: pathlib.Path) -> str:
        return os.path.relpath(path, SCRIPT.parent)

    code = run(
        [
            str(iscc),
            f"/DAppVersion={version}",
            f"/DPublishDir={relative(PUBLISH_DIR)}",
            f"/DRepoRoot={relative(ROOT)}",
            f"/DIconFile={relative(ICON)}",
            f"/DOutputDir={relative(INSTALLER_DIR)}",
            "/DOutputName=MDRead-setup",
            str(SCRIPT),
        ],
        f"building the installer for {version}",
    )
    if code != 0:
        return fail("the installer did not compile")

    setup = INSTALLER_DIR / f"MDRead-setup-{version}-{RUNTIME}.exe"
    if not setup.exists():
        return fail(f"{setup} was not written")

    size = setup.stat().st_size / (1024 * 1024)
    print(f"\n{setup}")
    print(f"{size:.1f} MB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
