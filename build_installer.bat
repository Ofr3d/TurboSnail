@echo off
echo ============================================
echo TurboSnail Professional 3D Slicer Installer
echo ============================================
echo.

REM Check for NSIS installation
echo [1/4] Checking for NSIS installation...
where makensis >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ❌ NSIS not found!
    echo.
    echo Please install NSIS from: https://nsis.sourceforge.io/
    echo After installation, restart your command prompt and try again.
    echo.
    pause
    exit /b 1
) else (
    echo ✅ NSIS found!
)

REM Check for turbo-snail.exe
echo [2/4] Checking for turbo-snail.exe...
if not exist "build\Release\turbo-snail.exe" (
    echo ❌ turbo-snail.exe not found!
    echo.
    echo Please build the project first:
    echo   cmake --build build --config Release
    echo.
    pause
    exit /b 1
) else (
    echo ✅ turbo-snail.exe found!
)

REM Check for additional files
echo [3/4] Checking for additional required files...

REM Create LICENSE.txt if it doesn't exist
if not exist "installer\LICENSE.txt" (
    echo Creating LICENSE.txt...
    echo MIT License > "installer\LICENSE.txt"
    echo. >> "installer\LICENSE.txt"
    echo Copyright ^(c^) 2025 Mako Development Team >> "installer\LICENSE.txt"
    echo. >> "installer\LICENSE.txt"
    echo Permission is hereby granted, free of charge, to any person obtaining a copy >> "installer\LICENSE.txt"
    echo of this software and associated documentation files ^(the "Software"^), to deal >> "installer\LICENSE.txt"
    echo in the Software without restriction, including without limitation the rights >> "installer\LICENSE.txt"
    echo to use, copy, modify, merge, publish, distribute, sublicense, and/or sell >> "installer\LICENSE.txt"
    echo copies of the Software, and to permit persons to whom the Software is >> "installer\LICENSE.txt"
    echo furnished to do so, subject to the following conditions: >> "installer\LICENSE.txt"
    echo. >> "installer\LICENSE.txt"
    echo The above copyright notice and this permission notice shall be included in all >> "installer\LICENSE.txt"
    echo copies or substantial portions of the Software. >> "installer\LICENSE.txt"
    echo. >> "installer\LICENSE.txt"
    echo THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR >> "installer\LICENSE.txt"
    echo IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, >> "installer\LICENSE.txt"
    echo FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. >> "installer\LICENSE.txt"
)

REM Create art directory if it doesn't exist
if not exist "art" mkdir art

echo ✅ Required files checked!

REM Build the installer
echo [4/4] Building installer...
cd installer
makensis TurboSnail_Installer.nsi

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✅ SUCCESS! Installer created: TurboSnail_Setup_v1.0.0.exe
    echo.
    echo The installer includes:
    echo  • turbo-snail.exe ^(main application^)
    echo  • turbo-snail-console-gui.exe ^(GUI interface^)
    echo  • test-basic.exe and test-stl-loader.exe ^(testing tools^)
    echo  • Desktop shortcut option
    echo  • Start Menu shortcuts
    echo  • File associations for .gcode files
    echo  • Add to PATH option
    echo.
    echo You can now distribute TurboSnail_Setup_v1.0.0.exe to users!
) else (
    echo ❌ Installer build failed!
    echo Check the output above for errors.
)

cd ..
echo.
echo Press any key to exit...
pause >nul