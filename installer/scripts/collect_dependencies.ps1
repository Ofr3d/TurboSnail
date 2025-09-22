# TurboSnail Dependency Collection Script
# Collects all required DLLs and dependencies for distribution
# Desktop Integration Specialist Implementation

param(
    [Parameter(Mandatory=$true)]
    [string]$BuildDirectory,
    
    [Parameter(Mandatory=$true)]
    [string]$OutputDirectory,
    
    [switch]$Verbose
)

Write-Host "TurboSnail Dependency Collection Script" -ForegroundColor Green
Write-Host "=======================================" -ForegroundColor Green
Write-Host ""

# Create output directory
if (!(Test-Path -Path $OutputDirectory)) {
    New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
    Write-Host "Created output directory: $OutputDirectory" -ForegroundColor Yellow
}

# List of TurboSnail executables to analyze
$executables = @(
    "turbo-snail.exe",
    "turbo-snail-modern-gui.exe", 
    "turbo-snail-orca.exe",
    "turbo-snail-authentic-orca.exe",
    "turbo-snail-api-server.exe"
)

# Function to get dependencies using dumpbin or Dependencies.exe
function Get-Dependencies {
    param([string]$FilePath)
    
    $dependencies = @()
    
    try {
        # Try using dumpbin if available (Visual Studio tools)
        $dumpbinOutput = & dumpbin /dependents "$FilePath" 2>$null
        if ($LASTEXITCODE -eq 0) {
            $dependencies = $dumpbinOutput | Where-Object { $_ -match '\.dll' } | ForEach-Object {
                ($_ -replace '\s+', ' ').Trim() -replace '^.*?(\w+\.dll).*$', '$1'
            }
        }
    }
    catch {
        Write-Warning "dumpbin not available, using alternative method"
    }
    
    return $dependencies | Where-Object { $_ -and $_.EndsWith('.dll') }
}

# Function to locate DLL files
function Find-DLL {
    param([string]$DllName)
    
    $searchPaths = @(
        "$BuildDirectory",
        "$BuildDirectory\..",
        "$env:VCPKG_ROOT\installed\x64-windows\bin",
        "C:\Windows\System32",
        "C:\Windows\SysWOW64",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Community\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT",
        "$env:ProgramFiles(x86)\Microsoft Visual Studio\2019\BuildTools\VC\Redist\MSVC\*\x64\Microsoft.VC142.CRT"
    )
    
    foreach ($path in $searchPaths) {
        if (Test-Path $path) {
            $dllPath = Get-ChildItem -Path $path -Name $DllName -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($dllPath) {
                return Join-Path $path $dllPath
            }
        }
    }
    
    return $null
}

# Collect dependencies for each executable
$allDependencies = @{}

foreach ($exe in $executables) {
    $exePath = Join-Path $BuildDirectory $exe
    
    if (Test-Path $exePath) {
        Write-Host "Analyzing dependencies for: $exe" -ForegroundColor Cyan
        
        # Copy executable first
        Copy-Item $exePath $OutputDirectory -Force
        Write-Host "  ✓ Copied executable" -ForegroundColor Green
        
        # Get dependencies
        $deps = Get-Dependencies $exePath
        
        foreach ($dep in $deps) {
            if (-not $allDependencies.ContainsKey($dep)) {
                $dllPath = Find-DLL $dep
                if ($dllPath) {
                    $allDependencies[$dep] = $dllPath
                    if ($Verbose) {
                        Write-Host "  Found dependency: $dep -> $dllPath" -ForegroundColor Gray
                    }
                } else {
                    Write-Warning "  Could not locate: $dep"
                }
            }
        }
    } else {
        Write-Warning "Executable not found: $exePath"
    }
}

# Copy all unique dependencies
Write-Host ""
Write-Host "Copying dependencies..." -ForegroundColor Cyan

$copiedCount = 0
foreach ($dep in $allDependencies.GetEnumerator()) {
    try {
        $destPath = Join-Path $OutputDirectory $dep.Key
        if (!(Test-Path $destPath)) {
            Copy-Item $dep.Value $destPath -Force
            $copiedCount++
            if ($Verbose) {
                Write-Host "  ✓ Copied: $($dep.Key)" -ForegroundColor Green
            }
        }
    }
    catch {
        Write-Warning "  Failed to copy: $($dep.Key) - $($_.Exception.Message)"
    }
}

# Copy static libraries if they exist
$libraries = @(
    "turbo_snail_config.lib",
    "turbo_snail_output.lib"
)

Write-Host ""
Write-Host "Copying libraries..." -ForegroundColor Cyan

foreach ($lib in $libraries) {
    $libPath = Join-Path $BuildDirectory $lib
    if (Test-Path $libPath) {
        Copy-Item $libPath $OutputDirectory -Force
        Write-Host "  ✓ Copied: $lib" -ForegroundColor Green
    }
}

# Create dependency report
$reportPath = Join-Path $OutputDirectory "dependencies_report.txt"
$report = @"
TurboSnail Dependency Report
Generated: $(Get-Date)
Build Directory: $BuildDirectory
Output Directory: $OutputDirectory

EXECUTABLES INCLUDED:
$($executables | Where-Object { Test-Path (Join-Path $BuildDirectory $_) } | ForEach-Object { "  • $_" } | Out-String)

DEPENDENCIES FOUND:
$($allDependencies.GetEnumerator() | Sort-Object Key | ForEach-Object { "  • $($_.Key) -> $($_.Value)" } | Out-String)

TOTAL FILES COPIED: $($copiedCount + $executables.Count)

VCPKG DEPENDENCIES:
If using vcpkg, ensure these packages are installed:
  • imgui[dx11-binding,win32-binding]
  • clipper2
  • assimp  
  • boost-geometry
  • boost-filesystem
  • opencl
  • gl3w
  
VISUAL C++ REDISTRIBUTABLE:
Microsoft Visual C++ 2019-2022 Redistributable (x64) is required.
Download from: https://aka.ms/vs/17/release/vc_redist.x64.exe

"@

$report | Out-File -FilePath $reportPath -Encoding UTF8
Write-Host ""
Write-Host "Dependency collection complete!" -ForegroundColor Green
Write-Host "Files copied to: $OutputDirectory" -ForegroundColor Yellow
Write-Host "Report generated: $reportPath" -ForegroundColor Yellow
Write-Host "Total dependencies copied: $copiedCount" -ForegroundColor White