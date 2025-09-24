/**
 * @file parallel_processing.hpp
 * @brief High-performance multi-threading system for TurboSnail
 *
 * This module provides efficient parallel processing capabilities for mesh operations,
 * slicing algorithms, and compute-intensive tasks using modern C++ threading.
 */

#pragma once

#include <memory>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <future>
#include <functional>
#include <chrono>
#include <unordered_map>
#include <type_traits>
#include <concurrent_queue.h>
#include <thread_pool.h>

namespace turbo_snail {
namespace threading {

/**
 * @brief Task priority levels
 */
enum class TaskPriority {
    LOW,       // Background tasks, cleanup
    NORMAL,    // Standard processing tasks
    HIGH,      // User-initiated tasks
    CRITICAL   // Time-sensitive operations
};

/**
 * @brief Task types for specialized processing
 */
enum class TaskType {
    MESH_LOADING,
    MESH_PROCESSING,
    SLICING,
    INFILL_GENERATION,
    PERIMETER_GENERATION,
    GCODE_GENERATION,
    GPU_COMPUTE,
    IO_OPERATIONS,
    UI_UPDATE,
    UNKNOWN
};

/**
 * @brief Thread affinity policies
 */
enum class ThreadAffinity {
    NONE,       // No specific affinity
    PERFORMANCE, // Favor performance cores
    EFFICIENCY, // Favor efficiency cores
    MIXED       // Balanced distribution
};

/**
 * @brief Task statistics and performance metrics
 */
struct TaskStats {
    std::chrono::steady_clock::time_point submit_time;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point completion_time;
    std::chrono::microseconds execution_time;
    std::chrono::microseconds wait_time;
    size_t memory_used;
    bool completed_successfully;
    std::string error_message;

    TaskStats() : execution_time(0), wait_time(0), memory_used(0),
                  completed_successfully(false) {}
};

/**
 * @brief Thread pool configuration
 */
struct ThreadPoolConfig {
    size_t min_threads;
    size_t max_threads;
    size_t thread_queue_size;
    ThreadAffinity affinity_policy;
    bool enable_work_stealing;
    bool enable_priority_scheduling;
    size_t memory_per_thread_mb;
    std::chrono::milliseconds thread_timeout;

    ThreadPoolConfig() : min_threads(2), max_threads(std::thread::hardware_concurrency()),
                        thread_queue_size(100), affinity_policy(ThreadAffinity::MIXED),
                        enable_work_stealing(true), enable_priority_scheduling(true),
                        memory_per_thread_mb(256), thread_timeout(std::chrono::milliseconds(5000)) {}
};

/**
 * @brief Task wrapper with metadata
 */
struct Task {
    std::function<void()> function;
    TaskPriority priority;
    TaskType type;
    std::string name;
    std::promise<void> promise;
    std::shared_ptr<TaskStats> stats;
    std::chrono::steady_clock::time_point deadline;
    bool cancellable;

    Task(std::function<void()> func, TaskPriority pri = TaskPriority::NORMAL,
         TaskType t = TaskType::UNKNOWN, std::string n = "")
        : function(std::move(func)), priority(pri), type(t), name(std::move(n)),
          stats(std::make_shared<TaskStats>()), cancellable(true) {
        stats->submit_time = std::chrono::steady_clock::now();
    }

    // Comparator for priority queue
    bool operator<(const Task& other) const {
        return priority < other.priority;
    }
};

/**
 * @brief High-performance thread pool with work stealing
 */
class ThreadPool {
public:
    ThreadPool(const ThreadPoolConfig& config = ThreadPoolConfig());
    ~ThreadPool();

    // Task submission
    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    template<typename F, typename... Args>
    auto submit_priority(TaskPriority priority, TaskType type, const std::string& name,
                        F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    // Batch task submission
    template<typename F, typename Iterator>
    void submit_batch(Iterator begin, Iterator end, F&& f);

    // Thread pool management
    void start();
    void stop();
    void resize(size_t new_size);
    void set_affinity_policy(ThreadAffinity policy);

    // Performance monitoring
    size_t get_active_thread_count() const;
    size_t get_pending_task_count() const;
    size_t get_completed_task_count() const;
    double get_average_queue_time() const;
    double get_average_execution_time() const;
    std::vector<std::shared_ptr<TaskStats>> get_recent_task_stats() const;

    // Configuration
    void set_thread_timeout(std::chrono::milliseconds timeout);
    void enable_work_stealing(bool enable);
    void enable_priority_scheduling(bool enable);

private:
    ThreadPoolConfig config_;
    std::vector<std::thread> workers_;
    std::priority_queue<Task> task_queue_;
    std::mutex queue_mutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_flag_;
    std::atomic<size_t> active_threads_;

    // Performance tracking
    mutable std::mutex stats_mutex_;
    std::vector<std::shared_ptr<TaskStats>> completed_tasks_;
    std::atomic<size_t> total_tasks_completed_;

    // Work stealing
    std::vector<std::queue<Task>> local_queues_;
    std::mutex local_queues_mutex_;

    // Thread management
    void worker_thread(size_t thread_id);
    void set_thread_affinity(size_t thread_id);
    void worker_loop(size_t thread_id);

    // Task processing
    Task get_next_task(size_t thread_id);
    void execute_task(Task& task);
    void complete_task(Task& task, bool success, const std::string& error = "");

    // Work stealing
    bool steal_work(size_t thread_id, Task& task);
    void distribute_work();

    // Utility functions
    bool should_stop_thread() const;
    void update_thread_count();
};

/**
 * @brief Parallel mesh processing system
 */
class ParallelMeshProcessor {
public:
    ParallelMeshProcessor(ThreadPool& thread_pool);
    ~ParallelMeshProcessor();

    // Parallel mesh operations
    template<typename MeshType>
    std::future<MeshType> optimize_mesh_async(MeshType mesh);

    template<typename MeshType>
    std::future<MeshType> validate_mesh_async(MeshType mesh);

    template<typename MeshType>
    std::future<MeshType> repair_mesh_async(MeshType mesh);

    template<typename MeshType>
    std::future<std::vector<float>> calculate_normals_async(const MeshType& mesh);

    template<typename MeshType>
    std::future<std::vector<int>> find_connected_components_async(const MeshType& mesh);

    // Batch processing
    template<typename MeshType>
    std::vector<std::future<MeshType>> process_mesh_batch_async(
        std::vector<MeshType> meshes, std::function<MeshType(MeshType)> processor);

    template<typename MeshType>
    std::future<std::vector<MeshType>> process_mesh_batch_parallel(
        std::vector<MeshType> meshes, std::function<MeshType(MeshType)> processor);

private:
    ThreadPool& thread_pool_;

    // Processing parameters
    size_t batch_size_;
    size_t max_parallel_tasks_;
    std::chrono::milliseconds timeout_;

    // Statistics
    std::atomic<size_t> meshes_processed_;
    std::atomic<size_t> processing_time_ms_;
};

/**
 * @brief Parallel slicing engine
 */
class ParallelSlicingEngine {
public:
    ParallelSlicingEngine(ThreadPool& thread_pool);
    ~ParallelSlicingEngine();

    // Parallel slicing operations
    template<typename MeshType, typename SliceParams>
    std::future<std::vector<typename SliceParams::LayerType>> slice_mesh_async(
        const MeshType& mesh, const SliceParams& params);

    template<typename MeshType, typename SliceParams>
    std::future<std::vector<typename SliceParams::LayerType>> slice_mesh_parallel(
        const MeshType& mesh, const SliceParams& params);

    // Layer parallel processing
    template<typename LayerType>
    std::future<std::vector<LayerType>> generate_perimeters_async(
        const std::vector<LayerType>& layers, int perimeter_count, float nozzle_diameter);

    template<typename LayerType>
    std::future<std::vector<LayerType>> generate_infill_async(
        const std::vector<LayerType>& layers, float infill_density, float nozzle_diameter);

    template<typename LayerType>
    std::future<std::vector<LayerType>> optimize_layer_paths_async(
        const std::vector<LayerType>& layers);

private:
    ThreadPool& thread_pool_;

    // Slicing parameters
    size_t layers_per_task_;
    size_t max_concurrent_layers_;
    bool enable_gpu_offload_;

    // Performance optimization
    std::vector<std::thread> io_workers_;
    std::mutex io_mutex_;

    // Slicing algorithms
    template<typename MeshType, typename SliceParams>
    std::vector<typename SliceParams::LayerType> slice_mesh_internal(
        const MeshType& mesh, const SliceParams& params);

    template<typename LayerType>
    std::vector<LayerType> process_layers_parallel(
        const std::vector<LayerType>& layers,
        std::function<LayerType(LayerType)> processor,
        size_t batch_size = 1);
};

/**
 * @brief Parallel G-code generation
 */
class ParallelGCodeGenerator {
public:
    ParallelGCodeGenerator(ThreadPool& thread_pool);
    ~ParallelGCodeGenerator();

    // Parallel G-code generation
    template<typename SliceResult>
    std::future<std::string> generate_gcode_async(const SliceResult& slice_result);

    template<typename SliceResult>
    std::future<std::string> generate_gcode_parallel(const SliceResult& slice_result);

    // Layer-by-layer generation
    template<typename LayerType>
    std::future<std::string> generate_layer_gcode_async(const LayerType& layer, int layer_index);

    template<typename LayerType>
    std::future<std::vector<std::string>> generate_gcode_batch_async(
        const std::vector<LayerType>& layers);

private:
    ThreadPool& thread_pool_;

    // Generation parameters
    size_t layers_per_task_;
    bool enable_optimization_;
    bool enable_compression_;

    // G-code generation
    template<typename LayerType>
    std::string generate_layer_gcode_internal(const LayerType& layer, int layer_index);

    template<typename SliceResult>
    std::string generate_gcode_internal(const SliceResult& slice_result);
};

/**
 * @brief Load balancer for optimal resource utilization
 */
class LoadBalancer {
public:
    LoadBalancer(ThreadPool& thread_pool);
    ~LoadBalancer();

    // Resource allocation
    void allocate_resources(const std::string& task_type, size_t resource_units);
    void release_resources(const std::string& task_type, size_t resource_units);
    size_t get_available_resources(const std::string& task_type) const;

    // Load balancing strategies
    void set_balancing_strategy(const std::string& strategy);
    void set_weight_factors(const std::unordered_map<std::string, float>& weights);
    void update_system_load();

    // Monitoring
    std::unordered_map<std::string, float> get_system_load() const;
    std::unordered_map<std::string, size_t> get_resource_usage() const;
    double get_system_efficiency() const;

private:
    ThreadPool& thread_pool_;

    // Resource management
    std::unordered_map<std::string, size_t> total_resources_;
    std::unordered_map<std::string, size_t> used_resources_;
    std::mutex resource_mutex_;

    // Load balancing
    std::string balancing_strategy_;
    std::unordered_map<std::string, float> weight_factors_;
    std::unordered_map<std::string, float> current_load_;

    // Monitoring
    mutable std::mutex stats_mutex_;
    std::chrono::steady_clock::time_point last_update_;

    // Balancing algorithms
    void round_robin_balancing();
    void weighted_balancing();
    void adaptive_balancing();
    void least_loaded_balancing();

    // Utility functions
    void update_load_statistics();
    void rebalance_resources();
    float calculate_task_priority(const std::string& task_type) const;
};

/**
 * @brief Performance monitoring and profiling
 */
class PerformanceMonitor {
public:
    PerformanceMonitor();
    ~PerformanceMonitor();

    // Profiling
    void start_profiling(const std::string& section);
    void end_profiling(const std::string& section);
    std::chrono::microseconds get_profile_time(const std::string& section) const;

    // Statistics
    void record_task_completion(const std::shared_ptr<TaskStats>& stats);
    std::vector<std::shared_ptr<TaskStats>> get_task_history(size_t limit = 100) const;
    std::unordered_map<std::string, double> get_average_times_by_type() const;

    // System monitoring
    void update_system_metrics();
    std::unordered_map<std::string, float> get_system_metrics() const;
    float get_cpu_utilization() const;
    float get_memory_utilization() const;
    float get_gpu_utilization() const;

    // Performance analysis
    std::vector<std::string> get_performance_recommendations() const;
    std::string generate_performance_report() const;

private:
    mutable std::mutex profile_mutex_;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> profile_starts_;
    std::unordered_map<std::string, std::chrono::microseconds> profile_times_;

    mutable std::mutex stats_mutex_;
    std::vector<std::shared_ptr<TaskStats>> task_history_;

    // System metrics
    mutable std::mutex metrics_mutex_;
    std::unordered_map<std::string, float> system_metrics_;
    std::chrono::steady_clock::time_point last_metrics_update_;

    // Performance analysis
    std::unordered_map<std::string, std::vector<std::chrono::microseconds>> type_times_;

    // Utility functions
    void cleanup_old_stats();
    void analyze_performance_patterns();
    void update_cpu_metrics();
    void update_memory_metrics();
    void update_gpu_metrics();
};

/**
 * @brief Global threading system instance
 */
extern ThreadPool g_thread_pool;
extern PerformanceMonitor g_performance_monitor;

/**
 * @brief Initialization and cleanup
 */
bool initialize_threading_system(const ThreadPoolConfig& config = ThreadPoolConfig());
void shutdown_threading_system();

/**
 * @brief Convenience functions for common operations
 */
template<typename F, typename... Args>
auto submit_task(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    return g_thread_pool.submit(std::forward<F>(f), std::forward<Args>(args)...);
}

template<typename F, typename... Args>
auto submit_priority_task(TaskPriority priority, TaskType type, const std::string& name,
                         F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    return g_thread_pool.submit_priority(priority, type, name, std::forward<F>(f), std::forward<Args>(args)...);
}

// Template implementations
template<typename F, typename... Args>
auto ThreadPool::submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    return submit_priority(TaskPriority::NORMAL, TaskType::UNKNOWN, "", std::forward<F>(f), std::forward<Args>(args)...);
}

template<typename F, typename... Args>
auto ThreadPool::submit_priority(TaskPriority priority, TaskType type, const std::string& name,
                                F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using result_type = typename std::result_of<F(Args...)>::type;

    auto task = std::make_shared<std::packaged_task<result_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    auto future = task->get_future();

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        task_queue_.emplace([task]() { (*task)(); }, priority, type, name);
    }

    condition_.notify_one();
    return future;
}

} // namespace threading
} // namespace turbo_snail