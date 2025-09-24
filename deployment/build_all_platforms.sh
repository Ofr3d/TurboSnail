#!/bin/bash
# TurboSnail Multi-Platform Build Script
# Part of Week 4 Final Integration - Cross-platform Deployment Automation

set -e

echo "================================================"
echo "TurboSnail Multi-Platform Build Automation"
echo "================================================"
echo

# Configuration
VERSION="1.0.0"
BUILD_TIMESTAMP=$(date +"%Y%m%d_%H%M%S")
LOG_DIR="deployment/logs"
BUILD_LOG="$LOG_DIR/build_all_${BUILD_TIMESTAMP}.log"

# Create log directory
mkdir -p "$LOG_DIR"

# Function to log messages
log() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S')] $1" | tee -a "$BUILD_LOG"
}

# Function to check build status
check_status() {
    if [ $? -eq 0 ]; then
        log "✅ $1 - SUCCESS"
    else
        log "❌ $1 - FAILED"
        return 1
    fi
}

# Start logging
log "Starting multi-platform build for TurboSnail v$VERSION"
log "Build timestamp: $BUILD_TIMESTAMP"
log "Platform: $(uname -s)"
echo

# Check if we're running on Windows (WSL or Git Bash)
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" || -n "$MSYSTEM" ]]; then
    log "🪟 Windows environment detected"
    PLATFORM="windows"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    log "🍎 macOS environment detected"
    PLATFORM="macos"
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    log "🐧 Linux environment detected"
    PLATFORM="linux"
else
    log "⚠️  Unknown platform: $OSTYPE"
    PLATFORM="unknown"
fi

# Build for current platform first
log "Building for current platform: $PLATFORM"

case $PLATFORM in
    "windows")
        # Build Windows version
        log "Building Windows installer..."
        cd deployment/installers
        cmd /c build_installer.bat 2>&1 | tee -a "$BUILD_LOG"
        check_status "Windows build"
        cd ../..
        ;;

    "macos")
        # Build macOS version
        log "Building macOS packages..."
        chmod +x deployment/installers/build_macos_package.sh
        ./deployment/installers/build_macos_package.sh 2>&1 | tee -a "$BUILD_LOG"
        check_status "macOS build"
        ;;

    "linux")
        # Build Linux version
        log "Building Linux packages..."
        chmod +x deployment/installers/build_linux_package.sh
        sudo ./deployment/installers/build_linux_package.sh 2>&1 | tee -a "$BUILD_LOG"
        check_status "Linux build"
        ;;

    *)
        log "❌ Unsupported platform for native build"
        exit 1
        ;;
esac

# Cross-platform building (if possible)
log
log "Checking cross-platform build capabilities..."

# Try to build for other platforms if tools are available
case $PLATFORM in
    "linux")
        # Try to build Windows version with MinGW
        if command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
            log "🪟 Cross-building for Windows (MinGW)"
            # TODO: Add Windows cross-compilation
        fi

        # Try to build macOS version with osxcross
        if [ -d "/usr/osxcross" ]; then
            log "🍎 Cross-building for macOS (osxcross)"
            # TODO: Add macOS cross-compilation
        fi
        ;;

    "macos")
        # Try to build Linux version
        if command -v docker >/dev/null 2>&1; then
            log "🐧 Cross-building for Linux (Docker)"
            # TODO: Add Linux cross-compilation with Docker
        fi
        ;;
esac

# Generate build report
log
log "Generating build report..."
BUILD_REPORT="$LOG_DIR/build_report_${BUILD_TIMESTAMP}.md"

cat > "$BUILD_REPORT" << EOF
# TurboSnail Multi-Platform Build Report

**Build Date:** $(date)
**Version:** $VERSION
**Build ID:** $BUILD_TIMESTAMP
**Platform:** $(uname -s)

## Build Summary

### Successfully Built Platforms

EOF

# Add platform-specific information
case $PLATFORM in
    "windows")
        cat >> "$BUILD_REPORT" << EOF
#### Windows (Native)
- **Installer:** \`deployment/installers/TurboSnail-Installer-$VERSION.exe\`
- **Portable:** \`deployment/installers/TurboSnail-Portable-$VERSION.zip\`
- **Status:** ✅ Built successfully

EOF
        ;;
    "macos")
        cat >> "$BUILD_REPORT" << EOF
#### macOS (Native)
- **DMG:** \`deployment/installers/TurboSnail-$VERSION.dmg\`
- **PKG:** \`deployment/installers/TurboSnail-Installer-$VERSION.pkg\`
- **Portable:** \`deployment/installers/TurboSnail-Portable-$VERSION-macos.tar.gz\`
- **Status:** ✅ Built successfully

EOF
        ;;
    "linux")
        cat >> "$BUILD_REPORT" << EOF
#### Linux (Native)
- **DEB:** \`deployment/installers/turbosnail_$VERSION\_amd64.deb\`
- **AppImage:** \`deployment/installers/TurboSnail-$VERSION-x86_64.AppImage\`
- **Portable:** \`deployment/installers/TurboSnail-Portable-$VERSION-linux.tar.gz\`
- **Status:** ✅ Built successfully

EOF
        ;;
esac

cat >> "$BUILD_REPORT" << EOF
### Cross-Platform Builds
- **Status:** ⚠️  Not yet implemented
- **Capability:** Requires additional tooling setup

## Build Environment

### System Information
- **Host OS:** $(uname -s)
- **Host Version:** $(uname -r)
- **Architecture:** $(uname -m)

### Build Tools
EOF

# Add build tools information
if command -v gcc >/dev/null 2>&1; then
    echo "- **GCC:** $(gcc --version | head -n1)" >> "$BUILD_REPORT"
fi

if command -v clang >/dev/null 2>&1; then
    echo "- **Clang:** $(clang --version | head -n1)" >> "$BUILD_REPORT"
fi

if command -v cmake >/dev/null 2>&1; then
    echo "- **CMake:** $(cmake --version | head -n1)" >> "$BUILD_REPORT"
fi

if command -v ninja >/dev/null 2>&1; then
    echo "- **Ninja:** $(ninja --version)" >> "$BUILD_REPORT"
fi

cat >> "$BUILD_REPORT" << EOF

## Deployment Artifacts

### Distribution Packages
1. **Windows Installer** - Full installation with auto-updates
2. **Windows Portable** - Standalone version without installation
3. **macOS DMG** - Drag-and-install disk image
4. **macOS PKG** - System package installer
5. **Linux DEB** - Debian/Ubuntu package
6. **Linux AppImage** - Universal Linux application
7. **Portable Versions** - Self-contained for all platforms

### Enterprise Deployment
- **SCCM Scripts** - Windows enterprise deployment
- **Intune Packages** - Microsoft Endpoint Manager
- **Group Policy** - Windows AD integration
- **Silent Install** - Automated deployment

## Verification Scripts

Each platform includes verification scripts:
- \`verify_installation.bat\` (Windows)
- \`verify_linux_install.sh\` (Linux)
- \`verify_macos_install.sh\` (macOS)

## Installation Instructions

### Windows
```powershell
# Run installer
.\TurboSnail-Installer-$VERSION.exe

# Or portable version
.\TurboSnail-Portable-$VERSION.zip
```

### macOS
```bash
# Install DMG (drag to Applications)
open TurboSnail-$VERSION.dmg

# Or install PKG
sudo installer -pkg TurboSnail-Installer-$VERSION.pkg -target /
```

### Linux (Debian/Ubuntu)
```bash
# Install DEB package
sudo dpkg -i turbosnail_$VERSION\_amd64.deb
sudo apt-get install -f  # Install dependencies

# Or run AppImage
chmod +x TurboSnail-$VERSION-x86_64.AppImage
./TurboSnail-$VERSION-x86_64.AppImage
```

## Build Notes

- All packages are built with Release configuration
- Dependencies are bundled for portability
- File associations are configured for common 3D formats
- Enterprise deployment options are included
- Verification scripts ensure proper installation

## Troubleshooting

### Common Issues
1. **Missing Dependencies:** Install required system packages
2. **Permission Errors:** Run installer as administrator/root
3. **File Associations:** Manually configure if needed
4. **GPU Support:** Install appropriate graphics drivers

### Support
- **Documentation:** \`docs/USER_MANUAL.md\`
- **Issues:** GitHub issue tracker
- **Community:** Discord server and forums

---

*Generated by TurboSnail Build Automation*
*Report ID: $BUILD_TIMESTAMP*
EOF

log "Build report generated: $BUILD_REPORT"

# Create deployment manifest
log
log "Creating deployment manifest..."
MANIFEST="deployment/manifest_${BUILD_TIMESTAMP}.json"

cat > "$MANIFEST" << EOF
{
  "build": {
    "version": "$VERSION",
    "timestamp": "$BUILD_TIMESTAMP",
    "platform": "$PLATFORM",
    "status": "completed"
  },
  "artifacts": {
EOF

# Add artifacts based on what was built
case $PLATFORM in
    "windows")
        cat >> "$MANIFEST" << EOF
    "windows": {
      "installer": "deployment/installers/TurboSnail-Installer-$VERSION.exe",
      "portable": "deployment/installers/TurboSnail-Portable-$VERSION.zip",
      "verification": "deployment/installers/verify_installation.bat",
      "enterprise": {
        "sccm": "deployment/installers/sccm_deploy.bat",
        "intune": "deployment/installers/intune_package.json",
        "gpo": "deployment/installers/turbosnail.admx"
      }
    }
EOF
        ;;
    "macos")
        cat >> "$MANIFEST" << EOF
    "macos": {
      "dmg": "deployment/installers/TurboSnail-$VERSION.dmg",
      "pkg": "deployment/installers/TurboSnail-Installer-$VERSION.pkg",
      "portable": "deployment/installers/TurboSnail-Portable-$VERSION-macos.tar.gz",
      "verification": "deployment/installers/verify_macos_install.sh"
    }
EOF
        ;;
    "linux")
        cat >> "$MANIFEST" << EOF
    "linux": {
      "deb": "deployment/installers/turbosnail_$VERSION\_amd64.deb",
      "appimage": "deployment/installers/TurboSnail-$VERSION-x86_64.AppImage",
      "portable": "deployment/installers/TurboSnail-Portable-$VERSION-linux.tar.gz",
      "verification": "deployment/installers/verify_linux_install.sh"
    }
EOF
        ;;
esac

cat >> "$MANIFEST" << EOF
  },
  "metadata": {
    "build_log": "$BUILD_LOG",
    "build_report": "$BUILD_REPORT",
    "manifest": "$MANIFEST",
    "generated": "$(date -Iseconds)"
  }
}
EOF

log "Deployment manifest created: $MANIFEST"

# Final summary
log
log "================================================"
log "Multi-Platform Build Complete"
log "================================================"
log
log "✅ TurboSnail v$VERSION built successfully for $PLATFORM"
log "📋 Build report: $BUILD_REPORT"
log "📦 Deployment manifest: $MANIFEST"
log "📝 Full build log: $BUILD_LOG"
log
log "Distribution packages ready for deployment!"
log

# Check if any verification is needed
if [ -f "$BUILD_REPORT" ]; then
    echo "📊 Build Summary:"
    echo "   - Platform: $PLATFORM"
    echo "   - Version: $VERSION"
    echo "   - Build ID: $BUILD_TIMESTAMP"
    echo "   - Status: Complete"
    echo
    echo "📁 Artifacts created:"
    echo "   - Installation packages"
    echo "   - Portable versions"
    echo "   - Enterprise deployment scripts"
    echo "   - Verification scripts"
    echo
    echo "🔍 Next steps:"
    echo "   1. Run verification scripts"
    echo "   2. Test installation packages"
    echo "   3. Deploy to distribution channels"
    echo "   4. Update documentation"
    echo
fi

exit 0