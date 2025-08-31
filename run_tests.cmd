@echo off
echo 🧪 MakoSlicer Test Suite Runner
echo ===============================

REM Create build directory for tests if it doesn't exist
if not exist "build" mkdir build

REM Try to build the basic test framework first
echo Building basic test framework...
echo.

REM Navigate to build directory
cd build

REM Try to compile the basic test framework (no external dependencies)
g++ -std=c++17 -O2 -I.. -o test_framework.exe ..\tests\test_framework.cpp 2>nul

if exist test_framework.exe (
    echo ✅ Basic test framework built successfully
    echo.
    echo Running basic tests...
    echo.
    test_framework.exe
    echo.
) else (
    echo ⚠️  Could not build basic test framework with g++
    echo.
)

REM Try to build integration tests (requires MakoSlicer libraries)
echo Building integration tests...
echo.

REM This would require a proper CMake build with all libraries
REM For now, just check if we can compile without linking
g++ -std=c++17 -I.. -fsyntax-only ..\tests\test_mako_integration.cpp 2>nul

if %ERRORLEVEL% EQU 0 (
    echo ✅ Integration test syntax check passed
    echo   (Full integration tests require cmake --build build --config Release)
    echo.
) else (
    echo ⚠️  Integration test syntax check failed
    echo   This is expected if libraries aren't installed yet
    echo.
)

REM Return to main directory
cd ..

echo Test runner completed.
echo.
echo To run full integration tests:
echo 1. Install required libraries (see SETUP_LIBRARIES.md)
echo 2. Run: cmake --build build --config Release
echo 3. Run: .\build\Release\mako-slicer.exe --validate-only test_files\simple_cube.stl
echo.
pause