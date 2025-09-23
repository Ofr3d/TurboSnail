# TurboSnail User Manual

---

## 📚 **DOCUMENTATION NAVIGATION**

### 🚀 **Quick Navigation**
- **[← Back to Documentation Index](README.md)** - Return to main documentation
- **[API Documentation](../API_DOCUMENTATION.md)** - For developers
- **[Algorithm Documentation](../ALGORITHM_DOCUMENTATION.md)** - Technical details
- **[Code Examples](../CODE_EXAMPLES.md)** - Implementation examples

### 📑 **Related Sections**
- **[Getting Help](#getting-help)** - Troubleshooting and support
- **[For Developers](#for-developers)** - Development resources
- **[Community](#community)** - Forums and discussions

---

## Table of Contents
1. [Getting Started](#getting-started)
2. [Interface Overview](#interface-overview)
3. [Loading Models](#loading-models)
4. [Print Settings](#print-settings)
5. [AI Optimization](#ai-optimization)
6. [Printer Integration](#printer-integration)
7. [Slicing and Output](#slicing-and-output)
8. [Advanced Features](#advanced-features)
9. [Troubleshooting and Maintenance](#troubleshooting-and-maintenance)
10. [Workflow Tutorials](#workflow-tutorials)
11. [Tips and Best Practices](#tips-and-best-practices)
12. [Appendix](#appendix)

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

## Troubleshooting and Maintenance

### Common Issues and Solutions

#### Loading Problems
**Issue**: Model fails to load or appears corrupted
- **Solution**: Check file integrity, try repairing mesh in CAD software
- **Prevention**: Use 3MF format for best results, validate meshes before export

#### Slicing Errors
**Issue**: Slicing fails with geometry errors
- **Solution**: Enable mesh repair, check for non-manifold edges
- **Prevention**: Use watertight models, avoid floating geometry

#### Print Quality Issues
**Issue**: Poor surface finish or layer separation
- **Solution**: Adjust temperature settings, increase layer adhesion
- **Prevention**: Calibrate printer, use fresh filament

### Performance Optimization

#### System Performance
- **Memory Usage**: Monitor RAM usage, close unnecessary applications
- **GPU Acceleration**: Enable for complex models, ensure drivers are current
- **Disk Space**: Maintain adequate free space for temporary files

#### Slicing Performance
- **Mesh Simplification**: Reduce triangle count for faster processing
- **Preview Settings**: Disable preview for faster slicing
- **Background Processing**: Continue working while slicing

### Maintenance Procedures

#### Regular Updates
- **Automatic Updates**: TurboSnail checks for updates automatically
- **Manual Updates**: Check for updates in Help menu
- **Version Compatibility**: Ensure printer profiles are compatible

#### Data Management
- **Profile Backup**: Export custom settings regularly
- **Project Organization**: Use consistent folder structure
- **Cache Management**: Clear temporary files periodically

#### System Health
- **Driver Updates**: Keep graphics drivers current
- **Disk Cleanup**: Remove unnecessary files
- **System Monitoring**: Watch for performance degradation

## Workflow Tutorials

### Tutorial 1: First Print with TurboSnail

#### Step 1: Model Selection and Loading
1. **Choose a Simple Model**: Start with a basic object like a calibration cube
2. **Load the Model**: Click "Load Model" and select your STL/OBJ/3MF file
3. **Verify Model**: Check dimensions and orientation in the viewer

#### Step 2: Basic Configuration
1. **Select Printer**: Choose your printer from the list
2. **Choose Material**: Select appropriate filament type
3. **Apply Preset**: Use "Standard" quality preset for first print

#### Step 3: Slicing and Preview
1. **Click Slice**: Start the slicing process
2. **Monitor Progress**: Watch the progress bar and statistics
3. **Review Toolpath**: Examine the generated toolpath in preview

#### Step 4: Export and Print
1. **Save G-code**: Export to file or send directly to printer
2. **Prepare Printer**: Ensure printer is ready and calibrated
3. **Start Print**: Monitor first few layers for quality

### Tutorial 2: Advanced Model Preparation

#### Complex Model Handling
1. **Mesh Analysis**: Check for non-manifold edges and holes
2. **Support Strategy**: Plan support structures for overhangs
3. **Orientation Optimization**: Use AI to find optimal orientation

#### Multi-Part Assembly
1. **Load Multiple Parts**: Add all components to the build plate
2. **Arrange Components**: Optimize placement for efficiency
3. **Unified Settings**: Apply consistent settings across all parts

### Tutorial 3: Quality Optimization

#### Fine-Tuning Parameters
1. **Layer Height Adjustment**: Balance detail and print time
2. **Speed Optimization**: Adjust speeds for different features
3. **Temperature Calibration**: Find optimal temperatures for your filament

#### Advanced Support Strategies
1. **Custom Support Settings**: Configure support density and patterns
2. **Support Interface**: Optimize support removal surfaces
3. **Tree Supports**: Use for complex overhangs and minimal material usage

### Tutorial 4: Batch Processing

#### Multiple Model Workflow
1. **Load Model Queue**: Add multiple models to processing queue
2. **Configure Each Model**: Set individual parameters
3. **Batch Slice**: Process all models simultaneously
4. **Output Management**: Organize results by project or date

## Appendix

### Technical Specifications

#### File Format Support
| Format | Description | Features | Recommended |
|--------|-------------|----------|-------------|
| STL | Standard Tessellation Language | Basic geometry | ✓ Most compatible |
| OBJ | Wavefront OBJ | Materials, textures | ✓ Multi-material |
| 3MF | 3D Manufacturing Format | Complete project | ✓ Best choice |
| PLY | Polygon File Format | Color information | ✓ Visual models |
| STEP | CAD Exchange Format | Precise geometry | ✓ Engineering |

#### Supported Printers
| Brand | Models | Integration Level | Features |
|-------|--------|------------------|----------|
| Bambu Lab | P1S, X1C, A1 | Native | Full integration |
| Prusa | i3 MK4, MINI | Generic | Basic support |
| Creality | Ender 3, CR-10 | Generic | Basic support |
| Ultimaker | S5, 3 | Generic | Basic support |

#### Performance Benchmarks
| Model Type | Triangles | Load Time | Slice Time | Memory Usage |
|------------|-----------|------------|------------|--------------|
| Calibration Cube | 12 | 0.01s | 0.5s | 50MB |
| 3D Benchy | 2,280 | 0.03s | 2.1s | 75MB |
| Mechanical Part | 45,000 | 0.12s | 8.5s | 120MB |
| Complex Sculpture | 228,000 | 0.17s | 11.2s | 250MB |

### Keyboard Shortcuts Reference

#### Navigation Controls
| Shortcut | Action | Context |
|----------|--------|---------|
| `F` | Focus on model | 3D Viewer |
| `Mouse Wheel` | Zoom in/out | 3D Viewer |
| `Left Click + Drag` | Rotate view | 3D Viewer |
| `Right Click + Drag` | Pan view | 3D Viewer |
| `Shift + Click` | Select multiple | 3D Viewer |

#### File Operations
| Shortcut | Action | Context |
|----------|--------|---------|
| `Ctrl + O` | Open model | Main Window |
| `Ctrl + S` | Save project | Main Window |
| `Ctrl + Shift + S` | Save as | Main Window |
| `Ctrl + N` | New project | Main Window |

#### Edit Operations
| Shortcut | Action | Context |
|----------|--------|---------|
| `Ctrl + Z` | Undo | Main Window |
| `Ctrl + Y` | Redo | Main Window |
| `Ctrl + X` | Cut | Settings Panels |
| `Ctrl + C` | Copy | Settings Panels |
| `Ctrl + V` | Paste | Settings Panels |

#### View Controls
| Shortcut | Action | Context |
|----------|--------|---------|
| `Ctrl + 1` | Solid view | 3D Viewer |
| `Ctrl + 2` | Wireframe view | 3D Viewer |
| `Ctrl + 3` | X-ray view | 3D Viewer |
| `Ctrl + 4` | Layers view | 3D Viewer |

### G-code Reference

#### Movement Commands
| Command | Description | Parameters |
|----------|-------------|------------|
| `G0` | Rapid move | X, Y, Z, F |
| `G1` | Linear move | X, Y, Z, E, F |
| `G28` | Home axes | (optional) X, Y, Z |
| `G90` | Absolute positioning | - |
| `G91` | Relative positioning | - |

#### Temperature Commands
| Command | Description | Parameters |
|----------|-------------|------------|
| `M104` | Set nozzle temp | S (temperature) |
| `M140` | Set bed temp | S (temperature) |
| `M109` | Wait for nozzle temp | S (temperature) |
| `M190` | Wait for bed temp | S (temperature) |

#### Extruder Commands
| Command | Description | Parameters |
|----------|-------------|------------|
| `G92` | Set extruder position | E (position) |
| `M82` | Absolute extrusion | - |
| `M83` | Relative extrusion | - |
| `M207` | Set retraction | S, Z, F |

### Quality Preset Matrix

#### Layer Height vs. Quality
| Layer Height | Quality Level | Best Use Case | Print Time | Detail Level |
|--------------|---------------|---------------|------------|--------------|
| 0.05mm | Ultra Fine | Miniatures, detailed parts | Very Slow | Excellent |
| 0.1mm | Fine | Functional parts, models | Slow | Very Good |
| 0.2mm | Standard | Everyday prints | Medium | Good |
| 0.3mm | Draft | Prototypes, quick prints | Fast | Fair |
| 0.4mm | Super Draft | Large parts, rough prototypes | Very Fast | Poor |

#### Infill Density Matrix
| Density | Strength | Material Usage | Print Time | Best For |
|---------|----------|----------------|------------|-----------|
| 5-10% | Very Low | Minimal | Fast | Decorative items |
| 15-25% | Low | Low | Medium | Light functional parts |
| 30-50% | Medium | Medium | Medium | Standard functional parts |
| 60-80% | High | High | Slow | Structural components |
| 90-100% | Very High | Very High | Very Slow | High-stress applications |

### Error Codes and Solutions

#### File Loading Errors
| Error Code | Description | Solution |
|------------|-------------|----------|
| E001 | Invalid file format | Use supported formats (STL, OBJ, 3MF) |
| E002 | Corrupted mesh | Repair mesh in CAD software |
| E003 | Non-manifold geometry | Fix mesh holes and edges |
| E004 | File too large | Simplify model or use GPU acceleration |

#### Slicing Errors
| Error Code | Description | Solution |
|------------|-------------|----------|
| E101 | Geometry too small | Scale model or use smaller nozzle |
| E102 | Invalid layer height | Use appropriate layer height for nozzle |
| E103 | Support generation failed | Adjust support settings or orientation |
| E104 | G-code generation failed | Check model integrity and settings |

#### Printer Communication Errors
| Error Code | Description | Solution |
|------------|-------------|----------|
| E201 | Connection timeout | Check network connection and printer status |
| E202 | Authentication failed | Verify access code and permissions |
| E203 | Printer not ready | Wait for printer to complete current operation |
| E204 | File transfer failed | Check file size and printer storage |

---

*TurboSnail User Manual v2.0 - For technical support, visit our website or contact the development team.*

**Documentation Version**: 2.0.0
**Last Updated**: September 2025
**Software Version**: 1.0.0