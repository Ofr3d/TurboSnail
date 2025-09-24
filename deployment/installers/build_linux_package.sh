#!/bin/bash
# TurboSnail Linux Package Build Script
# Part of Week 4 Final Integration - Cross-platform Deployment Automation

set -e

echo "==================================="
echo "TurboSnail Linux Package Builder"
echo "==================================="
echo

# Configuration
VERSION="1.0.0"
BUILD_CONFIG="Release"
VCPKG_ROOT="$(pwd)/vcpkg"
BUILD_DIR="$(pwd)/build"
INSTALLER_DIR="$(pwd)/deployment/installers"
PACKAGE_TYPE="deb"  # Can be "deb", "rpm", or "appimage"

# Check prerequisites
echo "Checking prerequisites..."

if [[ $EUID -ne 0 ]]; then
   echo "This script must be run as root for package building"
   exit 1
fi

if [ ! -d "$VCPKG_ROOT" ]; then
    echo "ERROR: vcpkg not found at $VCPKG_ROOT"
    exit 1
fi

if [ ! -d "$BUILD_DIR" ]; then
    echo "ERROR: Build directory not found. Run build first."
    exit 1
fi

# Install build dependencies
echo "Installing build dependencies..."
apt-get update
apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libx11-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxcursor-dev \
    libxi-dev \
    libgtk-3-dev \
    desktop-file-utils \
    librsvg2-bin \
    xdg-utils

# Create installer directory
mkdir -p "$INSTALLER_DIR"

# Build the application
echo
echo "Building TurboSnail application..."
cd "$BUILD_DIR"
cmake --build . --config $BUILD_CONFIG

echo "Build completed successfully!"

# Create package structure
echo
echo "Creating package structure..."

PACKAGE_DIR="$INSTALLER_DIR/package"
DEBIAN_DIR="$PACKAGE_DIR/DEBIAN"
USR_DIR="$PACKAGE_DIR/usr"
USR_BIN_DIR="$USR_DIR/bin"
USR_SHARE_DIR="$USR_DIR/share"
APP_DIR="$USR_SHARE_DIR/turbosnail"

# Create directories
mkdir -p "$DEBIAN_DIR"
mkdir -p "$USR_BIN_DIR"
mkdir -p "$APP_DIR"
mkdir -p "$USR_SHARE_DIR/applications"
mkdir -p "$USR_SHARE_DIR/icons/hicolor/256x256/apps"
mkdir -p "$USR_SHARE_DIR/doc/turbosnail"
mkdir -p "$USR_SHARE_DIR/man/man1"

# Copy application files
echo "Copying application files..."
cp "$BUILD_DIR/bin/$BUILD_CONFIG/turbo_snail" "$APP_DIR/"
cp "$BUILD_DIR/bin/$BUILD_CONFIG/turbo_snail_gui" "$APP_DIR/"
cp "$BUILD_DIR/bin/$BUILD_CONFIG/turbo_snail_viewer" "$APP_DIR/"

# Copy dependencies
echo "Copying dependencies..."
cp -r "$VCPKG_ROOT/installed/x64-linux/lib" "$APP_DIR/"
cp -r "$VCPKG_ROOT/installed/x64-linux/share" "$APP_DIR/"

# Create desktop file
echo "Creating desktop file..."
cat > "$USR_SHARE_DIR/applications/turbosnail.desktop" << 'EOF'
[Desktop Entry]
Version=1.0
Type=Application
Name=TurboSnail 3D Slicer
Comment=Professional-grade 3D slicer with GPU acceleration
Exec=/usr/share/turbosnail/turbo_snail_gui
Icon=turbosnail
Terminal=false
Categories=Graphics;3DGraphics;Engineering;
MimeType=application/sla;model/stl;model/obj;model/x-3mf;
Keywords=3d;printing;slicer;model;
EOF

# Copy icons (assuming they exist)
if [ -d "brand" ]; then
    echo "Copying icons..."
    cp "brand/turbosnail-icon.png" "$USR_SHARE_DIR/icons/hicolor/256x256/apps/turbosnail.png" 2>/dev/null || true
fi

# Create control file
echo "Creating control file..."
cat > "$DEBIAN_DIR/control" << EOF
Package: turbosnail
Version: $VERSION
Section: graphics
Priority: optional
Architecture: amd64
Depends: libc6, libstdc++6, libgl1, libglu1, libgtk-3-0, libx11-6
Recommends: openscad, printrun
Suggests: cura, prusa-slicer
Installed-Size: 50000
Maintainer: TurboSnail Technologies <support@turbosnail.com>
Homepage: https://turbosnail.com
Description: Professional-grade 3D slicer with GPU acceleration
 TurboSnail is a next-generation 3D slicer that combines AI optimization,
 GPU acceleration, and advanced multi-material support to deliver
 exceptional print quality and performance.
 .
 Features:
   * AI-powered orientation optimization
   * OpenCL GPU acceleration (10x faster)
   * Multi-material AMS/MMU integration
   * Support for STL, OBJ, 3MF, PLY, STEP files
   * Advanced algorithms (tree supports, vase mode, ironing)
   * Professional-grade quality validation
   * Cloud synchronization capabilities
EOF

# Create post-installation script
echo "Creating post-installation script..."
cat > "$DEBIAN_DIR/postinst" << 'EOF'
#!/bin/bash
set -e

# Update desktop database
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications
fi

# Update icon cache
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q /usr/share/icons/hicolor
fi

# Set up file associations
xdg-mime default turbosnail.desktop model/stl
xdg-mime default turbosnail.desktop model/obj
xdg-mime default turbosnail.desktop model/x-3mf

# Create symlinks for convenience
ln -sf /usr/share/turbosnail/turbo_snail /usr/bin/turbosnail
ln -sf /usr/share/turbosnail/turbo_snail_gui /usr/bin/turbosnail-gui
ln -sf /usr/share/turbosnail/turbo_snail_viewer /usr/bin/turbosnail-viewer

echo "TurboSnail installation completed successfully!"
EOF

chmod +x "$DEBIAN_DIR/postinst"

# Create pre-removal script
echo "Creating pre-removal script..."
cat > "$DEBIAN_DIR/prerm" << 'EOF'
#!/bin/bash
set -e

# Remove symlinks
rm -f /usr/bin/turbosnail
rm -f /usr/bin/turbosnail-gui
rm -f /usr/bin/turbosnail-viewer

# Remove file associations
xdg-mime default org.kde.prusa-slicer.desktop model/stl 2>/dev/null || true
xdg-mime default org.kde.prusa-slicer.desktop model/obj 2>/dev/null || true
xdg-mime default org.kde.prusa-slicer.desktop model/x-3mf 2>/dev/null || true
EOF

chmod +x "$DEBIAN_DIR/prerm"

# Build the package
echo
echo "Building Debian package..."
cd "$INSTALLER_DIR"
dpkg-deb --build package "turbosnail_${VERSION}_amd64.deb"

if [ $? -eq 0 ]; then
    echo "Debian package built successfully!"
else
    echo "ERROR: Package build failed"
    exit 1
fi

# Create AppImage
echo
echo "Creating AppImage..."
mkdir -p "$INSTALLER_DIR/appimage"
APPIMAGE_DIR="$INSTALLER_DIR/appimage/TurboSnail.AppDir"

mkdir -p "$APPIMAGE_DIR"
mkdir -p "$APPIMAGE_DIR/usr/bin"
mkdir -p "$APPIMAGE_DIR/usr/lib"
mkdir -p "$APPIMAGE_DIR/usr/share/applications"
mkdir -p "$APPIMAGE_DIR/usr/share/icons"

# Copy files to AppImage
cp -r "$APP_DIR"/* "$APPIMAGE_DIR/usr/"
cp "$USR_SHARE_DIR/applications/turbosnail.desktop" "$APPIMAGE_DIR/"
cp "$USR_SHARE_DIR/icons/hicolor/256x256/apps/turbosnail.png" "$APPIMAGE_DIR/.icon.png" 2>/dev/null || true

# Create AppRun script
cat > "$APPIMAGE_DIR/AppRun" << 'EOF'
#!/bin/bash
SELF=$(readlink -f "$0")
HERE=${SELF%/*}
export PATH="${HERE}/usr/bin/:${HERE}/usr/sbin/:${HERE}/usr/games/:${HERE}/bin/:${HERE}/sbin/${PATH:+:$PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib/:${HERE}/usr/lib/i386-linux-gnu/:${HERE}/usr/lib/x86_64-linux-gnu/:${HERE}/usr/lib32/:${HERE}/usr/lib64/:${HERE}/lib/:${HERE}/lib/i386-linux-gnu/:${HERE}/lib/x86_64-linux-gnu/:${HERE}/lib32/:${HERE}/lib64/${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# Determine which application to launch
case "$1" in
    --gui|gui)
        exec "${HERE}/usr/bin/turbo_snail_gui" "${@:2}"
        ;;
    --viewer|viewer)
        exec "${HERE}/usr/bin/turbo_snail_viewer" "${@:2}"
        ;;
    *)
        exec "${HERE}/usr/bin/turbo_snail" "$@"
        ;;
esac
EOF

chmod +x "$APPIMAGE_DIR/AppRun"

# Download and run appimagetool if not available
if ! command -v appimagetool >/dev/null 2>&1; then
    echo "Downloading appimagetool..."
    wget -q "https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"
    chmod +x appimagetool-x86_64.AppImage
    ./appimagetool-x86_64.AppImage "$APPIMAGE_DIR"
    rm appimagetool-x86_64.AppImage
else
    appimagetool "$APPIMAGE_DIR"
fi

# Create verification script
echo "Creating verification script..."
cat > "$INSTALLER_DIR/verify_linux_install.sh" << 'EOF'
#!/bin/bash
echo "=================================="
echo "TurboSnail Linux Installation Verification"
echo "=================================="
echo

# Check if TurboSnail is installed
if command -v turbosnail >/dev/null 2>&1; then
    echo "[X] TurboSnail command found"
    TURBOSNAIL_PATH=$(command -v turbosnail)
    echo "    Location: $TURBOSNAIL_PATH"
else
    echo "[ ] TurboSnail command NOT found"
fi

# Check GUI application
if command -v turbosnail-gui >/dev/null 2>&1; then
    echo "[X] TurboSnail GUI found"
else
    echo "[ ] TurboSnail GUI NOT found"
fi

# Check application files
if [ -d "/usr/share/turbosnail" ]; then
    echo "[X] Application directory found"

    # Check main executable
    if [ -f "/usr/share/turbosnail/turbo_snail" ]; then
        echo "[X] Main executable found"
    else
        echo "[ ] Main executable NOT found"
    fi

    # Check GUI executable
    if [ -f "/usr/share/turbosnail/turbo_snail_gui" ]; then
        echo "[X] GUI executable found"
    else
        echo "[ ] GUI executable NOT found"
    fi
else
    echo "[ ] Application directory NOT found"
fi

# Check desktop file
if [ -f "/usr/share/applications/turbosnail.desktop" ]; then
    echo "[X] Desktop file found"
else
    echo "[ ] Desktop file NOT found"
fi

# Check icon
if [ -f "/usr/share/icons/hicolor/256x256/apps/turbosnail.png" ]; then
    echo "[X] Application icon found"
else
    echo "[ ] Application icon NOT found"
fi

# Check file associations
if xdg-mime query default model/stl | grep -q turbosnail; then
    echo "[X] STL file association found"
else
    echo "[ ] STL file association NOT found"
fi

echo
echo "=================================="
echo "Verification Complete"
echo "=================================="
EOF

chmod +x "$INSTALLER_DIR/verify_linux_install.sh"

# Create portable version
echo "Creating portable version..."
PORTABLE_DIR="$INSTALLER_DIR/linux_portable"
mkdir -p "$PORTABLE_DIR"

# Copy files
cp -r "$APP_DIR"/* "$PORTABLE_DIR/"
cat > "$PORTABLE_DIR/turbosnail-portable" << 'EOF'
#!/bin/bash
# TurboSnail Linux Portable Launcher

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$SCRIPT_DIR/lib:$LD_LIBRARY_PATH"
export TURBOSNAIL_DATA_DIR="$SCRIPT_DIR/data"
export TURBOSNAIL_CONFIG_DIR="$SCRIPT_DIR/config"

# Create data directories if they don't exist
mkdir -p "$TURBOSNAIL_DATA_DIR"
mkdir -p "$TURBOSNAIL_CONFIG_DIR"

# Launch the application
case "$1" in
    --gui|gui)
        exec "$SCRIPT_DIR/turbo_snail_gui" "${@:2}"
        ;;
    --viewer|viewer)
        exec "$SCRIPT_DIR/turbo_snail_viewer" "${@:2}"
        ;;
    *)
        exec "$SCRIPT_DIR/turbo_snail" "$@"
        ;;
esac
EOF

chmod +x "$PORTABLE_DIR/turbosnail-portable"

# Create portable archive
cd "$INSTALLER_DIR"
tar -czf "TurboSnail-Portable-${VERSION}-linux.tar.gz" -C linux_portable .

echo
echo "==================================="
echo "Linux Package Build Summary"
echo "==================================="
echo
echo "[X] Application built successfully"
echo "[X] Debian package created: turbosnail_${VERSION}_amd64.deb"
echo "[X] AppImage created: TurboSnail-${VERSION}-x86_64.AppImage"
echo "[X] Portable version created: TurboSnail-Portable-${VERSION}-linux.tar.gz"
echo "[X] Verification script created"
echo
echo "All Linux deployment packages created successfully!"
echo

exit 0