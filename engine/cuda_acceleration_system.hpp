/**
 * @file cuda_acceleration_system.hpp
 * @brief CUDA Acceleration System for NVIDIA GPUs in TurboSnail
 *
 * This module provides high-performance CUDA acceleration for NVIDIA GPUs,
 * including optimized kernels for mesh processing, slicing, and path generation.
 */

#pragma once

#include <cuda_runtime.h>
#include <driver_types.h>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <mutex>
#include <atomic>

namespace turbo_snail {
namespace gpu {

/**
 * @brief CUDA kernel types for different operations
 */
enum class CudaKernelType {
    MESH_SLICING,           // High-performance mesh-plane intersection
    LAYER_GENERATION,      // Adaptive layer height calculation
    INFILL_GENERATION,     // Optimized infill pattern generation
    PERIMETER_GENERATION,  // Advanced perimeter path generation
    SUPPORT_GENERATION,    // Intelligent support structure generation
    BOOLEAN_OPERATIONS,    // Fast boolean mesh operations
    MESH_OPTIMIZATION,     // Mesh repair and optimization
    BVH_CONSTRUCTION,      // Bounding Volume Hierarchy construction
    PATH_OPTIMIZATION,     // Toolpath planning and optimization
    COLLISION_DETECTION    // High-speed collision detection
};

/**
 * @brief CUDA memory types
 */
enum class CudaMemoryType {
    DEVICE,           // Device-only memory (fastest access)
    HOST,             // Pageable host memory
    PINNED_HOST,      // Page-locked host memory (fast transfers)
    UNIFIED,          // Unified memory (managed by CUDA)
    ZERO_COPY,        // Zero-copy memory (CPU-GPU sharing)
    ARRAY,            // CUDA arrays for texture memory
    SURFACE           // CUDA surface memory
};

/**
 * @brief CUDA stream management
 */
enum class StreamPriority {
    HIGH,             // High priority streams
    NORMAL,           // Normal priority streams
    LOW               // Low priority streams
};

/**
 * @brief CUDA execution configuration
 */
struct CudaLaunchConfig {
    dim3 grid_size;              // Grid dimensions
    dim3 block_size;             // Block dimensions
    size_t shared_memory_bytes = 0;  // Shared memory per block
    cudaStream_t stream = nullptr;  // CUDA stream for execution
    void** kernel_params = nullptr;   // Kernel parameters
    void** extra = nullptr;          // Extra parameters

    CudaLaunchConfig() = default;
    CudaLaunchConfig(uint32_t grid_x, uint32_t grid_y, uint32_t grid_z,
                    uint32_t block_x, uint32_t block_y, uint32_t block_z,
                    size_t shared_mem = 0)
        : grid_size(grid_x, grid_y, grid_z), block_size(block_x, block_y, block_z),
          shared_memory_bytes(shared_mem) {}
};

/**
 * @brief CUDA performance statistics
 */
struct CudaPerformanceStats {
    double kernel_execution_time_ms = 0.0;
    double memory_transfer_time_ms = 0.0;
    double total_gpu_time_ms = 0.0;
    uint64_t total_kernel_launches = 0;
    uint64_t total_threads_executed = 0;
    size_t device_memory_used_mb = 0;
    size_t host_memory_used_mb = 0;
    float gpu_utilization_percent = 0.0f;
    float memory_bandwidth_gb_s = 0.0f;
    uint32_t kernel_cache_hits = 0;
    uint32_t kernel_cache_misses = 0;
    uint32_t stream_sync_count = 0;
    uint32_t async_operations_completed = 0;

    CudaPerformanceStats() = default;
};

/**
 * @brief CUDA device information
 */
struct CudaDeviceInfo {
    int device_id = -1;
    std::string name;
    int compute_capability_major = 0;
    int compute_capability_minor = 0;
    size_t total_memory_mb = 0;
    size_t available_memory_mb = 0;
    int max_threads_per_block = 0;
    int max_shared_memory_per_block = 0;
    int max_registers_per_block = 0;
    int warp_size = 0;
    int multiprocessor_count = 0;
    int max_threads_per_multiprocessor = 0;
    bool is_unified_memory_supported = false;
    bool is_managed_memory_supported = false;
    bool is_concurrent_managed_supported = false;
    float clock_rate_ghz = 0.0f;
    float memory_clock_rate_ghz = 0.0f;
    float memory_bandwidth_gb_s = 0.0f;
    bool is_available = false;

    CudaDeviceInfo() = default;
};

/**
 * @brief CUDA kernel information
 */
struct CudaKernelInfo {
    std::string name;
    CudaKernelType type;
    void* function_ptr = nullptr;
    std::vector<uint8_t> ptx_code;  // PTX assembly
    bool is_loaded = false;
    bool is_compiled = false;
    uint32_t preferred_block_size = 256;
    uint32_t min_grid_size = 0;
    uint32_t max_grid_size = 0;
    size_t shared_memory_usage = 0;
    size_t register_usage = 0;
    float occupancy = 0.0f;
    std::chrono::steady_clock::time_point last_used;

    CudaKernelInfo() = default;
};

/**
 * @brief CUDA memory buffer information
 */
struct CudaMemoryBuffer {
    std::string name;
    void* device_ptr = nullptr;
    void* host_ptr = nullptr;
    size_t size_bytes = 0;
    CudaMemoryType type = CudaMemoryType::DEVICE;
    cudaStream_t associated_stream = nullptr;
    bool is_mapped = false;
    bool is_pinned = false;
    bool is_managed = false;
    uint32_t access_count = 0;
    std::chrono::steady_clock::time_point last_access;

    CudaMemoryBuffer() = default;
};

/**
 * @brief CUDA Acceleration System for TurboSnail
 */
class CudaAccelerationSystem {
public:
    CudaAccelerationSystem();
    ~CudaAccelerationSystem();

    // Initialization and configuration
    bool initialize(int preferred_device_id = -1);
    void shutdown();
    bool is_initialized() const;

    // Device management
    std::vector<CudaDeviceInfo> enumerate_devices() const;
    bool set_device(int device_id);
    const CudaDeviceInfo& get_current_device() const;
    int get_device_count() const;
    bool is_device_available(int device_id) const;

    // Memory management
    void* allocate_memory(size_t size, CudaMemoryType type = CudaMemoryType::DEVICE,
                         const std::string& name = "");
    bool free_memory(void* ptr);
    bool free_memory_by_name(const std::string& name);

    // Advanced memory operations
    void* allocate_unified_memory(size_t size, const std::string& name = "");
    void* allocate_pinned_memory(size_t size, const std::string& name = "");
    void* allocate_zero_copy_memory(size_t size, const std::string& name = "");

    // Memory operations
    bool upload_data(void* device_ptr, const void* host_ptr, size_t size);
    bool download_data(void* host_ptr, const void* device_ptr, size_t size);
    bool copy_device_to_device(void* dst_ptr, const void* src_ptr, size_t size);
    bool memset_device(void* device_ptr, int value, size_t size);
    bool prefetch_memory(void* ptr, size_t size, int device_id);

    // Stream management
    cudaStream_t create_stream(StreamPriority priority = StreamPriority::NORMAL);
    bool destroy_stream(cudaStream_t stream);
    bool set_stream_priority(cudaStream_t stream, StreamPriority priority);
    bool synchronize_stream(cudaStream_t stream);
    bool is_stream_ready(cudaStream_t stream) const;
    uint32_t get_active_stream_count() const;

    // Kernel management
    bool load_kernel_from_ptx(CudaKernelType type, const std::vector<uint8_t>& ptx_code,
                              const std::string& kernel_name);
    bool load_kernel_from_file(CudaKernelType type, const std::string& file_path,
                              const std::string& kernel_name);
    bool compile_kernel_from_source(CudaKernelType type, const std::string& source,
                                    const std::string& kernel_name);
    bool unload_kernel(CudaKernelType type);
    bool reload_kernel(CudaKernelType type);

    // Kernel execution
    bool launch_kernel(CudaKernelType type, const CudaLaunchConfig& config);
    bool launch_kernel_async(CudaKernelType type, const CudaLaunchConfig& config,
                            std::function<void(bool success)> callback = nullptr);
    bool launch_optimized_kernel(CudaKernelType type, uint32_t element_count,
                                 size_t shared_memory_per_thread = 0);

    // Event management
    cudaEvent_t create_event();
    bool destroy_event(cudaEvent_t event);
    bool record_event(cudaEvent_t event, cudaStream_t stream = nullptr);
    bool wait_for_event(cudaEvent_t event, cudaStream_t stream = nullptr);
    float calculate_elapsed_time(cudaEvent_t start, cudaEvent_t stop) const;

    // Performance monitoring
    const CudaPerformanceStats& get_stats() const;
    void reset_stats();
    void enable_profiling(bool enable);
    void begin_profiling_session();
    void end_profiling_session();

    // Configuration
    void set_optimization_level(int level);  // 0=debug, 1=release, 2=max_performance
    void enable_kernel_cache(bool enable);
    void enable_unified_memory(bool enable);
    void enable_managed_memory(bool enable);
    void set_maximum_streams(uint32_t max_streams);
    void set_memory_pool_size(size_t size_mb);

    // Advanced features
    bool enable_peer_access(int device_id1, int device_id2);
    bool can_access_peer(int device_id1, int device_id2) const;
    bool create_shared_memory(void* ptr, uint64_t* shared_handle);
    bool open_shared_memory(uint64_t shared_handle, void** ptr);

    // Memory optimization
    bool defragment_memory();
    bool optimize_memory_layout();
    bool garbage_collect_memory();
    size_t get_memory_usage() const;
    size_t get_available_memory() const;
    size_t get_total_memory() const;

    // Debug and validation
    bool validate_memory_pointer(void* ptr) const;
    bool check_memory_leaks();
    std::string generate_debug_report() const;
    bool enable_device_debugging(bool enable);

    // Error handling
    bool get_last_error(std::string& error_message) const;
    bool clear_errors();
    bool check_device_error(const std::string& operation) const;
    void set_error_callback(std::function<void(const std::string&)> callback);

    // Multi-GPU support
    bool enable_multi_gpu(bool enable);
    bool distribute_workload_across_gpus(const std::vector<void*>& work_items,
                                         std::function<void(int gpu_id, void* item)> worker);

    // Specialized operations for 3D printing
    bool launch_mesh_slicing_kernel(const void* mesh_data, size_t mesh_size,
                                    const float* layer_heights, size_t layer_count,
                                    void* result_data, size_t result_size);

    bool launch_infill_generation_kernel(const void* contour_data, size_t contour_size,
                                        float density, float angle,
                                        void* infill_data, size_t infill_size);

    bool launch_support_generation_kernel(const void* mesh_data, size_t mesh_size,
                                        float overhang_angle,
                                        void* support_data, size_t support_size);

    bool launch_path_optimization_kernel(const void* path_data, size_t path_size,
                                        float optimization_weight,
                                        void* optimized_path, size_t optimized_size);

private:
    // CUDA device and context
    int current_device_id_ = -1;
    CudaDeviceInfo current_device_;
    std::vector<CudaDeviceInfo> available_devices_;
    bool is_initialized_ = false;

    // Kernel management
    std::unordered_map<CudaKernelType, CudaKernelInfo> kernels_;
    std::mutex kernel_mutex_;

    // Memory management
    std::unordered_map<void*, CudaMemoryBuffer> memory_buffers_;
    std::unordered_map<std::string, void*> named_buffers_;
    std::mutex memory_mutex_;

    // Stream management
    std::vector<cudaStream_t> streams_;
    std::vector<StreamPriority> stream_priorities_;
    std::mutex stream_mutex_;
    uint32_t max_streams_ = 8;

    // Performance monitoring
    CudaPerformanceStats stats_;
    bool profiling_enabled_ = false;
    std::chrono::high_resolution_clock::time_point profiling_start_time_;
    cudaEvent_t profiling_start_event_ = nullptr;
    cudaEvent_t profiling_stop_event_ = nullptr;

    // Configuration
    int optimization_level_ = 1;
    bool kernel_cache_enabled_ = true;
    bool unified_memory_enabled_ = false;
    bool managed_memory_enabled_ = false;
    bool multi_gpu_enabled_ = false;
    bool debugging_enabled_ = false;

    // Error handling
    std::string last_error_;
    std::function<void(const std::string&)> error_callback_;

    // Internal methods
    bool initialize_cuda_device(int device_id);
    void cleanup_cuda_resources();
    bool populate_device_info(int device_id, CudaDeviceInfo& info);

    bool compile_ptx_to_cubin(const std::vector<uint8_t>& ptx_code, std::vector<uint8_t>& cubin_code);
    bool load_kernel_from_cubin(CudaKernelType type, const std::vector<uint8_t>& cubin_code,
                                const std::string& kernel_name);

    bool calculate_optimal_launch_config(CudaKernelType type, uint32_t element_count,
                                        CudaLaunchConfig& config);
    bool validate_launch_config(const CudaLaunchConfig& config) const;
    uint32_t calculate_occupancy(const CudaKernelInfo& kernel, uint32_t block_size) const;

    void update_performance_stats(const CudaLaunchConfig& config, double execution_time);
    void cleanup_unused_memory();
    void cleanup_unused_kernels();

    // CUDA error handling
    bool check_cuda_error(cudaError_t error, const std::string& operation) const;
    std::string get_cuda_error_string(cudaError_t error) const;
    void log_error(const std::string& message);

    // Utility functions
    bool is_device_supported(int device_id) const;
    size_t calculate_optimal_block_size(const CudaKernelInfo& kernel) const;
    dim3 calculate_grid_dimensions(uint32_t total_elements, uint32_t block_size) const;
    std::string get_cache_key(const std::string& source, const std::string& kernel_name) const;
};

/**
 * @brief Convenience functions for CUDA operations
 */
namespace cuda_utils {

/**
 * @brief Allocate and initialize device memory
 */
template<typename T>
T* allocate_and_copy_device(const std::vector<T>& host_data,
                             CudaAccelerationSystem& cuda_system,
                             const std::string& name = "") {
    size_t size = host_data.size() * sizeof(T);
    T* device_ptr = static_cast<T*>(cuda_system.allocate_memory(size, CudaMemoryType::DEVICE, name));
    if (device_ptr) {
        cuda_system.upload_data(device_ptr, host_data.data(), size);
    }
    return device_ptr;
}

/**
 * @brief Launch kernel with automatic configuration
 */
bool launch_optimized(CudaAccelerationSystem& cuda_system,
                      CudaKernelType type,
                      uint32_t element_count,
                      size_t shared_memory_per_thread = 0);

/**
 * @brief Synchronize device and check for errors
 */
bool synchronize_device(CudaAccelerationSystem& cuda_system);

/**
 * @brief Create multiple CUDA streams for concurrent execution
 */
std::vector<cudaStream_t> create_concurrent_streams(CudaAccelerationSystem& cuda_system,
                                                     uint32_t count,
                                                     StreamPriority priority = StreamPriority::NORMAL);

/**
 * @brief Performance benchmarking for CUDA kernels
 */
double benchmark_kernel(CudaAccelerationSystem& cuda_system,
                       CudaKernelType type,
                       uint32_t element_count,
                       uint32_t iterations = 100);

/**
 * @brief Check CUDA device capabilities and print report
 */
void print_device_capabilities(const CudaDeviceInfo& device);

} // namespace cuda_utils

} // namespace gpu
} // namespace turbo_snail