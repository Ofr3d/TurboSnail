/**
 * @file slicing_pipeline_example.cpp
 * @brief Example demonstrating how to use the TurboSnail slicing pipeline
 */

#include "../engine/slice_engine.hpp"
#include "../engine/layer_system.hpp"
#include "../config/gcode/print_config.hpp"
#include "../geometry/geometry_types.hpp"
#include <iostream>
#include <chrono>
#include <memory>

// Simple progress callback for demonstration
void progress_callback(double progress, const std::string& stage) {
    std::cout << "[" << std::fixed << std::setprecision(1) << (progress * 100.0) << "%] " << stage << std::endl;
}

// Create a simple test mesh (example)
turbo_snail::geometry::Mesh create_example_mesh() {
    turbo_snail::geometry::Mesh mesh;

    // Create a simple pyramid mesh
    using Point3D = turbo_snail::geometry::Point3D;

    // Base vertices
    Point3D base1(0, 0, 0);
    Point3D base2(10, 0, 0);
    Point3D base3(10, 10, 0);
    Point3D base4(0, 10, 0);

    // Apex vertex
    Point3D apex(5, 5, 10);

    // Base triangles
    mesh.triangles.emplace_back(base1, base3, base2);  // Bottom face 1
    mesh.triangles.emplace_back(base1, base4, base3);  // Bottom face 2

    // Side triangles
    mesh.triangles.emplace_back(base1, base2, apex);  // Front face
    mesh.triangles.emplace_back(base2, base3, apex);  // Right face
    mesh.triangles.emplace_back(base3, base4, apex);  // Back face
    mesh.triangles.emplace_back(base4, base1, apex);  // Left face

    mesh.calculate_bounds();
    return mesh;
}

// Create different print configurations
turbo_snail::config::PrintConfig create_quality_config() {
    turbo_snail::config::PrintConfig config;

    // High-quality settings
    config.layer_height = 0.1;
    config.first_layer_height = 0.15;
    config.nozzle_diameter = 0.4;
    config.line_width = 0.4;

    // More perimeters for quality
    config.perimeter_count = 3;
    config.infill_density = 0.25;
    config.infill_pattern = "honeycomb";

    // Support settings
    config.enable_support = true;
    config.support_overhang_threshold = 45.0;

    // Speed settings (slower for quality)
    config.print_speed = 40.0;
    config.first_layer_speed = 20.0;
    config.outer_perimeter_speed = 25.0;

    // Advanced features
    config.adaptive_layer_heights = true;
    config.enable_ai_optimization = false;

    return config;
}

turbo_snail::config::PrintConfig create_speed_config() {
    turbo_snail::config::PrintConfig config;

    // Fast settings
    config.layer_height = 0.3;
    config.first_layer_height = 0.4;
    config.nozzle_diameter = 0.6;
    config.line_width = 0.6;

    // Fewer perimeters for speed
    config.perimeter_count = 2;
    config.infill_density = 0.15;
    config.infill_pattern = "grid";

    // Minimal supports
    config.enable_support = false;

    // Faster speeds
    config.print_speed = 80.0;
    config.first_layer_speed = 30.0;

    // Disable advanced features
    config.adaptive_layer_heights = false;

    return config;
}

// Demonstrate basic slicing
void demonstrate_basic_slicing() {
    std::cout << "\n=== Basic Slicing Demonstration ===" << std::endl;

    // Create mesh and configuration
    turbo_snail::geometry::Mesh mesh = create_example_mesh();
    turbo_snail::config::PrintConfig config = create_quality_config();

    // Create slice engine with progress tracking
    turbo_snail::engine::SliceEngineConfig slice_config;
    slice_config.enable_progress_tracking = true;
    slice_config.use_parallel_processing = true;
    slice_config.enable_detailed_logging = true;

    turbo_snail::engine::SliceEngine slice_engine(slice_config);
    slice_engine.set_progress_callback(progress_callback);

    std::cout << "Starting slicing operation..." << std::endl;

    // Perform slicing
    auto start_time = std::chrono::high_resolution_clock::now();
    turbo_snail::engine::SliceResult result = slice_engine.slice_mesh(mesh, config);
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Display results
    std::cout << "\nSlicing completed!" << std::endl;
    std::cout << "Time: " << duration.count() << " ms" << std::endl;
    std::cout << "Success: " << (result.success ? "Yes" : "No") << std::endl;

    if (result.success) {
        std::cout << "Total layers: " << result.total_layers << std::endl;
        std::cout << "Total height: " << result.total_height << " mm" << std::endl;
        std::cout << "Estimated print time: " << result.total_print_time / 60.0 << " minutes" << std::endl;
        std::cout << "Estimated material usage: " << result.total_material_usage / 1000.0 << " cm³" << std::endl;

        // Show layer breakdown
        std::cout << "\nLayer breakdown:" << std::endl;
        for (size_t i = 0; i < std::min(result.layers.size(), size_t(5)); ++i) {
            const auto& layer = result.layers[i];
            std::cout << "Layer " << i << ": Z=" << layer.z_height << "mm, height=" << layer.layer_height << "mm";
            if (layer.has_support) {
                std::cout << " (with support)";
            }
            std::cout << std::endl;
        }

        if (result.layers.size() > 5) {
            std::cout << "... and " << (result.layers.size() - 5) << " more layers" << std::endl;
        }
    } else {
        std::cout << "Error: " << result.error_message << std::endl;
    }
}

// Demonstrate adaptive layering
void demonstrate_adaptive_layering() {
    std::cout << "\n=== Adaptive Layering Demonstration ===" << std::endl;

    // Create mesh with more complex geometry
    turbo_snail::geometry::Mesh mesh = create_example_mesh();
    turbo_snail::config::PrintConfig config = create_quality_config();
    config.adaptive_layer_heights = true;

    // Create layer system with adaptive parameters
    turbo_snail::engine::LayerGenParams layer_params;
    layer_params.strategy = turbo_snail::engine::LayerHeightStrategy::ADAPTIVE;
    layer_params.enable_adaptive_layers = true;
    layer_params.min_layer_height = 0.08;
    layer_params.max_layer_height = 0.25;
    layer_params.adaptive_threshold = 0.1;

    turbo_snail::engine::LayerSystem layer_system(layer_params);
    layer_system.set_progress_callback([](double progress) {
        std::cout << "[" << std::fixed << std::setprecision(1) << (progress * 100.0) << "%] Generating adaptive layers..." << std::endl;
    });

    std::cout << "Generating adaptive layer heights..." << std::endl;

    // Generate adaptive layers
    turbo_snail::engine::LayerGenResult layer_result = layer_system.generate_adaptive_layers(mesh, config);

    if (!layer_result.layer_heights.empty()) {
        std::cout << "Adaptive layer generation completed!" << std::endl;
        std::cout << "Total layers: " << layer_result.layer_count << std::endl;
        std::cout << "Average height: " << layer_result.average_height << " mm" << std::endl;
        std::cout << "Height range: " << layer_result.min_height_used << " - " << layer_result.max_height_used << " mm" << std::endl;
        std::cout << "Adaptive layers ratio: " << (layer_result.adaptive_layers_ratio * 100.0) << "%" << std::endl;
        std::cout << "Detail preservation: " << (layer_result.detail_preservation * 100.0) << "%" << std::endl;

        // Show height variation
        std::cout << "\nLayer height variation:" << std::endl;
        for (size_t i = 0; i < std::min(layer_result.layer_heights.size(), size_t(10)); ++i) {
            const auto& layer = layer_result.layer_heights[i];
            std::cout << "Layer " << i << ": " << layer.height << "mm";
            if (layer.is_adaptive) {
                std::cout << " (adaptive)";
            }
            if (layer.is_first_layer) {
                std::cout << " (first)";
            }
            std::cout << std::endl;
        }
    } else {
        std::cout << "Failed to generate adaptive layers" << std::endl;
    }
}

// Demonstrate different quality modes
void demonstrate_quality_modes() {
    std::cout << "\n=== Quality Modes Comparison ===" << std::endl;

    turbo_snail::geometry::Mesh mesh = create_example_mesh();

    // Test different configurations
    std::vector<std::pair<std::string, turbo_snail::config::PrintConfig>> configs = {
        {"Quality", create_quality_config()},
        {"Speed", create_speed_config()}
    };

    for (const auto& [name, config] : configs) {
        std::cout << "\nTesting " << name << " configuration..." << std::endl;

        // Create slice engine
        turbo_snail::engine::SliceEngine slice_engine;

        // Perform slicing
        auto start_time = std::chrono::high_resolution_clock::now();
        turbo_snail::engine::SliceResult result = slice_engine.slice_mesh(mesh, config);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        if (result.success) {
            std::cout << "  - Slicing time: " << duration.count() << " ms" << std::endl;
            std::cout << "  - Layers: " << result.total_layers << std::endl;
            std::cout << "  - Estimated print time: " << result.total_print_time / 60.0 << " minutes" << std::endl;
            std::cout << "  - Material usage: " << result.total_material_usage / 1000.0 << " cm³" << std::endl;
            std::cout << "  - Quality score: " << (result.geometric_accuracy * 100.0) << "%" << std::endl;
        } else {
            std::cout << "  - Failed: " << result.error_message << std::endl;
        }
    }
}

// Demonstrate mesh analysis
void demonstrate_mesh_analysis() {
    std::cout << "\n=== Mesh Analysis Demonstration ===" << std::endl;

    turbo_snail::geometry::Mesh mesh = create_example_mesh();
    turbo_snail::config::PrintConfig config = create_quality_config();

    // Create layer system for analysis
    turbo_snail::engine::LayerSystem layer_system;

    std::cout << "Analyzing mesh for optimal layering..." << std::endl;

    // Perform mesh analysis
    turbo_snail::engine::LayerAnalysis analysis = layer_system.analyze_mesh_for_layering(mesh, config);

    std::cout << "Mesh Analysis Results:" << std::endl;
    std::cout << "  - Mesh complexity: " << (analysis.detail_complexity * 100.0) << "%" << std::endl;
    std::cout << "  - Optimal layer height: " << analysis.optimal_height << " mm" << std::endl;
    std::cout << "  - Safe height range: " << analysis.min_safe_height << " - " << analysis.max_safe_height << " mm" << std::endl;
    std::cout << "  - Surface area ratio: " << (analysis.surface_area_ratio * 100.0) << "%" << std::endl;
    std::cout << "  - Overhang severity: " << (analysis.overhang_severity * 100.0) << "%" << std::endl;
    std::cout << "  - Requires adaptive layers: " << (analysis.requires_adaptive_height ? "Yes" : "No") << std::endl;
    std::cout << "  - Requires fine detail: " << (analysis.requires_fine_detail ? "Yes" : "No") << std::endl;

    // Estimate basic slicing parameters
    size_t estimated_layers = turbo_snail::engine::estimate_layer_count(mesh, config);
    double estimated_time = turbo_snail::engine::estimate_slice_time(mesh, config);
    double estimated_memory = turbo_snail::engine::estimate_memory_usage(mesh, config);

    std::cout << "\nSlicing Estimates:" << std::endl;
    std::cout << "  - Estimated layers: " << estimated_layers << std::endl;
    std::cout << "  - Estimated slice time: " << estimated_time << " seconds" << std::endl;
    std::cout << "  - Estimated memory usage: " << estimated_memory << " MB" << std::endl;
}

// Demonstrate error handling
void demonstrate_error_handling() {
    std::cout << "\n=== Error Handling Demonstration ===" << std::endl;

    turbo_snail::engine::SliceEngine slice_engine;
    turbo_snail::config::PrintConfig config = create_quality_config();

    // Test with empty mesh
    std::cout << "Testing with empty mesh..." << std::endl;
    turbo_snail::geometry::Mesh empty_mesh;
    turbo_snail::engine::SliceResult result = slice_engine.slice_mesh(empty_mesh, config);

    if (!result.success) {
        std::cout << "  ✓ Correctly detected empty mesh: " << result.error_message << std::endl;
    } else {
        std::cout << "  ✗ Failed to detect empty mesh" << std::endl;
    }

    // Test with invalid configuration
    std::cout << "\nTesting with invalid configuration..." << std::endl;
    turbo_snail::config::PrintConfig invalid_config = create_quality_config();
    invalid_config.layer_height = -0.1; // Invalid negative height

    turbo_snail::geometry::Mesh valid_mesh = create_example_mesh();
    result = slice_engine.slice_mesh(valid_mesh, invalid_config);

    if (!result.success) {
        std::cout << "  ✓ Correctly detected invalid config: " << result.error_message << std::endl;
    } else {
        std::cout << "  ✗ Failed to detect invalid config" << std::endl;
    }
}

int main() {
    std::cout << "TurboSnail Slicing Pipeline Example" << std::endl;
    std::cout << "=================================" << std::endl;

    try {
        demonstrate_basic_slicing();
        demonstrate_adaptive_layering();
        demonstrate_quality_modes();
        demonstrate_mesh_analysis();
        demonstrate_error_handling();

        std::cout << "\n=== Example Completed Successfully ===" << std::endl;
        std::cout << "This example demonstrated:" << std::endl;
        std::cout << "  • Basic slicing workflow" << std::endl;
        std::cout << "  • Adaptive layer generation" << std::endl;
        std::cout << "  • Quality vs speed trade-offs" << std::endl;
        std::cout << "  • Mesh analysis and optimization" << std::endl;
        std::cout << "  • Error handling and validation" << std::endl;

    } catch (const std::exception& e) {
        std::cout << "\nError: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}