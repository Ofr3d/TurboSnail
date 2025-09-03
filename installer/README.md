# Turbo Snail Installation Suite

This folder contains the complete installation system for Turbo Snail 3D Slicer.

## 🚀 Quick Start

### Prerequisites
1. **Install NSIS**: Download from https://nsis.sourceforge.io/
2. **Build Turbo Snail**: Ensure `build/Release/turbo-snail.exe` exists

### Build Installer
```bash
# Navigate to installer directory
cd installer

# Run the build script
build_installer.bat
```

This will create: **`TurboSnail_Setup_v1.0.0.exe`** - Ready to distribute!

## 📦 What Gets Installed

### Core Components
- ✅ **turbo-snail.exe** - Main slicer application
- ✅ **turbo_snail_professional_slicer_gui.html** - Web interface
- ✅ **art/** - Logo and branding assets
- ✅ **samples/** - Example STL models for testing

### Installation Features
- ✅ **Desktop shortcut** (optional)
- ✅ **Start Menu shortcuts** 
- ✅ **File associations** (STL, 3MF files open with Turbo Snail)
- ✅ **Uninstaller** (clean removal)
- ✅ **Registry integration** (Add/Remove Programs)

## 🔧 Installation Options

When users run the installer, they can choose:

1. **Full Installation** - Everything included
2. **Minimal Installation** - Core files only

## 📁 File Structure

```
installer/
├── TurboSnail_Installer.nsi    # NSIS installer script
├── build_installer.bat         # Easy build script
├── LICENSE.txt                 # Auto-generated license
├── assets/                     # Installer graphics
│   ├── turbo_snail.ico        # App icon
│   ├── header.bmp             # Installer header
│   └── welcome.bmp            # Welcome screen
└── README.md                  # This file
```

## 🎯 Requirements

### For Building
- **NSIS 3.08+** installed and in PATH
- **Turbo Snail** built in Release mode
- **Windows 10/11** (build environment)

### For Users
- **Windows 10/11 x64**
- **250MB disk space**
- **Administrator privileges** (for installation)

## 🧪 Testing

After building the installer:

1. **Test on clean VM** - Verify everything installs correctly
2. **Check shortcuts** - Desktop and Start Menu work
3. **Test file associations** - Double-clicking STL files opens Turbo Snail
4. **Verify uninstall** - Clean removal with no leftover files

## 🎨 Customization

To customize branding:

1. Replace `assets/turbo_snail.ico` with your icon
2. Replace `assets/header.bmp` (150x57 pixels)  
3. Replace `assets/welcome.bmp` (164x314 pixels)
4. Edit company name in `TurboSnail_Installer.nsi`

## 🚨 Troubleshooting

**"NSIS not found"**
- Download from https://nsis.sourceforge.io/
- Add to PATH: `C:\Program Files (x86)\NSIS`

**"turbo-snail.exe not found"**
- Build the project first: `cmake --build build --config Release`
- Check file exists at: `build/Release/turbo-snail.exe`

**Installer build fails**
- Check NSIS output for specific errors
- Ensure all referenced files exist
- Verify paths in `.nsi` file are correct

## 📋 Distribution Checklist

Before releasing:

- [ ] Test installer on clean system
- [ ] Verify all shortcuts work
- [ ] Check file associations
- [ ] Test uninstaller
- [ ] Scan with antivirus
- [ ] Sign executable (if required)
- [ ] Upload to GitHub releases

---

**Ready to create professional Windows installers for Turbo Snail! 🚀**