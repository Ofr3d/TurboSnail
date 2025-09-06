@echo off
title TurboSnail Launcher
echo.
echo 🐌 TurboSnail Professional Slicer
echo ================================
echo.
echo Available GUI Options:
echo.
echo [1] Comprehensive GUI (Full OrcaSlicer features)
echo [2] Modern Dashboard (Purple theme)
echo [3] Basic GUI
echo [4] Console Slicer
echo.
set /p choice="Choose option (1-4): "

if "%choice%"=="1" (
    echo Starting Comprehensive GUI...
    start "" "build\Release\turbo-snail-comprehensive-gui.exe"
) else if "%choice%"=="2" (
    echo Starting Modern Dashboard...
    start "" "build\Release\turbo-snail-modern-gui.exe"
) else if "%choice%"=="3" (
    echo Starting Basic GUI...
    start "" "build\Release\turbo-snail-gui.exe"
) else if "%choice%"=="4" (
    echo Starting Console Slicer...
    "build\Release\turbo-snail.exe" --help
    pause
) else (
    echo Invalid choice. Starting Comprehensive GUI by default...
    start "" "build\Release\turbo-snail-comprehensive-gui.exe"
)

echo.
echo GUI launched successfully!
echo You can close this window now.
timeout /t 3 >nul