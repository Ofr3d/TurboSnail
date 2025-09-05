@echo off
echo Building TurboSnail Windows Installer...
echo.

REM Check if NSIS is installed
where makensis >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: NSIS not found. Please install NSIS first.
    echo Download from: https://nsis.sourceforge.io/Download
    pause
    exit /b 1
)

REM Ensure build directory exists and is built
if not exist "build\Release\turbo-snail.exe" (
    echo ERROR: TurboSnail not built. Run cmake --build build --config Release first.
    pause
    exit /b 1
)

REM Create installer directory if it doesn't exist
if not exist "installer" mkdir installer

REM Copy license file if it doesn't exist
if not exist "LICENSE.txt" (
    echo Creating LICENSE.txt...
    echo MIT License > LICENSE.txt
    echo. >> LICENSE.txt
    echo TurboSnail - Next-Generation 3D Slicer >> LICENSE.txt
    echo Copyright ^(c^) 2025 TurboSnail Development Team >> LICENSE.txt
)

REM Build the installer
echo Building installer...
makensis installer\TurboSnail_Installer.nsi

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✅ Installer built successfully!
    echo 📦 Output: TurboSnail_Setup_v1.0.0.exe
    echo.
    if exist "TurboSnail_Setup_v1.0.0.exe" (
        echo Installer size:
        dir "TurboSnail_Setup_v1.0.0.exe" | find "TurboSnail_Setup"
    )
) else (
    echo.
    echo ❌ Installer build failed!
    echo Check the error messages above.
)

echo.
pause