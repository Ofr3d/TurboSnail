/**
 * @file test_mesh_structures.cpp
 * @brief Unit tests for mesh data structures
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/mesh.hpp"

using namespace turbo_snail::testing;

class MeshStructuresTest : public ::testing::Test {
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

// Test Vertex structure
TURBOSNAIL_TEST_F(MeshStructuresTest, Vertex_BasicOperations) {
    io::Vertex vertex{{1.0, 2.0, 3.0}, {0.0, 0.0, 1.0}};

    // Test position access
    EXPECT_NEAR(vertex.position.x, 1.0, 1e-6);
    EXPECT_NEAR(vertex.position.y, 2.0, 1e-6);
    EXPECT_NEAR(vertex.position.z, 3.0, 1e-6);

    // Test normal access
    EXPECT_NEAR(vertex.normal.x, 0.0, 1e-6);
    EXPECT_NEAR(vertex.normal.y, 0.0, 1e-6);
    EXPECT_NEAR(vertex.normal.z, 1.0, 1e-6);

    // Test validation
    EXPECT_TRUE(vertex.is_valid());

    // Test invalid vertex
    io::Vertex invalid{{std::numeric_limits<double>::infinity(), 2.0, 3.0}, {0.0, 0.0, 1.0}};
    EXPECT_FALSE(invalid.is_valid());
}

// Test Triangle structure
TURBOSNAIL_TEST_F(MeshStructuresTest, Triangle_BasicOperations) {
    io::Vertex v1{{0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}};
    io::Vertex v2{{1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}};
    io::Vertex v3{{0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}};

    io::Triangle triangle{v1, v2, v3};

    // Test vertex access
    EXPECT_EQ(triangle.vertices[0].position.x, 0.0);
    EXPECT_EQ(triangle.vertices[1].position.x, 1.0);
    EXPECT_EQ(triangle.vertices[2].position.x, 0.0);

    // Test normal calculation
    io::Vector3 normal = triangle.normal();
    EXPECT_NEAR(normal.x, 0.0, 1e-6);
    EXPECT_NEAR(normal.y, 0.0, 1e-6);
    EXPECT_NEAR(normal.z, 1.0, 1e-6);

    // Test area calculation
    double area = triangle.area();
    EXPECT_NEAR(area, 0.5, 1e-6);

    // Test center calculation
    io::Vector3 center = triangle.center();
    EXPECT_NEAR(center.x, 1.0/3.0, 1e-6);
    EXPECT_NEAR(center.y, 1.0/3.0, 1e-6);
    EXPECT_NEAR(center.z, 0.0, 1e-6);

    // Test validation
    EXPECT_TRUE(triangle.is_valid());

    // Test degenerate triangle
    io::Triangle degenerate{v1, v1, v1};
    EXPECT_FALSE(degenerate.is_valid());
}

// Test Mesh structure
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_BasicOperations) {
    io::Mesh mesh;

    // Test empty mesh
    EXPECT_TRUE(mesh.vertices.empty());
    EXPECT_TRUE(mesh.triangles.empty());
    EXPECT_EQ(mesh.get_triangle_count(), 0);
    EXPECT_EQ(mesh.get_vertex_count(), 0);
    EXPECT_TRUE(mesh.is_empty());

    // Add vertices and triangles
    io::Vertex v1{{0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}};
    io::Vertex v2{{1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}};
    io::Vertex v3{{0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}};

    mesh.vertices = {v1, v2, v3};
    mesh.triangles.push_back({0, 1, 2});

    // Test mesh properties
    EXPECT_EQ(mesh.get_vertex_count(), 3);
    EXPECT_EQ(mesh.get_triangle_count(), 1);
    EXPECT_FALSE(mesh.is_empty());

    // Test bounding box calculation
    auto bbox = mesh.get_bounding_box();
    EXPECT_NEAR(bbox.min.x, 0.0, 1e-6);
    EXPECT_NEAR(bbox.max.x, 1.0, 1e-6);
    EXPECT_NEAR(bbox.volume(), 0.0, 1e-6); // Flat triangle

    // Test validation
    EXPECT_TRUE(mesh.is_valid());

    // Test invalid mesh (triangle with out-of-bounds indices)
    mesh.triangles.push_back({0, 1, 5}); // Index 5 doesn't exist
    EXPECT_FALSE(mesh.is_valid());
}

// Test Mesh loading from file
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_LoadFromFile) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    TURBOSNAIL_ASSERT_SUCCESS(mesh.is_valid());
    EXPECT_GT(mesh.triangles.size(), 0);
    EXPECT_GT(mesh.vertices.size(), 0);
    EXPECT_GT(mesh.get_triangle_count(), 0);
    EXPECT_GT(mesh.get_vertex_count(), 0);
    EXPECT_FALSE(mesh.is_empty());

    // Test that loaded mesh has reasonable properties
    auto bbox = mesh.get_bounding_box();
    EXPECT_GT(bbox.volume(), 0.0);
    EXPECT_GT(bbox.size().x, 0.0);
    EXPECT_GT(bbox.size().y, 0.0);
    EXPECT_GT(bbox.size().z, 0.0);
}

// Test Mesh transformation
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Transformation) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh.get_bounding_box();

    // Test scaling
    auto scaled_mesh = mesh.scale(2.0);
    auto scaled_bbox = scaled_mesh.get_bounding_box();

    EXPECT_NEAR(scaled_bbox.size().x, original_bbox.size().x * 2.0, 1e-6);
    EXPECT_NEAR(scaled_bbox.size().y, original_bbox.size().y * 2.0, 1e-6);
    EXPECT_NEAR(scaled_bbox.size().z, original_bbox.size().z * 2.0, 1e-6);

    // Test translation
    io::Vector3 translation{5.0, 10.0, 15.0};
    auto translated_mesh = mesh.translate(translation);
    auto translated_bbox = translated_mesh.get_bounding_box();

    EXPECT_NEAR(translated_bbox.min.x, original_bbox.min.x + 5.0, 1e-6);
    EXPECT_NEAR(translated_bbox.min.y, original_bbox.min.y + 10.0, 1e-6);
    EXPECT_NEAR(translated_bbox.min.z, original_bbox.min.z + 15.0, 1e-6);

    // Test rotation
    auto rotated_mesh = mesh.rotate(M_PI/2.0, io::Vector3{0.0, 0.0, 1.0}); // 90 degrees around Z
    EXPECT_TRUE(rotated_mesh.is_valid());
}

// Test Mesh operations
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Operations) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test mesh validation
    auto validation = mesh.validate();
    EXPECT_TRUE(validation.is_valid);
    EXPECT_TRUE(validation.errors.empty());

    // Test mesh repair
    auto repaired_mesh = mesh.repair();
    EXPECT_TRUE(repaired_mesh.is_valid());

    // Test mesh simplification
    if (mesh.get_triangle_count() > 10) {
        auto simplified_mesh = mesh.simplify(0.5); // Reduce to 50%
        EXPECT_GT(simplified_mesh.get_triangle_count(), 0);
        EXPECT_LE(simplified_mesh.get_triangle_count(), mesh.get_triangle_count());
    }

    // Test mesh statistics
    auto stats = mesh.get_statistics();
    EXPECT_GT(stats.triangle_count, 0);
    EXPECT_GT(stats.vertex_count, 0);
    EXPECT_GT(stats.volume, 0.0);
    EXPECT_GT(stats.surface_area, 0.0);
    EXPECT_GT(stats.bounding_volume, 0.0);
}

// Test Mesh merging
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Merging) {
    auto cube_mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto sphere_mesh = mesh_processor_->load_mesh_from_file(sphere_stl_);

    // Test mesh merging
    auto merged_mesh = cube_mesh.merge(sphere_mesh);
    EXPECT_TRUE(merged_mesh.is_valid());
    EXPECT_EQ(merged_mesh.get_triangle_count(),
              cube_mesh.get_triangle_count() + sphere_mesh.get_triangle_count());
    EXPECT_EQ(merged_mesh.get_vertex_count(),
              cube_mesh.get_vertex_count() + sphere_mesh.get_vertex_count());

    // Test merged mesh bounding box
    auto merged_bbox = merged_mesh.get_bounding_box();
    auto cube_bbox = cube_mesh.get_bounding_box();
    auto sphere_bbox = sphere_mesh.get_bounding_box();

    EXPECT_NEAR(merged_bbox.min.x, std::min(cube_bbox.min.x, sphere_bbox.min.x), 1e-6);
    EXPECT_NEAR(merged_bbox.max.x, std::max(cube_bbox.max.x, sphere_bbox.max.x), 1e-6);
}

// Test Mesh subdivision
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Subdivision) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    size_t original_triangle_count = mesh.get_triangle_count();

    // Test mesh subdivision
    auto subdivided_mesh = mesh.subdivide(1); // One level of subdivision
    EXPECT_TRUE(subdivided_mesh.is_valid());
    EXPECT_GT(subdivided_mesh.get_triangle_count(), original_triangle_count);
}

// Test Mesh smoothing
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Smoothing) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test mesh smoothing
    auto smoothed_mesh = mesh.smooth(0.5); // Smoothing factor 0.5
    EXPECT_TRUE(smoothed_mesh.is_valid());
    EXPECT_EQ(smoothed_mesh.get_triangle_count(), mesh.get_triangle_count());
    EXPECT_EQ(smoothed_mesh.get_vertex_count(), mesh.get_vertex_count());
}

// Test Mesh normals calculation
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_NormalsCalculation) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test normals calculation
    auto mesh_with_normals = mesh.calculate_normals();
    EXPECT_TRUE(mesh_with_normals.is_valid());

    // Check that all vertices have valid normals
    for (const auto& vertex : mesh_with_normals.vertices) {
        EXPECT_TRUE(vertex.normal.is_valid());
        double length = vertex.normal.magnitude();
        if (length > 0) {
            EXPECT_NEAR(length, 1.0, 1e-6); // Should be normalized
        }
    }
}

// Test Mesh centering
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Centering) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh.get_bounding_box();

    // Test mesh centering
    auto centered_mesh = mesh.center();
    auto centered_bbox = centered_mesh.get_bounding_box();

    // Check that the centered mesh has its center at origin
    io::Vector3 center = centered_bbox.center();
    EXPECT_NEAR(center.x, 0.0, 1e-6);
    EXPECT_NEAR(center.y, 0.0, 1e-6);
    EXPECT_NEAR(center.z, 0.0, 1e-6);

    // Check that the size remains the same
    EXPECT_NEAR(centered_bbox.size().x, original_bbox.size().x, 1e-6);
    EXPECT_NEAR(centered_bbox.size().y, original_bbox.size().y, 1e-6);
    EXPECT_NEAR(centered_bbox.size().z, original_bbox.size().z, 1e-6);
}

// Test Mesh flipping
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Flipping) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    auto original_bbox = mesh.get_bounding_box();

    // Test mesh flipping along X axis
    auto flipped_mesh = mesh.flip(io::Axis::X);
    auto flipped_bbox = flipped_mesh.get_bounding_box();

    // Check that the bounding box is mirrored
    EXPECT_NEAR(flipped_bbox.min.x, -original_bbox.max.x, 1e-6);
    EXPECT_NEAR(flipped_bbox.max.x, -original_bbox.min.x, 1e-6);
    EXPECT_NEAR(flipped_bbox.min.y, original_bbox.min.y, 1e-6);
    EXPECT_NEAR(flipped_bbox.max.y, original_bbox.max.y, 1e-6);
}

// Test Mesh memory usage
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_MemoryUsage) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test memory usage estimation
    size_t estimated_size = mesh.estimate_memory_usage();
    EXPECT_GT(estimated_size, 0);

    // Test memory optimization
    auto optimized_mesh = mesh.optimize_memory();
    EXPECT_TRUE(optimized_mesh.is_valid());
    EXPECT_EQ(optimized_mesh.get_triangle_count(), mesh.get_triangle_count());
    EXPECT_EQ(optimized_mesh.get_vertex_count(), mesh.get_vertex_count());
    EXPECT_LE(optimized_mesh.estimate_memory_usage(), mesh.estimate_memory_usage());
}

// Test Mesh serialization
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_Serialization) {
    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);

    // Test mesh serialization to JSON
    auto json = mesh.to_json();
    EXPECT_TRUE(json.is_object());
    EXPECT_TRUE(json.contains("vertices"));
    EXPECT_TRUE(json.contains("triangles"));
    EXPECT_TRUE(json.contains("properties"));

    // Test mesh deserialization
    auto deserialized_mesh = io::Mesh::from_json(json);
    EXPECT_TRUE(deserialized_mesh.is_valid());
    EXPECT_EQ(deserialized_mesh.get_triangle_count(), mesh.get_triangle_count());
    EXPECT_EQ(deserialized_mesh.get_vertex_count(), mesh.get_vertex_count());
}

// Test Mesh error handling
TURBOSNAIL_TEST_F(MeshStructuresTest, Mesh_ErrorHandling) {
    // Test loading non-existent file
    auto result = mesh_processor_->load_mesh_from_file("nonexistent.stl");
    TURBOSNAIL_ASSERT_FAILS(result.is_valid());

    // Test mesh with invalid triangle indices
    io::Mesh invalid_mesh;
    invalid_mesh.vertices = {
        {{0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}},
        {{1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}}
    };
    invalid_mesh.triangles = {{0, 1, 2}}; // Index 2 doesn't exist

    auto validation = invalid_mesh.validate();
    EXPECT_FALSE(validation.is_valid);
    EXPECT_FALSE(validation.errors.empty());
}

// Test Mesh performance
TURBOSNAIL_PERFORMANCE_TEST_F(MeshStructuresTest, MeshLoadingPerformance, 50.0) {
    PerformanceTimer timer;

    auto mesh = mesh_processor_->load_mesh_from_file(cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshLoadingPerformance", elapsed, 50.0);
    TURBOSNAIL_ASSERT_SUCCESS(mesh.is_valid());
}

TURBOSNAIL_PERFORMANCE_TEST_F(MeshStructuresTest, MeshValidationPerformance, 25.0) {
    auto mesh = mesh_processor_->load_mesh_from_file(sphere_stl_);

    PerformanceTimer timer;
    auto validation = mesh.validate();
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshValidationPerformance", elapsed, 25.0);
    EXPECT_TRUE(validation.is_valid);
}

// Test Mesh concurrency
TURBOSNAIL_CONCURRENCY_TEST_F(MeshStructuresTest, ConcurrentMeshOperations) {
    std::vector<std::future<bool>> futures;

    // Launch multiple concurrent mesh operations
    for (int i = 0; i < 4; ++i) {
        futures.push_back(std::async(std::launch::async, [this, i]() {
            std::string test_file = temp_dir_->get_path("concurrent_test_" + std::to_string(i) + ".stl");
            generate_cube_stl(test_file, 10.0 + i);

            auto mesh = mesh_processor_->load_mesh_from_file(test_file);
            auto validation = mesh.validate();
            auto bbox = mesh.get_bounding_box();

            return mesh.is_valid() && validation.is_valid;
        }));
    }

    // Wait for all operations to complete
    bool all_success = true;
    for (auto& future : futures) {
        if (!future.get()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent mesh operations failed";
}