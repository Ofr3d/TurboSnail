# TurboSnail Portable Installer Creator
# Creates a self-extracting archive for Windows distribution

Write-Host "🐌⚡ TurboSnail Portable Installer Creator" -ForegroundColor Cyan
Write-Host "=======================================================" -ForegroundColor Cyan

# Check if build exists
if (-not (Test-Path "build\Release\turbo-snail.exe")) {
    Write-Host "❌ ERROR: TurboSnail not built. Run cmake --build build --config Release first." -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Create distribution directory  
$distDir = "TurboSnail_Portable_v1.0.0"
if (Test-Path $distDir) {
    Write-Host "🧹 Cleaning existing distribution..." -ForegroundColor Yellow
    Remove-Item $distDir -Recurse -Force
    Start-Sleep -Seconds 1
}

Write-Host "📁 Creating distribution directory..." -ForegroundColor Green
try {
    New-Item -ItemType Directory -Path $distDir -Force | Out-Null
    Write-Host "✅ Directory created successfully: $distDir" -ForegroundColor Green
} catch {
    Write-Host "❌ Failed to create directory: $_" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Copy core files
Write-Host "📋 Copying core files..." -ForegroundColor Green
Copy-Item "build\Release\turbo-snail.exe" $distDir
Copy-Item "build\Release\turbo-snail-dashboard-console.exe" $distDir
Copy-Item "build\Release\turbo-snail-auto-demo.exe" $distDir  
Copy-Item "build\Release\turbo-snail-benchmark.exe" $distDir

# Copy DLL files
Write-Host "📚 Copying library files..." -ForegroundColor Green
Get-ChildItem "build\Release\*.dll" | Copy-Item -Destination $distDir

# Copy documentation
Write-Host "📖 Copying documentation..." -ForegroundColor Green
if (Test-Path "README.md") { Copy-Item "README.md" $distDir }
if (Test-Path "CLAUDE.md") { Copy-Item "CLAUDE.md" $distDir }

# Copy test models
Write-Host "🎯 Copying test models..." -ForegroundColor Green
try {
    New-Item -ItemType Directory -Path "$distDir\models" -Force | Out-Null
    if (Test-Path "tests\3dbenchy.stl") { Copy-Item "tests\3dbenchy.stl" "$distDir\models\" }
    if (Test-Path "tests\test_cube.3mf") { Copy-Item "tests\test_cube.3mf" "$distDir\models\" }
    if (Test-Path "tests\trophy-blank.stl") { Copy-Item "tests\trophy-blank.stl" "$distDir\models\" }
    Write-Host "✅ Models copied successfully" -ForegroundColor Green
} catch {
    Write-Host "⚠️  Warning: Could not copy test models: $_" -ForegroundColor Yellow
}

# Create launcher script
Write-Host "🚀 Creating launcher script..." -ForegroundColor Green
$launcherScript = @"
@echo off
title MakoSlicer - Next-Generation 3D Slicer
cls
echo.
echo ╔══════════════════════════════════════════════════════════════════════════════╗
echo ║                          🚀 MAKOSLICER v1.0.0                               ║
echo ║                    Next-Generation Production Slicer                        ║
echo ╚══════════════════════════════════════════════════════════════════════════════╝
echo.
echo Welcome to MakoSlicer! Choose an option:
echo.
echo [1] Launch MakoSlicer (Command Line)
echo [2] Launch Dashboard (Interactive)
echo [3] Launch Auto Demo
echo [4] Launch Benchmark Suite
echo [5] Open Models Folder
echo [Q] Quit
echo.
set /p choice="Enter your choice: "

if /i "%choice%"=="1" (
    echo.
    echo Starting MakoSlicer...
    turbo-snail.exe --help
    pause
) else if /i "%choice%"=="2" (
    echo.
    echo Starting Dashboard...
    turbo-snail-dashboard-console.exe
) else if /i "%choice%"=="3" (
    echo.
    echo Starting Auto Demo...
    turbo-snail-auto-demo.exe
) else if /i "%choice%"=="4" (
    echo.
    echo Starting Benchmark Suite...
    turbo-snail-benchmark.exe
) else if /i "%choice%"=="5" (
    echo.
    echo Opening models folder...
    explorer models
    pause
) else if /i "%choice%"=="q" (
    exit
) else (
    echo Invalid choice. Please try again.
    pause
    goto :start
)
goto :start
"@

try {
    $launcherScript | Out-File -FilePath "$distDir\Launch_MakoSlicer.bat" -Encoding ascii
    Write-Host "✅ Launcher script created successfully" -ForegroundColor Green
} catch {
    Write-Host "❌ Failed to create launcher script: $_" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Create README for portable version
$portableReadme = @"
# MakoSlicer Portable v1.0.0

## Next-Generation Production 3D Slicer

### Quick Start
1. Run `Launch_MakoSlicer.bat` to start
2. Choose from the menu options
3. Test models are included in the `models` folder

### Applications Included
- **turbo-snail.exe** - Core slicer (command line)
- **turbo-snail-dashboard-console.exe** - Interactive dashboard  
- **turbo-snail-auto-demo.exe** - Automated demonstration
- **turbo-snail-benchmark.exe** - Performance testing suite

### Supported File Formats
- STL (Binary and ASCII)
- OBJ (Wavefront)
- 3MF (Microsoft 3D Manufacturing Format)
- PLY (Stanford Polygon Library)
- STEP (Basic support)

### Command Line Usage
```
turbo-snail.exe "model.stl" -o "output.gcode"
turbo-snail.exe "model.stl" -o "output.gcode" --gpu -v
```

### Performance Features
- GPU acceleration (OpenCL)
- AI-powered orientation optimization
- Advanced Clipper2 polygon operations
- Multi-format file support
- Production-quality output

### System Requirements
- Windows 10/11 (64-bit)
- OpenCL compatible GPU (optional, for acceleration)
- 4GB RAM minimum (8GB+ recommended for large models)

For more information, see CLAUDE.md
"@

try {
    $portableReadme | Out-File -FilePath "$distDir\README_PORTABLE.txt" -Encoding utf8
    Write-Host "✅ README created successfully" -ForegroundColor Green
} catch {
    Write-Host "❌ Failed to create README: $_" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Create archive
Write-Host "📦 Creating ZIP archive..." -ForegroundColor Green
$archiveName = "MakoSlicer_Portable_v1.0.0.zip"
if (Test-Path $archiveName) { Remove-Item $archiveName }

Add-Type -AssemblyName "System.IO.Compression.FileSystem"
[System.IO.Compression.ZipFile]::CreateFromDirectory((Get-Item $distDir).FullName, $archiveName)

# Get file sizes
$dirSize = [math]::Round((Get-ChildItem $distDir -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB, 2)
$zipSize = [math]::Round((Get-Item $archiveName).Length / 1MB, 2)

Write-Host "✅ Portable installer created successfully!" -ForegroundColor Green
Write-Host "" 
Write-Host "📊 Distribution Statistics:" -ForegroundColor Cyan
Write-Host "   Folder size: $dirSize MB" -ForegroundColor White
Write-Host "   Archive size: $zipSize MB" -ForegroundColor White
Write-Host "   Files included: $((Get-ChildItem $distDir -Recurse -File).Count)" -ForegroundColor White
Write-Host ""
Write-Host "📦 Archive: $archiveName" -ForegroundColor Yellow
Write-Host "📁 Folder: $distDir" -ForegroundColor Yellow
Write-Host ""
Write-Host "🚀 Ready for distribution!" -ForegroundColor Green

Read-Host "Press Enter to exit"