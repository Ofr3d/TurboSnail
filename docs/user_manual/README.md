# TurboSnail User Manual

## Table of Contents
1. [Getting Started](#getting-started)
2. [Installation](#installation)
3. [Basic Usage](#basic-usage)
4. [Interface Overview](#interface-overview)
5. [Slicing Your First Model](#slicing-your-first-model)
6. [Configuration](#configuration)
7. [Advanced Features](#advanced-features)
8. [Troubleshooting](#troubleshooting)
9. [Best Practices](#best-practices)

## Getting Started

Welcome to TurboSnail - the next-generation production-grade 3D slicer designed to replace industry standards like PrusaSlicer, OrcaSlicer, and Cura.

### What is TurboSnail?

TurboSnail is a powerful, modular 3D slicing software that transforms your 3D models into printable G-code. With its AI-powered optimizations, production-quality algorithms, and intuitive interface, TurboSnail delivers exceptional results for both hobbyists and commercial users.

### Key Features

- **AI-Powered Orientation**: Automatic model orientation with support estimation
- **Multi-Format Support**: STL, OBJ, 3MF, PLY, STEP files
- **GPU Acceleration**: OpenCL-powered performance optimization
- **Advanced Infill**: Honeycomb, gyroid, triangular patterns
- **Professional GUI**: OrcaSlicer-style interface with modern themes
- **Modular Architecture**: Clean, extensible plugin system

### System Requirements

- **Operating System**: Windows 10/11 (64-bit)
- **Memory**: 8GB RAM minimum, 16GB+ recommended
- **Storage**: 2GB free space
- **Graphics**: DirectX 11 compatible GPU
- **Processor**: Multi-core CPU recommended

## Installation

### Download and Install

1. Download the latest TurboSnail installer from the official website
2. Run the installer executable
3. Follow the installation wizard prompts
4. Launch TurboSnail from the Start menu

### Quick Setup

Upon first launch, TurboSnail will guide you through a quick setup process:

1. **Welcome Screen**: Choose your experience level
2. **Printer Selection**: Select your 3D printer from the database
3. **Material Profiles**: Configure your filament materials
4. **Quality Presets**: Choose default quality settings

### Updating TurboSnail

TurboSnail automatically checks for updates on startup. You can also manually check for updates through the Help menu.

## Basic Usage

### Loading Your First Model

1. Click "Open File" in the toolbar or drag-and-drop your 3D model file
2. TurboSnail supports: STL, OBJ, 3MF, PLY, STEP formats
3. Your model will appear on the virtual build plate

### Viewing Your Model

- **Rotate**: Left-click and drag
- **Pan**: Middle-click and drag or right-click and drag
- **Zoom**: Mouse wheel or pinch gesture
- **Reset View**: Double-click or use View menu

### Model Positioning

- **Move**: Select model and use positioning controls
- **Rotate**: Use rotation controls for precise angles
- **Scale**: Adjust model size uniformly or per-axis
- **Lay Flat**: Automatically place model flat on build plate

## Interface Overview

### Main Components

![TurboSnail Interface](../assets/interface-overview.png)

#### Top Menu Bar
- **File**: Model loading, saving, export options
- **Edit**: Undo/redo, model manipulation
- **View**: Camera controls, display options
- **Slice**: Slicing settings and execution
- **Tools**: Advanced tools and utilities
- **Help**: Documentation and support

#### Left Sidebar (200-400px resizable)
- **Model Settings**: Layer height, infill, support
- **Material Settings**: Temperature, speed, retraction
- **Printer Settings**: Hardware-specific options
- **Quality Presets**: Quick quality selection

#### Central Viewport
- **3D Model Display**: Interactive model viewing
- **Layer Preview**: Slice-by-layer visualization
- **Print Simulation**: G-code preview with simulation

#### Right Metrics Panel (Coming Soon)
- **Print Time Estimation**: Detailed time breakdown
- **Material Usage**: Filament consumption calculation
- **Quality Analysis**: Success probability metrics
- **Cost Estimation**: Material and time costs

#### Top Ribbon System (Coming Soon)
- **System Information**: Performance and status indicators
- **Action Toolbar**: Quick access to common actions
- **Progress Bar**: Real-time operation feedback

### Theme System

TurboSnail includes 8 pre-designed themes:
- **Classic**: Traditional light theme
- **Dark**: Modern dark theme
- **Blue**: Professional blue theme
- **Green**: Nature-inspired theme
- **Purple**: Creative purple theme
- **Red**: Bold red theme
- **Orange**: Warm orange theme
- **High Contrast**: Accessibility-focused theme

Switch themes instantly through the View menu or preferences.

## Slicing Your First Model

### Quick Slicing Guide

1. **Load Model**: Open your 3D model file
2. **Choose Preset**: Select quality preset (Fine, Standard, Draft)
3. **Configure Material**: Select your filament type
4. **Slice Model**: Click "Slice" button
5. **Preview Results**: Examine layer preview
6. **Export G-code**: Save to file or send to printer

### Quality Presets

#### Fine Quality
- **Layer Height**: 0.1mm - 0.15mm
- **Infill Density**: 25-40%
- **Print Speed**: 40-60 mm/s
- **Best For**: Detailed models, prototypes

#### Standard Quality
- **Layer Height**: 0.2mm - 0.25mm
- **Infill Density**: 15-25%
- **Print Speed**: 60-80 mm/s
- **Best For**: Everyday prints, functional parts

#### Draft Quality
- **Layer Height**: 0.3mm - 0.4mm
- **Infill Density**: 5-15%
- **Print Speed**: 80-120 mm/s
- **Best For**: Rapid prototyping, test prints

### Advanced Slicing Options

#### Layer Settings
- **Layer Height**: Vertical resolution (0.05mm - 0.4mm)
- **First Layer Height**: Initial layer thickness
- **Variable Layer Height**: Adaptive layering for curves

#### Infill Settings
- **Pattern**: Grid, lines, honeycomb, gyroid, triangular
- **Density**: 0-100% fill density
- **Infill Overlap**: Shell-to-infill connection

#### Support Settings
- **Support Type**: Tree supports, manual supports
- **Overhang Angle**: Minimum angle requiring support
- **Support Density**: Support structure density

## Configuration

### Printer Profiles

TurboSnail includes pre-configured profiles for popular printers:

#### Supported Printers
- **Bambu Lab**: A1 mini, A1, X1C, P1S
- **Prusa**: i3 MK3S+, MK4, MINI
- **Creality**: Ender 3 series, CR-10
- **Anycubic**: Kobra, Vyper
- **Custom**: Generic printer profile

#### Creating Custom Printer Profiles

1. Go to Settings → Printer → Add New Printer
2. Enter printer specifications:
   - Build volume dimensions
   - Nozzle diameter
   - Bed type and material
   - Maximum speeds and accelerations
3. Save and test profile

### Material Profiles

#### Pre-configured Materials
- **PLA**: Standard printing material
- **ABS**: High-temperature resistance
- **PETG**: Durability and weather resistance
- **TPU**: Flexible, rubber-like material
- **Specialty**: Carbon fiber, wood, metal composites

#### Custom Material Creation

1. Select Materials → Add New Material
2. Configure material properties:
   - Printing temperature range
   - Bed temperature requirements
   - Cooling settings
   - Flow rate and retraction
3. Save and assign to printer

### Settings Management

#### Save/Load Profiles
- Export individual settings as JSON
- Import settings from other slicers
- Share profiles with community

#### Settings Validation
- Real-time parameter checking
- Physics-based validation
- Warning system for incompatible settings

## Advanced Features

### AI-Powered Optimization

#### Smart Orientation
- **Automatic Analysis**: Examines 18 orientation candidates
- **Support Estimation**: Calculates support requirements
- **Strength Optimization**: Considers part strength needs
- **Print Time**: Estimates impact on print duration

#### GPU Acceleration
- **OpenCL Integration**: Hardware-accelerated slicing
- **Parallel Processing**: Multi-threaded operations
- **Real-time Updates**: Live preview during slicing

### Multi-Material Support

#### AMS/MMU Integration
- **Multi-Color Printing**: Automatic color changes
- **Material Mapping**: Assign materials to model parts
- **Purge Tower**: Automatic cleaning between materials
- **Tool Change Optimization**: Minimize transition waste

### Advanced Algorithms

#### Spatial Indexing
- **BVH Structures**: Fast collision detection
- **Mesh Optimization**: Reduce processing overhead
- **Memory Management**: Efficient large model handling

#### Infill Patterns
- **Adaptive Infill**: Variable density based on stress
- **Structural Analysis**: Load-optimized infill
- **Lightweight Optimization**: Weight reduction algorithms

## Troubleshooting

### Common Issues

#### Model Loading Problems
- **Issue**: Model doesn't load or appears corrupted
- **Solution**: Check file format compatibility, repair mesh using built-in tools
- **Prevention**: Use validated STL files, check model integrity

#### Slicing Errors
- **Issue**: Slicing fails or produces unexpected results
- **Solution**: Check model is manifold, adjust slice height, verify settings
- **Prevention**: Use mesh repair tools, validate models before slicing

#### Print Failures
- **Issue**: G-code produces failed prints
- **Solution**: Check printer calibration, material settings, support placement
- **Prevention**: Use print preview, validate G-code, start with test prints

### Performance Issues

#### Slow Slicing
- **Enable GPU acceleration** in preferences
- **Reduce model complexity** using mesh simplification
- **Close unnecessary applications** to free resources
- **Update graphics drivers** for optimal performance

#### Memory Issues
- **Large Models**: Use progressive loading for models >100K triangles
- **System Resources**: Close other memory-intensive applications
- **Virtual Memory**: Ensure adequate page file size

### Getting Help

#### Built-in Help System
- **Context Help**: Press F1 for help with current screen
- **Tooltips**: Hover over controls for detailed descriptions
- **Interactive Tutorials**: Guided walkthroughs of features

#### Online Resources
- **Documentation**: [docs.turbosnail.com](https://docs.turbosnail.com)
- **Community Forum**: [community.turbosnail.com](https://community.turbosnail.com)
- **Video Tutorials**: [youtube.com/turbosnail](https://youtube.com/turbosnail)
- **Bug Reports**: [github.com/turbosnail/issues](https://github.com/turbosnail/issues)

## Best Practices

### Model Preparation

#### Design for 3D Printing
- **Wall Thickness**: Minimum 0.8mm for reliability
- **Overhangs**: Keep under 45° for best results
- **Bridging**: Limit bridge spans to 10mm or less
- **Manifold Geometry**: Ensure watertight models

#### File Optimization
- **STL Quality**: Use high-resolution STL export
- **Mesh Repair**: Fix non-manifold edges and holes
- **Orientation**: Orient models for optimal strength
- **Support Consideration**: Design with support removal in mind

### Print Optimization

#### Quality vs. Speed
- **Critical Parts**: Use fine quality settings
- **Prototypes**: Use draft settings for speed
- **Large Prints**: Consider splitting into sections
- **Material Usage**: Optimize infill density for purpose

#### Material Selection
- **PLA**: General purpose, easy to print
- **PETG**: Functional parts, outdoor use
- **ABS**: High temperature, mechanical parts
- **TPU**: Flexible applications, wear parts

### Workflow Optimization

#### Template Creation
- **Save Custom Profiles**: Create settings templates
- **Material Presets**: Quick access to common materials
- **Printer Configurations**: Store multiple printer setups
- **Project Templates**: Reuse successful configurations

#### Batch Processing
- **Multiple Models**: Slice multiple models simultaneously
- **Queue Management**: Organize print jobs efficiently
- **Export Automation**: Batch G-code generation

---

## Getting Started Checklist

□ [ ] Install TurboSnail on your system
□ [ ] Select and configure your printer profile
□ [ ] Load and examine a test model
□ [ ] Try different quality presets
□ [ ] Slice and preview your first model
□ [ ] Export G-code to your printer
□ [ ] Experiment with advanced features
□ [ ] Join the community for support

Welcome to TurboSnail! Happy printing! 🚀

---

**Manual Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024