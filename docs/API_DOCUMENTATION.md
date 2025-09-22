# TurboSnail API Documentation

## Table of Contents
1. [Overview](#overview)
2. [Core Types](#core-types)
3. [Model Loading API](#model-loading-api)
4. [Slicing Engine API](#slicing-engine-api)
5. [Configuration API](#configuration-api)
6. [GPU Acceleration API](#gpu-acceleration-api)
7. [Printer Integration API](#printer-integration-api)
8. [AI Optimization API](#ai-optimization-api)
9. [Examples](#examples)
10. [Error Handling](#error-handling)

## Overview

TurboSnail provides a comprehensive C++ API for 3D printing applications. The API is designed with modularity and performance in mind, offering both high-level convenience functions and low-level control for advanced users.

### Key Features
- **Multi-format Support**: STL, OBJ, 3MF, PLY, STEP file loading
- **GPU Acceleration**: CUDA and OpenCL support for performance-critical operations
- **AI Optimization**: Automatic model orientation and parameter tuning
- **Printer Integration**: Native support for Bambu Lab and generic printers
- **Thread Safety**: Most operations are thread-safe for parallel processing

### Namespace Structure
```cpp
namespace turbo_snail {
    // Core types and geometry
    namespace geometry { ... }
    
    // File input/output operations  
    namespace io { ... }
    
    // Slicing algorithms and engines
    namespace slicing { ... }
    
    // Configuration management
    namespace config { ... }
    
    // GPU acceleration
    namespace gpu { ... }
    
    // Printer communication
    namespace printer { ... }
    
    // AI optimization algorithms
    namespace ai { ... }
}
```

## Core Types

### Basic Geometric Types

#### Point3D
```cpp
struct Point3D {
    double x, y, z;
    
    Point3D(double x = 0, double y = 0, double z = 0);
    
    // Vector operations
    Point3D operator+(const Point3D& other) const;
    Point3D operator-(const Point3D& other) const;
    Point3D operator*(double scalar) const;
    double dot(const Point3D& other) const;
    Point3D cross(const Point3D& other) const;
    double magnitude() const;
    Point3D normalize() const;
};
```

#### Triangle
```cpp
struct Triangle {
    Point3D v1, v2, v3;
    
    Triangle(const Point3D& a, const Point3D& b, const Point3D& c);
    
    // Geometric properties
    Point3D normal() const;
    double area() const;
    Point3D centroid() const;
    bool is_degenerate() const;
};
```

#### BoundingBox
```cpp
struct BoundingBox {
    Point3D min_point, max_point;
    bool is_valid = false;
    
    // Utility methods
    Point3D size() const;
    Point3D center() const;
    double volume() const;
    bool contains(const Point3D& point) const;
    void expand(const Point3D& point);
};
```

### Mesh Container

#### Mesh
```cpp
struct Mesh {
    std::vector<Triangle> triangles;
    BoundingBox bounds;
    
    // Basic operations
    size_t triangle_count() const;
    bool empty() const;
    void clear();
    void calculate_bounds();
    
    // Advanced operations
    void merge(const Mesh& other);
    void transform(const Matrix4x4& transform);
    void scale(double factor);
    void translate(const Point3D& offset);
};
```

### Rendering and Display

#### Color
```cpp
struct Color {
    float r, g, b, a;
    
    Color(float r = 1, float g = 1, float b = 1, float a = 1);
    
    // Color space conversions
    static Color from_hsv(float h, float s, float v);
    static Color from_hex(const std::string& hex);
    std::string to_hex() const;
};
```

#### ViewConfig
```cpp
struct ViewConfig {
    enum Mode { SOLID, WIREFRAME, XRAY };
    
    Mode view_mode = SOLID;
    int filament_preset = 0;
    Color filament_color = Color(1, 1, 1, 1);
    
    // Camera settings
    Point3D camera_position;
    Point3D target_position;
    double zoom_factor = 1.0;
};
```

## Model Loading API

### MultiFormatLoader Class

The `MultiFormatLoader` provides unified access to multiple 3D file formats with automatic format detection and mesh validation.

#### Basic Usage
```cpp
#include "io/multi_format_loader.hpp"

using namespace turbo_snail::io;

// Simple loading
MultiFormatLoader loader;
LoadedModel model = loader.load_model("model.stl");

if (model.is_valid()) {
    std::cout << "Loaded " << model.mesh.triangle_count() 
              << " triangles" << std::endl;
}
```

#### Advanced Loading with Parameters
```cpp
LoadingParameters params;
params.repair_mesh = true;
params.merge_duplicate_vertices = true;
params.vertex_merge_tolerance = 0.001; // 1 micron
params.use_parallel_loading = true;
params.max_threads = 8;

LoadedModel model = loader.load_model("complex_model.3mf", params);

// Check loading statistics
const auto& stats = model.stats;
std::cout << "Loading time: " << stats.loading_time << "s" << std::endl;
std::cout << "File size: " << stats.file_size_mb << " MB" << std::endl;
std::cout << "Warnings: " << stats.warnings.size() << std::endl;
```

#### Format Detection
```cpp
FileFormat format = loader.detect_format("unknown_file.dat");

switch (format) {
    case FileFormat::STL_BINARY:
        std::cout << "Binary STL detected" << std::endl;
        break;
    case FileFormat::OBJ:
        std::cout << "Wavefront OBJ detected" << std::endl;
        break;
    case FileFormat::UNKNOWN:
        std::cout << "Unknown or unsupported format" << std::endl;
        break;
}
```

#### Progress Monitoring
```cpp
loader.set_progress_callback([](double progress) {
    std::cout << "Loading: " << (progress * 100) << "%" << std::endl;
});

LoadedModel model = loader.load_model("large_model.stl");
```

### File Format Support

#### Supported Formats
- **STL**: ASCII and Binary variants
- **OBJ**: With material (.mtl) support
- **3MF**: Microsoft 3D Manufacturing Format
- **PLY**: Stanford Triangle Format (ASCII/Binary)
- **STEP**: CAD exchange format (basic support)
- **AMF**: Additive Manufacturing Format

#### Material Information
```cpp
if (!model.materials.empty()) {
    const Material& mat = model.materials[0];
    std::cout << "Material: " << mat.name << std::endl;
    std::cout << "Print temp: " << mat.print_temperature << "°C" << std::endl;
    std::cout << "Bed temp: " << mat.bed_temperature << "°C" << std::endl;
}
```

## Slicing Engine API

### Mesh Plane Intersection

The core slicing algorithm that converts 3D meshes into 2D layer slices.

```cpp
#include "core/slicing/mesh_plane_intersection.hpp"

using namespace turbo_snail::slicing;

// Basic slicing operation
SlicingEngine engine;
std::vector<LayerSlice> layers = engine.slice_mesh(mesh, layer_height);

for (const auto& layer : layers) {
    std::cout << "Layer " << layer.layer_number 
              << ": " << layer.perimeters.size() << " perimeters" << std::endl;
}
```

#### Advanced Slicing Parameters
```cpp
SlicingParameters params;
params.layer_height = 0.2;           // mm
params.first_layer_height = 0.3;     // mm
params.perimeter_count = 3;
params.infill_density = 0.15;        // 15%
params.support_enabled = true;
params.support_overhang_angle = 45;  // degrees

std::vector<LayerSlice> layers = engine.slice_mesh(mesh, params);
```

#### Layer Slice Data Structure
```cpp
struct LayerSlice {
    int layer_number;
    double z_height;
    
    // Geometry data
    std::vector<Polygon> perimeters;
    std::vector<Polygon> infill_regions;
    std::vector<Line> infill_lines;
    std::vector<Polygon> support_regions;
    
    // Statistics
    double layer_time_estimate;
    double material_usage;
    int move_count;
};
```

### Toolpath Generation

```cpp
#include "algorithms/toolpath/critical_zone_optimizer.hpp"

using namespace turbo_snail::algorithms;

CriticalZoneOptimizer optimizer;
std::vector<Toolpath> optimized_paths = optimizer.optimize_layer(layer_slice);

for (const auto& path : optimized_paths) {
    std::cout << "Path type: " << path.type_name() << std::endl;
    std::cout << "Speed: " << path.print_speed << " mm/s" << std::endl;
}
```

## Configuration API

### Print Configuration

#### PrintConfig Class
```cpp
#include "core/config/print_config.hpp"

using namespace turbo_snail::config;

PrintConfig config;

// Layer settings
config.set_layer_height(0.2);
config.set_first_layer_height(0.3);
config.set_layer_count_auto(mesh.bounds);

// Speed settings  
config.set_print_speed(50.0);           // mm/s
config.set_travel_speed(150.0);         // mm/s
config.set_first_layer_speed(20.0);     // mm/s

// Temperature settings
config.set_nozzle_temperature(210);     // °C
config.set_bed_temperature(60);         // °C

// Material settings
config.set_filament_diameter(1.75);     // mm
config.set_extrusion_multiplier(1.0);

// Validate configuration
if (config.validate()) {
    std::cout << "Configuration is valid" << std::endl;
} else {
    for (const auto& error : config.get_validation_errors()) {
        std::cout << "Error: " << error << std::endl;
    }
}
```

### Quality Presets

#### Preset Management
```cpp
#include "core/config/quality_preset.hpp"

QualityPresetManager preset_manager;

// Load built-in presets
preset_manager.load_builtin_presets();

// Get available presets
auto presets = preset_manager.get_available_presets();
for (const auto& preset : presets) {
    std::cout << "Preset: " << preset.name << std::endl;
    std::cout << "Layer height: " << preset.layer_height << "mm" << std::endl;
}

// Apply preset to configuration
auto config = preset_manager.apply_preset("PLA Standard", base_config);
```

#### Custom Preset Creation
```cpp
QualityPreset custom_preset;
custom_preset.name = "High Detail Miniature";
custom_preset.layer_height = 0.1;
custom_preset.infill_density = 0.1;
custom_preset.perimeter_count = 4;
custom_preset.print_speed = 30.0;

preset_manager.save_custom_preset(custom_preset);
```

### Material Profiles

```cpp
#include "core/config/material_profile.hpp"

MaterialProfileManager material_manager;

// Load material from profile
MaterialProfile pla_profile = material_manager.load_profile("PLA_Generic");

std::cout << "Material: " << pla_profile.name << std::endl;
std::cout << "Print temp: " << pla_profile.print_temperature << "°C" << std::endl;
std::cout << "Retraction: " << pla_profile.retraction_distance << "mm" << std::endl;

// Apply to print configuration
config.apply_material_profile(pla_profile);
```

### Printer Profiles

```cpp
#include "core/config/printer_profile.hpp"

PrinterProfileManager printer_manager;

// Create printer profile
PrinterProfile custom_printer;
custom_printer.name = "Custom Printer";
custom_printer.build_volume = {220, 220, 250}; // X, Y, Z in mm
custom_printer.nozzle_diameter = 0.4;          // mm
custom_printer.has_heated_bed = true;
custom_printer.max_temperature = 260;          // °C

printer_manager.save_profile(custom_printer);

// Load and apply profile
auto printer = printer_manager.load_profile("Bambu_P1S");
config.apply_printer_profile(printer);
```

## GPU Acceleration API

### GPU Slicer

The GPU acceleration system provides significant performance improvements for complex models.

```cpp
#include "gpu/gpu_slicer.hpp"

using namespace turbo_snail::gpu;

// Initialize GPU context
GPUSlicer gpu_slicer;

if (gpu_slicer.initialize()) {
    std::cout << "GPU acceleration available" << std::endl;
    
    // Query GPU capabilities
    auto devices = gpu_slicer.get_available_devices();
    for (const auto& device : devices) {
        std::cout << "Device: " << device.name << std::endl;
        std::cout << "Memory: " << device.memory_mb << " MB" << std::endl;
        std::cout << "Compute units: " << device.compute_units << std::endl;
    }
    
    // Select best device
    gpu_slicer.select_device(0);
    
    // Perform GPU-accelerated slicing
    auto layers = gpu_slicer.slice_mesh_gpu(mesh, slicing_params);
    
} else {
    std::cout << "GPU acceleration not available, using CPU" << std::endl;
}
```

#### GPU Memory Management
```cpp
// Check memory requirements
size_t required_memory = gpu_slicer.estimate_memory_usage(mesh);
if (required_memory > gpu_slicer.get_available_memory()) {
    std::cout << "Model too large for GPU memory" << std::endl;
    // Fall back to CPU or use chunked processing
}

// Enable memory optimization
GPUSlicingParams gpu_params;
gpu_params.enable_memory_optimization = true;
gpu_params.chunk_size = 1000000; // Process in 1M triangle chunks

auto layers = gpu_slicer.slice_mesh_gpu(mesh, slicing_params, gpu_params);
```

## Printer Integration API

### Bambu Lab Integration

#### Connection Management
```cpp
#include "printer/bambu_printer.hpp"

using namespace turbo_snail::printer;

BambuPrinter printer;

// Discover printers on network
auto discovered = printer.discover_printers();
for (const auto& device : discovered) {
    std::cout << "Found: " << device.name 
              << " at " << device.ip_address << std::endl;
}

// Connect to printer
if (printer.connect("192.168.1.100", "access_code_123456")) {
    std::cout << "Connected successfully" << std::endl;
    
    // Get printer status
    PrinterStatus status = printer.get_status();
    std::cout << "Status: " << status.state_text << std::endl;
    std::cout << "Progress: " << status.print_progress << "%" << std::endl;
    std::cout << "Nozzle temp: " << status.nozzle_temperature << "°C" << std::endl;
}
```

#### File Upload and Printing
```cpp
// Upload G-code file
printer.set_upload_progress_callback([](double progress) {
    std::cout << "Upload: " << (progress * 100) << "%" << std::endl;
});

if (printer.upload_gcode("output.gcode", "test_print.gcode")) {
    std::cout << "File uploaded successfully" << std::endl;
    
    // Start print job
    if (printer.start_print("test_print.gcode")) {
        std::cout << "Print started" << std::endl;
    }
}
```

#### Real-time Monitoring
```cpp
// Set up status monitoring
printer.set_status_callback([](const PrinterStatus& status) {
    std::cout << "Print progress: " << status.print_progress << "%" << std::endl;
    if (status.has_error) {
        std::cout << "Error: " << status.error_message << std::endl;
    }
});

// Enable live monitoring
printer.enable_live_monitoring(true);
```

### Generic Printer Support

```cpp
#include "printer/generic_printer.hpp"

GenericPrinter generic_printer;

// Configure for custom printer
PrinterConfiguration config;
config.connection_type = ConnectionType::SERIAL;
config.port = "COM3";
config.baud_rate = 115200;
config.command_protocol = CommandProtocol::MARLIN;

if (generic_printer.configure(config)) {
    // Send basic commands
    generic_printer.send_command("G28"); // Home all axes
    generic_printer.send_command("M104 S200"); // Set nozzle temperature
    
    // Upload via SD card
    generic_printer.prepare_sd_card_print("output.gcode");
}
```

## AI Optimization API

### Orientation Optimizer

```cpp
#include "core/ai/orientation_optimizer.hpp"

using namespace turbo_snail::ai;

OrientationOptimizer optimizer;

// Set optimization parameters
OptimizationParams params;
params.mode = OptimizationMode::BALANCED;
params.max_iterations = 100;
params.population_size = 50;
params.mutation_rate = 0.1;

// Run optimization
OrientationResult result = optimizer.optimize_orientation(mesh, params);

if (result.success) {
    std::cout << "Optimal rotation found:" << std::endl;
    std::cout << "X: " << result.rotation.x << "°" << std::endl;
    std::cout << "Y: " << result.rotation.y << "°" << std::endl;
    std::cout << "Z: " << result.rotation.z << "°" << std::endl;
    
    std::cout << "Expected improvements:" << std::endl;
    std::cout << "Print time: " << result.time_improvement << "%" << std::endl;
    std::cout << "Support volume: " << result.support_reduction << "%" << std::endl;
    std::cout << "Surface quality: " << result.quality_score << "/10" << std::endl;
    
    // Apply the optimization
    mesh.rotate(result.rotation);
}
```

#### Custom Optimization Objectives
```cpp
// Define custom optimization function
auto custom_objective = [](const Mesh& mesh, const Rotation& rotation) -> double {
    // Custom scoring logic
    double support_penalty = calculate_support_volume(mesh, rotation) * 0.3;
    double time_penalty = estimate_print_time(mesh, rotation) * 0.4;
    double quality_bonus = estimate_surface_quality(mesh, rotation) * 0.3;
    
    return quality_bonus - support_penalty - time_penalty;
};

optimizer.set_custom_objective(custom_objective);
```

## Examples

### Complete Slicing Workflow

```cpp
#include "turbo_snail.hpp" // Main header

using namespace turbo_snail;

int main() {
    try {
        // 1. Load model
        io::MultiFormatLoader loader;
        io::LoadingParameters load_params;
        load_params.repair_mesh = true;
        load_params.use_parallel_loading = true;
        
        auto model = loader.load_model("input.stl", load_params);
        if (!model.is_valid()) {
            std::cerr << "Failed to load model" << std::endl;
            return 1;
        }
        
        // 2. Configure print settings
        config::PrintConfig print_config;
        config::QualityPresetManager preset_manager;
        preset_manager.load_builtin_presets();
        
        print_config = preset_manager.apply_preset("PLA Standard", print_config);
        print_config.set_layer_height(0.2);
        print_config.set_infill_density(0.15);
        
        // 3. Apply AI optimization
        ai::OrientationOptimizer ai_optimizer;
        ai::OptimizationParams ai_params;
        ai_params.mode = ai::OptimizationMode::BALANCED;
        
        auto orientation_result = ai_optimizer.optimize_orientation(model.mesh, ai_params);
        if (orientation_result.success) {
            model.mesh.rotate(orientation_result.rotation);
        }
        
        // 4. Slice the model
        slicing::SlicingEngine slicer;
        slicing::SlicingParameters slice_params = print_config.to_slicing_params();
        
        auto layers = slicer.slice_mesh(model.mesh, slice_params);
        
        // 5. Generate G-code
        output::GCodeGenerator gcode_gen;
        gcode_gen.configure(print_config);
        
        auto gcode = gcode_gen.generate(layers);
        gcode_gen.save_to_file(gcode, "output.gcode");
        
        // 6. Send to printer (optional)
        printer::BambuPrinter bambu_printer;
        if (bambu_printer.connect("192.168.1.100", "access_code")) {
            bambu_printer.upload_gcode("output.gcode", "my_print.gcode");
            bambu_printer.start_print("my_print.gcode");
        }
        
        std::cout << "Slicing completed successfully!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
```

### Batch Processing Example

```cpp
#include "turbo_snail.hpp"

void process_multiple_models(const std::vector<std::string>& filenames) {
    io::MultiFormatLoader loader;
    slicing::SlicingEngine slicer;
    output::GCodeGenerator gcode_gen;
    
    // Configure once
    config::PrintConfig base_config;
    base_config.set_layer_height(0.2);
    base_config.set_infill_density(0.15);
    
    for (const auto& filename : filenames) {
        try {
            // Load model
            auto model = loader.load_model(filename);
            if (!model.is_valid()) continue;
            
            // Generate output filename
            std::string output_file = filename.substr(0, filename.find_last_of('.')) + ".gcode";
            
            // Slice and generate G-code
            auto layers = slicer.slice_mesh(model.mesh, base_config.to_slicing_params());
            auto gcode = gcode_gen.generate(layers);
            gcode_gen.save_to_file(gcode, output_file);
            
            std::cout << "Processed: " << filename << " -> " << output_file << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to process " << filename << ": " << e.what() << std::endl;
        }
    }
}
```

### Custom GUI Integration

```cpp
#include "turbo_snail.hpp"
#include "gui/imgui/model_viewer_3d.hpp"

class CustomSlicerGUI {
private:
    gui::ModelViewer3D model_viewer_;
    io::MultiFormatLoader loader_;
    io::LoadedModel current_model_;
    config::PrintConfig print_config_;
    
public:
    void render_main_window() {
        // File loading section
        if (ImGui::Button("Load Model")) {
            // Open file dialog and load model
            std::string filename = open_file_dialog();
            if (!filename.empty()) {
                current_model_ = loader_.load_model(filename);
                if (current_model_.is_valid()) {
                    model_viewer_.load_mesh(current_model_.mesh);
                }
            }
        }
        
        // Settings section
        ImGui::Separator();
        float layer_height = print_config_.get_layer_height();
        if (ImGui::SliderFloat("Layer Height", &layer_height, 0.05f, 0.4f, "%.2f mm")) {
            print_config_.set_layer_height(layer_height);
        }
        
        float infill = print_config_.get_infill_density();
        if (ImGui::SliderFloat("Infill", &infill, 0.0f, 1.0f, "%.0f%%")) {
            print_config_.set_infill_density(infill);
        }
        
        // 3D viewer
        ImGui::Separator();
        model_viewer_.render();
        
        // Slice button
        if (ImGui::Button("Slice") && current_model_.is_valid()) {
            slice_current_model();
        }
    }
    
private:
    void slice_current_model() {
        slicing::SlicingEngine slicer;
        auto layers = slicer.slice_mesh(current_model_.mesh, print_config_.to_slicing_params());
        
        output::GCodeGenerator gcode_gen;
        auto gcode = gcode_gen.generate(layers);
        gcode_gen.save_to_file(gcode, "output.gcode");
        
        // Show success message
        ImGui::OpenPopup("Slicing Complete");
    }
};
```

## Error Handling

### Exception Types

TurboSnail uses a hierarchy of exception types for different error categories:

```cpp
namespace turbo_snail {

// Base exception class
class TurboSnailException : public std::exception {
public:
    explicit TurboSnailException(const std::string& message);
    const char* what() const noexcept override;
    virtual int error_code() const { return 0; }
};

// File I/O errors
class FileIOException : public TurboSnailException {
public:
    enum ErrorCode { FILE_NOT_FOUND, PERMISSION_DENIED, CORRUPTED_FILE, UNSUPPORTED_FORMAT };
    FileIOException(ErrorCode code, const std::string& filename);
    int error_code() const override { return static_cast<int>(code_); }
private:
    ErrorCode code_;
    std::string filename_;
};

// Mesh processing errors  
class MeshException : public TurboSnailException {
public:
    enum ErrorCode { INVALID_MESH, NON_MANIFOLD, DEGENERATE_TRIANGLES, MEMORY_LIMIT };
    MeshException(ErrorCode code, const std::string& details);
};

// GPU errors
class GPUException : public TurboSnailException {
public:
    enum ErrorCode { NO_GPU_AVAILABLE, INSUFFICIENT_MEMORY, DRIVER_ERROR, COMPUTE_ERROR };
    GPUException(ErrorCode code, const std::string& details);
};

// Printer communication errors
class PrinterException : public TurboSnailException {
public:
    enum ErrorCode { CONNECTION_FAILED, AUTHENTICATION_ERROR, TRANSFER_ERROR, PRINTER_ERROR };
    PrinterException(ErrorCode code, const std::string& printer_id);
};

}
```

### Error Handling Patterns

```cpp
// Pattern 1: Try-catch with specific handling
try {
    auto model = loader.load_model("model.stl");
    auto layers = slicer.slice_mesh(model.mesh, params);
} catch (const FileIOException& e) {
    if (e.error_code() == FileIOException::FILE_NOT_FOUND) {
        std::cerr << "Model file not found" << std::endl;
    } else {
        std::cerr << "File error: " << e.what() << std::endl;
    }
} catch (const MeshException& e) {
    std::cerr << "Mesh processing error: " << e.what() << std::endl;
} catch (const TurboSnailException& e) {
    std::cerr << "TurboSnail error: " << e.what() << std::endl;
}

// Pattern 2: Result-based error handling (no exceptions)
namespace turbo_snail {
template<typename T>
class Result {
public:
    static Result success(T value) { return Result(std::move(value)); }
    static Result error(const std::string& message) { return Result(message); }
    
    bool is_success() const { return has_value_; }
    bool is_error() const { return !has_value_; }
    
    const T& value() const { return value_; }
    const std::string& error() const { return error_message_; }
    
private:
    bool has_value_;
    T value_;
    std::string error_message_;
};
}

// Usage with Result type
Result<LoadedModel> load_result = loader.try_load_model("model.stl");
if (load_result.is_success()) {
    process_model(load_result.value());
} else {
    std::cerr << "Loading failed: " << load_result.error() << std::endl;
}
```

### Logging and Diagnostics

```cpp
#include "utils/logging.hpp"

using namespace turbo_snail::utils;

// Configure logging
Logger::set_level(LogLevel::INFO);
Logger::set_output_file("turbosnail.log");

// Use logging in your code
TURBO_LOG_INFO("Starting slicing process");
TURBO_LOG_DEBUG("Processing layer {}", layer_number);
TURBO_LOG_WARNING("Large model detected, may require more memory");
TURBO_LOG_ERROR("Failed to connect to printer: {}", error_message);

// Performance logging
{
    PerformanceTimer timer("mesh_loading");
    auto model = loader.load_model("large_model.stl");
    // Timer automatically logs duration when destroyed
}
```

---

*This API documentation is for TurboSnail v1.0. For the latest updates and examples, visit the official documentation website.*