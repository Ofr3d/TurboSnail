# MakoSlicer Production Library Setup Guide

## Overview
This document outlines the complete setup of industrial-strength libraries required for MakoSlicer production development. These are the same libraries used by AutoCAD, SolidWorks, FreeCAD, and Blender.

## Required Libraries for Production

### 🏗️ Core Geometry Libraries (CRITICAL)
1. **CGAL** - Computational Geometry Algorithms Library
   - **Version**: 5.5+ (latest recommended)
   - **Used by**: AutoCAD, SolidWorks, Meshlab
   - **Purpose**: Robust geometric operations, mesh processing, Boolean operations
   - **Components needed**: Core, Mesh_3, Polygon_mesh_processing, AABB_tree

2. **OpenCASCADE** - CAD Kernel
   - **Version**: 7.7+ (latest recommended) 
   - **Used by**: FreeCAD, Blender CAD tools, commercial CAD software
   - **Purpose**: STEP/IGES file support, parametric geometry, CAD operations
   - **Components needed**: Foundation, Modeling, Visualization

3. **Eigen3** - Linear Algebra
   - **Version**: 3.4+ (latest recommended)
   - **Used by**: Blender, scientific computing, robotics
   - **Purpose**: Matrix operations, linear algebra, geometric transformations

### 📁 File Format Libraries (CRITICAL)
4. **Assimp** - Asset Import Library
   - **Version**: 5.2+ (latest recommended)
   - **Used by**: Blender, game engines, 3D applications
   - **Purpose**: STL, OBJ, 3MF, PLY, and 40+ other formats
   - **Features**: Error recovery, materials, animations

5. **lib3mf** - 3D Manufacturing Format
   - **Version**: 2.2+ (latest recommended)
   - **Used by**: Microsoft 3D Builder, industrial manufacturing
   - **Purpose**: 3MF format support with manufacturing metadata
   - **Features**: Materials, textures, build platform info

### ⚡ Performance Libraries (CRITICAL)
6. **Intel TBB** - Threading Building Blocks
   - **Version**: 2021.9+ (latest recommended)
   - **Used by**: Professional applications requiring parallelism
   - **Purpose**: Multi-threading, parallel algorithms, scalable performance
   - **Features**: Work stealing, NUMA awareness, CPU scaling

7. **Intel Embree** - Ray Tracing (HIGHLY RECOMMENDED)
   - **Version**: 4.0+ (latest recommended)
   - **Used by**: Professional renderers, CAD applications
   - **Purpose**: Fast ray-mesh intersections, overhang detection, visibility queries
   - **Performance**: 1.5-6x speedup over CPU ray casting

### 🤖 AI/ML Libraries (OPTIONAL - for advanced features)
8. **ONNX Runtime** - Machine Learning Inference
   - **Version**: 1.15+ (latest recommended)
   - **Purpose**: Cross-platform ML model inference for orientation optimization
   - **Features**: CPU/GPU acceleration, model optimization

9. **OpenCV** - Computer Vision
   - **Version**: 4.8+ (latest recommended)  
   - **Purpose**: Print monitoring, failure detection, image processing
   - **Components needed**: core, imgproc, imgcodecs

## Installation Methods

### Method 1: vcpkg (RECOMMENDED for Windows)
```bash
# Install vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.bat

# Install all production libraries
vcpkg install cgal:x64-windows
vcpkg install opencascade:x64-windows  
vcpkg install assimp:x64-windows
vcpkg install eigen3:x64-windows
vcpkg install tbb:x64-windows
vcpkg install embree3:x64-windows
vcpkg install opencv:x64-windows
vcpkg install onnxruntime:x64-windows

# Integrate with Visual Studio
vcpkg integrate install
```

### Method 2: System Package Managers

#### Ubuntu/Debian:
```bash
sudo apt update
sudo apt install libcgal-dev libocct-dev libassimp-dev libeigen3-dev
sudo apt install libtbb-dev libembree-dev libopencv-dev
sudo apt install pkg-config cmake build-essential
```

#### macOS (Homebrew):
```bash
brew install cgal opencascade assimp eigen tbb embree opencv
```

### Method 3: Manual Installation (Advanced)
Each library can be built from source if specific versions or configurations are needed.

## Build Configuration

### CMake Integration
The updated `CMakeLists.txt` includes:
- Automatic library detection
- Feature flags for optional components
- Proper linking configuration
- Version compatibility checks

### Build Commands
```bash
# Configure with vcpkg
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=path/to/vcpkg/scripts/buildsystems/vcpkg.cmake

# Or configure with system libraries  
cmake -B build -S . -DMAKO_USE_SYSTEM_LIBS=ON

# Build
cmake --build build --config Release -j8
```

## Library Size Requirements

### Disk Space:
- **Development libraries**: ~2-4 GB
- **Runtime libraries**: ~500 MB - 1 GB
- **Build cache**: ~1-2 GB

### Memory Requirements:
- **Compilation**: 8-16 GB RAM (parallel builds)
- **Runtime**: 1-8 GB (depending on model size)

## Production Benefits

### Performance Gains:
- **CGAL**: 10-100x faster than naive geometric algorithms
- **Embree**: 1.5-6x speedup for ray tracing operations  
- **TBB**: Near-linear scaling with CPU cores
- **OpenCASCADE**: Professional-grade CAD operations

### Quality Improvements:
- **Robust geometry processing**: No crashes on degenerate meshes
- **Numerical stability**: Proper floating-point handling
- **Standards compliance**: Industry-standard file formats
- **Error recovery**: Graceful handling of corrupted files

## Next Steps

1. **Install libraries** using vcpkg or system packages
2. **Test build** with updated CMakeLists.txt
3. **Implement file readers** using Assimp and OpenCASCADE
4. **Create mesh processor** using CGAL
5. **Add performance optimizations** with TBB and Embree

## Library Status Verification

After installation, run:
```bash
cmake -B build -S . --trace | grep "Found"
```

Should show:
```
Found CGAL version: 5.5.0
Found OpenCASCADE version: 7.7.0
Found Assimp version: 5.2.5
Found Intel TBB version: 2021.9.0
Found Eigen3 version: 3.4.0
```

## Performance Expectations

With these libraries, MakoSlicer will achieve:
- **Large model handling**: >100MB STL files
- **Fast slicing**: Competitive with PrusaSlicer/Cura
- **Robust processing**: No crashes on complex geometry
- **Multi-format support**: STL, OBJ, 3MF, STEP
- **Professional quality**: Production-ready output

This is the foundation for building a slicer that can truly compete with and exceed current industry standards.