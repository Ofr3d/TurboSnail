@echo off
REM TurboSnail Portable Package Creator
REM Creates a portable version that doesn't require installation

echo Creating TurboSnail Portable Package...

REM Set variables
set VERSION=1.0.0
set PORTABLE_DIR=TurboSnail_Portable_%VERSION%
set BUILD_DIR=build\dist
set DIST_DIR=dist\portable

REM Create portable directory structure
echo Creating portable directory structure...
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%DIST_DIR%"
mkdir "%DIST_DIR%\%PORTABLE_DIR%"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\bin"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\config"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\examples"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\docs"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\profiles"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\temp"
mkdir "%DIST_DIR%\%PORTABLE_DIR%\slices"

REM Copy application files
echo Copying application files...
if exist "%BUILD_DIR%\TurboSnail.exe" (
    copy "%BUILD_DIR%\TurboSnail.exe" "%DIST_DIR%\%PORTABLE_DIR%\bin\" >nul
    echo TurboSnail.exe copied successfully
) else (
    echo ERROR: TurboSnail.exe not found in %BUILD_DIR%
    echo Please build the distribution version first using: cmake -DCMAKE_BUILD_TYPE=Release -P CMakeLists_dist.txt
    pause
    exit /b 1
)

REM Copy dependencies
echo Copying dependencies...
copy "%BUILD_DIR%\*.dll" "%DIST_DIR%\%PORTABLE_DIR%\bin\" >nul

REM Copy configuration files
echo Copying configuration files...
xcopy /y /s "config\*" "%DIST_DIR%\%PORTABLE_DIR%\config\" >nul

REM Copy example files
echo Copying example files...
if exist "examples\*" (
    xcopy /y "examples\*" "%DIST_DIR%\%PORTABLE_DIR%\examples\" >nul
) else (
    echo Warning: No examples directory found
)

REM Copy documentation
echo Copying documentation...
copy "README.md" "%DIST_DIR%\%PORTABLE_DIR%\docs\" >nul
copy "TURBOSNAIL_DOCUMENTATION.md" "%DIST_DIR%\%PORTABLE_DIR%\docs\" >nul
if exist "CLAUDE.md" copy "CLAUDE.md" "%DIST_DIR%\%PORTABLE_DIR%\docs\" >nul

REM Create portable configuration
echo Creating portable configuration...
(
echo [Portable]
echo version=%VERSION%
echo created=%date%
echo portable_mode=true
echo data_dir=portable_data
echo temp_dir=temp
echo log_dir=logs
echo profile_dir=profiles
echo slice_dir=slices
) > "%DIST_DIR%\%PORTABLE_DIR%\portable.ini"

REM Create launcher script
echo Creating launcher script...
(
echo @echo off
echo REM TurboSnail Portable Launcher
echo setlocal
echo cd /d "%~dp0"
echo if not exist "portable_data" mkdir "portable_data"
echo if not exist "logs" mkdir "logs"
echo if not exist "temp" mkdir "temp"
echo if not exist "profiles" mkdir "profiles"
echo if not exist "slices" mkdir "slices"
echo start "" "bin\TurboSnail.exe" --portable --data-dir=portable_data --config-dir=config --temp-dir=temp
echo endlocal
) > "%DIST_DIR%\%PORTABLE_DIR%\Start_TurboSnail.bat"

REM Create readme
echo Creating readme...
(
echo TurboSnail Portable v%VERSION%
echo =============================
echo.
echo This is a portable version of TurboSnail that doesn't require installation.
echo.
echo Requirements:
echo - Windows 10 or later
echo - .NET Framework 4.8 or later
echo - Visual C++ Redistributable 2022
echo.
echo Usage:
echo 1. Extract the entire archive to a directory
echo 2. Run Start_TurboSnail.bat to launch the application
echo 3. All settings and files will be stored in the portable_data directory
echo.
echo Directory Structure:
echo - bin\           - Application files
echo - config\        - Configuration files
echo - examples\     - Sample 3D models
echo - docs\          - Documentation
echo - profiles\      - Printer profiles and settings
echo - temp\          - Temporary files
echo - slices\        - Generated G-code files
echo - portable_data\ - User data and settings
echo - logs\          - Log files
echo.
echo Notes:
echo - The application will run without admin rights
echo - All file associations must be set manually
echo - Updates must be downloaded and installed manually
echo.
echo For more information, visit: https://turbosnail.com
) > "%DIST_DIR%\%PORTABLE_DIR%\README_PORTABLE.txt"

REM Create package
echo Creating package...
cd "%DIST_DIR%"
if exist "%PORTABLE_DIR%.zip" del "%PORTABLE_DIR%.zip"
powershell -Command "Compress-Archive -Path '%PORTABLE_DIR%' -DestinationPath '%PORTABLE_DIR%.zip' -Force"
cd ..\..

echo.
echo Portable package created successfully!
echo Location: %DIST_DIR%\%PORTABLE_DIR%.zip
echo.
echo Package contents:
dir "%DIST_DIR%\%PORTABLE_DIR%" /s /b
echo.
echo Done!

pause