/**
 * @file parallel_processor.hpp
 * @brief Multi-threading Optimization for CPU Fallback Paths
 * 
 * High-performance parallel processing engine for CPU-intensive slicing operations
 * when GPU acceleration is unavailable or insufficient.
 */

#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/slicing/real_slicer.hpp"
#include <vector>
#include <memory>
#include <thread>
#include <future>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>

namespace turbo_snail {
namespace threading {

/**
 * @brief Thread pool configuration
 */
struct ThreadPoolConfig {
    // Thread management
    size_t max_threads = 0;                    // 0 = auto-detect optimal count
    size_t min_threads = 2;                    // Minimum threads to keep alive
    bool adaptive_thread_count = true;         // Dynamically adjust thread count
    
    // Work distribution
    size_t work_chunk_size = 1000;             // Triangles per work chunk
    bool load_balancing = true;                // Enable dynamic load balancing
    double cpu_utilization_target = 0.85;     // Target CPU utilization (0.0-1.0)
    
    // Memory management
    size_t max_memory_per_thread_mb = 512;    // Memory limit per worker thread
    bool enable_memory_pool = true;           // Use memory pools for allocations
    
    // Performance tuning
    bool enable_vectorization = true;         // Use SIMD instructions where possible
    bool enable_cache_optimization = true;    // Optimize for CPU cache efficiency
    int thread_affinity_strategy = 0;         // 0=none, 1=spread, 2=compact
};

/**
 * @brief Parallel processing statistics
 */
struct ParallelStats {
    // Threading metrics
    size_t active_threads = 0;
    size_t total_threads_created = 0;
    double average_thread_utilization = 0.0;
    double cpu_utilization_achieved = 0.0;
    
    // Work distribution
    size_t total_tasks_processed = 0;
    size_t tasks_load_balanced = 0;
    double work_imbalance_factor = 0.0;      // 0.0 = perfect balance, 1.0 = severe imbalance
    
    // Performance metrics
    double parallel_processing_time_ms = 0.0;
    double sequential_equivalent_time_ms = 0.0;
    double parallel_efficiency = 0.0;        // Actual speedup / theoretical max speedup
    double overhead_percentage = 0.0;        // Threading overhead
    
    // Memory usage
    size_t peak_memory_usage_mb = 0;
    size_t memory_pool_hits = 0;
    size_t memory_pool_misses = 0;
    
    std::chrono::system_clock::time_point measurement_time;
};

/**
 * @brief Work item for parallel processing
 */
template<typename InputType, typename ResultType>
struct WorkItem {
    InputType input_data;
    size_t work_id;
    size_t estimated_complexity;              // Relative processing complexity (1-100)
    std::promise<ResultType> result_promise;
    std::chrono::system_clock::time_point created_time;
    
    WorkItem(InputType&& input, size_t id, size_t complexity)
        : input_data(std::move(input)), work_id(id), estimated_complexity(complexity)
        , created_time(std::chrono::system_clock::now()) {}
};

/**
 * @brief High-performance thread pool for slicing operations
 */
class SlicingThreadPool {
public:
    /**
     * @brief Constructor with configuration
     */
    explicit SlicingThreadPool(const ThreadPoolConfig& config = ThreadPoolConfig{});
    
    /**
     * @brief Destructor - ensures clean shutdown
     */
    ~SlicingThreadPool();
    
    /**
     * @brief Initialize thread pool
     */
    bool initialize();
    
    /**
     * @brief Shutdown thread pool gracefully
     */
    void shutdown();
    
    /**
     * @brief Submit work for parallel processing
     * @param work_function Function to execute
     * @param input_data Input data for processing
     * @param estimated_complexity Processing complexity estimate (1-100)
     * @return Future containing the result
     */
    template<typename Function, typename InputType>
    auto submit_work(Function&& work_function, InputType&& input_data, size_t estimated_complexity = 50)
        -> std::future<std::invoke_result_t<Function, InputType>>;
    
    /**
     * @brief Process multiple work items in parallel
     * @param work_items Vector of work items to process
     * @param work_function Function to apply to each work item
     * @return Vector of results in same order as input
     */
    template<typename Function, typename InputType>
    auto process_batch(const std::vector<InputType>& work_items, Function&& work_function)
        -> std::vector<std::invoke_result_t<Function, InputType>>;
    
    /**
     * @brief Process mesh layers in parallel
     */
    std::vector<slicing::SliceLayer> process_layers_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        const slicing::SlicingParameters& params
    );
    
    /**
     * @brief Process triangle intersections in parallel
     */
    std::vector<std::vector<geometry::LineSegment2D>> process_intersections_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        size_t triangles_per_chunk = 1000
    );
    
    /**
     * @brief Get current performance statistics
     */
    ParallelStats get_stats() const;
    
    /**
     * @brief Get optimal thread count for current system
     */
    static size_t get_optimal_thread_count();
    
    /**
     * @brief Update configuration (requires reinitialization)
     */
    void update_config(const ThreadPoolConfig& new_config);
    
    /**
     * @brief Check if thread pool is active
     */
    bool is_active() const { return running_.load(); }
    
    /**
     * @brief Get current thread utilization
     */
    double get_thread_utilization() const;

private:
    // Configuration and state
    ThreadPoolConfig config_;
    std::atomic<bool> running_{false};
    std::atomic<bool> shutdown_requested_{false};
    
    // Thread management
    std::vector<std::thread> worker_threads_;
    std::atomic<size_t> active_threads_{0};
    std::atomic<size_t> idle_threads_{0};
    
    // Work queue
    std::queue<std::function<void()>> work_queue_;
    std::mutex queue_mutex_;
    std::condition_variable work_available_;
    std::condition_variable work_complete_;
    
    // Load balancing
    std::vector<std::atomic<size_t>> thread_work_counts_;
    std::vector<std::atomic<double>> thread_processing_times_;
    std::mutex load_balance_mutex_;
    
    // Statistics
    mutable std::mutex stats_mutex_;
    ParallelStats current_stats_;
    
    // Memory management
    struct MemoryPool {
        std::mutex mutex;
        std::vector<std::unique_ptr<uint8_t[]>> available_blocks;
        size_t block_size;
        size_t max_blocks;
        size_t allocations;
        size_t deallocations;
    };
    std::unordered_map<size_t, MemoryPool> memory_pools_;
    
    // Worker thread functions
    void worker_thread_main(size_t thread_id);
    void adaptive_thread_controller();
    
    // Work distribution
    size_t calculate_optimal_chunk_size(size_t total_work, size_t work_complexity);
    void balance_work_load();
    size_t select_best_thread_for_work(size_t estimated_complexity);
    
    // Performance monitoring
    void update_thread_utilization();
    void update_performance_stats();
    void monitor_cpu_utilization();
    
    // Memory management
    void* allocate_from_pool(size_t size);
    void deallocate_to_pool(void* ptr, size_t size);
    void cleanup_memory_pools();
    
    // System optimization
    void set_thread_affinity(std::thread& thread, size_t thread_id);
    void optimize_thread_priority(std::thread& thread);
    void enable_cpu_optimizations();
};

/**
 * @brief Parallel Layer Processing Utilities
 */
namespace parallel_utils {

/**
 * @brief Partition mesh triangles for parallel processing
 */
std::vector<std::vector<geometry::Triangle>> partition_triangles(
    const geometry::Mesh& mesh,
    size_t num_partitions,
    bool spatial_partitioning = true
);

/**
 * @brief Estimate processing complexity for work item
 */
size_t estimate_triangle_complexity(const geometry::Triangle& triangle);

/**
 * @brief Merge parallel processing results
 */
template<typename ResultType>
std::vector<ResultType> merge_parallel_results(
    const std::vector<std::vector<ResultType>>& partial_results
);

/**
 * @brief Calculate optimal threading strategy for given hardware
 */
ThreadPoolConfig calculate_optimal_config();

/**
 * @brief Benchmark threading performance
 */
struct ThreadingBenchmarkResult {
    size_t thread_count;
    double processing_time_ms;
    double speedup_factor;
    double efficiency_percentage;
    double cpu_utilization_achieved;
};

std::vector<ThreadingBenchmarkResult> benchmark_threading_performance(
    const geometry::Mesh& test_mesh,
    size_t max_threads_to_test = 0
);

} // namespace parallel_utils

/**
 * @brief SIMD-optimized operations for parallel processing
 */
namespace simd_ops {

/**
 * @brief Vectorized triangle-plane intersection
 */
void intersect_triangles_vectorized(
    const std::vector<geometry::Triangle>& triangles,
    double plane_z,
    std::vector<geometry::LineSegment2D>& results
);

/**
 * @brief Vectorized distance calculations
 */
void calculate_distances_vectorized(
    const std::vector<geometry::Point3D>& points1,
    const std::vector<geometry::Point3D>& points2,
    std::vector<double>& distances
);

/**
 * @brief Check SIMD support availability
 */
struct SIMDSupport {
    bool sse2_available = false;
    bool sse4_available = false;
    bool avx_available = false;
    bool avx2_available = false;
    bool avx512_available = false;
};

SIMDSupport detect_simd_support();

/**
 * @brief Enable optimal SIMD instructions for current CPU
 */
void enable_optimal_simd();

} // namespace simd_ops

// Template implementations

template<typename Function, typename InputType>
auto SlicingThreadPool::submit_work(Function&& work_function, InputType&& input_data, size_t estimated_complexity)
    -> std::future<std::invoke_result_t<Function, InputType>> {
    
    using ResultType = std::invoke_result_t<Function, InputType>;
    
    auto task_promise = std::make_shared<std::promise<ResultType>>();
    auto future_result = task_promise->get_future();
    
    // Create work item
    auto work_item = [work_function = std::forward<Function>(work_function),
                      input_data = std::forward<InputType>(input_data),
                      task_promise]() mutable {
        try {
            if constexpr (std::is_void_v<ResultType>) {
                work_function(input_data);
                task_promise->set_value();
            } else {
                auto result = work_function(input_data);
                task_promise->set_value(result);
            }
        } catch (...) {
            task_promise->set_exception(std::current_exception());
        }
    };
    
    // Submit to queue
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        work_queue_.emplace(std::move(work_item));
    }
    work_available_.notify_one();
    
    return future_result;
}

template<typename Function, typename InputType>
auto SlicingThreadPool::process_batch(const std::vector<InputType>& work_items, Function&& work_function)
    -> std::vector<std::invoke_result_t<Function, InputType>> {
    
    using ResultType = std::invoke_result_t<Function, InputType>;
    std::vector<std::future<ResultType>> futures;
    
    // Submit all work items
    for (const auto& item : work_items) {
        futures.push_back(submit_work(work_function, item));
    }
    
    // Collect results
    std::vector<ResultType> results;
    results.reserve(work_items.size());
    
    for (auto& future : futures) {
        if constexpr (std::is_void_v<ResultType>) {
            future.wait();
        } else {
            results.push_back(future.get());
        }
    }
    
    return results;
}

} // namespace threading
} // namespace turbo_snail