/**
 * @file test_mesh_processing.cpp
 * @brief Unit tests for mesh processing functionality
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/mesh.hpp"

using namespace turbo_snail::testing;

class MeshProcessingTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("mesh_test");
        mesh_processor_ = std::make_unique<geometry::MeshProcessor>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        mesh_processor_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<geometry::MeshProcessor> mesh_processor_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test mesh loading and basic validation
TURBOSNAIL_TEST_F(MeshProcessingTest, LoadMesh_STL) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    TURBOSNAIL_ASSERT_SUCCESS(mesh.is_valid());
    EXPECT_GT(mesh.triangles.size(), 0);
    EXPECT_GT(mesh.vertices.size(), 0);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, LoadMesh_NonExistentFile) {
    auto mesh = mesh_processor_->load_mesh_from_file("nonexistent.stl");

    TURBOSNAIL_ASSERT_FAILS(mesh.is_valid());
    EXPECT_TRUE(mesh.triangles.empty());
    EXPECT_TRUE(mesh.vertices.empty());
}

// Test mesh validation
TURBOSNAIL_TEST_F(MeshProcessingTest, ValidateMesh_Cube) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto validation = mesh_processor_->validate_mesh(mesh);

    EXPECT_TRUE(validation.is_valid);
    EXPECT_TRUE(validation.errors.empty());
    EXPECT_GT(validation.triangle_count, 0);
    EXPECT_GT(validation.vertex_count, 0);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, ValidateMesh_Empty) {
    geometry::Mesh empty_mesh;
    auto validation = mesh_processor_->validate_mesh(empty_mesh);

    EXPECT_FALSE(validation.is_valid);
    EXPECT_FALSE(validation.errors.empty());
}

// Test mesh repair functionality
TURBOSNAIL_TEST_F(MeshProcessingTest, RepairMesh_ManifoldIssues) {
    // Create a mesh with known manifold issues
    auto mesh = create_test_mesh_with_issues();
    auto original_validation = mesh_processor_->validate_mesh(mesh);

    EXPECT_FALSE(original_validation.is_valid);

    // Repair the mesh
    auto repaired_mesh = mesh_processor_->repair_mesh(mesh);
    auto repaired_validation = mesh_processor_->validate_mesh(repaired_mesh);

    // The repaired mesh should be better (though not necessarily perfect)
    EXPECT_GT(repaired_validation.triangle_count, 0);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, RepairMesh_AlreadyValid) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_validation = mesh_processor_->validate_mesh(mesh);

    EXPECT_TRUE(original_validation.is_valid);

    // Repair an already valid mesh
    auto repaired_mesh = mesh_processor_->repair_mesh(mesh);
    auto repaired_validation = mesh_processor_->validate_mesh(repaired_mesh);

    EXPECT_TRUE(repaired_validation.is_valid);
    EXPECT_EQ(repaired_validation.triangle_count, original_validation.triangle_count);
}

// Test mesh simplification
TURBOSNAIL_TEST_F(MeshProcessingTest, SimplifyMesh) {
    auto mesh = mesh_processor_->load_mesh_from_file(sphere_stl_);
    size_t original_triangle_count = mesh.triangles.size();

    // Simplify to 50% of original
    auto simplified_mesh = mesh_processor_->simplify_mesh(mesh, 0.5);
    size_t simplified_triangle_count = simplified_mesh.triangles.size();

    EXPECT_GT(simplified_triangle_count, 0);
    EXPECT_LT(simplified_triangle_count, original_triangle_count);
    EXPECT_NEAR(static_cast<double>(simplified_triangle_count) / original_triangle_count, 0.5, 0.2);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, SimplifyMesh_ZeroRatio) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test edge case: zero ratio
    auto simplified_mesh = mesh_processor_->simplify_mesh(mesh, 0.0);

    // Should still have some triangles (minimum mesh)
    EXPECT_GT(simplified_mesh.triangles.size(), 0);
}

// Test mesh transformation
TURBOSNAIL_TEST_F(MeshProcessingTest, TransformMesh_Scale) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh_processor_->get_bounding_box(mesh);

    // Scale by 2x
    geometry::Transform transform;
    transform.scale = {2.0, 2.0, 2.0};
    auto transformed_mesh = mesh_processor_->transform_mesh(mesh, transform);
    auto transformed_bbox = mesh_processor_->get_bounding_box(transformed_mesh);

    EXPECT_NEAR(transformed_bbox.max_point.x - transformed_bbox.min_point.x,
                2.0 * (original_bbox.max_point.x - original_bbox.min_point.x), 0.001);
    EXPECT_NEAR(transformed_bbox.max_point.y - transformed_bbox.min_point.y,
                2.0 * (original_bbox.max_point.y - original_bbox.min_point.y), 0.001);
    EXPECT_NEAR(transformed_bbox.max_point.z - transformed_bbox.min_point.z,
                2.0 * (original_bbox.max_point.z - original_bbox.min_point.z), 0.001);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, TransformMesh_Translate) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh_processor_->get_bounding_box(mesh);

    // Translate by (5, 10, 15)
    geometry::Transform transform;
    transform.translation = {5.0, 10.0, 15.0};
    auto transformed_mesh = mesh_processor_->transform_mesh(mesh, transform);
    auto transformed_bbox = mesh_processor_->get_bounding_box(transformed_mesh);

    EXPECT_NEAR(transformed_bbox.min_point.x, original_bbox.min_point.x + 5.0, 0.001);
    EXPECT_NEAR(transformed_bbox.min_point.y, original_bbox.min_point.y + 10.0, 0.001);
    EXPECT_NEAR(transformed_bbox.min_point.z, original_bbox.min_point.z + 15.0, 0.001);
}

// Test bounding box calculation
TURBOSNAIL_TEST_F(MeshProcessingTest, GetBoundingBox_Cube) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto bbox = mesh_processor_->get_bounding_box(mesh);

    EXPECT_GT(bbox.max_point.x, bbox.min_point.x);
    EXPECT_GT(bbox.max_point.y, bbox.min_point.y);
    EXPECT_GT(bbox.max_point.z, bbox.min_point.z);

    // For a 10mm cube, the bounding box should be close to 10mm in each dimension
    EXPECT_NEAR(bbox.max_point.x - bbox.min_point.x, 10.0, 1.0);
    EXPECT_NEAR(bbox.max_point.y - bbox.min_point.y, 10.0, 1.0);
    EXPECT_NEAR(bbox.max_point.z - bbox.min_point.z, 10.0, 1.0);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, GetBoundingBox_Empty) {
    geometry::Mesh empty_mesh;
    auto bbox = mesh_processor_->get_bounding_box(empty_mesh);

    EXPECT_EQ(bbox.min_point.x, bbox.max_point.x);
    EXPECT_EQ(bbox.min_point.y, bbox.max_point.y);
    EXPECT_EQ(bbox.min_point.z, bbox.max_point.z);
}

// Test volume calculation
TURBOSNAIL_TEST_F(MeshProcessingTest, CalculateVolume_Cube) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    double volume = mesh_processor_->calculate_volume(mesh);

    // For a 10mm cube, volume should be close to 1000 mm³
    EXPECT_NEAR(volume, 1000.0, 100.0);
    EXPECT_GT(volume, 0.0);
}

TURBOSNAIL_TEST_F(MeshProcessingTest, CalculateVolume_Sphere) {
    auto mesh = mesh_processor_->load_mesh_from_file(sphere_stl_);
    double volume = mesh_processor_->calculate_volume(mesh);

    // For a 5mm radius sphere, volume should be close to (4/3)πr³ ≈ 523.6 mm³
    double expected_volume = (4.0 / 3.0) * 3.14159 * 125.0;
    EXPECT_NEAR(volume, expected_volume, expected_volume * 0.2); // 20% tolerance
    EXPECT_GT(volume, 0.0);
}

// Test surface area calculation
TURBOSNAIL_TEST_F(MeshProcessingTest, CalculateSurfaceArea_Cube) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    double surface_area = mesh_processor_->calculate_surface_area(mesh);

    // For a 10mm cube, surface area should be close to 600 mm²
    EXPECT_NEAR(surface_area, 600.0, 60.0);
    EXPECT_GT(surface_area, 0.0);
}

// Test normal calculation
TURBOSNAIL_TEST_F(MeshProcessingTest, CalculateNormals) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Ensure normals are calculated
    auto mesh_with_normals = mesh_processor_->calculate_normals(mesh);

    EXPECT_EQ(mesh_with_normals.vertices.size(), mesh.vertices.size());
    EXPECT_EQ(mesh_with_normals.triangles.size(), mesh.triangles.size());

    // Check that normals are unit vectors
    for (const auto& vertex : mesh_with_normals.vertices) {
        double length = std::sqrt(vertex.normal.x * vertex.normal.x +
                                  vertex.normal.y * vertex.normal.y +
                                  vertex.normal.z * vertex.normal.z);
        if (length > 0) {
            EXPECT_NEAR(length, 1.0, 0.001);
        }
    }
}

// Test mesh centering
TURBOSNAIL_TEST_F(MeshProcessingTest, CenterMesh) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh_processor_->get_bounding_box(mesh);

    // Center the mesh
    auto centered_mesh = mesh_processor_->center_mesh(mesh);
    auto centered_bbox = mesh_processor_->get_bounding_box(centered_mesh);

    // The centered mesh should have its center at (0, 0, 0)
    double center_x = (centered_bbox.min_point.x + centered_bbox.max_point.x) / 2.0;
    double center_y = (centered_bbox.min_point.y + centered_bbox.max_point.y) / 2.0;
    double center_z = (centered_bbox.min_point.z + centered_bbox.max_point.z) / 2.0;

    EXPECT_NEAR(center_x, 0.0, 0.001);
    EXPECT_NEAR(center_y, 0.0, 0.001);
    EXPECT_NEAR(center_z, 0.0, 0.001);
}

// Test mesh flipping
TURBOSNAIL_TEST_F(MeshProcessingTest, FlipMesh) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh_processor_->get_bounding_box(mesh);

    // Flip the mesh along X axis
    auto flipped_mesh = mesh_processor_->flip_mesh(mesh, geometry::Axis::X);
    auto flipped_bbox = mesh_processor_->get_bounding_box(flipped_mesh);

    // The bounding box should be mirrored along X axis
    EXPECT_NEAR(flipped_bbox.min_point.x, -original_bbox.max_point.x, 0.001);
    EXPECT_NEAR(flipped_bbox.max_point.x, -original_bbox.min_point.x, 0.001);
    EXPECT_NEAR(flipped_bbox.min_point.y, original_bbox.min_point.y, 0.001);
    EXPECT_NEAR(flipped_bbox.max_point.y, original_bbox.max_point.y, 0.001);
}

// Test mesh statistics
TURBOSNAIL_TEST_F(MeshProcessingTest, GetMeshStatistics) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto stats = mesh_processor_->get_mesh_statistics(mesh);

    EXPECT_GT(stats.triangle_count, 0);
    EXPECT_GT(stats.vertex_count, 0);
    EXPECT_GT(stats.volume, 0.0);
    EXPECT_GT(stats.surface_area, 0.0);
    EXPECT_GT(stats.bounding_volume, 0.0);
}

// Test edge cases
TURBOSNAIL_TEST_F(MeshProcessingTest, ProcessEmptyMesh) {
    geometry::Mesh empty_mesh;

    // All operations should handle empty meshes gracefully
    auto validation = mesh_processor_->validate_mesh(empty_mesh);
    auto bbox = mesh_processor_->get_bounding_box(empty_mesh);
    auto volume = mesh_processor_->calculate_volume(empty_mesh);
    auto surface_area = mesh_processor_->calculate_surface_area(empty_mesh);
    auto stats = mesh_processor_->get_mesh_statistics(empty_mesh);

    EXPECT_FALSE(validation.is_valid);
    EXPECT_EQ(volume, 0.0);
    EXPECT_EQ(surface_area, 0.0);
    EXPECT_EQ(stats.triangle_count, 0);
    EXPECT_EQ(stats.vertex_count, 0);
}

// Performance tests
TURBOSNAIL_PERFORMANCE_TEST_F(MeshProcessingTest, LoadMeshPerformance, 50.0) {
    PerformanceTimer timer;

    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadMeshPerformance", elapsed, 50.0);
    TURBOSNAIL_ASSERT_SUCCESS(mesh.is_valid());
}

TURBOSNAIL_PERFORMANCE_TEST_F(MeshProcessingTest, MeshValidationPerformance, 25.0) {
    auto mesh = mesh_processor_->load_mesh_from_file(sphere_stl_);

    PerformanceTimer timer;
    auto validation = mesh_processor_->validate_mesh(mesh);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshValidationPerformance", elapsed, 25.0);
    EXPECT_TRUE(validation.is_valid);
}

// Memory usage test
TURBOSNAIL_TEST_F(MeshProcessingTest, MemoryUsageReasonable) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto stats = mesh_processor_->get_mesh_statistics(mesh);

    // A simple cube should not use excessive memory
    EXPECT_LT(stats.triangle_count, 1000);
    EXPECT_LT(stats.vertex_count, 1000);
}

// Helper function to create a test mesh with issues
geometry::Mesh MeshProcessingTest::create_test_mesh_with_issues() {
    geometry::Mesh mesh;

    // Create a simple non-manifold mesh (two triangles sharing only one vertex)
    mesh.vertices = {
        {{0, 0, 0}, {0, 0, 1}},  // vertex 0
        {{1, 0, 0}, {0, 0, 1}},  // vertex 1
        {{0, 1, 0}, {0, 0, 1}},  // vertex 2
        {{1, 1, 1}, {0, 0, 1}}   // vertex 3
    };

    mesh.triangles = {
        {0, 1, 2},  // triangle 0-1-2
        {1, 3, 2}   // triangle 1-3-2
    };

    return mesh;
}