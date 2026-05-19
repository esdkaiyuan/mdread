# MDRead Build Guide

## Quick Start: GitHub Actions (Recommended)

The easiest way to get both Windows and macOS builds is through GitHub Actions CI/CD. You don't need Qt installed locally.

### Step 1: Create a GitHub Repository

```bash
cd MDRead
git init
git add .
git commit -m "Initial commit: MDRead Markdown Editor"
```

Go to https://github.com/new, create a repo named `MDRead`, then:

```bash
git remote add origin https://github.com/YOUR_USERNAME/MDRead.git
git branch -M main
git push -u origin main
```

### Step 2: Wait for CI to Build

Once pushed, GitHub Actions will automatically:
- Build for **Windows** (MSVC 2019, x64)
- Build for **macOS** (Clang, x64)
- Upload both as downloadable artifacts

Go to your repo > **Actions** tab to see the builds running.

### Step 3: Download Your Builds

After the workflow completes (about 15-20 minutes):
1. Click the completed workflow run
2. Scroll to **Artifacts** at the bottom
3. Download `MDRead-Windows-x64.zip` and `MDRead-macOS-x64.dmg`

### Step 4: Create a Release (Optional)

To create an official release with download links:

```bash
git tag v1.0.0
git push origin v1.0.0
```

This triggers the release job, which creates a GitHub Release page with both platform builds attached.

---

## Local Windows Build (Optional)

If you want to build locally on Windows for development:

### Prerequisites

1. **Visual Studio 2022** (Community edition is free)
   - Download: https://visualstudio.microsoft.com/
   - During install, select "Desktop development with C++"

2. **CMake 3.22+**
   - Download: https://cmake.org/download/
   - Or install via Visual Studio (included)

3. **Qt 6.5+**
   - Download: https://www.qt.io/download-qt-installer
   - Run the Qt Online Installer
   - Select: Qt 6.5.x > MSVC 2019 64-bit
   - Also select: Qt WebEngine, Qt WebChannel
   - Note your install path (e.g., `C:\Qt\6.5.3\msvc2019_64`)

### Build Commands

Open **Developer Command Prompt for VS 2022**, then:

```cmd
cd MDRead

cmake -B build -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_PREFIX_PATH="C:\Qt\6.5.3\msvc2019_64" ^
    -DCMAKE_BUILD_TYPE=Release

cmake --build build --config Release --parallel
```

The executable will be at `build\Release\MDRead.exe`.

### Run with Qt DLLs

Before running, deploy Qt dependencies:

```cmd
cd build\Release
C:\Qt\6.5.3\msvc2019_64\bin\windeployqt.exe --release MDRead.exe
```

Now you can run `MDRead.exe` directly.

---

## Project Structure Summary

```
MDRead/
  .github/workflows/build.yml    <- CI/CD for both platforms
  CMakeLists.txt                  <- Build configuration
  src/                            <- All C++ source code
  resources/                      <- Themes, translations, icons
  installer/                      <- Platform-specific packaging
  BUILD_GUIDE.md                  <- This file
```

## Troubleshooting

**"Qt6 not found"**: Make sure CMAKE_PREFIX_PATH points to your Qt installation.

**"cmark-gfm download failed"**: CMake downloads cmark-gfm automatically via FetchContent. Make sure you have internet access during the first build.

**"WebEngine module not found"**: Ensure you installed the Qt WebEngine module in the Qt installer.
