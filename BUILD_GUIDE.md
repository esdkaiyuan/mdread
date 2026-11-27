# MDRead Build Guide

## 1. GitHub Actions (recommended)

Pushing to `main` / `master` / `develop`, opening a PR, or pushing a `v*` tag triggers `.github/workflows/build.yml`. No local Qt installation is needed.

- Windows job: Qt 6.5.3 (`win64_msvc2019_64` ABI), Visual Studio 17 2022 generator, produces `MDRead-Windows-x64.zip`.
- macOS job: Qt 6.5.3 (`clang_64`), produces `MDRead-macOS-x64.dmg`.
- A `v*` tag additionally creates a GitHub Release with both artefacts.

Download artefacts from the **Actions** tab. There is intentionally no Linux CI job; Linux is buildable from source via `build.sh`.

## 2. Prerequisites for a local build

| Item | Requirement |
|---|---|
| CMake | 3.22+ |
| Compiler | MSVC 2022 (Windows), Clang (macOS), GCC (Linux); C++17 |
| Qt | 6.5+, with `Core`, `Widgets`, `WebEngineWidgets`, `WebChannel`, `LinguistTools`, `PrintSupport`, `Concurrent`, `Svg` |
| Network | Needed only for the first configure (cmark-gfm is fetched with `FetchContent`) |

`vcpkg` is **not** part of the default build. `vcpkg.json` is an optional manifest for offline / preinstalled `cmark-gfm` setups.

## 3. Windows (local)

Install Visual Studio 2022 with *Desktop development with C++*, CMake 3.22+, and Qt 6.5+ (select the **Qt WebEngine** and **Qt SVG** modules in the Qt installer).

```cmd
set QT6_DIR=C:\Qt\6.5.3\msvc2019_64
build.bat
```

`build.bat` accepts `clean`, `debug`, `release`, `nodeploy`, `run` and `help`. It auto-detects Qt under `C:\Qt`, `D:\Qt`, `E:\Qt` (6.5.0–6.7.3); set `QT6_DIR` to override. Output: `build\Release\MDRead.exe`.

Manual equivalent:

```cmd
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_PREFIX_PATH="C:\Qt\6.5.3\msvc2019_64" ^
    -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cd build\Release && windeployqt --release MDRead.exe
```

To produce an installer: `cd build && cpack -C Release` (NSIS; the icon comes from `installer/windows/MDRead.ico`).

## 4. macOS / Linux

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="/path/to/Qt/6.5.3/macOS" \
      -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build --config Release --parallel
```

`build.sh` wraps the Linux build and defaults to `/opt/Qt/6.5.0/gcc_64`; override `QT_DIR` as needed. On macOS use `macdeployqt MDRead.app -dmg` to create a DMG.

## 5. Optional tests

```bash
cmake -B build -DBUILD_TESTS=ON -DCMAKE_PREFIX_PATH="<path-to-Qt>"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Tests use Qt Test (no GTest dependency). If `tests/CMakeLists.txt` is missing, CMake prints a warning and skips the test target instead of failing the configure step.

## 6. Regenerating design resources

The icon set and the paired light/dark style sheets are generated so both themes stay structurally identical:

```bash
python tools/generate_icons.py     # SVG icons, app_icon.png, MDRead.ico
python tools/generate_themes.py    # light.qss and dark.qss from one template
```

Both scripts use only the Python standard library. After regenerating, rebuild so `resources.qrc` picks up the files.

## 7. Runtime layout

CMake deploys the compiled `.qm` catalogues to `<exe dir>/translations` after every build and installs them to `bin/translations`, matching `TranslationManager`'s lookup path. Themes, preview CSS and icons are compiled into the binary via `resources.qrc`, so they need no separate files at runtime.

`DOCX` export additionally requires `pandoc` on `PATH`; KaTeX, Mermaid and highlight.js in the preview load from a CDN and need internet access.

## 8. Troubleshooting

| Symptom | Fix |
|---|---|
| `Qt6 not found` | Point `CMAKE_PREFIX_PATH` / `QT6_DIR` at the Qt installation matching your compiler ABI. |
| `Qt6Svg` / `Qt6LinguistTools` missing | Re-run the Qt installer and enable those modules; CI installs `qtsvg`. |
| `cmark-gfm download failed` | First configure needs internet access to GitHub. |
| `WebEngineWidgets` not found | Install the Qt WebEngine module. |
| Ribbon shows no icons | Re-run `tools/generate_icons.py`, then reconfigure so AUTORCC rebuilds. |
| UI does not switch language | Confirm `<exe dir>/translations/mdread_zh_CN.qm` exists; the app logs a warning otherwise. |
