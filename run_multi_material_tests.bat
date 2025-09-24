@echo off
REM TurboSnail Multi-Material Test Runner
REM This script runs comprehensive tests for the multi-material system

echo ================================================================
echo TURBOSNAIL MULTI-MATERIAL TEST SUITE
echo ================================================================
echo.

REM Check if the test executable exists
if not exist "bin\turbo_snail_multi_material_test.exe" (
    echo ERROR: Test executable not found!
    echo Please build the project first:
    echo   cmake --build build --config Release
    echo.
    pause
    exit /b 1
)

REM Change to build directory
cd /d build

REM Default test arguments
set TEST_ARGS=--verbose --report multi_material_test_report.html

REM Parse command line arguments
:parse_args
if "%1"=="" goto run_tests
if "%1"=="--unit-only" set TEST_ARGS=%TEST_ARGS% --unit-only
if "%1"=="--integration-only" set TEST_ARGS=%TEST_ARGS% --integration-only
if "%1"=="--performance-only" set TEST_ARGS=%TEST_ARGS% --performance-only
if "%1"=="--stress-only" set TEST_ARGS=%TEST_ARGS% --stress-only
if "%1"=="--memory-only" set TEST_ARGS=%TEST_ARGS% --memory-only
if "%1"=="--e2e-only" set TEST_ARGS=%TEST_ARGS% --e2e-only
if "%1"=="--no-report" set TEST_ARGS=%TEST_ARGS% --no-report
if "%1"=="--help" goto show_help
shift
goto parse_args

:run_tests
echo Running multi-material tests with arguments: %TEST_ARGS%
echo.

REM Run the tests
bin\turbo_snail_multi_material_test.exe %TEST_ARGS%

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ================================================================
    echo ALL TESTS PASSED SUCCESSFULLY!
    echo ================================================================
) else (
    echo.
    echo ================================================================
    echo TESTS FAILED! Check the output above for details.
    echo ================================================================
)

echo.
pause
exit /b %ERRORLEVEL%

:show_help
echo TurboSnail Multi-Material Test Runner
echo.
echo Usage: run_multi_material_tests.bat [options]
echo.
echo Options:
echo   --unit-only              Run only unit tests
echo   --integration-only       Run only integration tests
echo   --performance-only       Run only performance tests
echo   --stress-only            Run only stress tests
echo   --memory-only            Run only memory tests
echo   --e2e-only               Run only end-to-end tests
echo   --no-report              Don't generate HTML report
echo   --help                   Show this help message
echo.
echo Examples:
echo   run_multi_material_tests.bat                    # Run all tests
echo   run_multi_material_tests.bat --unit-only       # Run unit tests only
echo   run_multi_material_tests.bat --stress-only      # Run stress tests only
echo.
pause
exit /b 0