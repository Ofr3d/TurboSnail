/**
 * @file multi_gpu_system.hpp
 * @brief Multi-GPU Support System for TurboSnail
 *
 * This module provides comprehensive multi-GPU support including workload distribution,
 * peer-to-peer memory access, and scalable processing across multiple GPUs.
 */

#pragma once

#include "gpu_memory_manager.hpp"
#include "d3d11_compute_shader_system.hpp"
#include "cuda_acceleration_system.hpp"
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <future>
#include <queue>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU device types for multi-GPU system
 */
enum class GpuDeviceType {
    DIRECTX11,      // DirectX11 GPU
    CUDA,          // CUDA-capable GPU
    OPENCL,        // OpenCL-capable GPU
    MIXED          // Mixed GPU types
};

/**
 * @brief Workload distribution strategies
 */
enum class DistributionStrategy {
    ROUND_ROBIN,   // Distribute work evenly across GPUs
    LOAD_BASED,    // Distribute based on GPU load
    CAPABILITY_BASED, // Distribute based on GPU capabilities
    SPATIAL,       // Distribute based on spatial partitioning
    HYBRID         // Combination of strategies
};

/**
 * @brief Multi-GPU operation types
 */
enum class MultiGpuOperation {
    MESH_PROCESSING,      // Mesh processing operations
    SLICING,             // Slicing operations
    INFILL_GENERATION,   // Infill generation
    SUPPORT_GENERATION,  // Support generation
    PATH_OPTIMIZATION,   // Path optimization
    BOOLEAN_OPERATIONS,  // Boolean operations
    MEMORY_TRANSFER,     // Memory transfers
    COMPUTE_SHADER,      // Compute shader operations
    CUSTOM              // Custom operations
};

/**
 * @brief GPU device information for multi-GPU system
 */
struct MultiGpuDeviceInfo {
    int device_id = -1;
    std::string name;
    std::string vendor;
    GpuDeviceType device_type = GpuDeviceType::DIRECTX11;
    size_t total_memory_mb = 0;
    size_t available_memory_mb = 0;
    float performance_score = 0.0f;
    float current_load = 0.0f;
    bool is_available = false;
    bool supports_peer_access = false;
    std::vector<int> peer_accessible_devices;
    uint32_t compute_units = 0;
    float clock_rate_ghz = 0.0f;
    float memory_bandwidth_gb_s = 0.0f;

    MultiGpuDeviceInfo() = default;
};

/**
 * @brief Work item for multi-GPU processing
 */
struct GpuWorkItem {
    MultiGpuOperation operation_type;
    void* data = nullptr;
    size_t data_size = 0;
    void* result = nullptr;
    size_t result_size = 0;
    int preferred_gpu_id = -1;
    uint32_t priority = 0;
    std::function<void(bool success)> completion_callback;
    std::chrono::steady_clock::time_point submit_time;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point completion_time;
    bool is_completed = false;
    bool was_successful = false;
    std::string error_message;

    GpuWorkItem() = default;
};

/**
 * @brief Multi-GPU processing result
 */
struct MultiGpuResult {
    bool success = false;
    std::vector<std::pair<int, bool>> gpu_results; // GPU ID -> success
    double total_time_ms = 0.0;
    double gpu_time_ms = 0.0;
    double transfer_time_ms = 0.0;
    size_t total_data_processed = 0;
    std::vector<double> individual_gpu_times;
    std::vector<std::string> warnings;
    std::string error_message;

    MultiGpuResult() = default;
};

/**
 * @brief Multi-GPU system configuration
 */
struct MultiGpuConfig {
    DistributionStrategy distribution_strategy = DistributionStrategy::LOAD_BASED;
    bool enable_peer_access = true;
    bool enable_load_balancing = true;
    bool enable_memory_optimization = true;
    bool enable_asynchronous_execution = true;
    uint32_t max_concurrent_operations = 4;
    uint32_t worker_thread_count = 2;
    float load_balancing_threshold = 0.8f;
    size_t memory_transfer_chunk_size = 64 * 1024 * 1024; // 64MB chunks
    bool enable_profiling = false;
    bool enable_detailed_logging = false;

    MultiGpuConfig() = default;
};

/**
 * @brief Multi-GPU Support System for TurboSnail
 */
class MultiGpuSystem {
public:
    MultiGpuSystem();
    ~MultiGpuSystem();

    // Initialization and configuration
    bool initialize(const MultiGpuConfig& config = MultiGpuConfig());
    void shutdown();
    bool is_initialized() const;

    // Device management
    std::vector<MultiGpuDeviceInfo> enumerate_devices() const;
    bool add_device(int device_id, GpuDeviceType device_type);
    bool remove_device(int device_id);
    const MultiGpuDeviceInfo& get_device_info(int device_id) const;
    bool is_device_available(int device_id) const;

    // Peer-to-peer access
    bool enable_peer_access(int device_id1, int device_id2);
    bool can_access_peer(int device_id1, int device_id2) const;
    bool create_shared_memory_region(void* ptr, size_t size, uint64_t* shared_handle);
    bool open_shared_memory_region(uint64_t shared_handle, void** ptr);

    // Workload distribution
    MultiGpuResult distribute_workload(const std::vector<GpuWorkItem>& work_items);
    MultiGpuResult distribute_mesh_processing(const void* mesh_data, size_t mesh_size,
                                            void* result_data, size_t result_size);
    MultiGpuResult distribute_slicing(const void* mesh_data, size_t mesh_size,
                                     const float* layer_heights, size_t layer_count,
                                     void* result_data, size_t result_size);
    MultiGpuResult distribute_infill_generation(const void* contour_data, size_t contour_size,
                                              float density, float angle,
                                              void* infill_data, size_t infill_size);

    // Asynchronous operations
    std::future<MultiGpuResult> submit_work_async(const std::vector<GpuWorkItem>& work_items);
    std::future<MultiGpuResult> submit_mesh_processing_async(const void* mesh_data, size_t mesh_size,
                                                              void* result_data, size_t result_size);
    bool cancel_operation(uint32_t operation_id);
    bool is_operation_completed(uint32_t operation_id) const;

    // Load balancing
    void update_gpu_load(int device_id, float load);
    float get_gpu_load(int device_id) const;
    int select_best_gpu(const GpuWorkItem& work_item) const;
    void rebalance_workloads();

    // Memory management
    bool transfer_memory_between_gpus(int src_gpu_id, int dst_gpu_id,
                                     void* src_ptr, void* dst_ptr, size_t size);
    bool transfer_memory_optimized(int src_gpu_id, int dst_gpu_id,
                                   void* src_ptr, void* dst_ptr, size_t size);
    size_t estimate_transfer_time(int src_gpu_id, int dst_gpu_id, size_t size) const;

    // Performance monitoring
    struct MultiGpuStats {
        uint64_t total_operations = 0;
        uint64_t successful_operations = 0;
        double average_operation_time_ms = 0.0;
        double total_gpu_time_ms = 0.0;
        double total_transfer_time_ms = 0.0;
        size_t total_data_processed = 0;
        float average_gpu_utilization = 0.0f;
        uint32_t active_operations = 0;
        uint32_t queued_operations = 0;
        std::unordered_map<int, float> gpu_utilization;
        std::unordered_map<int, uint64_t> gpu_operation_counts;

        MultiGpuStats() = default;
    };

    const MultiGpuStats& get_stats() const;
    void reset_stats();
    void enable_profiling(bool enable);
    std::string generate_performance_report() const;

    // Configuration
    void set_distribution_strategy(DistributionStrategy strategy);
    void set_max_concurrent_operations(uint32_t max_ops);
    void set_worker_thread_count(uint32_t thread_count);
    void enable_peer_access(bool enable);
    void enable_load_balancing(bool enable);

    // Error handling
    bool get_last_error(std::string& error_message) const;
    void set_error_callback(std::function<void(const std::string&)> callback);
    void set_progress_callback(std::function<void(uint32_t, float)> callback);

    // Validation and testing
    bool validate_multi_gpu_configuration() const;
    bool test_peer_access_performance();
    bool test_load_balancing();
    std::vector<std::string> run_compatibility_tests() const;

private:
    // System state
    bool is_initialized_ = false;
    MultiGpuConfig config_;
    MultiGpuStats stats_;
    std::string last_error_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(uint32_t, float)> progress_callback_;

    // Device management
    std::unordered_map<int, MultiGpuDeviceInfo> devices_;
    std::unordered_map<std::pair<int, int>, bool> peer_access_matrix_;
    mutable std::mutex devices_mutex_;

    // Workload management
    std::queue<GpuWorkItem> work_queue_;
    std::unordered_map<uint32_t, std::future<MultiGpuResult>> active_operations_;
    std::atomic<uint32_t> next_operation_id_;
    mutable std::mutex work_queue_mutex_;
    std::condition_variable work_queue_cv_;

    // Worker threads
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_;
    std::mutex worker_mutex_;

    // GPU subsystems
    std::unordered_map<int, std::unique_ptr<CudaAccelerationSystem>> cuda_systems_;
    std::unordered_map<int, std::unique_ptr<D3D11ComputeShaderSystem>> dx11_systems_;
    std::unordered_map<int, std::unique_ptr<GPUMemoryManager>> memory_managers_;

    // Load balancing
    std::unordered_map<int, float> gpu_loads_;
    std::unordered_map<int, std::chrono::steady_clock::time_point> last_load_update_;
    mutable std::mutex load_mutex_;

    // Shared memory regions
    struct SharedMemoryRegion {
        void* ptr = nullptr;
        size_t size = 0;
        uint64_t handle = 0;
        int creator_gpu_id = -1;
        std::vector<int> accessible_gpus;
    };

    std::unordered_map<uint64_t, SharedMemoryRegion> shared_regions_;
    mutable std::mutex shared_memory_mutex_;

    // Private methods
    void worker_thread_main();
    void process_work_item(const GpuWorkItem& item);
    MultiGpuResult execute_work_item(const GpuWorkItem& item, int gpu_id);
    MultiGpuResult execute_cuda_work_item(const GpuWorkItem& item, int gpu_id);
    MultiGpuResult execute_dx11_work_item(const GpuWorkItem& item, int gpu_id);

    // Workload distribution
    std::vector<std::pair<int, GpuWorkItem>> distribute_work_items(
        const std::vector<GpuWorkItem>& work_items);
    int select_gpu_for_work_item(const GpuWorkItem& item) const;
    std::vector<int> get_available_gpus() const;

    // Load balancing
    void update_gpu_loads();
    float calculate_gpu_score(int device_id, const GpuWorkItem& item) const;
    void redistribute_workloads();

    // Memory management
    bool initialize_gpu_subsystems();
    void cleanup_gpu_subsystems();
    bool setup_peer_access();

    // Performance monitoring
    void update_operation_stats(const MultiGpuResult& result);
    void start_operation_timing(GpuWorkItem& item);
    void end_operation_timing(GpuWorkItem& item, const MultiGpuResult& result);

    // Utility methods
    std::string device_type_to_string(GpuDeviceType type) const;
    std::string strategy_to_string(DistributionStrategy strategy) const;
    void log_error(const std::string& message) const;
    void log_info(const std::string& message) const;
    void log_warning(const std::string& message) const;

    // Validation
    bool validate_device_capabilities(int device_id) const;
    bool validate_peer_access(int device_id1, int device_id2) const;
    bool validate_memory_requirements(size_t required_memory) const;
};

/**
 * @brief Multi-GPU utility functions
 */
namespace multi_gpu_utils {

/**
 * @brief Create optimal workload distribution for mesh processing
 */
std::vector<GpuWorkItem> create_mesh_processing_work_items(
    const void* mesh_data, size_t mesh_size,
    size_t preferred_chunk_size = 10 * 1024 * 1024);

/**
 * @brief Calculate optimal number of GPUs for given workload
 */
int calculate_optimal_gpu_count(size_t data_size, size_t gpu_memory_mb);

/**
 * @brief Estimate performance improvement from multi-GPU processing
 */
double estimate_performance_improvement(int gpu_count, size_t data_size);

/**
 * @brief Get recommended multi-GPU configuration
 */
MultiGpuConfig get_recommended_config(const std::vector<MultiGpuDeviceInfo>& devices);

/**
 * @brief Create load balancing strategy based on GPU capabilities
 */
DistributionStrategy select_optimal_strategy(const std::vector<MultiGpuDeviceInfo>& devices);

} // namespace multi_gpu_utils

} // namespace gpu
} // namespace turbo_snail