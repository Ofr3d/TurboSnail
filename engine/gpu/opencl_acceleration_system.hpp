/**
 * @file opencl_acceleration_system.hpp
 * @brief Real OpenCL Acceleration System for TurboSnail GPU Slicing
 *
 * This module provides high-performance OpenCL acceleration for compatible GPUs,
 * including optimized kernels for mesh processing, slicing, and path generation.
 * Targets 10-50x speedup over CPU slicing for large models.
 */

#pragma once

#include <CL/cl.h>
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
 * @brief OpenCL kernel types for different operations
 */
enum class OpenCLKernelType {
    TRIANGLE_PLANE_INTERSECTION,  // Core mesh-plane intersection
    LAYER_GENERATION,            // Adaptive layer height calculation
    INFILL_GENERATION,           // Optimized infill pattern generation
    PERIMETER_GENERATION,        // Advanced perimeter path generation
    SUPPORT_GENERATION,          // Intelligent support structure generation
    BOOLEAN_OPERATIONS,          // Fast boolean mesh operations
    MESH_OPTIMIZATION,           // Mesh repair and optimization
    BVH_CONSTRUCTION,            // Bounding Volume Hierarchy construction
    PATH_OPTIMIZATION,           // Toolpath planning and optimization
    COLLISION_DETECTION          // High-speed collision detection
};

/**
 * @brief OpenCL memory types
 */
enum class OpenCLMemoryType {
    DEVICE,           // Device-only memory (fastest access)
    HOST,             // Pageable host memory
    PINNED_HOST,      // Page-locked host memory (fast transfers)
    BUFFER,           // Standard OpenCL buffer
    IMAGE2D,          // 2D image memory
    IMAGE3D           // 3D image memory
};

/**
 * @brief OpenCL device information
 */
struct OpenCLDeviceInfo {
    cl_device_id device_id = nullptr;
    std::string name;
    std::string vendor;
    std::string version;
    std::string driver_version;
    cl_device_type device_type;
    cl_uint compute_units = 0;
    cl_ulong global_memory_size = 0;
    cl_ulong max_memory_allocation = 0;
    size_t max_workgroup_size = 0;
    cl_uint max_clock_frequency = 0;
    cl_bool image_support = CL_FALSE;
    bool is_available = false;
    bool is_available_for_computation = false;

    OpenCLDeviceInfo() = default;
};

/**
 * @brief OpenCL kernel information
 */
struct OpenCLKernelInfo {
    std::string name;
    OpenCLKernelType type;
    cl_kernel kernel = nullptr;
    cl_program program = nullptr;
    bool is_compiled = false;
    size_t preferred_workgroup_size = 256;
    size_t private_memory_usage = 0;
    size_t local_memory_usage = 0;
    std::chrono::steady_clock::time_point last_used;

    OpenCLKernelInfo() = default;
};

/**
 * @brief OpenCL memory buffer information
 */
struct OpenCLMemoryBuffer {
    std::string name;
    cl_mem buffer = nullptr;
    void* host_ptr = nullptr;
    size_t size_bytes = 0;
    OpenCLMemoryType type = OpenCLMemoryType::DEVICE;
    uint32_t access_count = 0;
    std::chrono::steady_clock::time_point last_access;

    OpenCLMemoryBuffer() = default;
};

/**
 * @brief OpenCL performance statistics
 */
struct OpenCLPerformanceStats {
    double kernel_execution_time_ms = 0.0;
    double memory_transfer_time_ms = 0.0;
    double total_gpu_time_ms = 0.0;
    uint64_t total_kernel_launches = 0;
    uint64_t total_work_items_executed = 0;
    size_t device_memory_used_mb = 0;
    size_t host_memory_used_mb = 0;
    float gpu_utilization_percent = 0.0f;
    float memory_bandwidth_gb_s = 0.0f;
    uint32_t kernel_cache_hits = 0;
    uint32_t kernel_cache_misses = 0;
    uint32_t async_operations_completed = 0;

    OpenCLPerformanceStats() = default;
};

/**
 * @brief OpenCL Acceleration System for TurboSnail
 */
class OpenCLAccelerationSystem {
public:
    OpenCLAccelerationSystem();
    ~OpenCLAccelerationSystem();

    // Initialization and configuration
    bool initialize(cl_device_type preferred_device_type = CL_DEVICE_TYPE_GPU);
    void shutdown();
    bool is_initialized() const;

    // Device management
    std::vector<OpenCLDeviceInfo> enumerate_devices() const;
    bool set_device(cl_device_id device_id);
    const OpenCLDeviceInfo& get_current_device() const;
    int get_device_count() const;
    bool is_device_available(cl_device_id device_id) const;

    // Context and command queue management
    cl_context get_context() const { return context_; }
    cl_command_queue get_command_queue() const { return command_queue_; }

    // Memory management
    cl_mem create_buffer(size_t size, cl_mem_flags flags, const std::string& name = "");
    bool release_buffer(cl_mem buffer);
    bool release_buffer_by_name(const std::string& name);

    // Advanced memory operations
    cl_mem create_pinned_buffer(size_t size, cl_mem_flags flags, const std::string& name = "");
    cl_mem create_image2D(cl_image_format format, size_t width, size_t height, const std::string& name = "");

    // Memory operations
    bool write_buffer(cl_mem buffer, const void* host_ptr, size_t size, bool blocking = true);
    bool read_buffer(void* host_ptr, cl_mem buffer, size_t size, bool blocking = true);
    bool copy_buffer(cl_mem dst, cl_mem src, size_t size);
    bool fill_buffer(cl_mem buffer, const void* pattern, size_t pattern_size, size_t size);

    // Kernel management
    bool compile_kernel_from_source(OpenCLKernelType type, const std::string& source,
                                   const std::string& kernel_name);
    bool compile_kernel_from_file(OpenCLKernelType type, const std::string& file_path,
                                 const std::string& kernel_name);
    bool release_kernel(OpenCLKernelType type);

    // Kernel execution
    bool execute_kernel(OpenCLKernelType type, const size_t* global_work_size,
                       const size_t* local_work_size = nullptr,
                       const std::vector<void*>& arguments = {});

    bool execute_kernel_async(OpenCLKernelType type, const size_t* global_work_size,
                            const size_t* local_work_size = nullptr,
                            const std::vector<void*>& arguments = {},
                            std::function<void(bool success)> callback = nullptr);

    // Event management
    cl_event create_event();
    bool wait_for_events(const std::vector<cl_event>& events);
    bool release_event(cl_event event);
    cl_ulong get_event_profiling_info(cl_event event, cl_profiling_info info);

    // Performance monitoring
    const OpenCLPerformanceStats& get_stats() const;
    void reset_stats();
    void enable_profiling(bool enable);

    // Configuration
    void set_optimization_level(int level);  // 0=debug, 1=release, 2=max_performance
    void enable_kernel_cache(bool enable);
    void set_workgroup_size_hint(size_t size);

    // Specialized operations for 3D printing
    bool launch_triangle_intersection_kernel(cl_mem triangle_buffer, cl_mem result_buffer,
                                           size_t triangle_count, float layer_z);

    bool launch_multi_layer_intersection_kernel(cl_mem triangle_buffer, cl_mem result_buffer,
                                               size_t triangle_count, cl_mem layer_heights,
                                               size_t layer_count);

    bool launch_infill_generation_kernel(cl_mem contour_buffer, cl_mem infill_buffer,
                                        size_t contour_size, float density, float angle);

    bool launch_support_generation_kernel(cl_mem mesh_buffer, cl_mem support_buffer,
                                        size_t mesh_size, float overhang_angle);

    // Utility functions
    std::string get_build_log(cl_program program) const;
    std::string get_device_info_string(cl_device_id device) const;
    bool validate_memory_object(cl_mem mem_obj) const;

    // Error handling
    bool get_last_error(std::string& error_message) const;
    void set_error_callback(std::function<void(const std::string&)> callback);

private:
    // OpenCL context and devices
    cl_context context_ = nullptr;
    cl_command_queue command_queue_ = nullptr;
    std::vector<OpenCLDeviceInfo> available_devices_;
    OpenCLDeviceInfo current_device_;
    bool is_initialized_ = false;

    // Kernel management
    std::unordered_map<OpenCLKernelType, OpenCLKernelInfo> kernels_;
    std::mutex kernel_mutex_;

    // Memory management
    std::unordered_map<cl_mem, OpenCLMemoryBuffer> memory_buffers_;
    std::unordered_map<std::string, cl_mem> named_buffers_;
    std::mutex memory_mutex_;

    // Performance monitoring
    OpenCLPerformanceStats stats_;
    bool profiling_enabled_ = false;

    // Configuration
    int optimization_level_ = 1;
    bool kernel_cache_enabled_ = true;
    size_t workgroup_size_hint_ = 256;

    // Error handling
    std::string last_error_;
    std::function<void(const std::string&)> error_callback_;

    // Internal methods
    bool initialize_opencl_platform();
    bool initialize_context_and_queue(cl_device_id device_id);
    void cleanup_opencl_resources();
    bool populate_device_info(cl_device_id device_id, OpenCLDeviceInfo& info);

    bool build_program(cl_program program, const std::string& build_options = "");
    cl_kernel create_kernel(cl_program program, const std::string& kernel_name);
    bool set_kernel_arguments(cl_kernel kernel, const std::vector<void*>& arguments);

    bool calculate_optimal_workgroup_size(cl_kernel kernel, size_t& workgroup_size);
    size_t calculate_global_work_size(size_t element_count, size_t workgroup_size) const;

    void update_performance_stats(const std::string& kernel_name, double execution_time);
    void cleanup_unused_resources();

    // OpenCL error handling
    bool check_cl_error(cl_int error, const std::string& operation) const;
    std::string get_cl_error_string(cl_int error) const;
    void log_error(const std::string& message);
};

/**
 * @brief Convenience functions for OpenCL operations
 */
namespace opencl_utils {

/**
 * @brief Create and initialize device buffer with data
 */
cl_mem create_and_copy_buffer(const void* host_data, size_t size,
                              OpenCLAccelerationSystem& opencl_system,
                              cl_mem_flags flags = CL_MEM_READ_ONLY,
                              const std::string& name = "");

/**
 * @brief Execute kernel with automatic workgroup size calculation
 */
bool execute_with_auto_workgroup(OpenCLAccelerationSystem& opencl_system,
                                OpenCLKernelType type,
                                size_t element_count,
                                const std::vector<void*>& arguments = {});

/**
 * @brief Synchronize command queue and check for errors
 */
bool synchronize_queue(OpenCLAccelerationSystem& opencl_system);

/**
 * @brief Performance benchmarking for OpenCL kernels
 */
double benchmark_kernel(OpenCLAccelerationSystem& opencl_system,
                       OpenCLKernelType type,
                       size_t element_count,
                       uint32_t iterations = 100);

/**
 * @brief Check OpenCL device capabilities and print report
 */
void print_device_capabilities(const OpenCLDeviceInfo& device);

/**
 * @brief Get recommended workgroup size for a device
 */
size_t get_recommended_workgroup_size(const OpenCLDeviceInfo& device);

} // namespace opencl_utils

} // namespace gpu
} // namespace turbo_snail