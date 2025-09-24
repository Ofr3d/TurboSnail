/**
 * @file test_auto_tuning_system.cpp
 * @brief Test program for auto-tuning system and critical path optimization
 */

#include "engine/optimization/auto_tuning_system.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/algorithms/advanced_layer_generator.hpp"
#include "geometry/geometry_types.hpp"
#include "config/gcode/print_config.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <chrono>

using namespace turbo_snail;

// Create a test mesh with specified characteristics
geometry::Mesh create_test_mesh(size_t triangle_count, double complexity = 0.5) {
    geometry::Mesh mesh;
    std::random_device rd;
    std::mt19937 gen(rd());

    if (complexity < 0.3) {
        // Simple mesh - large, uniform triangles
        std::uniform_real_distribution<double> dist(0.0, 10.0);
        for (size_t i = 0; i < triangle_count; ++i) {
            double x = dist(gen);
            double y = dist(gen);
            double z = dist(gen);

            mesh.triangles.push_back(geometry::Triangle(
                geometry::Point3D(x, y, z),
                geometry::Point3D(x + 2, y, z),
                geometry::Point3D(x + 1, y + 2, z)
            ));
        }
    } else if (complexity < 0.7) {
        // Medium complexity - varied triangle sizes
        std::uniform_real_distribution<double> dist(0.0, 20.0);
        std::uniform_real_distribution<double> size_dist(0.1, 3.0);

        for (size_t i = 0; i < triangle_count; ++i) {
            double x = dist(gen);
            double y = dist(gen);
            double z = dist(gen);
            double size = size_dist(gen);

            mesh.triangles.push_back(geometry::Triangle(
                geometry::Point3D(x, y, z),
                geometry::Point3D(x + size, y, z),
                geometry::Point3D(x + size/2, y + size, z)
            ));
        }
    } else {
        // High complexity - small, detailed triangles
        std::uniform_real_distribution<double> dist(0.0, 50.0);
        std::uniform_real_distribution<double> size_dist(0.01, 0.5);

        for (size_t i = 0; i < triangle_count; ++i) {
            double x = dist(gen);
            double y = dist(gen);
            double z = dist(gen);
            double size = size_dist(gen);

            mesh.triangles.push_back(geometry::Triangle(
                geometry::Point3D(x, y, z),
                geometry::Point3D(x + size, y, z),
                geometry::Point3D(x + size/2, y + size, z)
            ));
        }
    }

    return mesh;
}

// Test hardware detection
void test_hardware_detection() {
    auto& logger = utils::Logger::instance();
    logger.info("🖥️ Testing Hardware Detection");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    auto profile = tuning_system.detect_hardware_capabilities();

    logger.info("Hardware Profile:");
    logger.info("  CPU Cores: " + std::to_string(profile.cpu_cores));
    logger.info("  CPU Threads: " + std::to_string(profile.cpu_threads));
    logger.info("  CPU Frequency: " + std::to_string(profile.cpu_frequency_ghz) + " GHz");
    logger.info("  CPU AVX2: " + std::string(profile.cpu_has_avx2 ? "Yes" : "No"));
    logger.info("  GPU Available: " + std::string(profile.gpu_available ? "Yes" : "No"));
    logger.info("  System Memory: " + std::to_string(profile.system_memory_mb) + " MB");
    logger.info("  Performance Score: " + std::to_string(profile.overall_performance_score));
}

// Test mesh analysis
void test_mesh_analysis() {
    auto& logger = utils::Logger::instance();
    logger.info("📐 Testing Mesh Analysis");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Test with different mesh types
    std::vector<std::pair<std::string, geometry::Mesh>> test_meshes = {
        {"Simple (100 triangles)", create_test_mesh(100, 0.2)},
        {"Medium (1000 triangles)", create_test_mesh(1000, 0.5)},
        {"Complex (10000 triangles)", create_test_mesh(10000, 0.8)}
    };

    for (const auto& [name, mesh] : test_meshes) {
        logger.info("Analyzing: " + name);

        auto chars = tuning_system.analyze_mesh(mesh);

        logger.info("  Triangle Count: " + std::to_string(chars.triangle_count));
        logger.info("  Complexity Score: " + std::to_string(chars.complexity_score));
        logger.info("  Bounding Volume: " + std::to_string(chars.bounding_volume));
        logger.info("  Surface Area: " + std::to_string(chars.surface_area));
        logger.info("  Estimated Memory: " + std::to_string(chars.estimated_memory_mb) + " MB");
        logger.info("  Aspect Ratio: " + std::to_string(chars.aspect_ratio));
    }
}

// Test algorithm optimization
void test_algorithm_optimization() {
    auto& logger = utils::Logger::instance();
    logger.info("⚙️ Testing Algorithm Optimization");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Test mesh
    geometry::Mesh test_mesh = create_test_mesh(5000, 0.6);
    double z_height = 5.0;

    // Test intersection optimization
    logger.info("🔍 Testing Intersection Optimization");
    auto intersection_config = tuning_system.optimize_for_intersection(test_mesh, z_height);

    logger.info("Optimized Configuration:");
    logger.info("  Algorithm: " + intersection_config.algorithm_name);
    logger.info("  Use GPU: " + std::string(intersection_config.use_gpu ? "Yes" : "No"));
    logger.info("  Use Parallel CPU: " + std::string(intersection_config.use_parallel_cpu ? "Yes" : "No"));
    logger.info("  Thread Count: " + std::to_string(intersection_config.thread_count));
    logger.info("  Spatial Indexing: " + std::string(intersection_config.use_spatial_indexing ? "Yes" : "No"));
    logger.info("  Early Rejection: " + std::string(intersection_config.use_early_rejection ? "Yes" : "No"));
    logger.info("  Predicted Speedup: " + std::to_string(intersection_config.predicted_speedup) + "x");
    logger.info("  Confidence: " + std::to_string(intersection_config.confidence_score));

    // Test layer generation optimization
    logger.info("📊 Testing Layer Generation Optimization");
    std::vector<double> layer_heights;
    for (int i = 0; i < 100; ++i) {
        layer_heights.push_back(0.2);
    }

    auto layer_config = tuning_system.optimize_for_layer_generation(test_mesh, layer_heights);
    logger.info("Layer Generation Config:");
    logger.info("  Algorithm: " + layer_config.algorithm_name);
    logger.info("  Use GPU: " + std::string(layer_config.use_gpu ? "Yes" : "No"));
    logger.info("  Thread Count: " + std::to_string(layer_config.thread_count));
    logger.info("  Streaming: " + std::string(layer_config.use_streaming ? "Yes" : "No"));
}

// Test performance prediction
void test_performance_prediction() {
    auto& logger = utils::Logger::instance();
    logger.info("🔮 Testing Performance Prediction");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Create test configurations
    std::vector<optimization::AlgorithmConfig> configs = {
        optimization::create_baseline_config("intersection"),
        optimization::create_gpu_config("intersection"),
        optimization::create_parallel_config("intersection"),
        optimization::create_memory_optimized_config("intersection")
    };

    geometry::Mesh test_mesh = create_test_mesh(10000, 0.7);
    auto mesh_chars = tuning_system.analyze_mesh(test_mesh);

    logger.info("Performance Predictions for " + std::to_string(mesh_chars.triangle_count) + " triangles:");

    for (const auto& config : configs) {
        double perf_score = tuning_system.predict_performance(config, mesh_chars);
        double exec_time = tuning_system.predict_execution_time(config, mesh_chars);
        double mem_usage = tuning_system.predict_memory_usage(config, mesh_chars);

        logger.info("  " + config.algorithm_name + ":");
        logger.info("    Performance Score: " + std::to_string(perf_score));
        logger.info("    Predicted Time: " + std::to_string(exec_time * 1000) + " ms");
        logger.info("    Predicted Memory: " + std::to_string(mem_usage) + " MB");
    }
}

// Test adaptive optimization
void test_adaptive_optimization() {
    auto& logger = utils::Logger::instance();
    logger.info("🎯 Testing Adaptive Optimization");

    optimization::AutoTuningSystem tuning_system(optimization::create_aggressive_tuning_config());
    tuning_system.initialize();

    // Simulate multiple optimization cycles with learning
    geometry::Mesh test_mesh = create_test_mesh(5000, 0.5);
    double z_height = 5.0;

    logger.info("Running adaptive optimization cycles...");

    for (int cycle = 1; cycle <= 5; ++cycle) {
        logger.info("Cycle " + std::to_string(cycle) + ":");

        // Get optimized configuration
        auto config = tuning_system.optimize_for_intersection(test_mesh, z_height);

        // Simulate execution (in real system, this would be actual execution)
        optimization::PerformanceMetrics metrics;
        metrics.execution_time_sec = config.predicted_speedup > 1.0 ?
            0.1 / config.predicted_speedup : 0.1;  // Simulate speedup
        metrics.memory_usage_mb = tuning_system.predict_memory_usage(config,
            tuning_system.analyze_mesh(test_mesh));
        metrics.geometric_accuracy = config.enable_validation ? 0.98 : 0.92;
        metrics.speedup_vs_baseline = config.predicted_speedup;

        auto mesh_chars = tuning_system.analyze_mesh(test_mesh);
        tuning_system.record_performance(config, metrics, mesh_chars);

        logger.info("  Algorithm: " + config.algorithm_name);
        logger.info("  Speedup: " + std::to_string(metrics.speedup_vs_baseline) + "x");
        logger.info("  Accuracy: " + std::to_string(metrics.geometric_accuracy));
    }

    // Print learning report
    tuning_system.print_tuning_report();
}

// Test real-world scenario with different mesh types
void test_real_world_scenarios() {
    auto& logger = utils::Logger::instance();
    logger.info("🌍 Testing Real-World Scenarios");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Different mesh types representing real-world models
    std::vector<std::pair<std::string, geometry::Mesh>> scenarios = {
        {"Small Print (1K triangles)", create_test_mesh(1000, 0.3)},
        {"Medium Print (10K triangles)", create_test_mesh(10000, 0.5)},
        {"Large Print (100K triangles)", create_test_mesh(100000, 0.6)},
        {"Complex Model (50K triangles, high detail)", create_test_mesh(50000, 0.9)}
    };

    for (const auto& [scenario, mesh] : scenarios) {
        logger.info("📋 Scenario: " + scenario);

        auto mesh_chars = tuning_system.analyze_mesh(mesh);

        // Test all operation types
        auto intersection_config = tuning_system.optimize_for_intersection(mesh, 2.5);
        std::vector<double> layer_heights(50, 0.2);
        auto layer_config = tuning_system.optimize_for_layer_generation(mesh, layer_heights);

        logger.info("  Mesh Analysis: " + optimization::get_mesh_summary(mesh_chars));
        logger.info("  Intersection: " + intersection_config.algorithm_name +
                   " (predicted " + std::to_string(intersection_config.predicted_speedup) + "x)");
        logger.info("  Layer Generation: " + layer_config.algorithm_name +
                   " (predicted " + std::to_string(layer_config.predicted_speedup) + "x)");
    }
}

// Test configuration validation and constraints
void test_configuration_constraints() {
    auto& logger = utils::Logger::instance();
    logger.info("🔒 Testing Configuration Constraints");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Create configurations that might violate constraints
    optimization::AlgorithmConfig gpu_config = optimization::create_gpu_config("intersection");
    optimization::AlgorithmConfig parallel_config = optimization::create_parallel_config("intersection");

    // Manually create extreme configurations to test constraint handling
    optimization::AlgorithmConfig extreme_config;
    extreme_config.use_gpu = true;
    extreme_config.use_parallel_cpu = true;
    extreme_config.thread_count = 32;  // Likely more than available
    extreme_config.gpu_workgroup_size = 1024;  // Very large workgroup
    extreme_config.streaming_chunk_size = 1024 * 1024 * 1024;  // 1GB chunks

    geometry::Mesh test_mesh = create_test_mesh(1000, 0.5);
    auto mesh_chars = tuning_system.analyze_mesh(test_mesh);

    logger.info("Testing extreme configuration before constraints:");
    logger.info("  Threads: " + std::to_string(extreme_config.thread_count));
    logger.info("  Workgroup Size: " + std::to_string(extreme_config.gpu_workgroup_size));
    logger.info("  Chunk Size: " + std::to_string(extreme_config.streaming_chunk_size / (1024*1024)) + " MB");

    // Apply constraints
    tuning_system.apply_hardware_constraints(extreme_config);

    logger.info("After constraint application:");
    logger.info("  Use GPU: " + std::string(extreme_config.use_gpu ? "Yes" : "No"));
    logger.info("  Threads: " + std::to_string(extreme_config.thread_count));
    logger.info("  Workgroup Size: " + std::to_string(extreme_config.gpu_workgroup_size));
    logger.info("  Chunk Size: " + std::to_string(extreme_config.streaming_chunk_size / (1024*1024)) + " MB");
}

// Benchmark critical path algorithms
void test_critical_path_benchmark() {
    auto& logger = utils::Logger::instance();
    logger.info("⏱️ Critical Path Algorithm Benchmark");

    optimization::AutoTuningSystem tuning_system;
    tuning_system.initialize();

    // Test mesh representing a complex print
    geometry::Mesh test_mesh = create_test_mesh(25000, 0.7);
    auto mesh_chars = tuning_system.analyze_mesh(test_mesh);

    logger.info("Benchmarking with: " + optimization::get_mesh_summary(mesh_chars));

    // Benchmark mesh-plane intersection with different configurations
    std::vector<std::pair<std::string, optimization::AlgorithmConfig>> configs = {
        {"Baseline", optimization::create_baseline_config("intersection")},
        {"Parallel CPU", optimization::create_parallel_config("intersection")},
        {"Memory Optimized", optimization::create_memory_optimized_config("intersection")}
    };

    double z_height = 5.0;

    for (const auto& [name, config] : configs) {
        logger.info("🔬 Testing: " + name);

        // Apply configuration constraints
        optimization::AlgorithmConfig constrained_config = config;
        tuning_system.apply_hardware_constraints(constrained_config);

        // Time the actual intersection operation
        utils::PerformanceTimer timer;
        timer.start(name + "_intersection");

        geometry::MeshPlaneIntersector intersector;
        geometry::IntersectionParameters params;
        params.parallel_processing = constrained_config.use_parallel_cpu;
        params.max_threads = constrained_config.thread_count;
        params.use_spatial_acceleration = constrained_config.use_spatial_indexing;
        params.spatial_grid_size = constrained_config.spatial_grid_size;

        auto result = intersector.intersect_mesh(test_mesh, z_height, params);

        double elapsed_time = timer.end(name + "_intersection");

        // Record performance
        optimization::PerformanceMetrics metrics;
        metrics.execution_time_sec = elapsed_time;
        metrics.memory_usage_mb = mesh_chars.estimated_memory_mb;
        metrics.geometric_accuracy = 0.98;
        metrics.speedup_vs_baseline = (name == "Baseline") ? 1.0 : (configs[0].second.predicted_speedup / constrained_config.predicted_speedup);

        tuning_system.record_performance(constrained_config, metrics, mesh_chars);

        logger.info("  Time: " + std::to_string(elapsed_time * 1000) + " ms");
        logger.info("  Intersections: " + std::to_string(result.intersections_found));
        logger.info("  Contours: " + std::to_string(result.contours_extracted));
        logger.info("  Speedup: " + std::to_string(metrics.speedup_vs_baseline) + "x");
    }
}

int main() {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    logger.info("🚀 TurboSnail Auto-Tuning System Test");
    logger.info("===================================");

    try {
        // Test hardware detection
        test_hardware_detection();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test mesh analysis
        test_mesh_analysis();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test algorithm optimization
        test_algorithm_optimization();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test performance prediction
        test_performance_prediction();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test adaptive optimization
        test_adaptive_optimization();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test real-world scenarios
        test_real_world_scenarios();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test configuration constraints
        test_configuration_constraints();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Benchmark critical path
        test_critical_path_benchmark();

        logger.info("\n✅ All auto-tuning system tests completed successfully!");

    } catch (const std::exception& e) {
        logger.error("❌ Auto-tuning test failed with exception: " + std::string(e.what()));
        return 1;
    }

    return 0;
}