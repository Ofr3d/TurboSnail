/**
 * @file multi_gpu_scaling_system.hpp
 * @brief Advanced Multi-GPU Scaling System for TurboSnail
 *
 * High-performance multi-GPU processing system featuring:
 * - Intelligent workload distribution across multiple GPUs
 * - Dynamic load balancing and performance optimization
 * - GPU affinity and numa-aware scheduling
 * - Fault tolerance and graceful degradation
 * - Cross-GPU communication optimization
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <CL/cl.h>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU device information and capabilities
 */
struct GPUDeviceInfo {
    cl_device_id device_id;
    cl_context context;
    cl_command_queue command_queue;
    std::string device_name;
    cl_device_type device_type;
    cl_uint compute_units;
    cl_ulong global_memory;
    cl_ulong local_memory;
    cl_uint max_work_group_size;
    cl_uint max_clock_frequency;
    float performance_score;       // Normalized 0.0-1.0 performance rating
    float memory_bandwidth_gbps;  // Estimated memory bandwidth
    float compute_tflops;         // Estimated compute performance
    bool is_primary;              // Primary GPU for display/output
    bool is_available;            // Device availability status
    size_t numa_node;             // NUMA node affinity
    float thermal_power_watts;    // Thermal design power
    float current_utilization;    // Current utilization percentage
    float temperature_celsius;    // Current temperature
    std::string pci_bus_id;       // PCI bus identifier
};

/**
 * @brief Multi-GPU workload distribution strategy
 */
enum class DistributionStrategy {
    ROUND_ROBIN,           // Equal round-robin distribution
    PERFORMANCE_WEIGHTED,  // Weighted by performance capabilities
    MEMORY_AWARE,          // Based on available memory
    SPATIAL_PARTITIONING,  // Divide 3D space between GPUs
    HYBRID                 // Combination of strategies
};

/**
 * @brief GPU task status and performance tracking
 */
struct GPUTaskStatus {
    std::string task_id;
    int assigned_gpu_id;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    double execution_time_ms;
    size_t triangles_processed;
    size_t layers_processed;
    float progress_percentage;
    bool is_completed;
    bool is_failed;
    std::string error_message;
    float memory_usage_mb;
    float gpu_utilization;
};

/**
 * @brief Multi-GPU system performance metrics
 */
struct MultiGPUMetrics {
    size_t total_gpus;
    size_t active_gpus;
    double aggregate_throughput_m_triangles_sec;
    double aggregate_memory_bandwidth_gbps;
    double aggregate_compute_tflops;
    double load_balance_efficiency;  // 0.0-1.0 load balancing quality
    double communication_overhead_ms;
    double synchronization_overhead_ms;
    size_t total_tasks_completed;
    size_t total_tasks_failed;
    double average_task_time_ms;
    double min_task_time_ms;
    double max_task_time_ms;
    std::vector<float> gpu_utilizations;
    std::vector<float> memory_utilizations;
    std::vector<size_t> tasks_per_gpu;
};

/**
 * @brief Advanced Multi-GPU Scaling System
 */
class MultiGPUScalingSystem {
public:
    MultiGPUScalingSystem();
    ~MultiGPUScalingSystem();

    // System initialization and management
    bool initialize();
    void shutdown();
    bool is_initialized() const { return initialized_; }

    // GPU discovery and management
    bool discover_gpus();
    size_t get_gpu_count() const { return gpu_devices_.size(); }
    const GPUDeviceInfo& get_gpu_info(size_t gpu_id) const;
    std::vector<GPUDeviceInfo> get_all_gpu_info() const;

    // Workload distribution configuration
    void set_distribution_strategy(DistributionStrategy strategy);
    DistributionStrategy get_distribution_strategy() const { return distribution_strategy_; }

    // Multi-GPU task execution
    bool execute_multi_gpu_intersection(
        const std::vector<float>& triangle_data,
        const std::vector<float>& layer_heights,
        std::vector<std::vector<float>>& results,
        MultiGPUMetrics* metrics = nullptr
    );

    bool execute_batch_processing(
        const std::vector<std::vector<float>>& triangle_batches,
        const std::vector<std::vector<float>>& layer_batches,
        std::vector<std::vector<std::vector<float>>>& batch_results
    );

    // Performance optimization
    bool enable_dynamic_load_balancing(bool enable);
    bool enable_gpu_affinity_optimization(bool enable);
    bool enable_memory_migration(bool enable);
    bool enable_fault_tolerance(bool enable);

    // Advanced features
    bool setup_cross_gpu_communication();
    bool enable_peer_to_peer_memory_access();
    bool setup_unified_virtual_addressing();

    // Monitoring and profiling
    void start_performance_monitoring();
    void stop_performance_monitoring();
    const MultiGPUMetrics& get_performance_metrics() const { return metrics_; }

    // Resource management
    bool check_gpu_availability(size_t gpu_id);
    bool allocate_gpu_memory(size_t gpu_id, size_t size_mb);
    bool deallocate_gpu_memory(size_t gpu_id, size_t size_mb);
    size_t get_available_memory(size_t gpu_id) const;

    // Dynamic scaling
    bool add_gpu_dynamically(cl_device_id device);
    bool remove_gpu_dynamically(size_t gpu_id);
    bool reconfigure_on_gpu_failure();

    // Debug and diagnostics
    void enable_detailed_logging(bool enable);
    std::string generate_gpu_diagnostic_report() const;
    bool validate_gpu_synchronization() const;

    // Event handling
    void set_task_completion_callback(std::function<void(const GPUTaskStatus&)> callback);
    void set_error_callback(std::function<void(const std::string&, size_t)> callback);

private:
    // System state
    bool initialized_;
    bool monitoring_enabled_;
    bool dynamic_load_balancing_enabled_;
    bool gpu_affinity_enabled_;
    bool memory_migration_enabled_;
    bool fault_tolerance_enabled_;
    bool detailed_logging_enabled_;

    // GPU devices and contexts
    std::vector<GPUDeviceInfo> gpu_devices_;
    std::vector<cl_context> gpu_contexts_;
    std::vector<cl_command_queue> gpu_queues_;

    // Workload distribution
    DistributionStrategy distribution_strategy_;
    std::vector<size_t> workload_distribution_;
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_;

    // Task management
    std::unordered_map<std::string, GPUTaskStatus> active_tasks_;
    std::mutex tasks_mutex_;
    std::condition_variable tasks_condition_;

    // Performance monitoring
    MultiGPUMetrics metrics_;
    std::thread monitoring_thread_;
    std::chrono::steady_clock::time_point last_metrics_update_;

    // Memory management
    std::vector<size_t> allocated_memory_per_gpu_;
    std::vector<size_t> available_memory_per_gpu_;

    // Cross-GPU communication
    std::vector<std::vector<bool>> peer_to_peer_access_matrix_;
    bool unified_virtual_addressing_supported_;

    // Event callbacks
    std::function<void(const GPUTaskStatus&)> task_completion_callback_;
    std::function<void(const std::string&, size_t)> error_callback_;

    // Internal helper functions
    bool initialize_gpu_contexts();
    bool setup_gpu_command_queues();
    bool detect_peer_to_peer_capabilities();
    bool initialize_monitoring_system();

    // Workload distribution algorithms
    bool calculate_round_robin_distribution(size_t total_work, std::vector<size_t>& distribution);
    bool calculate_performance_weighted_distribution(size_t total_work, std::vector<size_t>& distribution);
    bool calculate_memory_aware_distribution(size_t total_work, size_t memory_per_task, std::vector<size_t>& distribution);
    bool calculate_spatial_partitioning_distribution(const std::vector<float>& triangle_data, std::vector<size_t>& distribution);

    // Task execution
    bool distribute_workload_across_gpus(
        const std::vector<float>& triangle_data,
        const std::vector<float>& layer_heights,
        std::vector<std::vector<float>>& partial_results
    );

    bool execute_gpu_task(
        size_t gpu_id,
        const std::vector<float>& triangle_subset,
        const std::vector<float>& layer_subset,
        std::vector<float>& result_subset,
        GPUTaskStatus& task_status
    );

    // Performance monitoring
    void update_performance_metrics();
    void monitor_gpu_utilization();
    void calculate_load_balance_efficiency();
    void update_task_statistics(const GPUTaskStatus& status);

    // Memory management
    bool optimize_memory_distribution();
    bool migrate_memory_between_gpus(size_t source_gpu, size_t target_gpu, size_t memory_size);
    bool balance_memory_usage();

    // Fault tolerance
    bool detect_gpu_failure(size_t gpu_id);
    bool handle_gpu_failure(size_t gpu_id);
    bool redistribute_failed_gpu_workload(size_t failed_gpu_id);

    // Worker thread functions
    void worker_thread_function(size_t gpu_id);
    void monitoring_thread_function();
    void load_balancing_thread_function();

    // GPU affinity and optimization
    bool set_gpu_thread_affinity(size_t gpu_id, std::thread& thread);
    bool optimize_gpu_cache_config(size_t gpu_id);
    bool configure_gpu_power_management(size_t gpu_id);

    // Validation and diagnostics
    bool validate_gpu_configuration();
    bool validate_memory_consistency();
    bool validate_synchronization_points();

    // Utility functions
    float calculate_gpu_performance_score(const GPUDeviceInfo& gpu_info);
    size_t estimate_gpu_memory_requirement(size_t triangle_count, size_t layer_count);
    double estimate_task_execution_time(size_t gpu_id, size_t triangle_count, size_t layer_count);
    std::string generate_task_id();
};

/**
 * @brief GPU Workload Scheduler for optimal task distribution
 */
class GPUWorkloadScheduler {
public:
    explicit GPUWorkloadScheduler(MultiGPUScalingSystem& multi_gpu_system);
    ~GPUWorkloadScheduler();

    // Scheduling configuration
    void set_scheduling_algorithm(const std::string& algorithm);
    void set_priority_levels(int levels);
    void enable_preemptive_scheduling(bool enable);

    // Task submission
    bool submit_task(
        const std::string& task_id,
        const std::vector<float>& triangle_data,
        const std::vector<float>& layer_heights,
        int priority = 0,
        std::function<void(const std::vector<float>&)> completion_callback = nullptr
    );

    // Queue management
    void pause_scheduling();
    void resume_scheduling();
    void cancel_task(const std::string& task_id);
    void cancel_all_tasks();

    // Performance monitoring
    double get_average_queue_wait_time() const;
    size_t get_pending_task_count() const;
    size_t get_active_task_count() const;

private:
    MultiGPUScalingSystem& multi_gpu_system_;

    // Task queue
    struct QueuedTask {
        std::string task_id;
        std::vector<float> triangle_data;
        std::vector<float> layer_heights;
        int priority;
        std::chrono::steady_clock::time_point submission_time;
        std::function<void(const std::vector<float>&)> completion_callback;
    };

    std::vector<QueuedTask> task_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    std::atomic<bool> scheduling_paused_;

    // Scheduling parameters
    std::string scheduling_algorithm_;
    int priority_levels_;
    bool preemptive_scheduling_enabled_;

    // Performance tracking
    std::vector<double> queue_wait_times_;
    std::vector<double> task_execution_times_;

    // Worker thread
    std::thread scheduler_thread_;
    std::atomic<bool> shutdown_requested_;

    // Internal helpers
    void scheduler_thread_function();
    QueuedTask get_next_task();
    int calculate_task_priority_score(const QueuedTask& task) const;
    bool schedule_task_on_optimal_gpu(const QueuedTask& task);
};

/**
 * @brief Cross-GPU Communication Optimizer
 */
class CrossGPUCommunicationOptimizer {
public:
    explicit CrossGPUCommunicationOptimizer(MultiGPUScalingSystem& multi_gpu_system);
    ~CrossGPUCommunicationOptimizer();

    // Communication setup
    bool setup_peer_to_peer_communication();
    bool setup_direct_memory_access();
    bool setup_gpu_direct_technology();

    // Data transfer optimization
    bool optimize_inter_gpu_data_transfer(size_t source_gpu, size_t target_gpu, size_t data_size);
    bool enable_asynchronous_transfers(bool enable);
    bool setup_transfer_pipelines();

    // Communication performance
    double measure_transfer_bandwidth(size_t source_gpu, size_t target_gpu);
    double measure_transfer_latency(size_t source_gpu, size_t target_gpu);
    std::string generate_communication_report() const;

private:
    MultiGPUScalingSystem& multi_gpu_system_;

    // Communication channels
    std::vector<std::vector<bool>> communication_matrix_;
    std::vector<std::vector<double>> transfer_bandwidth_matrix_;
    std::vector<std::vector<double>> transfer_latency_matrix_;

    // Optimization state
    bool peer_to_peer_enabled_;
    bool direct_memory_access_enabled_;
    bool gpu_direct_enabled_;
    bool asynchronous_transfers_enabled_;

    // Performance tracking
    std::vector<size_t> total_transfers_per_gpu_pair_;
    std::vector<double> average_transfer_times_;

    // Internal helpers
    bool detect_peer_to_peer_capabilities();
    bool setup_direct_memory_access_channels();
    bool optimize_transfer_paths();
    double calculate_optimal_transfer_size(size_t source_gpu, size_t target_gpu) const;
};

/**
 * @brief GPU Affinity and NUMA Optimization Specialist
 */
class GPUAffinityOptimizer {
public:
    explicit GPUAffinityOptimizer(MultiGPUScalingSystem& multi_gpu_system);
    ~GPUAffinityOptimizer();

    // Affinity configuration
    bool setup_numa_affinity();
    bool optimize_cpu_gpu_binding();
    bool setup_memory_locality_optimization();

    // Thread affinity
    bool set_worker_thread_affinity(size_t gpu_id, std::thread& thread);
    bool optimize_thread_priority(size_t gpu_id);
    bool configure_cache_topology();

    // NUMA optimization
    bool allocate_numa_aware_memory(size_t gpu_id, size_t size);
    bool optimize_inter_numa_communication();
    bool measure_numa_performance_impact();

private:
    MultiGPUScalingSystem& multi_gpu_system_;

    // NUMA information
    std::vector<size_t> gpu_numa_nodes_;
    std::vector<std::vector<size_t>> numa_gpu_mapping_;
    bool numa_available_;

    // Affinity state
    std::vector<std::thread::native_handle_type> worker_thread_handles_;
    std::vector<size_t> thread_cpu_affinity_;

    // Performance tracking
    std::vector<double> numa_access_latencies_;
    std::vector<double> local_memory_bandwidth_;
    std::vector<double> remote_memory_bandwidth_;

    // Internal helpers
    bool detect_numa_topology();
    bool setup_numa_policies();
    bool bind_thread_to_numa_node(size_t gpu_id, std::thread& thread);
    double measure_numa_access_penalty(size_t source_numa, size_t target_numa) const;
};

} // namespace gpu
} // namespace turbo_snail