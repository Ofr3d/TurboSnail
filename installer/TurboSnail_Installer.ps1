# TurboSnail Slicer - One-Click Installer
# Modern PowerShell installer for Windows

param(
    [switch]$Uninstall,
    [string]$InstallPath = "$env:ProgramFiles\TurboSnail Slicer"
)

# Administrator check
if (-NOT ([Security.Principal.WindowsPrincipal] [Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole] "Administrator")) {
    Write-Host "🔒 Administrator privileges required. Restarting as administrator..." -ForegroundColor Yellow
    Start-Process PowerShell -Verb RunAs -ArgumentList "-ExecutionPolicy Bypass -File `"$PSCommandPath`" $($PSBoundParameters.GetEnumerator() | ForEach-Object { "-$($_.Key) $($_.Value)" } | Join-String ' ')"
    exit
}

# Modern UI Functions
function Write-Header {
    Clear-Host
    Write-Host "╔══════════════════════════════════════════════════════════════╗" -ForegroundColor Cyan
    Write-Host "║  🐌 TurboSnail Slicer - Professional 3D Printing Software   ║" -ForegroundColor Cyan  
    Write-Host "║                    One-Click Installer                       ║" -ForegroundColor Cyan
    Write-Host "╚══════════════════════════════════════════════════════════════╝" -ForegroundColor Cyan
    Write-Host ""
}

function Write-Step {
    param([string]$Message, [string]$Color = "Green")
    Write-Host "  ✅ $Message" -ForegroundColor $Color
}

function Write-Progress {
    param([string]$Message)
    Write-Host "  🔄 $Message..." -ForegroundColor Yellow
}

function Write-Error {
    param([string]$Message)
    Write-Host "  ❌ $Message" -ForegroundColor Red
}

# Uninstall function
function Uninstall-TurboSnail {
    Write-Header
    Write-Host "🗑️  Uninstalling TurboSnail Slicer..." -ForegroundColor Yellow
    Write-Host ""
    
    if (Test-Path $InstallPath) {
        Write-Progress "Removing installation directory"
        Remove-Item -Path $InstallPath -Recurse -Force -ErrorAction SilentlyContinue
        Write-Step "Installation directory removed"
    }
    
    # Remove desktop shortcuts
    $DesktopPath = [Environment]::GetFolderPath("Desktop")
    $shortcuts = @(
        "$DesktopPath\TurboSnail Slicer.lnk",
        "$DesktopPath\TurboSnail Console.lnk"
    )
    
    foreach ($shortcut in $shortcuts) {
        if (Test-Path $shortcut) {
            Remove-Item $shortcut -Force
            Write-Step "Removed desktop shortcut: $(Split-Path $shortcut -Leaf)"
        }
    }
    
    # Remove start menu shortcuts
    $StartMenuPath = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\TurboSnail Slicer"
    if (Test-Path $StartMenuPath) {
        Remove-Item -Path $StartMenuPath -Recurse -Force
        Write-Step "Removed start menu shortcuts"
    }
    
    # Remove from PATH (if added)
    $currentPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
    if ($currentPath -like "*$InstallPath*") {
        $newPath = $currentPath -replace [regex]::Escape(";$InstallPath"), ""
        [Environment]::SetEnvironmentVariable("Path", $newPath, "Machine")
        Write-Step "Removed from system PATH"
    }
    
    Write-Host ""
    Write-Host "✨ TurboSnail Slicer has been completely uninstalled!" -ForegroundColor Green
    Write-Host "   Thank you for trying TurboSnail! 🐌" -ForegroundColor Green
    Write-Host ""
    Read-Host "Press Enter to exit"
    exit
}

# Main installation function
function Install-TurboSnail {
    Write-Header
    
    # Get current directory (where installer is run from)
    $SourcePath = Split-Path -Parent $PSScriptPath
    $BuildPath = Join-Path $SourcePath "build\Release"
    
    Write-Host "📋 Installation Details:" -ForegroundColor White
    Write-Host "   • Source: $SourcePath" -ForegroundColor Gray
    Write-Host "   • Install to: $InstallPath" -ForegroundColor Gray
    Write-Host "   • Build path: $BuildPath" -ForegroundColor Gray
    Write-Host ""
    
    # Validate source files exist
    $RequiredFiles = @(
        "turbo-snail.exe",
        "turbo-snail-console-gui.exe"
    )
    
    foreach ($file in $RequiredFiles) {
        $filePath = Join-Path $BuildPath $file
        if (-not (Test-Path $filePath)) {
            Write-Error "Required file not found: $file"
            Write-Host "   Please build the project first by running:" -ForegroundColor Yellow
            Write-Host "   cd build && cmake --build . --config Release" -ForegroundColor Yellow
            Write-Host ""
            Read-Host "Press Enter to exit"
            exit 1
        }
    }
    
    Write-Step "All required files found"
    Write-Host ""
    
    # Confirm installation
    Write-Host "🚀 Ready to install TurboSnail Slicer!" -ForegroundColor Green
    $confirm = Read-Host "   Continue with installation? (Y/N)"
    if ($confirm -ne "Y" -and $confirm -ne "y") {
        Write-Host "Installation cancelled." -ForegroundColor Yellow
        exit
    }
    
    Write-Host ""
    Write-Progress "Creating installation directory"
    
    # Create installation directory
    if (Test-Path $InstallPath) {
        Remove-Item -Path $InstallPath -Recurse -Force
    }
    New-Item -ItemType Directory -Path $InstallPath -Force | Out-Null
    Write-Step "Installation directory created"
    
    # Copy files
    Write-Progress "Copying program files"
    Copy-Item -Path "$BuildPath\*" -Destination $InstallPath -Recurse -Force
    Write-Step "Program files copied"
    
    # Create launcher batch files in install directory
    Write-Progress "Creating launcher scripts"
    
    $LauncherScript = @"
@echo off
title TurboSnail Slicer
cd /d "$InstallPath"

echo.
echo        🐌 TurboSnail Slicer - Professional 3D Printing
echo        ═══════════════════════════════════════════════
echo.
echo        [1] 🎮 Interactive Console GUI
echo        [2] ⚡ Command Line Interface
echo        [3] 🚀 Quick Slice (File Browser)
echo        [4] ❌ Exit
echo.
set /p choice="Enter your choice (1-4): "

if "%choice%"=="1" goto GUI
if "%choice%"=="2" goto CLI  
if "%choice%"=="3" goto QUICK
goto EXIT

:GUI
start "" "$InstallPath\turbo-snail-console-gui.exe"
goto EXIT

:CLI
cmd /k "cd /d `"$InstallPath`" && echo TurboSnail Command Line Ready && echo Type: turbo-snail.exe --help"
goto EXIT

:QUICK
echo.
echo Select your 3D model file...
powershell -Command "Add-Type -AssemblyName System.Windows.Forms; `$f = New-Object System.Windows.Forms.OpenFileDialog; `$f.Filter = '3D Models|*.stl;*.obj;*.3mf;*.step;*.ply'; if(`$f.ShowDialog() -eq 'OK') { `$output = `$f.FileName -replace '\.[^.]*$', '.gcode'; Start-Process -FilePath '$InstallPath\turbo-snail.exe' -ArgumentList "`"`$(`$f.FileName)`"", '-o', "`"`$output`"", '-v' -NoNewWindow -Wait; Write-Host 'Slicing complete! Output: '$output }"
pause
goto EXIT

:EXIT
"@
    
    $LauncherScript | Out-File -FilePath "$InstallPath\TurboSnail_Launcher.bat" -Encoding ASCII
    Write-Step "Launcher script created"
    
    # Create desktop shortcuts
    Write-Progress "Creating desktop shortcuts"
    $WshShell = New-Object -ComObject WScript.Shell
    $DesktopPath = [Environment]::GetFolderPath("Desktop")
    
    # Main launcher shortcut
    $Shortcut = $WshShell.CreateShortcut("$DesktopPath\TurboSnail Slicer.lnk")
    $Shortcut.TargetPath = "$InstallPath\TurboSnail_Launcher.bat"
    $Shortcut.WorkingDirectory = $InstallPath
    $Shortcut.Description = "TurboSnail Slicer - Professional 3D Printing Software"
    $Shortcut.Save()
    
    # Console GUI shortcut
    $ConsoleShortcut = $WshShell.CreateShortcut("$DesktopPath\TurboSnail Console.lnk")
    $ConsoleShortcut.TargetPath = "$InstallPath\turbo-snail-console-gui.exe"
    $ConsoleShortcut.WorkingDirectory = $InstallPath
    $ConsoleShortcut.Description = "TurboSnail Console GUI"
    $ConsoleShortcut.Save()
    
    Write-Step "Desktop shortcuts created"
    
    # Create start menu shortcuts
    Write-Progress "Creating start menu shortcuts"
    $StartMenuPath = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\TurboSnail Slicer"
    New-Item -ItemType Directory -Path $StartMenuPath -Force | Out-Null
    
    $StartShortcut = $WshShell.CreateShortcut("$StartMenuPath\TurboSnail Slicer.lnk")
    $StartShortcut.TargetPath = "$InstallPath\TurboSnail_Launcher.bat"
    $StartShortcut.WorkingDirectory = $InstallPath
    $StartShortcut.Save()
    
    $StartConsoleShortcut = $WshShell.CreateShortcut("$StartMenuPath\TurboSnail Console.lnk")
    $StartConsoleShortcut.TargetPath = "$InstallPath\turbo-snail-console-gui.exe"
    $StartConsoleShortcut.WorkingDirectory = $InstallPath
    $StartConsoleShortcut.Save()
    
    # Uninstaller
    $UninstallShortcut = $WshShell.CreateShortcut("$StartMenuPath\Uninstall TurboSnail.lnk")
    $UninstallShortcut.TargetPath = "PowerShell"
    $UninstallShortcut.Arguments = "-ExecutionPolicy Bypass -File `"$PSCommandPath`" -Uninstall"
    $UninstallShortcut.Save()
    
    Write-Step "Start menu shortcuts created"
    
    # Add to PATH (optional)
    Write-Progress "Adding to system PATH"
    $currentPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
    if ($currentPath -notlike "*$InstallPath*") {
        [Environment]::SetEnvironmentVariable("Path", "$currentPath;$InstallPath", "Machine")
        Write-Step "Added to system PATH"
    } else {
        Write-Step "Already in system PATH"
    }
    
    Write-Host ""
    Write-Host "🎉 TurboSnail Slicer installed successfully!" -ForegroundColor Green
    Write-Host ""
    Write-Host "📍 Installation Location: $InstallPath" -ForegroundColor White
    Write-Host "🖥️  Desktop Shortcuts: Created" -ForegroundColor White  
    Write-Host "📂 Start Menu: TurboSnail Slicer folder" -ForegroundColor White
    Write-Host "⚡ Command Line: Available from anywhere (added to PATH)" -ForegroundColor White
    Write-Host ""
    Write-Host "🚀 Launch Options:" -ForegroundColor Cyan
    Write-Host "   • Double-click desktop shortcut: 'TurboSnail Slicer'" -ForegroundColor Gray
    Write-Host "   • Start Menu: All Programs → TurboSnail Slicer" -ForegroundColor Gray
    Write-Host "   • Command line: turbo-snail.exe" -ForegroundColor Gray
    Write-Host ""
    
    $launch = Read-Host "Launch TurboSnail Slicer now? (Y/N)"
    if ($launch -eq "Y" -or $launch -eq "y") {
        Start-Process "$InstallPath\TurboSnail_Launcher.bat"
    }
    
    Write-Host ""
    Write-Host "Thank you for choosing TurboSnail Slicer! 🐌" -ForegroundColor Green
}

# Main execution
if ($Uninstall) {
    Uninstall-TurboSnail
} else {
    Install-TurboSnail
}

Write-Host ""
Read-Host "Press Enter to exit"