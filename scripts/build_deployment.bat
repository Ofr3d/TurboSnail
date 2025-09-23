@echo off
REM TurboSnail Deployment Build Script
REM Automated build system for creating deployment packages

echo TurboSnail Deployment Build System
echo ===================================

REM Set variables
set SCRIPT_DIR=%~dp0
set ROOT_DIR=%SCRIPT_DIR%\..
set BUILD_DIR=%ROOT_DIR%\build\dist
set DIST_DIR=%ROOT_DIR%\dist
set VCPKG_DIR=%ROOT_DIR%\vcpkg

REM Parse command line arguments
set BUILD_TYPE=release
set SKIP_TESTS=false
set CREATE_INSTALLER=true
set CREATE_PORTABLE=true
set VERSION_BUMP=build

:parse_args
if "%~1"=="" goto :start_build
if "%~1"=="--debug" set BUILD_TYPE=debug & shift & goto :parse_args
if "%~1"=="--release" set BUILD_TYPE=release & shift & goto :parse_args
if "%~1"=="--skip-tests" set SKIP_TESTS=true & shift & goto :parse_args
if "%~1"=="--no-installer" set CREATE_INSTALLER=false & shift & goto :parse_args
if "%~1"=="--no-portable" set CREATE_PORTABLE=false & shift & goto :parse_args
if "%~1"=="--version-bump" set VERSION_BUMP=%~2 & shift & shift & goto :parse_args
echo Unknown argument: %~1
exit /b 1

:start_build
echo Build configuration:
echo - Build type: %BUILD_TYPE%
echo - Skip tests: %SKIP_TESTS%
echo - Create installer: %CREATE_INSTALLER%
echo - Create portable: %CREATE_PORTABLE%
echo - Version bump: %VERSION_BUMP%
echo.

REM Check prerequisites
echo Checking prerequisites...

REM Check Python
python --version >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Python is required but not found
    exit /b 1
)

REM Check CMake
cmake --version >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake is required but not found
    exit /b 1
)

REM Check Visual Studio
where cl >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Visual Studio compiler is required but not found
    echo Please run this script from Visual Studio Developer Command Prompt
    exit /b 1
)

REM Check NSIS (if creating installer)
if "%CREATE_INSTALLER%"=="true" (
    where makensis >nul 2>&1
    if %ERRORLEVEL% NEQ 0 (
        echo ERROR: NSIS is required but not found
        echo Please install NSIS from https://nsis.sourceforge.io/
        exit /b 1
    )
)

echo All prerequisites found
echo.

REM Create clean build directory
echo Creating clean build directory...
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

REM Bump version
echo Bumping version...
cd "%SCRIPT_DIR%"
python version_manager.py --bump %VERSION_BUMP%
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Failed to bump version
    exit /b 1
)

REM Generate version files
echo Generating version files...
python version_manager.py --gen-header "%ROOT_DIR%\cmake\version.h"
python version_manager.py --gen-cmake "%ROOT_DIR%\cmake\version.cmake"
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Failed to generate version files
    exit /b 1
)

REM Configure CMake
echo Configuring CMake...
cd "%BUILD_DIR%"
cmake -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
      -DCMAKE_TOOLCHAIN_FILE="%VCPKG_DIR%\scripts\buildsystems\vcpkg.cmake" ^
      -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
      -P "%ROOT_DIR%\CMakeLists_dist.txt"
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake configuration failed
    exit /b 1
)

REM Build project
echo Building project...
cmake --build . --config %BUILD_TYPE% --parallel 4
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Build failed
    exit /b 1
)

REM Run tests (if not skipped)
if "%SKIP_TESTS%"=="false" (
    echo Running tests...
    ctest --config %BUILD_TYPE% --output-on-failure
    if %ERRORLEVEL% NEQ 0 (
        echo ERROR: Tests failed
        exit /b 1
    )
)

REM Create distribution directory
echo Creating distribution directory...
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%DIST_DIR%"

REM Copy built files
echo Copying built files...
xcopy /y "%BUILD_DIR%\TurboSnail.exe" "%DIST_DIR%\bin\"
xcopy /y "%BUILD_DIR%\*.dll" "%DIST_DIR%\bin\"

REM Copy configuration files
echo Copying configuration files...
xcopy /y /s "%ROOT_DIR%\config" "%DIST_DIR%\config\"

REM Create documentation
echo Creating documentation...
mkdir "%DIST_DIR%\docs"
copy "%ROOT_DIR%\README.md" "%DIST_DIR%\docs\"
copy "%ROOT_DIR%\TURBOSNAIL_DOCUMENTATION.md" "%DIST_DIR%\docs\"
copy "%ROOT_DIR%\CLAUDE.md" "%DIST_DIR%\docs\"

REM Create installer (if requested)
if "%CREATE_INSTALLER%"=="true" (
    echo Creating installer...
    cd "%ROOT_DIR%\installer"
    makensis TurboSnail_Installer_Pro.nsi
    if %ERRORLEVEL% NEQ 0 (
        echo ERROR: Installer creation failed
        exit /b 1
    )
    copy "TurboSnail_*.exe" "%DIST_DIR%\"
    echo Installer created successfully
)

REM Create portable version (if requested)
if "%CREATE_PORTABLE%"=="true" (
    echo Creating portable version...
    cd "%SCRIPT_DIR%"
    call create_portable.bat
    if %ERRORLEVEL% NEQ 0 (
        echo ERROR: Portable version creation failed
        exit /b 1
    )
    xcopy /y "%ROOT_DIR%\dist\portable\*.zip" "%DIST_DIR%\"
    echo Portable version created successfully
)

REM Create release notes
echo Creating release notes...
cd "%SCRIPT_DIR%"
python -c "
import json
import os
import sys

# Load version info
try:
    with open('version.json', 'r') as f:
        version = json.load(f)
except FileNotFoundError:
    version = {'major': 1, 'minor': 0, 'patch': 0, 'build': 0, 'build_type': 'release'}

version_str = f\"{version['major']}.{version['minor']}.{version['patch']}\"
if version['build_type'] != 'release':
    version_str += f\"-{version['build_type']}.{version['build']}\"

# Generate release notes
release_notes = f'''# TurboSnail Release {version_str}

## Release Information
- **Version**: {version_str}
- **Build Date**: {version.get('date', 'Unknown')}
- **Build Type**: {version.get('build_type', 'release')}
- **Platform**: Windows x64

## What's New

### Features
- Professional 3D printing slicer with advanced AI features
- Multi-format support: STL, OBJ, 3MF, PLY, STEP
- Advanced slicing algorithms with GPU acceleration
- AI-powered orientation optimization
- Comprehensive material and printer profiles

### Improvements
- Enhanced performance and stability
- Improved user interface with OrcaSlicer-inspired design
- Better error handling and diagnostics
- Optimized memory usage and file processing

### Bug Fixes
- Fixed various stability issues
- Improved mesh processing accuracy
- Enhanced G-code generation

## Installation Options

### Standard Installer
- Download and run TurboSnail_{version_str}_Setup.exe
- Follow the installation wizard
- Requires administrative privileges

### Portable Version
- Download TurboSnail_Portable_{version_str}.zip
- Extract to desired location
- Run Start_TurboSnail.bat to launch

## System Requirements
- Windows 10 or later (64-bit)
- .NET Framework 4.8 or later
- Visual C++ Redistributable 2022
- 4GB RAM minimum (8GB recommended)
- 500MB disk space for installation

## Support
- Documentation: Available in docs/ directory
- Issues: Report bugs on GitHub
- Community: Join our Discord server

---

Built with care by the TurboSnail team
'''

# Write release notes
with open('%DIST_DIR%\\RELEASE_NOTES.txt', 'w') as f:
    f.write(release_notes)

print('Release notes created successfully')
"

REM Create checksums
echo Creating checksums...
cd "%DIST_DIR%"
for %%f in (*.exe *.zip) do (
    certutil -hashfile "%%f" SHA256 > "%%f.sha256"
)

REM Create final package info
echo Creating package information...
(
echo TurboSnail Deployment Package
echo ==============================
echo Version: %VERSION_STR%
echo Build Date: %DATE% %TIME%
echo Build Type: %BUILD_TYPE%
echo.
echo Package Contents:
echo.
dir /b *.exe *.zip *.sha256
echo.
echo Checksums Verification:
echo for /f "tokens=1,2" %%%%i in ('type "%%f.sha256"') do (
echo     if not "%%%%i"=="%%j" echo Checksum mismatch: %%f
echo )
) > PACKAGE_INFO.txt

echo.
echo Build completed successfully!
echo.
echo Package location: %DIST_DIR%
echo.
echo Files created:
dir "%DIST_DIR%" /b
echo.
echo Done!

pause