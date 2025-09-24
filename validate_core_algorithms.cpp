/**
 * @file validate_core_algorithms.cpp
 * @brief Validation and Performance Test for Core Slicing Algorithms
 *
 * This test validates that the core mesh-plane intersection algorithms are working correctly
 * and identifies any missing components in the slicing pipeline.
 */

#include <iostream>
#include <chrono>
#include <memory>
#include <vector>
#include <cmath>
#include <iomanip>
#include <random>
#include <fstream>

// Include TurboSnail core components
#include "engine/geometry/geometry_types.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/slicing/spatial_layer_index.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

using namespace turbo_snail;
using namespace turbo_snail::geometry;

// Performance tracking
class PerformanceTracker {
private:
    std::chrono::high_resolution_clock::time_point start_time_;
    std::string name_;

public:
    explicit PerformanceTracker(const std::string& name) : name_(name) {
        start_time_ = std::chrono::high_resolution_clock::now();
    }

    ~PerformanceTracker() {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time_);
        std::cout << "⏱️  " << name_ << ": " << duration.count() << " μs ("
                  << (duration.count() / 1000.0) << " ms)" << std::endl;
    }

    double elapsed_microseconds() const {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time_);
        return duration.count();
    }
};

// Test mesh generation functions
Mesh create_test_cube(double size = 10.0) {
    Mesh cube;
    double half_size = size / 2.0;

    // Define cube vertices
    Point3D v0(-half_size, -half_size, -half_size);
    Point3D v1( half_size, -half_size, -half_size);
    Point3D v2( half_size,  half_size, -half_size);
    Point3D v3(-half_size,  half_size, -half_size);
    Point3D v4(-half_size, -half_size,  half_size);
    Point3D v5( half_size, -half_size,  half_size);
    Point3D v6( half_size,  half_size,  half_size);
    Point3D v7(-half_size,  half_size,  half_size);

    // Create 12 triangles (2 per face)
    cube.triangles = {
        // Bottom face
        Triangle(v0, v1, v2), Triangle(v0, v2, v3),
        // Top face
        Triangle(v4, v6, v5), Triangle(v4, v7, v6),
        // Front face
        Triangle(v0, v4, v5), Triangle(v0, v5, v1),
        // Back face
        Triangle(v2, v1, v5), Triangle(v2, v5, v6),
        // Left face
        Triangle(v3, v2, v6), Triangle(v3, v6, v7),
        // Right face
        Triangle(v0, v3, v7), Triangle(v0, v7, v4)
    };

    return cube;
}

Mesh create_test_sphere(double radius = 5.0, int subdivisions = 3) {
    Mesh sphere;

    // Create a simple icosphere
    const double t = (1.0 + std::sqrt(5.0)) / 2.0; // Golden ratio

    // Initial icosahedron vertices
    std::vector<Point3D> vertices = {
        Point3D(-1,  t,  0), Point3D( 1,  t,  0), Point3D(-1, -t,  0), Point3D( 1, -t,  0),
        Point3D( 0, -1,  t), Point3D( 0,  1,  t), Point3D( 0, -1, -t), Point3D( 0,  1, -t),
        Point3D( t,  0, -1), Point3D( t,  0,  1), Point3D(-t,  0, -1), Point3D(-t,  0,  1)
    };

    // Scale to radius
    for (auto& v : vertices) {
        double length = std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
        v.x = v.x * radius / length;
        v.y = v.y * radius / length;
        v.z = v.z * radius / length;
    }

    // Initial icosahedron faces
    std::vector<std::array<int, 3>> faces = {
        {0,11,5}, {0,5,1}, {0,1,7}, {0,7,10}, {0,10,11},
        {1,5,9}, {5,11,4}, {11,10,2}, {10,7,6}, {7,1,8},
        {3,9,4}, {3,4,2}, {3,2,6}, {3,6,8}, {3,8,9},
        {4,9,5}, {2,4,11}, {6,2,10}, {8,6,7}, {9,8,1}
    };

    // Convert to triangles (simplified - no subdivision for this test)
    for (const auto& face : faces) {
        sphere.triangles.push_back(Triangle(vertices[face[0]], vertices[face[1]], vertices[face[2]]));
    }

    return sphere;
}

// Test function 1: Basic mesh-plane intersection
void test_basic_intersection() {
    std::cout << "\n🔍 Test 1: Basic Mesh-Plane Intersection" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;

    try {
        // Create test cube
        Mesh cube = create_test_cube(10.0);
        std::cout << "📦 Created test cube with " << cube.triangles.size() << " triangles" << std::endl;

        // Initialize intersector
        MeshPlaneIntersector intersector;

        // Test intersection at Z=0 (middle of cube)
        IntersectionParameters params;
        params.tolerance = 1e-9;
        params.use_spatial_acceleration = true;
        params.parallel_processing = true;

        {
            PerformanceTracker timer("Z=0 intersection");
            SliceIntersectionResult result = intersector.intersect_mesh(cube, 0.0, params);

            std::cout << "📊 Intersection Results:" << std::endl;
            std::cout << "   - Triangles processed: " << result.triangles_processed << std::endl;
            std::cout << "   - Intersections found: " << result.intersections_found << std::endl;
            std::cout << "   - Contours extracted: " << result.contours_extracted << std::endl;
            std::cout << "   - Total processing time: " << result.total_processing_time * 1000.0 << " ms" << std::endl;

            // Validate results - cube at Z=0 should give us a square
            if (result.contours_extracted > 0) {
                std::cout << "✅ Basic intersection test PASSED" << std::endl;
            } else {
                std::cout << "❌ Basic intersection test FAILED - no contours extracted" << std::endl;
            }
        }

        // Test intersection at multiple heights
        std::vector<double> test_heights = {-5.0, -2.5, 0.0, 2.5, 5.0};

        for (double z : test_heights) {
            PerformanceTracker timer("Z=" + std::to_string(z) + " intersection");
            SliceIntersectionResult result = intersector.intersect_mesh(cube, z, params);
            std::cout << "   Z=" << z << ": " << result.contours_extracted << " contours, "
                      << result.total_contour_length << "mm total length" << std::endl;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Basic intersection test FAILED with exception: " << e.what() << std::endl;
    }
}

// Test function 2: Spatial indexing performance
void test_spatial_indexing() {
    std::cout << "\n🔍 Test 2: Spatial Indexing Performance" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;

    try {
        // Create larger test mesh
        Mesh sphere = create_test_sphere(10.0, 2);
        std::cout << "🔮 Created test sphere with " << sphere.triangles.size() << " triangles" << std::endl;

        MeshPlaneIntersector intersector;
        IntersectionParameters params;
        params.tolerance = 1e-9;
        params.spatial_grid_size = 32;

        // Test without spatial indexing
        params.use_spatial_acceleration = false;
        {
            PerformanceTracker timer("Without spatial indexing");
            SliceIntersectionResult result = intersector.intersect_mesh(sphere, 0.0, params);
            std::cout << "   Processed " << result.triangles_processed << " triangles in "
                      << result.total_processing_time * 1000.0 << " ms" << std::endl;
        }

        // Test with spatial indexing
        params.use_spatial_acceleration = true;
        {
            PerformanceTracker timer("With spatial indexing");
            SliceIntersectionResult result = intersector.intersect_mesh(sphere, 0.0, params);
            std::cout << "   Processed " << result.triangles_processed << " triangles in "
                      << result.total_processing_time * 1000.0 << " ms" << std::endl;
        }

        // Test layer indexing specifically
        std::cout << "\n📊 Testing Spatial Layer Index:" << std::endl;
        SpatialLayerIndex layer_index(1.0);

        {
            PerformanceTracker timer("Layer index build");
            bool index_built = layer_index.build_index(sphere);
            std::cout << "   Index built: " << (index_built ? "✅ YES" : "❌ NO") << std::endl;
            if (index_built) {
                std::cout << "   Buckets: " << layer_index.get_bucket_count() << std::endl;
                std::cout << "   Memory: " << layer_index.get_memory_usage_mb() << " MB" << std::endl;
            }
        }

        if (layer_index.is_valid()) {
            PerformanceTracker timer("Layer index query");
            auto candidates = layer_index.get_triangles_for_layer(0.0, 0.1);
            std::cout << "   Candidates for Z=0: " << candidates.size() << " triangles" << std::endl;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Spatial indexing test FAILED with exception: " << e.what() << std::endl;
    }
}

// Test function 3: Multi-layer slicing
void test_multi_layer_slicing() {
    std::cout << "\n🔍 Test 3: Multi-Layer Slicing Performance" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;

    try {
        // Create test model
        Mesh cube = create_test_cube(20.0);
        std::cout << "📦 Created test cube with " << cube.triangles.size() << " triangles" << std::endl;

        // Generate layer heights
        std::vector<double> layer_heights;
        for (int i = 0; i <= 100; ++i) {
            layer_heights.push_back(-10.0 + i * 0.2); // 0.2mm layers
        }

        std::cout << "📐 Generated " << layer_heights.size() << " layer heights" << std::endl;

        // Test multi-layer slicing function
        {
            PerformanceTracker timer("Multi-layer slicing");
            auto results = slice_mesh_at_heights(cube, layer_heights);

            std::cout << "📊 Multi-layer Results:" << std::endl;
            std::cout << "   - Layers processed: " << results.size() << std::endl;

            int total_contours = 0;
            for (size_t i = 0; i < results.size(); ++i) {
                total_contours += results[i].size();
            }

            std::cout << "   - Total contours: " << total_contours << std::endl;
            std::cout << "   - Average contours per layer: " << (double)total_contours / results.size() << std::endl;

            // Validate some specific layers
            if (results.size() > 50) {
                size_t middle_idx = results.size() / 2;
                std::cout << "   - Middle layer (" << middle_idx << "): " << results[middle_idx].size() << " contours" << std::endl;
            }
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Multi-layer slicing test FAILED with exception: " << e.what() << std::endl;
    }
}

// Test function 4: Performance benchmark
void test_performance_benchmark() {
    std::cout << "\n🔍 Test 4: Performance Benchmark" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;

    try {
        // Create larger model for performance testing
        std::vector<Mesh> test_meshes;
        test_meshes.push_back(create_test_cube(5.0));        // Small
        test_meshes.push_back(create_test_sphere(5.0, 2));  // Medium
        test_meshes.push_back(create_test_sphere(10.0, 3)); // Large

        const char* mesh_names[] = {"Small Cube", "Medium Sphere", "Large Sphere"};

        for (size_t i = 0; i < test_meshes.size(); ++i) {
            const auto& mesh = test_meshes[i];
            std::cout << "🏃‍♂️ Benchmarking " << mesh_names[i] << " (" << mesh.triangles.size() << " triangles):" << std::endl;

            MeshPlaneIntersector intersector;
            IntersectionParameters params;
            params.use_spatial_acceleration = true;
            params.parallel_processing = true;
            params.tolerance = 1e-9;

            // Warm-up run
            auto warmup_result = intersector.intersect_mesh(mesh, 0.0, params);

            // Timed runs
            const int num_runs = 5;
            double total_time = 0.0;
            int total_intersections = 0;

            for (int run = 0; run < num_runs; ++run) {
                PerformanceTracker timer("Run " + std::to_string(run + 1));
                auto result = intersector.intersect_mesh(mesh, 0.0, params);
                total_time += result.total_processing_time;
                total_intersections += result.intersections_found;
            }

            double avg_time = total_time / num_runs;
            double triangles_per_second = mesh.triangles.size() / avg_time;

            std::cout << "   - Average time: " << (avg_time * 1000.0) << " ms" << std::endl;
            std::cout << "   - Throughput: " << std::fixed << std::setprecision(0)
                      << triangles_per_second << " triangles/second" << std::endl;

            // Check if we meet the target of 1M+ triangles/second
            if (triangles_per_second >= 1000000) {
                std::cout << "   ✅ PERFORMANCE TARGET MET!" << std::endl;
            } else {
                std::cout << "   ⚠️  Below target (1M+ triangles/second)" << std::endl;
            }

            std::cout << std::endl;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Performance benchmark FAILED with exception: " << e.what() << std::endl;
    }
}

// Test function 5: Memory usage validation
void test_memory_usage() {
    std::cout << "\n🔍 Test 5: Memory Usage Validation" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;

    try {
        // Test with progressively larger meshes
        std::vector<double> sphere_radii = {2.0, 5.0, 10.0, 15.0};

        for (double radius : sphere_radii) {
            std::cout << "🧠 Testing sphere with radius " << radius << "mm:" << std::endl;

            Mesh sphere = create_test_sphere(radius, 3);
            std::cout << "   - Triangles: " << sphere.triangles.size() << std::endl;

            // Estimate memory usage
            size_t estimated_memory_mb =
                sphere.triangles.size() * sizeof(Triangle) / (1024 * 1024);
            std::cout << "   - Estimated mesh memory: " << estimated_memory_mb << " MB" << std::endl;

            MeshPlaneIntersector intersector;
            IntersectionParameters params;
            params.use_spatial_acceleration = true;
            params.spatial_grid_size = 32;

            // Test spatial indexing memory
            intersector.build_spatial_index(sphere, params);

            auto layer_index = std::make_unique<SpatialLayerIndex>(1.0);
            layer_index->build_index(sphere);

            std::cout << "   - Spatial layer index memory: "
                      << layer_index->get_memory_usage_mb() << " MB" << std::endl;

            // Perform intersection
            auto result = intersector.intersect_mesh(sphere, 0.0, params);
            std::cout << "   - Intersection completed successfully" << std::endl;

            // Check memory limits (should stay under 1GB for reasonable models)
            if (estimated_memory_mb < 1000) {
                std::cout << "   ✅ Memory usage within acceptable limits" << std::endl;
            } else {
                std::cout << "   ⚠️  High memory usage detected" << std::endl;
            }

            std::cout << std::endl;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Memory usage test FAILED with exception: " << e.what() << std::endl;
    }
}

// Main test runner
int main() {
    std::cout << "🚀 TurboSnail Core Algorithm Validation Test" << std::endl;
    std::cout << "═══════════════════════════════════════════════════" << std::endl;
    std::cout << "This test validates the core mesh-plane intersection algorithms" << std::endl;
    std::cout << "and identifies any missing components in the slicing pipeline." << std::endl;

    try {
        // Initialize logging
        auto& logger = utils::Logger::instance();
        logger.set_level(utils::LogLevel::INFO);

        // Run all tests
        test_basic_intersection();
        test_spatial_indexing();
        test_multi_layer_slicing();
        test_performance_benchmark();
        test_memory_usage();

        std::cout << "\n🎉 Validation Test Complete!" << std::endl;
        std::cout << "═══════════════════════════════════════════════════" << std::endl;

    } catch (const std::exception& e) {
        std::cout << "\n💥 CRITICAL FAILURE: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}