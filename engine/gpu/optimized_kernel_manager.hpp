/**
 * @file optimized_kernel_manager.hpp
 * @brief High-Performance GPU Kernel Optimization Manager
 *
 * Advanced kernel management system with:
 * - Dynamic kernel selection based on hardware capabilities
 * - Performance monitoring and adaptive optimization
 * - Multi-GPU support and load balancing
 * - Memory optimization strategies
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <CL/cl.h>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU Device capabilities and performance characteristics
 */
struct GPUCapabilities {
    std::string device_name;
    cl_device_type device_type;
    cl_uint compute_units;
    cl_ulong global_memory;
    cl_ulong local_memory;
    cl_uint max_work_group_size;
    cl_uint max_clock_frequency;
    cl_uint max_compute_units;
    cl_bool image_support;
    cl_bool unified_memory;
    float performance_score; // 0.0 to 1.0 performance rating
    float memory_bandwidth_gbps;
    float compute_tflops;
};

/**
 * @brief Kernel performance metrics
 */
struct KernelPerformanceMetrics {
    std::string kernel_name;
    double execution_time_ms;
    double throughput_m_triangles_per_sec;
    double memory_bandwidth_utilization;
    double compute_utilization;
    size_t global_work_size;
    size_t local_work_size;
    double occupancy_percentage;
    int launch_count;
    double average_execution_time;
    double min_execution_time;
    double max_execution_time;
};

/**
 * @brief Optimization strategy configuration
 */
struct OptimizationConfig {
    bool enable_vectorization = true;
    bool enable_shared_memory = true;
    bool enable_register_optimization = true;
    bool enable_memory_coalescing = true;
    bool enable_early_rejection = true;
    bool enable_spatial_hashing = true;
    bool enable_multi_layer_batching = true;
    bool enable_parallel_sorting = true;

    size_t max_work_group_size = 256;
    size_t preferred_vector_width = 4;
    float memory_threshold_mb = 512.0f;
    float compute_threshold = 0.8f;

    // Advanced optimization parameters
    int spatial_grid_size = 64;
    int triangles_per_batch = 1024;
    int max_triangles_per_cell = 1000;
    float spatial_cell_size = 1.0f;
};

/**
 * @brief Advanced GPU Kernel Optimization Manager
 */
class OptimizedKernelManager {
public:
    OptimizedKernelManager();
    ~OptimizedKernelManager();

    // Initialization and configuration
    bool initialize(cl_context context, cl_device_id device, cl_command_queue queue);
    void shutdown();

    // Device capability detection
    bool detect_device_capabilities();
    const GPUCapabilities& get_device_capabilities() const { return capabilities_; }

    // Kernel compilation and optimization
    bool compile_optimized_kernels();
    bool load_optimized_kernels();

    // Performance optimization
    void set_optimization_config(const OptimizationConfig& config);
    const OptimizationConfig& get_optimization_config() const { return config_; }

    // Kernel execution with adaptive optimization
    bool execute_intersection_kernel(
        const std::string& kernel_name,
        cl_mem triangle_buffer,
        cl_mem layer_buffer,
        cl_mem result_buffer,
        cl_mem count_buffer,
        size_t triangle_count,
        size_t layer_count,
        KernelPerformanceMetrics* metrics = nullptr
    );

    // Multi-GPU support
    bool enable_multi_gpu_support();
    bool distribute_workload_across_gpus(
        const std::vector<cl_device_id>& devices,
        size_t total_work_size,
        std::vector<size_t>& work_distributions
    );

    // Performance monitoring and profiling
    void start_profiling_session();
    void end_profiling_session();
    const KernelPerformanceMetrics& get_kernel_metrics(const std::string& kernel_name) const;
    std::vector<KernelPerformanceMetrics> get_all_kernel_metrics() const;

    // Adaptive optimization
    void enable_adaptive_optimization(bool enable);
    bool is_adaptive_optimization_enabled() const { return adaptive_optimization_enabled_; }

    // Memory optimization
    bool optimize_memory_layout(cl_mem buffer, size_t buffer_size, const std::string& access_pattern);
    bool enable_zero_copy_memory(bool enable);
    bool setup_unified_memory_mapping();

    // Advanced features
    bool enable_asynchronous_execution(bool enable);
    bool setup_compute_pipeline();
    bool enable_kernel_fusion(bool enable);

    // Performance analysis
    double estimate_execution_time(const std::string& kernel_name, size_t work_size) const;
    double estimate_memory_bandwidth_requirement(size_t triangle_count, size_t layer_count) const;
    std::string generate_performance_report() const;

    // Kernel selection based on workload characteristics
    std::string select_optimal_kernel(
        size_t triangle_count,
        size_t layer_count,
        float triangle_density,
        float layer_spacing
    ) const;

    // Resource management
    bool check_resource_availability(size_t required_memory, size_t required_compute_units);
    void cleanup_resources();

    // Debug and development
    void enable_debug_mode(bool enable);
    void set_log_level(int level);
    bool validate_kernel_execution(const std::string& kernel_name);

private:
    // OpenCL context
    cl_context context_;
    cl_device_id device_;
    cl_command_queue queue_;

    // Device capabilities
    GPUCapabilities capabilities_;

    // Optimization configuration
    OptimizationConfig config_;

    // Kernel management
    std::unordered_map<std::string, cl_kernel> kernels_;
    std::unordered_map<std::string, cl_program> programs_;

    // Performance monitoring
    std::unordered_map<std::string, KernelPerformanceMetrics> performance_metrics_;
    bool profiling_enabled_;
    bool adaptive_optimization_enabled_;

    // Multi-GPU support
    std::vector<cl_device_id> available_devices_;
    std::vector<cl_command_queue> device_queues_;
    bool multi_gpu_enabled_;

    // Memory optimization
    bool zero_copy_enabled_;
    bool unified_memory_supported_;
    std::vector<cl_mem> managed_buffers_;

    // Asynchronous execution
    bool async_execution_enabled_;
    std::vector<cl_event> pending_events_;

    // Debug mode
    bool debug_mode_;
    int log_level_;

    // Internal helper functions
    bool compile_kernel_from_source(const std::string& source, const std::string& kernel_name);
    bool create_kernel_from_program(cl_program program, const std::string& kernel_name);

    bool setup_optimization_parameters();
    bool validate_optimization_config();

    // Performance analysis helpers
    void update_performance_metrics(const std::string& kernel_name, double execution_time, size_t work_size);
    void analyze_performance_bottlenecks();

    // Memory optimization helpers
    bool optimize_buffer_for_access_pattern(cl_mem buffer, const std::string& pattern);
    size_t calculate_optimal_work_group_size(const std::string& kernel_name) const;

    // Multi-GPU helpers
    bool distribute_workload(size_t total_work_size, std::vector<size_t>& distributions);
    bool synchronize_multi_gpu_execution();

    // Kernel optimization helpers
    std::string generate_optimized_kernel_source(const std::string& base_kernel) const;
    bool apply_kernel_optimizations(cl_kernel kernel, const std::string& optimization_type);

    // Resource management helpers
    bool check_memory_availability(size_t required_memory) const;
    bool check_compute_availability(size_t required_units) const;

    // Debug helpers
    void log_performance_metrics(const KernelPerformanceMetrics& metrics) const;
    void log_optimization_decision(const std::string& decision, double performance_impact) const;
};

/**
 * @brief Advanced kernel launcher with automatic optimization
 */
class AdvancedKernelLauncher {
public:
    AdvancedKernelLauncher(OptimizedKernelManager& manager);
    ~AdvancedKernelLauncher();

    // High-level kernel execution with automatic optimization
    bool launch_optimized_intersection(
        cl_mem triangles,
        cl_mem layers,
        cl_mem results,
        cl_mem counts,
        size_t triangle_count,
        size_t layer_count,
        float complexity_score = 1.0f
    );

    // Batch processing for large workloads
    bool launch_batch_processing(
        const std::vector<cl_mem>& triangle_buffers,
        const std::vector<cl_mem>& layer_buffers,
        const std::vector<cl_mem>& result_buffers,
        const std::vector<size_t>& triangle_counts,
        const std::vector<size_t>& layer_counts
    );

    // Performance optimization
    void enable_auto_tuning(bool enable);
    void set_performance_target(double target_triangles_per_second);

    // Progress monitoring
    void set_progress_callback(std::function<void(float)> callback);
    float get_current_progress() const;

    // Error handling
    void set_error_callback(std::function<void(const std::string&)> callback);

private:
    OptimizedKernelManager& manager_;
    bool auto_tuning_enabled_;
    double performance_target_;
    float current_progress_;

    std::function<void(float)> progress_callback_;
    std::function<void(const std::string&)> error_callback_;

    // Batch processing state
    std::vector<cl_event> batch_events_;
    size_t completed_batches_;
    size_t total_batches_;

    // Performance tracking
    double actual_performance_;
    std::chrono::steady_clock::time_point batch_start_time_;

    // Internal helpers
    bool select_optimal_launch_parameters(
        size_t triangle_count,
        size_t layer_count,
        size_t& global_size,
        size_t& local_size,
        std::string& selected_kernel
    );

    bool execute_kernel_with_fallback(
        const std::string& kernel_name,
        const std::vector<size_t>& global_work_size,
        const std::vector<size_t>& local_work_size,
        const std::vector<cl_mem>& buffers
    );

    void update_progress(float progress);
    void report_error(const std::string& error_message);
};

/**
 * @brief Memory optimization specialist
 */
class MemoryOptimizationSpecialist {
public:
    explicit MemoryOptimizationSpecialist(OptimizedKernelManager& manager);

    // Memory layout optimization
    bool optimize_triangle_buffer_layout(cl_mem buffer, size_t triangle_count);
    bool optimize_result_buffer_layout(cl_mem buffer, size_t result_count);

    // Memory access pattern analysis
    bool analyze_memory_access_patterns(const std::string& kernel_name);
    std::string recommend_optimal_layout(const std::string& access_pattern) const;

    // Memory bandwidth optimization
    bool enable_memory_coalescing(bool enable);
    bool setup_prefetching_strategy(const std::string& kernel_name);

    // Memory pool management
    bool create_memory_pool(size_t pool_size, const std::string& pool_name);
    cl_mem allocate_from_pool(const std::string& pool_name, size_t size);
    void deallocate_to_pool(cl_mem buffer, const std::string& pool_name);

    // Advanced memory techniques
    bool enable_zero_copy_buffers(bool enable);
    bool setup_unified_memory_buffers();
    bool enable_memory_overcommitment(bool enable);

private:
    OptimizedKernelManager& manager_;

    // Memory pools
    std::unordered_map<std::string, std::vector<cl_mem>> memory_pools_;
    std::unordered_map<std::string, size_t> pool_sizes_;
    std::unordered_map<std::string, std::vector<bool>> pool_usage_;

    // Access pattern analysis
    std::unordered_map<std::string, std::string> access_patterns_;
    std::unordered_map<std::string, double> access_efficiency_;

    // Internal helpers
    bool align_buffer_memory(cl_mem buffer, size_t alignment);
    bool optimize_cache_line_usage(cl_mem buffer, size_t buffer_size);
    size_t calculate_optimal_stride(const std::string& access_pattern, size_t element_size) const;
};

/**
 * @brief Performance optimization advisor
 */
class PerformanceOptimizationAdvisor {
public:
    explicit PerformanceOptimizationAdvisor(OptimizedKernelManager& manager);

    // Performance analysis
    void analyze_kernel_performance(const std::string& kernel_name);
    std::vector<std::string> get_optimization_recommendations() const;

    // Bottleneck detection
    std::string detect_primary_bottleneck(const std::string& kernel_name) const;
    double estimate_optimization_potential(const std::string& kernel_name) const;

    // Optimization suggestions
    std::string suggest_work_group_size(const std::string& kernel_name) const;
    std::string suggest_memory_layout(const std::string& kernel_name) const;
    std::string suggest_launch_configuration(const std::string& kernel_name, size_t work_size) const;

    // Performance prediction
    double predict_performance_improvement(const std::string& optimization) const;
    bool validate_optimization_feasibility(const std::string& optimization) const;

private:
    OptimizedKernelManager& manager_;

    // Performance analysis results
    std::unordered_map<std::string, std::vector<std::string>> recommendations_;
    std::unordered_map<std::string, std::string> bottlenecks_;
    std::unordered_map<std::string, double> optimization_potentials_;

    // Internal helpers
    void analyze_memory_access_bottlenecks(const std::string& kernel_name);
    void analyze_compute_bottlenecks(const std::string& kernel_name);
    void analyze_synchronization_bottlenecks(const std::string& kernel_name);

    double calculate_occupancy(const std::string& kernel_name) const;
    double calculate_memory_efficiency(const std::string& kernel_name) const;
    double calculate_compute_efficiency(const std::string& kernel_name) const;
};

} // namespace gpu
} // namespace turbo_snail