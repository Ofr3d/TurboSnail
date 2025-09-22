# TurboSnail User Manual

## Table of Contents
1. [Getting Started](#getting-started)
2. [Interface Overview](#interface-overview)
3. [Loading Models](#loading-models)
4. [Print Settings](#print-settings)
5. [AI Optimization](#ai-optimization)
6. [Printer Integration](#printer-integration)
7. [Slicing and Output](#slicing-and-output)
8. [Advanced Features](#advanced-features)
9. [Tips and Best Practices](#tips-and-best-practices)

## Getting Started

### System Requirements
- **Operating System**: Windows 10/11 (64-bit)
- **Memory**: 4GB RAM minimum, 8GB recommended
- **Graphics**: DirectX 11 compatible GPU
- **Storage**: 500MB free space
- **Network**: Internet connection for printer integration and updates

### First Launch
1. Launch TurboSnail by running `turbo-snail-modern-gui.exe`
2. The application will open with the modern OrcaSlicer-inspired interface
3. No initial setup required - TurboSnail is ready to use immediately

## Interface Overview

### Main Window Layout
The TurboSnail interface consists of four main areas:

#### 1. 3D Viewer (Center)
- **Isometric 3D View**: Real depth perception for accurate model visualization
- **Interactive Controls**: Mouse wheel zoom, drag to rotate, right-click to pan
- **View Modes**: 
  - Solid (default): Full model rendering with material colors
  - Wireframe: Edge-only display for detailed geometry inspection
  - X-Ray: Transparent view for internal structure analysis

#### 2. Left Sidebar - Model Management
- **Load Model Button**: Import 3D models (STL, OBJ, 3MF, PLY, STEP)
- **File Browser**: Quick access to recent files and favorites
- **Model Properties**: Dimensions, triangle count, and file information
- **Material Selection**: Choose filament colors with live preview

#### 3. Right Sidebar - Print Settings
- **Quality Presets**: Pre-configured settings for different print scenarios
- **Material Profiles**: Optimized settings for specific filament types
- **Printer Profiles**: Settings tailored to your specific 3D printer
- **Manual Overrides**: Custom parameter adjustments for advanced users

#### 4. Bottom Panel - Status and Controls
- **Slice Button**: Generate G-code from your configured model
- **Progress Bar**: Real-time slicing progress with detailed status
- **Print Statistics**: Estimated time, material usage, and cost
- **Export Options**: Save G-code files or send directly to printer

### Navigation Controls
- **Mouse Wheel**: Zoom in/out
- **Left Click + Drag**: Rotate view around model
- **Right Click + Drag**: Pan view
- **F**: Focus on model (auto-fit to viewport)
- **Ctrl + Z**: Undo last action
- **Ctrl + Y**: Redo action

## Loading Models

### Supported File Formats
TurboSnail supports industry-standard 3D file formats:

- **STL**: Standard Tessellation Language (most common)
- **OBJ**: Wavefront OBJ with material support
- **3MF**: Microsoft 3D Manufacturing Format (recommended)
- **PLY**: Polygon File Format
- **STEP**: CAD exchange format for precise geometry

### Loading Process
1. Click the "Load Model" button in the left sidebar
2. Use the file browser to navigate to your 3D model
3. Select the file and click "Open"
4. The model will automatically load and center in the 3D viewer
5. Loading statistics will display in the status bar

### Model Information
Once loaded, TurboSnail displays:
- **Triangle Count**: Mesh complexity indicator
- **Dimensions**: X, Y, Z measurements in millimeters
- **Volume**: Material volume calculation
- **Surface Area**: Total printable surface
- **Load Time**: Performance metric

### File Management Tips
- **Recent Files**: Access recently opened models from the sidebar
- **Auto-scaling**: Models automatically fit the build plate
- **Multiple Formats**: Convert between formats by loading and re-exporting
- **Quality Check**: TurboSnail validates mesh integrity on load

## Print Settings

### Quality Presets
TurboSnail includes optimized presets for common scenarios:

#### Standard Presets
- **Draft (0.3mm)**: Fast printing for prototypes
- **Standard (0.2mm)**: Balanced quality and speed
- **Fine (0.1mm)**: High detail for miniatures
- **Ultra Fine (0.05mm)**: Maximum quality for precision parts

#### Material-Specific Presets
- **PLA Standard**: Optimized for PLA filament
- **PETG Enhanced**: Settings for PETG characteristics
- **ABS Professional**: High-temperature settings for ABS
- **TPU Flexible**: Specialized settings for flexible materials

### Advanced Configuration
For experienced users, TurboSnail provides manual parameter control:

#### Layer Settings
- **Layer Height**: 0.05mm to 0.4mm range
- **First Layer Height**: Critical adhesion layer thickness
- **Adaptive Layers**: Variable height based on geometry

#### Speed Settings
- **Print Speed**: Overall movement speed (20-300 mm/s)
- **Travel Speed**: Non-printing movement speed
- **First Layer Speed**: Slower speed for better adhesion
- **Perimeter Speed**: Outer wall printing speed

#### Material Settings
- **Nozzle Temperature**: Filament-specific heating
- **Bed Temperature**: Build plate heating
- **Cooling Settings**: Part cooling fan control
- **Retraction**: Filament pull-back to prevent stringing

## AI Optimization

### Automatic Orientation
TurboSnail's AI system analyzes your model to find the optimal printing orientation:

1. **Access**: Click "AI Optimize" in the toolbar
2. **Analysis**: AI evaluates support needs, surface quality, and print time
3. **Options**: Choose from Speed, Quality, Support, or Balanced optimization
4. **Preview**: See the recommended orientation before applying
5. **Apply**: Accept the AI recommendation or make manual adjustments

### Optimization Modes
- **Speed Optimized**: Minimizes print time
- **Quality Optimized**: Maximizes surface finish quality
- **Support Optimized**: Reduces support material requirements
- **Balanced**: Compromise between all factors

### Manual Override
You can manually rotate models using the rotation controls:
- **X, Y, Z Rotation**: Precise degree input
- **Reset**: Return to original orientation
- **Preview**: See support generation in real-time

## Printer Integration

### Bambu Lab Integration
TurboSnail includes native support for Bambu Lab printers:

#### Setup Process
1. **Connect to Network**: Ensure printer and computer are on same network
2. **Enable LAN Mode**: Activate LAN printing on your Bambu printer
3. **Discovery**: TurboSnail automatically finds compatible printers
4. **Pairing**: Enter access code displayed on printer screen
5. **Save Configuration**: Store printer settings for future use

#### Features
- **Real-time Status**: Monitor print progress remotely
- **File Upload**: Send G-code directly to printer
- **Queue Management**: Schedule multiple prints
- **Error Monitoring**: Receive alerts for print issues
- **Camera Feed**: Live view of print progress (if supported)

### Generic Printer Support
For other printer brands:
1. **Select Generic Profile**: Choose closest matching profile
2. **Customize Settings**: Adjust bed size, nozzle diameter, temperatures
3. **Save Profile**: Create custom profile for your printer
4. **SD Card Export**: Save G-code to SD card for manual transfer

## Slicing and Output

### Slicing Process
1. **Configure Settings**: Select quality preset and adjust parameters
2. **Click Slice**: Start the slicing engine
3. **Monitor Progress**: Watch real-time progress bar and statistics
4. **Review Results**: Examine generated toolpath and statistics

### Output Options
- **Save G-code**: Export to local file system
- **Direct Print**: Send to connected Bambu Lab printer
- **Cloud Upload**: Store in cloud for remote access
- **Print Preview**: Visualize toolpath before printing

### Performance Metrics
TurboSnail provides detailed slicing statistics:
- **Processing Time**: How long slicing took
- **Print Time Estimate**: Predicted printing duration
- **Material Usage**: Filament consumption in grams/meters
- **Layer Count**: Total number of layers
- **Support Volume**: Amount of support material needed

## Advanced Features

### GPU Acceleration
Enable GPU acceleration for faster processing:
1. **Requirements**: CUDA or OpenCL compatible graphics card
2. **Enable**: Check "GPU Acceleration" in preferences
3. **Performance**: 2-5x faster slicing for complex models
4. **Fallback**: Automatically uses CPU if GPU unavailable

### Batch Processing
Process multiple models simultaneously:
1. **Load Multiple Files**: Add several models to queue
2. **Configure Each**: Set individual settings per model
3. **Batch Slice**: Process all models with one command
4. **Output Management**: Organize results automatically

### Command Line Interface
Power users can access TurboSnail via command line:

```bash
# Basic slicing
turbo-snail.exe model.stl -o output.gcode

# With specific preset
turbo-snail.exe model.stl --preset "PLA Standard" -o output.gcode

# Enable GPU acceleration
turbo-snail.exe model.stl --gpu -o output.gcode

# Verbose output
turbo-snail.exe model.stl -v -o output.gcode
```

## Tips and Best Practices

### Model Preparation
- **Check Mesh**: Ensure models are manifold (watertight)
- **Scale Appropriately**: Verify dimensions match intended size
- **Orient Wisely**: Use AI optimization for best results
- **Remove Supports**: Clean up CAD models before slicing

### Quality Optimization
- **Layer Height**: Use 50-75% of nozzle diameter for best results
- **Print Speed**: Slower speeds generally improve quality
- **Temperature**: Follow manufacturer's filament specifications
- **Cooling**: Proper part cooling prevents defects

### Troubleshooting Common Issues
- **Poor Adhesion**: Lower first layer speed, increase bed temperature
- **Stringing**: Optimize retraction settings, lower temperature
- **Layer Shifting**: Reduce acceleration, check belt tension
- **Warping**: Use heated bed, enclosed chamber for ABS/PETG

### Performance Tips
- **GPU Acceleration**: Enable for complex models
- **Mesh Simplification**: Reduce triangle count for faster slicing
- **Preview Settings**: Disable preview for faster processing
- **Background Processing**: Continue working while slicing

### File Management
- **Organize Projects**: Create folders for different projects
- **Version Control**: Keep track of settings changes
- **Backup Profiles**: Export custom settings regularly
- **Cloud Sync**: Use cloud storage for settings backup

## Support and Resources

### Getting Help
- **Built-in Help**: Press F1 for context-sensitive help
- **Tooltips**: Hover over controls for explanations
- **Status Messages**: Check bottom panel for guidance
- **Error Dialogs**: Follow suggested solutions for issues

### Community Resources
- **User Forums**: Connect with other TurboSnail users
- **Tutorial Videos**: Step-by-step guides for new users
- **Knowledge Base**: Searchable documentation database
- **Bug Reports**: Submit issues for developer attention

### Updates and Maintenance
- **Auto-updates**: TurboSnail checks for updates automatically
- **Release Notes**: Review new features and improvements
- **Performance Monitoring**: Track slicing performance over time
- **Settings Backup**: Regularly export your custom configurations

---

*TurboSnail User Manual v1.0 - For technical support, visit our website or contact the development team.*