@echo off
title TurboSnail Slicer Launcher
color 0A
echo.
echo        🐌 ═══════════════════════════════════════════════════════════════
echo        🐌     T U R B O   S N A I L   S L I C E R   L A U N C H E R
echo        🐌 ═══════════════════════════════════════════════════════════════
echo.
cd /d "%~dp0"

:MAIN_MENU
echo        What would you like to do?
echo.
echo        [1] 🎮 Launch Console GUI (Interactive Mode)
echo        [2] ⚡ Launch Command Line Interface  
echo        [3] 🚀 Quick Slice (Select file and slice)
echo        [4] 📁 Open Build Directory
echo        [5] ❌ Exit
echo.
set /p choice="        Enter your choice (1-5): "

if "%choice%"=="1" goto LAUNCH_GUI
if "%choice%"=="2" goto LAUNCH_CLI
if "%choice%"=="3" goto QUICK_SLICE
if "%choice%"=="4" goto OPEN_DIR
if "%choice%"=="5" goto EXIT
goto MAIN_MENU

:LAUNCH_GUI
echo.
echo        🎮 Launching Console GUI...
if exist "build\Release\turbo-snail-console-gui.exe" (
    start "" "build\Release\turbo-snail-console-gui.exe"
    echo        ✅ Console GUI launched successfully!
) else (
    echo        ❌ Console GUI not found. Please build the project first.
)
echo.
pause
goto MAIN_MENU

:LAUNCH_CLI
echo.
echo        ⚡ Opening Command Line Interface...
echo        📝 Type 'turbo-snail.exe --help' for usage instructions
echo.
if exist "build\Release\turbo-snail.exe" (
    cmd /k "cd /d build\Release && echo TurboSnail Command Line Ready"
) else (
    echo        ❌ TurboSnail executable not found. Please build the project first.
    pause
    goto MAIN_MENU
)

:QUICK_SLICE
echo.
echo        🚀 Quick Slice Mode
echo        📁 Please select your 3D model file...
echo.

rem Use PowerShell to show file dialog
powershell -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.OpenFileDialog; $f.Filter = '3D Model Files|*.stl;*.obj;*.3mf;*.step;*.ply|All Files|*.*'; $f.Title = 'Select 3D Model to Slice'; if($f.ShowDialog() -eq 'OK') { Write-Output $f.FileName }" > temp_file.txt

set /p INPUT_FILE=<temp_file.txt
del temp_file.txt

if "%INPUT_FILE%"=="" (
    echo        ❌ No file selected.
    pause
    goto MAIN_MENU
)

echo        📥 Selected: %INPUT_FILE%
echo.

rem Generate output filename
for %%f in ("%INPUT_FILE%") do (
    set "OUTPUT_FILE=%%~dpnf.gcode"
)

echo        💾 Output will be: %OUTPUT_FILE%
echo.
echo        🚀 Starting slicing process...

if exist "build\Release\turbo-snail.exe" (
    "build\Release\turbo-snail.exe" "%INPUT_FILE%" -o "%OUTPUT_FILE%" -v
    echo.
    if exist "%OUTPUT_FILE%" (
        echo        ✅ Slicing completed successfully!
        echo        📄 Output saved to: %OUTPUT_FILE%
    ) else (
        echo        ❌ Slicing failed or output file not created.
    )
) else (
    echo        ❌ TurboSnail executable not found. Please build the project first.
)
echo.
pause
goto MAIN_MENU

:OPEN_DIR
echo.
echo        📁 Opening build directory...
if exist "build\Release" (
    start "" "build\Release"
    echo        ✅ Directory opened!
) else (
    echo        ❌ Build directory not found.
)
echo.
pause
goto MAIN_MENU

:EXIT
echo.
echo        👋 Thanks for using TurboSnail Slicer!
echo.
timeout /t 2 /nobreak >nul
exit
