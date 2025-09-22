# TurboSnail Installation and Setup Guide

## Table of Contents
1. [System Requirements](#system-requirements)
2. [Pre-built Installation](#pre-built-installation)
3. [Building from Source](#building-from-source)
4. [Configuration](#configuration)
5. [Printer Setup](#printer-setup)
6. [Verification](#verification)
7. [Troubleshooting](#troubleshooting)
8. [Uninstallation](#uninstallation)

## System Requirements

### Minimum Requirements
- **Operating System**: Windows 10 (64-bit) version 1903 or later
- **Processor**: Intel Core i3 or AMD Ryzen 3 (2.0 GHz or faster)
- **Memory**: 4 GB RAM
- **Graphics**: DirectX 11 compatible GPU with 1GB VRAM
- **Storage**: 500 MB available disk space
- **Network**: Internet connection for updates and printer integration

### Recommended Requirements
- **Operating System**: Windows 11 (64-bit)
- **Processor**: Intel Core i5 or AMD Ryzen 5 (3.0 GHz or faster)
- **Memory**: 8 GB RAM or more
- **Graphics**: Dedicated GPU with 2GB+ VRAM (NVIDIA GTX 1060 / AMD RX 580 or better)
- **Storage**: 2 GB available disk space (SSD recommended)
- **Network**: Stable broadband connection

### Graphics Card Compatibility
TurboSnail supports hardware acceleration on:
- **NVIDIA**: GeForce GTX 900 series and newer (CUDA support)
- **AMD**: Radeon RX 400 series and newer (OpenCL support)
- **Intel**: Arc A-series and Iris Xe graphics (OpenCL support)

## Pre-built Installation

### Download
1. Visit the official TurboSnail website
2. Navigate to the Downloads section
3. Select the latest stable release for Windows
4. Download the installer package (`TurboSnail-Setup-v1.0.exe`)

### Installation Process
1. **Run Installer**: Double-click the downloaded installer
2. **Administrator Rights**: Accept the UAC prompt when requested
3. **License Agreement**: Read and accept the software license
4. **Installation Directory**: Choose installation folder (default: `C:\Program Files\TurboSnail`)
5. **Components**: Select components to install:
   - Core Application (required)
   - Example Models (recommended)
   - Documentation (recommended)
   - Desktop Shortcut (optional)
6. **Install**: Click Install and wait for completion
7. **Launch**: Optionally launch TurboSnail immediately after installation

### Post-Installation
1. **Windows Defender**: Add TurboSnail to Windows Defender exclusions for better performance
2. **Firewall**: Allow TurboSnail through Windows Firewall for printer connectivity
3. **Graphics Drivers**: Ensure latest GPU drivers are installed
4. **Visual C++ Redistributable**: Installer automatically includes required runtime libraries

## Building from Source

### Prerequisites
Before building TurboSnail from source, ensure you have:

#### Required Tools
- **Git**: Version control system for source code
- **CMake**: Version 3.15 or later
- **Visual Studio**: 2019 or 2022 with C++ development tools
- **vcpkg**: Package manager for C++ libraries

#### Environment Setup
1. **Install Visual Studio 2022**:
   - Download Visual Studio Community (free)
   - Include "Desktop development with C++" workload
   - Ensure Windows 10/11 SDK is installed

2. **Install CMake**:
   ```bash
   # Download from https://cmake.org/download/
   # Or use package manager
   winget install Kitware.CMake
   ```

3. **Install Git**:
   ```bash
   winget install Git.Git
   ```

### vcpkg Setup
TurboSnail uses vcpkg for dependency management:

1. **Clone vcpkg**:
   ```bash
   git clone https://github.com/Microsoft/vcpkg.git
   cd vcpkg
   .\bootstrap-vcpkg.bat
   ```

2. **Integrate vcpkg**:
   ```bash
   .\vcpkg integrate install
   ```

3. **Set Environment Variable**:
   ```bash
   set VCPKG_ROOT=C:\path\to\vcpkg
   ```

### Source Code
1. **Clone Repository**:
   ```bash
   git clone https://github.com/YourOrg/TurboSnail.git
   cd TurboSnail
   ```

2. **Initialize Submodules**:
   ```bash
   git submodule update --init --recursive
   ```

### Dependency Installation
Install required libraries through vcpkg:

```bash
# Core dependencies
vcpkg install assimp:x64-windows
vcpkg install boost-geometry:x64-windows
vcpkg install clipper2:x64-windows
vcpkg install imgui[dxdirectx11-binding]:x64-windows
vcpkg install opencl:x64-windows

# Optional dependencies
vcpkg install boost-compute:x64-windows
vcpkg install opencv[contrib]:x64-windows
```

### Build Process
1. **Create Build Directory**:
   ```bash
   mkdir build
   cd build
   ```

2. **Configure with CMake**:
   ```bash
   cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
   ```

3. **Build Solution**:
   ```bash
   # Command line build
   cmake --build . --config Release

   # Or open in Visual Studio
   start TurboSnail.sln
   ```

4. **Build Specific Targets**:
   ```bash
   # GUI application
   cmake --build . --config Release --target turbo-snail-modern-gui

   # Command line tool
   cmake --build . --config Release --target turbo-snail

   # Run tests
   cmake --build . --config Release --target turbo-snail-test-suite
   ```

### Installation
After successful build:

1. **Install to System**:
   ```bash
   cmake --install . --config Release
   ```

2. **Package Distribution**:
   ```bash
   cpack -C Release
   ```

## Configuration

### First-Time Setup
1. **Launch TurboSnail**: Run the application for the first time
2. **Initial Configuration Wizard**: Follow the setup assistant
3. **Graphics Settings**: Choose rendering backend (DirectX 11 recommended)
4. **Performance Settings**: Enable GPU acceleration if supported
5. **Default Directories**: Set default folders for models and output files

### Configuration Files
TurboSnail stores configuration in:
- **User Settings**: `%APPDATA%\TurboSnail\config.json`
- **Printer Profiles**: `%APPDATA%\TurboSnail\printers\`
- **Material Profiles**: `%APPDATA%\TurboSnail\materials\`
- **Quality Presets**: `%APPDATA%\TurboSnail\presets\`

### Environment Variables
Optional environment variables for advanced configuration:

```bash
# Custom data directory
set TURBOSNAIL_DATA_DIR=D:\TurboSnail\Data

# Enable debug logging
set TURBOSNAIL_DEBUG=1

# GPU acceleration preference
set TURBOSNAIL_GPU_BACKEND=CUDA

# Network timeout for printer connections
set TURBOSNAIL_NETWORK_TIMEOUT=30
```

## Printer Setup

### Automatic Detection
TurboSnail can automatically detect compatible printers:

1. **Network Discovery**: Ensure printer and computer are on same network
2. **Enable Network Printing**: Activate LAN mode on supported printers
3. **Scan for Printers**: Use the "Scan" button in printer settings
4. **Select Printer**: Choose from discovered devices

### Manual Configuration
For printers not automatically detected:

1. **Add Printer**: Click "Add Printer" in settings
2. **Printer Information**:
   - Name: Descriptive name for your printer
   - Manufacturer: Select from dropdown or enter custom
   - Model: Specific printer model
3. **Build Volume**: Enter X, Y, Z dimensions in millimeters
4. **Nozzle Configuration**:
   - Diameter: Standard sizes (0.4mm typical)
   - Count: Single or multi-nozzle setup
5. **Bed Configuration**:
   - Shape: Rectangular or circular
   - Heating: Heated bed capability
   - Surface: Glass, PEI, BuildTak, etc.
6. **Connection Settings**:
   - Type: USB, Network, SD Card
   - IP Address: For network printers
   - Port: Communication port

### Bambu Lab Printers
Special setup for Bambu Lab integration:

1. **Network Setup**:
   - Connect printer to Wi-Fi network
   - Enable LAN printing in printer settings
   - Note the access code displayed on screen

2. **TurboSnail Configuration**:
   - Open Bambu Connection Panel
   - Click "Discover Printers"
   - Select your printer from the list
   - Enter the access code from printer display
   - Test connection and save configuration

3. **Features Available**:
   - Real-time status monitoring
   - Direct G-code upload
   - Print job management
   - Progress tracking
   - Error notifications

## Verification

### Installation Verification
Verify your TurboSnail installation:

1. **Launch Test**:
   ```bash
   # From installation directory
   turbo-snail-modern-gui.exe
   ```

2. **Command Line Test**:
   ```bash
   turbo-snail.exe --version
   turbo-snail.exe --help
   ```

3. **GPU Support Test**:
   ```bash
   turbo-snail.exe --list-gpu-devices
   ```

### Sample Slicing Test
Test with included sample models:

1. **Load Sample Model**: Open `examples\test_cube.3mf`
2. **Configure Settings**: Use "PLA Standard" preset
3. **Slice Model**: Click "Slice" button
4. **Verify Output**: Check generated G-code file
5. **Performance Check**: Note slicing time and memory usage

### Printer Connection Test
Verify printer connectivity:

1. **Network Printers**: Test connection in printer settings
2. **Status Check**: Verify real-time status updates
3. **File Transfer**: Test G-code upload capability
4. **Command Response**: Send simple commands (home, temperature)

## Troubleshooting

### Common Installation Issues

#### Missing Visual C++ Runtime
**Symptom**: Application fails to start with runtime error
**Solution**: 
1. Download Microsoft Visual C++ Redistributable 2022
2. Install both x64 and x86 versions
3. Restart computer and try again

#### Graphics Driver Issues
**Symptom**: Black screen or rendering artifacts
**Solution**:
1. Update graphics drivers to latest version
2. Try different rendering backend in settings
3. Disable GPU acceleration temporarily

#### Permission Errors
**Symptom**: Cannot write files or access directories
**Solution**:
1. Run TurboSnail as administrator
2. Check folder permissions for installation directory
3. Move installation to user directory if needed

### Build Issues

#### vcpkg Integration Problems
**Symptom**: CMake cannot find dependencies
**Solution**:
1. Verify vcpkg integration: `vcpkg integrate install`
2. Check VCPKG_ROOT environment variable
3. Rebuild vcpkg packages if corrupted

#### Compiler Errors
**Symptom**: Build fails with C++ compilation errors
**Solution**:
1. Ensure Visual Studio 2019 or later
2. Verify C++17 support is enabled
3. Check Windows SDK version compatibility

#### Missing Dependencies
**Symptom**: Linker errors for missing libraries
**Solution**:
1. Reinstall vcpkg packages
2. Verify correct triplet (x64-windows)
3. Check CMake configuration output

### Runtime Issues

#### Performance Problems
**Symptom**: Slow slicing or GUI responsiveness
**Solution**:
1. Enable GPU acceleration
2. Close unnecessary applications
3. Increase virtual memory if needed
4. Disable Windows antivirus real-time scanning

#### Network Connectivity
**Symptom**: Cannot connect to network printers
**Solution**:
1. Check firewall settings
2. Verify network connectivity
3. Confirm printer network settings
4. Test with printer's web interface

#### File Format Issues
**Symptom**: Cannot load certain 3D models
**Solution**:
1. Verify file is not corrupted
2. Try different file format
3. Use mesh repair tools if needed
4. Check model scale and units

## Uninstallation

### Standard Uninstallation
1. **Control Panel**: Go to Programs and Features
2. **Find TurboSnail**: Locate in installed programs list
3. **Uninstall**: Right-click and select Uninstall
4. **Follow Wizard**: Complete uninstallation process

### Complete Removal
For complete removal including user data:

1. **Standard Uninstall**: Follow process above
2. **Remove User Data**:
   ```bash
   rmdir /s "%APPDATA%\TurboSnail"
   rmdir /s "%LOCALAPPDATA%\TurboSnail"
   ```
3. **Remove Registry Entries**: Use registry cleaner or manual removal
4. **Clear Temp Files**: Delete temporary files from system temp folder

### Preserving Settings
To keep settings for future installation:

1. **Backup Configuration**:
   ```bash
   xcopy "%APPDATA%\TurboSnail" "D:\TurboSnail_Backup" /E /I
   ```
2. **Uninstall Application**: Remove program but keep backup
3. **Restore After Reinstall**: Copy backup back to AppData

---

*For additional support, consult the User Manual or contact technical support.*