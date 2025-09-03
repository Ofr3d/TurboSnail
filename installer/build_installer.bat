@echo off
color 0A
title Turbo Snail - Installer Build System

echo.
echo ========================================================
echo   🔧 TURBO SNAIL - INSTALLER BUILD SYSTEM  
echo ========================================================
echo.

REM Check if NSIS is installed
where makensis >nul 2>nul
if errorlevel 1 (
    echo ❌ NSIS not found! 
    echo.
    echo 💡 Please install NSIS from https://nsis.sourceforge.io/
    echo    or add NSIS to your PATH
    echo.
    pause
    exit /b 1
)

echo ✅ NSIS found - Building installer...
echo.

REM Create required directories
echo 📁 Creating directory structure...
if not exist "assets" mkdir assets
if not exist "redist" mkdir redist

REM Check for required files
echo 🔍 Checking required files...

if not exist "..\build\Release\turbo-snail.exe" (
    echo ❌ turbo-snail.exe not found! 
    echo    Please build the project first with CMake
    echo.
    pause
    exit /b 1
)

if not exist "..\turbo_snail_professional_slicer_gui.html" (
    echo ❌ GUI file not found!
    echo    Please ensure turbo_snail_professional_slicer_gui.html exists in parent directory
    echo.
    pause
    exit /b 1
)

echo ✅ Core files found
echo.

REM Create license file if it doesn't exist
if not exist "LICENSE.txt" (
    echo 📄 Creating license file...
    echo MIT License > LICENSE.txt
    echo. >> LICENSE.txt
    echo Copyright (c) 2025 Mako Technologies >> LICENSE.txt
    echo. >> LICENSE.txt
    echo Permission is hereby granted, free of charge, to any person obtaining a copy >> LICENSE.txt
    echo of this software and associated documentation files (the "Software"), to deal >> LICENSE.txt
    echo in the Software without restriction, including without limitation the rights >> LICENSE.txt
    echo to use, copy, modify, merge, publish, distribute, sublicense, and/or sell >> LICENSE.txt
    echo copies of the Software, and to permit persons to whom the Software is >> LICENSE.txt
    echo furnished to do so, subject to the following conditions: >> LICENSE.txt
    echo. >> LICENSE.txt
    echo The above copyright notice and this permission notice shall be included in all >> LICENSE.txt
    echo copies or substantial portions of the Software. >> LICENSE.txt
)

REM Create default assets if they don't exist
if not exist "assets\turbo_snail.ico" (
    echo 🎨 Creating placeholder icon...
    echo. > assets\turbo_snail.ico
)

if not exist "assets\header.bmp" (
    echo 🎨 Creating placeholder header...
    echo. > assets\header.bmp
)

if not exist "assets\welcome.bmp" (
    echo 🎨 Creating placeholder welcome image...
    echo. > assets\welcome.bmp
)

echo.
echo 🚀 Building installer with NSIS...
echo.

REM Build the installer
makensis /V3 TurboSnail_Installer.nsi

if errorlevel 1 (
    echo.
    echo ❌ Installer build failed!
    echo    Check the NSIS output above for errors
    echo.
    pause
    exit /b 1
)

echo.
echo ✅ Installer built successfully!
echo.

REM Check if installer was created
if exist "TurboSnail_Setup_v1.0.0.exe" (
    echo 📦 Installer file: TurboSnail_Setup_v1.0.0.exe
    echo 📊 File size: 
    for %%A in ("TurboSnail_Setup_v1.0.0.exe") do echo    %%~zA bytes
    echo.
    echo 🎯 Installation package ready for distribution!
    echo.
    
    set /p run_installer="Would you like to test the installer now? (y/n): "
    if /i "%run_installer%"=="y" (
        echo.
        echo 🧪 Running installer test...
        start "" "TurboSnail_Setup_v1.0.0.exe"
    )
) else (
    echo ❌ Installer file not found!
    echo    The build may have failed silently
)

echo.
echo Press any key to exit...
pause >nul