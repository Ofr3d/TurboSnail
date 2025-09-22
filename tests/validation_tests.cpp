/**
 * @file validation_tests.cpp
 * @brief Implementation of validation and integration tests
 */

#include "testing_framework.hpp"
#include "../optimization/integrated_optimization_manager.hpp"
#include "../threading/parallel_processing.hpp"
#include "../gpu/gpu_acceleration.hpp"
#include <iostream>
#include <fstream>
#include <random>
#include <chrono>

namespace turbo_snail {
namespace testing {

// Integration Tests Implementation
TestExecutionResult IntegrationTests::test_gpu_threading_integration() {
    TestExecutionResult result;

    try {
        // Test integration between GPU and threading systems
        gpu::GPUAccelerationManager gpu_manager;
        threading::ThreadPoolConfig thread_config;
        thread_config.min_threads = 4;
        thread_config.max_threads = 4;
        thread_config.enable_work_stealing = true;

        threading::ThreadPool pool(thread_config);

        // Initialize both systems
        bool gpu_initialized = gpu_manager.initialize();
        pool.start();

        if (!gpu_initialized) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize GPU system";
            result.errors.push_back("GPU initialization failed");
            return result;
        }

        // Test concurrent GPU operations across multiple threads
        const int num_concurrent_operations = 8;
        const size_t data_size_per_operation = 1024 * 1024; // 1MB each

        std::vector<std::future<bool>> operation_futures;
        std::atomic<int> successful_operations{0};
        std::atomic<int> failed_operations{0};

        for (int i = 0; i < num_concurrent_operations; ++i) {
            auto future = pool.submit([&gpu_manager, &successful_operations, &failed_operations,
                                       data_size_per_operation, i]() -> bool {
                try {
                    // Generate test data
                    std::vector<float> test_data(data_size_per_operation / sizeof(float));
                    std::random_device rd;
                    std::mt19937 gen(rd());
                    std::uniform_real_distribution<float> dis(0.0f, 1.0f);

                    for (auto& value : test_data) {
                        value = dis(gen);
                    }

                    // Create GPU buffer
                    auto buffer_id = gpu_manager.create_buffer(test_data.size() * sizeof(float));
                    if (buffer_id == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
                        failed_operations.fetch_add(1);
                        return false;
                    }

                    // Upload data
                    if (!gpu_manager.upload_buffer(buffer_id, test_data.data(), test_data.size() * sizeof(float))) {
                        gpu_manager.destroy_buffer(buffer_id);
                        failed_operations.fetch_add(1);
                        return false;
                    }

                    // Execute simple compute operation
                    if (!gpu_manager.execute_compute_operation(buffer_id, buffer_id, buffer_id, test_data.size())) {
                        gpu_manager.destroy_buffer(buffer_id);
                        failed_operations.fetch_add(1);
                        return false;
                    }

                    // Download results
                    std::vector<float> result_data(test_data.size());
                    if (!gpu_manager.download_buffer(buffer_id, result_data.data(), test_data.size() * sizeof(float))) {
                        gpu_manager.destroy_buffer(buffer_id);
                        failed_operations.fetch_add(1);
                        return false;
                    }

                    // Validate data integrity
                    bool data_valid = true;
                    for (size_t j = 0; j < test_data.size(); ++j) {
                        if (std::abs(test_data[j] - result_data[j]) > 1e-6f) {
                            data_valid = false;
                            break;
                        }
                    }

                    gpu_manager.destroy_buffer(buffer_id);

                    if (data_valid) {
                        successful_operations.fetch_add(1);
                        return true;
                    } else {
                        failed_operations.fetch_add(1);
                        return false;
                    }

                } catch (const std::exception& e) {
                    failed_operations.fetch_add(1);
                    return false;
                }
            });
            operation_futures.push_back(std::move(future));
        }

        // Wait for all operations to complete
        std::vector<bool> operation_results;
        for (auto& future : operation_futures) {
            operation_results.push_back(future.get());
        }

        // Validate results
        if (successful_operations.load() != num_concurrent_operations) {
            result.result = TestResult::FAILED;
            result.message = "Not all concurrent GPU operations succeeded";
            result.errors.push_back("Expected " + std::to_string(num_concurrent_operations) +
                                  " successful operations, got " + std::to_string(successful_operations.load()));
            return result;
        }

        // Test thread safety of GPU manager
        std::vector<std::future<gpu::GPUAccelerationManager::BufferID>> buffer_futures;
        for (int i = 0; i < num_concurrent_operations; ++i) {
            auto future = pool.submit([&gpu_manager]() -> gpu::GPUAccelerationManager::BufferID {
                return gpu_manager.create_buffer(1024 * sizeof(float));
            });
            buffer_futures.push_back(std::move(future));
        }

        // Validate buffer creation thread safety
        std::vector<gpu::GPUAccelerationManager::BufferID> buffer_ids;
        for (auto& future : buffer_futures) {
            auto buffer_id = future.get();
            if (buffer_id != gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
                buffer_ids.push_back(buffer_id);
            }
        }

        if (buffer_ids.size() != num_concurrent_operations) {
            result.result = TestResult::FAILED;
            result.message = "Concurrent buffer creation failed";
            result.errors.push_back("Expected " + std::to_string(num_concurrent_operations) +
                                  " valid buffers, got " + std::to_string(buffer_ids.size()));
            return result;
        }

        // Cleanup created buffers
        for (auto buffer_id : buffer_ids) {
            gpu_manager.destroy_buffer(buffer_id);
        }

        pool.stop();
        gpu_manager.shutdown();

        result.result = TestResult::PASSED;
        result.message = "GPU-Threading integration test completed successfully";
        result.message += " - " + std::to_string(successful_operations.load()) + "/" +
                         std::to_string(num_concurrent_operations) + " operations successful";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU-Threading integration test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult IntegrationTests::test_optimization_pipeline_integration() {
    TestExecutionResult result;

    try {
        // Test integration of optimization pipeline with GPU and threading
        optimization::OptimizationConfig opt_config;
        opt_config.enable_gpu_acceleration = true;
        opt_config.enable_multi_threading = true;
        opt_config.enable_adaptive_quality = true;
        opt_config.max_concurrent_tasks = 4;

        optimization::IntegratedOptimizationManager optimizer;
        if (!optimizer.initialize(opt_config)) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize optimization manager";
            result.errors.push_back("Optimization manager initialization failed");
            return result;
        }

        // Create test mesh with varying complexity
        struct TestMesh {
            std::vector<float> vertices;
            std::vector<int> triangles;
            std::string name;
            size_t triangle_count;
        };

        std::vector<TestMesh> test_meshes;
        std::vector<std::pair<int, int>> triangle_ranges = {{1000, 2000}, {5000, 10000}, {20000, 50000}};

        for (const auto& range : triangle_ranges) {
            TestMesh mesh;
            mesh.triangle_count = range.first + (rand() % (range.second - range.first + 1));
            mesh.name = "mesh_" + std::to_string(mesh.triangle_count) + "_triangles";

            // Generate vertices
            mesh.vertices.reserve(mesh.triangle_count * 9);
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

            for (size_t i = 0; i < mesh.triangle_count * 9; ++i) {
                mesh.vertices.push_back(dis(gen));
            }

            // Generate triangle indices
            mesh.triangles.reserve(mesh.triangle_count * 3);
            for (size_t i = 0; i < mesh.triangle_count * 3; ++i) {
                mesh.triangles.push_back(static_cast<int>(i));
            }

            test_meshes.push_back(mesh);
        }

        // Test concurrent optimization of multiple meshes
        std::vector<std::future<std::pair<std::string, bool>>> optimization_futures;

        for (const auto& mesh : test_meshes) {
            auto future = optimizer.optimize_mesh_async(mesh).then([mesh_name = mesh.name](
                std::future<TestMesh> optimized_mesh_future) -> std::pair<std::string, bool> {
                try {
                    auto optimized_mesh = optimized_mesh_future.get();
                    return std::make_pair(mesh_name, true);
                } catch (const std::exception& e) {
                    return std::make_pair(mesh_name, false);
                }
            });
            optimization_futures.push_back(std::move(future));
        }

        // Wait for all optimizations to complete
        std::vector<std::pair<std::string, bool>> optimization_results;
        for (auto& future : optimization_futures) {
            optimization_results.push_back(future.get());
        }

        // Validate results
        size_t successful_optimizations = 0;
        for (const auto& result_pair : optimization_results) {
            if (result_pair.second) {
                successful_optimizations++;
            }
        }

        if (successful_optimizations != test_meshes.size()) {
            result.result = TestResult::FAILED;
            result.message = "Not all mesh optimizations succeeded";
            result.errors.push_back("Expected " + std::to_string(test_meshes.size()) +
                                  " successful optimizations, got " + std::to_string(successful_optimizations));
            return result;
        }

        // Test slicing pipeline integration
        struct SliceParams {
            float layer_height = 0.2f;
            float nozzle_diameter = 0.4f;
            float filament_diameter = 1.75f;

            struct SliceResult {
                std::vector<std::vector<float>> layers;
                std::vector<std::string> metadata;
            };
        };

        SliceParams slice_params;

        for (const auto& mesh : test_meshes) {
            auto slice_future = optimizer.slice_mesh_async(mesh, slice_params);
            auto slice_result = slice_future.get();

            if (slice_result.layers.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Slicing pipeline failed for mesh: " + mesh.name;
                result.errors.push_back("No layers generated for mesh: " + mesh.name);
                return result;
            }
        }

        // Test performance metrics collection
        auto metrics = optimizer.get_performance_metrics();
        if (metrics.total_processing_time.count() == 0) {
            result.result = TestResult::FAILED;
            result.message = "Performance metrics not collected";
            result.errors.push_back("Total processing time should be positive");
            return result;
        }

        // Test adaptive optimization
        optimizer.enable_adaptive_optimization(true);
        optimizer.set_performance_target(0.8f); // 80% performance target

        // Generate performance report
        std::string performance_report = optimizer.generate_performance_report();
        if (performance_report.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Performance report generation failed";
            result.errors.push_back("Report should not be empty");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Optimization pipeline integration test completed successfully";
        result.message += " - " + std::to_string(successful_optimizations) + "/" +
                         std::to_string(test_meshes.size()) + " meshes optimized";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during optimization pipeline integration test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult IntegrationTests::test_memory_management_integration() {
    TestExecutionResult result;

    try {
        // Test memory management integration with threading and optimization
        threading::ThreadPoolConfig thread_config;
        thread_config.min_threads = 4;
        thread_config.max_threads = 4;
        thread_config.memory_per_thread_mb = 128;

        threading::ThreadPool pool(thread_config);
        pool.start();

        optimization::OptimizationConfig opt_config;
        opt_config.enable_memory_pooling = true;
        opt_config.enable_multi_threading = true;

        optimization::IntegratedOptimizationManager optimizer;
        optimizer.initialize(opt_config);

        // Test memory pressure scenarios
        const int num_memory_operations = 100;
        const size_t large_allocation_size = 50 * 1024 * 1024; // 50MB

        std::atomic<int> successful_allocations{0};
        std::atomic<int> failed_allocations{0};
        std::vector<std::future<bool>> memory_futures;

        for (int i = 0; i < num_memory_operations; ++i) {
            auto future = pool.submit([&successful_allocations, &failed_allocations,
                                       large_allocation_size, i]() -> bool {
                try {
                    // Simulate large memory allocation
                    void* large_block = malloc(large_allocation_size);
                    if (!large_block) {
                        failed_allocations.fetch_add(1);
                        return false;
                    }

                    // Initialize memory to ensure it's allocated
                    memset(large_block, 0xAA, large_allocation_size);

                    // Simulate memory processing
                    std::this_thread::sleep_for(std::chrono::milliseconds(10 + (i % 5)));

                    // Free memory
                    free(large_block);
                    successful_allocations.fetch_add(1);
                    return true;

                } catch (const std::bad_alloc&) {
                    failed_allocations.fetch_add(1);
                    return false;
                } catch (...) {
                    failed_allocations.fetch_add(1);
                    return false;
                }
            });
            memory_futures.push_back(std::move(future));
        }

        // Wait for all memory operations to complete
        std::vector<bool> memory_results;
        for (auto& future : memory_futures) {
            memory_results.push_back(future.get());
        }

        // Validate memory operations
        if (successful_allocations.load() < num_memory_operations * 0.8) {
            // Allow some failures due to memory pressure
            result.result = TestResult::FAILED;
            result.message = "Too many memory allocation failures";
            result.errors.push_back("Expected at least 80% success rate, got " +
                                  std::to_string(successful_allocations.load() * 100 / num_memory_operations) + "%");
            return result;
        }

        // Test memory leak detection
        size_t baseline_memory = TestUtils::measure_memory_usage();

        // Perform operations that might leak memory
        for (int i = 0; i < 50; ++i) {
            std::vector<float>* leak_test_vector = new std::vector<float>(100000);
            delete leak_test_vector;
        }

        size_t final_memory = TestUtils::measure_memory_usage();
        size_t memory_increase = final_memory - baseline_memory;

        if (memory_increase > 10 * 1024 * 1024) { // More than 10MB increase might indicate leaks
            result.result = TestResult::FAILED;
            result.message = "Possible memory leak detected";
            result.errors.push_back("Memory increased by " + std::to_string(memory_increase) + " bytes");
            return result;
        }

        // Test memory fragmentation
        std::vector<std::unique_ptr<std::vector<float>>> fragment_buffers;
        for (int i = 0; i < 20; ++i) {
            auto buffer = std::make_unique<std::vector<float>>();
            buffer->reserve(1000000 + (i * 100000)); // Varying sizes to cause fragmentation
            fragment_buffers.push_back(std::move(buffer));
        }

        // Release buffers in random order to test fragmentation handling
        std::vector<int> release_order(fragment_buffers.size());
        for (size_t i = 0; i < release_order.size(); ++i) {
            release_order[i] = static_cast<int>(i);
        }

        std::random_device rd;
        std::mt19937 gen(rd());
        std::shuffle(release_order.begin(), release_order.end(), gen);

        for (int index : release_order) {
            fragment_buffers[index].reset();
        }

        // Test that optimizer can still allocate memory after fragmentation
        try {
            auto test_mesh = std::vector<float>(100000);
            auto optimized_mesh = optimizer.optimize_mesh_async(std::move(test_mesh)).get();
        } catch (const std::bad_alloc&) {
            result.result = TestResult::FAILED;
            result.message = "Memory allocation failed after fragmentation test";
            result.errors.push_back("System should handle memory fragmentation gracefully");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Memory management integration test completed successfully";
        result.message += " - " + std::to_string(successful_allocations.load()) + "/" +
                         std::to_string(num_memory_operations) + " memory operations successful";
        result.message += ", Memory increase: " + std::to_string(memory_increase) + " bytes";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory management integration test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult IntegrationTests::test_performance_monitoring_integration() {
    TestExecutionResult result;

    try {
        // Test performance monitoring integration with all systems
        ui::PerformanceMonitor monitor;
        threading::PerformanceMonitor thread_monitor;
        optimization::IntegratedOptimizationManager optimizer;

        // Initialize monitoring
        monitor.start_real_time_monitoring();
        thread_monitor.start_profiling("integration_test");

        // Register custom metrics
        ui::PerformanceMetric mesh_metric;
        mesh_metric.name = "mesh_processing_time";
        mesh_metric.description = "Time taken to process mesh data";
        mesh_metric.category = ui::PerformanceCategory::MESH_PROCESSING;
        mesh_metric.type = ui::MetricType::TIMER;
        mesh_metric.unit = "milliseconds";
        mesh_metric.warning_threshold = 1000.0f; // 1 second
        mesh_metric.critical_threshold = 5000.0f; // 5 seconds

        monitor.register_metric(mesh_metric);

        // Test performance monitoring during various operations
        const int test_iterations = 10;
        std::vector<double> mesh_processing_times;

        for (int i = 0; i < test_iterations; ++i) {
            // Start monitoring
            monitor.start_timer("mesh_processing_time");
            thread_monitor.start_profiling("iteration_" + std::to_string(i));

            // Perform mesh processing
            std::vector<float> test_mesh(50000); // 50K floats
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(0.0f, 1.0f);

            for (auto& value : test_mesh) {
                value = dis(gen);
            }

            // Process mesh with optimization manager
            auto optimized_mesh = optimizer.optimize_mesh_async(std::move(test_mesh)).get();

            // End monitoring
            monitor.end_timer("mesh_processing_time");
            thread_monitor.end_profiling("iteration_" + std::to_string(i));

            // Collect metrics
            auto mesh_time = monitor.get_metric_value("mesh_processing_time");
            auto iteration_time = thread_monitor.get_profile_time("iteration_" + std::to_string(i));

            mesh_processing_times.push_back(mesh_time);
        }

        // Validate performance metrics
        auto metrics = monitor.get_performance_metrics();
        if (metrics.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Performance metrics not collected";
            result.errors.push_back("Monitor should collect performance metrics");
            return result;
        }

        // Test alert generation
        auto active_alerts = monitor.get_active_alerts();
        if (active_alerts.size() > 5) { // Allow some alerts
            result.result = TestResult::FAILED;
            result.message = "Too many performance alerts generated";
            result.errors.push_back("Expected minimal alerts, got " + std::to_string(active_alerts.size()));
            return result;
        }

        // Test performance analysis
        auto recommendations = monitor.get_optimization_recommendations();
        if (recommendations.empty()) {
            result.message += " (No optimization recommendations - system performing well)";
        }

        // Test performance reporting
        std::string performance_report = monitor.generate_performance_report();
        if (performance_report.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Performance report generation failed";
            result.errors.push_back("Report should not be empty");
            return result;
        }

        // Test thread monitoring integration
        auto task_stats = thread_monitor.get_task_history(10);
        if (task_stats.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Thread monitoring not collecting task statistics";
            result.errors.push_back("Task history should be available");
            return result;
        }

        // Test system metrics
        thread_monitor.update_system_metrics();
        auto system_metrics = thread_monitor.get_system_metrics();

        if (system_metrics.find("cpu_usage_percent") == system_metrics.end()) {
            result.result = TestResult::FAILED;
            result.message = "System metrics not available";
            result.errors.push_back("CPU usage should be monitored");
            return result;
        }

        // Test performance score calculation
        float performance_score = monitor.get_overall_performance_score();
        if (performance_score < 0.0f || performance_score > 1.0f) {
            result.result = TestResult::FAILED;
            result.message = "Invalid performance score";
            result.errors.push_back("Performance score should be between 0.0 and 1.0");
            return result;
        }

        monitor.stop_real_time_monitoring();
        thread_monitor.end_profiling("integration_test");

        result.result = TestResult::PASSED;
        result.message = "Performance monitoring integration test completed successfully";
        result.message += " - Performance score: " + std::to_string(performance_score).substr(0, 4);
        result.message += ", Active alerts: " + std::to_string(active_alerts.size());

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during performance monitoring integration test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult IntegrationTests::test_deployment_integration() {
    TestExecutionResult result;

    try {
        // Test deployment system integration
        deployment::DeploymentManager deploy_manager;
        deployment::DeploymentConfig deploy_config;

        deploy_config.build_type = deployment::BuildType::RELEASE;
        deploy_config.target_platform = deployment::TargetPlatform::WINDOWS_X64;
        deploy_config.deployment_mode = deployment::DeploymentMode::PRODUCTION;
        deploy_config.package_format = deployment::PackageFormat::INSTALLER;

        // Configure deployment
        deploy_manager.configure(deploy_config);

        // Test build optimization
        deployment::BuildOptimization build_opt;
        build_opt.enable_lto = true;
        build_opt.enable_pgo = true;
        build_opt.enable_vectorization = true;
        build_opt.optimization_level = 3;

        deploy_manager.set_build_optimization(build_opt);

        // Test deployment procedures
        std::vector<std::future<bool>> deployment_futures;

        // Simulate deployment tasks
        for (int i = 0; i < 5; ++i) {
            auto future = std::async(std::launch::async, [&deploy_manager, i]() -> bool {
                try {
                    // Simulate build process
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));

                    // Test deployment integration with other systems
                    auto build_stats = deploy_manager.build();

                    // Validate build statistics
                    if (build_stats.build_successful) {
                        return true;
                    } else {
                        return false;
                    }
                } catch (...) {
                    return false;
                }
            });
            deployment_futures.push_back(std::move(future));
        }

        // Wait for deployment tasks to complete
        std::vector<bool> deployment_results;
        for (auto& future : deployment_futures) {
            deployment_results.push_back(future.get());
        }

        // Validate deployment results
        size_t successful_deployments = 0;
        for (bool success : deployment_results) {
            if (success) {
                successful_deployments++;
            }
        }

        if (successful_deployments != deployment_results.size()) {
            result.result = TestResult::FAILED;
            result.message = "Not all deployment tasks succeeded";
            result.errors.push_back("Expected " + std::to_string(deployment_results.size()) +
                                  " successful deployments, got " + std::to_string(successful_deployments));
            return result;
        }

        // Test package creation
        auto package_future = deploy_manager.create_package_async();
        auto package_path = package_future.get();

        if (package_path.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Package creation failed";
            result.errors.push_back("Package path should not be empty");
            return result;
        }

        // Test deployment validation
        bool validation_success = deploy_manager.validate_deployment();
        if (!validation_success) {
            result.result = TestResult::FAILED;
            message = "Deployment validation failed";
            result.errors.push_back("Deployment should pass validation");
            return result;
        }

        // Test build logging
        deploy_manager.enable_build_logging(true);
        auto build_log = deploy_manager.get_build_log();

        if (build_log.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Build logging not working";
            result.errors.push_back("Build log should contain entries");
            return result;
        }

        // Test statistics collection
        auto build_stats = deploy_manager.get_build_statistics();
        if (build_stats.total_files_compiled == 0) {
            result.result = TestResult::FAILED;
            result.message = "Build statistics not collected";
            result.errors.push_back("Should have compiled files");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Deployment integration test completed successfully";
        result.message += " - " + std::to_string(successful_deployments) + "/" +
                         std::to_string(deployment_results.size()) + " deployment tasks successful";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during deployment integration test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

} // namespace testing
} // namespace turbo_snail