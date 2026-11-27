@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

REM ============================================================
REM  MDRead Windows Build Script
REM  Author: esdkaiyuan
REM  Description: One-click build script for MDRead on Windows
REM ============================================================

echo.
echo ============================================================
echo                    MDRead Build Script
echo ============================================================
echo.

REM ---- Parse arguments ----
set BUILD_TYPE=Release
set DO_CLEAN=0
set DO_DEPLOY=1
set DO_RUN=0

:parse_args
if "%~1"=="" goto args_done
if /I "%~1"=="debug" set BUILD_TYPE=Debug
if /I "%~1"=="release" set BUILD_TYPE=Release
if /I "%~1"=="clean" set DO_CLEAN=1
if /I "%~1"=="nodeploy" set DO_DEPLOY=0
if /I "%~1"=="run" set DO_RUN=1
if /I "%~1"=="help" goto show_help
if /I "%~1"=="/?" goto show_help
if /I "%~1"=="-h" goto show_help
shift
goto parse_args

:show_help
echo Usage: build.bat [options]
echo.
echo Options:
echo   release   - Build in Release mode (default)
echo   debug     - Build in Debug mode
echo   clean     - Clean build directory before building
echo   nodeploy  - Skip windeployqt deployment step
echo   run       - Run MDRead.exe after successful build
echo   help      - Show this help message
echo.
echo Examples:
echo   build.bat                  - Standard release build
echo   build.bat clean release    - Clean release build
echo   build.bat debug run        - Debug build and run
echo.
exit /b 0

:args_done

echo [Config] Build Type   : %BUILD_TYPE%
echo [Config] Clean Build  : %DO_CLEAN%
echo [Config] Deploy Qt    : %DO_DEPLOY%
echo [Config] Run After    : %DO_RUN%
echo.

REM ============================================================
REM  Step 1: Find Qt installation
REM ============================================================
echo [1/5] Looking for Qt 6 installation...

REM Honour an explicit override BEFORE auto-detection clears QT_DIR.
set "QT_DIR_OVERRIDE="
if defined QT6_DIR set "QT_DIR_OVERRIDE=%QT6_DIR%"
if defined QT_DIR set "QT_DIR_OVERRIDE=%QT_DIR%"
if defined QT_DIR_OVERRIDE (
    set "QT_DIR=%QT_DIR_OVERRIDE%"
    echo       Using override: !QT_DIR!
    goto :qt_resolved
)

set "QT_DIR="
set QT_VERSIONS=6.7.3 6.7.2 6.7.1 6.7.0 6.6.3 6.6.2 6.6.1 6.6.0 6.5.3 6.5.2 6.5.1 6.5.0
set QT_COMPILERS=msvc2022_64 msvc2019_64
set QT_ROOTS=C:\Qt D:\Qt E:\Qt

for %%R in (%QT_ROOTS%) do (
    for %%V in (%QT_VERSIONS%) do (
        for %%C in (%QT_COMPILERS%) do (
            if exist "%%R\%%V\%%C\bin\qmake.exe" (
                if "!QT_DIR!"=="" (
                    set QT_DIR=%%R\%%V\%%C
                    echo       Found: !QT_DIR!
                )
            )
        )
    )
)

if "%QT_DIR%"=="" (
    echo.
    echo ERROR: Qt 6 not found in common locations.
    echo.
    echo Please install Qt 6.5+ from https://www.qt.io/download
    echo Required modules: Qt WebEngine, Qt WebChannel
    echo.
    echo Or set QT6_DIR manually before running this script:
    echo   set QT6_DIR=C:\path\to\Qt\6.5.3\msvc2019_64
    echo   build.bat
    echo   Required modules: WebEngine, WebChannel, Svg, LinguistTools
    echo.
    exit /b 1
)

:qt_resolved
echo       Using Qt: %QT_DIR%
echo.

REM ============================================================
REM  Step 2: Check prerequisites
REM ============================================================
echo [2/5] Checking build tools...

where cmake >nul 2>&1
if errorlevel 1 (
    echo ERROR: cmake not found in PATH.
    echo Please install CMake 3.22+: https://cmake.org/download/
    exit /b 1
)
for /f "tokens=*" %%i in ('cmake --version 2^>nul ^| findstr /R "version"') do echo       %%i

REM Check Visual Studio
set VS_GENERATOR=Visual Studio 17 2022
where cl >nul 2>&1
if errorlevel 1 (
    if exist "C:\Program Files\Microsoft Visual Studio\2022" (
        echo       Visual Studio 2022 detected
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019" (
        echo       Visual Studio 2019 detected (using VS17 generator)
        set VS_GENERATOR=Visual Studio 16 2019
    ) else (
        echo WARNING: No Visual Studio detected. CMake may fail.
        echo Install Visual Studio 2022 with "Desktop development with C++"
    )
) else (
    echo       MSVC compiler available in PATH
)
echo.

REM ============================================================
REM  Step 3: Clean (optional)
REM ============================================================
if "%DO_CLEAN%"=="1" (
    echo [3/5] Cleaning build directory...
    if exist build (
        rmdir /s /q build
        echo       Removed: build\
    )
    echo.
) else (
    echo [3/5] Skipping clean ^(use 'clean' arg to force^)
    echo.
)

if not exist build mkdir build

REM ============================================================
REM  Step 4: Configure with CMake
REM ============================================================
echo [4/5] Configuring with CMake...
echo.

cmake -B build -G "%VS_GENERATOR%" -A x64 ^
    -DCMAKE_PREFIX_PATH="%QT_DIR%" ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE%

if errorlevel 1 (
    echo.
    echo ============================================================
    echo  ERROR: CMake configuration failed
    echo ============================================================
    echo  Common causes:
    echo   - Qt WebEngine not installed - reinstall Qt with WebEngine
    echo   - Network blocked - cmark-gfm needs first-time download
    echo   - Wrong VS version - try: build.bat clean
    echo ============================================================
    exit /b 1
)

echo.

REM ============================================================
REM  Step 5: Build
REM ============================================================
echo [5/5] Compiling ^(this may take several minutes^)...
echo.

cmake --build build --config %BUILD_TYPE% --parallel
if errorlevel 1 (
    echo.
    echo ============================================================
    echo  ERROR: Build failed
    echo ============================================================
    echo  Check the error messages above. Common causes:
    echo   - Missing Qt modules ^(WebEngine, WebChannel^)
    echo   - C++17 compiler issues
    echo   - Out of memory - close other apps and retry
    echo ============================================================
    exit /b 1
)

REM ============================================================
REM  Step 6: Deploy Qt DLLs
REM ============================================================
set EXE_PATH=build\%BUILD_TYPE%\MDRead.exe
if not exist "%EXE_PATH%" set EXE_PATH=build\bin\%BUILD_TYPE%\MDRead.exe
if not exist "%EXE_PATH%" (
    for /f "delims=" %%i in ('dir /s /b build\MDRead.exe 2^>nul') do set EXE_PATH=%%i
)

set "DEPLOY_FLAG=--release"
if /I "%BUILD_TYPE%"=="Debug" set "DEPLOY_FLAG=--debug"

if "%DO_DEPLOY%"=="1" if exist "%EXE_PATH%" (
    echo.
    echo [Deploy] Running windeployqt...
    "%QT_DIR%\bin\windeployqt.exe" %DEPLOY_FLAG% "%EXE_PATH%" 2>nul
    if errorlevel 1 (
        "%QT_DIR%\bin\windeployqt.exe" "%EXE_PATH%"
    )
    echo       Deployment complete.
)

echo.
echo ============================================================
echo                  Build Successful!
echo ============================================================
echo.
if exist "%EXE_PATH%" (
    echo  Executable: %CD%\%EXE_PATH%
    for %%I in ("%EXE_PATH%") do echo  Size:       %%~zI bytes
) else (
    echo  Executable: build\%BUILD_TYPE%\MDRead.exe ^(expected location^)
)
echo.
echo  Next steps:
echo   - Run application:  %EXE_PATH%
echo   - Create installer: cd build ^&^& cpack -C %BUILD_TYPE%
echo.
echo ============================================================

if "%DO_RUN%"=="1" if exist "%EXE_PATH%" (
    echo.
    echo Launching MDRead...
    start "" "%EXE_PATH%"
)

endlocal
exit /b 0
