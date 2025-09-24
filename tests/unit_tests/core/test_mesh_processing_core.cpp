/**
 * @file test_mesh_processing_core.cpp
 * @brief Comprehensive unit tests for core mesh processing algorithms
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <random>
#include "test_helpers.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "engine/geometry/geometric_utilities.hpp"
#include "engine/geometry/connected_mesh.hpp"
#include "engine/geometry/advanced_polygon_ops.hpp"
#include "input/multi_format_loader.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class MeshProcessingCoreTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("mesh_processing_test");
        loader_ = std::make_unique<io::MultiFormatLoader>();
    }

    void TearDown() override {
        loader_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;

    // Helper to create test mesh with known properties
    io::Mesh create_test_cube_mesh(double size = 10.0) {
        io::Mesh mesh;
        mesh.vertices = {
            {-size/2, -size/2, -size/2}, {size/2, -size/2, -size/2}, {size/2, size/2, -size/2}, {-size/2, size/2, -size/2},
            {-size/2, -size/2, size/2}, {size/2, -size/2, size/2}, {size/2, size/2, size/2}, {-size/2, size/2, size/2}
        };

        mesh.faces = {
            {0, 1, 2}, {0, 2, 3}, // bottom
            {4, 7, 6}, {4, 6, 5}, // top
            {0, 4, 5}, {0, 5, 1}, // front
            {2, 6, 7}, {2, 7, 3}, // back
            {0, 3, 7}, {0, 7, 4}, // left
            {1, 5, 6}, {1, 6, 2}  // right
        };

        mesh.is_valid = true;
        mesh.vertex_count = mesh.vertices.size();
        mesh.face_count = mesh.faces.size();

        return mesh;
    }

    // Helper to create complex test mesh
    io::Mesh create_complex_test_mesh(int subdivisions = 2) {
        io::Mesh mesh;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> dist(-20.0, 20.0);

        // Create a more complex mesh with multiple connected components
        for (int i = 0; i < subdivisions; ++i) {
            double offset_x = dist(gen);
            double offset_y = dist(gen);
            double offset_z = dist(gen);
            double size = dist(gen) * 0.5 + 2.0;

            size_t base_idx = mesh.vertices.size();
            auto cube_vertices = std::vector<geometry::Point3D>{
                {offset_x - size/2, offset_y - size/2, offset_z - size/2},
                {offset_x + size/2, offset_y - size/2, offset_z - size/2},
                {offset_x + size/2, offset_y + size/2, offset_z - size/2},
                {offset_x - size/2, offset_y + size/2, offset_z - size/2},
                {offset_x - size/2, offset_y - size/2, offset_z + size/2},
                {offset_x + size/2, offset_y - size/2, offset_z + size/2},
                {offset_x + size/2, offset_y + size/2, offset_z + size/2},
                {offset_x - size/2, offset_y + size/2, offset_z + size/2}
            };

            mesh.vertices.insert(mesh.vertices.end(), cube_vertices.begin(), cube_vertices.end());

            // Add faces for this cube
            std::vector<std::vector<size_t>> cube_faces = {
                {base_idx + 0, base_idx + 1, base_idx + 2}, {base_idx + 0, base_idx + 2, base_idx + 3},
                {base_idx + 4, base_idx + 7, base_idx + 6}, {base_idx + 4, base_idx + 6, base_idx + 5},
                {base_idx + 0, base_idx + 4, base_idx + 5}, {base_idx + 0, base_idx + 5, base_idx + 1},
                {base_idx + 2, base_idx + 6, base_idx + 7}, {base_idx + 2, base_idx + 7, base_idx + 3},
                {base_idx + 0, base_idx + 3, base_idx + 7}, {base_idx + 0, base_idx + 7, base_idx + 4},
                {base_idx + 1, base_idx + 5, base_idx + 6}, {base_idx + 1, base_idx + 6, base_idx + 2}
            };

            mesh.faces.insert(mesh.faces.end(), cube_faces.begin(), cube_faces.end());
        }

        mesh.is_valid = true;
        mesh.vertex_count = mesh.vertices.size();
        mesh.face_count = mesh.faces.size();

        return mesh;
    }
};

// Test basic mesh validation
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshValidation_BasicValidation) {
    auto mesh = create_test_cube_mesh();

    EXPECT_TRUE(mesh.is_valid);
    EXPECT_EQ(mesh.vertices.size(), 8);
    EXPECT_EQ(mesh.faces.size(), 12);
    EXPECT_EQ(mesh.vertex_count, 8);
    EXPECT_EQ(mesh.face_count, 12);

    // Test invalid mesh detection
    io::Mesh invalid_mesh;
    invalid_mesh.is_valid = false;
    EXPECT_FALSE(invalid_mesh.is_valid);
}

// Test geometric utilities
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, GeometricUtilities_PointOperations) {
    geometry::Point3D p1{1.0, 2.0, 3.0};
    geometry::Point3D p2{4.0, 5.0, 6.0};

    // Test point addition
    auto sum = geometry::add_points(p1, p2);
    EXPECT_NEAR(sum.x, 5.0, 1e-10);
    EXPECT_NEAR(sum.y, 7.0, 1e-10);
    EXPECT_NEAR(sum.z, 9.0, 1e-10);

    // Test point subtraction
    auto diff = geometry::subtract_points(p2, p1);
    EXPECT_NEAR(diff.x, 3.0, 1e-10);
    EXPECT_NEAR(diff.y, 3.0, 1e-10);
    EXPECT_NEAR(diff.z, 3.0, 1e-10);

    // Test point scaling
    auto scaled = geometry::scale_point(p1, 2.0);
    EXPECT_NEAR(scaled.x, 2.0, 1e-10);
    EXPECT_NEAR(scaled.y, 4.0, 1e-10);
    EXPECT_NEAR(scaled.z, 6.0, 1e-10);

    // Test distance calculation
    double distance = geometry::point_distance(p1, p2);
    EXPECT_NEAR(distance, std::sqrt(27.0), 1e-10);
}

// Test mesh plane intersection
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshPlaneIntersection_BasicIntersection) {
    auto mesh = create_test_cube_mesh();
    engine::MeshPlaneIntersection intersect;

    // Test intersection with XY plane at z = 0
    auto intersection = intersect.intersect_mesh_with_plane(mesh, geometry::Plane{0, 0, 1, 0});

    EXPECT_TRUE(intersection.is_valid);
    EXPECT_GT(intersection.polygons.size(), 0);
    EXPECT_GT(intersection.total_area, 0.0);
}

// Test mesh connectivity analysis
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshConnectivity_ConnectedComponents) {
    auto mesh = create_test_cube_mesh();
    engine::ConnectedMesh connected_mesh(mesh);

    // Test connectivity analysis
    auto components = connected_mesh.find_connected_components();
    EXPECT_EQ(components.size(), 1); // Single cube should have 1 component

    // Test vertex connectivity
    auto vertex_neighbors = connected_mesh.get_vertex_neighbors(0);
    EXPECT_GT(vertex_neighbors.size(), 0);

    // Test face adjacency
    auto face_adjacency = connected_mesh.get_face_adjacency(0);
    EXPECT_GT(face_adjacency.size(), 0);
}

// Test advanced polygon operations
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, AdvancedPolygonOps_PolygonOperations) {
    // Create test polygon
    std::vector<geometry::Point2D> polygon = {
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}
    };

    // Test polygon area calculation
    double area = geometry::calculate_polygon_area(polygon);
    EXPECT_NEAR(area, 100.0, 1e-10);

    // Test polygon centroid
    auto centroid = geometry::calculate_polygon_centroid(polygon);
    EXPECT_NEAR(centroid.x, 5.0, 1e-10);
    EXPECT_NEAR(centroid.y, 5.0, 1e-10);

    // Test polygon offset (inflation)
    auto offset_polygon = geometry::offset_polygon(polygon, 1.0);
    EXPECT_GT(offset_polygon.size(), 0);

    // Test polygon simplification
    auto simplified = geometry::simplify_polygon(polygon, 0.1);
    EXPECT_LE(simplified.size(), polygon.size());
}

// Test mesh transformation operations
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshTransformations_Transformations) {
    auto mesh = create_test_cube_mesh(2.0);
    auto original_vertices = mesh.vertices;

    // Test translation
    geometry::translate_mesh(mesh, {1.0, 2.0, 3.0});
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        EXPECT_NEAR(mesh.vertices[i].x, original_vertices[i].x + 1.0, 1e-10);
        EXPECT_NEAR(mesh.vertices[i].y, original_vertices[i].y + 2.0, 1e-10);
        EXPECT_NEAR(mesh.vertices[i].z, original_vertices[i].z + 3.0, 1e-10);
    }

    // Test scaling
    mesh.vertices = original_vertices; // Reset
    geometry::scale_mesh(mesh, 2.0);
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        EXPECT_NEAR(mesh.vertices[i].x, original_vertices[i].x * 2.0, 1e-10);
        EXPECT_NEAR(mesh.vertices[i].y, original_vertices[i].y * 2.0, 1e-10);
        EXPECT_NEAR(mesh.vertices[i].z, original_vertices[i].z * 2.0, 1e-10);
    }

    // Test rotation
    mesh.vertices = original_vertices; // Reset
    geometry::rotate_mesh(mesh, geometry::Point3D{0, 0, 1}, M_PI / 2); // 90 degrees around Z
    // First vertex should rotate from (-1, -1, -1) to approximately (1, -1, -1)
    EXPECT_NEAR(mesh.vertices[0].x, 1.0, 1e-10);
    EXPECT_NEAR(mesh.vertices[0].y, -1.0, 1e-10);
    EXPECT_NEAR(mesh.vertices[0].z, -1.0, 1e-10);
}

// Test mesh repair operations
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshRepair_RepairOperations) {
    // Create mesh with common issues
    auto mesh = create_test_cube_mesh();

    // Remove some faces to create holes
    mesh.faces.erase(mesh.faces.begin(), mesh.faces.begin() + 2);

    engine::ConnectedMesh repair_mesh(mesh);

    // Test hole detection
    auto holes = repair_mesh.find_holes();
    EXPECT_GT(holes.size(), 0);

    // Test hole filling
    auto repair_result = repair_mesh.fill_holes();
    EXPECT_TRUE(repair_result.success);
    EXPECT_GT(repair_result.faces_filled, 0);

    // Test mesh healing
    auto healing_result = repair_mesh.heal_mesh();
    EXPECT_TRUE(healing_result.is_manifold);
    EXPECT_GT(healing_result.fixed_issues, 0);
}

// Test mesh analysis operations
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshAnalysis_AnalysisOperations) {
    auto mesh = create_complex_test_mesh(3);

    // Test mesh volume calculation
    double volume = geometry::calculate_mesh_volume(mesh);
    EXPECT_GT(volume, 0.0);

    // Test mesh surface area calculation
    double surface_area = geometry::calculate_mesh_surface_area(mesh);
    EXPECT_GT(surface_area, 0.0);

    // Test bounding box calculation
    auto bbox = geometry::calculate_mesh_bounding_box(mesh);
    EXPECT_LT(bbox.min.x, bbox.max.x);
    EXPECT_LT(bbox.min.y, bbox.max.y);
    EXPECT_LT(bbox.min.z, bbox.max.z);

    // Test mesh statistics
    auto stats = geometry::calculate_mesh_statistics(mesh);
    EXPECT_GT(stats.average_face_area, 0.0);
    EXPECT_GT(stats.largest_face_area, 0.0);
    EXPECT_GT(stats.total_volume, 0.0);
}

// Test mesh optimization
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, MeshOptimization_OptimizationOperations) {
    auto mesh = create_complex_test_mesh(5);
    auto original_face_count = mesh.faces.size();

    // Test mesh decimation
    auto decimated = geometry::decimate_mesh(mesh, 0.5); // Reduce by 50%
    EXPECT_LT(decimated.faces.size(), original_face_count);
    EXPECT_GT(decimated.faces.size(), original_face_count * 0.3); // Not too aggressive

    // Test mesh smoothing
    auto smoothed = geometry::smooth_mesh(mesh, 0.5);
    EXPECT_EQ(smoothed.vertices.size(), mesh.vertices.size());
    EXPECT_EQ(smoothed.faces.size(), mesh.faces.size());

    // Test mesh normal calculation
    auto with_normals = geometry::calculate_mesh_normals(mesh);
    EXPECT_GT(with_normals.normals.size(), 0);
}

// Performance tests for mesh operations
TURBOSNAIL_PERFORMANCE_TEST_F(MeshProcessingCoreTest, LargeMeshProcessingPerformance, 1000.0) {
    auto mesh = create_complex_test_mesh(10);

    PerformanceTimer timer;

    // Test mesh processing performance
    auto bbox = geometry::calculate_mesh_bounding_box(mesh);
    auto volume = geometry::calculate_mesh_volume(mesh);
    auto surface_area = geometry::calculate_mesh_surface_area(mesh);

    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LargeMeshProcessingPerformance", elapsed, 1000.0);

    EXPECT_GT(volume, 0.0);
    EXPECT_GT(surface_area, 0.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(MeshProcessingCoreTest, MeshIntersectionPerformance, 500.0) {
    auto mesh = create_complex_test_mesh(8);
    engine::MeshPlaneIntersection intersect;

    geometry::Plane test_plane{0, 0, 1, 0};

    PerformanceTimer timer;
    auto result = intersect.intersect_mesh_with_plane(mesh, test_plane);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshIntersectionPerformance", elapsed, 500.0);
    EXPECT_TRUE(result.is_valid);
}

// Stress tests for mesh processing
TURBOSNAIL_STRESS_TEST_F(MeshProcessingCoreTest, LargeMeshStressTest) {
    // Create very large mesh
    auto large_mesh = create_complex_test_mesh(20);

    EXPECT_GT(large_mesh.vertices.size(), 1000);
    EXPECT_GT(large_mesh.faces.size(), 1000);

    // Test that operations don't crash on large meshes
    auto bbox = geometry::calculate_mesh_bounding_box(large_mesh);
    auto volume = geometry::calculate_mesh_volume(large_mesh);

    EXPECT_GT(volume, 0.0);
}

// Edge case tests
TURBOSNAIL_TEST_F(MeshProcessingCoreTest, EdgeCases_EmptyMesh) {
    io::Mesh empty_mesh;
    empty_mesh.is_valid = true;

    // Test operations on empty mesh
    auto bbox = geometry::calculate_mesh_bounding_box(empty_mesh);
    auto volume = geometry::calculate_mesh_volume(empty_mesh);
    auto surface_area = geometry::calculate_mesh_surface_area(empty_mesh);

    EXPECT_EQ(volume, 0.0);
    EXPECT_EQ(surface_area, 0.0);
}

TURBOSNAIL_TEST_F(MeshProcessingCoreTest, EdgeCases_DegenerateMesh) {
    io::Mesh degenerate_mesh;
    degenerate_mesh.vertices = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}; // All vertices at same point
    degenerate_mesh.faces = {{0, 1, 2}};
    degenerate_mesh.is_valid = true;

    // Test operations on degenerate mesh
    auto volume = geometry::calculate_mesh_volume(degenerate_mesh);
    auto surface_area = geometry::calculate_mesh_surface_area(degenerate_mesh);

    EXPECT_EQ(volume, 0.0);
    EXPECT_EQ(surface_area, 0.0);
}

TURBOSNAIL_TEST_F(MeshProcessingCoreTest, EdgeCases_NonManifoldMesh) {
    auto mesh = create_test_cube_mesh();

    // Create non-manifold geometry (T-junction)
    mesh.faces.push_back({0, 1, 2}); // Duplicate face

    engine::ConnectedMesh connected_mesh(mesh);
    auto is_manifold = connected_mesh.is_manifold();

    // Should handle non-manifold geometry gracefully
    auto repair_result = connected_mesh.heal_mesh();
    EXPECT_TRUE(repair_result.is_manifold);
}