/**
 * @file performance_benchmarks.cpp
 * @brief Implementation of performance benchmarks for TurboSnail
 */

#include "testing_framework.hpp"
#include "../gpu/gpu_acceleration.hpp"
#include "../threading/parallel_processing.hpp"
#include "../optimization/integrated_optimization_manager.hpp"
#include <iostream>
#include <fstream>
#include <random>
#include <chrono>
#include <algorithm>

namespace turbo_snail {
namespace testing {

// Performance Benchmarks Implementation
BenchmarkResult PerformanceBenchmarks::benchmark_mesh_processing() {
    BenchmarkResult result;
    result.benchmark_name = "Mesh Processing Performance";

    try {
        optimization::IntegratedOptimizationManager optimizer;
        if (!optimizer.initialize()) {
            result.success = false;
            result.additional_metrics = "Failed to initialize optimization manager";
            return result;
        }

        // Test various mesh sizes
        std::vector<size_t> triangle_counts = {1000, 10000, 100000, 500000};
        std::string metrics_summary = "";

        for (size_t triangle_count : triangle_counts) {
            // Generate test mesh data
            std::vector<float> mesh_data;
            mesh_data.reserve(triangle_count * 9); // 3 vertices * 3 coordinates per triangle

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

            for (size_t i = 0; i < triangle_count * 9; ++i) {
                mesh_data.push_back(dis(gen));
            }

            // Benchmark mesh optimization
            auto start_time = std::chrono::high_resolution_clock::now();

            auto optimized_mesh = optimizer.optimize_mesh_async(std::move(mesh_data)).get();

            auto end_time = std::chrono::high_resolution_clock::now();
            auto execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            // Calculate metrics
            size_t memory_used = TestUtils::measure_memory_usage();
            float cpu_usage = TestUtils::measure_cpu_usage();

            metrics_summary += std::to_string(triangle_count) + " triangles: " +
                             std::to_string(execution_time.count()) + "ms, " +
                             std::to_string(memory_used) + "MB, " +
                             std::to_string(cpu_usage).substr(0, 4) + "% CPU; ";
        }

        result.success = true;
        result.additional_metrics = metrics_summary;
        result.execution_time = std::chrono::milliseconds(0); // Summary benchmark
        result.operations_per_second = 0; // Calculated per mesh size

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceBenchmarks::benchmark_slicing_performance() {
    BenchmarkResult result;
    result.benchmark_name = "Slicing Performance";

    try {
        // Test slicing with different layer heights and models
        std::vector<std::pair<std::string, float>> test_configs = {
            {"Fine", 0.1f},
            {"Standard", 0.2f},
            {"Draft", 0.3f},
            {"Fast", 0.4f}
        };

        std::string metrics_summary = "";

        for (const auto& config : test_configs) {
            const std::string& quality = config.first;
            float layer_height = config.second;

            // Create a test mesh (simplified cube)
            std::vector<float> cube_mesh = {
                // Front face
                -1.0f, -1.0f,  1.0f,
                 1.0f, -1.0f,  1.0f,
                 1.0f,  1.0f,  1.0f,
                -1.0f,  1.0f,  1.0f,
                // Back face
                -1.0f, -1.0f, -1.0f,
                -1.0f,  1.0f, -1.0f,
                 1.0f,  1.0f, -1.0f,
                 1.0f, -1.0f, -1.0f,
                // Top face
                -1.0f,  1.0f, -1.0f,
                -1.0f,  1.0f,  1.0f,
                 1.0f,  1.0f,  1.0f,
                 1.0f,  1.0f, -1.0f,
                // Bottom face
                -1.0f, -1.0f, -1.0f,
                 1.0f, -1.0f, -1.0f,
                 1.0f, -1.0f,  1.0f,
                -1.0f, -1.0f,  1.0f,
                // Right face
                 1.0f, -1.0f, -1.0f,
                 1.0f,  1.0f, -1.0f,
                 1.0f,  1.0f,  1.0f,
                 1.0f, -1.0f,  1.0f,
                // Left face
                -1.0f, -1.0f, -1.0f,
                -1.0f, -1.0f,  1.0f,
                -1.0f,  1.0f,  1.0f,
                -1.0f,  1.0f, -1.0f
            };

            // Create slice parameters
            struct SliceParams {
                float layer_height;
                float nozzle_diameter = 0.4f;
                float filament_diameter = 1.75f;
                float print_speed = 50.0f;

                using SliceResult = std::vector<std::vector<float>>;
            };

            SliceParams params;
            params.layer_height = layer_height;

            // Benchmark slicing
            optimization::IntegratedOptimizationManager optimizer;
            if (!optimizer.initialize()) {
                result.success = false;
                result.additional_metrics = "Failed to initialize optimization manager";
                return result;
            }

            auto start_time = std::chrono::high_resolution_clock::now();

            auto slice_result = optimizer.slice_mesh_async(cube_mesh, params).get();

            auto end_time = std::chrono::high_resolution_clock::now();
            auto execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            // Calculate metrics
            size_t layers_generated = slice_result.size();
            double layers_per_second = layers_generated / (execution_time.count() / 1000.0);

            metrics_summary += quality + " (" + std::to_string(layer_height) + "mm): " +
                             std::to_string(execution_time.count()) + "ms, " +
                             std::to_string(layers_generated) + " layers, " +
                             std::to_string(layers_per_second).substr(0, 6) + " layers/s; ";
        }

        result.success = true;
        result.additional_metrics = metrics_summary;

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceBenchmarks::benchmark_memory_usage() {
    BenchmarkResult result;
    result.benchmark_name = "Memory Usage Benchmark";

    try {
        // Test memory usage patterns with different workloads
        std::vector<std::pair<std::string, size_t>> workloads = {
            {"Small Mesh", 1000},
            {"Medium Mesh", 10000},
            {"Large Mesh", 100000},
            {"Very Large Mesh", 500000}
        };

        std::string metrics_summary = "";

        for (const auto& workload : workloads) {
            const std::string& name = workload.first;
            size_t triangle_count = workload.second;

            // Measure baseline memory
            size_t baseline_memory = TestUtils::measure_memory_usage();

            // Create mesh data
            std::vector<float> mesh_data;
            mesh_data.reserve(triangle_count * 9);

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

            for (size_t i = 0; i < triangle_count * 9; ++i) {
                mesh_data.push_back(dis(gen));
            }

            // Process mesh and measure memory usage
            auto start_time = std::chrono::high_resolution_clock::now();

            optimization::IntegratedOptimizationManager optimizer;
            optimizer.initialize();

            auto optimized_mesh = optimizer.optimize_mesh_async(std::move(mesh_data)).get();

            size_t peak_memory = TestUtils::measure_memory_usage();
            auto end_time = std::chrono::high_resolution_clock::now();
            auto execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            size_t memory_used = peak_memory - baseline_memory;
            double memory_per_triangle = static_cast<double>(memory_used) / triangle_count;

            metrics_summary += name + ": " + std::to_string(memory_used) + "MB total, " +
                             std::to_string(memory_per_triangle).substr(0, 6) + "MB/triangle, " +
                             std::to_string(execution_time.count()) + "ms; ";
        }

        result.success = true;
        result.additional_metrics = metrics_summary;
        result.memory_used_mb = TestUtils::measure_memory_usage();

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceBenchmarks::benchmark_concurrent_operations() {
    BenchmarkResult result;
    result.benchmark_name = "Concurrent Operations Benchmark";

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 8;
        config.max_threads = 8;
        config.enable_work_stealing = true;

        threading::ThreadPool pool(config);
        pool.start();

        // Test concurrent mesh processing
        const int num_concurrent_tasks = 16;
        const size_t triangles_per_task = 10000;

        std::vector<std::future<std::pair<size_t, std::chrono::milliseconds>>> futures;
        auto start_time = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < num_concurrent_tasks; ++i) {
            auto future = pool.submit([triangles_per_task]() -> std::pair<size_t, std::chrono::milliseconds> {
                // Generate mesh data for this task
                std::vector<float> mesh_data;
                mesh_data.reserve(triangles_per_task * 9);

                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

                for (size_t j = 0; j < triangles_per_task * 9; ++j) {
                    mesh_data.push_back(dis(gen));
                }

                // Process mesh
                auto task_start = std::chrono::high_resolution_clock::now();

                optimization::IntegratedOptimizationManager optimizer;
                optimizer.initialize();

                auto optimized_mesh = optimizer.optimize_mesh_async(std::move(mesh_data)).get();

                auto task_end = std::chrono::high_resolution_clock::now();
                auto task_time = std::chrono::duration_cast<std::chrono::milliseconds>(task_end - task_start);

                return std::make_pair(triangles_per_task, task_time);
            });
            futures.push_back(std::move(future));
        }

        // Wait for all tasks to complete
        std::vector<size_t> task_triangles;
        std::vector<std::chrono::milliseconds> task_times;

        for (auto& future : futures) {
            auto result_pair = future.get();
            task_triangles.push_back(result_pair.first);
            task_times.push_back(result_pair.second);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Calculate metrics
        size_t total_triangles = 0;
        std::chrono::milliseconds total_task_time(0);

        for (size_t i = 0; i < task_triangles.size(); ++i) {
            total_triangles += task_triangles[i];
            total_task_time += task_times[i];
        }

        double speedup = static_cast<double>(total_task_time.count()) / total_time.count();
        double efficiency = speedup / num_concurrent_tasks;

        // Performance metrics
        result.execution_time = total_time;
        result.operations_per_second = static_cast<size_t>(total_triangles / (total_time.count() / 1000.0));
        result.memory_used_mb = TestUtils::measure_memory_usage();
        result.cpu_usage_percent = TestUtils::measure_cpu_usage();

        std::string metrics_summary = "Total triangles: " + std::to_string(total_triangles) +
                                    ", Total time: " + std::to_string(total_time.count()) + "ms" +
                                    ", Speedup: " + std::to_string(speedup).substr(0, 4) + "x" +
                                    ", Efficiency: " + std::to_string(efficiency).substr(0, 4);

        // Individual task performance
        auto min_time = *std::min_element(task_times.begin(), task_times.end());
        auto max_time = *std::max_element(task_times.begin(), task_times.end());
        auto avg_time = total_task_time / task_times.size();

        metrics_summary += " (Task times: min=" + std::to_string(min_time.count()) + "ms" +
                          ", max=" + std::to_string(max_time.count()) + "ms" +
                          ", avg=" + std::to_string(avg_time.count()) + "ms)";

        result.success = true;
        result.additional_metrics = metrics_summary;

        pool.stop();

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceBenchmarks::benchmark_gpu_acceleration() {
    BenchmarkResult result;
    result.benchmark_name = "GPU Acceleration Benchmark";

    try {
        gpu::GPUAccelerationManager gpu_manager;
        if (!gpu_manager.initialize()) {
            result.success = false;
            result.additional_metrics = "GPU not available";
            return result;
        }

        // Test GPU vs CPU performance for mesh operations
        std::vector<size_t> triangle_counts = {10000, 50000, 100000, 200000};
        std::string metrics_summary = "";

        for (size_t triangle_count : triangle_counts) {
            // Generate test mesh data
            std::vector<float> mesh_data;
            mesh_data.reserve(triangle_count * 9);

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

            for (size_t i = 0; i < triangle_count * 9; ++i) {
                mesh_data.push_back(dis(gen));
            }

            // Test CPU processing
            auto cpu_start = std::chrono::high_resolution_clock::now();

            // Simulate CPU mesh processing (simplified)
            std::vector<float> cpu_result = mesh_data;
            for (size_t i = 0; i < cpu_result.size(); ++i) {
                cpu_result[i] *= 1.001f; // Simple transformation
            }

            auto cpu_end = std::chrono::high_resolution_clock::now();
            auto cpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(cpu_end - cpu_start);

            // Test GPU processing
            auto gpu_start = std::chrono::high_resolution_clock::now();

            // Create GPU buffer and process
            auto buffer_id = gpu_manager.create_buffer(mesh_data.size() * sizeof(float));
            gpu_manager.upload_buffer(buffer_id, mesh_data.data(), mesh_data.size() * sizeof(float));

            // Execute GPU compute operation (simplified)
            gpu_manager.execute_compute_operation(buffer_id, buffer_id, buffer_id, mesh_data.size());

            std::vector<float> gpu_result(mesh_data.size());
            gpu_manager.download_buffer(buffer_id, gpu_result.data(), mesh_data.size() * sizeof(float));

            gpu_manager.destroy_buffer(buffer_id);

            auto gpu_end = std::chrono::high_resolution_clock::now();
            auto gpu_time = std::chrono::duration_cast<std::chrono::milliseconds>(gpu_end - gpu_start);

            // Calculate speedup
            double speedup = static_cast<double>(cpu_time.count()) / gpu_time.count();

            metrics_summary += std::to_string(triangle_count) + " triangles: " +
                             "CPU=" + std::to_string(cpu_time.count()) + "ms, " +
                             "GPU=" + std::to_string(gpu_time.count()) + "ms, " +
                             "Speedup=" + std::to_string(speedup).substr(0, 4) + "x; ";
        }

        result.success = true;
        result.additional_metrics = metrics_summary;
        result.gpu_usage_percent = TestUtils::measure_gpu_usage();

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceBenchmarks::benchmark_load_balancing() {
    BenchmarkResult result;
    result.benchmark_name = "Load Balancing Benchmark";

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 8;
        config.max_threads = 8;
        config.enable_work_stealing = true;

        threading::ThreadPool pool(config);
        threading::LoadBalancer balancer(pool);

        pool.start();

        // Create mixed workload to test load balancing
        const int num_tasks = 100;
        std::vector<std::future<std::pair<int, std::chrono::milliseconds>>> futures;

        auto start_time = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < num_tasks; ++i) {
            // Create tasks with varying workloads
            int workload = (i % 5) + 1; // Workload levels 1-5

            auto future = pool.submit([workload, i, &balancer]() -> std::pair<int, std::chrono::milliseconds> {
                // Allocate resources based on workload
                std::string task_type = "WORKLOAD_" + std::to_string(workload);
                balancer.allocate_resources(task_type, workload);

                auto task_start = std::chrono::high_resolution_clock::now();

                // Simulate work
                std::this_thread::sleep_for(std::chrono::milliseconds(workload * 10));

                auto task_end = std::chrono::high_resolution_clock::now();
                auto task_time = std::chrono::duration_cast<std::chrono::milliseconds>(task_end - task_start);

                // Release resources
                balancer.release_resources(task_type, workload);

                return std::make_pair(workload, task_time);
            });
            futures.push_back(std::move(future));
        }

        // Wait for completion and collect results
        std::vector<int> workloads;
        std::vector<std::chrono::milliseconds> execution_times;

        for (auto& future : futures) {
            auto result_pair = future.get();
            workloads.push_back(result_pair.first);
            execution_times.push_back(result_pair.second);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Analyze load balancing effectiveness
        std::unordered_map<int, std::vector<std::chrono::milliseconds>> workload_times;

        for (size_t i = 0; i < workloads.size(); ++i) {
            workload_times[workloads[i]].push_back(execution_times[i]);
        }

        std::string analysis_summary = "";
        for (const auto& pair : workload_times) {
            int workload = pair.first;
            const auto& times = pair.second;

            auto min_time = *std::min_element(times.begin(), times.end());
            auto max_time = *std::max_element(times.begin(), times.end());
            auto avg_time = std::accumulate(times.begin(), times.end(), std::chrono::milliseconds(0)) / times.size();

            double variance = 0.0;
            for (const auto& time : times) {
                double diff = (time - avg_time).count();
                variance += diff * diff;
            }
            variance /= times.size();
            double std_dev = std::sqrt(variance);

            analysis_summary += "Workload " + std::to_string(workload) + ": " +
                               "avg=" + std::to_string(avg_time.count()) + "ms" +
                               ", min=" + std::to_string(min_time.count()) + "ms" +
                               ", max=" + std::to_string(max_time.count()) + "ms" +
                               ", std_dev=" + std::to_string(std_dev).substr(0, 4) + "ms; ";
        }

        // Calculate overall efficiency
        double system_efficiency = balancer.get_system_efficiency();

        result.success = true;
        result.execution_time = total_time;
        result.operations_per_second = static_cast<size_t>(num_tasks / (total_time.count() / 1000.0));
        result.additional_metrics = analysis_summary + "System efficiency: " + std::to_string(system_efficiency).substr(0, 4);
        result.cpu_usage_percent = TestUtils::measure_cpu_usage();

        pool.stop();

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    return result;
}

} // namespace testing
} // namespace turbo_snail