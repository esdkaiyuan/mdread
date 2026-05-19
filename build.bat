@echo off
echo === MDRead Build Script ===
echo.

REM Set Qt path - adjust to your Qt installation
set QT_DIR=C:\Qt\6.5.0\msvc2019_64

REM Check prerequisites
where cmake >nul 2>&1 || (echo ERROR: cmake not found in PATH & exit /b 1)

REM Create build directory
if not exist build mkdir build
cd build

REM Configure
echo [1/2] Configuring...
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (echo Configuration failed & exit /b 1)

REM Build
echo [2/2] Building...
cmake --build . --config Release --parallel
if errorlevel 1 (echo Build failed & exit /b 1)

echo.
echo === Build successful! ===
echo Binary: build\Release\MDRead.exe
