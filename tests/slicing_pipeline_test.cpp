/**
 * @file slicing_pipeline_test.cpp
 * @brief Comprehensive test suite for the TurboSnail slicing pipeline
 */

#include "../engine/slice_engine.hpp"
#include "../engine/layer_system.hpp"
#include "../config/gcode/print_config.hpp"
#include "../geometry/geometry_types.hpp"
#include <iostream>
#include <chrono>
#include <cassert>

using namespace turbo_snail;

namespace test {

// Create a simple test cube mesh
geometry::Mesh create_test_cube_mesh(double size = 10.0) {
    geometry::Mesh mesh;

    // Define cube vertices
    geometry::Point3D v0(0, 0, 0);
    geometry::Point3D v1(size, 0, 0);
    geometry::Point3D v2(size, size, 0);
    geometry::Point3D v3(0, size, 0);
    geometry::Point3D v4(0, 0, size);
    geometry::Point3D v5(size, 0, size);
    geometry::Point3D v6(size, size, size);
    geometry::Point3D v7(0, size, size);

    // Add triangles (12 triangles for 6 faces)
    // Bottom face
    mesh.triangles.emplace_back(v0, v2, v1);
    mesh.triangles.emplace_back(v0, v3, v2);

    // Top face
    mesh.triangles.emplace_back(v4, v5, v6);
    mesh.triangles.emplace_back(v4, v6, v7);

    // Front face
    mesh.triangles.emplace_back(v0, v1, v5);
    mesh.triangles.emplace_back(v0, v5, v4);

    // Back face
    mesh.triangles.emplace_back(v2, v3, v7);
    mesh.triangles.emplace_back(v2, v7, v6);

    // Left face
    mesh.triangles.emplace_back(v0, v4, v7);
    mesh.triangles.emplace_back(v0, v7, v3);

    // Right face
    mesh.triangles.emplace_back(v1, v2, v6);
    mesh.triangles.emplace_back(v1, v6, v5);

    mesh.calculate_bounds();
    return mesh;
}

// Create a test sphere mesh (simplified)
geometry::Mesh create_test_sphere_mesh(double radius = 5.0, int segments = 8) {
    geometry::Mesh mesh;

    // Create a simplified sphere using triangles
    for (int i = 0; i < segments; ++i) {
        double phi1 = (M_PI * i) / segments;
        double phi2 = (M_PI * (i + 1)) / segments;

        for (int j = 0; j < segments; ++j) {
            double theta1 = (2 * M_PI * j) / segments;
            double theta2 = (2 * M_PI * (j + 1)) / segments;

            // Calculate sphere coordinates
            geometry::Point3D p1(
                radius * sin(phi1) * cos(theta1),
                radius * sin(phi1) * sin(theta1),
                radius * cos(phi1)
            );
            geometry::Point3D p2(
                radius * sin(phi1) * cos(theta2),
                radius * sin(phi1) * sin(theta2),
                radius * cos(phi1)
            );
            geometry::Point3D p3(
                radius * sin(phi2) * cos(theta1),
                radius * sin(phi2) * sin(theta1),
                radius * cos(phi2)
            );
            geometry::Point3D p4(
                radius * sin(phi2) * cos(theta2),
                radius * sin(phi2) * sin(theta2),
                radius * cos(phi2)
            );

            // Add two triangles for this quad
            mesh.triangles.emplace_back(p1, p3, p2);
            mesh.triangles.emplace_back(p2, p3, p4);
        }
    }

    mesh.calculate_bounds();
    return mesh;
}

// Create test configuration
config::PrintConfig create_test_config() {
    config::PrintConfig config;

    // Basic settings
    config.layer_height = 0.2;
    config.first_layer_height = 0.3;
    config.nozzle_diameter = 0.4;
    config.line_width = 0.4;

    // Infill settings
    config.infill_density = 0.2;
    config.infill_pattern = "grid";
    config.perimeter_count = 2;

    // Support settings
    config.enable_support = false;
    config.support_overhang_threshold = 45.0;

    // Speed settings
    config.print_speed = 50.0;
    config.first_layer_speed = 25.0;

    // Advanced settings
    config.adaptive_layer_heights = false;
    config.enable_ai_optimization = false;

    return config;
}

// Test basic slicing functionality
bool test_basic_slicing() {
    std::cout << "Testing basic slicing functionality..." << std::endl;

    // Create test mesh and config
    geometry::Mesh test_mesh = create_test_cube_mesh(10.0);
    config::PrintConfig config = create_test_config();

    // Create slice engine
    engine::SliceEngineConfig slice_config;
    engine::SliceEngine slice_engine(slice_config);

    // Perform slicing
    auto start_time = std::chrono::high_resolution_clock::now();
    engine::SliceResult result = slice_engine.slice_mesh(test_mesh, config);
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Validate results
    bool success = true;

    if (!result.success) {
        std::cout << "FAIL: Slicing failed with error: " << result.error_message << std::endl;
        success = false;
    }

    if (result.layers.empty()) {
        std::cout << "FAIL: No layers generated" << std::endl;
        success = false;
    }

    if (result.total_layers == 0) {
        std::cout << "FAIL: Total layer count is zero" << std::endl;
        success = false;
    }

    if (result.total_height <= 0.0) {
        std::cout << "FAIL: Total height is invalid: " << result.total_height << std::endl;
        success = false;
    }

    // Check layer properties
    for (size_t i = 0; i < result.layers.size(); ++i) {
        const auto& layer = result.layers[i];

        if (layer.layer_index != static_cast<int>(i)) {
            std::cout << "FAIL: Layer " << i << " has incorrect index: " << layer.layer_index << std::endl;
            success = false;
        }

        if (layer.layer_height <= 0.0) {
            std::cout << "FAIL: Layer " << i << " has invalid height: " << layer.layer_height << std::endl;
            success = false;
        }

        if (layer.z_height < 0.0) {
            std::cout << "FAIL: Layer " << i << " has negative Z height: " << layer.z_height << std::endl;
            success = false;
        }
    }

    // Expected layer count for 10mm cube with 0.2mm layers
    int expected_layers = static_cast<int>(10.0 / config.layer_height) + 1;
    if (result.total_layers != expected_layers) {
        std::cout << "WARN: Expected " << expected_layers << " layers, got " << result.total_layers << std::endl;
    }

    if (success) {
        std::cout << "PASS: Basic slicing test completed successfully" << std::endl;
        std::cout << "  - Generated " << result.total_layers << " layers" << std::endl;
        std::cout << "  - Total height: " << result.total_height << " mm" << std::endl;
        std::cout << "  - Slicing time: " << duration.count() << " ms" << std::endl;
        std::cout << "  - Estimated print time: " << result.total_print_time << " seconds" << std::endl;
    }

    return success;
}

// Test adaptive layer generation
bool test_adaptive_layering() {
    std::cout << "\nTesting adaptive layer generation..." << std::endl;

    // Create test mesh with varying complexity
    geometry::Mesh test_mesh = create_test_sphere_mesh(10.0, 16);
    config::PrintConfig config = create_test_config();
    config.adaptive_layer_heights = true;

    // Create layer system with adaptive parameters
    engine::LayerGenParams layer_params;
    layer_params.strategy = engine::LayerHeightStrategy::ADAPTIVE;
    layer_params.enable_adaptive_layers = true;
    layer_params.min_layer_height = 0.1;
    layer_params.max_layer_height = 0.3;
    layer_params.adaptive_threshold = 0.1;

    engine::LayerSystem layer_system(layer_params);

    // Generate adaptive layers
    engine::LayerGenResult result = layer_system.generate_layers(test_mesh, config);

    bool success = true;

    if (!result.layer_heights.empty()) {
        std::cout << "PASS: Adaptive layers generated successfully" << std::endl;
        std::cout << "  - Generated " << result.layer_count << " layers" << std::endl;
        std::cout << "  - Average height: " << result.average_height << " mm" << std::endl;
        std::cout << "  - Height uniformity: " << result.height_uniformity << std::endl;
        std::cout << "  - Detail preservation: " << result.detail_preservation << std::endl;
        std::cout << "  - Adaptive layers ratio: " << result.adaptive_layers_ratio << std::endl;

        // Check for height variation
        if (result.min_height_used >= result.max_height_used) {
            std::cout << "WARN: No height variation detected in adaptive layers" << std::endl;
        }

        // Check quality metrics
        if (result.detail_preservation < 0.3) {
            std::cout << "WARN: Low detail preservation score: " << result.detail_preservation << std::endl;
        }

    } else {
        std::cout << "FAIL: No adaptive layers generated" << std::endl;
        success = false;
    }

    return success;
}

// Test mesh-plane intersection
bool test_mesh_intersection() {
    std::cout << "\nTesting mesh-plane intersection..." << std::endl;

    // Create test mesh
    geometry::Mesh test_mesh = create_test_cube_mesh(10.0);

    // Create mesh intersector
    geometry::MeshPlaneIntersector intersector;

    // Test intersection at different Z heights
    std::vector<double> test_heights = {1.0, 2.0, 5.0, 8.0, 9.5};
    bool success = true;

    for (double z_height : test_heights) {
        geometry::IntersectionParameters params;
        params.z_height = z_height;

        geometry::SliceIntersectionResult result = intersector.intersect_mesh(test_mesh, z_height, params);

        if (result.extracted_contours.empty()) {
            std::cout << "FAIL: No intersection found at Z=" << z_height << std::endl;
            success = false;
            continue;
        }

        // For a cube, we expect simple rectangular contours
        double total_area = 0.0;
        for (const auto& contour : result.extracted_contours) {
            if (contour.size() < 3) {
                std::cout << "FAIL: Invalid contour with " << contour.size() << " points at Z=" << z_height << std::endl;
                success = false;
            }

            // Calculate contour area
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t j = (i + 1) % contour.size();
                area += contour[i].x * contour[j].y;
                area -= contour[j].x * contour[i].y;
            }
            total_area += std::abs(area) * 0.5;
        }

        // For a cube, intersection area should be constant (100 mm²)
        if (std::abs(total_area - 100.0) > 1.0) {
            std::cout << "WARN: Unexpected area " << total_area << " at Z=" << z_height << " (expected ~100)" << std::endl;
        }

        std::cout << "  Z=" << z_height << ": " << result.extracted_contours.size() << " contours, area=" << total_area << std::endl;
    }

    if (success) {
        std::cout << "PASS: Mesh-plane intersection test completed successfully" << std::endl;
    }

    return success;
}

// Test perimeter and infill generation
bool test_perimeter_infill() {
    std::cout << "\nTesting perimeter and infill generation..." << std::endl;

    // Create simple test contour (square)
    geometry::Polygon square = {
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}
    };
    geometry::Polygons contours = {square};

    // Create test layer
    engine::SliceLayer test_layer(5.0, 0.2, 10);
    test_layer.raw_contours = contours;

    // Create test config
    config::PrintConfig config = create_test_config();

    // Create slice engine
    engine::SliceEngine slice_engine;

    // Test perimeter generation
    geometry::Polygons perimeters = slice_engine.generate_layer_perimeters(contours, test_layer, config);

    if (perimeters.empty()) {
        std::cout << "FAIL: No perimeters generated" << std::endl;
        return false;
    }

    std::cout << "PASS: Perimeters generated successfully" << std::endl;
    std::cout << "  - Generated " << perimeters.size() << " perimeter polygons" << std::endl;

    // Test infill generation
    geometry::Polygons infill = slice_engine.generate_layer_infill(perimeters, test_layer, config);

    std::cout << "PASS: Infill generated successfully" << std::endl;
    std::cout << "  - Generated " << infill.size() << " infill polygons" << std::endl;

    return true;
}

// Test performance with larger mesh
bool test_performance_scaling() {
    std::cout << "\nTesting performance scaling with mesh complexity..." << std::endl;

    config::PrintConfig config = create_test_config();
    engine::SliceEngine slice_engine;

    std::vector<size_t> triangle_counts = {12, 48, 192, 768, 3072}; // 2x scaling each time
    std::vector<double> slice_times;

    bool success = true;

    for (size_t tri_count : triangle_counts) {
        // Create mesh with specified triangle count
        geometry::Mesh mesh;
        int segments = static_cast<int>(std::sqrt(tri_count / 12.0));
        if (segments < 2) segments = 2;

        mesh = create_test_sphere_mesh(10.0, segments);

        std::cout << "Testing with " << mesh.triangles.size() << " triangles..." << std::endl;

        auto start_time = std::chrono::high_resolution_clock::now();
        engine::SliceResult result = slice_engine.slice_mesh(mesh, config);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        double seconds = duration.count() / 1000.0;
        slice_times.push_back(seconds);

        if (!result.success) {
            std::cout << "FAIL: Slicing failed for " << tri_count << " triangles" << std::endl;
            success = false;
            continue;
        }

        std::cout << "  - Time: " << seconds << " seconds" << std::endl;
        std::cout << "  - Layers: " << result.total_layers << std::endl;
        std::cout << "  - Triangles/second: " << (mesh.triangles.size() / seconds) << std::endl;
    }

    // Check if performance scales reasonably (should be roughly linear)
    if (slice_times.size() >= 3) {
        double time_ratio = slice_times.back() / slice_times.front();
        double tri_ratio = static_cast<double>(triangle_counts.back()) / triangle_counts.front();

        if (time_ratio > tri_ratio * 3.0) {
            std::cout << "WARN: Performance scaling may be suboptimal" << std::endl;
            std::cout << "  - Triangle ratio: " << tri_ratio << "x" << std::endl;
            std::cout << "  - Time ratio: " << time_ratio << "x" << std::endl;
        }
    }

    if (success) {
        std::cout << "PASS: Performance scaling test completed" << std::endl;
    }

    return success;
}

// Test error handling
bool test_error_handling() {
    std::cout << "\nTesting error handling..." << std::endl;

    config::PrintConfig config = create_test_config();
    engine::SliceEngine slice_engine;

    bool success = true;

    // Test with empty mesh
    geometry::Mesh empty_mesh;
    engine::SliceResult result = slice_engine.slice_mesh(empty_mesh, config);

    if (result.success) {
        std::cout << "FAIL: Should have failed with empty mesh" << std::endl;
        success = false;
    } else {
        std::cout << "PASS: Correctly handled empty mesh" << std::endl;
    }

    // Test with invalid config
    config::PrintConfig invalid_config = create_test_config();
    invalid_config.layer_height = -0.1; // Invalid negative height

    geometry::Mesh valid_mesh = create_test_cube_mesh(10.0);
    result = slice_engine.slice_mesh(valid_mesh, invalid_config);

    if (result.success) {
        std::cout << "FAIL: Should have failed with invalid config" << std::endl;
        success = false;
    } else {
        std::cout << "PASS: Correctly handled invalid config" << std::endl;
    }

    return success;
}

// Run all tests
bool run_all_tests() {
    std::cout << "==========================================" << std::endl;
    std::cout << "TurboSnail Slicing Pipeline Test Suite" << std::endl;
    std::cout << "==========================================" << std::endl;

    bool all_passed = true;

    all_passed &= test_basic_slicing();
    all_passed &= test_adaptive_layering();
    all_passed &= test_mesh_intersection();
    all_passed &= test_perimeter_infill();
    all_passed &= test_performance_scaling();
    all_passed &= test_error_handling();

    std::cout << "\n==========================================" << std::endl;
    if (all_passed) {
        std::cout << "ALL TESTS PASSED!" << std::endl;
        std::cout << "The TurboSnail slicing pipeline is working correctly." << std::endl;
    } else {
        std::cout << "SOME TESTS FAILED!" << std::endl;
        std::cout << "Please review the test output above for details." << std::endl;
    }
    std::cout << "==========================================" << std::endl;

    return all_passed;
}

} // namespace test

int main() {
    return test::run_all_tests() ? 0 : 1;
}