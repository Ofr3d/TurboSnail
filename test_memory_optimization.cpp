/**
 * @file test_memory_optimization.cpp
 * @brief Test program for memory optimization system
 */

#include "engine/memory/memory_optimization_system.hpp"
#include "geometry/geometry_types.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <thread>
#include <future>

using namespace turbo_snail;

// Test memory pool performance
void test_memory_pool_performance() {
    auto& logger = utils::Logger::instance();
    logger.info("🧠 Testing Memory Pool Performance");

    // Create memory optimization system
    memory::MemoryOptimizationConfig config = memory::create_high_performance_config();
    memory::MemoryOptimizationSystem mem_system(config);

    const size_t allocation_count = 10000;
    const size_t allocation_size = 1024; // 1KB allocations

    std::vector<void*> pointers;
    pointers.reserve(allocation_count);

    logger.info("📊 Performing " + std::to_string(allocation_count) + " allocations of " +
                memory::format_memory_size(allocation_size));

    // Test allocation performance
    {
        utils::PerformanceTimer timer;
        timer.start("pool_allocation");

        for (size_t i = 0; i < allocation_count; ++i) {
            void* ptr = mem_system.allocate(allocation_size, "performance_test");
            if (ptr) {
                pointers.push_back(ptr);
            }
        }

        double elapsed_time = timer.end("pool_allocation");
        logger.info("✅ Pool allocation completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Rate: " + std::to_string(allocation_count / elapsed_time * 1000.0) + " allocations/sec");
    }

    // Test deallocation performance
    {
        utils::PerformanceTimer timer;
        timer.start("pool_deallocation");

        for (void* ptr : pointers) {
            mem_system.deallocate(ptr);
        }

        double elapsed_time = timer.end("pool_deallocation");
        logger.info("✅ Pool deallocation completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Rate: " + std::to_string(allocation_count / elapsed_time * 1000.0) + " deallocations/sec");
    }

    pointers.clear();

    // Print memory statistics
    mem_system.print_memory_report();
}

// Test cache performance
void test_cache_performance() {
    auto& logger = utils::Logger::instance();
    logger.info("💾 Testing Cache Performance");

    memory::MemoryOptimizationSystem mem_system;

    const size_t cache_entries = 1000;
    const size_t data_size = 4096; // 4KB per entry

    logger.info("📊 Testing with " + std::to_string(cache_entries) + " cache entries of " +
                memory::format_memory_size(data_size));

    // Generate test data
    std::vector<std::string> keys;
    std::vector<std::vector<uint8_t>> data_entries;

    for (size_t i = 0; i < cache_entries; ++i) {
        keys.push_back("key_" + std::to_string(i));
        std::vector<uint8_t> data(data_size, static_cast<uint8_t>(i % 256));
        data_entries.push_back(data);
    }

    // Test cache insertion
    {
        utils::PerformanceTimer timer;
        timer.start("cache_insertion");

        for (size_t i = 0; i < cache_entries; ++i) {
            mem_system.cache_put(keys[i], data_entries[i], static_cast<double>(i));
        }

        double elapsed_time = timer.end("cache_insertion");
        logger.info("✅ Cache insertion completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Rate: " + std::to_string(cache_entries / elapsed_time * 1000.0) + " entries/sec");
    }

    // Test cache retrieval
    {
        utils::PerformanceTimer timer;
        timer.start("cache_retrieval");

        std::vector<uint8_t> retrieved_data;
        size_t hits = 0;

        for (size_t i = 0; i < cache_entries; ++i) {
            if (mem_system.cache_get(keys[i], retrieved_data)) {
                hits++;
            }
        }

        double elapsed_time = timer.end("cache_retrieval");
        double hit_ratio = static_cast<double>(hits) / cache_entries * 100.0;

        logger.info("✅ Cache retrieval completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Rate: " + std::to_string(cache_entries / elapsed_time * 1000.0) + " lookups/sec");
        logger.info("   - Hit ratio: " + std::to_string(hit_ratio) + "%");
    }

    // Test cache eviction
    {
        auto stats_before = mem_system.get_memory_stats();
        size_t cache_usage_before = stats_before.current_usage;

        // Add more entries to trigger eviction
        for (size_t i = cache_entries; i < cache_entries + 500; ++i) {
            std::string key = "overflow_key_" + std::to_string(i);
            std::vector<uint8_t> data(data_size, static_cast<uint8_t>(i % 256));
            mem_system.cache_put(key, data, static_cast<double>(i));
        }

        auto stats_after = mem_system.get_memory_stats();
        size_t cache_usage_after = stats_after.current_usage;

        logger.info("📊 Cache eviction test:");
        logger.info("   - Usage before: " + memory::format_memory_size(cache_usage_before));
        logger.info("   - Usage after: " + memory::format_memory_size(cache_usage_after));
        logger.info("   - Cache hit ratio: " + std::to_string(mem_system.get_cache_hit_ratio() * 100.0) + "%");
    }

    mem_system.print_memory_report();
}

// Test streaming processing
void test_streaming_processing() {
    auto& logger = utils::Logger::instance();
    logger.info("🌊 Testing Streaming Processing");

    memory::MemoryOptimizationSystem mem_system;

    // Create large test dataset
    const size_t data_size = 100 * 1024 * 1024; // 100MB
    std::vector<int> test_data(data_size / sizeof(int));

    logger.info("📊 Processing " + memory::format_memory_size(data_size) + " of test data");

    // Fill test data
    for (size_t i = 0; i < test_data.size(); ++i) {
        test_data[i] = static_cast<int>(i);
    }

    // Test sequential streaming
    {
        utils::PerformanceTimer timer;
        timer.start("sequential_streaming");

        std::atomic<size_t> processed_items{0};

        mem_system.process_streaming(test_data,
            [&processed_items](const std::vector<int>& chunk) {
                processed_items += chunk.size();
                // Simulate some processing
                volatile int sum = 0;
                for (int val : chunk) {
                    sum += val;
                }
            });

        double elapsed_time = timer.end("sequential_streaming");
        double throughput = data_size / (elapsed_time / 1000.0) / (1024.0 * 1024.0);

        logger.info("✅ Sequential streaming completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Processed: " + memory::format_memory_size(processed_items * sizeof(int)));
        logger.info("   - Throughput: " + std::to_string(throughput) + " MB/sec");
    }

    // Test parallel streaming
    {
        utils::PerformanceTimer timer;
        timer.start("parallel_streaming");

        std::atomic<size_t> processed_items{0};

        mem_system.process_parallel_streaming(test_data,
            [&processed_items](const std::vector<int>& chunk) {
                processed_items += chunk.size();
                // Simulate some processing
                volatile int sum = 0;
                for (int val : chunk) {
                    sum += val;
                }
            });

        double elapsed_time = timer.end("parallel_streaming");
        double throughput = data_size / (elapsed_time / 1000.0) / (1024.0 * 1024.0);

        logger.info("✅ Parallel streaming completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Processed: " + memory::format_memory_size(processed_items * sizeof(int)));
        logger.info("   - Throughput: " + std::to_string(throughput) + " MB/sec");
    }

    mem_system.print_memory_report();
}

// Test thread-local allocation
void test_thread_local_allocation() {
    auto& logger = utils::Logger::instance();
    logger.info("🧵 Testing Thread-Local Allocation");

    memory::MemoryOptimizationConfig config = memory::create_high_performance_config();
    config.pool_config.enable_thread_local = true;
    memory::MemoryOptimizationSystem mem_system(config);

    const size_t threads_count = 8;
    const size_t allocations_per_thread = 1000;
    const size_t allocation_size = 512;

    logger.info("📊 Testing with " + std::to_string(threads_count) + " threads, " +
                std::to_string(allocations_per_thread) + " allocations per thread");

    std::vector<std::future<size_t>> futures;
    std::atomic<size_t> total_allocations{0};

    auto worker = [&mem_system, &total_allocations](int thread_id) -> size_t {
        std::vector<void*> pointers;
        size_t successful_allocations = 0;

        for (size_t i = 0; i < allocations_per_thread; ++i) {
            void* ptr = mem_system.allocate_thread_local(allocation_size,
                "thread_" + std::to_string(thread_id));
            if (ptr) {
                pointers.push_back(ptr);
                successful_allocations++;
            }
        }

        // Deallocate all pointers
        for (void* ptr : pointers) {
            mem_system.deallocate_thread_local(ptr);
        }

        total_allocations += successful_allocations;
        return successful_allocations;
    };

    // Launch worker threads
    {
        utils::PerformanceTimer timer;
        timer.start("thread_local_allocation");

        for (int i = 0; i < threads_count; ++i) {
            futures.push_back(std::async(std::launch::async, worker, i));
        }

        // Wait for completion
        for (auto& future : futures) {
            future.wait();
        }

        double elapsed_time = timer.end("thread_local_allocation");
        logger.info("✅ Thread-local allocation completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Total allocations: " + std::to_string(total_allocations.load()));
        logger.info("   - Rate: " + std::to_string(total_allocations.load() / elapsed_time * 1000.0) + " allocations/sec");
    }

    mem_system.print_memory_report();
}

// Test GPU memory management (simulated)
void test_gpu_memory_management() {
    auto& logger = utils::Logger::instance();
    logger.info("🎮 Testing GPU Memory Management");

    memory::MemoryOptimizationConfig config = memory::create_gpu_optimized_config();
    memory::MemoryOptimizationSystem mem_system(config);

    const size_t gpu_allocations = 100;
    const size_t allocation_size = 1024 * 1024; // 1MB

    std::vector<void*> gpu_pointers;

    logger.info("📊 Performing " + std::to_string(gpu_allocations) + " GPU allocations of " +
                memory::format_memory_size(allocation_size));

    // Test GPU allocation
    {
        utils::PerformanceTimer timer;
        timer.start("gpu_allocation");

        for (size_t i = 0; i < gpu_allocations; ++i) {
            void* gpu_ptr = nullptr;
            if (mem_system.allocate_gpu_memory(allocation_size, &gpu_ptr)) {
                gpu_pointers.push_back(gpu_ptr);
            }
        }

        double elapsed_time = timer.end("gpu_allocation");
        logger.info("✅ GPU allocation completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Successful allocations: " + std::to_string(gpu_pointers.size()));
    }

    // Test GPU memory copy
    if (!gpu_pointers.empty()) {
        utils::PerformanceTimer timer;
        timer.start("gpu_memory_copy");

        std::vector<uint8_t> host_data(allocation_size, 0xAA);

        for (void* gpu_ptr : gpu_pointers) {
            mem_system.copy_to_gpu(host_data.data(), gpu_ptr, allocation_size);
            std::vector<uint8_t> retrieved_data(allocation_size);
            mem_system.copy_from_gpu(gpu_ptr, retrieved_data.data(), allocation_size);
        }

        double elapsed_time = timer.end("gpu_memory_copy");
        logger.info("✅ GPU memory copy completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Copy operations: " + std::to_string(gpu_pointers.size() * 2));
    }

    // Test GPU deallocation
    {
        utils::PerformanceTimer timer;
        timer.start("gpu_deallocation");

        for (void* gpu_ptr : gpu_pointers) {
            mem_system.deallocate_gpu_memory(gpu_ptr);
        }

        double elapsed_time = timer.end("gpu_deallocation");
        logger.info("✅ GPU deallocation completed in " + std::to_string(elapsed_time) + "ms");
    }

    gpu_pointers.clear();
    mem_system.print_memory_report();
}

// Test memory optimization
void test_memory_optimization() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Testing Memory Optimization");

    memory::MemoryOptimizationSystem mem_system;

    // Create memory pressure
    std::vector<void*> pressure_allocations;
    const size_t pressure_size = 10 * 1024 * 1024; // 10MB

    logger.info("📊 Creating memory pressure with " + memory::format_memory_size(pressure_size));

    for (int i = 0; i < 5; ++i) {
        void* ptr = mem_system.allocate(pressure_size, "pressure_test_" + std::to_string(i));
        if (ptr) {
            pressure_allocations.push_back(ptr);
        }
    }

    // Print initial stats
    auto initial_stats = mem_system.get_memory_stats();
    logger.info("📊 Initial memory usage: " + memory::format_memory_size(initial_stats.current_usage));
    logger.info("   - Fragmentation ratio: " + std::to_string(initial_stats.fragmentation_ratio * 100.0) + "%");

    // Run optimization
    {
        utils::PerformanceTimer timer;
        timer.start("memory_optimization");

        mem_system.optimize_memory_usage();

        double elapsed_time = timer.end("memory_optimization");
        logger.info("✅ Memory optimization completed in " + std::to_string(elapsed_time) + "ms");
    }

    // Print optimized stats
    auto optimized_stats = mem_system.get_memory_stats();
    logger.info("📊 Optimized memory usage: " + memory::format_memory_size(optimized_stats.current_usage));
    logger.info("   - Fragmentation ratio: " + std::to_string(optimized_stats.fragmentation_ratio * 100.0) + "%");
    logger.info("   - Memory efficiency: " + std::to_string(mem_system.get_memory_efficiency() * 100.0) + "%");

    // Get memory hotspots
    auto hotspots = mem_system.get_memory_hotspots();
    if (!hotspots.empty()) {
        logger.info("🔥 Memory hotspots detected:");
        for (const auto& hotspot : hotspots) {
            logger.info("   - " + hotspot);
        }
    }

    // Clean up pressure allocations
    for (void* ptr : pressure_allocations) {
        mem_system.deallocate(ptr);
    }

    mem_system.print_memory_report();
}

int main() {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    logger.info("🚀 TurboSnail Memory Optimization Test");
    logger.info("=======================================");

    try {
        // Test memory pool performance
        test_memory_pool_performance();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test cache performance
        test_cache_performance();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test streaming processing
        test_streaming_processing();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test thread-local allocation
        test_thread_local_allocation();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test GPU memory management
        test_gpu_memory_management();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test memory optimization
        test_memory_optimization();

        logger.info("\n✅ All memory optimization tests completed successfully!");

    } catch (const std::exception& e) {
        logger.error("❌ Memory optimization test failed with exception: " + std::string(e.what()));
        return 1;
    }

    return 0;
}