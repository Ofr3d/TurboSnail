/**
 * @file memory_leak_tests.cpp
 * @brief Implementation of memory leak detection and optimization tests
 */

#include "testing_framework.hpp"
#include "../optimization/integrated_optimization_manager.hpp"
#include "../threading/parallel_processing.hpp"
#include "../gpu/gpu_acceleration.hpp"
#include <iostream>
#include <fstream>
#include <random>
#include <chrono>
#include <memory>
#include <list>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#include <sys/resource.h>
#endif

namespace turbo_snail {
namespace testing {

// Memory leak detection utilities
namespace {
    size_t get_process_memory_usage() {
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize / (1024 * 1024); // Convert to MB
        }
#else
        struct rusage usage;
        if (getrusage(RUSAGE_SELF, &usage) == 0) {
            return usage.ru_maxrss / 1024; // Convert to MB (Linux returns in KB)
        }
#endif
        return 0;
    }

    void force_garbage_collection() {
        // Simulate garbage collection by allocating and freeing large blocks
        for (int i = 0; i < 3; ++i) {
            std::vector<char> temp(10 * 1024 * 1024); // 10MB
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

// Memory Tests Implementation
TestExecutionResult MemoryTests::test_memory_allocation() {
    TestExecutionResult result;

    try {
        // Test various memory allocation patterns
        size_t baseline_memory = get_process_memory_usage();
        std::cout << "Baseline memory: " << baseline_memory << "MB" << std::endl;

        // Test small allocations
        {
            std::vector<std::unique_ptr<char[]>> small_allocations;
            for (int i = 0; i < 1000; ++i) {
                small_allocations.push_back(std::make_unique<char[]>(1024)); // 1KB each
            }

            size_t after_small_alloc = get_process_memory_usage();
            std::cout << "After small allocations: " << after_small_alloc << "MB" << std::endl;

            // Deallocate
            small_allocations.clear();
            force_garbage_collection();

            size_t after_small_free = get_process_memory_usage();
            std::cout << "After small deallocation: " << after_small_free << "MB" << std::endl;

            // Should have freed most memory
            if (after_small_free > baseline_memory + 10) { // Allow 10MB overhead
                result.result = TestResult::FAILED;
                result.message = "Small allocations not properly freed";
                result.errors.push_back("Memory increased by " + std::to_string(after_small_free - baseline_memory) + "MB");
                return result;
            }
        }

        // Test medium allocations
        {
            std::vector<std::unique_ptr<char[]>> medium_allocations;
            for (int i = 0; i < 100; ++i) {
                medium_allocations.push_back(std::make_unique<char[]>(1024 * 1024)); // 1MB each
            }

            size_t after_medium_alloc = get_process_memory_usage();
            std::cout << "After medium allocations: " << after_medium_alloc << "MB" << std::endl;

            medium_allocations.clear();
            force_garbage_collection();

            size_t after_medium_free = get_process_memory_usage();
            std::cout << "After medium deallocation: " << after_medium_free << "MB" << std::endl;

            if (after_medium_free > baseline_memory + 20) { // Allow 20MB overhead
                result.result = TestResult::FAILED;
                result.message = "Medium allocations not properly freed";
                result.errors.push_back("Memory increased by " + std::to_string(after_medium_free - baseline_memory) + "MB");
                return result;
            }
        }

        // Test large allocations
        {
            std::vector<std::unique_ptr<char[]>> large_allocations;
            for (int i = 0; i < 10; ++i) {
                large_allocations.push_back(std::make_unique<char[]>(10 * 1024 * 1024)); // 10MB each
            }

            size_t after_large_alloc = get_process_memory_usage();
            std::cout << "After large allocations: " << after_large_alloc << "MB" << std::endl;

            large_allocations.clear();
            force_garbage_collection();

            size_t after_large_free = get_process_memory_usage();
            std::cout << "After large deallocation: " << after_large_free << "MB" << std::endl;

            if (after_large_free > baseline_memory + 50) { // Allow 50MB overhead
                result.result = TestResult::FAILED;
                result.message = "Large allocations not properly freed";
                result.errors.push_back("Memory increased by " + std::to_string(after_large_free - baseline_memory) + "MB");
                return result;
            }
        }

        result.result = TestResult::PASSED;
        result.message = "Memory allocation test completed successfully";
        result.memory_used_mb = get_process_memory_usage() - baseline_memory;

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory allocation test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult MemoryTests::test_memory_deallocation() {
    TestExecutionResult result;

    try {
        size_t baseline_memory = get_process_memory_usage();

        // Test deallocation order (allocate then deallocate in various orders)
        const int num_allocations = 100;
        const size_t allocation_size = 1024 * 1024; // 1MB

        std::vector<void*> allocations;
        allocations.reserve(num_allocations);

        // Allocate all blocks
        for (int i = 0; i < num_allocations; ++i) {
            void* ptr = malloc(allocation_size);
            if (!ptr) {
                result.result = TestResult::FAILED;
                result.message = "Memory allocation failed during deallocation test";
                result.errors.push_back("Failed to allocate block " + std::to_string(i));
                return result;
            }
            memset(ptr, 0xAA, allocation_size); // Touch memory to ensure allocation
            allocations.push_back(ptr);
        }

        size_t after_allocation = get_process_memory_usage();

        // Deallocate in forward order
        for (int i = 0; i < num_allocations / 2; ++i) {
            free(allocations[i]);
        }

        force_garbage_collection();
        size_t after_forward_dealloc = get_process_memory_usage();

        // Deallocate remaining in reverse order
        for (int i = num_allocations - 1; i >= num_allocations / 2; --i) {
            free(allocations[i]);
        }

        force_garbage_collection();
        size_t after_complete_dealloc = get_process_memory_usage();

        // Validate memory was freed
        size_t memory_increase = after_complete_dealloc - baseline_memory;
        if (memory_increase > 20) { // Allow 20MB overhead
            result.result = TestResult::FAILED;
            result.message = "Memory not properly deallocated";
            result.errors.push_back("Memory increased by " + std::to_string(memory_increase) + "MB after complete deallocation");
            return result;
        }

        // Test mixed allocation/deallocation pattern
        std::list<void*> mixed_allocations;
        const int mixed_iterations = 50;

        for (int i = 0; i < mixed_iterations; ++i) {
            // Allocate 3 blocks
            for (int j = 0; j < 3; ++j) {
                void* ptr = malloc(allocation_size);
                if (ptr) {
                    memset(ptr, 0xBB, allocation_size);
                    mixed_allocations.push_back(ptr);
                }
            }

            // Deallocate 1-2 blocks
            int dealloc_count = 1 + (i % 2);
            for (int j = 0; j < dealloc_count && !mixed_allocations.empty(); ++j) {
                free(mixed_allocations.front());
                mixed_allocations.pop_front();
            }
        }

        // Clean up remaining allocations
        for (void* ptr : mixed_allocations) {
            free(ptr);
        }

        force_garbage_collection();
        size_t after_mixed_pattern = get_process_memory_usage();

        if (after_mixed_pattern > baseline_memory + 30) { // Allow 30MB overhead
            result.result = TestResult::FAILED;
            result.message = "Mixed allocation/deallocation pattern has memory leaks";
            result.errors.push_back("Memory increased by " + std::to_string(after_mixed_pattern - baseline_memory) + "MB");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Memory deallocation test completed successfully";
        result.message += " - Final memory increase: " + std::to_string(after_mixed_pattern - baseline_memory) + "MB";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory deallocation test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult MemoryTests::test_memory_pooling() {
    TestExecutionResult result;

    try {
        // Test memory pooling efficiency with threading
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;
        config.memory_per_thread_mb = 64;

        threading::ThreadPool pool(config);
        pool.start();

        size_t baseline_memory = get_process_memory_usage();

        // Test concurrent memory pooling operations
        const int num_threads = 4;
        const int allocations_per_thread = 1000;
        const size_t pool_block_size = 1024; // 1KB blocks

        std::atomic<int> total_pool_allocations{0};
        std::atomic<int> total_pool_deallocations{0};

        std::vector<std::future<std::pair<int, int>>> thread_futures;

        for (int t = 0; t < num_threads; ++t) {
            auto future = pool.submit([allocations_per_thread, pool_block_size,
                                       &total_pool_allocations, &total_pool_deallocations]() -> std::pair<int, int> {
                int local_allocations = 0;
                int local_deallocations = 0;

                // Simulate memory pool operations
                std::vector<void*> pool_blocks;

                for (int i = 0; i < allocations_per_thread; ++i) {
                    // Allocate from pool
                    void* block = malloc(pool_block_size);
                    if (block) {
                        memset(block, 0xCC, pool_block_size);
                        pool_blocks.push_back(block);
                        local_allocations++;
                        total_pool_allocations.fetch_add(1);
                    }

                    // Occasionally deallocate some blocks
                    if (i > 0 && i % 100 == 0 && !pool_blocks.empty()) {
                        free(pool_blocks.back());
                        pool_blocks.pop_back();
                        local_deallocations++;
                        total_pool_deallocations.fetch_add(1);
                    }
                }

                // Deallocate remaining blocks
                for (void* block : pool_blocks) {
                    free(block);
                    local_deallocations++;
                    total_pool_deallocations.fetch_add(1);
                }

                return std::make_pair(local_allocations, local_deallocations);
            });
            thread_futures.push_back(std::move(future));
        }

        // Wait for all threads to complete
        std::vector<std::pair<int, int>> thread_results;
        for (auto& future : thread_futures) {
            thread_results.push_back(future.get());
        }

        force_garbage_collection();
        size_t after_pooling = get_process_memory_usage();

        // Validate pooling efficiency
        if (total_pool_allocations.load() != total_pool_deallocations.load()) {
            result.result = TestResult::FAILED;
            result.message = "Memory pooling allocation/deallocation mismatch";
            result.errors.push_back("Allocations: " + std::to_string(total_pool_allocations.load()) +
                                  ", Deallocations: " + std::to_string(total_pool_deallocations.load()));
            return result;
        }

        // Check memory overhead
        size_t memory_increase = after_pooling - baseline_memory;
        double bytes_per_operation = static_cast<double>(memory_increase * 1024 * 1024) / total_pool_allocations.load();

        if (bytes_per_operation > pool_block_size * 2.0) { // Should be efficient
            result.result = TestResult::FAILED;
            result.message = "Memory pooling not efficient";
            result.errors.push_back("Overhead: " + std::to_string(bytes_per_operation) + " bytes per operation");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Memory pooling test completed successfully";
        result.message += " - Operations: " + std::to_string(total_pool_allocations.load()) +
                         ", Overhead: " + std::to_string(bytes_per_operation).substr(0, 6) + " bytes/op";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory pooling test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult MemoryTests::test_memory_leaks() {
    TestExecutionResult result;

    try {
        // Test for memory leaks in various scenarios
        size_t baseline_memory = get_process_memory_usage();

        // Test 1: GPU manager memory leaks
        {
            for (int i = 0; i < 10; ++i) {
                gpu::GPUAccelerationManager gpu_manager;
                gpu_manager.initialize();

                // Create and destroy many GPU buffers
                std::vector<gpu::GPUAccelerationManager::BufferID> buffer_ids;
                for (int j = 0; j < 100; ++j) {
                    std::vector<float> data(1024);
                    auto buffer_id = gpu_manager.create_buffer(data.size() * sizeof(float));
                    if (buffer_id != gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
                        gpu_manager.upload_buffer(buffer_id, data.data(), data.size() * sizeof(float));
                        buffer_ids.push_back(buffer_id);
                    }
                }

                // Destroy all buffers
                for (auto buffer_id : buffer_ids) {
                    gpu_manager.destroy_buffer(buffer_id);
                }

                gpu_manager.shutdown();
            }
        }

        force_garbage_collection();
        size_t after_gpu_test = get_process_memory_usage();

        // Test 2: Optimization manager memory leaks
        {
            for (int i = 0; i < 10; ++i) {
                optimization::IntegratedOptimizationManager optimizer;
                optimizer.initialize();

                // Process many meshes
                for (int j = 0; j < 50; ++j) {
                    std::vector<float> mesh_data(10000);
                    auto optimized_mesh = optimizer.optimize_mesh_async(std::move(mesh_data)).get();
                }
            }
        }

        force_garbage_collection();
        size_t after_optimization_test = get_process_memory_usage();

        // Test 3: Thread pool memory leaks
        {
            for (int i = 0; i < 10; ++i) {
                threading::ThreadPoolConfig config;
                config.min_threads = 2;
                config.max_threads = 2;

                threading::ThreadPool pool(config);
                pool.start();

                // Submit many tasks
                std::vector<std::future<int>> futures;
                for (int j = 0; j < 100; ++j) {
                    auto future = pool.submit([j]() -> int {
                        return j * j;
                    });
                    futures.push_back(std::move(future));
                }

                // Wait for completion
                for (auto& future : futures) {
                    future.get();
                }

                pool.stop();
            }
        }

        force_garbage_collection();
        size_t after_threading_test = get_process_memory_usage();

        // Test 4: Raw allocation/deallocation patterns that might leak
        {
            std::vector<void*> raw_allocations;
            for (int i = 0; i < 1000; ++i) {
                // Various allocation sizes
                size_t size = 1024 + (i % 8192);
                void* ptr = malloc(size);
                if (ptr) {
                    memset(ptr, 0xDD, size);
                    raw_allocations.push_back(ptr);
                }
            }

            // Deallocate in random order
            std::random_device rd;
            std::mt19937 gen(rd());
            std::shuffle(raw_allocations.begin(), raw_allocations.end(), gen);

            for (void* ptr : raw_allocations) {
                free(ptr);
            }
        }

        force_garbage_collection();
        size_t final_memory = get_process_memory_usage();

        // Analyze memory usage patterns
        size_t total_memory_increase = final_memory - baseline_memory;
        double memory_increase_per_iteration = static_cast<double>(total_memory_increase) / 30.0; // 30 iterations total

        if (total_memory_increase > 100) { // More than 100MB increase indicates potential leaks
            result.result = TestResult::FAILED;
            result.message = "Memory leaks detected";
            result.errors.push_back("Total memory increase: " + std::to_string(total_memory_increase) + "MB");
            result.errors.push_back("Average increase per iteration: " + std::to_string(memory_increase_per_iteration).substr(0, 6) + "MB");

            // Detailed breakdown
            result.errors.push_back("After GPU test: " + std::to_string(after_gpu_test - baseline_memory) + "MB");
            result.errors.push_back("After optimization test: " + std::to_string(after_optimization_test - after_gpu_test) + "MB");
            result.errors.push_back("After threading test: " + std::to_string(after_threading_test - after_optimization_test) + "MB");
            result.errors.push_back("Final cleanup: " + std::to_string(final_memory - after_threading_test) + "MB");
            return result;
        }

        // Test memory stability under repeated operations
        std::vector<size_t> memory_measurements;
        for (int i = 0; i < 10; ++i) {
            // Perform memory-intensive operations
            std::vector<std::vector<float>> test_data;
            for (int j = 0; j < 100; ++j) {
                test_data.push_back(std::vector<float>(10000));
            }

            memory_measurements.push_back(get_process_memory_usage());
        }

        // Check if memory usage is stable
        size_t min_memory = *std::min_element(memory_measurements.begin(), memory_measurements.end());
        size_t max_memory = *std::max_element(memory_measurements.begin(), memory_measurements.end());
        size_t memory_variance = max_memory - min_memory;

        if (memory_variance > 20) { // More than 20MB variance might indicate instability
            result.result = TestResult::FAILED;
            result.message = "Memory usage not stable under repeated operations";
            result.errors.push_back("Memory variance: " + std::to_string(memory_variance) + "MB");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Memory leak test completed successfully";
        result.message += " - Total memory increase: " + std::to_string(total_memory_increase) + "MB";
        result.message += ", Memory variance: " + std::to_string(memory_variance) + "MB";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory leak test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult MemoryTests::test_memory_fragmentation() {
    TestExecutionResult result;

    try {
        size_t baseline_memory = get_process_memory_usage();

        // Test memory fragmentation patterns
        std::vector<std::unique_ptr<char[]>> fragment_blocks;

        // Create fragmentation by allocating blocks of varying sizes
        const int num_blocks = 100;
        std::vector<size_t> block_sizes;

        for (int i = 0; i < num_blocks; ++i) {
            // Vary block sizes to cause fragmentation
            size_t size = (1 + (i % 5)) * 1024 * 1024; // 1MB, 2MB, 3MB, 4MB, 5MB
            block_sizes.push_back(size);

            auto block = std::make_unique<char[]>(size);
            memset(block.get(), 0xEE, size);
            fragment_blocks.push_back(std::move(block));
        }

        size_t after_allocation = get_process_memory_usage();

        // Deallocate blocks in a pattern that maximizes fragmentation
        // Free every other block to create holes
        for (int i = 0; i < num_blocks; i += 2) {
            fragment_blocks[i].reset();
        }

        force_garbage_collection();
        size_t after_fragmentation = get_process_memory_usage();

        // Try to allocate a large contiguous block
        const size_t large_block_size = 50 * 1024 * 1024; // 50MB
        bool large_allocation_success = false;

        try {
            auto large_block = std::make_unique<char[]>(large_block_size);
            memset(large_block.get(), 0xFF, large_block_size);
            large_block.reset(); // Immediately free it
            large_allocation_success = true;
        } catch (const std::bad_alloc&) {
            large_allocation_success = false;
        }

        // Deallocate remaining blocks
        for (int i = 1; i < num_blocks; i += 2) {
            fragment_blocks[i].reset();
        }

        force_garbage_collection();
        size_t after_cleanup = get_process_memory_usage();

        // Try large allocation again after cleanup
        bool cleanup_allocation_success = false;
        try {
            auto large_block = std::make_unique<char[]>(large_block_size);
            memset(large_block.get(), 0xFF, large_block_size);
            large_block.reset();
            cleanup_allocation_success = true;
        } catch (const std::bad_alloc&) {
            cleanup_allocation_success = false;
        }

        // Validate fragmentation handling
        if (!large_allocation_success && cleanup_allocation_success) {
            // This is good - fragmentation was handled properly
            result.message += " (Fragmentation resolved after cleanup)";
        } else if (!large_allocation_success && !cleanup_allocation_success) {
            result.result = TestResult::FAILED;
            result.message = "Memory fragmentation severely impacts allocation";
            result.errors.push_back("Could not allocate large block even after cleanup");
            return result;
        }

        // Test repeated allocation/deallocation cycles
        std::vector<size_t> cycle_memory_usage;
        for (int cycle = 0; cycle < 10; ++cycle) {
            std::vector<std::unique_ptr<char[]>> cycle_blocks;

            // Allocate many small blocks
            for (int i = 0; i < 200; ++i) {
                size_t size = 1024 + (rand() % 16384); // 1KB to 17KB
                cycle_blocks.push_back(std::make_unique<char[]>(size));
            }

            // Randomly deallocate some
            for (int i = 0; i < 100; ++i) {
                if (!cycle_blocks.empty() && rand() % 2 == 0) {
                    int index = rand() % cycle_blocks.size();
                    cycle_blocks[index].reset();
                }
            }

            cycle_memory_usage.push_back(get_process_memory_usage());
        }

        // Analyze memory usage stability across cycles
        size_t min_cycle_memory = *std::min_element(cycle_memory_usage.begin(), cycle_memory_usage.end());
        size_t max_cycle_memory = *std::max_element(cycle_memory_usage.begin(), cycle_memory_usage.end());
        size_t cycle_variance = max_cycle_memory - min_cycle_memory;

        if (cycle_variance > 30) { // More than 30MB variance might indicate fragmentation issues
            result.result = TestResult::FAILED;
            result.message = "Memory usage varies too much across allocation cycles";
            result.errors.push_back("Cycle variance: " + std::to_string(cycle_variance) + "MB");
            return result;
        }

        // Test with optimization manager (real-world scenario)
        optimization::IntegratedOptimizationManager optimizer;
        optimizer.initialize();

        // Process many meshes of varying sizes to test fragmentation
        std::vector<std::future<std::vector<float>>> mesh_futures;
        for (int i = 0; i < 20; ++i) {
            size_t mesh_size = 10000 + (rand() % 90000); // 10K to 100K vertices
            std::vector<float> mesh_data(mesh_size);

            auto future = optimizer.optimize_mesh_async(std::move(mesh_data));
            mesh_futures.push_back(std::move(future));
        }

        // Wait for completion
        for (auto& future : mesh_futures) {
            future.get();
        }

        size_t final_memory = get_process_memory_usage();
        size_t total_memory_increase = final_memory - baseline_memory;

        if (total_memory_increase > 100) { // More than 100MB increase might indicate issues
            result.result = TestResult::FAILED;
            result.message = "Memory usage too high after optimization manager test";
            result.errors.push_back("Memory increase: " + std::to_string(total_memory_increase) + "MB");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Memory fragmentation test completed successfully";
        result.message += " - Total memory increase: " + std::to_string(total_memory_increase) + "MB";
        result.message += ", Cycle variance: " + std::to_string(cycle_variance) + "MB";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory fragmentation test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

} // namespace testing
} // namespace turbo_snail