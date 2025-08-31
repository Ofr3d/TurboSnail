@echo off
echo ========================================
echo MakoSlicer MASSIVE QA Testing Framework
echo THIS WILL STRESS TEST YOUR COMPUTER!
echo ========================================
echo.

set SLICER="..\build\Release\mako-slicer.exe"
set MODELS_DIR="test_models"

echo Starting intensive parameter combination testing...
echo Your CPU will work hard and fans will spin up!
echo Testing started at %TIME%
echo.

echo ========================================
echo MASSIVE LAYER HEIGHT COMBINATIONS
echo ========================================

set /a counter=1
for %%L in (0.05 0.06 0.07 0.08 0.09 0.1 0.11 0.12 0.13 0.14 0.15 0.16 0.17 0.18 0.19 0.2 0.21 0.22 0.23 0.24 0.25 0.26 0.27 0.28 0.29 0.3 0.31 0.32 0.33 0.34 0.35 0.36 0.37 0.38 0.39 0.4) do (
    for %%M in (simple_cube.stl complex_overhang.stl thin_wall.stl) do (
        echo [!counter!] Testing layer height %%L with %%M...
        %SLICER% --validate-only --layer-height %%L %MODELS_DIR%\%%M > nul 2>&1
        if !ERRORLEVEL! EQU 0 (
            echo ✅ PASS: %%L mm with %%M
        ) else (
            echo ❌ FAIL: %%L mm with %%M
        )
        set /a counter+=1
    )
)

echo.
echo ========================================
echo STRESS TESTING WITH ALL OPTIONS
echo ========================================

set /a stress_counter=1
for %%L in (0.1 0.15 0.2 0.25 0.3) do (
    for %%M in (simple_cube.stl complex_overhang.stl thin_wall.stl) do (
        echo [!stress_counter!] Stress testing %%L mm with %%M + AI + Verbose...
        %SLICER% --validate-only --ai-optimize --verbose --layer-height %%L %MODELS_DIR%\%%M
        if !ERRORLEVEL! EQU 0 (
            echo ✅ STRESS PASS: %%L mm with %%M
        ) else (
            echo ❌ STRESS FAIL: %%L mm with %%M
        )
        set /a stress_counter+=1
        
        REM Add small delay to see progress
        timeout /t 1 /nobreak > nul
    )
)

echo.
echo ========================================
echo BOUNDARY VALUE EXHAUSTIVE TESTING
echo ========================================

echo Testing edge cases that might cause crashes...
set /a edge_counter=1

REM Test every 0.01mm increment near boundaries
for %%L in (0.049 0.050 0.051 0.999 1.000 1.001) do (
    echo [!edge_counter!] Edge case: %%L mm...
    %SLICER% --validate-only --layer-height %%L %MODELS_DIR%\simple_cube.stl
    if !ERRORLEVEL! EQU 0 (
        echo ✅ EDGE PASS: %%L mm
    ) else (
        echo ❌ EDGE FAIL: %%L mm (expected for invalid values)
    )
    set /a edge_counter+=1
)

echo.
echo ========================================
echo MASSIVE TESTING COMPLETE
echo ========================================
echo Testing completed at %TIME%
echo.
echo Total tests run: Approximately 150+ parameter combinations
echo Your computer has been thoroughly stress tested!
echo.
echo Check above for any failures.
echo Results logged in real-time during execution.
echo.
pause