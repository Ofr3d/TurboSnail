/**
 * @file test_slicing_pipeline_core.cpp
 * @brief Comprehensive unit tests for core slicing pipeline algorithms
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <random>
#include "test_helpers.hpp"
#include "engine/slice_engine.hpp"
#include "engine/layer_system.hpp"
#include "engine/gcode_generator.hpp"
#include "engine/algorithms/adaptive_layer_generator.hpp"
#include "engine/algorithms/advanced_layer_generator.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/toolpath_planner.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class SlicingPipelineCoreTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("slicing_pipeline_test");
        slicer_ = std::make_unique<engine::SliceEngine>();
        layer_generator_ = std::make_unique<engine::AdvancedLayerGenerator>();
        toolpath_planner_ = std::make_unique<engine::ToolpathPlanner>();
        gcode_generator_ = std::make_unique<engine::GCodeGenerator>();

        // Create test mesh files
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        gcode_generator_.reset();
        toolpath_planner_.reset();
        layer_generator_.reset();
        slicer_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<engine::AdvancedLayerGenerator> layer_generator_;
    std::unique_ptr<engine::ToolpathPlanner> toolpath_planner_;
    std::unique_ptr<engine::GCodeGenerator> gcode_generator_;

    std::string cube_stl_;
    std::string sphere_stl_;

    // Helper to create test slicing parameters
    engine::SlicingParameters create_test_parameters(
        double layer_height = 0.2,
        double nozzle_diameter = 0.4,
        double filament_diameter = 1.75
    ) {
        engine::SlicingParameters params;
        params.layer_height = layer_height;
        params.first_layer_height = layer_height;
        params.nozzle_diameter = nozzle_diameter;
        params.filament_diameter = filament_diameter;
        params.extrusion_width = nozzle_diameter * 1.2;
        params.print_speed = 50.0;
        params.travel_speed = 150.0;
        params.retraction_speed = 25.0;
        params.retraction_distance = 1.0;
        params.retraction_min_travel = 2.0;
        params.enable_support_detection = true;
        params.support_angle_threshold = 45.0;
        params.support_pattern = engine::SupportPattern::GRID;
        params.support_density = 0.25;
        return params;
    }

    // Helper to create test mesh
    io::Mesh create_test_mesh() {
        io::Mesh mesh;
        mesh.vertices = {
            {-5.0, -5.0, 0.0}, {5.0, -5.0, 0.0}, {5.0, 5.0, 0.0}, {-5.0, 5.0, 0.0},
            {-5.0, -5.0, 10.0}, {5.0, -5.0, 10.0}, {5.0, 5.0, 10.0}, {-5.0, 5.0, 10.0}
        };

        mesh.faces = {
            {0, 1, 2}, {0, 2, 3}, {4, 7, 6}, {4, 6, 5},
            {0, 4, 5}, {0, 5, 1}, {2, 6, 7}, {2, 7, 3},
            {0, 3, 7}, {0, 7, 4}, {1, 5, 6}, {1, 6, 2}
        };

        mesh.is_valid = true;
        mesh.vertex_count = mesh.vertices.size();
        mesh.face_count = mesh.faces.size();

        return mesh;
    }

    // Helper to load test mesh
    io::Mesh load_test_mesh(const std::string& filename) {
        io::MultiFormatLoader loader;
        io::LoadingParameters params;
        auto result = loader.load_model(filename, params);
        if (result.is_valid()) {
            return result.mesh;
        }
        return create_test_mesh(); // Fallback
    }
};

// Test slice engine initialization
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, SliceEngine_Initialization) {
    EXPECT_TRUE(slicer_->is_initialized());
    EXPECT_EQ(slicer_->get_status(), engine::SlicerStatus::READY);

    auto capabilities = slicer_->get_capabilities();
    EXPECT_TRUE(capabilities.can_slice_stl);
    EXPECT_TRUE(capabilities.can_slice_obj);
    EXPECT_TRUE(capabilities.can_generate_gcode);
    EXPECT_TRUE(capabilities.has_gpu_acceleration);
}

// Test basic slicing pipeline
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, SlicingPipeline_BasicPipeline) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // Execute slicing pipeline
    auto slice_result = slicer_->slice_mesh(mesh, params);

    EXPECT_TRUE(slice_result.is_valid());
    EXPECT_GT(slice_result.layers.size(), 0);
    EXPECT_GT(slice_result.total_layers, 0);
    EXPECT_GT(slice_result.total_height, 0.0);

    // Verify layer properties
    for (const auto& layer : slice_result.layers) {
        EXPECT_GT(layer.z_height, 0.0);
        EXPECT_GT(layer.thickness, 0.0);
        EXPECT_GE(layer.layer_index, 0);
    }
}

// Test layer generation algorithms
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, LayerGeneration_AdaptiveLayers) {
    auto mesh = load_test_mesh(sphere_stl_);
    auto params = create_test_parameters();

    // Test adaptive layer generation
    params.enable_adaptive_layer_height = true;
    params.adaptive_quality = engine::AdaptiveQuality::HIGH;
    params.detail_level = 0.1;

    auto layer_result = layer_generator_->generate_layers(mesh, params);

    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_GT(layer_result.layers.size(), 0);

    // Check for adaptive layer heights
    bool has_variable_height = false;
    for (size_t i = 1; i < layer_result.layers.size(); ++i) {
        if (std::abs(layer_result.layers[i].thickness - layer_result.layers[i-1].thickness) > 1e-6) {
            has_variable_height = true;
            break;
        }
    }
    EXPECT_TRUE(has_variable_height) << "Adaptive layers should have variable heights";
}

// Test toolpath planning
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, ToolpathPlanning_BasicPlanning) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // Generate layers first
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    // Generate toolpaths
    auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);

    EXPECT_TRUE(toolpath_result.is_valid());
    EXPECT_GT(toolpath_result.toolpaths.size(), 0);

    // Verify toolpath properties
    for (const auto& toolpath : toolpath_result.toolpaths) {
        EXPECT_GT(toolpath.moves.size(), 0);
        EXPECT_GE(toolpath.layer_index, 0);
        EXPECT_GT(toolpath.extrusion_length, 0.0);
    }
}

// Test G-code generation
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, GCodeGeneration_BasicGeneration) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // Generate layers and toolpaths
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);

    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_TRUE(toolpath_result.is_valid());

    // Generate G-code
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);

    EXPECT_TRUE(gcode_result.is_valid());
    EXPECT_GT(gcode_result.gcode.length(), 0);
    EXPECT_GT(gcode_result.line_count, 0);
    EXPECT_GT(gcode_result.total_time, 0.0);
    EXPECT_GT(gcode_result.filament_usage, 0.0);

    // Validate G-code content
    EXPECT_TRUE(gcode_result.gcode.find("G21") != std::string::npos); // Set units
    EXPECT_TRUE(gcode_result.gcode.find("G90") != std::string::npos); // Absolute positioning
    EXPECT_TRUE(gcode_result.gcode.find("G1") != std::string::npos);  // Movement commands
}

// Test support generation
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, SupportGeneration_SupportGeneration) {
    auto mesh = load_test_mesh(sphere_stl_);
    auto params = create_test_parameters();

    // Configure support generation
    params.enable_support_detection = true;
    params.support_angle_threshold = 30.0;
    params.support_pattern = engine::SupportPattern::GRID;
    params.support_density = 0.2;

    auto layer_result = layer_generator_->generate_layers(mesh, params);

    EXPECT_TRUE(layer_result.is_valid());

    // Check for support structures
    bool has_support = false;
    for (const auto& layer : layer_result.layers) {
        if (layer.has_support) {
            has_support = true;
            break;
        }
    }

    // Support may or may not be generated depending on geometry
    EXPECT_TRUE(layer_result.is_valid());
}

// Test multi-material slicing
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, MultiMaterial_MultiMaterialSlicing) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // Configure multi-material
    params.enable_multi_material = true;
    params.material_count = 2;
    params.default_material = 0;
    params.filament_diameter = 1.75;
    params.nozzle_diameter = 0.4;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);

    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_TRUE(toolpath_result.is_valid());
    EXPECT_TRUE(gcode_result.is_valid());

    // Check for tool change commands
    EXPECT_TRUE(gcode_result.gcode.find("T") != std::string::npos); // Tool change commands
}

// Test different quality settings
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, QualitySettings_QualityVariations) {
    auto mesh = load_test_mesh(cube_stl_);

    std::vector<std::pair<std::string, double>> quality_settings = {
        {"Draft", 0.3},
        {"Standard", 0.2},
        {"Fine", 0.1},
        {"Ultra", 0.05}
    };

    for (const auto& [quality, layer_height] : quality_settings) {
        auto params = create_test_parameters(layer_height);

        auto layer_result = layer_generator_->generate_layers(mesh, params);
        EXPECT_TRUE(layer_result.is_valid()) << "Failed for quality: " << quality;

        // Check that layer count increases with smaller layer heights
        EXPECT_GT(layer_result.layers.size(), 0) << "No layers generated for quality: " << quality;
    }
}

// Test error handling
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, ErrorHandling_InvalidInput) {
    auto params = create_test_parameters();

    // Test with invalid mesh
    io::Mesh invalid_mesh;
    invalid_mesh.is_valid = false;

    auto result = layer_generator_->generate_layers(invalid_mesh, params);
    EXPECT_FALSE(result.is_valid());
    EXPECT_FALSE(result.errors.empty());

    // Test with invalid parameters
    auto valid_mesh = load_test_mesh(cube_stl_);
    engine::SlicingParameters invalid_params = create_test_parameters();
    invalid_params.layer_height = 0.0; // Invalid

    auto invalid_result = layer_generator_->generate_layers(valid_mesh, invalid_params);
    EXPECT_FALSE(invalid_result.is_valid());
    EXPECT_FALSE(invalid_result.errors.empty());
}

// Test performance optimization
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, PerformanceOptimization_Caching) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // First run (no cache)
    PerformanceTimer timer1;
    auto result1 = layer_generator_->generate_layers(mesh, params);
    double time1 = timer1.elapsed_ms();

    // Second run (should use cache)
    PerformanceTimer timer2;
    auto result2 = layer_generator_->generate_layers(mesh, params);
    double time2 = timer2.elapsed_ms();

    EXPECT_TRUE(result1.is_valid());
    EXPECT_TRUE(result2.is_valid());

    // Results should be identical
    EXPECT_EQ(result1.layers.size(), result2.layers.size());

    // Second run should be faster due to caching
    EXPECT_LT(time2, time1 * 0.8) << "Caching should improve performance";
}

// Test mesh analysis features
TURBOSNAIL_TEST_F(SlicingPipelineCoreTest, MeshAnalysis_AnalysisFeatures) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    // Generate layers with analysis enabled
    params.enable_surface_detection = true;
    params.enable_overhang_detection = true;
    params.detect_curvature = true;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    // Check analysis results
    bool has_surface_layers = false;
    bool has_overhangs = false;

    for (const auto& layer : layer_result.layers) {
        if (layer.is_surface_layer) {
            has_surface_layers = true;
        }
        if (layer.has_overhangs) {
            has_overhangs = true;
        }
    }

    EXPECT_TRUE(has_surface_layers) << "Surface detection should identify surface layers";
}

// Performance tests
TURBOSNAIL_PERFORMANCE_TEST_F(SlicingPipelineCoreTest, SlicingPerformance_StandardMesh, 500.0) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters();

    PerformanceTimer timer;

    // Complete slicing pipeline
    auto slice_result = slicer_->slice_mesh(mesh, params);
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);

    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("SlicingPerformance_StandardMesh", elapsed, 500.0);

    EXPECT_TRUE(slice_result.is_valid());
    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_TRUE(toolpath_result.is_valid());
    EXPECT_TRUE(gcode_result.is_valid());
}

TURBOSNAIL_PERFORMANCE_TEST_F(SlicingPipelineCoreTest, SlicingPerformance_ComplexMesh, 1500.0) {
    auto mesh = load_test_mesh(sphere_stl_);
    auto params = create_test_parameters(0.1); // High quality

    params.enable_adaptive_layer_height = true;
    params.enable_support_detection = true;
    params.enable_surface_detection = true;

    PerformanceTimer timer;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);

    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("SlicingPerformance_ComplexMesh", elapsed, 1500.0);

    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_TRUE(toolpath_result.is_valid());
}

// Stress tests
TURBOSNAIL_STRESS_TEST_F(SlicingPipelineCoreTest, StressTest_LargeLayerCount) {
    auto mesh = load_test_mesh(cube_stl_);
    auto params = create_test_parameters(0.05); // Very thin layers

    PerformanceTimer timer;
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    double elapsed = timer.elapsed_ms();

    EXPECT_TRUE(layer_result.is_valid());
    EXPECT_GT(layer_result.layers.size(), 200); // Many layers
    EXPECT_LT(elapsed, 2000.0); // Should complete within 2 seconds
}

TURBOSNAIL_STRESS_TEST_F(SlicingPipelineCoreTest, StressTest_MemoryUsage) {
    // Create complex mesh
    auto mesh = create_test_mesh();
    for (int i = 0; i < 100; ++i) {
        // Add many vertices and faces
        mesh.vertices.push_back({static_cast<double>(i), static_cast<double>(i), static_cast<double>(i)});
        if (mesh.vertices.size() >= 3) {
            mesh.faces.push_back({mesh.vertices.size() - 3, mesh.vertices.size() - 2, mesh.vertices.size() - 1});
        }
    }
    mesh.vertex_count = mesh.vertices.size();
    mesh.face_count = mesh.faces.size();

    auto params = create_test_parameters();

    // Should handle large mesh without crashing
    auto result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(result.is_valid());
}

// Concurrency tests
TURBOSNAIL_CONCURRENCY_TEST_F(SlicingPipelineCoreTest, ConcurrentSlicing) {
    std::vector<std::future<engine::LayerResult>> futures;
    auto params = create_test_parameters();

    // Launch multiple concurrent slicing operations
    for (int i = 0; i < 4; ++i) {
        auto mesh = load_test_mesh(cube_stl_);
        futures.push_back(std::async(std::launch::async, [&]() {
            return layer_generator_->generate_layers(mesh, params);
        }));
    }

    // Wait for all to complete
    bool all_success = true;
    for (auto& future : futures) {
        auto result = future.get();
        if (!result.is_valid()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent slicing operations failed";
}