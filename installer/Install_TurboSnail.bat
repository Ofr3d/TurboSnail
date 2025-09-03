@echo off
title TurboSnail Slicer Installer
echo.
echo 🐌 TurboSnail Slicer - One-Click Installer
echo ═══════════════════════════════════════════
echo.
echo This will install TurboSnail Slicer on your system.
echo.
echo ✨ What this installer does:
echo   • Installs to Program Files
echo   • Creates desktop shortcuts  
echo   • Adds to Start Menu
echo   • Adds to system PATH
echo   • Creates uninstaller
echo.
pause

echo.
echo 🚀 Starting installation...
PowerShell -ExecutionPolicy Bypass -File "%~dp0TurboSnail_Installer.ps1"

if errorlevel 1 (
    echo.
    echo ❌ Installation failed. Please check the error messages above.
    pause
    exit /b 1
)

echo.
echo ✅ Installation completed!
pause