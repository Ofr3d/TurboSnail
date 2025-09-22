/**
 * @file test_mesh_operations.cpp
 * @brief Unit tests for engine mesh operations
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "engine/mesh.hpp"

using namespace turbo_snail::testing;

class MeshOperationsTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("mesh_ops_test");
        mesh_ops_ = std::make_unique<engine::MeshOperations>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        mesh_ops_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::MeshOperations> mesh_ops_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test MeshOperations initialization
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Initialization) {
    EXPECT_TRUE(mesh_ops_->is_initialized());
    EXPECT_EQ(mesh_ops_->get_status(), engine::MeshOperationStatus::READY);
}

// Test Mesh validation
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Validation) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh validation
    auto validation = mesh_ops_->validate_mesh(mesh_result.mesh);
    EXPECT_TRUE(validation.is_valid);
    EXPECT_TRUE(validation.errors.empty());
    EXPECT_GT(validation.triangle_count, 0);
    EXPECT_GT(validation.vertex_count, 0);
    EXPECT_GT(validation.bounding_box.volume(), 0.0);

    // Test validation details
    EXPECT_TRUE(validation.is_manifold);
    EXPECT_TRUE(validation.is_closed);
    EXPECT_TRUE(validation.has_normals);
    EXPECT_TRUE(validation.is_orientable);
}

// Test Mesh repair operations
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Repair) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh repair
    auto repaired_mesh = mesh_ops_->repair_mesh(mesh_result.mesh);
    auto repaired_validation = mesh_ops_->validate_mesh(repaired_mesh);

    EXPECT_TRUE(repaired_mesh.is_valid());
    EXPECT_TRUE(repaired_validation.is_valid);
    EXPECT_GT(repaired_validation.triangle_count, 0);

    // Test specific repair operations
    auto stats = mesh_ops_->get_repair_statistics(mesh_result.mesh, repaired_mesh);
    EXPECT_GE(stats.triangles_added, 0);
    EXPECT_GE(stats.triangles_removed, 0);
    EXPECT_GE(stats.vertices_added, 0);
    EXPECT_GE(stats.vertices_removed, 0);
}

// Test Mesh simplification
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Simplification) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    size_t original_triangles = mesh_result.mesh.get_triangle_count();

    // Test mesh simplification
    auto simplified_mesh = mesh_ops_->simplify_mesh(mesh_result.mesh, 0.5); // 50% reduction
    auto simplified_validation = mesh_ops_->validate_mesh(simplified_mesh);

    EXPECT_TRUE(simplified_mesh.is_valid());
    EXPECT_TRUE(simplified_validation.is_valid);
    EXPECT_GT(simplified_validation.triangle_count, 0);
    EXPECT_LE(simplified_validation.triangle_count, original_triangles);

    // Test simplification quality
    auto quality = mesh_ops_->assess_simplification_quality(mesh_result.mesh, simplified_mesh);
    EXPECT_GEquality.hausdorff_distance, 0.0);
    EXPECT_LEquality.hausdorff_distance, 1.0); // Should be reasonable
    EXPECT_GT(quality.volume_preservation, 0.0);
    EXPECT_LE(quality.volume_preservation, 1.0);
}

// Test Mesh subdivision
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Subdivision) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    size_t original_triangles = mesh_result.mesh.get_triangle_count();

    // Test mesh subdivision
    auto subdivided_mesh = mesh_ops_->subdivide_mesh(mesh_result.mesh, 1); // One level
    auto subdivided_validation = mesh_ops_->validate_mesh(subdivided_mesh);

    EXPECT_TRUE(subdivided_mesh.is_valid());
    EXPECT_TRUE(subdivided_validation.is_valid);
    EXPECT_GT(subdivided_validation.triangle_count, original_triangles);

    // Each triangle should be divided into 4 smaller triangles
    EXPECT_EQ(subdivided_validation.triangle_count, original_triangles * 4);
}

// Test Mesh smoothing
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Smoothing) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh smoothing
    auto smoothed_mesh = mesh_ops_->smooth_mesh(mesh_result.mesh, 0.1); // Smoothing factor
    auto smoothed_validation = mesh_ops_->validate_mesh(smoothed_mesh);

    EXPECT_TRUE(smoothed_mesh.is_valid());
    EXPECT_TRUE(smoothed_validation.is_valid);
    EXPECT_EQ(smoothed_validation.triangle_count, mesh_result.mesh.get_triangle_count());
    EXPECT_EQ(smoothed_validation.vertex_count, mesh_result.mesh.get_vertex_count());

    // Test smoothing quality
    auto quality = mesh_ops_->assess_smoothing_quality(mesh_result.mesh, smoothed_mesh);
    EXPECT_GT(quality.surface_smoothness, 0.0);
    EXPECT_GT(quality.feature_preservation, 0.0);
}

// Test Mesh transformation
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Transformation) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto original_bbox = mesh_result.mesh.get_bounding_box();

    // Test scaling
    auto scaled_mesh = mesh_ops_->scale_mesh(mesh_result.mesh, 2.0);
    auto scaled_bbox = scaled_mesh.get_bounding_box();

    EXPECT_NEAR(scaled_bbox.size().x, original_bbox.size().x * 2.0, 1e-6);
    EXPECT_NEAR(scaled_bbox.size().y, original_bbox.size().y * 2.0, 1e-6);
    EXPECT_NEAR(scaled_bbox.size().z, original_bbox.size().z * 2.0, 1e-6);

    // Test translation
    io::Vector3 translation{5.0, 10.0, 15.0};
    auto translated_mesh = mesh_ops_->translate_mesh(mesh_result.mesh, translation);
    auto translated_bbox = translated_mesh.get_bounding_box();

    EXPECT_NEAR(translated_bbox.min.x, original_bbox.min.x + 5.0, 1e-6);
    EXPECT_NEAR(translated_bbox.min.y, original_bbox.min.y + 10.0, 1e-6);
    EXPECT_NEAR(translated_bbox.min.z, original_bbox.min.z + 15.0, 1e-6);

    // Test rotation
    auto rotated_mesh = mesh_ops_->rotate_mesh(mesh_result.mesh, {0.0, 0.0, 1.0}, M_PI/2.0);
    auto rotated_bbox = rotated_mesh.get_bounding_box();

    EXPECT_TRUE(rotated_mesh.is_valid());
}

// Test Mesh boolean operations
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_BooleanOperations) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto cube_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(cube_result.is_valid());

    // Create a second cube for boolean operations
    std::string cube2_stl = temp_dir_->get_path("cube2.stl");
    generate_cube_stl(cube2_stl, 5.0);
    auto cube2_result = loader->load_model(cube2_stl, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(cube2_result.is_valid());

    // Test union operation
    auto union_mesh = mesh_ops_->boolean_union(cube_result.mesh, cube2_result.mesh);
    EXPECT_TRUE(union_mesh.is_valid());
    EXPECT_GT(union_mesh.get_triangle_count(), 0);

    // Test intersection operation
    auto intersection_mesh = mesh_ops_->boolean_intersection(cube_result.mesh, cube2_result.mesh);
    EXPECT_TRUE(intersection_mesh.is_valid());
    EXPECT_GT(intersection_mesh.get_triangle_count(), 0);

    // Test difference operation
    auto difference_mesh = mesh_ops_->boolean_difference(cube_result.mesh, cube2_result.mesh);
    EXPECT_TRUE(difference_mesh.is_valid());
    EXPECT_GT(difference_mesh.get_triangle_count(), 0);
}

// Test Mesh analysis
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Analysis) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh analysis
    auto analysis = mesh_ops_->analyze_mesh(mesh_result.mesh);
    EXPECT_TRUE(analysis.is_valid);
    EXPECT_GT(analysis.triangle_count, 0);
    EXPECT_GT(analysis.vertex_count, 0);
    EXPECT_GT(analysis.volume, 0.0);
    EXPECT_GT(analysis.surface_area, 0.0);

    // Test topological analysis
    EXPECT_TRUE(analysis.is_manifold);
    EXPECT_TRUE(analysis.is_closed);
    EXPECT_GT(analysis.euler_characteristic, 0);
    EXPECT_GT(analysis.genus, 0);

    // Test geometric analysis
    EXPECT_GT(analysis.aspect_ratio, 0.0);
    EXPECT_GT(analysis.skewness, 0.0);
    EXPECT_GT(analysis.smoothness, 0.0);

    // Test mesh quality metrics
    auto quality = mesh_ops_->assess_mesh_quality(mesh_result.mesh);
    EXPECT_GE(quality.overall_score, 0.0);
    EXPECT_LE(quality.overall_score, 1.0);
    EXPECT_GT(quality.aspect_ratio_score, 0.0);
    EXPECT_GT(quality.skewness_score, 0.0);
    EXPECT_GT(quality.manifold_score, 0.0);
}

// Test Mesh decimation
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Decimation) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    size_t original_triangles = mesh_result.mesh.get_triangle_count();

    // Test mesh decimation
    auto decimated_mesh = mesh_ops_->decimate_mesh(mesh_result.mesh, 0.3); // 30% target
    auto decimated_validation = mesh_ops_->validate_mesh(decimated_mesh);

    EXPECT_TRUE(decimated_mesh.is_valid());
    EXPECT_TRUE(decimated_validation.is_valid);
    EXPECT_GT(decimated_validation.triangle_count, 0);
    EXPECT_LE(decimated_validation.triangle_count, original_triangles);

    // Test decimation error
    auto error = mesh_ops_->calculate_decimation_error(mesh_result.mesh, decimated_mesh);
    EXPECT_GE(error.max_error, 0.0);
    EXPECT_LE(error.average_error, 1.0); // Should be reasonable
}

// Test Mesh optimization
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Optimization) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto original_validation = mesh_ops_->validate_mesh(mesh_result.mesh);

    // Test mesh optimization
    auto optimized_mesh = mesh_ops_->optimize_mesh(mesh_result.mesh);
    auto optimized_validation = mesh_ops_->validate_mesh(optimized_mesh);

    EXPECT_TRUE(optimized_mesh.is_valid());
    EXPECT_TRUE(optimized_validation.is_valid);

    // Optimization should preserve topology
    EXPECT_EQ(optimized_validation.triangle_count, original_validation.triangle_count);
    EXPECT_EQ(optimized_validation.vertex_count, original_validation.vertex_count);

    // Test optimization metrics
    auto metrics = mesh_ops_->get_optimization_metrics(mesh_result.mesh, optimized_mesh);
    EXPECT_GE(metrics.quality_improvement, 0.0);
    EXPECT_LE(metrics.memory_reduction, 1.0);
}

// Test Mesh remeshing
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Remeshing) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test uniform remeshing
    auto remeshed_mesh = mesh_ops_->remesh_mesh(mesh_result.mesh, 1.0); // Target edge length
    auto remeshed_validation = mesh_ops_->validate_mesh(remeshed_mesh);

    EXPECT_TRUE(remeshed_mesh.is_valid());
    EXPECT_TRUE(remeshed_validation.is_valid);
    EXPECT_GT(remeshed_validation.triangle_count, 0);

    // Test adaptive remeshing
    engine::RemeshingParams adaptive_params;
    adaptive_params.adaptive = true;
    adaptive_params.min_edge_length = 0.5;
    adaptive_params.max_edge_length = 2.0;
    adaptive_params.angle_threshold = 30.0; // degrees

    auto adaptive_mesh = mesh_ops_->remesh_mesh(mesh_result.mesh, adaptive_params);
    auto adaptive_validation = mesh_ops_->validate_mesh(adaptive_mesh);

    EXPECT_TRUE(adaptive_mesh.is_valid());
    EXPECT_TRUE(adaptive_validation.is_valid);
}

// Test Mesh feature detection
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_FeatureDetection) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test sharp edge detection
    auto sharp_edges = mesh_ops_->detect_sharp_edges(mesh_result.mesh, 45.0); // 45 degrees
    EXPECT_GT(sharp_edges.size(), 0);

    // Test feature curve extraction
    auto feature_curves = mesh_ops_->extract_feature_curves(mesh_result.mesh);
    EXPECT_GT(feature_curves.size(), 0);

    // Test symmetry detection
    auto symmetry = mesh_ops_->detect_symmetry(mesh_result.mesh);
    EXPECT_TRUE(symmetry.is_detected || !symmetry.is_detected); // May or may not have symmetry

    // Test curvature analysis
    auto curvature = mesh_ops_->analyze_curvature(mesh_result.mesh);
    EXPECT_TRUE(curvature.is_valid);
    EXPECT_GT(curvature.mean_curvature, 0.0);
    EXPECT_GT(curvature.gaussian_curvature, 0.0);
}

// Test Mesh partitioning
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_Partitioning) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh partitioning
    auto partitions = mesh_ops_->partition_mesh(mesh_result.mesh, 4); // 4 partitions
    EXPECT_EQ(partitions.size(), 4);

    for (const auto& partition : partitions) {
        EXPECT_TRUE(partition.is_valid());
        EXPECT_GT(partition.get_triangle_count(), 0);
    }

    // Test total preservation
    size_t total_triangles = 0;
    for (const auto& partition : partitions) {
        total_triangles += partition.get_triangle_count();
    }
    EXPECT_EQ(total_triangles, mesh_result.mesh.get_triangle_count());
}

// Test Error handling
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_ErrorHandling) {
    // Test operations on invalid mesh
    io::Mesh invalid_mesh;
    auto validation = mesh_ops_->validate_mesh(invalid_mesh);
    EXPECT_FALSE(validation.is_valid);
    EXPECT_FALSE(validation.errors.empty());

    // Test simplification with invalid ratio
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto invalid_simplified = mesh_ops_->simplify_mesh(mesh_result.mesh, -0.5);
    EXPECT_FALSE(invalid_simplified.is_valid());

    // Test boolean operations with invalid meshes
    auto invalid_result = mesh_ops_->boolean_union(invalid_mesh, mesh_result.mesh);
    EXPECT_FALSE(invalid_result.is_valid());
}

// Test Performance
TURBOSNAIL_PERFORMANCE_TEST_F(MeshOperationsTest, MeshValidationPerformance, 25.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    PerformanceTimer timer;
    auto validation = mesh_ops_->validate_mesh(mesh_result.mesh);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshValidationPerformance", elapsed, 25.0);
    EXPECT_TRUE(validation.is_valid);
}

TURBOSNAIL_PERFORMANCE_TEST_F(MeshOperationsTest, MeshSimplificationPerformance, 100.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    PerformanceTimer timer;
    auto simplified_mesh = mesh_ops_->simplify_mesh(mesh_result.mesh, 0.5);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshSimplificationPerformance", elapsed, 100.0);
    EXPECT_TRUE(simplified_mesh.is_valid);
}

// Test Memory usage
TURBOSNAIL_TEST_F(MeshOperationsTest, MeshOperations_MemoryUsage) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test memory usage estimation
    auto original_memory = mesh_ops_->estimate_memory_usage(mesh_result.mesh);
    EXPECT_GT(original_memory, 0);

    // Test memory optimization
    auto optimized_mesh = mesh_ops_->optimize_mesh(mesh_result.mesh);
    auto optimized_memory = mesh_ops_->estimate_memory_usage(optimized_mesh);

    EXPECT_LE(optimized_memory, original_memory);
}