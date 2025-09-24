# TurboSnail Architecture Documentation

## Table of Contents
1. [System Architecture Overview](#system-architecture-overview)
2. [Core Modules](#core-modules)
3. [Application Modes](#application-modes)
4. [Data Flow](#data-flow)
5. [Module Dependencies](#module-dependencies)
6. [Memory Management](#memory-management)
7. [Threading Model](#threading-model)
8. [Performance Considerations](#performance-considerations)

## System Architecture Overview

TurboSnail is built on a modular, microkernel-inspired architecture that separates concerns into distinct, testable components. The system is designed around the principle of "minimal complexity" while providing maximum flexibility.

### Design Philosophy

- **Modularity**: Each module has a single, well-defined responsibility
- **Simplicity**: Avoid over-engineering and unnecessary abstraction
- **Performance**: Prioritize efficient algorithms and memory usage
- **Extensibility**: Plugin system for future enhancements
- **Testability**: Design enables comprehensive unit and integration testing

### High-Level Architecture

```
TurboSnail Application
├── Application Layer (main.cpp)
│   ├── CLI Application
│   ├── GUI Application (Simple/Advanced)
│   └── Viewer Application
├── Core Engine Layer
│   ├── Slicing Engine
│   ├── GPU Acceleration
│   └── Algorithms
├── Input/Output Layer
│   ├── File I/O (Multi-format)
│   ├── G-code Generation
│   └── Printer Connectivity
├── Configuration Layer
│   ├── Settings Management
│   ├── Material Profiles
│   └── Printer Profiles
└── Utility Layer
    ├── Logging
    ├── Performance Timing
    └── Memory Management
```

## Core Modules

### 1. Application Layer (`application/`)

#### Core Classes
- `SlicerApp`: Base application interface
- `CLIApplication`: Command-line interface
- `GUIApplication`: Graphical user interface
- `ViewerApplication`: 3D model viewer

#### Application Modes (from main.cpp)
```cpp
enum class ApplicationMode {
    CLI,           // Command-line interface for batch processing
    GUI_SIMPLE,    // Simple GUI for basic slicing operations
    GUI_ADVANCED,  // Advanced GUI with professional features
    VIEWER         // 3D model viewer for inspection
};
```

#### Application Entry Point
```cpp
// main.cpp - Unified entry point supporting multiple modes
int main(int argc, char* argv[]) {
    // Parse command line arguments
    CommandLineArgs args = parse_arguments(argc, argv);

    // Create appropriate application instance
    std::unique_ptr<SlicerApp> app = create_application(args.mode);

    // Run application
    return app->run(args);
}
```

### 2. Core Engine Layer (`engine/`)

#### Core Types (`engine/types.hpp`)
```cpp
namespace turbo_snail {

// Essential 3D types
struct Point3D {
    double x, y, z;
    Point3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}
};

struct Triangle {
    Point3D v1, v2, v3;
    Triangle(const Point3D& a, const Point3D& b, const Point3D& c) : v1(a), v2(b), v3(c) {}
};

struct BoundingBox {
    Point3D min_point, max_point;
    bool is_valid = false;
};

// Essential UI types
struct Color {
    float r, g, b, a;
    Color(float r = 1, float g = 1, float b = 1, float a = 1) : r(r), g(g), b(b), a(a) {}
};

struct ViewConfig {
    enum Mode { SOLID, WIREFRAME, XRAY };
    Mode view_mode = SOLID;
    int filament_preset = 0;
    Color filament_color = Color(1, 1, 1, 1);
};

} // namespace turbo_snail
```

#### GPU Acceleration (`engine/gpu/`)
- **OpenCL Integration**: Hardware-accelerated slicing operations
- **GPU Memory Management**: Efficient data transfer between CPU/GPU
- **Kernel Management**: OpenCL kernel compilation and execution

#### AI Optimization (`engine/ai/`)
- **Orientation Optimizer**: AI-powered model orientation analysis
- **Support Estimation**: Automatic support generation optimization
- **Print Quality Prediction**: Machine learning-based quality assessment

#### Advanced Algorithms (`engine/algorithms/`)
- **Adaptive Layer Generator**: Variable layer height optimization
- **Arc Welder**: Smooth curve generation for toolpaths
- **Tree Support Generator**: Intelligent support structure creation
- **Industrial G-code Optimizer**: Production-ready G-code enhancement

### 3. Input/Output Layer (`input/`, `output/`)

#### Multi-format Input (`input/`)
```cpp
// Multi-format loader interface
class MultiFormatLoader {
public:
    bool loadFile(const std::string& filename, MeshData& result);
    std::vector<std::string> getSupportedFormats() const;
    bool validateFile(const std::string& filename, std::string& error);
};
```

#### G-code Generation (`output/gcode_generator.hpp`)
```cpp
class GCodeGenerator {
public:
    bool generate(const SliceData& data, std::string& gcode);
    void setPrinterProfile(const PrinterProfile& profile);
    void setMaterialProfile(const MaterialProfile& material);
    void setQualityPreset(const QualityPreset& preset);
};
```

#### Printer Connectivity (`output/printer/`)
- **Bambu Lab Integration**: Direct communication with Bambu printers
- **Real-time Communication**: Live printer monitoring and control
- **Multi-protocol Support**: USB, Network, Cloud connectivity

### 4. Configuration Layer (`config/`)

#### Settings Management (`config/gcode/`)
- **Macro System**: Custom G-code macro support
- **Parameter Validation**: Physics-based parameter checking
- **Profile Management**: Save/load configuration profiles

#### Material Profiles (`config/materials/`)
```cpp
class MaterialProfile {
public:
    std::string name;
    std::string type; // PLA, ABS, PETG, TPU, etc.
    TemperatureRange nozzle_temp;
    TemperatureRange bed_temp;
    FlowSettings flow;
    RetractionSettings retraction;
    CoolingSettings cooling;
};
```

#### Printer Profiles (`config/printers/`)
```cpp
class PrinterProfile {
public:
    std::string name;
    std::string manufacturer;
    BuildVolume build_volume;
    NozzleConfiguration nozzle;
    BedConfiguration bed;
    MotionParameters motion;
    CommunicationSettings communication;
};
```

### 5. User Interface Layer (`ui/`)

#### ImGui Integration (`ui/imgui/`)
- **OrcaSlicer-style Interface**: Professional, modern UI design
- **Theme System**: 8 pre-designed themes with runtime switching
- **Resizable Panels**: Dynamic layout with drag handles
- **Real-time Updates**: Live parameter adjustment feedback

#### Core UI Components
- **File Dialog**: Native Windows file browser integration
- **Settings Panels**: Organized parameter configuration
- **3D Viewer**: OpenGL-based model visualization
- **Progress Display**: Real-time operation feedback

### 6. Utility Layer (`utils/`)

#### Logging System (`utils/logging.hpp`)
```cpp
class Logger {
public:
    static void info(const std::string& message);
    static void debug(const std::string& message);
    static void warning(const std::string& message);
    static void error(const std::string& message);

    enum class Level { DEBUG, INFO, WARNING, ERROR };
    static void setLevel(Level level);
};
```

#### Performance Timing (`utils/performance_timer.hpp`)
```cpp
class PerformanceTimer {
public:
    void start();
    void stop();
    double elapsedMilliseconds() const;
    double elapsedMicroseconds() const;
    void reset();
};
```

## Application Modes

### 1. CLI Mode (`application/cli_application.hpp`)

**Purpose**: Command-line batch processing and automation

**Features:**
- Batch slicing of multiple files
- Scriptable operation
- Minimal resource usage
- Integration with external tools

**Usage Example:**
```bash
# Slice a model with specific settings
turbosnail-cli --input model.stl --output model.gcode --profile fine_pla

# Batch process multiple models
turbosnail-cli --batch --input-folder ./models --output-folder ./gcode
```

### 2. GUI Simple Mode (`application/gui_application.hpp`)

**Purpose**: Beginner-friendly interface with essential features

**Features:**
- Simplified settings
- Guided workflows
- Quick quality presets
- Basic model manipulation

**Target Users:**
- 3D printing beginners
- Educational users
- Casual hobbyists

### 3. GUI Advanced Mode (`application/gui_application.hpp`)

**Purpose**: Professional interface with full feature set

**Features:**
- Complete parameter control
- Advanced algorithms
- Multi-material support
- Professional workflows

**Target Users:**
- Professional users
- Advanced hobbyists
- Research and development

### 4. Viewer Mode (`application/viewer_application.hpp`)

**Purpose**: 3D model inspection and analysis

**Features:**
- High-quality 3D rendering
- Model analysis tools
- Export capabilities
- Measurement tools

## Data Flow

### 1. File Loading Pipeline

```
Raw File (STL/OBJ/3MF)
    ↓
File Validation
    ↓
Format Parser (Format-specific)
    ↓
Mesh Data Structure
    ↓
Mesh Optimization/Repair
    ↓
Ready for Slicing
```

### 2. Slicing Pipeline

```
3D Model
    ↓
AI Orientation Analysis
    ↓
Mesh Processing
    ↓
Layer Generation
    ↓
Infill Pattern Generation
    ↓
Support Structure Generation
    ↓
Toolpath Planning
    ↓
G-code Generation
    ↓
Optimization (GPU/CPU)
    ↓
Final G-code Output
```

### 3. Configuration Pipeline

```
User Settings
    ↓
Parameter Validation
    ↓
Physics-based Checks
    ↓
Profile Application
    ↓
Runtime Optimization
    ↓
Execution Parameters
```

## Module Dependencies

### Dependency Graph

```
Application Layer
    ↓ depends on
Core Engine Layer
    ↓ depends on
Input/Output Layer
    ↓ depends on
Configuration Layer
    ↓ depends on
Utility Layer
```

### Circular Dependency Prevention

The architecture prevents circular dependencies through:
- **Interface Segregation**: Clear separation of concerns
- **Dependency Injection**: Dependencies passed through constructors
- **Observer Pattern**: Event-driven communication
- **Factory Pattern**: Object creation without direct coupling

### Key Dependencies

```
Core Engine depends on:
- Input/Output (file loading, G-code generation)
- Configuration (settings, profiles)
- Utilities (logging, timing)

Input/Output depends on:
- Configuration (printer/material profiles)
- Utilities (error handling)

GUI depends on:
- Core Engine (slicing operations)
- Input/Output (file operations)
- Configuration (settings display)
```

## Memory Management

### Memory Pool System

```cpp
template<typename T>
class ObjectPool {
public:
    std::shared_ptr<T> acquire();
    void release(std::shared_ptr<T> object);
    void preAllocate(size_t count);
    size_t size() const;
    size_t capacity() const;
};
```

### Smart Pointer Usage

- **Unique Ownership**: `std::unique_ptr` for exclusive ownership
- **Shared Ownership**: `std::shared_ptr` for shared resources
- **Weak References**: `std::weak_ptr` to prevent cycles
- **Custom Deleters**: Resource cleanup for external resources

### Large Model Handling

- **Progressive Loading**: Load large models in chunks
- **Memory Mapping**: Use memory-mapped files for large datasets
- **Garbage Collection**: Automatic cleanup of unused resources
- **Memory Limits**: Configurable memory usage caps

### Memory Safety

- **Bounds Checking**: Array access validation
- **Null Pointer Checks**: Safe dereferencing
- **Exception Safety**: RAII pattern throughout
- **Memory Leak Detection**: Debug mode leak checking

## Threading Model

### Thread Pool Management

```cpp
class ThreadPool {
public:
    ThreadPool(size_t thread_count = std::thread::hardware_concurrency());
    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) -> std::future<decltype(f(args...))>;
    void shutdown();
    size_t getThreadCount() const;
};
```

### Parallel Processing Patterns

#### 1. Task Parallelism
- Independent tasks executed concurrently
- Used for file processing, slicing operations
- Dynamic load balancing

#### 2. Data Parallelism
- Same operation on different data chunks
- Used for mesh processing, algorithm optimization
- SIMD optimizations where possible

#### 3. Pipeline Parallelism
- Sequential stages with parallel execution
- Used for slicing pipeline, file I/O
- Overlapping computation and I/O

### Thread Safety

#### Synchronization Primitives
- **Mutexes**: `std::mutex` for exclusive access
- **Shared Mutex**: `std::shared_mutex` for read/write locks
- **Atomic Operations**: Lock-free data structures
- **Condition Variables**: Thread coordination

#### Lock-free Algorithms
```cpp
template<typename T>
class LockFreeQueue {
public:
    bool enqueue(const T& item);
    bool dequeue(T& item);
    bool empty() const;
    size_t size() const;
};
```

### GPU/CPU Coordination

#### OpenCL Integration
- **Command Queues**: Asynchronous GPU execution
- **Memory Buffers**: Efficient data transfer
- **Event Management**: Synchronization between operations
- **Fallback Mechanisms**: CPU implementation when GPU unavailable

## Performance Considerations

### Algorithm Complexity

#### Time Complexity Analysis
- **Mesh Loading**: O(n) where n is triangle count
- **Slicing**: O(n × h) where h is layer count
- **G-code Generation**: O(p) where p is path complexity
- **Support Generation**: O(v × e) where v is vertices, e is edges

#### Space Complexity Analysis
- **Memory Usage**: O(t) where t is triangle count
- **Cache Efficiency**: Spatial locality optimization
- **Data Compression**: Efficient representation

### Optimization Strategies

#### 1. Algorithm Optimization
- **Spatial Indexing**: BVH structures for fast queries
- **Caching**: Memoization of expensive computations
- **Approximation**: Trade accuracy for speed where appropriate

#### 2. Memory Optimization
- **Pool Allocation**: Reduce allocation overhead
- **Memory Mapping**: Efficient large file handling
- **Compression**: Reduce memory footprint

#### 3. I/O Optimization
- **Asynchronous Operations**: Non-blocking file I/O
- **Buffer Management**: Efficient data buffering
- **Batch Processing**: Group operations for efficiency

### Performance Profiling

#### Built-in Profiling
```cpp
class Profiler {
public:
    void beginSection(const std::string& name);
    void endSection(const std::string& name);
    ProfilingReport generateReport() const;
    void reset();
};
```

#### Performance Metrics
- **Slicing Speed**: Models per minute
- **Memory Usage**: Peak and average consumption
- **GPU Utilization**: Compute unit utilization
- **I/O Throughput**: Read/write speeds

### Scalability Considerations

#### Large Model Support
- **Progressive Loading**: Handle models with 200K+ triangles
- **Memory Management**: Efficient resource usage
- **Performance Scaling**: Linear scaling with model size

#### Multi-core Utilization
- **Parallel Algorithms**: Utilize available CPU cores
- **GPU Acceleration**: Offload compute-intensive tasks
- **Load Balancing**: Dynamic work distribution

---

## Architecture Benefits

### Development Benefits
- **Modular Testing**: Each module can be tested independently
- **Clear Interfaces**: Well-defined boundaries between components
- **Easy Debugging**: Problems isolated to specific modules
- **Rapid Development**: Parallel development possible

### Performance Benefits
- **Efficient Algorithms**: Optimized for 3D printing workloads
- **GPU Acceleration**: Hardware acceleration where beneficial
- **Memory Efficiency**: Minimal memory footprint
- **Scalability**: Handles models of various sizes

### Maintenance Benefits
- **Clear Code Organization**: Easy to navigate and understand
- **Separation of Concerns**: Changes isolated to specific modules
- **Documentation**: Comprehensive documentation at all levels
- **Extensibility**: Easy to add new features and capabilities

---

**Document Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024