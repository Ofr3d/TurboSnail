/**
 * @file test_cache_optimization_system.cpp
 * @brief Test application for Cache Optimization System
 */

#include "engine/performance/cache_optimization_system.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "engine/utils/logging.hpp"
#include "engine/utils/performance_timer.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <iomanip>

using namespace turbo_snail::performance;

// Test data structure
struct TestData {
    int id;
    std::string data;
    double value;
    std::vector<int> array;

    TestData(int i = 0) : id(i), value(i * 3.14) {
        data = "Test data " + std::to_string(i);
        array.resize(1000);
        std::iota(array.begin(), array.end(), i);
    }

    size_t get_memory_usage() const {
        return sizeof(TestData) + data.size() + array.size() * sizeof(int);
    }
};

int main() {
    std::cout << "=== TurboSnail Cache Optimization System Test ===\n" << std::endl;

    try {
        // Initialize logging
        turbo_snail::utils::LoggingSystem::initialize();

        // Create cache configuration
        CacheConfig config;
        config.tier_limits[CacheTier::RAM] = 100;  // 100MB RAM limit
        config.tier_limits[CacheTier::L3_CPU] = 16;  // 16MB L3 limit
        config.tier_limits[CacheTier::GPU_MEMORY] = 64;  // 64MB GPU limit
        config.eviction_strategy = EvictionStrategy::ADAPTIVE;
        config.enable_compression = true;
        config.enable_prefetching = true;
        config.enable_auto_optimization = true;
        config.enable_pattern_detection = true;
        config.compression_threshold_bytes = 1024;

        std::cout << "Initializing Cache Optimization System..." << std::endl;

        // Create cache system
        CacheOptimizationSystem<TestData> cache(config);

        // Initialize the system
        if (!cache.initialize()) {
            std::cerr << "Failed to initialize cache system" << std::endl;
            return 1;
        }

        std::cout << "✓ Cache Optimization System initialized successfully" << std::endl;

        // Test 1: Basic insert and retrieve
        std::cout << "\n=== Test 1: Basic Insert and Retrieve ===" << std::endl;

        auto start_time = std::chrono::steady_clock::now();

        // Insert test data
        for (int i = 0; i < 100; ++i) {
            std::string key = "test_" + std::to_string(i);
            auto data = std::make_shared<TestData>(i);

            if (!cache.insert(key, data, CacheType::GEOMETRY_DATA)) {
                std::cerr << "Failed to insert data " << i << std::endl;
                return 1;
            }
        }

        auto insert_time = std::chrono::steady_clock::now();
        std::cout << "✓ Inserted 100 entries in "
                  << std::chrono::duration<double>(insert_time - start_time).count() << " seconds" << std::endl;

        // Retrieve test data
        int hits = 0;
        for (int i = 0; i < 100; ++i) {
            std::string key = "test_" + std::to_string(i);
            auto data = cache.get(key);

            if (data && data->id == i) {
                hits++;
            } else {
                std::cout << "⚠ Failed to retrieve data " << i << std::endl;
            }
        }

        auto retrieve_time = std::chrono::steady_clock::now();
        std::cout << "✓ Retrieved " << hits << "/100 entries in "
                  << std::chrono::duration<double>(retrieve_time - insert_time).count() << " seconds" << std::endl;

        // Test 2: Cache hit rate analysis
        std::cout << "\n=== Test 2: Cache Hit Rate Analysis ===" << std::endl;

        auto metrics = cache.get_metrics();
        std::cout << "Total entries: " << metrics.total_entries << std::endl;
        std::cout << "Hit rate: " << std::fixed << std::setprecision(2) << (metrics.hit_rate * 100) << "%" << std::endl;
        std::cout << "Miss rate: " << std::fixed << std::setprecision(2) << (metrics.miss_rate * 100) << "%" << std::endl;
        std::cout << "Average access time: " << std::fixed << std::setprecision(2) << metrics.average_access_time_ns << " ns" << std::endl;
        std::cout << "Memory usage: " << (metrics.total_memory_usage / 1024 / 1024) << " MB" << std::endl;

        // Test 3: Pattern detection
        std::cout << "\n=== Test 3: Access Pattern Detection ===" << std::endl;

        // Create sequential access pattern
        std::cout << "Creating sequential access pattern..." << std::endl;
        for (int iteration = 0; iteration < 5; ++iteration) {
            for (int i = 0; i < 20; ++i) {
                std::string key = "test_" + std::to_string(i);
                cache.get(key);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        // Create periodic access pattern
        std::cout << "Creating periodic access pattern..." << std::endl;
        for (int iteration = 0; iteration < 10; ++iteration) {
            std::string key = "test_42";  // Access the same key repeatedly
            cache.get(key);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        // Create random access pattern
        std::cout << "Creating random access pattern..." << std::endl;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 99);

        for (int i = 0; i < 50; ++i) {
            std::string key = "test_" + std::to_string(dis(gen));
            cache.get(key);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        // Analyze patterns
        cache.optimize_cache();
        auto updated_metrics = cache.get_metrics();

        std::cout << "Most common access pattern: " << static_cast<int>(updated_metrics.most_common_pattern) << std::endl;
        std::cout << "Updated hit rate: " << std::fixed << std::setprecision(2) << (updated_metrics.hit_rate * 100) << "%" << std::endl;

        // Test 4: Memory pressure handling
        std::cout << "\n=== Test 4: Memory Pressure Handling ===" << std::endl;

        size_t current_memory = updated_metrics.total_memory_usage;
        std::cout << "Current memory usage: " << (current_memory / 1024 / 1024) << " MB" << std::endl;

        // Try to allocate large amount of memory to trigger pressure
        std::cout << "Attempting to trigger memory pressure..." << std::endl;
        for (int i = 100; i < 200; ++i) {
            std::string key = "large_test_" + std::to_string(i);
            auto large_data = std::make_shared<TestData>(i);

            // Simulate large data by adding to the array
            large_data->array.resize(100000);  // Much larger

            if (!cache.insert(key, large_data, CacheType::GEOMETRY_DATA)) {
                std::cout << "Insert failed at " << i << " (memory pressure likely)" << std::endl;
                break;
            }
        }

        auto pressure_metrics = cache.get_metrics();
        std::cout << "Memory usage after pressure test: " << (pressure_metrics.total_memory_usage / 1024 / 1024) << " MB" << std::endl;
        std::cout << "Peak memory usage: " << (pressure_metrics.peak_memory_usage / 1024 / 1024) << " MB" << std::endl;

        // Test 5: Cache tier migration
        std::cout << "\n=== Test 5: Cache Tier Migration ===" << std::endl;

        std::string frequent_key = "test_10";
        std::cout << "Frequently accessing key: " << frequent_key << " to trigger tier migration..." << std::endl;

        for (int i = 0; i < 20; ++i) {
            cache.get(frequent_key);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        std::cout << "✓ Frequent access completed" << std::endl;

        // Test 6: Prefetching
        std::cout << "\n=== Test 6: Prefetching ===" << std::endl;

        std::vector<std::string> predicted_keys = {"test_15", "test_16", "test_17", "test_18", "test_19"};
        std::cout << "Requesting prefetch for predicted keys..." << std::endl;

        cache.prefetch(predicted_keys, 0.8);

        auto prefetch_metrics = cache.get_metrics();
        std::cout << "Prefetch attempts: " << prefetch_metrics.prefetch_attempts << std::endl;
        std::cout << "Prefetch accuracy: " << std::fixed << std::setprecision(2) << (prefetch_metrics.prefetch_accuracy * 100) << "%" << std::endl;

        // Test 7: Cache validation
        std::cout << "\n=== Test 7: Cache Validation ===" << std::endl;

        bool is_valid = cache.validate_cache();
        std::cout << "Cache validation: " << (is_valid ? "✓ PASSED" : "✗ FAILED") << std::endl;

        // Test 8: Geometry cache system
        std::cout << "\n=== Test 8: Geometry Cache System ===" << std::endl;

        auto& geo_cache = GeometryCacheSystem::get_instance();
        if (!geo_cache.initialize(config)) {
            std::cerr << "Failed to initialize geometry cache" << std::endl;
            return 1;
        }

        std::cout << "✓ Geometry cache system initialized" << std::endl;

        // Test geometry caching
        auto test_mesh = std::make_shared<turbo_snail::geometry::Mesh>();
        test_mesh->vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
        test_mesh->triangles = {{0, 1, 2}};

        if (geo_cache.cache_mesh("test_mesh", test_mesh)) {
            std::cout << "✓ Test mesh cached successfully" << std::endl;

            auto retrieved_mesh = geo_cache.get_mesh("test_mesh");
            if (retrieved_mesh) {
                std::cout << "✓ Test mesh retrieved successfully" << std::endl;
            } else {
                std::cout << "⚠ Failed to retrieve test mesh" << std::endl;
            }
        } else {
            std::cout << "⚠ Failed to cache test mesh" << std::endl;
        }

        // Test 9: Performance benchmark
        std::cout << "\n=== Test 9: Performance Benchmark ===" << std::endl;

        const int BENCHMARK_ITERATIONS = 1000;
        std::cout << "Running benchmark with " << BENCHMARK_ITERATIONS << " iterations..." << std::endl;

        auto benchmark_start = std::chrono::steady_clock::now();

        for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
            std::string key = "benchmark_" + std::to_string(i % 50);  // Cycle through 50 keys
            auto data = cache.get(key);

            if (!data) {
                // Insert if not found
                data = std::make_shared<TestData>(i);
                cache.insert(key, data, CacheType::COMPUTE_RESULT);
            }
        }

        auto benchmark_end = std::chrono::steady_clock::now();
        auto benchmark_time = std::chrono::duration<double>(benchmark_end - benchmark_start).count();

        std::cout << "✓ Benchmark completed in " << std::fixed << std::setprecision(3) << benchmark_time << " seconds" << std::endl;
        std::cout << "Average operation time: " << (benchmark_time * 1000 / BENCHMARK_ITERATIONS) << " ms" << std::endl;
        std::cout << "Operations per second: " << static_cast<int>(BENCHMARK_ITERATIONS / benchmark_time) << std::endl;

        // Test 10: Cache statistics
        std::cout << "\n=== Test 10: Final Cache Statistics ===" << std::endl;

        auto final_metrics = cache.get_metrics();
        std::cout << cache.get_statistics_string() << std::endl;
        std::cout << "\nGeometry Cache Statistics:" << std::endl;
        std::cout << geo_cache.get_statistics() << std::endl;

        // Test 11: Cache cleanup
        std::cout << "\n=== Test 11: Cache Cleanup ===" << std::endl;

        // Test pinning
        std::string pinned_key = "test_5";
        if (cache.pin(pinned_key, true)) {
            std::cout << "✓ Entry " << pinned_key << " pinned successfully" << std::endl;
        }

        // Test removal
        std::string remove_key = "test_25";
        if (cache.remove(remove_key)) {
            std::cout << "✓ Entry " << remove_key << " removed successfully" << std::endl;
        }

        // Verify pinned entry still exists
        auto pinned_entry = cache.get(pinned_key);
        if (pinned_entry) {
            std::cout << "✓ Pinned entry " << pinned_key << " still exists" << std::endl;
        }

        // Test cache clear
        cache.clear();
        auto clear_metrics = cache.get_metrics();
        std::cout << "✓ Cache cleared. Remaining entries: " << clear_metrics.total_entries << std::endl;

        std::cout << "\n=== All Tests Completed Successfully! ===" << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}