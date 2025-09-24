# Installation and Setup Guide

## Table of Contents
1. [System Requirements](#system-requirements)
2. [Download Options](#download-options)
3. [Installation Process](#installation-process)
4. [First-Time Setup](#first-time-setup)
5. [Configuration Wizard](#configuration-wizard)
6. [Troubleshooting Installation](#troubleshooting-installation)
7. [Updates and Maintenance](#updates-and-maintenance)

## System Requirements

### Minimum Requirements
- **Operating System**: Windows 10 64-bit (version 1903 or later)
- **Processor**: Intel Core i3 or AMD equivalent
- **Memory**: 8GB RAM
- **Storage**: 2GB free space + additional space for models
- **Graphics**: DirectX 11 compatible GPU with 1GB VRAM
- **Display**: 1280x720 resolution minimum
- **Internet**: Required for updates and online features

### Recommended Requirements
- **Operating System**: Windows 10/11 64-bit (latest version)
- **Processor**: Intel Core i5/i7 or AMD Ryzen 5/7
- **Memory**: 16GB+ RAM
- **Storage**: SSD with 10GB+ free space
- **Graphics**: DirectX 12 compatible GPU with 4GB+ VRAM
- **Display**: 1920x1080 resolution or higher
- **Internet**: High-speed connection for optimal experience

### Graphics Cards Support

#### Supported GPUs
- **NVIDIA**: GTX 1000 series or newer (GTX 1060, RTX 2000/3000/4000 series)
- **AMD**: RX 400 series or newer (RX 460, RX 5000/6000/7000 series)
- **Intel**: UHD Graphics 630 or newer, Iris Xe Graphics

#### GPU Acceleration Benefits
- **Slicing Speed**: 3-10x faster slicing with OpenCL
- **Real-time Preview**: Smooth 3D model manipulation
- **Large Model Support**: Process models with 200K+ triangles
- **Multi-threading**: Parallel processing capabilities

## Download Options

### Official Sources

#### TurboSnail Website
1. Visit [turbosnail.com](https://turbosnail.com)
2. Navigate to Downloads section
3. Choose your version (Stable, Beta, Nightly)
4. Download the installer

#### GitHub Releases
1. Go to [github.com/turbosnail/releases](https://github.com/turbosnail/releases)
2. Browse available releases
3. Download `TurboSnail-Installer.exe` for the latest version

### Version Types

#### Stable Release
- **Recommended for**: Production use, beginners
- **Stability**: Thoroughly tested, minimal bugs
- **Features**: Complete feature set
- **Updates**: Every 4-6 weeks

#### Beta Release
- **Recommended for**: Advanced users, testing new features
- **Stability**: Mostly stable, may contain minor issues
- **Features**: Latest features and improvements
- **Updates**: Every 1-2 weeks

#### Nightly Build
- **Recommended for**: Developers, testing bleeding-edge
- **Stability**: May contain bugs, not production-ready
- **Features**: Experimental features
- **Updates**: Daily

### File Verification

#### Checksum Verification
After downloading, verify the file integrity:

```bash
# Generate SHA256 checksum
certutil -hashfile TurboSnail-Installer.exe SHA256
```

Compare the output with the checksum provided on the download page.

#### Digital Signature
Right-click the installer and select "Properties":
1. Go to "Digital Signatures" tab
2. Select "TurboSnail Inc." signature
3. Click "Details" to verify validity

## Installation Process

### Step 1: Launch Installer

#### Administrator Rights
TurboSnail requires administrator privileges for installation:
- Right-click the installer
- Select "Run as administrator"
- Confirm UAC prompt if shown

#### Language Selection
Choose your preferred language from the dropdown menu.

### Step 2: Welcome Screen

![Installation Welcome Screen](../assets/install-welcome.png)

- **Read the License Agreement**: Review terms and conditions
- **Accept License**: Check "I accept the terms" to continue
- **Privacy Policy**: Link to privacy information
- **Next**: Proceed to installation options

### Step 3: Installation Options

#### Installation Directory
- **Default Location**: `C:\Program Files\TurboSnail\`
- **Custom Location**: Click "Browse" to select different path
- **Requirements**: 2GB free space minimum

#### Component Selection

Choose which components to install:

- **Core Application**: Required (always selected)
- **GPU Acceleration**: OpenCL support for performance
- **Example Models**: Sample models for testing
- **Documentation**: User manuals and guides
- **Desktop Shortcut**: Create desktop icon
- **Start Menu Folder**: Add to Start menu

#### Additional Options

- **Auto-update**: Enable automatic updates (recommended)
- **Telemetry**: Send anonymous usage data (helps improve software)
- **File Associations**: Associate supported file types

### Step 4: Installation Progress

![Installation Progress](../assets/install-progress.png)

The installer will:
1. **Extract Files**: Copy application files to installation directory
2. **Install Dependencies**: Install required runtime libraries
3. **Register Components**: Set up system integration
4. **Create Shortcuts**: Add desktop and start menu entries
5. **Configure System**: Set up file associations and settings

### Step 5: Complete Installation

#### Success Screen
- **Launch TurboSnail**: Start application immediately
- **Read Release Notes**: View what's new in this version
- **Visit Website**: Open TurboSnail website
- **Finish**: Complete installation process

#### Post-Installation Checks
- **Desktop Shortcut**: TurboSnail icon on desktop
- **Start Menu**: TurboSnail folder in Start menu
- **File Associations**: Right-click STL files to see TurboSnail option

## First-Time Setup

### Welcome Wizard

When you first launch TurboSnail, the Welcome Wizard will guide you through initial configuration:

#### Step 1: User Experience Level
- **Beginner**: Simplified interface, guided workflows
- **Intermediate**: Standard interface with advanced options
- **Expert**: Full access to all settings and features

#### Step 2: Printer Configuration
- **Select Printer**: Choose from database or add custom
- **Printer Model**: Search for your specific model
- **Connection Method**: USB, Network, or Cloud
- **Test Connection**: Verify printer communication

#### Step 3: Material Setup
- **Default Materials**: Add commonly used filaments
- **Material Type**: PLA, ABS, PETG, TPU, etc.
- **Color Assignment**: Assign colors to materials
- **Default Settings**: Configure basic material parameters

#### Step 4: Quality Presets
- **Quality Levels**: Configure Fine, Standard, Draft presets
- **Print Speed**: Set speed profiles for different needs
- **Material Usage**: Optimize for different use cases
- **Save Configuration**: Store your preferences

### Initial Configuration

#### General Settings

```json
{
  "language": "en_US",
  "units": "metric",
  "auto_update": true,
  "telemetry": true,
  "theme": "dark",
  "window_state": {
    "maximized": false,
    "width": 1280,
    "height": 720
  }
}
```

#### Performance Settings

```json
{
  "gpu_acceleration": true,
  "opencl_device": "auto",
  "max_threads": "auto",
  "memory_limit": "auto",
  "cache_size": 1024
}
```

#### File Locations

```json
{
  "models_directory": "C:\\Users\\User\\Documents\\TurboSnail\\Models",
  "gcode_directory": "C:\\Users\\User\\Documents\\TurboSnail\\G-code",
  "profiles_directory": "C:\\Users\\User\\Documents\\TurboSnail\\Profiles",
  "temp_directory": "C:\\Users\\User\\AppData\\Local\\TurboSnail\\Temp"
}
```

## Configuration Wizard

### Printer Setup Wizard

#### Step 1: Printer Selection
- **Database Search**: Browse supported printers
- **Custom Printer**: Manually specify parameters
- **Import Profile**: Import from other slicers

#### Step 2: Printer Specifications

##### Build Volume
- **X Dimension**: Width in mm (e.g., 220mm)
- **Y Dimension**: Depth in mm (e.g., 220mm)
- **Z Dimension**: Height in mm (e.g., 250mm)

##### Nozzle Configuration
- **Diameter**: Nozzle size (0.2mm, 0.4mm, 0.6mm, 0.8mm)
- **Material**: Brass, hardened steel, etc.
- **Maximum Temperature**: Supported temperature range

##### Bed Configuration
- **Type**: Heated or unheated bed
- **Material**: Glass, PEI, BuildTak, etc.
- **Maximum Temperature**: Bed temperature limits

#### Step 3: Connection Settings

##### USB Connection
- **Port**: COM port selection
- **Baud Rate**: Communication speed (115200, 250000)
- **Protocol**: Marlin, RepRap, Klipper, etc.

##### Network Connection
- **IP Address**: Printer network address
- **Port**: Communication port (usually 80)
- **Protocol**: HTTP, MQTT, OctoPrint

#### Step 4: Testing

##### Connection Test
- **Ping Printer**: Test network connectivity
- **Read Status**: Retrieve printer information
- **Send Command**: Test G-code communication

##### Calibration Test
- **Home Axes**: Test homing sequence
- **Temperature Control**: Test heater control
- **Movement Test**: Verify axis movement

### Material Configuration

#### Material Properties

##### Physical Properties
- **Density**: Material density (g/cm³)
- **Filament Diameter**: Standard 1.75mm or 2.85mm
- **Recommended Temperature**: Extrusion temperature range
- **Bed Temperature**: Recommended bed temperature

##### Printing Parameters
- **Print Speed**: Recommended print speeds
- **Retraction Settings**: Retraction distance and speed
- **Cooling Settings**: Fan speed requirements
- **Flow Rate**: Material flow multiplier

#### Advanced Material Settings

##### Temperature Tower
- **Generate Test**: Create temperature calibration model
- **Test Range**: Temperature range to test
- **Layer Height**: Test layer height
- **Print Speed**: Test print speed

##### Flow Calibration
- **Flow Test Pattern**: Generate flow test model
- **Extrusion Multiplier**: Calculate optimal flow
- **Measurement**: How to measure and adjust

## Troubleshooting Installation

### Common Installation Issues

#### Administrator Access Denied
**Problem**: Installation fails due to insufficient privileges
**Solution**:
1. Right-click installer → "Run as administrator"
2. If UAC is disabled, enable it temporarily
3. Check user account has admin rights

#### insufficient Disk Space
**Problem**: Not enough space for installation
**Solution**:
1. Free up space on system drive
2. Choose custom installation location
3. Clean temporary files: `cleanmgr`

#### Antivirus Blocking
**Problem**: Antivirus software blocks installation
**Solution**:
1. Temporarily disable antivirus
2. Add TurboSnail to antivirus exceptions
3. Check firewall settings

#### Missing Dependencies
**Problem**: Required runtime libraries not found
**Solution**:
1. Install Microsoft Visual C++ Redistributable
2. Install latest .NET Framework
3. Update DirectX runtime
4. Install latest GPU drivers

### Post-Installation Issues

#### Application Won't Start
**Problem**: TurboSnail crashes on startup
**Solutions**:
1. **Check Logs**: View `C:\Users\User\AppData\Local\TurboSnail\logs`
2. **Update Drivers**: Install latest GPU drivers
3. **Repair Installation**: Run installer again
4. **Clean Reinstall**: Uninstall and reinstall

#### GPU Acceleration Issues
**Problem**: GPU features not working
**Solutions**:
1. **Check GPU Support**: Verify GPU meets requirements
2. **Update Drivers**: Install latest graphics drivers
3. **Disable GPU**: Use CPU-only mode temporarily
4. **Check OpenCL**: Verify OpenCL runtime installed

#### File Association Problems
**Problem**: 3D files don't open with TurboSnail
**Solutions**:
1. **Manual Association**: Right-click file → Open with → Choose default app
2. **Reinstall**: Repair installation with file associations
3. **Registry Fix**: Manual registry configuration

## Updates and Maintenance

### Automatic Updates

#### Update Settings
- **Check Frequency**: Daily, weekly, or manual
- **Beta Updates**: Include pre-release versions
- **Download Behavior**: Automatic download or notify only
- **Install Timing**: Immediate or scheduled

#### Update Process
1. **Check for Updates**: Periodic server query
2. **Download**: Automatic background download
3. **Verify**: Check file integrity and signatures
4. **Install**: Apply updates on next restart

### Manual Updates

#### Check for Updates
1. **Help Menu**: Help → Check for Updates
2. **Settings**: Settings → Updates → Check Now
3. **Command Line**: `TurboSnail.exe --check-updates`

#### Download and Install
1. **Download**: Get latest installer from website
2. **Close Application**: Exit TurboSnail completely
3. **Run Installer**: Execute new version installer
4. **Migrate Settings**: Automatically preserve configurations

### Maintenance Tasks

#### Cache Management
- **Clear Cache**: Remove temporary files
- **Compact Database**: Optimize settings storage
- **Clean Logs**: Remove old log files

#### Backup and Restore
- **Export Settings**: Save all configurations
- **Import Settings**: Restore from backup
- **Profile Migration**: Move profiles between systems

#### Performance Optimization
- **Disk Cleanup**: Remove unnecessary files
- **Defragment**: Optimize file access (HDD only)
- **Memory Management**: Configure RAM usage

### System Integration

#### File Explorer Integration
- **Context Menu**: Right-click file actions
- **Thumbnail Previews**: Show 3D model thumbnails
- **Property Handlers**: Display model metadata

#### Shell Extensions
- **Drag and Drop**: Direct file loading
- **Print To**: Direct printing from Explorer
- **Send To**: Quick access options

---

## Installation Checklist

□ [ ] Verify system meets requirements
□ [ ] Download official installer from turbosnail.com
□ [ ] Verify file integrity with checksum
□ [ ] Run installer as administrator
□ [ ] Select appropriate installation options
□ [ ] Complete first-time setup wizard
□ [ ] Configure printer and materials
□ [ ] Test slicing with sample model
□ [ ] Configure automatic updates
□ [ ] Verify file associations work correctly

**Need Help?**
- Documentation: [docs.turbosnail.com](https://docs.turbosnail.com)
- Support Forum: [community.turbosnail.com](https://community.turbosnail.com)
- Contact Support: [support@turbosnail.com](mailto:support@turbosnail.com)

---

**Guide Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024