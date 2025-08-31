#include "../../../src/core/geometry/geometry_types.hpp"
#include "../../../src/utils/math_utils.hpp"
#include <cassert>
#include <iostream>

using namespace mako::geometry;
using namespace mako::utils;

void test_point3d_operations() {
    Point3D p1(1.0, 2.0, 3.0);
    Point3D p2(4.0, 5.0, 6.0);
    
    // Test addition
    Point3D sum = p1 + p2;
    assert(MathUtils::nearly_equal(sum.x, 5.0));
    assert(MathUtils::nearly_equal(sum.y, 7.0));
    assert(MathUtils::nearly_equal(sum.z, 9.0));
    
    // Test distance
    double dist = p1.distance_to(p2);
    double expected_dist = std::sqrt(3*3 + 3*3 + 3*3); // sqrt(27)
    assert(MathUtils::nearly_equal(dist, expected_dist));
    
    std::cout << "Point3D operations test passed" << std::endl;
}

void test_triangle_operations() {
    Point3D v1(0.0, 0.0, 0.0);
    Point3D v2(1.0, 0.0, 0.0);
    Point3D v3(0.0, 1.0, 0.0);
    
    Triangle triangle(v1, v2, v3);
    
    // Test normal calculation
    assert(MathUtils::nearly_equal(triangle.normal.x, 0.0));
    assert(MathUtils::nearly_equal(triangle.normal.y, 0.0));
    assert(MathUtils::nearly_equal(triangle.normal.z, 1.0));
    
    // Test centroid
    Point3D centroid = triangle.centroid();
    assert(MathUtils::nearly_equal(centroid.x, 1.0/3.0));
    assert(MathUtils::nearly_equal(centroid.y, 1.0/3.0));
    assert(MathUtils::nearly_equal(centroid.z, 0.0));
    
    std::cout << "Triangle operations test passed" << std::endl;
}

void test_mesh_operations() {
    Mesh mesh;
    
    // Add a simple cube (2 triangles per face)
    // Bottom face
    mesh.triangles.push_back(Triangle(Point3D(0,0,0), Point3D(1,0,0), Point3D(1,1,0)));
    mesh.triangles.push_back(Triangle(Point3D(0,0,0), Point3D(1,1,0), Point3D(0,1,0)));
    
    // Top face  
    mesh.triangles.push_back(Triangle(Point3D(0,0,1), Point3D(1,1,1), Point3D(1,0,1)));
    mesh.triangles.push_back(Triangle(Point3D(0,0,1), Point3D(0,1,1), Point3D(1,1,1)));
    
    // Test bounding box
    auto bbox = mesh.get_bounding_box();
    assert(bbox.is_valid);
    assert(MathUtils::nearly_equal(bbox.min_point.x, 0.0));
    assert(MathUtils::nearly_equal(bbox.max_point.x, 1.0));
    assert(MathUtils::nearly_equal(bbox.min_point.z, 0.0));
    assert(MathUtils::nearly_equal(bbox.max_point.z, 1.0));
    
    // Test transformation
    mesh.translate(Point3D(1.0, 1.0, 1.0));
    bbox = mesh.get_bounding_box();
    assert(MathUtils::nearly_equal(bbox.min_point.x, 1.0));
    assert(MathUtils::nearly_equal(bbox.max_point.x, 2.0));
    
    std::cout << "Mesh operations test passed" << std::endl;
}

int main() {
    std::cout << "Running geometry types tests..." << std::endl;
    
    test_point3d_operations();
    test_triangle_operations();
    test_mesh_operations();
    
    std::cout << "All geometry tests passed!" << std::endl;
    return 0;
}