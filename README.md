# TurboSnail - Next-Generation 3D Printing Slicer

A production-grade 3D printing slicer designed to become the new industry standard for makers and professionals. TurboSnail combines AI optimization, GPU acceleration, and intuitive design to deliver superior print quality with minimal user effort.

## Features

### Core Capabilities
- **Smart Width Distribution**: Visibility-prioritized error distribution for better dimensional accuracy
- **Intelligent Toolpath Optimization**: Advanced pathfinding algorithms reduce print time by 15-25%
- **Critical Zone Enhancement**: Improved adhesion at infill transition points
- **AI-Powered Optimization**: Genetic algorithms for automated parameter tuning
- **Smart Part Orientation**: Multi-objective optimization with printer-type awareness

### Technical Foundation
- **CGAL**: Robust computational geometry and mesh analysis
- **Manifold**: Guaranteed-manifold Boolean operations
- **Intel Embree**: High-performance ray-casting for overhang detection
- **lib3mf**: Modern file I/O with metadata caching

## Quick Start

### Prerequisites
- CMake 3.15+
- C++17 compatible compiler (GCC 9+, Clang 10+, MSVC 2019+)
- vcpkg or Conan for dependency management

### Build Instructions
```bash
# Clone repository
git clone https://github.com/Ofr3d/TurboSnail.git
cd TurboSnail

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]/scripts/buildsystems/vcpkg.cmake

# Build
cmake --build . --config Release

# Run tests
ctest --output-on-failure
```

### Basic Usage
```bash
# Slice a model
./turbo-snail input.stl -o output.gcode

# Use custom printer profile
./turbo-snail input.stl -p printer_profiles/ender3.json -o output.gcode

# Enable AI optimization
./turbo-snail input.stl --ai-optimize -o output.gcode
```

## Project Structure
- `src/core/` - Core slicer engine (geometry, I/O, slicing)
- `src/algorithms/` - Advanced algorithms (width distribution, toolpath, orientation)
- `src/ai/` - AI and ML components
- `tests/` - Unit and integration tests
- `docs/` - Documentation and API reference

## Development Status
See `FEATURES_TRACKER.md` for detailed development progress.

## Performance Targets
- Overhang detection: <1 second (1M triangles)
- Mesh-to-SDF conversion: 1-3 seconds
- Boolean operations: 2-10 seconds
- Per-layer slicing: few hundred milliseconds

## Contributing
1. Follow the project structure defined in `PROJECT_STRUCTURE_PLAN.md`
2. Update `FEATURES_TRACKER.md` when implementing new features
3. Add tests for all new functionality
4. Run performance benchmarks before submitting PRs

## License
[License information to be added]
