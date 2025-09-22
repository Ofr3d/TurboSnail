@echo off
echo ====================================================
echo TurboSnail v1.0.0 - Complete OrcaSlicer Interface
echo ====================================================
echo.
echo Features Available:
echo [✓] 📁 Load File - Multi-format support (STL/OBJ/3MF/PLY/STEP)
echo [✓] 🎨 3D Rendering - DirectX11 hardware acceleration  
echo [✓] ⚙️ OrcaSlicer Settings - Complete parameter control
echo [✓] 🔄 Live Slicing - Real-time G-code generation
echo [✓] 🖨️ Printer Integration - Multi-printer support
echo [✓] 🎛️ Material Profiles - PLA/PETG/ABS/TPU presets
echo.
echo Starting TurboSnail GUI...
cd /d "D:\TurboSnail"

REM Try to launch the GUI
if exist "build\Release\turbo-snail-modern-gui.exe" (
    echo Launching TurboSnail GUI...
    start "TurboSnail Complete Interface" "build\Release\turbo-snail-modern-gui.exe"
    echo.
    echo GUI launched successfully!
    echo.
    echo USAGE INSTRUCTIONS:
    echo 1. Click "📁 Load File" to open file browser
    echo 2. Select any STL/OBJ/3MF model file
    echo 3. Adjust settings in the OrcaSlicer Settings window
    echo 4. Click "🔄 Slice Model" to generate G-code
    echo 5. View results in 3D viewer with interactive controls
    echo.
) else (
    echo Building TurboSnail GUI...
    cmake --build build --config Release --target turbo-snail-modern-gui
    if exist "build\Release\turbo-snail-modern-gui.exe" (
        echo Build successful! Launching...
        start "TurboSnail Complete Interface" "build\Release\turbo-snail-modern-gui.exe"
    ) else (
        echo Build failed. Check the logs above.
    )
)

echo Press any key to close...
pause