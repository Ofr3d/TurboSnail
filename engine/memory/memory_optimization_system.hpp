/**
 * @file memory_optimization_system.hpp
 * @brief Advanced memory optimization system for TurboSnail slicing engine
 *
 * This module implements sophisticated memory management strategies including:
 * - Memory pools for efficient allocation
 * - Streaming processing for large meshes
 * - Adaptive caching system
 * - Memory usage monitoring and optimization
 * - GPU memory management
 */

#ifndef MEMORY_OPTIMIZATION_SYSTEM_HPP
#define MEMORY_OPTIMIZATION_SYSTEM_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <vector>
#include <memory>
#include <queue>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <thread>
#include <functional>

namespace turbo_snail {
namespace memory {

/**
 * @brief Memory pool configuration
 */
struct MemoryPoolConfig {
    size_t initial_pool_size = 1024 * 1024;  // 1MB initial
    size_t max_pool_size = 100 * 1024 * 1024;  // 100MB max
    size_t block_size = 4096;  // 4KB blocks
    bool enable_auto_growth = true;
    double growth_factor = 1.5;
    bool enable_thread_local = true;
    bool enable_gpu_memory = false;

    MemoryPoolConfig() = default;
};

/**
 * @brief Memory allocation statistics
 */
struct MemoryStats {
    size_t total_allocated = 0;
    size_t total_freed = 0;
    size_t current_usage = 0;
    size_t peak_usage = 0;
    size_t pool_hits = 0;
    size_t pool_misses = 0;
    size_t cache_hits = 0;
    size_t cache_misses = 0;
    size_t gpu_memory_used = 0;
    size_t gpu_memory_cached = 0;
    double fragmentation_ratio = 0.0;

    size_t allocation_count = 0;
    size_t deallocation_count = 0;
    double avg_allocation_time = 0.0;
    double avg_deallocation_time = 0.0;
};

/**
 * @brief Memory block information
 */
struct MemoryBlock {
    void* ptr = nullptr;
    size_t size = 0;
    bool in_use = false;
    std::chrono::steady_clock::time_point allocated_time;
    std::string allocation_tag;

    MemoryBlock() = default;
    MemoryBlock(void* p, size_t s, const std::string& tag = "")
        : ptr(p), size(s), in_use(true), allocation_tag(tag) {}
};

/**
 * @brief Cache entry information
 */
struct CacheEntry {
    std::vector<uint8_t> data;
    std::string key;
    size_t memory_size = 0;
    std::chrono::steady_clock::time_point last_access;
    uint32_t access_count = 0;
    double priority = 0.0;

    CacheEntry() = default;
    CacheEntry(const std::string& k, const std::vector<uint8_t>& d, double p = 0.0)
        : key(k), data(d), memory_size(d.size()), priority(p) {
        last_access = std::chrono::steady_clock::now();
        access_count = 1;
    }

    void update_access() {
        last_access = std::chrono::steady_clock::now();
        access_count++;
    }
};

/**
 * @brief Memory optimization configuration
 */
struct MemoryOptimizationConfig {
    // Memory pool settings
    MemoryPoolConfig pool_config;

    // Cache settings
    size_t max_cache_size = 50 * 1024 * 1024;  // 50MB cache
    size_t cache_entry_limit = 1000;
    double cache_eviction_threshold = 0.8;  // Evict when 80% full
    bool enable_lru_eviction = true;
    bool enable_priority_eviction = true;

    // Streaming settings
    size_t streaming_chunk_size = 10 * 1024 * 1024;  // 10MB chunks
    size_t max_concurrent_streams = 4;
    bool enable_adaptive_chunking = true;

    // Monitoring settings
    bool enable_memory_monitoring = true;
    size_t monitoring_interval_ms = 1000;  // 1 second
    double memory_warning_threshold = 0.8;  // 80% usage warning
    double memory_critical_threshold = 0.9;  // 90% usage critical

    // GPU memory settings
    size_t max_gpu_memory = 1024 * 1024 * 1024;  // 1GB GPU memory
    size_t gpu_cache_size = 100 * 1024 * 1024;  // 100MB GPU cache

    MemoryOptimizationConfig() = default;
};

/**
 * @brief Advanced memory optimization system
 *
 * This class provides comprehensive memory management including:
 * - Thread-safe memory pools
 * - Adaptive caching with LRU and priority-based eviction
 * - Streaming processing for large datasets
 * - GPU memory management
 * - Real-time memory monitoring and optimization
 */
class MemoryOptimizationSystem {
public:
    explicit MemoryOptimizationSystem(const MemoryOptimizationConfig& config = MemoryOptimizationConfig());
    ~MemoryOptimizationSystem();

    // Memory pool management
    void* allocate(size_t size, const std::string& tag = "");
    void deallocate(void* ptr);
    void* reallocate(void* ptr, size_t new_size);

    // Thread-local allocation for performance
    void* allocate_thread_local(size_t size, const std::string& tag = "");
    void deallocate_thread_local(void* ptr);

    // Cache management
    bool cache_put(const std::string& key, const std::vector<uint8_t>& data, double priority = 0.0);
    bool cache_get(const std::string& key, std::vector<uint8_t>& data);
    bool cache_remove(const std::string& key);
    void cache_clear();
    void cache_evict_excess();

    // Streaming processing
    template<typename T>
    void process_streaming(const std::vector<T>& data,
                          std::function<void(const std::vector<T>&)> processor,
                          size_t chunk_size = 0);

    template<typename T>
    void process_parallel_streaming(const std::vector<T>& data,
                                   std::function<void(const std::vector<T>&)> processor,
                                   size_t chunk_size = 0,
                                   int max_threads = 0);

    // Memory monitoring and optimization
    MemoryStats get_memory_stats() const;
    void print_memory_report() const;
    void optimize_memory_usage();
    void defragment_memory();

    // GPU memory management
    bool allocate_gpu_memory(size_t size, void** gpu_ptr);
    bool deallocate_gpu_memory(void* gpu_ptr);
    bool copy_to_gpu(const void* host_ptr, void* gpu_ptr, size_t size);
    bool copy_from_gpu(const void* gpu_ptr, void* host_ptr, size_t size);

    // Configuration and control
    void set_config(const MemoryOptimizationConfig& config);
    const MemoryOptimizationConfig& get_config() const;
    void set_memory_limit(size_t max_memory);
    size_t get_memory_limit() const;

    // Specialized memory operations for geometry
    void* allocate_triangles(size_t count);
    void* allocate_vertices(size_t count);
    void* allocate_polygons(size_t count);
    void deallocate_geometry(void* ptr);

    // Batch operations for performance
    std::vector<void*> batch_allocate(const std::vector<size_t>& sizes, const std::string& tag = "");
    void batch_deallocate(const std::vector<void*>& ptrs);

    // Memory usage analysis
    double get_memory_efficiency() const;
    double get_fragmentation_ratio() const;
    std::vector<std::string> get_memory_hotspots() const;

    // Cache analysis
    double get_cache_hit_ratio() const;
    std::vector<std::string> get_top_cache_entries(size_t count = 10) const;

    // Background operations
    void start_background_optimization();
    void stop_background_optimization();
    void set_optimization_callback(std::function<void(const MemoryStats&)> callback);

private:
    // Core memory management
    MemoryOptimizationConfig config_;
    mutable std::mutex memory_mutex_;
    mutable std::mutex cache_mutex_;
    mutable std::mutex stats_mutex_;

    // Memory pool implementation
    std::vector<MemoryBlock> memory_blocks_;
    std::vector<void*> free_blocks_;
    std::unordered_map<void*, size_t> allocated_blocks_;

    // Thread-local storage
    std::vector<std::vector<void*>> thread_local_pools_;
    std::vector<std::mutex> thread_local_mutexes_;

    // Cache implementation
    std::unordered_map<std::string, CacheEntry> cache_;
    std::unordered_map<std::string, std::list<std::string>::iterator> cache_lru_list_;
    std::list<std::string> cache_lru_order_;

    // GPU memory management
    std::vector<std::pair<void*, size_t>> gpu_allocations_;
    std::unordered_map<void*, size_t> gpu_memory_map_;

    // Statistics and monitoring
    mutable MemoryStats stats_;
    std::atomic<bool> stop_monitoring_{false};
    std::thread monitoring_thread_;
    std::thread optimization_thread_;

    // Background optimization
    std::function<void(const MemoryStats&)> optimization_callback_;
    std::atomic<bool> optimization_running_{false};

    // Internal methods
    void initialize_memory_pool();
    void cleanup_memory_pool();
    void initialize_cache();
    void cleanup_cache();
    void initialize_gpu_memory();
    void cleanup_gpu_memory();

    // Memory pool operations
    void* allocate_from_pool(size_t size, const std::string& tag);
    void return_to_pool(void* ptr, size_t size);
    void expand_pool(size_t additional_size);
    void* allocate_fallback(size_t size, const std::string& tag);

    // Cache operations
    void evict_cache_entries(size_t target_size);
    void update_cache_priority(const std::string& key, double priority);
    std::string generate_cache_key(const std::string& prefix, size_t hash);

    // Monitoring and optimization
    void start_monitoring();
    void stop_monitoring();
    void monitoring_loop();
    void optimization_loop();
    void update_statistics(const MemoryStats& delta);

    // GPU operations
    bool is_gpu_available() const;
    size_t get_available_gpu_memory() const;

    // Utility methods
    size_t calculate_optimal_block_size(size_t requested_size) const;
    double calculate_memory_pressure() const;
    bool should_optimize_memory() const;
    void log_memory_event(const std::string& event, size_t size = 0);
};

// Factory functions for common configurations
MemoryOptimizationConfig create_default_memory_config();
MemoryOptimizationConfig create_low_memory_config();
MemoryOptimizationConfig create_high_performance_config();
MemoryOptimizationConfig create_gpu_optimized_config();

// Utility functions
size_t estimate_mesh_memory_usage(const geometry::Mesh& mesh);
size_t estimate_layer_memory_usage(const std::vector<engine::SliceLayer>& layers);
size_t estimate_cache_memory_usage(size_t entry_count, size_t avg_entry_size);
std::string format_memory_size(size_t bytes);

} // namespace memory
} // namespace turbo_snail

#endif // MEMORY_OPTIMIZATION_SYSTEM_HPP