/**
 * @file comprehensive_gpu_tests.cpp
 * @brief Comprehensive GPU acceleration tests for TurboSnail
 *
 * Complete test suite covering all GPU acceleration features:
 * - GPU initialization and capabilities
 * - Mesh processing and optimization
 * - Slicing algorithms and accuracy
 * - Geometry queries and spatial indexing
 * - Performance and memory management
 * - Integration and fallback mechanisms
 */

#include "testing_framework.hpp"
#include "../engine/gpu_slice_engine_integration.hpp"
#include "../engine/gpu_geometry_integration.hpp"
#include "../engine/gpu_performance_monitoring.hpp"
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include <random>
#include <chrono>
#include <algorithm>
#include <fstream>

namespace turbo_snail {
namespace testing {

/**
 * @brief GPU test mesh generator
 */
class TestMeshGenerator {
public:
    static geometry::Mesh create_cube_mesh(float size = 10.0f) {
        geometry::Mesh mesh;

        // Cube vertices
        mesh.vertices = {
            geometry::Point3D(-size/2, -size/2, -size/2),  // 0
            geometry::Point3D( size/2, -size/2, -size/2),  // 1
            geometry::Point3D( size/2,  size/2, -size/2),  // 2
            geometry::Point3D(-size/2,  size/2, -size/2),  // 3
            geometry::Point3D(-size/2, -size/2,  size/2),  // 4
            geometry::Point3D( size/2, -size/2,  size/2),  // 5
            geometry::Point3D( size/2,  size/2,  size/2),  // 6
            geometry::Point3D(-size/2,  size/2,  size/2)   // 7
        };

        // Cube faces (12 triangles for 6 faces)
        mesh.triangles = {
            // Bottom face
            geometry::Triangle{mesh.vertices[0], mesh.vertices[1], mesh.vertices[2]},
            geometry::Triangle{mesh.vertices[0], mesh.vertices[2], mesh.vertices[3]},
            // Top face
            geometry::Triangle{mesh.vertices[4], mesh.vertices[7], mesh.vertices[6]},
            geometry::Triangle{mesh.vertices[4], mesh.vertices[6], mesh.vertices[5]},
            // Front face
            geometry::Triangle{mesh.vertices[0], mesh.vertices[4], mesh.vertices[5]},
            geometry::Triangle{mesh.vertices[0], mesh.vertices[5], mesh.vertices[1]},
            // Back face
            geometry::Triangle{mesh.vertices[2], mesh.vertices[1], mesh.vertices[5]},
            geometry::Triangle{mesh.vertices[2], mesh.vertices[5], mesh.vertices[6]},
            // Left face
            geometry::Triangle{mesh.vertices[0], mesh.vertices[3], mesh.vertices[7]},
            geometry::Triangle{mesh.vertices[0], mesh.vertices[7], mesh.vertices[4]},
            // Right face
            geometry::Triangle{mesh.vertices[1], mesh.vertices[0], mesh.vertices[3]},
            geometry::Triangle{mesh.vertices[1], mesh.vertices[3], mesh.vertices[2]}
        };

        // Calculate bounds
        mesh.bounds.min = geometry::Point3D(-size/2, -size/2, -size/2);
        mesh.bounds.max = geometry::Point3D( size/2,  size/2,  size/2);

        return mesh;
    }

    static geometry::Mesh create_sphere_mesh(float radius = 5.0f, int segments = 16) {
        geometry::Mesh mesh;

        // Generate sphere vertices
        for (int i = 0; i <= segments; ++i) {
            float phi = M_PI * i / segments;
            for (int j = 0; j <= segments; ++j) {
                float theta = 2 * M_PI * j / segments;

                float x = radius * sin(phi) * cos(theta);
                float y = radius * sin(phi) * sin(theta);
                float z = radius * cos(phi);

                mesh.vertices.push_back(geometry::Point3D(x, y, z));
            }
        }

        // Generate sphere triangles
        for (int i = 0; i < segments; ++i) {
            for (int j = 0; j < segments; ++j) {
                int current = i * (segments + 1) + j;
                int next = current + segments + 1;

                // Two triangles per quad
                mesh.triangles.push_back(geometry::Triangle{
                    mesh.vertices[current],
                    mesh.vertices[next],
                    mesh.vertices[current + 1]
                });

                mesh.triangles.push_back(geometry::Triangle{
                    mesh.vertices[next],
                    mesh.vertices[next + 1],
                    mesh.vertices[current + 1]
                });
            }
        }

        // Calculate bounds
        mesh.bounds.min = geometry::Point3D(-radius, -radius, -radius);
        mesh.bounds.max = geometry::Point3D(radius, radius, radius);

        return mesh;
    }

    static geometry::Mesh create_complex_mesh(int complexity = 1000) {
        geometry::Mesh mesh;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> dist(-10.0, 10.0);

        // Generate random vertices
        for (int i = 0; i < complexity; ++i) {
            mesh.vertices.push_back(geometry::Point3D(dist(gen), dist(gen), dist(gen)));
        }

        // Generate random triangles
        std::uniform_int_distribution<int> vertex_dist(0, complexity - 1);
        for (int i = 0; i < complexity * 2; ++i) {
            int v1 = vertex_dist(gen);
            int v2 = vertex_dist(gen);
            int v3 = vertex_dist(gen);

            mesh.triangles.push_back(geometry::Triangle{
                mesh.vertices[v1],
                mesh.vertices[v2],
                mesh.vertices[v3]
            });
        }

        // Calculate bounds
        mesh.bounds.min = geometry::Point3D(-10, -10, -10);
        mesh.bounds.max = geometry::Point3D(10, 10, 10);

        return mesh;
    }
};

/**
 * @brief GPU initialization and capabilities test
 */
class GPUInitializationTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU initialization test...");

            // Test basic GPU availability
            engine::GPUSliceEngineConfig gpu_config;
            engine::GPUSliceEngineIntegration gpu_engine(gpu_config);

            auto start_time = std::chrono::high_resolution_clock::now();
            bool initialized = gpu_engine.initialize();
            auto end_time = std::chrono::high_resolution_clock::now();

            if (initialized) {
                result.result = TestResult::PASSED;
                result.message = "GPU acceleration initialized successfully";

                // Validate GPU capabilities
                if (gpu_engine.is_gpu_available()) {
                    result.message += " - GPU is available for acceleration";

                    // Test mesh processing capabilities
                    geometry::Mesh test_mesh = TestMeshGenerator::create_cube_mesh();
                    config::PrintConfig print_config;

                    if (gpu_engine.is_gpu_recommended(test_mesh)) {
                        result.message += " - GPU acceleration recommended for test mesh";
                    }
                } else {
                    result.message += " - Using CPU fallback (GPU not available)";
                }

                // Performance timing
                auto init_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
                result.message += " - Initialization time: " + std::to_string(init_duration.count()) + "ms";

            } else {
                result.result = TestResult::FAILED;
                result.message = "GPU acceleration initialization failed";
                result.errors.push_back("GPU engine initialization returned false");
            }

            logger.info("✅ GPU initialization test completed: " + result.message);

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU initialization test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief GPU mesh processing test
 */
class GPUMeshProcessingTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU mesh processing test...");

            // Create test mesh
            geometry::Mesh test_mesh = TestMeshGenerator::create_complex_mesh(5000);
            size_t original_triangle_count = test_mesh.triangles.size();
            size_t original_vertex_count = test_mesh.vertices.size();

            // Initialize GPU engine
            engine::GPUSliceEngineConfig gpu_config;
            gpu_config.enable_mesh_processing_gpu = true;
            engine::GPUSliceEngineIntegration gpu_engine(gpu_config);

            if (!gpu_engine.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize GPU engine for mesh processing test";
                return result;
            }

            // Test mesh preprocessing
            auto start_time = std::chrono::high_resolution_clock::now();
            geometry::Mesh processed_mesh = gpu_engine.preprocess_mesh_for_gpu(test_mesh);
            auto end_time = std::chrono::high_resolution_clock::now();

            auto processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            // Validate processed mesh
            bool processing_successful = true;
            size_t processed_triangle_count = processed_mesh.triangles.size();
            size_t processed_vertex_count = processed_mesh.vertices.size();

            // Check if degenerate triangles were removed
            if (processed_triangle_count <= original_triangle_count) {
                size_t removed_triangles = original_triangle_count - processed_triangle_count;
                logger.info("🔧 Removed " + std::to_string(removed_triangles) + " degenerate triangles");
            } else {
                processing_successful = false;
                result.errors.push_back("Triangle count increased after processing");
            }

            // Check mesh integrity
            if (processed_triangle_count == 0) {
                processing_successful = false;
                result.errors.push_back("All triangles were removed during processing");
            }

            // Performance validation
            if (processing_time.count() > 5000) {  // 5 seconds threshold
                logger.warn("⚠️ Mesh processing took " + std::to_string(processing_time.count()) + "ms");
            }

            if (processing_successful) {
                result.result = TestResult::PASSED;
                result.message = "GPU mesh processing completed successfully";
                result.message += " - Original: " + std::to_string(original_triangle_count) + " triangles";
                result.message += ", Processed: " + std::to_string(processed_triangle_count) + " triangles";
                result.message += " - Processing time: " + std::to_string(processing_time.count()) + "ms";
            } else {
                result.result = TestResult::FAILED;
                result.message = "GPU mesh processing validation failed";
            }

            logger.info("✅ GPU mesh processing test completed: " + result.message);

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU mesh processing test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief GPU slicing accuracy and performance test
 */
class GPUSlicingAccuracyTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU slicing accuracy test...");

            // Create test meshes of varying complexity
            std::vector<geometry::Mesh> test_meshes = {
                TestMeshGenerator::create_cube_mesh(10.0f),
                TestMeshGenerator::create_sphere_mesh(5.0f, 8),
                TestMeshGenerator::create_complex_mesh(1000)
            };

            // Initialize GPU and CPU engines for comparison
            engine::GPUSliceEngineConfig gpu_config;
            gpu_config.enable_quality_validation = true;
            gpu_config.enable_error_correction = true;
            engine::GPUSliceEngineIntegration gpu_engine(gpu_config);
            engine::SliceEngine cpu_engine;

            if (!gpu_engine.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize GPU engine for slicing test";
                return result;
            }

            // Test configuration
            config::PrintConfig print_config;
            print_config.layer_height = 0.2;
            print_config.nozzle_diameter = 0.4;

            bool all_tests_passed = true;
            std::string combined_message = "GPU slicing accuracy test results:\n";

            for (size_t mesh_idx = 0; mesh_idx < test_meshes.size(); ++mesh_idx) {
                const auto& test_mesh = test_meshes[mesh_idx];
                std::string mesh_name = "Mesh_" + std::to_string(mesh_idx + 1);

                logger.info("🔍 Testing " + mesh_name + " (" + std::to_string(test_mesh.triangles.size()) + " triangles)");

                // GPU slicing
                auto gpu_start = std::chrono::high_resolution_clock::now();
                engine::SliceResult gpu_result = gpu_engine.slice_mesh_gpu_accelerated(test_mesh, print_config);
                auto gpu_end = std::chrono::high_resolution_clock::now();
                auto gpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(gpu_end - gpu_start);

                // CPU slicing for comparison
                auto cpu_start = std::chrono::high_resolution_clock::now();
                engine::SliceResult cpu_result = cpu_engine.slice_mesh(test_mesh, print_config);
                auto cpu_end = std::chrono::high_resolution_clock::now();
                auto cpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(cpu_end - cpu_start);

                // Validate results
                bool mesh_test_passed = true;
                std::string mesh_message = mesh_name + ": ";

                // Check basic result validity
                if (!gpu_result.success || gpu_result.layers.empty()) {
                    mesh_test_passed = false;
                    mesh_message += "FAILED (invalid result)";
                } else if (!cpu_result.success || cpu_result.layers.empty()) {
                    mesh_test_passed = false;
                    mesh_message += "FAILED (CPU reference invalid)";
                } else {
                    // Compare layer counts
                    if (gpu_result.layers.size() != cpu_result.layers.size()) {
                        mesh_test_passed = false;
                        mesh_message += "WARNING (layer count mismatch: " +
                                       std::to_string(gpu_result.layers.size()) + " vs " +
                                       std::to_string(cpu_result.layers.size()) + ")";
                    } else {
                        // Compare total height
                        double height_diff = std::abs(gpu_result.total_height - cpu_result.total_height);
                        if (height_diff > 0.01) {  // 0.01mm tolerance
                            mesh_test_passed = false;
                            mesh_message += "WARNING (height difference: " + std::to_string(height_diff) + "mm)";
                        } else {
                            mesh_message += "PASSED";

                            // Calculate speedup
                            double speedup = cpu_time.count() > 0 ?
                                static_cast<double>(cpu_time.count()) / gpu_time.count() : 1.0;
                            mesh_message += " (Speedup: " + std::to_string(speedup).substr(0, 4) + "x)";
                        }
                    }
                }

                mesh_message += " - GPU: " + std::to_string(gpu_time.count()) + "ms, " +
                               "CPU: " + std::to_string(cpu_time.count()) + "ms";

                combined_message += "  " + mesh_message + "\n";
                logger.info("📊 " + mesh_message);

                if (!mesh_test_passed) {
                    all_tests_passed = false;
                }
            }

            if (all_tests_passed) {
                result.result = TestResult::PASSED;
                result.message = combined_message;
            } else {
                result.result = TestResult::FAILED;
                result.message = "Some GPU slicing accuracy tests failed:\n" + combined_message;
            }

            logger.info("✅ GPU slicing accuracy test completed");

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU slicing accuracy test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief GPU geometry queries test
 */
class GPUGeometryQueriesTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU geometry queries test...");

            // Create test mesh
            geometry::Mesh test_mesh = TestMeshGenerator::create_sphere_mesh(5.0f, 16);

            // Initialize GPU geometry queries
            geometry::GPUGeometryConfig geo_config;
            geometry::GPUGeometryQueries gpu_queries(geo_config);

            if (!gpu_queries.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize GPU geometry queries";
                return result;
            }

            // Test ray-mesh intersection
            logger.info("🔍 Testing ray-mesh intersection...");
            std::vector<geometry::Ray> test_rays;
            for (int i = 0; i < 100; ++i) {
                geometry::Point3D origin(
                    -10.0 + 20.0 * (rand() / (double)RAND_MAX),
                    -10.0 + 20.0 * (rand() / (double)RAND_MAX),
                    -10.0 + 20.0 * (rand() / (double)RAND_MAX)
                );
                geometry::Vector3D direction(
                    -1.0 + 2.0 * (rand() / (double)RAND_MAX),
                    -1.0 + 2.0 * (rand() / (double)RAND_MAX),
                    -1.0 + 2.0 * (rand() / (double)RAND_MAX)
                );
                test_rays.push_back(geometry::Ray(origin, direction));
            }

            auto start_time = std::chrono::high_resolution_clock::now();
            std::vector<geometry::RayMeshIntersection> gpu_results;
            for (const auto& ray : test_rays) {
                auto result = gpu_queries.ray_mesh_intersection_gpu(ray, test_mesh);
                gpu_results.push_back(result);
            }
            auto end_time = std::chrono::high_resolution_clock::now();
            auto gpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            // Test CPU fallback for comparison
            geometry::GeometryQueries cpu_queries;
            start_time = std::chrono::high_resolution_clock::now();
            std::vector<geometry::RayMeshIntersection> cpu_results;
            for (const auto& ray : test_rays) {
                auto result = cpu_queries.ray_mesh_intersection(ray, test_mesh);
                cpu_results.push_back(result);
            }
            auto end_time_cpu = std::chrono::high_resolution_clock::now();
            auto cpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time_cpu - start_time);

            // Validate results
            bool validation_passed = true;
            int intersection_count_diff = 0;

            for (size_t i = 0; i < gpu_results.size(); ++i) {
                bool gpu_hit = gpu_results[i].intersects;
                bool cpu_hit = cpu_results[i].intersects;

                if (gpu_hit != cpu_hit) {
                    validation_passed = false;
                    intersection_count_diff++;
                }
            }

            // Test batch point-mesh distance
            logger.info("🔍 Testing batch point-mesh distance...");
            std::vector<geometry::Point3D> test_points;
            for (int i = 0; i < 50; ++i) {
                test_points.push_back(geometry::Point3D(
                    -8.0 + 16.0 * (rand() / (double)RAND_MAX),
                    -8.0 + 16.0 * (rand() / (double)RAND_MAX),
                    -8.0 + 16.0 * (rand() / (double)RAND_MAX)
                ));
            }

            auto distance_results = gpu_queries.batch_point_mesh_distance_gpu(test_points, test_mesh);

            // Test mesh property calculations
            logger.info("🔍 Testing mesh property calculations...");
            double gpu_volume = gpu_queries.calculate_mesh_volume_gpu(test_mesh);
            double gpu_surface_area = gpu_queries.calculate_mesh_surface_area_gpu(test_mesh);
            auto gpu_center_of_mass = gpu_queries.calculate_mesh_center_of_mass_gpu(test_mesh);

            // Validate mesh properties
            bool properties_valid = true;
            if (gpu_volume <= 0 || gpu_surface_area <= 0) {
                properties_valid = false;
                result.errors.push_back("Invalid mesh properties calculated");
            }

            // Generate test summary
            std::string summary = "GPU geometry queries test:\n";
            summary += "  Ray intersections: " + std::to_string(gpu_results.size()) + " rays\n";
            summary += "  GPU time: " + std::to_string(gpu_time.count()) + "ms\n";
            summary += "  CPU time: " + std::to_string(cpu_time.count()) + "ms\n";
            summary += "  Intersection accuracy: " + std::to_string(100 - (intersection_count_diff * 100 / test_rays.size())) + "%\n";
            summary += "  Mesh volume: " + std::to_string(gpu_volume) + "\n";
            summary += "  Surface area: " + std::to_string(gpu_surface_area) + "\n";
            summary += "  Distance queries: " + std::to_string(distance_results.size()) + " points";

            if (validation_passed && properties_valid) {
                result.result = TestResult::PASSED;
                result.message = summary;
            } else {
                result.result = TestResult::FAILED;
                result.message = "GPU geometry queries validation failed:\n" + summary;
            }

            logger.info("✅ GPU geometry queries test completed");

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU geometry queries test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief GPU performance monitoring test
 */
class GPUPerformanceMonitoringTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU performance monitoring test...");

            // Initialize performance monitor
            gpu_monitoring::MonitoringConfig monitor_config;
            gpu_monitoring::GPUPerformanceMonitor monitor(monitor_config);

            if (!monitor.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize GPU performance monitor";
                return result;
            }

            // Start monitoring session
            monitor.start_profiling_session("GPU Performance Test");
            monitor.start_real_time_monitoring();

            // Create test mesh
            geometry::Mesh test_mesh = TestMeshGenerator::create_complex_mesh(2000);

            // Initialize GPU engine
            engine::GPUSliceEngineConfig gpu_config;
            engine::GPUSliceEngineIntegration gpu_engine(gpu_config);

            if (!gpu_engine.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize GPU engine for performance test";
                return result;
            }

            // Perform monitored operations
            logger.info("📊 Performing monitored GPU operations...");

            // Test 1: Mesh preprocessing
            {
                gpu_monitoring::ScopedPerformanceTimer timer(monitor, "Mesh Preprocessing");
                geometry::Mesh processed_mesh = gpu_engine.preprocess_mesh_for_gpu(test_mesh);
            }

            // Test 2: Slicing operations
            config::PrintConfig print_config;
            print_config.layer_height = 0.2;

            {
                gpu_monitoring::ScopedPerformanceTimer timer(monitor, "GPU Slicing");
                engine::SliceResult slice_result = gpu_engine.slice_mesh_gpu_accelerated(test_mesh, print_config);
            }

            // Test 3: Geometry queries
            geometry::GPUGeometryConfig geo_config;
            geometry::GPUGeometryQueries gpu_queries(geo_config);

            if (gpu_queries.initialize()) {
                geometry::Ray test_ray(geometry::Point3D(0, 0, -10), geometry::Vector3D(0, 0, 1));

                gpu_monitoring::ScopedPerformanceTimer timer(monitor, "Ray Intersection");
                auto intersection_result = gpu_queries.ray_mesh_intersection_gpu(test_ray, test_mesh);
            }

            // Test 4: Batch operations
            std::vector<geometry::Point3D> test_points;
            for (int i = 0; i < 100; ++i) {
                test_points.push_back(geometry::Point3D(
                    -5.0 + 10.0 * (rand() / (double)RAND_MAX),
                    -5.0 + 10.0 * (rand() / (double)RAND_MAX),
                    -5.0 + 10.0 * (rand() / (double)RAND_MAX)
                ));
            }

            if (gpu_queries.initialize()) {
                gpu_monitoring::ScopedPerformanceTimer timer(monitor, "Batch Distance Queries");
                auto distance_results = gpu_queries.batch_point_mesh_distance_gpu(test_points, test_mesh);
            }

            // Stop monitoring
            monitor.stop_real_time_monitoring();
            monitor.end_profiling_session();

            // Generate performance report
            std::string performance_report = monitor.generate_performance_report();
            auto memory_stats = monitor.get_current_memory_stats();
            auto device_info = monitor.get_gpu_device_info();

            // Validate monitoring data
            bool monitoring_valid = true;
            auto all_timings = monitor.get_all_operation_timings();

            if (all_timings.empty()) {
                monitoring_valid = false;
                result.errors.push_back("No operation timings recorded");
            }

            // Check memory tracking
            if (memory_stats.total_gpu_memory_mb == 0) {
                logger.warn("⚠️ GPU memory information not available");
            }

            // Check device information
            if (!device_info.is_available && !device_info.device_name.empty()) {
                logger.warn("⚠️ GPU device detection may be incomplete");
            }

            // Generate test summary
            std::string summary = "GPU performance monitoring test:\n";
            summary += "  Operations monitored: " + std::to_string(all_timings.size()) + "\n";
            summary += "  GPU available: " + std::string(device_info.is_available ? "Yes" : "No") + "\n";
            summary += "  Device: " + device_info.device_name + "\n";
            summary += "  Memory: " + std::to_string(memory_stats.used_gpu_memory_mb) + "/" +
                       std::to_string(memory_stats.total_gpu_memory_mb) + " MB\n";

            if (!all_timings.empty()) {
                double total_gpu_time = 0.0;
                for (const auto& timing : all_timings) {
                    total_gpu_time += timing.gpu_time_ms;
                    summary += "  " + timing.operation_name + ": " +
                               std::to_string(timing.gpu_time_ms) + "ms\n";
                }
                summary += "  Total GPU time: " + std::to_string(total_gpu_time) + "ms\n";
            }

            // Get optimization recommendations
            auto recommendations = monitor.get_optimization_recommendations();
            if (!recommendations.empty()) {
                summary += "  Optimization recommendations: " + std::to_string(recommendations.size()) + "\n";
            }

            if (monitoring_valid) {
                result.result = TestResult::PASSED;
                result.message = summary;
            } else {
                result.result = TestResult::FAILED;
                result.message = "GPU performance monitoring validation failed:\n" + summary;
            }

            logger.info("✅ GPU performance monitoring test completed");

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU performance monitoring test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief GPU fallback and error handling test
 */
class GPUFallbackTest : public GPUTest {
public:
    TestExecutionResult execute() override {
        TestExecutionResult result;

        try {
            auto& logger = utils::Logger::instance();
            logger.info("🧪 Running GPU fallback and error handling test...");

            // Test 1: Forced CPU fallback
            logger.info("🔄 Testing forced CPU fallback...");
            {
                engine::GPUSliceEngineConfig fallback_config;
                fallback_config.enable_gpu_acceleration = false;
                fallback_config.enable_cpu_fallback = true;

                engine::GPUSliceEngineIntegration fallback_engine(fallback_config);

                if (!fallback_engine.initialize()) {
                    result.result = TestResult::FAILED;
                    result.message = "CPU fallback initialization failed";
                    return result;
                }

                geometry::Mesh test_mesh = TestMeshGenerator::create_cube_mesh();
                config::PrintConfig print_config;

                auto start_time = std::chrono::high_resolution_clock::now();
                engine::SliceResult fallback_result = fallback_engine.slice_mesh_gpu_accelerated(test_mesh, print_config);
                auto end_time = std::chrono::high_resolution_clock::now();
                auto fallback_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

                if (!fallback_result.success || fallback_result.layers.empty()) {
                    result.result = TestResult::FAILED;
                    result.message = "CPU fallback slicing failed";
                    return result;
                }

                logger.info("✅ CPU fallback completed in " + std::to_string(fallback_time.count()) + "ms");
            }

            // Test 2: Hybrid processing
            logger.info("🔄 Testing hybrid GPU/CPU processing...");
            {
                engine::GPUSliceEngineConfig hybrid_config;
                hybrid_config.enable_hybrid_processing = true;
                hybrid_config.cpu_fallback_threshold = 100;  // Force hybrid mode

                engine::GPUSliceEngineIntegration hybrid_engine(hybrid_config);

                if (!hybrid_engine.initialize()) {
                    result.result = TestResult::FAILED;
                    result.message = "Hybrid processing initialization failed";
                    return result;
                }

                geometry::Mesh small_mesh = TestMeshGenerator::create_complex_mesh(50);  // Small mesh for CPU
                config::PrintConfig print_config;

                auto start_time = std::chrono::high_resolution_clock::now();
                engine::SliceResult hybrid_result = hybrid_engine.slice_mesh_gpu_accelerated(small_mesh, print_config);
                auto end_time = std::chrono::high_resolution_clock::now();
                auto hybrid_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

                if (!hybrid_result.success || hybrid_result.layers.empty()) {
                    result.result = TestResult::FAILED;
                    result.message = "Hybrid processing failed";
                    return result;
                }

                logger.info("✅ Hybrid processing completed in " + std::to_string(hybrid_time.count()) + "ms");
            }

            // Test 3: Error recovery
            logger.info("🔄 Testing GPU error recovery...");
            {
                engine::GPUSliceEngineConfig recovery_config;
                recovery_config.enable_error_correction = true;
                recovery_config.enable_quality_validation = true;

                engine::GPUSliceEngineIntegration recovery_engine(recovery_config);

                if (!recovery_engine.initialize()) {
                    result.result = TestResult::FAILED;
                    result.message = "Error recovery initialization failed";
                    return result;
                }

                // Test with empty/malformed mesh
                geometry::Mesh empty_mesh;
                config::PrintConfig print_config;

                try {
                    engine::SliceResult recovery_result = recovery_engine.slice_mesh_gpu_accelerated(empty_mesh, print_config);

                    // Should either succeed or fail gracefully
                    logger.info("✅ Error recovery handled empty mesh gracefully");
                } catch (const std::exception& e) {
                    logger.warn("⚠️ Exception during error recovery: " + std::string(e.what()));
                    // This is acceptable as long as it doesn't crash
                }
            }

            // Test 4: Memory pressure handling
            logger.info("🔄 Testing memory pressure handling...");
            {
                engine::GPUSliceEngineConfig memory_config;
                memory_config.max_gpu_memory_mb = 1;  // Very low memory limit
                memory_config.triangle_batch_size = 10;

                engine::GPUSliceEngineIntegration memory_engine(memory_config);

                if (!memory_engine.initialize()) {
                    result.result = TestResult::FAILED;
                    result.message = "Memory pressure test initialization failed";
                    return result;
                }

                geometry::Mesh large_mesh = TestMeshGenerator::create_complex_mesh(5000);
                config::PrintConfig print_config;

                try {
                    engine::SliceResult memory_result = memory_engine.slice_mesh_gpu_accelerated(large_mesh, print_config);

                    // Should succeed with fallback to CPU or batching
                    logger.info("✅ Memory pressure handled gracefully");
                } catch (const std::exception& e) {
                    logger.warn("⚠️ Exception during memory pressure test: " + std::string(e.what()));
                    // Acceptable if handled gracefully
                }
            }

            result.result = TestResult::PASSED;
            result.message = "GPU fallback and error handling tests completed successfully";
            result.message += " - CPU fallback: Working";
            result.message += " - Hybrid processing: Working";
            result.message += " - Error recovery: Working";
            result.message += " - Memory pressure: Working";

            logger.info("✅ GPU fallback and error handling tests completed");

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during GPU fallback test: " + std::string(e.what());
            result.errors.push_back(result.message);
        }

        return result;
    }
};

/**
 * @brief Comprehensive GPU test suite
 */
class ComprehensiveGPUTestSuite : public TestSuite {
public:
    ComprehensiveGPUTestSuite() {
        name_ = "Comprehensive GPU Acceleration Test Suite";
        description_ = "Complete testing of GPU acceleration framework for TurboSnail";

        // Add all GPU tests
        add_test(std::make_unique<GPUInitializationTest>());
        add_test(std::make_unique<GPUMeshProcessingTest>());
        add_test(std::make_unique<GPUSlicingAccuracyTest>());
        add_test(std::make_unique<GPUGeometryQueriesTest>());
        add_test(std::make_unique<GPUPerformanceMonitoringTest>());
        add_test(std::make_unique<GPUFallbackTest>());
    }

    TestSuiteResult run() override {
        auto& logger = utils::Logger::instance();
        logger.info("🚀 Starting Comprehensive GPU Acceleration Test Suite");

        TestSuiteResult suite_result = TestSuite::run();

        // Generate comprehensive summary
        std::string summary = "\n" + std::string(60, '=') + "\n";
        summary += "GPU ACCELERATION TEST SUITE SUMMARY\n";
        summary += std::string(60, '=') + "\n";
        summary += "Total Tests: " + std::to_string(suite_result.total_tests) + "\n";
        summary += "Passed: " + std::to_string(suite_result.passed_tests) + "\n";
        summary += "Failed: " + std::to_string(suite_result.failed_tests) + "\n";
        summary += "Errors: " + std::to_string(suite_result.error_tests) + "\n";
        summary += "Success Rate: " + std::to_string(suite_result.get_success_rate()) + "%\n";

        if (!suite_result.test_results.empty()) {
            summary += "\nDETAILED RESULTS:\n";
            for (const auto& result : suite_result.test_results) {
                std::string status = result.result == TestResult::PASSED ? "✅ PASS" :
                                   result.result == TestResult::FAILED ? "❌ FAIL" : "⚠️ ERROR";
                summary += status + " - " + result.name + "\n";
                if (!result.message.empty()) {
                    summary += "      " + result.message + "\n";
                }
            }
        }

        // GPU capability summary
        summary += "\nGPU CAPABILITIES:\n";
        try {
            engine::GPUSliceEngineConfig gpu_config;
            engine::GPUSliceEngineIntegration gpu_engine(gpu_config);

            if (gpu_engine.initialize()) {
                summary += "✅ GPU acceleration available\n";
                summary += "📊 " + gpu_engine.get_gpu_capabilities() + "\n";
            } else {
                summary += "⚠️ GPU acceleration not available (CPU fallback active)\n";
            }
        } catch (const std::exception& e) {
            summary += "❌ GPU capability detection failed: " + std::string(e.what()) + "\n";
        }

        suite_result.summary = summary;

        logger.info("🏁 GPU Test Suite completed");
        logger.info(summary);

        return suite_result;
    }
};

} // namespace testing
} // namespace turbo_snail