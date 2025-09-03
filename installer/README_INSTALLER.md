# TurboSnail Installer

## Quick Start

1. **Install NSIS**: Download and install from [https://nsis.sourceforge.io/](https://nsis.sourceforge.io/)
2. **Build the project**: `cmake --build build --config Release`
3. **Run installer script**: `build_installer.bat`

## What Gets Installed

The installer creates a professional installation package that includes:

### Core Files
- `turbo-snail.exe` - Main command-line slicer
- `turbo-snail-console-gui.exe` - Console GUI interface
- `test-basic.exe` - Basic functionality tests
- `test-stl-loader.exe` - STL file loading tests

### Installation Options
- ✅ **Desktop Shortcut** - Quick access from desktop
- ✅ **Start Menu Shortcuts** - Program menu integration  
- ✅ **File Associations** - .gcode files open with TurboSnail
- ✅ **Add to PATH** - Command-line access from anywhere

### Professional Features
- Windows registry integration
- Proper uninstall support
- Add/Remove Programs entry
- Digital signature ready
- Modern UI with progress bars

## Manual Build (Advanced)

If you need to customize the installer:

```batch
cd installer
makensis TurboSnail_Installer.nsi
```

## Troubleshooting

### "NSIS not found"
- Install NSIS from the official website
- Restart your command prompt after installation
- Ensure NSIS is added to your system PATH

### "turbo-snail.exe not found" 
- Run: `cmake --build build --config Release`
- Check that `build\Release\turbo-snail.exe` exists

### "Access denied" during installation
- Run the installer as Administrator
- Some antivirus software may block the installer

## Distribution

The created `TurboSnail_Setup_v1.0.0.exe` is a standalone installer that:
- Requires no additional files
- Works on Windows 7/8/10/11 (64-bit)
- Installs to Program Files by default
- Creates proper uninstall entries

## File Structure

```
installer/
├── TurboSnail_Installer.nsi    # Main NSIS script
├── LICENSE.txt                 # Software license
├── README_INSTALLER.md         # This file
└── assets/ (optional)
    ├── header.bmp              # Installer header image
    ├── welcome.bmp             # Welcome page image
    └── turbo_snail.ico         # Application icon
```

## Version Information

- **Version**: 1.0.0
- **Publisher**: Mako Development Team  
- **Architecture**: x64
- **Supported OS**: Windows 7+ (64-bit)
- **Size**: ~5-15 MB (depending on dependencies)