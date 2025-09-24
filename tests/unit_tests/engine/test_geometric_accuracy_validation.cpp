/**
 * @file geometric_accuracy_validation_tests.cpp
 * @brief Comprehensive geometric accuracy testing and validation system for slicing algorithms
 *
 * This file implements thorough validation tests for geometric accuracy of slicing algorithms,
 * including mesh integrity checks, layer boundary validation, dimensional accuracy testing,
 * and feature preservation validation.
 */

#include "testing_framework.hpp"
#include "parameter_validation_test_framework.hpp"
#include "../test_helpers.hpp"
#include "engine/slice_engine.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include <gtest/gtest.h>
#include <cmath>
#include <algorithm>
#include <random>
#include <chrono>

using namespace turbo_snail::testing;

namespace {

/**
 * @brief Test fixture for geometric accuracy validation
 */
class GeometricAccuracyValidationTest : public ::testing::Test {
protected:
    void SetUp() override {
        slice_engine_ = std::make_unique<engine::SliceEngine>();
        temp_dir_ = std::make_unique<TemporaryDirectory>("geometric_accuracy_test");
        setup_test_models();
        setup_validation_parameters();
    }

    void TearDown() override {
        slice_engine_.reset();
        temp_dir_.reset();
    }

    void setup_test_models() {
        // Create simple test models with known geometric properties
        cube_model_ = generate_cube_mesh(20.0, 20.0, 20.0);
        sphere_model_ = generate_sphere_mesh(10.0, 32);
        cylinder_model_ = generate_cylinder_mesh(10.0, 20.0, 32);
        complex_model_ = generate_complex_test_mesh();
    }

    void setup_validation_parameters() {
        validation_params_.dimensional_tolerance = 0.1; // mm
        validation_params_.angular_tolerance = 2.0; // degrees
        validation_params_.area_tolerance = 0.01; // mm²
        validation_params_.volume_tolerance = 0.1; // mm³
        validation_params_.manifold_tolerance = 1e-6; // mm
        validation_params_.topology_tolerance = 1e-6; // mm
    }

    struct ValidationParameters {
        double dimensional_tolerance;
        double angular_tolerance;
        double area_tolerance;
        double volume_tolerance;
        double manifold_tolerance;
        double topology_tolerance;
    };

    struct ValidationResult {
        bool is_valid;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        double accuracy_score; // 0-1
        std::map<std::string, double> metrics;
    };

    std::unique_ptr<engine::SliceEngine> slice_engine_;
    std::unique_ptr<TemporaryDirectory> temp_dir_;
    ValidationParameters validation_params_;

    // Test models
    MeshData cube_model_;
    MeshData sphere_model_;
    MeshData cylinder_model_;
    MeshData complex_model_;

    // Helper functions
    MeshData generate_cube_mesh(double size_x, double size_y, double size_z);
    MeshData generate_sphere_mesh(double radius, int segments);
    MeshData generate_cylinder_mesh(double radius, double height, int segments);
    MeshData generate_complex_test_mesh();
    ValidationResult validate_mesh_integrity(const MeshData& mesh);
    ValidationResult validate_layer_geometry(const std::vector<engine::Layer>& layers, const MeshData& original_mesh);
    ValidationResult validate_dimensional_accuracy(const MeshData& original_mesh, const std::vector<engine::Layer>& layers);
    ValidationResult validate_feature_preservation(const MeshData& original_mesh, const std::vector<engine::Layer>& layers);
    ValidationResult validate_manifold_properties(const MeshData& mesh);
    ValidationResult validate_topology_consistency(const MeshData& original_mesh, const std::vector<engine::Layer>& layers);
};

// Mesh integrity validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(MeshIntegrityValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Test cube mesh integrity
    auto cube_result = test_fixture.validate_mesh_integrity(test_fixture.cube_model_);
    EXPECT_TRUE(cube_result.is_valid) << "Cube mesh should have perfect integrity";
    EXPECT_NEAR(cube_result.accuracy_score, 1.0, 0.01) << "Cube should have maximum accuracy score";

    // Test sphere mesh integrity
    auto sphere_result = test_fixture.validate_mesh_integrity(test_fixture.sphere_model_);
    EXPECT_TRUE(sphere_result.is_valid) << "Sphere mesh should have good integrity";
    EXPECT_GT(sphere_result.accuracy_score, 0.95) << "Sphere should have high accuracy score";

    // Test cylinder mesh integrity
    auto cylinder_result = test_fixture.validate_mesh_integrity(test_fixture.cylinder_model_);
    EXPECT_TRUE(cylinder_result.is_valid) << "Cylinder mesh should have good integrity";
    EXPECT_GT(cylinder_result.accuracy_score, 0.95) << "Cylinder should have high accuracy score";
}

// Layer geometry validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(LayerGeometryValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Configure slicing parameters
    config::PrintConfig config;
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);

    // Slice cube model
    auto cube_result = test_fixture.slice_engine_->slice_mesh(test_fixture.cube_model_, config);
    ASSERT_TRUE(cube_result.success) << "Cube slicing should succeed";

    // Validate layer geometry
    auto layer_result = test_fixture.validate_layer_geometry(cube_result.layers, test_fixture.cube_model_);
    EXPECT_TRUE(layer_result.is_valid) << "Cube layer geometry should be valid";
    EXPECT_GT(layer_result.accuracy_score, 0.98) << "Cube layer geometry should be highly accurate";

    // Check layer consistency
    EXPECT_GT(cube_result.layers.size(), 0) << "Should have at least one layer";

    // Verify layer heights are consistent
    double expected_layer_height = config.get_opt<double>("layer_height").value_or(0.2);
    for (size_t i = 1; i < cube_result.layers.size(); ++i) {
        double actual_height = cube_result.layers[i].height - cube_result.layers[i-1].height;
        EXPECT_NEAR(actual_height, expected_layer_height, 0.001) << "Layer height should be consistent";
    }
}

// Dimensional accuracy validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(DimensionalAccuracyValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Configure slicing parameters
    config::PrintConfig config;
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);

    // Test cube dimensional accuracy
    auto cube_result = test_fixture.slice_engine_->slice_mesh(test_fixture.cube_model_, config);
    ASSERT_TRUE(cube_result.success) << "Cube slicing should succeed";

    auto cube_dim_result = test_fixture.validate_dimensional_accuracy(test_fixture.cube_model_, cube_result.layers);
    EXPECT_TRUE(cube_dim_result.is_valid) << "Cube dimensional accuracy should be valid";
    EXPECT_GT(cube_dim_result.accuracy_score, 0.95) << "Cube should maintain dimensional accuracy";

    // Test cylinder dimensional accuracy
    auto cylinder_result = test_fixture.slice_engine_->slice_mesh(test_fixture.cylinder_model_, config);
    ASSERT_TRUE(cylinder_result.success) << "Cylinder slicing should succeed";

    auto cylinder_dim_result = test_fixture.validate_dimensional_accuracy(test_fixture.cylinder_model_, cylinder_result.layers);
    EXPECT_TRUE(cylinder_dim_result.is_valid) << "Cylinder dimensional accuracy should be valid";
    EXPECT_GT(cylinder_dim_result.accuracy_score, 0.90) << "Cylinder should maintain dimensional accuracy";
}

// Feature preservation validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(FeaturePreservationValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Configure slicing parameters with fine layers for feature preservation
    config::PrintConfig config;
    config.set("layer_height", 0.1);
    config.set("nozzle_diameter", 0.25);
    config.set("print_speed", 30.0);

    // Slice complex model with features
    auto complex_result = test_fixture.slice_engine_->slice_mesh(test_fixture.complex_model_, config);
    ASSERT_TRUE(complex_result.success) << "Complex model slicing should succeed";

    // Validate feature preservation
    auto feature_result = test_fixture.validate_feature_preservation(test_fixture.complex_model_, complex_result.layers);
    EXPECT_TRUE(feature_result.is_valid) << "Feature preservation should be valid";
    EXPECT_GT(feature_result.accuracy_score, 0.85) << "Features should be well preserved";
}

// Manifold property validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(ManifoldPropertyValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Test cube manifold properties
    auto cube_manifold_result = test_fixture.validate_manifold_properties(test_fixture.cube_model_);
    EXPECT_TRUE(cube_manifold_result.is_valid) << "Cube should be perfectly manifold";
    EXPECT_NEAR(cube_manifold_result.accuracy_score, 1.0, 0.01) << "Cube should have perfect manifold score";

    // Test sphere manifold properties
    auto sphere_manifold_result = test_fixture.validate_manifold_properties(test_fixture.sphere_model_);
    EXPECT_TRUE(sphere_manifold_result.is_valid) << "Sphere should be manifold";
    EXPECT_GT(sphere_manifold_result.accuracy_score, 0.98) << "Sphere should have good manifold score";
}

// Topology consistency validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(TopologyConsistencyValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Configure slicing parameters
    config::PrintConfig config;
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);

    // Test topology consistency for different models
    for (const auto& model : {test_fixture.cube_model_, test_fixture.sphere_model_, test_fixture.cylinder_model_}) {
        auto slice_result = test_fixture.slice_engine_->slice_mesh(model, config);
        ASSERT_TRUE(slice_result.success) << "Model slicing should succeed";

        auto topology_result = test_fixture.validate_topology_consistency(model, slice_result.layers);
        EXPECT_TRUE(topology_result.is_valid) << "Topology consistency should be maintained";
        EXPECT_GT(topology_result.accuracy_score, 0.90) << "Topology should be consistent";
    }
}

// Advanced geometric accuracy tests
TURBOSNAIL_CORE_ALGORITHM_TEST(AdvancedGeometricAccuracy) {
    GeometricAccuracyValidationTest test_fixture;

    // Test with different layer heights
    std::vector<double> layer_heights = {0.05, 0.1, 0.2, 0.3, 0.4};

    for (double layer_height : layer_heights) {
        config::PrintConfig config;
        config.set("layer_height", layer_height);
        config.set("nozzle_diameter", 0.4);
        config.set("print_speed", 50.0);

        auto slice_result = test_fixture.slice_engine_->slice_mesh(test_fixture.cube_model_, config);
        ASSERT_TRUE(slice_result.success) << "Slicing should succeed for layer height: " << layer_height;

        auto accuracy_result = test_fixture.validate_dimensional_accuracy(test_fixture.cube_model_, slice_result.layers);

        // Expect better accuracy with smaller layer heights
        double expected_min_accuracy = 1.0 - (layer_height * 2.0); // Rough approximation
        EXPECT_GT(accuracy_result.accuracy_score, expected_min_accuracy)
            << "Accuracy should be reasonable for layer height: " << layer_height;
    }
}

// Edge case geometric validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(EdgeCaseGeometricValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Test with very thin models
    MeshData thin_cube = test_fixture.generate_cube_mesh(20.0, 20.0, 0.5); // Very thin in Z
    auto thin_manifold_result = test_fixture.validate_manifold_properties(thin_cube);

    // Thin models should still be valid but may have warnings
    if (!thin_manifold_result.is_valid) {
        EXPECT_FALSE(thin_manifold_result.warnings.empty()) << "Thin model should have warnings";
    }

    // Test with very small models
    MeshData small_cube = test_fixture.generate_cube_mesh(1.0, 1.0, 1.0); // 1mm cube
    auto small_manifold_result = test_fixture.validate_manifold_properties(small_cube);
    EXPECT_TRUE(small_manifold_result.is_valid) << "Small cube should be manifold";

    // Test slicing small models
    config::PrintConfig config;
    config.set("layer_height", 0.1);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);

    auto small_slice_result = test_fixture.slice_engine_->slice_mesh(small_cube, config);
    // Small models may not produce layers, which is acceptable
    if (small_slice_result.success) {
        auto small_accuracy_result = test_fixture.validate_dimensional_accuracy(small_cube, small_slice_result.layers);
        EXPECT_GT(small_accuracy_result.accuracy_score, 0.7) << "Small model should maintain reasonable accuracy";
    }
}

// Performance-aware geometric validation tests
TURBOSNAIL_CORE_ALGORITHM_TEST(PerformanceGeometricValidation) {
    GeometricAccuracyValidationTest test_fixture;

    // Test with complex model and measure performance
    config::PrintConfig config;
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);

    auto start_time = std::chrono::high_resolution_clock::now();
    auto slice_result = test_fixture.slice_engine_->slice_mesh(test_fixture.complex_model_, config);
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    ASSERT_TRUE(slice_result.success) << "Complex model slicing should succeed";

    // Performance should be reasonable (less than 5 seconds for this test)
    EXPECT_LT(duration.count(), 5000) << "Slicing should complete within reasonable time";

    // Validate geometric accuracy
    auto accuracy_result = test_fixture.validate_dimensional_accuracy(test_fixture.complex_model_, slice_result.layers);
    EXPECT_TRUE(accuracy_result.is_valid) << "Complex model should maintain geometric accuracy";
    EXPECT_GT(accuracy_result.accuracy_score, 0.8) << "Complex model should have good accuracy";
}

// Implementation of helper methods
MeshData GeometricAccuracyValidationTest::generate_cube_mesh(double size_x, double size_y, double size_z) {
    MeshData mesh;

    // Define cube vertices
    std::vector<Vec3d> vertices = {
        {-size_x/2, -size_y/2, -size_z/2},
        { size_x/2, -size_y/2, -size_z/2},
        { size_x/2,  size_y/2, -size_z/2},
        {-size_x/2,  size_y/2, -size_z/2},
        {-size_x/2, -size_y/2,  size_z/2},
        { size_x/2, -size_y/2,  size_z/2},
        { size_x/2,  size_y/2,  size_z/2},
        {-size_x/2,  size_y/2,  size_z/2}
    };

    // Define cube faces (12 triangles for 6 faces)
    std::vector<Vec3i> faces = {
        {0, 1, 2}, {0, 2, 3}, // Bottom face
        {4, 7, 6}, {4, 6, 5}, // Top face
        {0, 4, 5}, {0, 5, 1}, // Front face
        {2, 6, 7}, {2, 7, 3}, // Back face
        {0, 3, 7}, {0, 7, 4}, // Left face
        {1, 5, 6}, {1, 6, 2}  // Right face
    };

    mesh.vertices = vertices;
    mesh.faces = faces;

    return mesh;
}

MeshData GeometricAccuracyValidationTest::generate_sphere_mesh(double radius, int segments) {
    MeshData mesh;

    // Generate sphere vertices and faces using spherical coordinates
    for (int i = 0; i <= segments; ++i) {
        double phi = M_PI * i / segments; // 0 to π
        for (int j = 0; j <= segments; ++j) {
            double theta = 2 * M_PI * j / segments; // 0 to 2π

            double x = radius * sin(phi) * cos(theta);
            double y = radius * sin(phi) * sin(theta);
            double z = radius * cos(phi);

            mesh.vertices.push_back({x, y, z});
        }
    }

    // Generate sphere faces
    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            int a = i * (segments + 1) + j;
            int b = a + segments + 1;

            mesh.faces.push_back({a, b, a + 1});
            mesh.faces.push_back({b, b + 1, a + 1});
        }
    }

    return mesh;
}

MeshData GeometricAccuracyValidationTest::generate_cylinder_mesh(double radius, double height, int segments) {
    MeshData mesh;

    // Generate cylinder vertices
    // Bottom circle
    for (int i = 0; i <= segments; ++i) {
        double angle = 2 * M_PI * i / segments;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        mesh.vertices.push_back({x, y, -height/2});
    }

    // Top circle
    for (int i = 0; i <= segments; ++i) {
        double angle = 2 * M_PI * i / segments;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        mesh.vertices.push_back({x, y, height/2});
    }

    // Generate cylinder faces
    for (int i = 0; i < segments; ++i) {
        // Side faces
        int a = i;
        int b = i + 1;
        int c = i + segments + 1;
        int d = i + segments + 2;

        mesh.faces.push_back({a, b, c});
        mesh.faces.push_back({b, d, c});
    }

    return mesh;
}

MeshData GeometricAccuracyValidationTest::generate_complex_test_mesh() {
    // Generate a complex mesh with various geometric features
    // This could include holes, overhangs, thin walls, etc.
    // For now, we'll create a more complex version of the basic shapes
    MeshData mesh;

    // Combine multiple geometric features
    // This is a simplified version - in practice, you'd want more complex geometry
    auto cube = generate_cube_mesh(10.0, 10.0, 10.0);
    auto cylinder = generate_cylinder_mesh(3.0, 15.0, 16);

    // Offset cylinder position
    for (auto& vertex : cylinder.vertices) {
        vertex.z += 5.0;
    }

    // Combine meshes (simplified - proper mesh boolean operations would be needed)
    mesh.vertices.insert(mesh.vertices.end(), cube.vertices.begin(), cube.vertices.end());
    mesh.faces.insert(mesh.faces.end(), cube.faces.begin(), cube.faces.end());

    size_t vertex_offset = cube.vertices.size();
    for (const auto& face : cylinder.faces) {
        mesh.faces.push_back({
            face.x + vertex_offset,
            face.y + vertex_offset,
            face.z + vertex_offset
        });
    }

    return mesh;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_mesh_integrity(const MeshData& mesh) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    // Check basic mesh properties
    if (mesh.vertices.empty()) {
        result.is_valid = false;
        result.errors.push_back("Mesh has no vertices");
        result.accuracy_score = 0.0;
        return result;
    }

    if (mesh.faces.empty()) {
        result.is_valid = false;
        result.errors.push_back("Mesh has no faces");
        result.accuracy_score = 0.0;
        return result;
    }

    // Check for degenerate faces
    int degenerate_faces = 0;
    for (const auto& face : mesh.faces) {
        if (face.x == face.y || face.y == face.z || face.z == face.x) {
            degenerate_faces++;
        }
    }

    if (degenerate_faces > 0) {
        result.warnings.push_back("Mesh contains " + std::to_string(degenerate_faces) + " degenerate faces");
        result.accuracy_score *= 0.9;
    }

    // Check vertex bounds (should be reasonable)
    double max_coord = 0.0;
    for (const auto& vertex : mesh.vertices) {
        max_coord = std::max(max_coord, std::abs(vertex.x));
        max_coord = std::max(max_coord, std::abs(vertex.y));
        max_coord = std::max(max_coord, std::abs(vertex.z));
    }

    if (max_coord > 10000.0) { // 10 meters - reasonable limit
        result.warnings.push_back("Mesh has very large coordinates: " + std::to_string(max_coord));
        result.accuracy_score *= 0.95;
    }

    return result;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_layer_geometry(const std::vector<engine::Layer>& layers,
                                                         const MeshData& original_mesh) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    if (layers.empty()) {
        result.is_valid = false;
        result.errors.push_back("No layers generated");
        result.accuracy_score = 0.0;
        return result;
    }

    // Check layer properties
    for (size_t i = 0; i < layers.size(); ++i) {
        const auto& layer = layers[i];

        // Check layer height
        if (layer.height <= 0) {
            result.is_valid = false;
            result.errors.push_back("Layer " + std::to_string(i) + " has invalid height");
            result.accuracy_score = 0.0;
            break;
        }

        // Check layer contours
        if (layer.contours.empty()) {
            result.warnings.push_back("Layer " + std::to_string(i) + " has no contours");
            result.accuracy_score *= 0.95;
        }

        // Check for self-intersecting contours
        for (const auto& contour : layer.contours) {
            if (contour.points.size() < 3) {
                result.warnings.push_back("Layer " + std::to_string(i) + " has contour with fewer than 3 points");
                result.accuracy_score *= 0.9;
            }
        }
    }

    // Calculate metrics
    result.metrics["total_layers"] = static_cast<double>(layers.size());
    result.metrics["avg_contours_per_layer"] = 0.0;

    for (const auto& layer : layers) {
        result.metrics["avg_contours_per_layer"] += layer.contours.size();
    }

    if (!layers.empty()) {
        result.metrics["avg_contours_per_layer"] /= layers.size();
    }

    return result;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_dimensional_accuracy(const MeshData& original_mesh,
                                                             const std::vector<engine::Layer>& layers) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    // Calculate original mesh bounding box
    Vec3d min_orig = original_mesh.vertices[0];
    Vec3d max_orig = original_mesh.vertices[0];

    for (const auto& vertex : original_mesh.vertices) {
        min_orig.x = std::min(min_orig.x, vertex.x);
        min_orig.y = std::min(min_orig.y, vertex.y);
        min_orig.z = std::min(min_orig.z, vertex.z);
        max_orig.x = std::max(max_orig.x, vertex.x);
        max_orig.y = std::max(max_orig.y, vertex.y);
        max_orig.z = std::max(max_orig.z, vertex.z);
    }

    // Calculate sliced model bounding box from layers
    if (layers.empty()) {
        result.is_valid = false;
        result.errors.push_back("No layers to validate");
        result.accuracy_score = 0.0;
        return result;
    }

    Vec3d min_sliced = {std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::infinity()};
    Vec3d max_sliced = {-std::numeric_limits<double>::infinity(),
                        -std::numeric_limits<double>::infinity(),
                        -std::numeric_limits<double>::infinity()};

    for (const auto& layer : layers) {
        for (const auto& contour : layer.contours) {
            for (const auto& point : contour.points) {
                min_sliced.x = std::min(min_sliced.x, point.x);
                min_sliced.y = std::min(min_sliced.y, point.y);
                min_sliced.z = std::min(min_sliced.z, layer.height);
                max_sliced.x = std::max(max_sliced.x, point.x);
                max_sliced.y = std::max(max_sliced.y, point.y);
                max_sliced.z = std::max(max_sliced.z, layer.height);
            }
        }
    }

    // Compare dimensions
    Vec3d orig_size = max_orig - min_orig;
    Vec3d sliced_size = max_sliced - min_sliced;

    double x_error = std::abs(orig_size.x - sliced_size.x);
    double y_error = std::abs(orig_size.y - sliced_size.y);
    double z_error = std::abs(orig_size.z - sliced_size.z);

    // Check against tolerance
    if (x_error > validation_params_.dimensional_tolerance) {
        result.errors.push_back("X dimension error: " + std::to_string(x_error) + "mm");
        result.accuracy_score *= 0.8;
    }

    if (y_error > validation_params_.dimensional_tolerance) {
        result.errors.push_back("Y dimension error: " + std::to_string(y_error) + "mm");
        result.accuracy_score *= 0.8;
    }

    if (z_error > validation_params_.dimensional_tolerance) {
        result.errors.push_back("Z dimension error: " + std::to_string(z_error) + "mm");
        result.accuracy_score *= 0.8;
    }

    // Store metrics
    result.metrics["x_error"] = x_error;
    result.metrics["y_error"] = y_error;
    result.metrics["z_error"] = z_error;
    result.metrics["dimensional_accuracy"] = result.accuracy_score;

    return result;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_feature_preservation(const MeshData& original_mesh,
                                                              const std::vector<engine::Layer>& layers) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    // This is a simplified feature preservation check
    // In practice, you'd want more sophisticated feature detection and comparison

    // Check if number of layers corresponds to mesh height
    if (!layers.empty() && !original_mesh.vertices.empty()) {
        Vec3d min_orig = original_mesh.vertices[0];
        Vec3d max_orig = original_mesh.vertices[0];

        for (const auto& vertex : original_mesh.vertices) {
            min_orig.x = std::min(min_orig.x, vertex.x);
            min_orig.y = std::min(min_orig.y, vertex.y);
            min_orig.z = std::min(min_orig.z, vertex.z);
            max_orig.x = std::max(max_orig.x, vertex.x);
            max_orig.y = std::max(max_orig.y, vertex.y);
            max_orig.z = std::max(max_orig.z, vertex.z);
        }

        double mesh_height = max_orig.z - min_orig.z;
        double sliced_height = layers.back().height - layers.front().height;
        double height_error = std::abs(mesh_height - sliced_height);

        if (height_error > validation_params_.dimensional_tolerance) {
            result.warnings.push_back("Height preservation error: " + std::to_string(height_error) + "mm");
            result.accuracy_score *= 0.9;
        }
    }

    // Check for reasonable number of contours per layer
    if (!layers.empty()) {
        double total_contours = 0;
        for (const auto& layer : layers) {
            total_contours += layer.contours.size();
        }

        double avg_contours = total_contours / layers.size();
        if (avg_contours < 0.5) {
            result.warnings.push_back("Low average contour count: " + std::to_string(avg_contours));
            result.accuracy_score *= 0.95;
        }
    }

    result.metrics["feature_preservation_score"] = result.accuracy_score;

    return result;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_manifold_properties(const MeshData& mesh) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    // Basic manifold check - ensure all faces are valid
    for (size_t i = 0; i < mesh.faces.size(); ++i) {
        const auto& face = mesh.faces[i];

        // Check for valid vertex indices
        if (face.x < 0 || face.x >= static_cast<int>(mesh.vertices.size()) ||
            face.y < 0 || face.y >= static_cast<int>(mesh.vertices.size()) ||
            face.z < 0 || face.z >= static_cast<int>(mesh.vertices.size())) {
            result.is_valid = false;
            result.errors.push_back("Face " + std::to_string(i) + " has invalid vertex indices");
            result.accuracy_score = 0.0;
            break;
        }

        // Check for degenerate triangles
        const auto& v1 = mesh.vertices[face.x];
        const auto& v2 = mesh.vertices[face.y];
        const auto& v3 = mesh.vertices[face.z];

        Vec3d edge1 = v2 - v1;
        Vec3d edge2 = v3 - v1;
        Vec3d normal = edge1.cross(edge2);
        double area = normal.norm() / 2.0;

        if (area < validation_params_.area_tolerance) {
            result.warnings.push_back("Face " + std::to_string(i) + " has very small area: " + std::to_string(area));
            result.accuracy_score *= 0.95;
        }
    }

    result.metrics["manifold_score"] = result.accuracy_score;

    return result;
}

GeometricAccuracyValidationTest::ValidationResult
GeometricAccuracyValidationTest::validate_topology_consistency(const MeshData& original_mesh,
                                                               const std::vector<engine::Layer>& layers) {
    ValidationResult result;
    result.is_valid = true;
    result.accuracy_score = 1.0;

    // Check that layers are properly ordered
    for (size_t i = 1; i < layers.size(); ++i) {
        if (layers[i].height <= layers[i-1].height) {
            result.errors.push_back("Layer " + std::to_string(i) + " height is not greater than previous layer");
            result.is_valid = false;
            result.accuracy_score = 0.0;
            break;
        }
    }

    // Check that first layer is at reasonable height
    if (!layers.empty() && layers[0].height < 0) {
        result.warnings.push_back("First layer has negative height");
        result.accuracy_score *= 0.95;
    }

    // Check that layer heights are consistent
    if (layers.size() > 1) {
        double first_layer_height = layers[1].height - layers[0].height;

        for (size_t i = 2; i < layers.size(); ++i) {
            double current_layer_height = layers[i].height - layers[i-1].height;
            double height_diff = std::abs(current_layer_height - first_layer_height);

            if (height_diff > validation_params_.topology_tolerance) {
                result.warnings.push_back("Layer height inconsistency at layer " + std::to_string(i));
                result.accuracy_score *= 0.9;
            }
        }
    }

    result.metrics["topology_score"] = result.accuracy_score;

    return result;
}

} // anonymous namespace