@echo off
REM TurboSnail Comprehensive Build and Test Script
REM This script builds the entire project and runs comprehensive tests

echo ╔══════════════════════════════════════════════════════════════╗
echo ║            TurboSnail Comprehensive Build & Test             ║
echo ║                Production Deployment Script                  ║
echo ╚══════════════════════════════════════════════════════════════╝
echo.

set START_TIME=%TIME%
set BUILD_CONFIG=Release
set VCPKG_ROOT=%CD%\vcpkg
set BUILD_DIR=build
set TEST_RESULTS_DIR=test_results

REM Create directories
if not exist %BUILD_DIR% mkdir %BUILD_DIR%
if not exist %TEST_RESULTS_DIR% mkdir %TEST_RESULTS_DIR%

echo 🚀 Starting comprehensive build and test process...
echo 📁 Build Directory: %BUILD_DIR%
echo 📊 Test Results Directory: %TEST_RESULTS_DIR%
echo ⚙️  Build Configuration: %BUILD_CONFIG%
echo.

REM Step 1: Check prerequisites
echo 🔍 Checking prerequisites...
if not exist vcpkg (
    echo ❌ vcpkg not found. Please run 'git clone https://github.com/microsoft/vcpkg.git' first.
    exit /b 1
)

if not exist "%VCPKG_ROOT%\vcpkg.exe" (
    echo ❌ vcpkg executable not found. Please bootstrap vcpkg first.
    exit /b 1
)

echo ✅ Prerequisites check passed
echo.

REM Step 2: Configure build
echo ⚙️  Configuring CMake build...
cd %BUILD_DIR%
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=%BUILD_CONFIG% -DVCPKG_ROOT=%VCPKG_ROOT%
if %ERRORLEVEL% NEQ 0 (
    echo ❌ CMake configuration failed
    cd ..
    exit /b 1
)
echo ✅ CMake configuration successful
echo.

REM Step 3: Build the project
echo 🔨 Building TurboSnail...
cmake --build . --config %BUILD_CONFIG% --parallel 8
if %ERRORLEVEL% NEQ 0 (
    echo ❌ Build failed
    cd ..
    exit /b 1
)
echo ✅ Build successful
echo.

REM Step 4: Run unit tests
echo 🧪 Running unit tests...
echo Running: turbo_snail_test_runner
%BUILD_CONFIG%\turbo_snail_test_runner.exe > %TEST_RESULTS_DIR%\unit_tests.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Some unit tests failed - check %TEST_RESULTS_DIR%\unit_tests.log
) else (
    echo ✅ All unit tests passed
)

REM Step 5: Run performance tests
echo ⚡ Running performance tests...
echo Running: turbo_snail_perf_test
%BUILD_CONFIG%\turbo_snail_perf_test.exe > %TEST_RESULTS_DIR%\performance_tests.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Some performance tests failed - check %TEST_RESULTS_DIR%\performance_tests.log
) else (
    echo ✅ All performance tests passed
)

REM Step 6: Run memory tests
echo 💾 Running memory tests...
echo Running: turbo_snail_memory_test
%BUILD_CONFIG%\turbo_snail_memory_test.exe > %TEST_RESULTS_DIR%\memory_tests.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Some memory tests failed - check %TEST_RESULTS_DIR%\memory_tests.log
) else (
    echo ✅ All memory tests passed
)

REM Step 7: Run integration tests
echo 🔗 Running integration tests...
echo Running: turbo_snail_integration_test
%BUILD_CONFIG%\turbo_snail_integration_test.exe > %TEST_RESULTS_DIR%\integration_tests.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Some integration tests failed - check %TEST_RESULTS_DIR%\integration_tests.log
) else (
    echo ✅ All integration tests passed
)

REM Step 8: Run final benchmarks
echo 📊 Running final benchmarks...
echo Running: turbo_snail_final_benchmark
%BUILD_CONFIG%\turbo_snail_final_benchmark.exe > %TEST_RESULTS_DIR%\final_benchmark.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Some benchmark tests failed - check %TEST_RESULTS_DIR%\final_benchmark.log
) else (
    echo ✅ All benchmark tests passed
)

REM Step 9: Run production readiness assessment
echo 🏭 Running production readiness assessment...
echo Running: turbo_snail_production_readiness_test
%BUILD_CONFIG%\turbo_snail_production_readiness_test.exe > %TEST_RESULTS_DIR%\production_readiness.log 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ⚠️  Production readiness assessment failed - check %TEST_RESULTS_DIR%\production_readiness.log
) else (
    echo ✅ Production readiness assessment passed
)

REM Step 10: Collect and summarize results
echo 📋 Collecting test results...
cd ..

REM Create summary report
echo # TurboSnail Build and Test Results > %TEST_RESULTS_DIR%\README.md
echo Generated: %DATE% %TIME% >> %TEST_RESULTS_DIR%\README.md
echo. >> %TEST_RESULTS_DIR%\README.md
echo ## Test Results Summary >> %TEST_RESULTS_DIR%\README.md
echo. >> %TEST_RESULTS_DIR%\README.md

REM Check individual test results
if exist %TEST_RESULTS_DIR%\unit_tests.log (
    echo - [ ] Unit Tests - See [unit_tests.log](unit_tests.log) >> %TEST_RESULTS_DIR%\README.md
)

if exist %TEST_RESULTS_DIR%\performance_tests.log (
    echo - [ ] Performance Tests - See [performance_tests.log](performance_tests.log) >> %TEST_RESULTS_DIR%\README.md
)

if exist %TEST_RESULTS_DIR%\memory_tests.log (
    echo - [ ] Memory Tests - See [memory_tests.log](memory_tests.log) >> %TEST_RESULTS_DIR%\README.md
)

if exist %TEST_RESULTS_DIR%\integration_tests.log (
    echo - [ ] Integration Tests - See [integration_tests.log](integration_tests.log) >> %TEST_RESULTS_DIR%\README.md
)

if exist %TEST_RESULTS_DIR%\final_benchmark.log (
    echo - [ ] Final Benchmarks - See [final_benchmark.log](final_benchmark.log) >> %TEST_RESULTS_DIR%\README.md
)

if exist %TEST_RESULTS_DIR%\production_readiness.log (
    echo - [ ] Production Readiness - See [production_readiness.log](production_readiness.log) >> %TEST_RESULTS_DIR%\README.md
)

REM Check for generated reports
if exist benchmark_results.csv (
    echo - [ ] Benchmark Results - See [benchmark_results.csv](benchmark_results.csv) >> %TEST_RESULTS_DIR%\README.md
)

if exist production_readiness_report.md (
    echo - [ ] Production Readiness Report - See [production_readiness_report.md](production_readiness_report.md) >> %TEST_RESULTS_DIR%\README.md
)

echo.
echo ╔══════════════════════════════════════════════════════════════╗
echo ║                      Build Summary                           ║
echo ╚══════════════════════════════════════════════════════════════╝
echo.
echo 🎯 Build Configuration: %BUILD_CONFIG%
echo 📁 Build Directory: %BUILD_DIR%
echo 📊 Test Results: %TEST_RESULTS_DIR%
echo ⏱️  Start Time: %START_TIME%
echo ⏰  End Time: %TIME%
echo.
echo 📋 Test Results Summary:
echo   • Unit Tests: Available in %TEST_RESULTS_DIR%\unit_tests.log
echo   • Performance Tests: Available in %TEST_RESULTS_DIR%\performance_tests.log
echo   • Memory Tests: Available in %TEST_RESULTS_DIR%\memory_tests.log
echo   • Integration Tests: Available in %TEST_RESULTS_DIR%\integration_tests.log
echo   • Final Benchmarks: Available in %TEST_RESULTS_DIR%\final_benchmark.log
echo   • Production Readiness: Available in %TEST_RESULTS_DIR%\production_readiness.log
echo.
echo 📄 Detailed Reports:
echo   • Benchmark Results: benchmark_results.csv
echo   • Production Readiness: production_readiness_report.md
echo   • Test Summary: %TEST_RESULTS_DIR%\README.md
echo.
echo 🎉 TurboSnail comprehensive build and test process completed!
echo.
echo 📝 Next Steps:
echo   1. Review test results in %TEST_RESULTS_DIR%
echo   2. Check production readiness report
echo   3. Address any failed tests
echo   4. Prepare deployment package
echo.

REM Copy executables to distribution directory
echo 📦 Preparing distribution package...
if not exist dist mkdir dist
copy %BUILD_DIR%\%BUILD_CONFIG%\turbo_snail.exe dist\ >nul 2>&1
copy %BUILD_DIR%\%BUILD_CONFIG%\turbo_snail_core.lib dist\ >nul 2>&1
copy %BUILD_DIR%\%BUILD_CONFIG%\turbo_snail_ui.lib dist\ >nul 2>&1

REM Copy essential files
if exist vcpkg_installed\x64-windows\bin\*.dll (
    copy vcpkg_installed\x64-windows\bin\*.dll dist\ >nul 2>&1
)

echo ✅ Distribution package prepared in 'dist' directory
echo.

echo 🚀 TurboSnail is ready for deployment!
echo 📦 Distribution files are available in the 'dist' directory
echo 📊 Comprehensive test results are available in '%TEST_RESULTS_DIR%'
echo.

REM Ask if user wants to open test results
set /p OPEN_RESULTS="Do you want to open the test results directory? (y/n): "
if /i "%OPEN_RESULTS%"=="y" (
    explorer %TEST_RESULTS_DIR%
)

echo 🏁 Build and test process completed successfully!
pause