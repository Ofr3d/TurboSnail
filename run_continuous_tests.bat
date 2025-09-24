@echo off
REM TurboSnail Continuous Testing Pipeline Runner
REM ==============================================

echo 🚀 Starting TurboSnail Continuous Testing Pipeline
echo ==============================================

REM Check if build directory exists
if not exist build (
    echo Creating build directory...
    cmake -B build -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON
)

REM Build the continuous testing executable
echo Building continuous testing executable...
cmake --build build --config Release --target turbo_snail_continuous_testing

if %ERRORLEVEL% NEQ 0 (
    echo ❌ Build failed! Please check the error messages above.
    pause
    exit /b 1
)

REM Create output directory
if not exist test_results mkdir test_results
if not exist test_results\reports mkdir test_results\reports
if not exist test_results\artifacts mkdir test_results\artifacts

REM Parse command line arguments
set "ARGS="
set "OUTPUT_DIR=test_results"
set "STOP_ON_FAILURE="

:parse_args
if "%~1"=="" goto end_parse
if "%~1"=="--output-dir" (
    set "OUTPUT_DIR=%~2"
    shift
    shift
    goto parse_args
)
if "%~1"=="--stop-on-failure" (
    set "STOP_ON_FAILURE=--stop-on-failure"
    shift
    goto parse_args
)
if "%~1"=="--help" goto show_help
set "ARGS=%ARGS% %~1"
shift
goto parse_args

:end_parse

REM Run the continuous testing pipeline
echo 🧪 Running continuous testing pipeline...
echo Output directory: %OUTPUT_DIR%
echo ==============================================

build\bin\Release\turbo_snail_continuous_testing.exe --output-dir %OUTPUT_DIR% %STOP_ON_FAILURE% %ARGS%

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ❌ Continuous testing pipeline failed!
    echo Check the reports in %OUTPUT_DIR%\reports\ for detailed results.
    pause
    exit /b 1
)

echo.
echo ✅ Continuous testing pipeline completed successfully!
echo.
echo 📊 Reports generated in: %OUTPUT_DIR%\reports\
echo 📋 Summary available in: %OUTPUT_DIR%\reports\summary.txt
echo 📈 Full report: %OUTPUT_DIR%\reports\pipeline_report.html
echo.
echo 🎉 Pipeline execution completed!

REM Open the HTML report if requested
if "%~1"=="--open-report" (
    echo Opening HTML report...
    start %OUTPUT_DIR%\reports\pipeline_report.html
)

pause
goto end

:show_help
echo TurboSnail Continuous Testing Pipeline Runner
echo ==============================================
echo.
echo Usage: run_continuous_tests.bat [options]
echo.
echo Options:
echo   --output-dir DIR       Output directory for reports (default: test_results)
echo   --stop-on-failure     Stop execution on first failure
echo   --open-report         Open HTML report after completion
echo   --help               Show this help message
echo.
echo Examples:
echo   run_continuous_tests.bat
echo   run_continuous_tests.bat --output-dir ./my_results
echo   run_continuous_tests.bat --stop-on-failure --open-report
echo.
pause

:end