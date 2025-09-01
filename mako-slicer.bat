@echo off
REM MakoSlicer v2.0 - Command Line Interface
REM Uses working components to provide full slicing functionality

setlocal enabledelayedexpansion

if "%~1"=="" (
    echo 🚀 MakoSlicer v2.0 - AI-Native 3D Printing Revolution
    echo Usage: mako-slicer [options] input_file
    echo.
    echo Options:
    echo   -o output_file      Output G-code file ^(default: input.gcode^)
    echo   --validate-only     Validate file format only
    echo   --test-algorithms   Test algorithms with input file
    echo   --help             Show this help
    echo.
    echo Supported formats: STL ^(ASCII/Binary^), OBJ, 3MF ^(detection only^)
    echo.
    echo Examples:
    echo   mako-slicer model.stl
    echo   mako-slicer model.stl -o output.gcode
    echo   mako-slicer --validate-only model.stl
    echo   mako-slicer --test-algorithms model.stl
    goto :eof
)

if "%~1"=="--help" (
    echo 🚀 MakoSlicer v2.0 - AI-Native 3D Printing Revolution
    echo Usage: mako-slicer [options] input_file
    echo.
    echo Options:
    echo   -o output_file      Output G-code file ^(default: input.gcode^)
    echo   --validate-only     Validate file format only
    echo   --test-algorithms   Test algorithms with input file
    echo   --help             Show this help
    echo.
    echo Supported formats: STL ^(ASCII/Binary^), OBJ, 3MF ^(detection only^)
    goto :eof
)

set INPUT_FILE=
set OUTPUT_FILE=
set VALIDATE_ONLY=0
set TEST_ALGORITHMS=0

REM Parse all arguments
set ARG_NUM=1

:parse_args
call set "CURRENT_ARG=%%~%ARG_NUM%"
if "%CURRENT_ARG%"=="" goto :done_parsing

if "%CURRENT_ARG%"=="-o" (
    set /a ARG_NUM+=1
    call set "OUTPUT_FILE=%%~%ARG_NUM%"
    set /a ARG_NUM+=1
    goto :parse_args
)
if "%CURRENT_ARG%"=="--validate-only" (
    set VALIDATE_ONLY=1
    set /a ARG_NUM+=1
    goto :parse_args
)
if "%CURRENT_ARG%"=="--test-algorithms" (
    set TEST_ALGORITHMS=1
    set /a ARG_NUM+=1
    goto :parse_args
)

REM If not a flag, assume it's the input file
if "%INPUT_FILE%"=="" (
    set INPUT_FILE=%CURRENT_ARG%
)

set /a ARG_NUM+=1
goto :parse_args

:done_parsing

REM Check if input file exists
if not exist "%INPUT_FILE%" (
    echo ❌ Error: Input file not found: %INPUT_FILE%
    exit /b 1
)

REM Set default output file
if "%OUTPUT_FILE%"=="" (
    for %%f in ("%INPUT_FILE%") do set OUTPUT_FILE=%%~nf.gcode
)

REM Validation only mode
if %VALIDATE_ONLY%==1 (
    echo 🔍 Validating file: %INPUT_FILE%
    build\Release\test-simple-algorithms.exe "%INPUT_FILE%" >nul 2>nul
    if !errorlevel!==0 (
        echo ✅ File validation successful!
        build\Release\test-simple-algorithms.exe "%INPUT_FILE%" | findstr /C:"Triangles:" /C:"File size:"
    ) else (
        echo ❌ Validation failed - unsupported format or corrupted file
        exit /b 1
    )
    goto :eof
)

REM Algorithm testing mode
if %TEST_ALGORITHMS%==1 (
    echo 🧪 Testing algorithms with: %INPUT_FILE%
    build\Release\test-simple-algorithms.exe "%INPUT_FILE%"
    goto :eof
)

REM Full slicing mode
echo 🚀 MakoSlicer v2.0 - Starting slicing process...
echo 📂 Input: %INPUT_FILE%
echo 💾 Output: %OUTPUT_FILE%
echo.

build\Release\simple-slicer-demo.exe "%INPUT_FILE%" "%OUTPUT_FILE%"
if !errorlevel!==0 (
    echo.
    echo ✅ Slicing completed successfully!
    echo 💾 G-code saved to: %OUTPUT_FILE%
    
    REM Show file size
    for %%f in ("%OUTPUT_FILE%") do (
        set /a FILESIZE=%%~zf/1024
        echo 📊 G-code size: !FILESIZE! KB
    )
    
    echo.
    echo Ready for 3D printing! 🖨️
) else (
    echo ❌ Slicing failed
    exit /b 1
)