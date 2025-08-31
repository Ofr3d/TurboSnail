@echo off
echo ========================================
echo MakoSlicer Basic QA Testing Framework
echo ========================================
echo.

set SLICER="..\build\Release\mako-slicer.exe"
set MODELS_DIR="test_models"

echo Testing slicer executable: %SLICER%
echo Test models directory: %MODELS_DIR%
echo.

echo ========================================
echo SMOKE TESTS - Default Parameters
echo ========================================

echo [1/3] Testing simple cube with default settings...
%SLICER% --validate-only --layer-height 0.2 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Simple cube validation
) else (
    echo ❌ FAIL: Simple cube validation failed
)
echo.

echo [2/3] Testing complex overhang model...
%SLICER% --validate-only --layer-height 0.2 %MODELS_DIR%\complex_overhang.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Complex overhang validation
) else (
    echo ❌ FAIL: Complex overhang validation failed
)
echo.

echo [3/3] Testing thin wall model...
%SLICER% --validate-only --layer-height 0.2 %MODELS_DIR%\thin_wall.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Thin wall validation
) else (
    echo ❌ FAIL: Thin wall validation failed
)
echo.

echo ========================================
echo BOUNDARY VALUE TESTS
echo ========================================

echo [1/6] Testing minimum layer height (0.05mm)...
%SLICER% --validate-only --layer-height 0.05 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Min layer height (0.05mm)
) else (
    echo ❌ FAIL: Min layer height (0.05mm)
)
echo.

echo [2/6] Testing maximum layer height (1.0mm)...
%SLICER% --validate-only --layer-height 1.0 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Max layer height (1.0mm)
) else (
    echo ❌ FAIL: Max layer height (1.0mm)
)
echo.

echo [3/6] Testing invalid layer height (too small - 0.01mm)...
%SLICER% --validate-only --layer-height 0.01 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% NEQ 0 (
    echo ✅ PASS: Invalid layer height correctly rejected (0.01mm)
) else (
    echo ❌ FAIL: Invalid layer height should have been rejected (0.01mm)
)
echo.

echo [4/6] Testing invalid layer height (too large - 2.0mm)...
%SLICER% --validate-only --layer-height 2.0 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% NEQ 0 (
    echo ✅ PASS: Invalid layer height correctly rejected (2.0mm)
) else (
    echo ❌ FAIL: Invalid layer height should have been rejected (2.0mm)
)
echo.

echo [5/6] Testing with AI optimization enabled...
%SLICER% --validate-only --ai-optimize --layer-height 0.2 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: AI optimization enabled
) else (
    echo ❌ FAIL: AI optimization failed
)
echo.

echo [6/6] Testing verbose output mode...
%SLICER% --validate-only --verbose --layer-height 0.2 %MODELS_DIR%\simple_cube.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Verbose mode enabled
) else (
    echo ❌ FAIL: Verbose mode failed
)
echo.

echo ========================================
echo STRESS TESTS
echo ========================================

echo [1/3] Testing very fine layer height with complex model...
%SLICER% --validate-only --layer-height 0.1 %MODELS_DIR%\complex_overhang.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Fine layer height stress test
) else (
    echo ❌ FAIL: Fine layer height stress test
)
echo.

echo [2/3] Testing coarse layer height with thin wall...
%SLICER% --validate-only --layer-height 0.3 %MODELS_DIR%\thin_wall.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: Coarse layer height stress test
) else (
    echo ❌ FAIL: Coarse layer height stress test
)
echo.

echo [3/3] Testing all features combined...
%SLICER% --validate-only --verbose --ai-optimize --layer-height 0.15 %MODELS_DIR%\complex_overhang.stl
if %ERRORLEVEL% EQU 0 (
    echo ✅ PASS: All features combined stress test
) else (
    echo ❌ FAIL: All features combined stress test
)
echo.

echo ========================================
echo QA Testing Complete
echo ========================================
echo.
echo All basic parameter validation tests completed.
echo Check the results above for any failures.
echo.
echo For comprehensive testing with all 250+ parameters,
echo install Python and run: python test_framework.py
echo.
pause