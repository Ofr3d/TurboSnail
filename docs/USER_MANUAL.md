# TurboSnail User Manual

## Table of Contents
1. [Introduction](#introduction)
2. [Getting Started](#getting-started)
3. [Interface Overview](#interface-overview)
4. [Basic Operations](#basic-operations)
5. [Advanced Features](#advanced-features)
6. [Multi-Material Printing](#multi-material-printing)
7. [Settings and Configuration](#settings-and-configuration)
8. [Troubleshooting](#troubleshooting)
9. [Tips and Best Practices](#tips-and-best-practices)

---

## Introduction

Welcome to **TurboSnail** - the next-generation production-grade 3D slicer designed for both hobbyists and professionals. TurboSnail combines cutting-edge AI optimization, GPU acceleration, and an intuitive interface to deliver exceptional print quality and performance.

### Key Features

- **AI-Powered Optimization**: Intelligent orientation and path planning
- **GPU Acceleration**: 10x faster slicing with OpenCL support
- **Multi-Material Support**: Advanced AMS/MMU integration
- **Professional Quality**: ±0.02mm dimensional accuracy
- **Cloud Connected**: Remote monitoring and mobile apps
- **Cross-Format Support**: STL, OBJ, 3MF, PLY, STEP files

### System Requirements

- **Operating System**: Windows 10/11 (64-bit)
- **Processor**: Multi-core CPU (4+ cores recommended)
- **Memory**: 8GB RAM minimum, 16GB recommended
- **Graphics**: OpenCL-compatible GPU (optional but recommended)
- **Storage**: 2GB free space
- **Internet**: Required for cloud features and updates

---

## Getting Started

### Installation

1. **Download TurboSnail** from the official website
2. **Run the installer** and follow the setup wizard
3. **Launch TurboSnail** from the Start menu or desktop shortcut

### First Launch

When you first launch TurboSnail, you'll see:

1. **Welcome Screen**: Quick tour of key features
2. **Setup Wizard**: Configure your printer and materials
3. **Dashboard**: Main interface with model viewer and settings

### Quick Start Guide

1. **Import a Model**: Drag and drop or click "Open Model"
2. **Select Printer**: Choose from supported printers or add custom
3. **Choose Material**: Select from material database
4. **Apply Preset**: Quick, Standard, Fine, or Custom settings
5. **Slice**: Click "Slice" to generate G-code
6. **Export**: Save G-code or send directly to printer

---

## Interface Overview

### Main Interface Components

![TurboSnail Interface](../images/interface_overview.png)

#### 1. Top Ribbon System
- **File Menu**: New, Open, Save, Export, Settings
- **Edit Menu**: Undo, Redo, Copy, Paste
- **View Menu**: Zoom, Rotate, Pan, Layout options
- **Tools Menu**: Slicer, Analyzer, Utilities
- **Help Menu**: Documentation, Support, About

#### 2. Left Sidebar
- **Model List**: All loaded models
- **Scene Settings**: Bed size, origin, adhesion
- **Support Settings**: Support generation options
- **Infill Settings**: Pattern, density, top/bottom layers

#### 3. Central Viewport
- **3D Model Viewer**: Interactive 3D preview
- **Layer Preview**: Slice-by-slice visualization
- **G-code Preview**: Toolpath visualization
- **Print Simulation**: Animated print preview

#### 4. Right Metrics Panel
- **Print Time**: Estimated duration
- **Material Usage**: Filament required
- **Model Weight**: Total weight
- **Layer Count**: Number of layers
- **Quality Score**: Predicted quality rating

#### 5. Bottom Status Bar
- **Progress**: Current operation status
- **Coordinates**: Mouse position in 3D space
- **Memory**: Current memory usage
- **GPU Status**: GPU acceleration status

---

## Basic Operations

### Loading Models

#### Supported File Formats
- **STL**: Standard triangulated format
- **OBJ**: Wavefront OBJ with materials
- **3MF**: Microsoft 3D Manufacturing Format
- **PLY**: Stanford Polygon Library
- **STEP**: CAD/Engineering format

#### Import Methods

1. **Drag and Drop**: Drag files directly into viewport
2. **File Menu**: File → Open Model
3. **Toolbar**: Click "Open Model" button
4. **Recent Files**: Access recently used models

#### Model Manipulation

- **Move**: Click and drag to reposition
- **Rotate**: Right-click and drag to rotate
- **Scale**: Scroll wheel or scale tool
- **Cut**: Plane cutting tool for complex models

### Slicing Basics

#### Quick Slicing

1. **Load Model**: Import your 3D model
2. **Auto-Place**: Click "Auto-Place on Bed"
3. **Select Preset**: Choose quality preset
4. **Slice**: Click "Slice" button

#### Understanding Slicing Results

- **Green Layers**: Successful slicing
- **Red Areas**: Potential issues
- **Yellow Warnings**: Minor concerns
- **Blue Supports**: Generated support structures

#### Export Options

- **G-code**: Save for direct printing
- **3MF**: Save project with settings
- **STL**: Export modified model
- **Send to Printer**: Direct printer communication

---

## Advanced Features

### AI Optimization

#### Smart Orientation

TurboSnail's AI analyzes your model and suggests optimal orientations:

1. **Load Model**: Import your model
2. **AI Analysis**: Click "AI Orientation" button
3. **Review Suggestions**: See optimization recommendations
4. **Apply**: Accept AI-suggested orientation

#### Benefits of AI Optimization
- **Reduced Print Time**: Optimal part orientation
- **Better Surface Quality**: Minimized visible layers
- **Less Support Material**: Strategic orientation
- **Improved Strength**: Optimized for mechanical loads

### GPU Acceleration

#### Enabling GPU Processing

1. **Settings**: Open Settings dialog
2. **Performance**: Select "GPU Acceleration" tab
3. **Enable GPU**: Check "Use GPU Acceleration"
4. **Apply**: Restart TurboSnail for changes

#### Performance Benefits
- **10x Faster Slicing**: Dramatic speed improvements
- **Complex Models**: Handle large meshes efficiently
- **Real-time Preview**: Instant preview updates
- **Background Processing**: Smooth UI during slicing

### Advanced Slicing Techniques

#### Adaptive Layer Heights

1. **Quality Settings**: Open quality presets
2. **Layer Height**: Enable "Adaptive Layers"
3. **Configure**: Set min/max layer heights
4. **Apply**: Slice with variable layer heights

#### Vase Mode

1. **Special Modes**: Select "Vase Mode"
2. **Configure**: Set wall thickness and base layers
3. **Preview**: See spiral vase effect
4. **Slice**: Generate single-wall spiral toolpaths

#### Ironing Surface Finish

1. **Surface Settings**: Open surface options
2. **Ironing**: Enable "Top Surface Ironing"
3. **Configure**: Set ironing pattern and flow
4. **Apply**: Achieve glass-like surface finish

---

## Multi-Material Printing

### AMS System Setup

#### Supported AMS Systems
- **Bambu Lab AMS**: Full integration
- **Generic MMU**: Multi-material unit support
- **Manual Switching**: Prompt-based material changes

#### Configuration

1. **Printer Setup**: Select AMS-equipped printer
2. **AMS Configuration**: Configure AMS slots
3. **Material Assignment**: Assign materials to slots
4. **Test**: Run AMS calibration test

### Multi-Material Projects

#### Creating Multi-Material Models

1. **Import Model**: Load multi-part model
2. **Separate Parts**: Split into different materials
3. **Material Assignment**: Assign materials to parts
4. **Generate Toolpaths**: Automatic multi-material slicing

#### Purge Tower Optimization

1. **Support Settings**: Open purge tower options
2. **Enable Tower**: Check "Generate Purge Tower"
3. **Configure**: Set size and position
4. **Optimize**: Minimize purge material usage

### Color Mixing and Gradients

#### Gradient Effects

1. **Material Settings**: Select "Gradient" mode
2. **Configure**: Set color transition points
3. **Preview**: Visualize gradient effect
4. **Slice**: Generate gradient toolpaths

#### Custom Color Maps

1. **Advanced**: Open advanced material settings
2. **Color Map**: Create custom color mapping
3. **Assign**: Map colors to model regions
4. **Validate**: Preview color distribution

---

## Settings and Configuration

### Printer Configuration

#### Adding Printers

1. **Settings**: Open Settings dialog
2. **Printers**: Click "Add Printer"
3. **Select Type**: Choose from database or custom
4. **Configure**: Set bed size, nozzle, etc.
5. **Test**: Run configuration test

#### Printer Profile Settings

- **Physical Dimensions**: Bed size, build volume
- **Nozzle Configuration**: Diameter, material compatibility
- **Temperature Settings**: Hotend and bed temperatures
- **Motion Settings**: Speed, acceleration, jerk
- **Advanced**: Custom G-code scripts

### Material Management

#### Material Database

TurboSnail includes extensive material database:

- **PLA**: Standard PLA, PLA+, Silk PLA
- **PETG**: Standard PETG, Carbon Fiber PETG
- **ABS**: Standard ABS, ABS+, ASA
- **TPU**: Flexible materials, shore hardness
- **Specialty**: Wood, metal, carbon fiber composites

#### Custom Materials

1. **Materials**: Open material manager
2. **Add Custom**: Click "Add Material"
3. **Configure**: Set temperatures, speeds, etc.
4. **Save**: Add to your material library

### Quality Presets

#### Built-in Presets

- **Draft**: 0.3mm layers, fast printing
- **Standard**: 0.2mm layers, balanced quality
- **Fine**: 0.1mm layers, high detail
- **Ultra Fine**: 0.05mm layers, maximum detail

#### Custom Presets

1. **Quality Settings**: Open quality presets
2. **Duplicate**: Copy existing preset
3. **Modify**: Adjust settings as needed
4. **Save**: Create new custom preset

---

## Troubleshooting

### Common Issues

#### Slicing Problems

**Model Won't Slice**
- Check for mesh errors (holes, non-manifold edges)
- Ensure model is within build volume
- Verify printer configuration

**Poor Surface Quality**
- Reduce layer height
- Enable ironing
- Adjust temperature and cooling
- Check bed leveling

**Support Issues**
- Adjust support angle threshold
- Enable support interface
- Modify support pattern and density
- Check support z-distance

#### Performance Issues

**Slow Slicing**
- Enable GPU acceleration
- Reduce model complexity
- Close other applications
- Increase memory allocation

**Memory Errors**
- Reduce model detail level
- Enable mesh optimization
- Close unnecessary programs
- Consider system upgrade

#### Printing Issues

**First Layer Problems**
- Check bed leveling
- Adjust first layer height
- Clean build plate
- Verify bed temperature

**Warping and Adhesion**
- Use brim or raft
- Adjust bed temperature
- Enable enclosure for ABS
- Check cooling settings

**Stringing and Oozing**
- Adjust retraction settings
- Optimize travel moves
- Tune temperature
- Check filament moisture

### Error Messages

#### File Import Errors
- "Invalid file format": Check file compatibility
- "Mesh is corrupted": Repair mesh in modeling software
- "File too large": Optimize model or reduce detail

#### Slicing Errors
- "Model exceeds build volume": Scale or split model
- "Non-manifold edges": Repair mesh issues
- "Intersection detected": Check model geometry

#### System Errors
- "GPU not available": Update graphics drivers
- "Out of memory": Close applications or add RAM
- "Printer not responding": Check connection and power

---

## Tips and Best Practices

### Model Preparation

#### Design for 3D Printing
- **Avoid Overhangs**: Keep overhangs under 45°
- **Wall Thickness**: Minimum 0.8mm for reliability
- **Bridging**: Design bridges under 10mm span
- **Tolerances**: Consider 0.2mm tolerance for fits

#### File Optimization
- **Mesh Repair**: Fix holes and non-manifold edges
- **Simplification**: Reduce unnecessary detail
- **Orientation**: Orient for optimal strength
- **Scale**: Consider printer limitations

### Print Optimization

#### Speed vs Quality
- **Fast Prints**: Use 0.3mm layers and 60+mm/s
- **Quality Prints**: Use 0.1mm layers and 40mm/s
- **Balance**: 0.2mm layers and 50mm/s ideal

#### Material-Specific Tips
- **PLA**: Low temps (190-210°C), no enclosure needed
- **PETG**: Higher temps (230-250°C), good layer adhesion
- **ABS**: High temps (240-260°C), enclosure recommended
- **TPU**: Low speeds (20-30mm/s), direct drive extruder

### Maintenance and Calibration

#### Regular Maintenance
- **Clean Nozzle**: Regular nozzle cleaning
- **Check Bed Level**: Weekly bed leveling check
- **Lubricate**: Monthly lubrication of moving parts
- **Update Firmware**: Keep printer firmware current

#### Calibration Procedures
- **Extruder Calibration**: Ensure accurate extrusion
- **Temperature Tower**: Find optimal temperatures
- **Retraction Test**: Optimize retraction settings
- **Flow Rate Calibration**: Achieve proper extrusion

### Advanced Workflows

#### Batch Processing
- **Queue Multiple Jobs**: Use print queue
- **Optimize Layout**: Arrange multiple models efficiently
- **Material Planning**: Group similar materials
- **Time Management**: Schedule long prints

#### Quality Assurance
- **Test Prints**: Regular calibration prints
- **Documentation**: Keep print settings log
- **Material Tracking**: Monitor material usage
- **Performance Analysis**: Track success rates

---

## Getting Help

### Resources

#### Documentation
- **Online Manual**: Full documentation at turbosnail.com/docs
- **Video Tutorials**: YouTube channel with video guides
- **FAQ**: Frequently asked questions section
- **Release Notes**: Version updates and features

#### Community Support
- **Discord Server**: Active community support
- **Reddit**: r/TurboSnail community
- **Forums**: Official user forums
- **GitHub**: Issue tracking and development

#### Professional Support
- **Email Support**: support@turbosnail.com
- **Priority Support**: Premium support options
- **Consulting**: Professional consulting services
- **Training**: On-site and remote training

### Contact Information

- **Website**: https://turbosnail.com
- **Support**: support@turbosnail.com
- **Sales**: sales@turbosnail.com
- **Community**: community@turbosnail.com

---

## Appendix

### Keyboard Shortcuts

| Function | Shortcut |
|----------|----------|
| Open File | Ctrl+O |
| Save Project | Ctrl+S |
| Undo | Ctrl+Z |
| Redo | Ctrl+Y |
| Cut | Ctrl+X |
| Copy | Ctrl+C |
| Paste | Ctrl+V |
| Delete | Delete |
| Slice Model | F5 |
| Reset View | Home |
| Zoom to Fit | F |
| Toggle Sidebar | Tab |

### G-code Reference

#### Common G-codes
- `G0`: Rapid move
- `G1`: Linear move
- `G28`: Home all axes
- `G90`: Absolute positioning
- `G91`: Relative positioning
- `M104`: Set extruder temperature
- `M140`: Set bed temperature
- `M106**: Set fan speed

### File Format Specifications

#### STL (STereoLithography)
- Binary or ASCII format
- Triangle mesh representation
- Most widely supported format

#### OBJ (Wavefront OBJ)
- Text-based format
- Supports materials and textures
- Good for complex models

#### 3MF (3D Manufacturing Format)
- XML-based container format
- Includes model, materials, settings
- Modern, comprehensive format

---

*TurboSnail User Manual v1.0*
*© 2025 TurboSnail Technologies. All rights reserved.*