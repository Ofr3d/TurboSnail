/**
 * @file test_mesh_slicing.cpp
 * @brief Unit tests for mesh slicing operations
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "../../engine/mesh_slicing.hpp"
#include "../../engine/layer_system.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class MeshSlicingTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("mesh_slicing_test");
        mesh_slicer_ = std::make_unique<engine::MeshSlicer>();
        layer_system_ = std::make_unique<engine::LayerSystem>();
    }

    void TearDown() override {
        layer_system_.reset();
        mesh_slicer_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::MeshSlicer> mesh_slicer_;
    std::unique_ptr<engine::LayerSystem> layer_system_;
};

// Test MeshSlicer initialization
TURBOSNAIL_TEST_F(MeshSlicingTest, MeshSlicer_Initialization) {
    EXPECT_TRUE(mesh_slicer_->is_initialized());
    EXPECT_EQ(mesh_slicer_->get_status(), engine::SlicingStatus::READY);
}

// Test basic layer generation
TURBOSNAIL_TEST_F(MeshSlicingTest, Basic_Layer_Generation) {
    // Create a simple cube mesh
    engine::geometry::Mesh cube_mesh;
    create_cube_mesh(cube_mesh, 10.0);

    engine::SlicingParameters params;
    params.layer_height = 1.0;
    params.first_layer_height = 1.0;
    params.min_layer_height = 0.1;
    params.max_layer_height = 5.0;

    auto layers = mesh_slicer_->generate_layers(cube_mesh, params);

    // Should have 10 layers for a 10mm cube with 1mm layer height
    EXPECT_EQ(layers.size(), 10);

    // Verify layer heights
    for (size_t i = 0; i < layers.size(); ++i) {
        EXPECT_NEAR(layers[i].height, params.layer_height, 1e-6);
        EXPECT_NEAR(layers[i].z_position, static_cast<double>(i) * params.layer_height, 1e-6);
    }
}

// Test adaptive layer height
TURBOSNAIL_TEST_F(MeshSlicingTest, Adaptive_Layer_Height) {
    engine::geometry::Mesh complex_mesh;
    create_complex_mesh(complex_mesh);

    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.first_layer_height = 0.3;
    params.adaptive_layer_height = true;
    params.min_layer_height = 0.1;
    params.max_layer_height = 0.4;

    auto layers = mesh_slicer_->generate_layers(complex_mesh, params);

    EXPECT_GT(layers.size(), 0);

    // Verify adaptive layer height variations
    bool has_variation = false;
    double prev_height = layers[0].height;

    for (size_t i = 1; i < layers.size(); ++i) {
        if (std::abs(layers[i].height - prev_height) > 1e-6) {
            has_variation = true;
            break;
        }
        prev_height = layers[i].height;
    }

    EXPECT_TRUE(has_variation) << "Adaptive layer height should produce variations";
}

// Test layer intersection calculation
TURBOSNAIL_TEST_F(MeshSlicingTest, Layer_Intersection_Calculation) {
    engine::geometry::Mesh cube_mesh;
    create_cube_mesh(cube_mesh, 5.0);

    engine::SlicingParameters params;
    params.layer_height = 1.0;

    auto layers = mesh_slicer_->generate_layers(cube_mesh, params);

    // Test intersection at middle layer
    double test_z = 2.5;
    auto intersections = mesh_slicer_->calculate_intersections(cube_mesh, test_z);

    EXPECT_GT(intersections.size(), 0);

    // Verify intersection points form closed loops
    for (const auto& loop : intersections) {
        EXPECT_GT(loop.size(), 2);  // Need at least 3 points for a closed polygon
        EXPECT_TRUE(is_polygon_closed(loop));
    }
}

// Test slicing with overhangs
TURBOSNAIL_TEST_F(MeshSlicingTest, Slicing_With_Overhangs) {
    engine::geometry::Mesh overhang_mesh;
    create_overhang_mesh(overhang_mesh);

    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.detect_overhangs = true;
    params.overhang_threshold = 45.0;  // degrees

    auto layers = mesh_slicer_->generate_layers(overhang_mesh, params);

    EXPECT_GT(layers.size(), 0);

    // Verify overhang detection
    bool has_overhangs = false;
    for (const auto& layer : layers) {
        if (layer.has_overhangs) {
            has_overhangs = true;
            break;
        }
    }

    EXPECT_TRUE(has_overhangs) << "Should detect overhangs in overhang mesh";
}

// Test variable layer height
TURBOSNAIL_TEST_F(MeshSlicingTest, Variable_Layer_Height) {
    engine::geometry::Mesh variable_mesh;
    create_variable_detail_mesh(variable_mesh);

    engine::SlicingParameters params;
    params.base_layer_height = 0.3;
    params.detail_layer_height = 0.1;
    params.variable_layer_height = true;
    params.detail_threshold = 2.0;  // Use detail layers for features < 2mm

    auto layers = mesh_slicer_->generate_layers(variable_mesh, params);

    EXPECT_GT(layers.size(), 0);

    // Verify variable layer height application
    bool has_detail_layers = false;
    for (const auto& layer : layers) {
        if (layer.height <= params.detail_layer_height + 1e-6) {
            has_detail_layers = true;
            break;
        }
    }

    EXPECT_TRUE(has_detail_layers) << "Should use detail layers for small features";
}

// Test mesh repair before slicing
TURBOSNAIL_TEST_F(MeshSlicingTest, Mesh_Repair_Before_Slicing) {
    engine::geometry::Mesh broken_mesh;
    create_broken_mesh(broken_mesh);

    EXPECT_FALSE(mesh_slicer_->validate_mesh(broken_mesh));

    // Repair the mesh
    bool repaired = mesh_slicer_->repair_mesh(broken_mesh);
    EXPECT_TRUE(repaired);
    EXPECT_TRUE(mesh_slicer_->validate_mesh(broken_mesh));

    // Now slice the repaired mesh
    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto layers = mesh_slicer_->generate_layers(broken_mesh, params);
    EXPECT_GT(layers.size(), 0);
}

// Test slicing performance with large mesh
TURBOSNAIL_TEST_F(MeshSlicingTest, Large_Mesh_Slicing_Performance) {
    engine::geometry::Mesh large_mesh;
    create_large_mesh(large_mesh, 100000);  // 100k triangles

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto start_time = std::chrono::high_resolution_clock::now();
    auto layers = mesh_slicer_->generate_layers(large_mesh, params);
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Performance requirement: should process 100k triangles in under 5 seconds
    EXPECT_LT(duration.count(), 5000) << "Large mesh slicing should complete in under 5 seconds";
    EXPECT_GT(layers.size(), 0);
}

// Test layer statistics
TURBOSNAIL_TEST_F(MeshSlicingTest, Layer_Statistics) {
    engine::geometry::Mesh test_mesh;
    create_test_mesh(test_mesh);

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto layers = mesh_slicer_->generate_layers(test_mesh, params);
    auto stats = mesh_slicer_->calculate_layer_statistics(layers);

    EXPECT_EQ(stats.total_layers, layers.size());
    EXPECT_GT(stats.total_layer_height, 0.0);
    EXPECT_GE(stats.min_layer_height, params.min_layer_height - 1e-6);
    EXPECT_LE(stats.max_layer_height, params.max_layer_height + 1e-6);
    EXPECT_GT(stats.average_layer_height, 0.0);
}

// Test error handling for invalid meshes
TURBOSNAIL_TEST_F(MeshSlicingTest, Error_Handing_Invalid_Meshes) {
    engine::geometry::Mesh empty_mesh;
    engine::SlicingParameters params;

    // Should handle empty mesh gracefully
    auto empty_layers = mesh_slicer_->generate_layers(empty_mesh, params);
    EXPECT_EQ(empty_layers.size(), 0);

    // Test invalid parameters
    params.layer_height = -0.1;  // Invalid negative height
    engine::geometry::Mesh valid_mesh;
    create_cube_mesh(valid_mesh, 10.0);

    auto invalid_layers = mesh_slicer_->generate_layers(valid_mesh, params);
    EXPECT_EQ(invalid_layers.size(), 0);
}

// Test layer preview generation
TURBOSNAIL_TEST_F(MeshSlicingTest, Layer_Preview_Generation) {
    engine::geometry::Mesh test_mesh;
    create_test_mesh(test_mesh);

    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto layers = mesh_slicer_->generate_layers(test_mesh, params);

    // Generate preview for middle layer
    size_t preview_layer = layers.size() / 2;
    auto preview = mesh_slicer_->generate_layer_preview(layers, preview_layer);

    EXPECT_TRUE(preview.is_valid);
    EXPECT_GT(preview.polygons.size(), 0);
    EXPECT_GT(preview.total_area, 0.0);
}

// Test slicing with supports
TURBOSNAIL_TEST_F(MeshSlicingTest, Slicing_With_Supports) {
    engine::geometry::Mesh support_mesh;
    create_mesh_requiring_supports(support_mesh);

    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.generate_supports = true;
    params.support_angle_threshold = 45.0;

    auto layers = mesh_slicer_->generate_layers(support_mesh, params);

    EXPECT_GT(layers.size(), 0);

    // Verify support generation
    bool has_supports = false;
    for (const auto& layer : layers) {
        if (layer.has_supports) {
            has_supports = true;
            break;
        }
    }

    EXPECT_TRUE(has_supports) << "Should generate supports for overhang mesh";
}

// Helper methods for test mesh generation
void MeshSlicingTest::create_cube_mesh(engine::geometry::Mesh& mesh, double size) {
    // Create cube vertices
    double half_size = size / 2.0;
    std::vector<engine::geometry::Point3D> vertices = {
        {-half_size, -half_size, -half_size},
        {half_size, -half_size, -half_size},
        {half_size, half_size, -half_size},
        {-half_size, half_size, -half_size},
        {-half_size, -half_size, half_size},
        {half_size, -half_size, half_size},
        {half_size, half_size, half_size},
        {-half_size, half_size, half_size}
    };

    // Create cube faces (12 triangles for 6 faces)
    std::vector<std::array<int, 3>> faces = {
        {0, 2, 1}, {0, 3, 2},  // Bottom
        {4, 5, 6}, {4, 6, 7},  // Top
        {0, 1, 5}, {0, 5, 4},  // Front
        {2, 3, 7}, {2, 7, 6},  // Back
        {0, 4, 7}, {0, 7, 3},  // Left
        {1, 2, 6}, {1, 6, 5}   // Right
    };

    for (const auto& face : faces) {
        mesh.triangles.emplace_back(
            vertices[face[0]],
            vertices[face[1]],
            vertices[face[2]]
        );
    }
}

void MeshSlicingTest::create_complex_mesh(engine::geometry::Mesh& mesh) {
    // Create a more complex mesh for testing adaptive layer height
    create_cube_mesh(mesh, 10.0);
    // Add some detail features
    engine::geometry::Point3D detail_top(0.0, 0.0, 12.0);
    engine::geometry::Point3D detail_base1(-1.0, -1.0, 10.0);
    engine::geometry::Point3D detail_base2(1.0, -1.0, 10.0);
    engine::geometry::Point3D detail_base3(1.0, 1.0, 10.0);

    mesh.triangles.emplace_back(detail_base1, detail_base2, detail_top);
    mesh.triangles.emplace_back(detail_base2, detail_base3, detail_top);
    mesh.triangles.emplace_back(detail_base3, detail_base1, detail_top);
}

void MeshSlicingTest::create_overhang_mesh(engine::geometry::Mesh& mesh) {
    // Create a mesh with significant overhangs
    create_cube_mesh(mesh, 5.0);

    // Add overhanging feature
    engine::geometry::Point3D overhang_top(3.0, 0.0, 3.0);
    engine::geometry::Point3D overhang_base1(2.0, -1.0, 2.0);
    engine::geometry::Point3D overhang_base2(2.0, 1.0, 2.0);

    mesh.triangles.emplace_back(overhang_base1, overhang_base2, overhang_top);
}

void MeshSlicingTest::create_variable_detail_mesh(engine::geometry::Mesh& mesh) {
    // Create mesh with both large features and fine details
    create_cube_mesh(mesh, 10.0);

    // Add fine detail features
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            double x = -4.0 + i * 2.0;
            double y = -4.0 + j * 2.0;

            engine::geometry::Point3D base(x, y, 5.0);
            engine::geometry::Point3D tip(x, y, 5.5);
            engine::geometry::Point3D corner1(x + 0.1, y, 5.0);
            engine::geometry::Point3D corner2(x, y + 0.1, 5.0);

            mesh.triangles.emplace_back(base, corner1, tip);
            mesh.triangles.emplace_back(base, tip, corner2);
        }
    }
}

void MeshSlicingTest::create_broken_mesh(engine::geometry::Mesh& mesh) {
    // Create a mesh with known issues (non-manifold edges, holes)
    create_cube_mesh(mesh, 5.0);

    // Remove some triangles to create holes
    if (mesh.triangles.size() > 2) {
        mesh.triangles.pop_back();
        mesh.triangles.pop_back();
    }
}

void MeshSlicingTest::create_large_mesh(engine::geometry::Mesh& mesh, size_t triangle_count) {
    // Create a subdivided plane for performance testing
    const int divisions = static_cast<int>(std::sqrt(triangle_count / 2));
    const double size = 100.0;
    const double step = size / divisions;

    for (int i = 0; i < divisions; ++i) {
        for (int j = 0; j < divisions; ++j) {
            double x1 = i * step - size / 2.0;
            double y1 = j * step - size / 2.0;
            double x2 = (i + 1) * step - size / 2.0;
            double y2 = (j + 1) * step - size / 2.0;

            engine::geometry::Point3D p1(x1, y1, 0.0);
            engine::geometry::Point3D p2(x2, y1, 0.0);
            engine::geometry::Point3D p3(x2, y2, 0.0);
            engine::geometry::Point3D p4(x1, y2, 0.0);

            // Two triangles per quad
            mesh.triangles.emplace_back(p1, p2, p3);
            mesh.triangles.emplace_back(p1, p3, p4);
        }
    }
}

void MeshSlicingTest::create_test_mesh(engine::geometry::Mesh& mesh) {
    // Create a standard test mesh
    create_cube_mesh(mesh, 10.0);
}

void MeshSlicingTest::create_mesh_requiring_supports(engine::geometry::Mesh& mesh) {
    // Create a mesh that definitely requires supports
    create_cube_mesh(mesh, 5.0);

    // Add extreme overhang
    engine::geometry::Point3D overhang_tip(7.0, 0.0, 8.0);
    engine::geometry::Point3D base1(5.0, -1.0, 5.0);
    engine::geometry::Point3D base2(5.0, 1.0, 5.0);

    mesh.triangles.emplace_back(base1, base2, overhang_tip);
}

bool MeshSlicingTest::is_polygon_closed(const std::vector<engine::geometry::Point2D>& polygon) {
    if (polygon.size() < 3) return false;

    // Check if first and last points are close enough
    double dx = polygon.front().x - polygon.back().x;
    double dy = polygon.front().y - polygon.back().y;
    double distance = std::sqrt(dx * dx + dy * dy);

    return distance < 1e-6;
}