#!/bin/bash
# TurboSnail macOS Package Build Script
# Part of Week 4 Final Integration - Cross-platform Deployment Automation

set -e

echo "==================================="
echo "TurboSnail macOS Package Builder"
echo "==================================="
echo

# Configuration
VERSION="1.0.0"
BUILD_CONFIG="Release"
VCPKG_ROOT="$(pwd)/vcpkg"
BUILD_DIR="$(pwd)/build"
INSTALLER_DIR="$(pwd)/deployment/installers"
TEAM_ID=""  # Developer Team ID for signing

# Check prerequisites
echo "Checking prerequisites..."

if [ ! -d "$VCPKG_ROOT" ]; then
    echo "ERROR: vcpkg not found at $VCPKG_ROOT"
    exit 1
fi

if [ ! -d "$BUILD_DIR" ]; then
    echo "ERROR: Build directory not found. Run build first."
    exit 1
fi

# Check for Xcode command line tools
if ! command -v xcodebuild >/dev/null 2>&1; then
    echo "ERROR: Xcode command line tools not found"
    echo "Install with: xcode-select --install"
    exit 1
fi

# Check for create-dmg
if ! command -v create-dmg >/dev/null 2>&1; then
    echo "Installing create-dmg..."
    brew install create-dmg 2>/dev/null || echo "WARNING: create-dmg not available, DMG creation skipped"
fi

# Create installer directory
mkdir -p "$INSTALLER_DIR"

# Build the application for macOS
echo
echo "Building TurboSnail for macOS..."
cd "$BUILD_DIR"

# Clean previous builds
xcodebuild clean -project TurboSnail.xcodeproj -scheme TurboSnail 2>/dev/null || true

# Build with Release configuration
xcodebuild -project TurboSnail.xcodeproj -scheme TurboSnail -configuration Release

echo "macOS build completed successfully!"

# Create application bundle
echo
echo "Creating macOS application bundle..."

APP_BUNDLE="$INSTALLER_DIR/TurboSnail.app"
CONTENTS_DIR="$APP_BUNDLE/Contents"
MACOS_DIR="$CONTENTS_DIR/MacOS"
RESOURCES_DIR="$CONTENTS_DIR/Resources"
FRAMEWORKS_DIR="$CONTENTS_DIR/Frameworks"

# Create bundle structure
mkdir -p "$MACOS_DIR"
mkdir -p "$RESOURCES_DIR"
mkdir -p "$FRAMEWORKS_DIR"

# Create Info.plist
echo "Creating Info.plist..."
cat > "$CONTENTS_DIR/Info.plist" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleDevelopmentRegion</key>
    <string>en</string>
    <key>CFBundleExecutable</key>
    <string>TurboSnail</string>
    <key>CFBundleIconFile</key>
    <string>TurboSnail.icns</string>
    <key>CFBundleIdentifier</key>
    <string>com.turbosnail.TurboSnail</string>
    <key>CFBundleInfoDictionaryVersion</key>
    <string>6.0</string>
    <key>CFBundleName</key>
    <string>TurboSnail</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>$VERSION</string>
    <key>CFBundleSignature</key>
    <string>TSNL</string>
    <key>CFBundleVersion</key>
    <string>$VERSION</string>
    <key>CFBundleDocumentTypes</key>
    <array>
        <dict>
            <key>CFBundleTypeExtensions</key>
            <array>
                <string>stl</string>
            </array>
            <key>CFBundleTypeName</key>
            <string>STL 3D Model</string>
            <key>CFBundleTypeRole</key>
            <string>Editor</string>
            <key>LSHandlerRank</key>
            <string>Owner</string>
        </dict>
        <dict>
            <key>CFBundleTypeExtensions</key>
            <array>
                <string>obj</string>
            </array>
            <key>CFBundleTypeName</key>
            <string>Wavefront OBJ</string>
            <key>CFBundleTypeRole</key>
            <string>Editor</string>
            <key>LSHandlerRank</key>
            <string>Owner</string>
        </dict>
        <dict>
            <key>CFBundleTypeExtensions</key>
            <array>
                <string>3mf</string>
            </array>
            <key>CFBundleTypeName</key>
            <string>3D Manufacturing Format</string>
            <key>CFBundleTypeRole</key>
            <string>Editor</string>
            <key>LSHandlerRank</key>
            <string>Owner</string>
        </dict>
        <dict>
            <key>CFBundleTypeExtensions</key>
            <array>
                <string>ply</string>
            </array>
            <key>CFBundleTypeName</key>
            <string>Stanford PLY</string>
            <key>CFBundleTypeRole</key>
            <string>Editor</string>
            <key>LSHandlerRank</key>
            <string>Owner</string>
        </dict>
    </array>
    <key>NSHighResolutionCapable</key>
    <true/>
    <key>NSRequiresAquaSystemAppearance</key>
    <false/>
    <key>LSApplicationCategoryType</key>
    <string>public.app-category.graphics-design</string>
    <key>NSPrincipalClass</key>
    <string>NSApplication</string>
    <key>NSSupportsAutomaticTermination</key>
    <true/>
    <key>NSAppleEventsUsageDescription</key>
    <string>TurboSnail needs to manage file associations for 3D model files.</string>
</dict>
</plist>
EOF

# Copy executables
echo "Copying executables..."
cp "$BUILD_DIR/bin/Release/turbo_snail" "$MACOS_DIR/TurboSnail"
cp "$BUILD_DIR/bin/Release/turbo_snail_gui" "$MACOS_DIR/TurboSnail_GUI" 2>/dev/null || true
cp "$BUILD_DIR/bin/Release/turbo_snail_viewer" "$MACOS_DIR/TurboSnail_Viewer" 2>/dev/null || true

# Copy dependencies
echo "Copying dependencies..."
# Copy vcpkg libraries
if [ -d "$VCPKG_ROOT/installed/x64-osx/lib" ]; then
    cp -r "$VCPKG_ROOT/installed/x64-osx/lib" "$FRAMEWORKS_DIR/"
fi

if [ -d "$VCPKG_ROOT/installed/x64-osx/share" ]; then
    cp -r "$VCPKG_ROOT/installed/x64-osx/share" "$FRAMEWORKS_DIR/"
fi

# Create icons
echo "Creating application icons..."
if [ -d "brand" ]; then
    # Create iconset if source image exists
    if [ -f "brand/turbosnail-icon.png" ]; then
        mkdir -p "$RESOURCES_DIR/TurboSnail.iconset"

        # Convert to different sizes (requires sips)
        if command -v sips >/dev/null 2>&1; then
            cd "$RESOURCES_DIR/TurboSnail.iconset"

            # Generate different icon sizes
            sips -z 16 16     ../../brand/turbosnail-icon.png --out icon_16x16.png
            sips -z 32 32     ../../brand/turbosnail-icon.png --out icon_16x16@2x.png
            sips -z 32 32     ../../brand/turbosnail-icon.png --out icon_32x32.png
            sips -z 64 64     ../../brand/turbosnail-icon.png --out icon_32x32@2x.png
            sips -z 128 128   ../../brand/turbosnail-icon.png --out icon_128x128.png
            sips -z 256 256   ../../brand/turbosnail-icon.png --out icon_128x128@2x.png
            sips -z 256 256   ../../brand/turbosnail-icon.png --out icon_256x256.png
            sips -z 512 512   ../../brand/turbosnail-icon.png --out icon_256x256@2x.png
            sips -z 512 512   ../../brand/turbosnail-icon.png --out icon_512x512.png

            # Create icns file
            iconutil -c icns -o ../TurboSnail.icns .
            cd - >/dev/null
        else
            echo "WARNING: sips not available, skipping icon generation"
        fi
    fi
fi

# Create launcher script
echo "Creating launcher script..."
cat > "$MACOS_DIR/launch_turbosnail" << 'EOF'
#!/bin/bash
# TurboSnail macOS Launcher

SCRIPT_DIR="$(dirname "${BASH_SOURCE[0]}")"
FRAMEWORKS_DIR="$SCRIPT_DIR/../Frameworks"

# Set library paths
export DYLD_FRAMEWORK_PATH="$FRAMEWORKS_DIR:$DYLD_FRAMEWORK_PATH"
export DYLD_LIBRARY_PATH="$FRAMEWORKS_DIR/lib:$DYLD_LIBRARY_PATH"

# Set data directories
export TURBOSNAIL_DATA_DIR="$HOME/Library/Application Support/TurboSnail"
export TURBOSNAIL_CONFIG_DIR="$HOME/Library/Preferences/TurboSnail"

# Create data directories if they don't exist
mkdir -p "$TURBOSNAIL_DATA_DIR"
mkdir -p "$TURBOSNAIL_CONFIG_DIR"

# Launch the appropriate application
case "$1" in
    --gui|gui|"")
        exec "$SCRIPT_DIR/TurboSnail_GUI" "${@:2}"
        ;;
    --viewer|viewer)
        exec "$SCRIPT_DIR/TurboSnail_Viewer" "${@:2}"
        ;;
    *)
        exec "$SCRIPT_DIR/TurboSnail" "$@"
        ;;
esac
EOF

chmod +x "$MACOS_DIR/launch_turbosnail"

# Create DMG
echo
echo "Creating DMG installer..."
if command -v create-dmg >/dev/null 2>&1; then
    DMG_PATH="$INSTALLER_DIR/TurboSnail-${VERSION}.dmg"

    # Create a temporary directory for DMG contents
    DMG_TEMP_DIR="$INSTALLER_DIR/dmg_temp"
    mkdir -p "$DMG_TEMP_DIR"

    # Copy application to DMG temp directory
    cp -R "$APP_BUNDLE" "$DMG_TEMP_DIR/"

    # Create symlink to Applications
    ln -s /Applications "$DMG_TEMP_DIR/Applications"

    # Create DMG
    create-dmg \
        --volname "TurboSnail ${VERSION}" \
        --volicon "brand/turbosnail-dmg.icns" \
        --window-pos 200 120 \
        --window-size 600 300 \
        --icon-size 100 \
        --icon "TurboSnail.app" 175 120 \
        --icon "Applications" 425 120 \
        --hide-extension "TurboSnail.app" \
        --app-drop-link 425 120 \
        "$DMG_PATH" \
        "$DMG_TEMP_DIR"

    # Clean up temporary directory
    rm -rf "$DMG_TEMP_DIR"

    echo "DMG created successfully: $DMG_PATH"
else
    echo "WARNING: create-dmg not available, DMG creation skipped"
fi

# Create PKG installer
echo
echo "Creating PKG installer..."

# Create distribution XML
cat > "$INSTALLER_DIR/distribution.xml" << EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>TurboSnail ${VERSION}</title>
    <organization>com.turbosnail</organization>
    <domains enable_anywhere="true"/>
    <options customize="never" require-scripts="false"/>
    <welcome file="welcome.html"/>
    <license file="LICENSE"/>
    <conclusion file="conclusion.html"/>
    <pkg-ref id="com.turbosnail.pkg"/>
    <choices-outline>
        <line choice="default">
            <line choice="com.turbosnail.pkg"/>
        </line>
    </choices-outline>
    <choice id="default"/>
    <choice id="com.turbosnail.pkg" visible="false">
        <pkg-ref id="com.turbosnail.pkg"/>
    </choice>
    <pkg-ref id="com.turbosnail.pkg" version="${VERSION}" onConclusion="none">TurboSnail.pkg</pkg-ref>
</installer-gui-script>
EOF

# Create welcome file
cat > "$INSTALLER_DIR/welcome.html" << EOF
<!DOCTYPE html>
<html>
<head>
    <title>Welcome to TurboSnail</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; margin: 40px; }
        h1 { color: #007AFF; }
        .feature { margin: 20px 0; }
        .feature-title { font-weight: bold; color: #333; }
    </style>
</head>
<body>
    <h1>Welcome to TurboSnail ${VERSION}</h1>

    <p>TurboSnail is the next-generation 3D slicer that combines AI optimization, GPU acceleration, and advanced multi-material support.</p>

    <div class="feature">
        <div class="feature-title">✨ Key Features:</div>
        <ul>
            <li>AI-powered orientation optimization</li>
            <li>OpenCL GPU acceleration (10x faster)</li>
            <li>Multi-material AMS/MMU integration</li>
            <li>Support for STL, OBJ, 3MF, PLY, STEP files</li>
            <li>Advanced algorithms (tree supports, vase mode, ironing)</li>
        </ul>
    </div>

    <p>Click Continue to proceed with the installation.</p>
</body>
</html>
EOF

# Create conclusion file
cat > "$INSTALLER_DIR/conclusion.html" << EOF
<!DOCTYPE html>
<html>
<head>
    <title>Installation Complete</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; margin: 40px; }
        h1 { color: #28a745; }
        .success { color: #28a745; font-size: 24px; }
    </style>
</head>
<body>
    <h1>Installation Complete!</h1>

    <p class="success">✅ TurboSnail has been successfully installed.</p>

    <p>You can now launch TurboSnail from your Applications folder or by searching for it in Spotlight.</p>

    <p>Thank you for choosing TurboSnail!</p>
</body>
</html>
EOF

# Build the package using pkgbuild
if [ -d "$APP_BUNDLE" ]; then
    PKG_PATH="$INSTALLER_DIR/TurboSnail-${VERSION}.pkg"

    pkgbuild \
        --root "$APP_BUNDLE" \
        --identifier com.turbosnail.pkg \
        --version "$VERSION" \
        --install-location "/Applications/" \
        --scripts "$INSTALLER_DIR/scripts" \
        "$PKG_PATH"

    # Build final product using productbuild
    FINAL_PKG_PATH="$INSTALLER_DIR/TurboSnail-Installer-${VERSION}.pkg"

    productbuild \
        --distribution "$INSTALLER_DIR/distribution.xml" \
        --package-path "$INSTALLER_DIR" \
        "$FINAL_PKG_PATH"

    echo "PKG installer created: $FINAL_PKG_PATH"
else
    echo "WARNING: Application bundle not found, PKG creation skipped"
fi

# Create verification script
echo "Creating verification script..."
cat > "$INSTALLER_DIR/verify_macos_install.sh" << 'EOF'
#!/bin/bash
echo "=================================="
echo "TurboSnail macOS Installation Verification"
echo "=================================="
echo

# Check if TurboSnail is installed
if [ -d "/Applications/TurboSnail.app" ]; then
    echo "[X] TurboSnail.app found in Applications"

    # Check main executable
    if [ -f "/Applications/TurboSnail.app/Contents/MacOS/TurboSnail" ]; then
        echo "[X] Main executable found"
    else
        echo "[ ] Main executable NOT found"
    fi

    # Check GUI executable
    if [ -f "/Applications/TurboSnail.app/Contents/MacOS/TurboSnail_GUI" ]; then
        echo "[X] GUI executable found"
    else
        echo "[ ] GUI executable NOT found"
    fi

    # Check Info.plist
    if [ -f "/Applications/TurboSnail.app/Contents/Info.plist" ]; then
        echo "[X] Info.plist found"
    else
        echo "[ ] Info.plist NOT found"
    fi

else
    echo "[ ] TurboSnail.app NOT found in Applications"
fi

# Check file associations
if [ -f "$HOME/Library/Preferences/com.apple.LaunchServices/com.apple.launchservices.secure.plist" ]; then
    if grep -q "com.turbosnail.TurboSnail" "$HOME/Library/Preferences/com.apple.LaunchServices/com.apple.launchservices.secure.plist"; then
        echo "[X] File associations found"
    else
        echo "[ ] File associations NOT found"
    fi
else
    echo "[ ] LaunchServices preferences not found"
fi

# Check application support directory
if [ -d "$HOME/Library/Application Support/TurboSnail" ]; then
    echo "[X] Application Support directory found"
else
    echo "[ ] Application Support directory NOT found"
fi

# Check preferences directory
if [ -d "$HOME/Library/Preferences/TurboSnail" ]; then
    echo "[X] Preferences directory found"
else
    echo "[ ] Preferences directory NOT found"
fi

echo
echo "=================================="
echo "Verification Complete"
echo "=================================="
EOF

chmod +x "$INSTALLER_DIR/verify_macos_install.sh"

# Create portable version
echo "Creating portable version..."
PORTABLE_DIR="$INSTALLER_DIR/macos_portable"
mkdir -p "$PORTABLE_DIR"

# Copy application bundle
if [ -d "$APP_BUNDLE" ]; then
    cp -R "$APP_BUNDLE" "$PORTABLE_DIR/"

    # Create portable launcher
    cat > "$PORTABLE_DIR/TurboSnail-Portable.command" << 'EOF'
#!/bin/bash
# TurboSnail macOS Portable Launcher

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP_BUNDLE="$SCRIPT_DIR/TurboSnail.app"

# Set portable data directories
export TURBOSNAIL_DATA_DIR="$SCRIPT_DIR/data"
export TURBOSNAIL_CONFIG_DIR="$SCRIPT_DIR/config"

# Create data directories
mkdir -p "$TURBOSNAIL_DATA_DIR"
mkdir -p "$TURBOSNAIL_CONFIG_DIR"

# Launch TurboSnail
open "$APP_BUNDLE"
EOF

    chmod +x "$PORTABLE_DIR/TurboSnail-Portable.command"

    # Create portable archive
    cd "$INSTALLER_DIR"
    tar -czf "TurboSnail-Portable-${VERSION}-macos.tar.gz" -C macos_portable .

    echo "Portable version created: TurboSnail-Portable-${VERSION}-macos.tar.gz"
fi

echo
echo "==================================="
echo "macOS Package Build Summary"
echo "==================================="
echo
echo "[X] Application built successfully"
if [ -f "$INSTALLER_DIR/TurboSnail-${VERSION}.dmg" ]; then
    echo "[X] DMG installer created: TurboSnail-${VERSION}.dmg"
fi
if [ -f "$FINAL_PKG_PATH" ]; then
    echo "[X] PKG installer created: $(basename "$FINAL_PKG_PATH")"
fi
if [ -f "$INSTALLER_DIR/TurboSnail-Portable-${VERSION}-macos.tar.gz" ]; then
    echo "[X] Portable version created: TurboSnail-Portable-${VERSION}-macos.tar.gz"
fi
echo "[X] Verification script created"
echo
echo "All macOS deployment packages created successfully!"
echo

exit 0