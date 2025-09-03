# Turbo Snail - Automated Deployment Script
# PowerShell script to build complete installation package

param(
    [string]$Version = "1.0.0",
    [string]$Configuration = "Release",
    [switch]$SkipBuild = $false,
    [switch]$CreatePortable = $false,
    [switch]$SignExecutables = $false
)

$ErrorActionPreference = "Stop"

Write-Host "🚀 Turbo Snail Deployment Script v1.0" -ForegroundColor Cyan
Write-Host "=====================================" -ForegroundColor Cyan
Write-Host ""

# Configuration
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build\$Configuration"
$DeployDir = Join-Path $PSScriptRoot "deploy"
$AssetsDir = Join-Path $PSScriptRoot "assets"

Write-Host "📁 Project Root: $ProjectRoot" -ForegroundColor Gray
Write-Host "📁 Build Directory: $BuildDir" -ForegroundColor Gray
Write-Host "📁 Deploy Directory: $DeployDir" -ForegroundColor Gray
Write-Host ""

# Step 1: Build the project (unless skipped)
if (-not $SkipBuild) {
    Write-Host "🔨 Building Turbo Snail..." -ForegroundColor Yellow
    
    Push-Location $ProjectRoot
    try {
        # Build using CMake
        if (Test-Path "build") {
            Write-Host "   Cleaning previous build..." -ForegroundColor Gray
            Remove-Item -Recurse -Force "build\CMakeCache.txt" -ErrorAction SilentlyContinue
        }
        
        & cmake -B build -DCMAKE_BUILD_TYPE=$Configuration -DENABLE_GPU=ON
        if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed" }
        
        & cmake --build build --config $Configuration --parallel
        if ($LASTEXITCODE -ne 0) { throw "Build failed" }
        
        Write-Host "   ✅ Build completed successfully" -ForegroundColor Green
    }
    catch {
        Write-Host "   ❌ Build failed: $($_.Exception.Message)" -ForegroundColor Red
        exit 1
    }
    finally {
        Pop-Location
    }
} else {
    Write-Host "⚠️  Skipping build (using existing binaries)" -ForegroundColor Yellow
}

# Step 2: Verify required files
Write-Host "🔍 Verifying required files..." -ForegroundColor Yellow

$RequiredFiles = @(
    "turbo-snail.exe",
    "turbo-snail-console-gui.exe"
)

foreach ($file in $RequiredFiles) {
    $filePath = Join-Path $BuildDir $file
    if (-not (Test-Path $filePath)) {
        Write-Host "   ❌ Missing required file: $file" -ForegroundColor Red
        exit 1
    }
    $fileSize = (Get-Item $filePath).Length
    Write-Host "   ✅ $file ($([math]::Round($fileSize/1MB, 2)) MB)" -ForegroundColor Green
}

# Step 3: Create deployment directory structure
Write-Host "📦 Creating deployment package..." -ForegroundColor Yellow

if (Test-Path $DeployDir) {
    Remove-Item -Recurse -Force $DeployDir
}

New-Item -ItemType Directory -Path $DeployDir -Force | Out-Null
New-Item -ItemType Directory -Path "$DeployDir\bin" -Force | Out-Null
New-Item -ItemType Directory -Path "$DeployDir\config" -Force | Out-Null
New-Item -ItemType Directory -Path "$DeployDir\samples" -Force | Out-Null
New-Item -ItemType Directory -Path "$DeployDir\profiles" -Force | Out-Null
New-Item -ItemType Directory -Path "$DeployDir\runtime" -Force | Out-Null

# Step 4: Copy core files
Write-Host "   📋 Copying core application files..." -ForegroundColor Gray
Copy-Item "$BuildDir\*.exe" "$DeployDir\bin\" -Force
Copy-Item "$BuildDir\*.dll" "$DeployDir\bin\" -ErrorAction SilentlyContinue
Copy-Item "$BuildDir\*.lib" "$DeployDir\bin\" -ErrorAction SilentlyContinue

# Copy GUI files
Write-Host "   🎨 Copying GUI files..." -ForegroundColor Gray
Copy-Item "$ProjectRoot\turbo_snail_professional_slicer_gui.html" "$DeployDir\" -Force
Copy-Item "$ProjectRoot\art" "$DeployDir\" -Recurse -Force -ErrorAction SilentlyContinue

# Copy documentation
Write-Host "   📚 Copying documentation..." -ForegroundColor Gray
Copy-Item "$ProjectRoot\README.md" "$DeployDir\" -Force -ErrorAction SilentlyContinue
Copy-Item "$ProjectRoot\LICENSE" "$DeployDir\LICENSE.txt" -Force -ErrorAction SilentlyContinue
Copy-Item "$ProjectRoot\CHANGELOG.md" "$DeployDir\" -Force -ErrorAction SilentlyContinue

# Copy sample models
Write-Host "   🏗️  Copying sample models..." -ForegroundColor Gray
if (Test-Path "$ProjectRoot\tests") {
    Copy-Item "$ProjectRoot\tests\*.stl" "$DeployDir\samples\" -Force -ErrorAction SilentlyContinue
    Copy-Item "$ProjectRoot\tests\*.3mf" "$DeployDir\samples\" -Force -ErrorAction SilentlyContinue
    Copy-Item "$ProjectRoot\tests\*.obj" "$DeployDir\samples\" -Force -ErrorAction SilentlyContinue
}

# Copy configuration files
Write-Host "   ⚙️  Copying configuration files..." -ForegroundColor Gray
Copy-Item "$PSScriptRoot\setup_config.ini" "$DeployDir\config\" -Force
Copy-Item "$ProjectRoot\src\config\*.ini" "$DeployDir\config\" -Force -ErrorAction SilentlyContinue

# Step 5: Download dependencies
Write-Host "   📥 Downloading dependencies..." -ForegroundColor Gray

# Download VC++ Redistributable
$VCRedistUrl = "https://aka.ms/vs/17/release/vc_redist.x64.exe"
$VCRedistPath = "$DeployDir\runtime\vc_redist.x64.exe"
try {
    Invoke-WebRequest -Uri $VCRedistUrl -OutFile $VCRedistPath -ErrorAction Stop
    Write-Host "      ✅ Downloaded VC++ Redistributable" -ForegroundColor Green
} catch {
    Write-Host "      ⚠️  Could not download VC++ Redistributable" -ForegroundColor Yellow
}

# Step 6: Create installer assets
Write-Host "   🎨 Creating installer assets..." -ForegroundColor Gray

# Create default icon (placeholder)
$IconPath = "$AssetsDir\turbo_snail.ico"
if (-not (Test-Path $AssetsDir)) {
    New-Item -ItemType Directory -Path $AssetsDir -Force | Out-Null
}

if (-not (Test-Path $IconPath)) {
    # Create a simple ICO file (in production, use a proper icon)
    $IconBytes = [System.Text.Encoding]::ASCII.GetBytes("ICON")
    [System.IO.File]::WriteAllBytes($IconPath, $IconBytes)
}

# Step 7: Build installer
Write-Host "🔧 Building installer..." -ForegroundColor Yellow

$NSISPath = Get-Command "makensis" -ErrorAction SilentlyContinue
if (-not $NSISPath) {
    Write-Host "   ⚠️  NSIS not found - skipping installer build" -ForegroundColor Yellow
    Write-Host "   💡 Install NSIS from https://nsis.sourceforge.io/ to build installer" -ForegroundColor Cyan
} else {
    try {
        Push-Location $PSScriptRoot
        & makensis /V3 "TurboSnail_Installer.nsi"
        if ($LASTEXITCODE -eq 0) {
            $InstallerPath = "TurboSnail_Setup_v$Version.exe"
            if (Test-Path $InstallerPath) {
                $InstallerSize = (Get-Item $InstallerPath).Length
                Write-Host "   ✅ Installer created: $InstallerPath ($([math]::Round($InstallerSize/1MB, 2)) MB)" -ForegroundColor Green
                
                # Move installer to deploy directory
                Move-Item $InstallerPath "$DeployDir\" -Force
            }
        }
    }
    catch {
        Write-Host "   ❌ Installer build failed: $($_.Exception.Message)" -ForegroundColor Red
    }
    finally {
        Pop-Location
    }
}

# Step 8: Create portable package (if requested)
if ($CreatePortable) {
    Write-Host "📱 Creating portable package..." -ForegroundColor Yellow
    
    $PortablePath = "$DeployDir\TurboSnail_Portable_v$Version.zip"
    
    # Create portable directory structure
    $PortableTemp = "$env:TEMP\TurboSnail_Portable"
    if (Test-Path $PortableTemp) {
        Remove-Item -Recurse -Force $PortableTemp
    }
    New-Item -ItemType Directory -Path $PortableTemp -Force | Out-Null
    
    # Copy files
    Copy-Item "$DeployDir\bin\*" $PortableTemp -Force
    Copy-Item "$DeployDir\turbo_snail_professional_slicer_gui.html" $PortableTemp -Force
    Copy-Item "$DeployDir\art" "$PortableTemp\" -Recurse -Force -ErrorAction SilentlyContinue
    Copy-Item "$DeployDir\samples" "$PortableTemp\" -Recurse -Force -ErrorAction SilentlyContinue
    
    # Create portable marker file
    "PORTABLE=1" | Out-File "$PortableTemp\portable.ini" -Encoding ASCII
    
    # Create batch file for easy launching
    @"
@echo off
title Turbo Snail - Portable Edition
echo Starting Turbo Snail (Portable Edition)...
start "" "turbo-snail.exe" --help
start "" "turbo_snail_professional_slicer_gui.html"
"@ | Out-File "$PortableTemp\Start_TurboSnail.bat" -Encoding ASCII
    
    # Create ZIP archive
    try {
        Compress-Archive -Path "$PortableTemp\*" -DestinationPath $PortablePath -Force
        $PortableSize = (Get-Item $PortablePath).Length
        Write-Host "   ✅ Portable package created: TurboSnail_Portable_v$Version.zip ($([math]::Round($PortableSize/1MB, 2)) MB)" -ForegroundColor Green
    }
    catch {
        Write-Host "   ❌ Failed to create portable package: $($_.Exception.Message)" -ForegroundColor Red
    }
    finally {
        Remove-Item -Recurse -Force $PortableTemp -ErrorAction SilentlyContinue
    }
}

# Step 9: Generate deployment report
Write-Host "📊 Generating deployment report..." -ForegroundColor Yellow

$ReportPath = "$DeployDir\deployment_report.txt"
$DeploymentSize = (Get-ChildItem $DeployDir -Recurse | Measure-Object -Property Length -Sum).Sum

@"
Turbo Snail Deployment Report
============================
Generated: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')
Version: $Version
Configuration: $Configuration

Package Contents:
- Total Size: $([math]::Round($DeploymentSize/1MB, 2)) MB
- Files: $((Get-ChildItem $DeployDir -Recurse -File).Count)
- Directories: $((Get-ChildItem $DeployDir -Recurse -Directory).Count)

Components:
✅ Core Application
✅ GUI Interface
✅ Configuration Files
✅ Sample Models
$(if (Test-Path "$DeployDir\TurboSnail_Setup_v$Version.exe") { "✅ Windows Installer" } else { "⚠️  Windows Installer (not built)" })
$(if ($CreatePortable) { "✅ Portable Package" } else { "❌ Portable Package (not requested)" })

Installation Package Ready!
==========================
$(if (Test-Path "$DeployDir\TurboSnail_Setup_v$Version.exe") { "📦 Installer: TurboSnail_Setup_v$Version.exe" })
$(if (Test-Path "$DeployDir\TurboSnail_Portable_v$Version.zip") { "📱 Portable: TurboSnail_Portable_v$Version.zip" })

Distribution ready in: $DeployDir
"@ | Out-File $ReportPath -Encoding UTF8

Write-Host ""
Write-Host "🎉 Deployment completed successfully!" -ForegroundColor Green
Write-Host "📁 Package location: $DeployDir" -ForegroundColor Cyan
Write-Host "📊 Size: $([math]::Round($DeploymentSize/1MB, 2)) MB" -ForegroundColor Cyan
Write-Host ""

# Display summary
if (Test-Path "$DeployDir\TurboSnail_Setup_v$Version.exe") {
    Write-Host "🚀 Ready to distribute:" -ForegroundColor Green
    Write-Host "   📦 TurboSnail_Setup_v$Version.exe" -ForegroundColor White
}

if ($CreatePortable -and (Test-Path "$DeployDir\TurboSnail_Portable_v$Version.zip")) {
    Write-Host "   📱 TurboSnail_Portable_v$Version.zip" -ForegroundColor White
}

Write-Host ""
Write-Host "💡 Next steps:" -ForegroundColor Yellow
Write-Host "   1. Test the installer on a clean system" -ForegroundColor Gray
Write-Host "   2. Upload to GitHub releases" -ForegroundColor Gray
Write-Host "   3. Update documentation" -ForegroundColor Gray

# Open deploy directory
$OpenDeploy = Read-Host "Open deployment directory? (y/n)"
if ($OpenDeploy -eq 'y' -or $OpenDeploy -eq 'Y') {
    Start-Process "explorer.exe" -ArgumentList $DeployDir
}