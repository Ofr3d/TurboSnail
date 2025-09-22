@echo off
echo Setting up Visual Studio 2022 build environment...

REM Try to find Visual Studio 2022
where cl >nul 2>nul
if %errorlevel% neq 0 (
    echo Visual Studio compiler not found in PATH. Setting up environment...

    REM Try to find VS 2022 in default locations
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    ) else (
        echo ERROR: Visual Studio 2022 not found!
        echo Please install Visual Studio 2022 with C++ development tools
        exit /b 1
    )
)

echo Building TurboSnail...

REM Clean build directory
if exist build rmdir /s /q build
mkdir build

REM Configure CMake
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo ERROR: CMake configuration failed!
    cd ..
    exit /b 1
)

echo Building project...
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo ERROR: Build failed!
    cd ..
    exit /b 1
)

echo Build completed successfully!
echo Executable location: build\Release\turbo-snail.exe
cd ..

pause