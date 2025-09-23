# TurboSnail Deployment Guide

This guide provides comprehensive instructions for creating and deploying TurboSnail packages.

## Overview

The TurboSnail deployment system creates professional-grade Windows installers and portable packages with the following features:

- **Professional Windows Installer**: NSIS-based installer with proper dependency checking
- **Portable Version**: Self-contained package that requires no installation
- **Automated Build System**: Complete CI/CD pipeline from source to distribution
- **Update System**: Built-in update checking and installation
- **Version Management**: Automated version bumping and build numbering
- **Testing Framework**: Comprehensive deployment testing and validation

## Prerequisites

### System Requirements
- **Operating System**: Windows 10 or later (64-bit)
- **Memory**: 8GB RAM minimum (16GB recommended)
- **Disk Space**: 10GB for build process
- **Internet**: Required for downloading dependencies

### Required Software
- **Visual Studio 2022**: C++ development tools
- **CMake**: 3.27 or later
- **Python**: 3.8 or later
- **NSIS**: 3.0 or later (for installer creation)
- **Git**: For version control

### Development Dependencies
- **vcpkg**: Package manager (included)
- **Boost Libraries**: Geometry algorithms
- **Dear ImGui**: GUI framework
- **Clipper2**: 2D polygon operations
- **Assimp**: 3D model loading
- **CURL**: HTTP client for updates

## Quick Start

### 1. Automated Deployment
```bash
# Run complete deployment with default settings
python scripts/deploy_complete.py

# Create beta release with verbose output
python scripts/deploy_complete.py --beta --verbose

# Skip tests and create only portable version
python scripts/deploy_complete.py --no-tests --no-installer
```

### 2. Manual Build
```bash
# Build distribution version
cmake -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release -P CMakeLists_dist.txt

# Run tests
ctest --config Release --output-on-failure

# Create packages
python scripts/create_portable.bat
```

## Deployment Components

### 1. Build System

#### Distribution CMake Configuration (`CMakeLists_dist.txt`)
- Optimized for release builds with maximum performance
- Static linking for dependency-free distribution
- Version resource integration
- Professional installer integration

#### Version Management (`scripts/version_manager.py`)
- Automated version bumping (major, minor, patch, build)
- Version header generation
- Build numbering system
- Version information integration

### 2. Package Types

#### Windows Installer (NSIS)
- Professional installer with GUI
- Dependency checking (.NET, VC++ Redistributable)
- System requirement validation
- File associations for supported formats
- Start menu and desktop shortcuts
- Complete uninstall functionality

#### Portable Version
- Self-contained ZIP package
- No installation required
- Launcher script with proper environment setup
- Configuration isolation
- No system modifications

### 3. Update System

#### Update Manager (`engine/update/`)
- Automatic version checking
- Secure download with progress tracking
- Checksum verification
- Silent installation options
- Beta channel support

#### Update Configuration
- Configurable update channels (stable, beta)
- Automatic update checking
- User control over update behavior
- Statistics tracking

### 4. Testing Framework

#### Deployment Tests (`scripts/test_deployment.py`)
- Package structure validation
- Checksum verification
- Executable launch testing
- Dependency checking
- Portable version validation
- Documentation completeness

#### Quality Assurance
- Automated testing pipeline
- Release validation
- Regression testing
- Performance benchmarking

## Directory Structure

```
TurboSnail/
├── dist/                           # Distribution output
│   ├── bin/                        # Executables and DLLs
│   ├── config/                     # Configuration files
│   ├── docs/                       # Documentation
│   ├── examples/                   # Sample files
│   ├── TurboSnail_*.exe           # Windows installer
│   ├── TurboSnail_Portable_*.zip  # Portable package
│   └── *.sha256                   # Checksum files
├── cmake/                         # CMake configuration
│   ├── version.h.in               # Version header template
│   ├── version.rc                 # Version resource
│   └── app.manifest.in            # Application manifest
├── installer/                     # NSIS installer
│   └── TurboSnail_Installer_Pro.nsi
├── scripts/                       # Deployment scripts
│   ├── deploy_complete.py         # Main deployment script
│   ├── build_deployment.bat       # Windows batch script
│   ├── create_portable.bat        # Portable package creator
│   ├── version_manager.py         # Version management
│   └── test_deployment.py         # Testing framework
└── engine/update/                 # Update system
    ├── update_manager.hpp
    └── update_manager.cpp
```

## Configuration

### Build Configuration
```python
# Example configuration for deployment
config = DeploymentConfig(
    version_bump="minor",          # Bump minor version
    build_type="release",          # Release build
    create_installer=True,         # Create NSIS installer
    create_portable=True,          # Create portable version
    run_tests=True,                # Run comprehensive tests
    skip_validation=False,         # Perform validation checks
    sign_package=False,           # Sign packages (if certificate available)
    upload_to_cdn=False,          # Upload to CDN (requires setup)
    github_release=False,         # Create GitHub release (requires auth)
    beta_release=False            # Create beta release
)
```

### Update Configuration
```python
# Update manager configuration
update_config = UpdateConfig(
    update_server="https://api.turbosnail.com",
    update_channel="stable",
    auto_check=True,
    auto_download=False,
    auto_install=False,
    check_interval=std::chrono::hours(24),
    beta_key=""
)
```

## Build Process

### 1. Environment Setup
- Clean previous build artifacts
- Create necessary directories
- Set environment variables
- Validate dependencies

### 2. Version Management
- Bump version based on configuration
- Generate version headers
- Update build information
- Create version metadata

### 3. Build Compilation
- Configure CMake for distribution
- Compile with release optimizations
- Link statically with dependencies
- Generate version resources

### 4. Testing Phase
- Run unit tests
- Execute integration tests
- Perform deployment validation
- Generate test reports

### 5. Package Creation
- Copy build artifacts
- Create installer package
- Build portable version
- Generate documentation

### 6. Quality Assurance
- Verify package integrity
- Test installation process
- Validate update functionality
- Perform security checks

### 7. Distribution
- Generate checksums
- Create release notes
- Build deployment summary
- Prepare for distribution

## Testing

### Running Tests
```bash
# Run deployment tests
python scripts/test_deployment.py dist/

# Run with verbose output and save report
python scripts/test_deployment.py dist/ --verbose --report test_report.txt

# Test specific package
python scripts/test_deployment.py dist/ --test installer
```

### Test Categories
1. **Package Structure**: Verifies all required files are present
2. **Checksum Validation**: Ensures file integrity
3. **Executable Testing**: Validates application launch
4. **Dependency Checking**: Confirms all dependencies are available
5. **Installer Testing**: Validates NSIS installer functionality
6. **Portable Testing**: Confirms portable version works correctly
7. **Documentation**: Verifies documentation completeness
8. **Configuration**: Validates configuration file integrity

## Distribution

### Package Files
- **TurboSnail_[version]_Setup.exe**: Windows installer
- **TurboSnail_Portable_[version].zip**: Portable version
- **[package].sha256**: Checksum files for verification
- **RELEASE_NOTES.txt**: Release information
- **deployment_summary.json**: Build metadata

### Distribution Channels
1. **Official Website**: Primary distribution point
2. **GitHub Releases**: Version management and downloads
3. **CDN**: Fast download mirrors
4. **Beta Channel**: Pre-release testing versions

## Troubleshooting

### Common Issues

#### Build Failures
- **Missing Dependencies**: Ensure all required software is installed
- **Compiler Errors**: Check Visual Studio installation and environment
- **Link Errors**: Verify static linking configuration
- **Resource Errors**: Check version resource configuration

#### Package Issues
- **Installer Fails**: Validate NSIS installation and script syntax
- **Portable Problems**: Check extraction and launcher scripts
- **Checksum Mismatches**: Verify file integrity and generation process
- **Missing Files**: Review package structure configuration

#### Update System Issues
- **Connection Problems**: Check network connectivity and firewall
- **Server Errors**: Verify update server configuration
- **Download Failures**: Check disk space and permissions
- **Installation Issues**: Validate installer compatibility

### Debug Commands
```bash
# Check build environment
python scripts/deploy_complete.py --verbose --skip-validation

# Test specific components
python scripts/test_deployment.py dist/ --test executable

# Verify package integrity
python scripts/deploy_complete.py --no-installer --no-portable
```

## Security Considerations

### Package Security
- **Code Signing**: Recommended for production releases
- **Checksum Verification**: SHA256 for all distributed files
- **Secure Downloads**: HTTPS for all update operations
- **Dependency Validation**: All third-party libraries verified

### Installation Security
- **Administrator Rights**: Required for system installation
- **User Permissions**: Proper access control for all files
- **Registry Handling**: Clean installation and uninstallation
- **File Associations**: User-controlled associations

### Update Security
- **Signature Verification**: Package integrity checking
- **Secure Channels**: Encrypted communication
- **Fallback Handling**: Graceful failure modes
- **User Control**: Opt-in update behavior

## Contributing

### Development Setup
1. Clone the repository
2. Install all required dependencies
3. Configure build environment
4. Test deployment pipeline
5. Submit changes with proper testing

### Release Process
1. Update version information
2. Run comprehensive tests
3. Create release packages
4. Verify all components
5. Deploy to distribution channels

### Bug Reports
1. Use GitHub issues for bug reports
2. Include reproduction steps
3. Provide system information
4. Attach relevant logs and files

## Support

### Documentation
- **User Guide**: Available in docs/ directory
- **API Reference**: Generated from source code
- **Examples**: Sample configurations and usage

### Community
- **GitHub Issues**: Bug reports and feature requests
- **Discord Server**: Community support and discussion
- **Forums**: General help and troubleshooting

### Professional Support
- **Email**: support@turbosnail.com
- **Enterprise**: Dedicated support for commercial users
- **Consulting**: Custom deployment solutions

---

This deployment system provides a complete, professional-grade solution for distributing TurboSnail. The automated pipeline ensures consistency and quality across all releases while providing flexibility for different deployment scenarios.