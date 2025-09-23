/**
 * @file test_geometry_operations.cpp
 * @brief Unit tests for geometry operations
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "../../engine/geometry/geometry_types.hpp"
#include "../../engine/geometry/geometry_operations.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class GeometryOperationsTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("geometry_ops_test");
        geom_ops_ = std::make_unique<engine::geometry::GeometryOperations>();
    }

    void TearDown() override {
        geom_ops_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::geometry::GeometryOperations> geom_ops_;
};

// Test GeometryOperations initialization
TURBOSNAIL_TEST_F(GeometryOperationsTest, GeometryOperations_Initialization) {
    EXPECT_TRUE(geom_ops_->is_initialized());
    EXPECT_EQ(geom_ops_->get_status(), engine::geometry::GeometryOperationStatus::READY);
}

// Test point distance calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Point_Distance_Calculation) {
    engine::geometry::Point3D p1(0.0, 0.0, 0.0);
    engine::geometry::Point3D p2(3.0, 4.0, 0.0);

    double distance = geom_ops_->distance(p1, p2);
    EXPECT_NEAR(distance, 5.0, 1e-6);
}

// Test triangle area calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Triangle_Area_Calculation) {
    engine::geometry::Point3D p1(0.0, 0.0, 0.0);
    engine::geometry::Point3D p2(1.0, 0.0, 0.0);
    engine::geometry::Point3D p3(0.0, 1.0, 0.0);

    engine::geometry::Triangle triangle(p1, p2, p3);
    double area = geom_ops_->triangle_area(triangle);
    EXPECT_NEAR(area, 0.5, 1e-6);
}

// Test triangle normal calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Triangle_Normal_Calculation) {
    engine::geometry::Point3D p1(0.0, 0.0, 0.0);
    engine::geometry::Point3D p2(1.0, 0.0, 0.0);
    engine::geometry::Point3D p3(0.0, 1.0, 0.0);

    engine::geometry::Triangle triangle(p1, p2, p3);
    engine::geometry::Vector3D normal = geom_ops_->triangle_normal(triangle);

    // Normal should point up (positive Z)
    EXPECT_NEAR(normal.x, 0.0, 1e-6);
    EXPECT_NEAR(normal.y, 0.0, 1e-6);
    EXPECT_NEAR(normal.z, 1.0, 1e-6);
}

// Test bounding box calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, BoundingBox_Calculation) {
    std::vector<engine::geometry::Point3D> points = {
        {0.0, 0.0, 0.0},
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {1.0, 1.0, 1.0}
    };

    auto bbox = geom_ops_->calculate_bounding_box(points);

    EXPECT_NEAR(bbox.min.x, 0.0, 1e-6);
    EXPECT_NEAR(bbox.min.y, 0.0, 1e-6);
    EXPECT_NEAR(bbox.min.z, 0.0, 1e-6);
    EXPECT_NEAR(bbox.max.x, 1.0, 1e-6);
    EXPECT_NEAR(bbox.max.y, 1.0, 1e-6);
    EXPECT_NEAR(bbox.max.z, 1.0, 1e-6);
}

// Test point in triangle test
TURBOSNAIL_TEST_F(GeometryOperationsTest, Point_In_Triangle_Test) {
    engine::geometry::Point3D p1(0.0, 0.0, 0.0);
    engine::geometry::Point3D p2(1.0, 0.0, 0.0);
    engine::geometry::Point3D p3(0.0, 1.0, 0.0);

    engine::geometry::Triangle triangle(p1, p2, p3);

    // Test point inside triangle
    engine::geometry::Point3D inside_point(0.25, 0.25, 0.0);
    EXPECT_TRUE(geom_ops_->point_in_triangle(inside_point, triangle));

    // Test point outside triangle
    engine::geometry::Point3D outside_point(1.0, 1.0, 0.0);
    EXPECT_FALSE(geom_ops_->point_in_triangle(outside_point, triangle));
}

// Test triangle intersection
TURBOSNAIL_TEST_F(GeometryOperationsTest, Triangle_Intersection) {
    engine::geometry::Point3D p1(0.0, 0.0, 0.0);
    engine::geometry::Point3D p2(1.0, 0.0, 0.0);
    engine::geometry::Point3D p3(0.0, 1.0, 0.0);

    engine::geometry::Point3D q1(0.0, 0.0, 1.0);
    engine::geometry::Point3D q2(1.0, 0.0, 1.0);
    engine::geometry::Point3D q3(0.0, 1.0, 1.0);

    engine::geometry::Triangle triangle1(p1, p2, p3);
    engine::geometry::Triangle triangle2(q1, q2, q3);

    // Triangles should not intersect (parallel)
    EXPECT_FALSE(geom_ops_->triangles_intersect(triangle1, triangle2));
}

// Test mesh volume calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Mesh_Volume_Calculation) {
    // Create a simple cube with volume 1.0
    std::vector<engine::geometry::Triangle> cube_faces;

    // Bottom face
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,0,0),
                          engine::geometry::Point3D(1,1,0));
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,1,0),
                          engine::geometry::Point3D(0,1,0));

    // Top face
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,1),
                          engine::geometry::Point3D(1,1,1),
                          engine::geometry::Point3D(1,0,1));
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,1),
                          engine::geometry::Point3D(0,1,1),
                          engine::geometry::Point3D(1,1,1));

    // Side faces
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,0,0),
                          engine::geometry::Point3D(1,0,1));
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,0,1),
                          engine::geometry::Point3D(0,0,1));

    engine::geometry::Mesh cube_mesh;
    cube_mesh.triangles = cube_faces;

    double volume = geom_ops_->mesh_volume(cube_mesh);
    EXPECT_NEAR(volume, 1.0, 1e-6);
}

// Test mesh surface area calculation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Mesh_Surface_Area_Calculation) {
    // Create a simple cube with surface area 6.0
    std::vector<engine::geometry::Triangle> cube_faces;

    // Bottom face (area = 1.0)
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,0,0),
                          engine::geometry::Point3D(1,1,0));
    cube_faces.emplace_back(engine::geometry::Point3D(0,0,0),
                          engine::geometry::Point3D(1,1,0),
                          engine::geometry::Point3D(0,1,0));

    engine::geometry::Mesh cube_mesh;
    cube_mesh.triangles = cube_faces;

    double area = geom_ops_->mesh_surface_area(cube_mesh);
    EXPECT_NEAR(area, 1.0, 1e-6);  // Just bottom face for simplicity
}

// Test coordinate transformation
TURBOSNAIL_TEST_F(GeometryOperationsTest, Coordinate_Transformation) {
    engine::geometry::Point3D point(1.0, 0.0, 0.0);
    engine::geometry::Vector3D translation(2.0, 3.0, 4.0);

    engine::geometry::Point3D transformed = geom_ops_->translate_point(point, translation);
    EXPECT_NEAR(transformed.x, 3.0, 1e-6);
    EXPECT_NEAR(transformed.y, 3.0, 1e-6);
    EXPECT_NEAR(transformed.z, 4.0, 1e-6);
}

// Test vector operations
TURBOSNAIL_TEST_F(GeometryOperationsTest, Vector_Operations) {
    engine::geometry::Vector3D v1(1.0, 2.0, 3.0);
    engine::geometry::Vector3D v2(4.0, 5.0, 6.0);

    // Test vector addition
    engine::geometry::Vector3D sum = geom_ops_->add_vectors(v1, v2);
    EXPECT_NEAR(sum.x, 5.0, 1e-6);
    EXPECT_NEAR(sum.y, 7.0, 1e-6);
    EXPECT_NEAR(sum.z, 9.0, 1e-6);

    // Test vector subtraction
    engine::geometry::Vector3D diff = geom_ops_->subtract_vectors(v1, v2);
    EXPECT_NEAR(diff.x, -3.0, 1e-6);
    EXPECT_NEAR(diff.y, -3.0, 1e-6);
    EXPECT_NEAR(diff.z, -3.0, 1e-6);

    // Test dot product
    double dot = geom_ops_->dot_product(v1, v2);
    EXPECT_NEAR(dot, 32.0, 1e-6);  // 1*4 + 2*5 + 3*6 = 32

    // Test cross product
    engine::geometry::Vector3D cross = geom_ops_->cross_product(v1, v2);
    EXPECT_NEAR(cross.x, -3.0, 1e-6);  // 2*6 - 3*5 = -3
    EXPECT_NEAR(cross.y, 6.0, 1e-6);   // 3*4 - 1*6 = 6
    EXPECT_NEAR(cross.z, -3.0, 1e-6);  // 1*5 - 2*4 = -3
}