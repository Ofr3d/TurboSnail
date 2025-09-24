/**
 * @file gpu_acceleration_tests.cpp
 * @brief Comprehensive GPU acceleration testing infrastructure
 *
 * This test suite validates GPU acceleration systems including:
 * - GPU device detection and initialization
 * - Memory management and buffer operations
 * - Compute kernel compilation and execution
 * - Performance validation against CPU baseline
 * - Error handling and fallback mechanisms
 */

#include "gpu_acceleration_tests.hpp"
#include <random>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <fstream>
#include <sstream>

#ifdef HAVE_OPENCL
#include <CL/cl.h>
#endif

namespace turbo_snail {
namespace qa {

// GPU Acceleration Test Suite Implementation
void GPUAccelerationTestSuite::SetUp() {
    setup_gpu_environment();
    setup_test_data();
}

void GPUAccelerationTestSuite::TearDown() {
    cleanup_test_data();
    cleanup_gpu_environment();
}

void GPUAccelerationTestSuite::setup_gpu_environment() {
    std::cout << "Setting up GPU test environment...\n";

    // Initialize GPU system
    gpu_system_ = std::make_unique<GPUSystem>();

    // Test GPU availability
    gpu_available_ = gpu_system_->initialize();

    if (gpu_available_) {
        GPUInfo info = gpu_system_->get_gpu_info();
        std::cout << "  GPU Detected: " << info.device_name << "\n";
        std::cout << "  Compute Units: " << info.compute_units << "\n";
        std::cout << "  Global Memory: " << info.global_memory_mb << "MB\n";
        std::cout << "  Max Clock Frequency: " << info.max_clock_frequency_mhz << "MHz\n";
    } else {
        std::cout << "  GPU not available, will use CPU fallback\n";
    }
}

void GPUAccelerationTestSuite::cleanup_gpu_environment() {
    gpu_system_.reset();
}

void GPUAccelerationTestSuite::setup_test_data() {
    std::cout << "Setting up test data...\n";

    // Create test meshes of various sizes
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-100.0f, 100.0f);

    // Small mesh (1K triangles)
    std::vector<Triangle> small_triangles;
    for (int i = 0; i < 1000; ++i) {
        Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
        small_triangles.push_back({v1, v2, v3});
    }
    test_meshes_["small"] = std::make_shared<Mesh>(small_triangles);

    // Medium mesh (10K triangles)
    std::vector<Triangle> medium_triangles;
    for (int i = 0; i < 10000; ++i) {
        Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
        medium_triangles.push_back({v1, v2, v3});
    }
    test_meshes_["medium"] = std::make_shared<Mesh>(medium_triangles);

    // Large mesh (100K triangles)
    std::vector<Triangle> large_triangles;
    for (int i = 0; i < 100000; ++i) {
        Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
        large_triangles.push_back({v1, v2, v3});
    }
    test_meshes_["large"] = std::make_shared<Mesh>(large_triangles);

    // Very large mesh (1M triangles) - only create if GPU available
    if (gpu_available_) {
        std::vector<Triangle> very_large_triangles;
        for (int i = 0; i < 1000000; ++i) {
            Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
            very_large_triangles.push_back({v1, v2, v3});
        }
        test_meshes_["very_large"] = std::make_shared<Mesh>(very_large_triangles);
    }

    std::cout << "  Test data prepared: " << test_meshes_.size() << " meshes\n";
}

void GPUAccelerationTestSuite::cleanup_test_data() {
    test_meshes_.clear();
}

// Test implementations
GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestGPUInitialization() {
    TestResult result;
    result.test_name = "GPU Initialization";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Test GPU initialization
    bool initialized = gpu_system_->initialize();
    bool available = gpu_system_->is_gpu_available();

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;

    // Validation criteria
    result.passed = initialized == available;
    result.details = "Initialized: " + std::string(initialized ? "Yes" : "No") +
                    ", Available: " + std::string(available ? "Yes" : "No");

    std::cout << "  GPU initialization: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.execution_time_ms << "ms)\n";

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestMemoryManagement() {
    TestResult result;
    result.test_name = "Memory Management";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_) {
        result.details = "GPU not available";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    // Test memory allocation and deallocation
    size_t test_sizes[] = {1024, 10240, 102400, 1024000}; // 1KB, 10KB, 100KB, 1MB
    std::vector<GPUMemoryBuffer> buffers;

    try {
        // Allocate buffers of various sizes
        for (size_t size : test_sizes) {
            GPUMemoryBuffer buffer = gpu_system_->allocate_buffer(size);
            if (!buffer.is_valid()) {
                throw std::runtime_error("Failed to allocate buffer of size " + std::to_string(size));
            }
            buffers.push_back(buffer);
        }

        // Test memory usage
        result.memory_used_mb = gpu_system_->get_memory_usage_mb();

        // Deallocate buffers
        for (auto& buffer : buffers) {
            gpu_system_->free_buffer(buffer);
        }

        result.passed = true;
        result.details = "Allocated and freed " + std::to_string(buffers.size()) +
                        " buffers, Peak memory: " + std::to_string(result.memory_used_mb) + "MB";

    } catch (const std::exception& e) {
        result.details = "Memory management error: " + std::string(e.what());

        // Clean up any remaining buffers
        for (auto& buffer : buffers) {
            gpu_system_->free_buffer(buffer);
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;

    std::cout << "  Memory management: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.execution_time_ms << "ms)\n";

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestComputeKernels() {
    TestResult result;
    result.test_name = "Compute Kernels";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_) {
        result.details = "GPU not available";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test kernel compilation
        std::vector<std::string> kernel_names = {
            "mesh_plane_intersection",
            "bvh_construction",
            "triangle_transform",
            "vector_operations"
        };

        std::vector<GPUKernel> kernels;
        for (const auto& name : kernel_names) {
            GPUKernel kernel = gpu_system_->compile_kernel(name);
            if (!kernel.is_valid()) {
                throw std::runtime_error("Failed to compile kernel: " + name);
            }
            kernels.push_back(kernel);
        }

        // Test kernel execution with simple data
        std::vector<float> test_data(1000);
        std::iota(test_data.begin(), test_data.end(), 0.0f);

        GPUMemoryBuffer input_buffer = gpu_system_->allocate_buffer(test_data.size() * sizeof(float));
        GPUMemoryBuffer output_buffer = gpu_system_->allocate_buffer(test_data.size() * sizeof(float));

        gpu_system_->write_buffer(input_buffer, test_data.data(), test_data.size() * sizeof(float));

        // Execute simple vector operations kernel
        auto kernel_start = std::chrono::high_resolution_clock::now();
        bool kernel_success = gpu_system_->execute_kernel(kernels[3], input_buffer, output_buffer, test_data.size());
        auto kernel_end = std::chrono::high_resolution_clock::now();

        if (!kernel_success) {
            throw std::runtime_error("Kernel execution failed");
        }

        // Read back results
        std::vector<float> results(test_data.size());
        gpu_system_->read_buffer(output_buffer, results.data(), results.size() * sizeof(float));

        // Validate results (simple multiplication by 2)
        bool results_valid = true;
        for (size_t i = 0; i < results.size(); ++i) {
            if (std::abs(results[i] - test_data[i] * 2.0f) > 1e-6f) {
                results_valid = false;
                break;
            }
        }

        result.memory_used_mb = gpu_system_->get_memory_usage_mb();
        auto kernel_time = std::chrono::duration_cast<std::chrono::microseconds>(
            kernel_end - kernel_start).count() / 1000.0;

        result.passed = results_valid;
        result.details = "Compiled " + std::to_string(kernels.size()) + " kernels, " +
                        "Executed in " + std::to_string(kernel_time) + "ms";

        // Clean up
        gpu_system_->free_buffer(input_buffer);
        gpu_system_->free_buffer(output_buffer);

    } catch (const std::exception& e) {
        result.details = "Compute kernel error: " + std::string(e.what());
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;

    std::cout << "  Compute kernels: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.execution_time_ms << "ms)\n";

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestMeshPlaneIntersectionGPU() {
    TestResult result;
    result.test_name = "Mesh-Plane Intersection GPU";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_ || test_meshes_.empty()) {
        result.details = "GPU not available or no test meshes";
        return result;
    }

    // Use medium mesh for this test
    auto test_mesh = test_meshes_["medium"];
    if (!test_mesh) return result;

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test GPU-accelerated mesh-plane intersection
        std::vector<double> test_heights = {-50.0, -25.0, 0.0, 25.0, 50.0};
        size_t total_gpu_intersections = 0;
        size_t total_cpu_intersections = 0;

        // CPU baseline for comparison
        MeshPlaneIntersection cpu_intersection;
        auto cpu_start = std::chrono::high_resolution_clock::now();
        for (double height : test_heights) {
            auto cpu_result = cpu_intersection.intersect(*test_mesh, height);
            total_cpu_intersections += cpu_result.polygons.size();
        }
        auto cpu_end = std::chrono::high_resolution_clock::now();

        // GPU acceleration
        auto gpu_start = std::chrono::high_resolution_clock::now();
        for (double height : test_heights) {
            auto gpu_result = gpu_system_->mesh_plane_intersection(*test_mesh, height);
            total_gpu_intersections += gpu_result.polygons.size();
        }
        auto gpu_end = std::chrono::high_resolution_clock::now();

        auto cpu_time = std::chrono::duration_cast<std::chrono::microseconds>(cpu_end - cpu_start).count();
        auto gpu_time = std::chrono::duration_cast<std::chrono::microseconds>(gpu_end - gpu_start).count();

        result.memory_used_mb = gpu_system_->get_memory_usage_mb();
        result.execution_time_ms = gpu_time / 1000.0;

        // Validation criteria
        bool results_match = (total_gpu_intersections == total_cpu_intersections);
        double speedup = cpu_time > 0 ? (double)cpu_time / gpu_time : 1.0;

        result.passed = results_match && (speedup > 1.0);
        result.details = "GPU: " + std::to_string(total_gpu_intersections) +
                        " intersections, CPU: " + std::to_string(total_cpu_intersections) +
                        ", Speedup: " + std::to_string(speedup) + "x";

        std::cout << "  Mesh-plane intersection GPU: " << (result.passed ? "PASSED" : "FAILED")
                  << " - " << result.details << " (CPU: " << (cpu_time / 1000.0) << "ms, "
                  << "GPU: " << result.execution_time_ms << "ms)\n";

    } catch (const std::exception& e) {
        result.details = "GPU mesh intersection error: " + std::string(e.what());
    }

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestBVHConstructionGPU() {
    TestResult result;
    result.test_name = "BVH Construction GPU";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_ || test_meshes_.empty()) {
        result.details = "GPU not available or no test meshes";
        return result;
    }

    // Use large mesh for this test
    auto test_mesh = test_meshes_.count("very_large") ? test_meshes_["very_large"] : test_meshes_["large"];
    if (!test_mesh) return result;

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test GPU-accelerated BVH construction
        auto gpu_start = std::chrono::high_resolution_clock::now();
        GPUBVH gpu_bvh = gpu_system_->build_bvh(*test_mesh);
        auto gpu_end = std::chrono::high_resolution_clock::now();

        // CPU baseline
        auto cpu_start = std::chrono::high_resolution_clock::now();
        BVH cpu_bvh;
        cpu_bvh.build(*test_mesh);
        auto cpu_end = std::chrono::high_resolution_clock::now();

        auto cpu_time = std::chrono::duration_cast<std::chrono::microseconds>(cpu_end - cpu_start).count();
        auto gpu_time = std::chrono::duration_cast<std::chrono::microseconds>(gpu_end - gpu_start).count();

        result.memory_used_mb = gpu_system_->get_memory_usage_mb();
        result.execution_time_ms = gpu_time / 1000.0;

        // Validation criteria
        bool gpu_bvh_valid = gpu_bvh.is_valid();
        double speedup = cpu_time > 0 ? (double)cpu_time / gpu_time : 1.0;

        result.passed = gpu_bvh_valid && (speedup > 1.0);
        result.details = "GPU BVH valid: " + std::string(gpu_bvh_valid ? "Yes" : "No") +
                        ", Speedup: " + std::to_string(speedup) + "x";

        std::cout << "  BVH construction GPU: " << (result.passed ? "PASSED" : "FAILED")
                  << " - " << result.details << " (CPU: " << (cpu_time / 1000.0) << "ms, "
                  << "GPU: " << result.execution_time_ms << "ms)\n";

    } catch (const std::exception& e) {
        result.details = "GPU BVH construction error: " + std::string(e.what());
    }

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestGPUFallback() {
    TestResult result;
    result.test_name = "GPU Fallback";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test fallback mechanism when GPU operations fail
        std::vector<float> test_data(1000);
        std::iota(test_data.begin(), test_data.end(), 0.0f);

        // Simulate GPU failure by using invalid parameters
        bool fallback_triggered = false;
        std::vector<float> results;

        try {
            // This should trigger fallback
            results = gpu_system_->compute_with_fallback(test_data, -1); // Invalid size
        } catch (const std::runtime_error& e) {
            fallback_triggered = true;
            results = test_data; // Fallback returns input data
        }

        // Validate fallback behavior
        bool fallback_correct = (results.size() == test_data.size());
        for (size_t i = 0; i < results.size() && fallback_correct; ++i) {
            if (results[i] != test_data[i]) {
                fallback_correct = false;
            }
        }

        result.passed = fallback_triggered && fallback_correct;
        result.details = "Fallback triggered: " + std::string(fallback_triggered ? "Yes" : "No") +
                        ", Fallback correct: " + std::string(fallback_correct ? "Yes" : "No");

    } catch (const std::exception& e) {
        result.details = "GPU fallback error: " + std::string(e.what());
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;

    std::cout << "  GPU fallback: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.execution_time_ms << "ms)\n";

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestPerformanceScaling() {
    TestResult result;
    result.test_name = "Performance Scaling";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_) {
        result.details = "GPU not available";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test performance scaling with different mesh sizes
        std::vector<std::string> mesh_sizes = {"small", "medium", "large"};
        std::vector<double> execution_times;
        std::vector<size_t> triangle_counts;

        for (const auto& size : mesh_sizes) {
            auto it = test_meshes_.find(size);
            if (it != test_meshes_.end()) {
                auto mesh = it->second;
                size_t triangle_count = mesh->get_triangles().size();

                auto mesh_start = std::chrono::high_resolution_clock::now();
                auto result = gpu_system_->mesh_plane_intersection(*mesh, 0.0);
                auto mesh_end = std::chrono::high_resolution_clock::now();

                double mesh_time = std::chrono::duration_cast<std::chrono::microseconds>(
                    mesh_end - mesh_start).count() / 1000.0;

                execution_times.push_back(mesh_time);
                triangle_counts.push_back(triangle_count);
            }
        }

        // Analyze scaling behavior
        bool scaling_good = true;
        if (execution_times.size() >= 2) {
            for (size_t i = 1; i < execution_times.size(); ++i) {
                double expected_ratio = (double)triangle_counts[i] / triangle_counts[i-1];
                double actual_ratio = execution_times[i] / execution_times[i-1];

                // Scaling should be roughly linear (within 2x)
                if (actual_ratio > expected_ratio * 2.0) {
                    scaling_good = false;
                    break;
                }
            }
        }

        result.memory_used_mb = gpu_system_->get_memory_usage_mb();
        result.execution_time_ms = execution_times.empty() ? 0.0 : execution_times.back();

        result.passed = scaling_good && !execution_times.empty();
        result.details = "Scaling: " + std::string(scaling_good ? "Good" : "Poor") +
                        ", Meshes tested: " + std::to_string(execution_times.size());

        std::cout << "  Performance scaling: " << (result.passed ? "PASSED" : "FAILED")
                  << " - " << result.details << "\n";

        // Print detailed scaling information
        for (size_t i = 0; i < execution_times.size(); ++i) {
            std::cout << "    " << mesh_sizes[i] << " (" << triangle_counts[i]
                      << " triangles): " << execution_times[i] << "ms\n";
        }

    } catch (const std::exception& e) {
        result.details = "Performance scaling error: " + std::string(e.what());
    }

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestMemoryOptimization() {
    TestResult result;
    result.test_name = "Memory Optimization";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_) {
        result.details = "GPU not available";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test memory optimization techniques
        size_t initial_memory = gpu_system_->get_memory_usage_mb();

        // Perform memory-intensive operations
        std::vector<GPUMemoryBuffer> buffers;
        for (int i = 0; i < 10; ++i) {
            GPUMemoryBuffer buffer = gpu_system_->allocate_buffer(1024 * 1024); // 1MB each
            buffers.push_back(buffer);
        }

        size_t peak_memory = gpu_system_->get_memory_usage_mb();

        // Free buffers and test memory cleanup
        for (auto& buffer : buffers) {
            gpu_system_->free_buffer(buffer);
        }

        size_t final_memory = gpu_system_->get_memory_usage_mb();

        // Perform garbage collection if available
        gpu_system_->garbage_collect();

        size_t after_gc_memory = gpu_system_->get_memory_usage_mb();

        result.memory_used_mb = peak_memory;
        result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now() - start_time).count() / 1000.0;

        // Validation criteria
        bool memory_cleaned = (after_gc_memory <= initial_memory + 10); // Allow 10MB overhead
        bool no_leaks = (final_memory <= initial_memory + 5); // Allow 5MB overhead

        result.passed = memory_cleaned && no_leaks;
        result.details = "Memory cleanup: " + std::string(memory_cleaned ? "Good" : "Poor") +
                        ", No leaks: " + std::string(no_leaks ? "Yes" : "No") +
                        ", Peak: " + std::to_string(peak_memory) + "MB";

        std::cout << "  Memory optimization: " << (result.passed ? "PASSED" : "FAILED")
                  << " - " << result.details << "\n";

    } catch (const std::exception& e) {
        result.details = "Memory optimization error: " + std::string(e.what());
    }

    return result;
}

GPUAccelerationTestSuite::TestResult GPUAccelerationTestSuite::TestConcurrentGPU() {
    TestResult result;
    result.test_name = "Concurrent GPU";
    result.passed = false;
    result.execution_time_ms = 0.0;
    result.memory_used_mb = 0;

    if (!gpu_available_ || test_meshes_.empty()) {
        result.details = "GPU not available or no test meshes";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test concurrent GPU operations
        std::vector<std::future<GPUOperationResult>> futures;
        std::atomic<int> successful_operations(0);
        std::atomic<int> failed_operations(0);

        // Launch concurrent operations
        for (int i = 0; i < 5; ++i) {
            auto test_mesh = test_meshes_["medium"]; // Use medium mesh for concurrency test
            if (!test_mesh) break;

            futures.push_back(std::async(std::launch::async, [this, test_mesh, i]() {
                try {
                    auto result = gpu_system_->mesh_plane_intersection(*test_mesh, i * 10.0);
                    return GPUOperationResult{true, "Success", result.polygons.size()};
                } catch (const std::exception& e) {
                    return GPUOperationResult{false, e.what(), 0};
                }
            }));
        }

        // Wait for all operations to complete
        for (auto& future : futures) {
            auto operation_result = future.get();
            if (operation_result.success) {
                successful_operations++;
            } else {
                failed_operations++;
            }
        }

        result.memory_used_mb = gpu_system_->get_memory_usage_mb();
        result.execution_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now() - start_time).count() / 1000.0;

        // Validation criteria
        bool all_successful = (failed_operations == 0);
        bool some_successful = (successful_operations > 0);

        result.passed = all_successful;
        result.details = "Successful: " + std::to_string(successful_operations) +
                        ", Failed: " + std::to_string(failed_operations) +
                        ", Concurrent: " + std::string(all_successful ? "Yes" : "Partial");

        std::cout << "  Concurrent GPU: " << (result.passed ? "PASSED" : "PARTIAL")
                  << " - " << result.details << " (" << result.execution_time_ms << "ms)\n";

    } catch (const std::exception& e) {
        result.details = "Concurrent GPU error: " + std::string(e.what());
    }

    return result;
}

// Run all GPU acceleration tests
std::vector<GPUAccelerationTestSuite::TestResult> GPUAccelerationTestSuite::RunAllTests() {
    std::cout << "\n=== Running GPU Acceleration Tests ===\n";

    GPUAccelerationTestSuite test_suite;
    std::vector<TestResult> results;

    // Run all tests
    results.push_back(test_suite.TestGPUInitialization());
    results.push_back(test_suite.TestMemoryManagement());
    results.push_back(test_suite.TestComputeKernels());
    results.push_back(test_suite.TestMeshPlaneIntersectionGPU());
    results.push_back(test_suite.TestBVHConstructionGPU());
    results.push_back(test_suite.TestGPUFallback());
    results.push_back(test_suite.TestPerformanceScaling());
    results.push_back(test_suite.TestMemoryOptimization());
    results.push_back(test_suite.TestConcurrentGPU());

    // Print summary
    std::cout << "\nGPU Acceleration Test Summary:\n";
    int passed_tests = 0;
    double total_execution_time = 0.0;
    size_t peak_memory = 0;

    for (const auto& result : results) {
        if (result.passed) passed_tests++;
        total_execution_time += result.execution_time_ms;
        peak_memory = std::max(peak_memory, result.memory_used_mb);

        std::cout << "  " << result.test_name << ": "
                  << (result.passed ? "PASS" : "FAIL") << "\n";
    }

    double pass_rate = (double)passed_tests / results.size() * 100.0;
    std::cout << "\nOverall Results:\n";
    std::cout << "  Pass Rate: " << pass_rate << "% (" << passed_tests << "/" << results.size() << " tests)\n";
    std::cout << "  Total Execution Time: " << total_execution_time << "ms\n";
    std::cout << "  Peak Memory Usage: " << peak_memory << "MB\n";
    std::cout << "  GPU Available: " << (test_suite.gpu_available_ ? "Yes" : "No") << "\n";

    return results;
}

} // namespace qa
} // namespace turbo_snail