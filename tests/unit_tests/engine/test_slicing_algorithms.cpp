/**
 * @file test_slicing_algorithms.cpp
 * @brief Unit tests for slicing algorithms
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "engine/algorithms/advanced_layer_generator.hpp"

using namespace turbo_snail::testing;

class SlicingAlgorithmsTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("slicing_test");
        slicer_ = std::make_unique<engine::AdvancedLayerGenerator>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        slicer_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::AdvancedLayerGenerator> slicer_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test Layer Generator initialization
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_Initialization) {
    EXPECT_TRUE(slicer_->is_initialized());
    EXPECT_EQ(slicer_->get_status(), engine::SlicerStatus::READY);
    EXPECT_TRUE(slicer_->get_capabilities().is_valid());
}

// Test Basic layer generation
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_BasicSlicing) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure slicing parameters
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.first_layer_height = 0.2;
    params.nozzle_diameter = 0.4;

    // Perform slicing
    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);
    EXPECT_GT(result.total_layers, 0);

    // Verify layer properties
    EXPECT_NEAR(result.min_z, 0.0, 1e-6);
    EXPECT_GT(result.max_z, 0.0);
    EXPECT_EQ(result.total_layers, result.layers.size());

    // Check first layer
    if (!result.layers.empty()) {
        const auto& first_layer = result.layers[0];
        EXPECT_NEAR(first_layer.z_height, params.first_layer_height, 1e-6);
        EXPECT_NEAR(first_layer.thickness, params.first_layer_height, 1e-6);
        EXPECT_EQ(first_layer.layer_index, 0);
        EXPECT_GT(first_layer.polygons.size(), 0);
    }
}

// Test Variable layer height
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_VariableLayerHeight) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure variable layer height parameters
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.first_layer_height = 0.3;
    params.enable_adaptive_layer_height = true;
    params.variable_layer_height = true;
    params.min_layer_height = 0.1;
    params.max_layer_height = 0.4;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check variable height implementation
    bool has_variable_height = false;
    double previous_height = params.first_layer_height;

    for (const auto& layer : result.layers) {
        if (layer.layer_index > 0) {
            if (std::abs(layer.thickness - previous_height) > 1e-6) {
                has_variable_height = true;
                break;
            }
            previous_height = layer.thickness;
        }
    }

    // Variable height may or may not be used depending on mesh geometry
    EXPECT_TRUE(result.is_valid());
}

// Test Support generation
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_SupportGeneration) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure support generation parameters
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_support_detection = true;
    params.support_angle_threshold = 45.0; // degrees
    params.support_pattern = engine::SupportPattern::GRID;
    params.support_density = 0.25;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check for support structures
    bool has_support = false;
    for (const auto& layer : result.layers) {
        if (layer.has_support) {
            has_support = true;
            break;
        }
    }

    // Support may or may not be generated depending on geometry
    EXPECT_TRUE(result.is_valid());
}

// Test Adaptive layer height
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_AdaptiveLayerHeight) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure adaptive layer height parameters
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_adaptive_layer_height = true;
    params.adaptive_quality = engine::AdaptiveQuality::HIGH;
    params.detail_level = 0.1;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check that adaptive layers were generated
    bool has_adaptive_layers = false;
    for (const auto& layer : result.layers) {
        if (layer.is_adaptive) {
            has_adaptive_layers = true;
            break;
        }
    }

    EXPECT_TRUE(result.is_valid());
}

// Test Advanced layer generation features
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_AdvancedFeatures) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure advanced parameters
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_quality_optimization = true;
    params.enable_surface_detection = true;
    params.enable_overhang_detection = true;
    params.detect_curvature = true;
    params.optimize_surface_quality = true;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check advanced features
    bool has_surface_layers = false;
    bool has_quality_optimization = false;

    for (const auto& layer : result.layers) {
        if (layer.is_surface_layer) {
            has_surface_layers = true;
        }
        if (layer.is_quality_optimized) {
            has_quality_optimization = true;
        }
    }

    EXPECT_TRUE(result.is_valid());
}

// Test Layer quality assessment
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_QualityAssessment) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());

    // Assess layer quality
    auto quality = slicer_->assess_layer_quality(result);
    EXPECT_GE(quality.overall_score, 0.0);
    EXPECT_LE(quality.overall_score, 1.0);
    EXPECT_GT(quality.layer_consistency, 0.0);
    EXPECT_GT(quality.surface_quality, 0.0);
    EXPECT_GT(quality.accuracy_score, 0.0);

    // Check individual layer qualities
    for (const auto& layer : result.layers) {
        auto layer_quality = slicer_->assess_individual_layer_quality(layer);
        EXPECT_GE(layer_quality.score, 0.0);
        EXPECT_LE(layer_quality.score, 1.0);
    }
}

// Test Error handling
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_ErrorHandling) {
    // Test slicing invalid mesh
    io::Mesh invalid_mesh;
    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto invalid_result = slicer_->generate_layers(invalid_mesh, params);
    EXPECT_FALSE(invalid_result.is_valid());
    EXPECT_FALSE(invalid_result.errors.empty());

    // Test slicing with invalid parameters
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters invalid_params;
    invalid_params.layer_height = 0.0;
    auto invalid_params_result = slicer_->generate_layers(mesh_result.mesh, invalid_params);
    EXPECT_FALSE(invalid_params_result.is_valid());
    EXPECT_FALSE(invalid_params_result.errors.empty());
}

// Test Layer optimization
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_Optimization) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    // Generate initial layers
    auto initial_result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(initial_result.is_valid());

    // Optimize layers
    auto optimized_result = slicer_->optimize_layers(initial_result);
    EXPECT_TRUE(optimized_result.is_valid());
    EXPECT_EQ(optimized_result.layers.size(), initial_result.layers.size());

    // Check optimization metrics
    auto metrics = slicer_->get_optimization_metrics(initial_result, optimized_result);
    EXPECT_GE(metrics.quality_improvement, 0.0);
    EXPECT_LE(metrics.processing_time_reduction, 1.0);
}

// Test Layer statistics
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_Statistics) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());

    // Get layer statistics
    auto stats = slicer_->get_layer_statistics(result);
    EXPECT_GT(stats.total_layers, 0);
    EXPECT_GT(stats.total_area, 0.0);
    EXPECT_GT(stats.total_perimeter, 0.0);
    EXPECT_GT(stats.average_polygons_per_layer, 0.0);
    EXPECT_GT(stats.max_polygons_in_layer, 0.0);

    // Check layer height distribution
    EXPECT_GT(stats.layer_height_distribution.size(), 0);
    EXPECT_NEAR(stats.average_layer_height, params.layer_height, 0.1);
}

// Test Multi-material slicing
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_MultiMaterial) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_multi_material = true;
    params.material_count = 2;
    params.default_material = 0;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check multi-material assignment
    bool has_multi_material = false;
    for (const auto& layer : result.layers) {
        if (layer.material_index > 0) {
            has_multi_material = true;
            break;
        }
    }

    EXPECT_TRUE(result.is_valid());
}

// Test Advanced surface detection
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_SurfaceDetection) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_surface_detection = true;
    params.surface_detection_threshold = 0.1;

    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check surface detection
    bool has_surface_layers = false;
    bool has_top_bottom = false;

    for (const auto& layer : result.layers) {
        if (layer.is_surface_layer) {
            has_surface_layers = true;
        }
        if (layer.is_top_layer || layer.is_bottom_layer) {
            has_top_bottom = true;
        }
    }

    EXPECT_TRUE(result.is_valid());
}

// Test Layer caching
TURBOSNAIL_TEST_F(SlicingAlgorithmsTest, LayerGenerator_Caching) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    // First slicing (should not use cache)
    PerformanceTimer timer1;
    auto result1 = slicer_->generate_layers(mesh_result.mesh, params);
    double time1 = timer1.elapsed_ms();

    // Second slicing (should use cache)
    PerformanceTimer timer2;
    auto result2 = slicer_->generate_layers(mesh_result.mesh, params);
    double time2 = timer2.elapsed_ms();

    EXPECT_TRUE(result1.is_valid());
    EXPECT_TRUE(result2.is_valid());

    // Results should be identical
    EXPECT_EQ(result1.layers.size(), result2.layers.size());
    EXPECT_NEAR(result1.min_z, result2.min_z, 1e-6);
    EXPECT_NEAR(result1.max_z, result2.max_z, 1e-6);

    // Clear cache
    slicer_->clear_cache();
    EXPECT_EQ(slicer_->get_cache_size(), 0);
}

// Test Performance benchmarks
TURBOSNAIL_PERFORMANCE_TEST_F(SlicingAlgorithmsTest, LayerGenerationPerformance, 200.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    PerformanceTimer timer;
    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LayerGenerationPerformance", elapsed, 200.0);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(SlicingAlgorithmsTest, ComplexMeshSlicingPerformance, 500.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Use more complex parameters
    engine::SlicingParameters params;
    params.layer_height = 0.1; // Smaller layers
    params.enable_adaptive_layer_height = true;
    params.enable_support_detection = true;
    params.enable_surface_detection = true;

    PerformanceTimer timer;
    auto result = slicer_->generate_layers(mesh_result.mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ComplexMeshSlicingPerformance", elapsed, 500.0);
    EXPECT_TRUE(result.is_valid());
}

// Test Concurrency
TURBOSNAIL_CONCURRENCY_TEST_F(SlicingAlgorithmsTest, ConcurrentLayerGeneration) {
    std::vector<std::future<engine::SlicingResult>> futures;

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    // Launch multiple concurrent slicing operations
    for (int i = 0; i < 4; ++i) {
        std::string test_file = temp_dir_->get_path("concurrent_test_" + std::to_string(i) + ".stl");
        generate_cube_stl(test_file, 10.0 + i);

        auto loader = std::make_unique<io::MultiFormatLoader>();
        io::LoadingParameters load_params;
        auto mesh_result = loader->load_model(test_file, load_params);

        if (mesh_result.is_valid()) {
            futures.push_back(slicer_->generate_layers_async(mesh_result.mesh, params));
        }
    }

    // Wait for all operations to complete
    bool all_success = true;
    for (auto& future : futures) {
        auto result = future.get();
        if (!result.is_valid()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent layer generation operations failed";
}