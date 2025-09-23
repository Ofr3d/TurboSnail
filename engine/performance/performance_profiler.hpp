/**
 * @file performance_profiler.hpp
 * @brief High-performance profiling system for memory usage and performance analysis
 *
 * Provides detailed profiling of memory allocation patterns, performance bottlenecks,
 * and resource usage throughout the TurboSnail slicing pipeline.
 */

#pragma once

#include <chrono>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <functional>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace performance {

/**
 * @brief Memory allocation event tracking
 */
struct MemoryEvent {
    enum class Type {
        ALLOCATE,
        DEALLOCATE,
        REALLOCATE,
        POOL_ALLOCATE,
        POOL_DEALLOCATE
    };

    Type type;
    size_t size;
    void* pointer;
    std::string pool_name;
    std::string allocation_site;
    std::chrono::high_resolution_clock::time_point timestamp;
    std::thread::id thread_id;
};

/**
 * @brief Performance metrics for a specific operation
 */
struct OperationMetrics {
    std::string operation_name;
    double duration_ms = 0.0;
    size_t memory_allocated = 0;
    size_t memory_freed = 0;
    size_t cache_hits = 0;
    size_t cache_misses = 0;
    uint64_t operations_count = 0;
    double cpu_usage_percent = 0.0;
    bool is_gpu_accelerated = false;
    double gpu_time_ms = 0.0;
};

/**
 * @brief Memory pool statistics
 */
struct PoolStats {
    std::string pool_name;
    size_t total_objects = 0;
    size_t active_objects = 0;
    size_t total_memory_bytes = 0;
    size_t active_memory_bytes = 0;
    size_t allocation_count = 0;
    size_t deallocation_count = 0;
    double fragmentation_ratio = 0.0;
    double hit_rate = 0.0;
};

/**
 * @brief Comprehensive performance profiler
 */
class PerformanceProfiler {
public:
    static PerformanceProfiler& instance();

    /**
     * @brief Start profiling session
     */
    void start_profiling();

    /**
     * @brief Stop profiling session and generate report
     */
    void stop_profiling();

    /**
     * @brief Track memory allocation event
     */
    void track_allocation(const MemoryEvent& event);

    /**
     * @brief Begin timing an operation
     */
    void begin_operation(const std::string& operation_name);

    /**
     * @brief End timing an operation and record metrics
     */
    void end_operation(const std::string& operation_name);

    /**
     * @brief Record cache hit/miss
     */
    void record_cache_event(const std::string& cache_name, bool hit);

    /**
     * @brief Update memory pool statistics
     */
    void update_pool_stats(const std::string& pool_name, const PoolStats& stats);

    /**
     * @brief Get current memory usage summary
     */
    struct MemorySummary {
        size_t total_allocated = 0;
        size_t total_freed = 0;
        size_t current_usage = 0;
        size_t peak_usage = 0;
        size_t allocation_count = 0;
        size_t deallocation_count = 0;
        double average_allocation_size = 0.0;
        size_t active_pools = 0;
        size_t total_pool_memory = 0;
    };

    MemorySummary get_memory_summary() const;

    /**
     * @brief Get performance report for specific operation
     */
    OperationMetrics get_operation_metrics(const std::string& operation_name) const;

    /**
     * @brief Get top performance bottlenecks
     */
    std::vector<OperationMetrics> get_bottlenecks(size_t limit = 10) const;

    /**
     * @brief Export profiling data
     */
    void export_profile_data(const std::string& filename) const;

    /**
     * @brief Enable/disable profiling
     */
    void set_enabled(bool enabled) { enabled_ = enabled; }

    /**
     * @brief Check if profiling is enabled
     */
    bool is_enabled() const { return enabled_; }

private:
    PerformanceProfiler();
    ~PerformanceProfiler();

    // Configuration
    bool enabled_ = false;
    bool profiling_active_ = false;
    std::chrono::high_resolution_clock::time_point session_start_time_;

    // Memory tracking
    mutable std::mutex memory_mutex_;
    std::vector<MemoryEvent> memory_events_;
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> total_freed_{0};
    std::atomic<size_t> peak_memory_usage_{0};
    std::atomic<size_t> current_memory_usage_{0};

    // Operation timing
    mutable std::mutex operations_mutex_;
    std::unordered_map<std::string, OperationMetrics> operation_metrics_;
    std::unordered_map<std::string, std::chrono::high_resolution_clock::time_point> operation_start_times_;

    // Cache tracking
    mutable std::mutex cache_mutex_;
    struct CacheStats {
        size_t hits = 0;
        size_t misses = 0;
        double hit_rate() const {
            return hits + misses > 0 ? static_cast<double>(hits) / (hits + misses) : 0.0;
        }
    };
    std::unordered_map<std::string, CacheStats> cache_stats_;

    // Pool statistics
    mutable std::mutex pool_mutex_;
    std::unordered_map<std::string, PoolStats> pool_stats_;

    // Analysis methods
    void analyze_memory_patterns();
    void detect_memory_leaks();
    void identify_fragmentation();
    void generate_performance_report();

    // Utility methods
    std::string get_allocation_site_info() const;
    void cleanup_old_events();
    void update_peak_memory();
};

/**
 * @brief Scoped operation timer
 */
class ScopedOperationTimer {
public:
    ScopedOperationTimer(const std::string& operation_name);
    ~ScopedOperationTimer();

private:
    std::string operation_name_;
    std::chrono::high_resolution_clock::time_point start_time_;
};

/**
 * @brief Memory allocation tracker
 */
class MemoryTracker {
public:
    static void* track_allocation(size_t size, const std::string& pool_name = "");
    static void track_deallocation(void* ptr, const std::string& pool_name = "");
    static void* track_reallocation(void* ptr, size_t new_size, const std::string& pool_name = "");

private:
    static std::unordered_map<void*, MemoryEvent> active_allocations_;
    static std::mutex allocation_mutex_;
};

/**
 * @brief Performance monitoring macros
 */
#define SCOPED_TIMER(op_name) \
    turbo_snail::performance::ScopedOperationTimer timer_##op_name(op_name)

#define TRACK_ALLOCATION(size, pool) \
    turbo_snail::performance::MemoryTracker::track_allocation(size, pool)

#define TRACK_DEALLOCATION(ptr, pool) \
    turbo_snail::performance::MemoryTracker::track_deallocation(ptr, pool)

#define CACHE_HIT(cache_name) \
    if (auto& profiler = turbo_snail::performance::PerformanceProfiler::instance(); profiler.is_enabled()) \
        profiler.record_cache_event(cache_name, true)

#define CACHE_MISS(cache_name) \
    if (auto& profiler = turbo_snail::performance::PerformanceProfiler::instance(); profiler.is_enabled()) \
        profiler.record_cache_event(cache_name, false)

/**
 * @brief Memory leak detection utilities
 */
class MemoryLeakDetector {
public:
    static void enable_leak_detection();
    static void disable_leak_detection();
    static void dump_leak_report();
    static void set_leak_threshold(size_t threshold_bytes);

private:
    static bool leak_detection_enabled_;
    static size_t leak_threshold_;
    static void leak_detection_thread();
};

/**
 * @brief Performance regression detection
 */
class PerformanceRegressionDetector {
public:
    struct BaselineMetrics {
        std::string operation_name;
        double average_duration_ms = 0.0;
        double standard_deviation_ms = 0.0;
        size_t sample_count = 0;
        std::chrono::system_clock::time_point baseline_time;
    };

    static void record_baseline(const std::string& operation_name, const OperationMetrics& metrics);
    static bool check_regression(const std::string& operation_name, const OperationMetrics& current_metrics);
    static void set_regression_threshold(double threshold_percent);
    static std::vector<std::string> get_regressed_operations();

private:
    static std::unordered_map<std::string, BaselineMetrics> baselines_;
    static double regression_threshold_;
    static std::mutex baselines_mutex_;
};

} // namespace performance
} // namespace turbo_snail