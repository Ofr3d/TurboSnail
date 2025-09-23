/**
 * @file gpu_async_processor.hpp
 * @brief Asynchronous GPU/CPU processing system for TurboSnail
 *
 * Comprehensive async processing framework including:
 * - Parallel GPU and CPU task execution
 * - Work stealing and load balancing
 * - Task prioritization and scheduling
 * - Progress monitoring and cancellation
 */

#pragma once

#include "gpu_slice_engine_integration.hpp"
#include "gpu_geometry_integration.hpp"
#include "gpu_memory_manager.hpp"
#include "gpu_performance_monitoring.hpp"
#include "../utils/logging.hpp"
#include <memory>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <future>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace gpu_async {

/**
 * @brief Task execution device
 */
enum class ExecutionDevice {
    GPU,            // Execute on GPU
    CPU,            // Execute on CPU
    HYBRID,         // Execute on both GPU and CPU
    AUTO            // Automatically choose best device
};

/**
 * @brief Task priority levels
 */
enum class TaskPriority {
    LOW = 0,        // Low priority tasks
    NORMAL = 1,     // Normal priority tasks
    HIGH = 2,       // High priority tasks
    CRITICAL = 3    // Critical tasks (immediate execution)
};

/**
 * @brief Task status
 */
enum class TaskStatus {
    PENDING,        // Task is waiting to be executed
    RUNNING,        // Task is currently running
    COMPLETED,      // Task completed successfully
    FAILED,         // Task failed
    CANCELLED,      // Task was cancelled
    TIMEOUT         // Task timed out
};

/**
 * @brief Task type
 */
enum class TaskType {
    MESH_PROCESSING,    // Mesh optimization and repair
    SLICING,            // Mesh slicing operations
    GEOMETRY_QUERY,     // Geometry queries and intersections
    SUPPORT_GENERATION, // Support structure generation
    INFILL_GENERATION,  // Infill pattern generation
    PERIMETER_GENERATION, // Perimeter generation
    MEMORY_MANAGEMENT,  // Memory management tasks
    CACHE_UPDATE        // Cache update tasks
};

/**
 * @brief Task execution result
 */
struct TaskResult {
    bool success = false;
    std::string error_message;
    double execution_time_ms = 0.0;
    size_t memory_used_mb = 0;
    ExecutionDevice device_used = ExecutionDevice::AUTO;
    TaskStatus status = TaskStatus::PENDING;
    std::chrono::steady_clock::time_point completion_time;

    TaskResult() = default;
    TaskResult(bool s, const std::string& error = "", double time = 0.0)
        : success(s), error_message(error), execution_time_ms(time),
          completion_time(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Asynchronous task base class
 */
class AsyncTask {
public:
    virtual ~AsyncTask() = default;

    // Task execution
    virtual TaskResult execute_gpu() = 0;
    virtual TaskResult execute_cpu() = 0;
    virtual TaskResult execute_hybrid() = 0;

    // Task information
    virtual std::string get_name() const = 0;
    virtual TaskType get_type() const = 0;
    virtual size_t estimate_workload() const = 0;
    virtual bool can_cancel() const = 0;
    virtual void cancel() = 0;
    virtual double get_progress() const = 0;

    // Task configuration
    void set_priority(TaskPriority priority) { priority_ = priority; }
    TaskPriority get_priority() const { return priority_; }

    void set_preferred_device(ExecutionDevice device) { preferred_device_ = device; }
    ExecutionDevice get_preferred_device() const { return preferred_device_; }

    void set_timeout_ms(double timeout_ms) { timeout_ms_ = timeout_ms; }
    double get_timeout_ms() const { return timeout_ms_; }

    // Task state
    TaskStatus get_status() const { return status_; }
    bool is_completed() const { return status_ == TaskStatus::COMPLETED; }
    bool is_failed() const { return status_ == TaskStatus::FAILED; }
    bool is_cancelled() const { return status_ == TaskStatus::CANCELLED; }

    void set_id(uint64_t id) { task_id_ = id; }
    uint64_t get_id() const { return task_id_; }

    void set_result(const TaskResult& result) { result_ = result; }
    const TaskResult& get_result() const { return result_; }

protected:
    uint64_t task_id_ = 0;
    TaskPriority priority_ = TaskPriority::NORMAL;
    ExecutionDevice preferred_device_ = ExecutionDevice::AUTO;
    TaskStatus status_ = TaskStatus::PENDING;
    double timeout_ms_ = 0.0;
    TaskResult result_;
    std::atomic<bool> cancelled_{false};
};

/**
 * @brief Mesh processing async task
 */
class MeshProcessingTask : public AsyncTask {
public:
    MeshProcessingTask(const geometry::Mesh& mesh, const std::string& operation);
    TaskResult execute_gpu() override;
    TaskResult execute_cpu() override;
    TaskResult execute_hybrid() override;
    std::string get_name() const override;
    TaskType get_type() const override;
    size_t estimate_workload() const override;
    bool can_cancel() const override;
    void cancel() override;
    double get_progress() const override;

private:
    geometry::Mesh mesh_;
    std::string operation_;
    std::atomic<double> progress_{0.0};
    geometry::Mesh result_mesh_;
};

/**
 * @brief Slicing async task
 */
class SlicingTask : public AsyncTask {
public:
    SlicingTask(const geometry::Mesh& mesh, const config::PrintConfig& config);
    TaskResult execute_gpu() override;
    TaskResult execute_cpu() override;
    TaskResult execute_hybrid() override;
    std::string get_name() const override;
    TaskType get_type() const override;
    size_t estimate_workload() const override;
    bool can_cancel() const override;
    void cancel() override;
    double get_progress() const override;

    const engine::SliceResult& get_slice_result() const { return slice_result_; }

private:
    geometry::Mesh mesh_;
    config::PrintConfig config_;
    std::atomic<double> progress_{0.0};
    engine::SliceResult slice_result_;
};

/**
 * @brief Geometry query async task
 */
class GeometryQueryTask : public AsyncTask {
public:
    GeometryQueryTask(const geometry::Ray& ray, const geometry::Mesh& mesh);
    TaskResult execute_gpu() override;
    TaskResult execute_cpu() override;
    TaskResult execute_hybrid() override;
    std::string get_name() const override;
    TaskType get_type() const override;
    size_t estimate_workload() const override;
    bool can_cancel() const override;
    void cancel() override;
    double get_progress() const override;

    const geometry::RayMeshIntersection& get_result() const { return intersection_result_; }

private:
    geometry::Ray ray_;
    geometry::Mesh mesh_;
    std::atomic<double> progress_{0.0};
    geometry::RayMeshIntersection intersection_result_;
};

/**
 * @brief Support generation async task
 */
class SupportGenerationTask : public AsyncTask {
public:
    SupportGenerationTask(const geometry::Mesh& mesh, const config::PrintConfig& config);
    TaskResult execute_gpu() override;
    TaskResult execute_cpu() override;
    TaskResult execute_hybrid() override;
    std::string get_name() const override;
    TaskType get_type() const override;
    size_t estimate_workload() const override;
    bool can_cancel() const override;
    void cancel() override;
    double get_progress() const override;

    const std::vector<geometry::Point3D>& get_support_points() const { return support_points_; }

private:
    geometry::Mesh mesh_;
    config::PrintConfig config_;
    std::atomic<double> progress_{0.0};
    std::vector<geometry::Point3D> support_points_;
};

/**
 * @brief Async processor configuration
 */
struct AsyncProcessorConfig {
    // Thread configuration
    int gpu_worker_threads = 2;        // Number of GPU worker threads
    int cpu_worker_threads = 4;        // Number of CPU worker threads
    int max_concurrent_tasks = 10;     // Maximum concurrent tasks

    // Task scheduling
    bool enable_work_stealing = true;   // Enable work stealing between workers
    bool enable_priority_scheduling = true; // Enable priority-based scheduling
    bool enable_load_balancing = true;   // Enable automatic load balancing
    double load_balance_threshold = 0.8; // Load balance threshold

    // Performance optimization
    bool enable_task_caching = true;    // Cache task results
    int max_cache_entries = 100;        // Maximum cache entries
    double cache_ttl_minutes = 30.0;   // Cache time-to-live in minutes

    // Resource management
    size_t max_memory_usage_mb = 2048;  // Maximum memory usage
    bool enable_memory_monitoring = true; // Enable memory monitoring
    double memory_cleanup_threshold = 0.9; // Memory cleanup threshold

    // Timeouts and cancellation
    double default_timeout_ms = 30000.0; // Default task timeout (30 seconds)
    bool enable_timeout_cancellation = true; // Cancel tasks on timeout
    double progress_update_interval_ms = 100.0; // Progress update interval

    AsyncProcessorConfig() = default;
};

/**
 * @brief Worker pool statistics
 */
struct WorkerPoolStats {
    // GPU workers
    int active_gpu_workers = 0;
    int total_gpu_workers = 0;
    double gpu_utilization = 0.0;
    size_t gpu_tasks_completed = 0;
    double gpu_average_task_time = 0.0;

    // CPU workers
    int active_cpu_workers = 0;
    int total_cpu_workers = 0;
    double cpu_utilization = 0.0;
    size_t cpu_tasks_completed = 0;
    double cpu_average_task_time = 0.0;

    // Overall statistics
    size_t total_tasks_submitted = 0;
    size_t total_tasks_completed = 0;
    size_t total_tasks_failed = 0;
    size_t total_tasks_cancelled = 0;
    double average_queue_time = 0.0;
    double average_execution_time = 0.0;

    WorkerPoolStats() = default;
};

/**
 * @brief Comprehensive asynchronous GPU/CPU processor
 */
class GPUAsyncProcessor {
public:
    explicit GPUAsyncProcessor(const AsyncProcessorConfig& config = AsyncProcessorConfig());
    ~GPUAsyncProcessor();

    // Initialization and control
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Task submission
    std::future<TaskResult> submit_task(std::unique_ptr<AsyncTask> task);
    std::future<TaskResult> submit_mesh_processing(
        const geometry::Mesh& mesh,
        const std::string& operation,
        TaskPriority priority = TaskPriority::NORMAL
    );
    std::future<TaskResult> submit_slicing(
        const geometry::Mesh& mesh,
        const config::PrintConfig& config,
        TaskPriority priority = TaskPriority::NORMAL
    );
    std::future<TaskResult> submit_geometry_query(
        const geometry::Ray& ray,
        const geometry::Mesh& mesh,
        TaskPriority priority = TaskPriority::NORMAL
    );
    std::future<TaskResult> submit_support_generation(
        const geometry::Mesh& mesh,
        const config::PrintConfig& config,
        TaskPriority priority = TaskPriority::NORMAL
    );

    // Task management
    bool cancel_task(uint64_t task_id);
    bool cancel_all_tasks();
    TaskStatus get_task_status(uint64_t task_id) const;
    double get_task_progress(uint64_t task_id) const;
    std::vector<uint64_t> get_active_tasks() const;

    // Progress monitoring
    void set_progress_callback(std::function<void(uint64_t, double)> callback);
    void set_completion_callback(std::function<void(uint64_t, const TaskResult&)> callback);

    // Configuration
    void set_config(const AsyncProcessorConfig& config);
    const AsyncProcessorConfig& get_config() const;
    void update_worker_counts(int gpu_workers, int cpu_workers);

    // Statistics and monitoring
    const WorkerPoolStats& get_stats() const;
    std::string generate_performance_report() const;
    void reset_statistics();

    // Load balancing
    void enable_load_balancing(bool enable);
    bool is_load_balancing_enabled() const;
    void set_load_balance_threshold(double threshold);

    // Resource management
    void set_memory_limit(size_t memory_mb);
    size_t get_memory_limit() const;
    size_t get_current_memory_usage() const;
    void enable_memory_monitoring(bool enable);

    // Cache management
    void enable_task_caching(bool enable);
    void set_cache_size(int max_entries);
    void clear_cache();
    size_t get_cache_size() const;

    // Priority management
    void enable_priority_scheduling(bool enable);
    void set_task_priority(uint64_t task_id, TaskPriority priority);

    // Batch operations
    std::vector<std::future<TaskResult>> submit_batch_tasks(
        std::vector<std::unique_ptr<AsyncTask>> tasks
    );
    bool wait_for_all_tasks(double timeout_ms = 0.0);
    bool wait_for_tasks(const std::vector<uint64_t>& task_ids, double timeout_ms = 0.0);

private:
    // Task scheduling
    struct TaskQueueEntry {
        std::unique_ptr<AsyncTask> task;
        std::chrono::steady_clock::time_point submit_time;
        std::promise<TaskResult> promise;
        std::shared_ptr<std::future<TaskResult>> future;

        TaskQueueEntry(std::unique_ptr<AsyncTask> t)
            : task(std::move(t)), submit_time(std::chrono::steady_clock::now()) {}
    };

    // Priority queue comparator
    struct TaskComparator {
        bool operator()(const TaskQueueEntry* a, const TaskQueueEntry* b) const {
            return a->task->get_priority() < b->task->get_priority();
        }
    };

    // Worker thread management
    void setup_worker_threads();
    void gpu_worker_function(int worker_id);
    void cpu_worker_function(int worker_id);
    void stop_worker_threads();

    // Task execution
    TaskResult execute_task(std::unique_ptr<AsyncTask> task);
    ExecutionDevice determine_execution_device(const AsyncTask& task) const;
    bool should_execute_on_gpu(const AsyncTask& task) const;
    bool should_execute_on_cpu(const AsyncTask& task) const;

    // Work stealing
    AsyncTask* steal_task(ExecutionDevice device);
    void balance_workload();

    // Progress monitoring
    void update_task_progress(uint64_t task_id, double progress);
    void notify_task_completion(uint64_t task_id, const TaskResult& result);

    // Cache management
    std::string generate_cache_key(const AsyncTask& task) const;
    TaskResult* get_cached_result(const std::string& key) const;
    void cache_result(const std::string& key, const TaskResult& result);
    void cleanup_expired_cache_entries();

    // Resource monitoring
    void monitor_memory_usage();
    void enforce_memory_limits();
    void check_task_timeouts();

    // Statistics tracking
    void update_task_statistics(const TaskResult& result, ExecutionDevice device);
    void update_worker_utilization();

    // Configuration and state
    AsyncProcessorConfig config_;
    bool initialized_ = false;
    std::atomic<bool> shutdown_requested_{false};

    // Task queues
    mutable std::mutex queue_mutex_;
    std::priority_queue<TaskQueueEntry*, std::vector<TaskQueueEntry*>, TaskComparator> task_queue_;
    std::unordered_map<uint64_t, TaskQueueEntry*> active_tasks_;
    std::queue<TaskQueueEntry*> pending_tasks_;

    // Worker threads
    std::vector<std::thread> gpu_workers_;
    std::vector<std::thread> cpu_workers_;
    std::atomic<int> active_gpu_workers_{0};
    std::atomic<int> active_cpu_workers_{0};

    // Task ID generation
    std::atomic<uint64_t> next_task_id_{1};

    // Callbacks
    std::function<void(uint64_t, double)> progress_callback_;
    std::function<void(uint64_t, const TaskResult&)> completion_callback_;

    // Statistics
    mutable std::mutex stats_mutex_;
    WorkerPoolStats worker_stats_;
    std::chrono::steady_clock::time_point last_stats_update_;

    // Cache system
    struct CacheEntry {
        TaskResult result;
        std::chrono::steady_clock::time_point cache_time;
        uint32_t access_count = 0;
    };

    mutable std::mutex cache_mutex_;
    std::unordered_map<std::string, CacheEntry> task_cache_;
    size_t current_cache_size_ = 0;

    // Memory monitoring
    std::unique_ptr<std::thread> memory_monitor_thread_;
    std::atomic<bool> memory_monitor_active_{false};
    size_t current_memory_usage_ = 0;

    // Utility functions
    void execute_task_queue();
    void cleanup_completed_tasks();
    void log_task_submission(const AsyncTask& task);
    void log_task_completion(const AsyncTask& task, const TaskResult& result);
    std::string task_type_to_string(TaskType type) const;
    std::string execution_device_to_string(ExecutionDevice device) const;
};

/**
 * @brief Factory functions for common async processor configurations
 */
AsyncProcessorConfig create_balanced_async_config();
AsyncProcessorConfig create_gpu_focused_async_config();
AsyncProcessorConfig create_cpu_focused_async_config();
AsyncProcessorConfig create_memory_optimized_async_config();

/**
 * @brief Async processing utility functions
 */
namespace async_utils {

// Task batching
std::vector<std::unique_ptr<AsyncTask>> create_mesh_processing_batch(
    const std::vector<geometry::Mesh>& meshes,
    const std::string& operation
);
std::vector<std::unique_ptr<AsyncTask>> create_slicing_batch(
    const geometry::Mesh& mesh,
    const std::vector<config::PrintConfig>& configs
);

// Progress tracking
struct ProgressTracker {
    std::vector<uint64_t> task_ids;
    std::function<void(double)> overall_progress_callback;
    std::atomic<double> overall_progress{0.0};
    std::atomic<int> completed_tasks{0};

    void add_task(uint64_t id);
    void update_task_progress(uint64_t id, double progress);
    void mark_task_completed(uint64_t id);
    double get_overall_progress() const;
};

// Performance analysis
struct AsyncPerformanceMetrics {
    double throughput_tasks_per_second = 0.0;
    double average_latency_ms = 0.0;
    double gpu_speedup_factor = 1.0;
    double cpu_utilization = 0.0;
    double gpu_utilization = 0.0;
    size_t cache_hit_rate = 0;
    size_t memory_efficiency = 100;
};

AsyncPerformanceMetrics analyze_async_performance(const GPUAsyncProcessor& processor);
std::vector<std::string> get_async_optimization_recommendations(const GPUAsyncProcessor& processor);

// Concurrency utilities
template<typename F>
auto run_async(GPUAsyncProcessor& processor, F&& function) -> std::future<decltype(function())>;

template<typename T>
std::vector<T> wait_for_all_futures(std::vector<std::future<T>>& futures);

} // namespace async_utils

/**
 * @brief Global async processor instance
 */
extern GPUAsyncProcessor* g_gpu_async_processor;

/**
 * @brief Convenience functions for global async processing
 */
void initialize_global_async_processor(const AsyncProcessorConfig& config = AsyncProcessorConfig());
void shutdown_global_async_processor();
GPUAsyncProcessor& get_async_processor();

} // namespace gpu_async
} // namespace turbo_snail

/**
 * @brief Convenience macros for async processing
 */
#define SUBMIT_ASYNC_TASK(processor, task) \
    processor.submit_task(std::make_unique<std::decay_t<decltype(task)>>(task))

#define SUBMIT_MESH_PROCESSING(processor, mesh, operation, priority) \
    processor.submit_mesh_processing(mesh, operation, priority)

#define SUBMIT_SLICING(processor, mesh, config, priority) \
    processor.submit_slicing(mesh, config, priority)