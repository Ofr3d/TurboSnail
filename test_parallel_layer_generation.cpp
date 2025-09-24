/**
 * @file test_parallel_layer_generation.cpp
 * @brief Test program for parallel layer generation algorithms
 */

#include "engine/algorithms/advanced_layer_generator.hpp"
#include "geometry/geometry_types.hpp"
#include "config/gcode/print_config.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include <iostream>
#include <vector>
#include <chrono>
#include <random>

using namespace turbo_snail;

// Create a simple test mesh
geometry::Mesh create_test_mesh() {
    geometry::Mesh mesh;

    // Create a simple cube for testing
    // Bottom face
    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 0),
        geometry::Point3D(10, 0, 0),
        geometry::Point3D(10, 10, 0)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 0),
        geometry::Point3D(10, 10, 0),
        geometry::Point3D(0, 10, 0)
    ));

    // Top face
    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 10),
        geometry::Point3D(0, 10, 10),
        geometry::Point3D(10, 10, 10)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 10),
        geometry::Point3D(10, 10, 10),
        geometry::Point3D(10, 0, 10)
    ));

    // Side faces
    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 0),
        geometry::Point3D(0, 0, 10),
        geometry::Point3D(10, 0, 10)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 0, 0),
        geometry::Point3D(10, 0, 10),
        geometry::Point3D(10, 0, 0)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(10, 0, 0),
        geometry::Point3D(10, 0, 10),
        geometry::Point3D(10, 10, 10)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(10, 0, 0),
        geometry::Point3D(10, 10, 10),
        geometry::Point3D(10, 10, 0)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(10, 10, 0),
        geometry::Point3D(10, 10, 10),
        geometry::Point3D(0, 10, 10)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(10, 10, 0),
        geometry::Point3D(0, 10, 10),
        geometry::Point3D(0, 10, 0)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 10, 0),
        geometry::Point3D(0, 10, 10),
        geometry::Point3D(0, 0, 10)
    ));

    mesh.triangles.push_back(geometry::Triangle(
        geometry::Point3D(0, 10, 0),
        geometry::Point3D(0, 0, 10),
        geometry::Point3D(0, 0, 0)
    ));

    return mesh;
}

// Create a complex test mesh with many triangles
geometry::Mesh create_complex_test_mesh(int detail_level = 5) {
    geometry::Mesh mesh;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(0.0, 20.0);

    int triangles = detail_level * detail_level * 12; // Scale with detail level

    for (int i = 0; i < triangles; ++i) {
        geometry::Point3D v1(dist(gen), dist(gen), dist(gen));
        geometry::Point3D v2(dist(gen), dist(gen), dist(gen));
        geometry::Point3D v3(dist(gen), dist(gen), dist(gen));

        // Ensure triangle has some minimum size
        double min_size = 0.1;
        if (v1.distance_to(v2) > min_size && v2.distance_to(v3) > min_size && v3.distance_to(v1) > min_size) {
            mesh.triangles.push_back(geometry::Triangle(v1, v2, v3));
        }
    }

    return mesh;
}

// Test sequential vs parallel performance
void test_performance_comparison() {
    auto& logger = utils::Logger::instance();
    logger.info("🚀 Starting Performance Comparison Test");

    // Create test mesh
    geometry::Mesh test_mesh = create_complex_test_mesh(8); // 8x8x8 = 512 triangles
    logger.info("📐 Created test mesh with " + std::to_string(test_mesh.triangles.size()) + " triangles");

    // Test configurations
    algorithms::AdvancedLayerConfig config;
    config.enable_adaptive_heights = true;
    config.max_threads = 8;
    config.use_gpu_acceleration = true;

    config::PrintConfig print_config;
    print_config.layer_height = 0.2;

    // Test 1: Sequential processing
    logger.info("📊 Test 1: Sequential Processing");
    {
        algorithms::AdvancedLayerConfig seq_config = config;
        seq_config.max_threads = 1;
        seq_config.use_gpu_acceleration = false;

        algorithms::AdvancedLayerGenerator seq_generator(seq_config);

        utils::PerformanceTimer timer;
        timer.start("sequential_test");

        auto result = seq_generator.generate_adaptive_layers(test_mesh, 15.0);

        double elapsed_time = timer.end("sequential_test");

        logger.info("✅ Sequential test completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Generated " + std::to_string(result.layer_count) + " layers");
        logger.info("   - Adaptation score: " + std::to_string(result.adaptation_score));
    }

    // Test 2: Parallel CPU processing
    logger.info("📊 Test 2: Parallel CPU Processing");
    {
        algorithms::AdvancedLayerConfig par_config = config;
        par_config.max_threads = 8;
        par_config.use_gpu_acceleration = false;

        algorithms::AdvancedLayerGenerator par_generator(par_config);

        utils::PerformanceTimer timer;
        timer.start("parallel_cpu_test");

        auto result = par_generator.generate_adaptive_layers(test_mesh, 15.0);

        double elapsed_time = timer.end("parallel_cpu_test");

        logger.info("✅ Parallel CPU test completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Generated " + std::to_string(result.layer_count) + " layers");
        logger.info("   - Adaptation score: " + std::to_string(result.adaptation_score));
    }

    // Test 3: GPU-accelerated processing (if available)
    logger.info("📊 Test 3: GPU-Accelerated Processing");
    {
        algorithms::AdvancedLayerConfig gpu_config = config;
        gpu_config.max_threads = 8;
        gpu_config.use_gpu_acceleration = true;

        algorithms::AdvancedLayerGenerator gpu_generator(gpu_config);

        utils::PerformanceTimer timer;
        timer.start("gpu_test");

        auto result = gpu_generator.generate_adaptive_layers(test_mesh, 15.0);

        double elapsed_time = timer.end("gpu_test");

        logger.info("✅ GPU test completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Generated " + std::to_string(result.layer_count) + " layers");
        logger.info("   - Adaptation score: " + std::to_string(result.adaptation_score));

        // Print detailed statistics
        gpu_generator.print_generation_report(result);
    }
}

// Test parallel layer generation specifically
void test_parallel_layer_generation() {
    auto& logger = utils::Logger::instance();
    logger.info("🧵 Testing Parallel Layer Generation");

    // Create test mesh
    geometry::Mesh test_mesh = create_complex_test_mesh(6); // 6x6x6 = 216 triangles

    // Configuration
    algorithms::AdvancedLayerConfig config;
    config.enable_adaptive_heights = true;
    config.max_threads = 4;
    config.use_gpu_acceleration = true;

    algorithms::AdvancedLayerGenerator generator(config);

    // Generate layer heights
    std::vector<double> layer_heights;
    for (int i = 0; i < 50; ++i) {
        layer_heights.push_back(0.2 + (i % 5) * 0.02); // Varying heights
    }

    logger.info("📊 Testing parallel layer generation with " + std::to_string(layer_heights.size()) + " layers");

    // Test parallel layer generation
    std::vector<engine::SliceLayer> layers;

    utils::PerformanceTimer timer;
    timer.start("parallel_layer_generation");

    generator.generate_layers_parallel(test_mesh, layer_heights, layers);

    double elapsed_time = timer.end("parallel_layer_generation");

    logger.info("✅ Parallel layer generation completed in " + std::to_string(elapsed_time) + "ms");
    logger.info("   - Generated " + std::to_string(layers.size()) + " layers");

    // Test parallel layer processing
    logger.info("📊 Testing parallel layer processing");

    config::PrintConfig print_config;
    print_config.layer_height = 0.2;

    timer.start("parallel_layer_processing");
    generator.process_layers_parallel(layers, print_config);
    elapsed_time = timer.end("parallel_layer_processing");

    logger.info("✅ Parallel layer processing completed in " + std::to_string(elapsed_time) + "ms");

    // Print algorithm statistics
    logger.info("📊 Algorithm Statistics:");
    logger.info(generator.get_algorithm_stats());
}

int main() {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    logger.info("🚀 TurboSnail Parallel Layer Generation Test");
    logger.info("==========================================");

    try {
        // Test performance comparison
        test_performance_comparison();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test parallel layer generation
        test_parallel_layer_generation();

        logger.info("\n✅ All tests completed successfully!");

    } catch (const std::exception& e) {
        logger.error("❌ Test failed with exception: " + std::string(e.what()));
        return 1;
    }

    return 0;
}