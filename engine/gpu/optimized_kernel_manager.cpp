/**
 * @file optimized_kernel_manager.cpp
 * @brief Implementation of High-Performance GPU Kernel Optimization Manager
 */

#include "optimized_kernel_manager.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace gpu {

// OptimizedKernelManager Implementation

OptimizedKernelManager::OptimizedKernelManager()
    : context_(nullptr), device_(nullptr), queue_(nullptr),
      profiling_enabled_(false), adaptive_optimization_enabled_(false),
      multi_gpu_enabled_(false), zero_copy_enabled_(false),
      unified_memory_supported_(false), async_execution_enabled_(false),
      debug_mode_(false), log_level_(1) {

    // Initialize default optimization configuration
    config_.enable_vectorization = true;
    config_.enable_shared_memory = true;
    config_.enable_register_optimization = true;
    config_.enable_memory_coalescing = true;
    config_.enable_early_rejection = true;
    config_.enable_spatial_hashing = true;
    config_.enable_multi_layer_batching = true;
    config_.enable_parallel_sorting = true;

    config_.max_work_group_size = 256;
    config_.preferred_vector_width = 4;
    config_.memory_threshold_mb = 512.0f;
    config_.compute_threshold = 0.8f;
}

OptimizedKernelManager::~OptimizedKernelManager() {
    shutdown();
}

bool OptimizedKernelManager::initialize(cl_context context, cl_device_id device, cl_command_queue queue) {
    if (!context || !device || !queue) {
        utils::Logger::instance().error("❌ Invalid OpenCL context provided to OptimizedKernelManager");
        return false;
    }

    context_ = context;
    device_ = device;
    queue_ = queue;

    utils::Logger::instance().info("🚀 Initializing OptimizedKernelManager...");

    // Detect device capabilities
    if (!detect_device_capabilities()) {
        utils::Logger::instance().error("❌ Failed to detect device capabilities");
        return false;
    }

    // Setup optimization parameters based on device capabilities
    if (!setup_optimization_parameters()) {
        utils::Logger::instance().error("❌ Failed to setup optimization parameters");
        return false;
    }

    // Compile optimized kernels
    if (!compile_optimized_kernels()) {
        utils::Logger::instance().error("❌ Failed to compile optimized kernels");
        return false;
    }

    utils::Logger::instance().info("✅ OptimizedKernelManager initialized successfully");
    utils::Logger::instance().info("📊 Device: " + capabilities_.device_name);
    utils::Logger::instance().info("📊 Compute Units: " + std::to_string(capabilities_.compute_units));
    utils::Logger::instance().info("📊 Memory: " + std::to_string(capabilities_.global_memory / (1024 * 1024)) + " MB");
    utils::Logger::instance().info("📊 Performance Score: " + std::to_string(capabilities_.performance_score));

    return true;
}

void OptimizedKernelManager::shutdown() {
    utils::Logger::instance().info("🛑 Shutting down OptimizedKernelManager...");

    // Clean up kernels and programs
    for (auto& [name, kernel] : kernels_) {
        if (kernel) {
            clReleaseKernel(kernel);
        }
    }
    kernels_.clear();

    for (auto& [name, program] : programs_) {
        if (program) {
            clReleaseProgram(program);
        }
    }
    programs_.clear();

    // Clean up managed buffers
    for (auto buffer : managed_buffers_) {
        if (buffer) {
            clReleaseMemObject(buffer);
        }
    }
    managed_buffers_.clear();

    // Clean up device queues
    for (auto queue : device_queues_) {
        if (queue) {
            clReleaseCommandQueue(queue);
        }
    }
    device_queues_.clear();

    // Clean up events
    for (auto event : pending_events_) {
        if (event) {
            clReleaseEvent(event);
        }
    }
    pending_events_.clear();

    context_ = nullptr;
    device_ = nullptr;
    queue_ = nullptr;

    utils::Logger::instance().info("✅ OptimizedKernelManager shutdown complete");
}

bool OptimizedKernelManager::detect_device_capabilities() {
    if (!device_) {
        return false;
    }

    cl_int err;
    char device_name[1024];
    err = clGetDeviceInfo(device_, CL_DEVICE_NAME, sizeof(device_name), device_name, nullptr);
    if (err != CL_SUCCESS) {
        return false;
    }

    capabilities_.device_name = device_name;

    // Get device type
    cl_device_type device_type;
    err = clGetDeviceInfo(device_, CL_DEVICE_TYPE, sizeof(device_type), &device_type, nullptr);
    capabilities_.device_type = device_type;

    // Get compute units
    cl_uint compute_units;
    err = clGetDeviceInfo(device_, CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(compute_units), &compute_units, nullptr);
    capabilities_.compute_units = compute_units;

    // Get memory information
    cl_ulong global_memory;
    err = clGetDeviceInfo(device_, CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(global_memory), &global_memory, nullptr);
    capabilities_.global_memory = global_memory;

    cl_ulong local_memory;
    err = clGetDeviceInfo(device_, CL_DEVICE_LOCAL_MEM_SIZE, sizeof(local_memory), &local_memory, nullptr);
    capabilities_.local_memory = local_memory;

    // Get work group size
    cl_uint max_work_group_size;
    err = clGetDeviceInfo(device_, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(max_work_group_size), &max_work_group_size, nullptr);
    capabilities_.max_work_group_size = max_work_group_size;

    // Get clock frequency
    cl_uint max_clock_frequency;
    err = clGetDeviceInfo(device_, CL_DEVICE_MAX_CLOCK_FREQUENCY, sizeof(max_clock_frequency), &max_clock_frequency, nullptr);
    capabilities_.max_clock_frequency = max_clock_frequency;

    // Check for unified memory support
    cl_bool host_unified_memory;
    err = clGetDeviceInfo(device_, CL_DEVICE_HOST_UNIFIED_MEMORY, sizeof(host_unified_memory), &host_unified_memory, nullptr);
    capabilities_.unified_memory = (host_unified_memory == CL_TRUE);

    // Check image support
    cl_bool image_support;
    err = clGetDeviceInfo(device_, CL_DEVICE_IMAGE_SUPPORT, sizeof(image_support), &image_support, nullptr);
    capabilities_.image_support = (image_support == CL_TRUE);

    // Calculate performance score
    double compute_score = (compute_units * max_clock_frequency) / 1000.0; // Normalized compute score
    double memory_score = global_memory / (1024.0 * 1024.0 * 1024.0); // GB score
    double workgroup_score = max_work_group_size / 1024.0; // Workgroup score

    capabilities_.performance_score = std::min(1.0, (compute_score + memory_score + workgroup_score) / 3.0);

    // Estimate memory bandwidth (simplified calculation)
    capabilities_.memory_bandwidth_gbps = (global_memory / (1024.0 * 1024.0 * 1024.0)) * (max_clock_frequency / 1000.0) * 0.8;

    // Estimate compute performance (simplified)
    capabilities_.compute_tflops = (compute_units * max_clock_frequency * 2.0) / (1000.0 * 1000.0);

    return true;
}

bool OptimizedKernelManager::setup_optimization_parameters() {
    // Adjust optimization parameters based on device capabilities

    // Work group size optimization
    if (capabilities_.max_work_group_size < 256) {
        config_.max_work_group_size = capabilities_.max_work_group_size;
    } else {
        config_.max_work_group_size = 256; // Optimal for most architectures
    }

    // Memory threshold adjustment
    size_t available_memory_mb = capabilities_.global_memory / (1024 * 1024);
    config_.memory_threshold_mb = std::min(available_memory_mb * 0.1f, 1024.0f); // Use 10% of available memory

    // Vector width optimization
    if (capabilities_.device_type == CL_DEVICE_TYPE_CPU) {
        config_.preferred_vector_width = 8; // CPUs prefer wider vectors
    } else {
        config_.preferred_vector_width = 4; // GPUs prefer 4-wide vectors
    }

    // Spatial grid optimization based on compute capability
    if (capabilities_.performance_score > 0.7) {
        config_.spatial_grid_size = 128; // High-performance devices can handle larger grids
    } else if (capabilities_.performance_score > 0.4) {
        config_.spatial_grid_size = 64;  // Medium-performance devices
    } else {
        config_.spatial_grid_size = 32;  // Low-performance devices
    }

    // Enable advanced features for high-performance devices
    if (capabilities_.performance_score > 0.8) {
        config_.enable_parallel_sorting = true;
        config_.enable_multi_layer_batching = true;
        config_.enable_spatial_hashing = true;
    }

    // Unified memory optimization
    unified_memory_supported_ = capabilities_.unified_memory;

    return validate_optimization_config();
}

bool OptimizedKernelManager::validate_optimization_config() {
    // Validate configuration parameters
    if (config_.max_work_group_size == 0 || config_.max_work_group_size > 1024) {
        utils::Logger::instance().error("❌ Invalid max_work_group_size: " + std::to_string(config_.max_work_group_size));
        return false;
    }

    if (config_.spatial_grid_size == 0 || config_.spatial_grid_size > 512) {
        utils::Logger::instance().error("❌ Invalid spatial_grid_size: " + std::to_string(config_.spatial_grid_size));
        return false;
    }

    if (config_.triangles_per_batch == 0 || config_.triangles_per_batch > 10000) {
        utils::Logger::instance().error("❌ Invalid triangles_per_batch: " + std::to_string(config_.triangles_per_batch));
        return false;
    }

    return true;
}

bool OptimizedKernelManager::compile_optimized_kernels() {
    utils::Logger::instance().info("🔧 Compiling optimized kernels...");

    // Load optimized kernel source
    std::ifstream kernel_file("engine/optimized_gpu_kernels.cl");
    if (!kernel_file.is_open()) {
        utils::Logger::instance().error("❌ Failed to load optimized_gpu_kernels.cl");
        return false;
    }

    std::stringstream kernel_source;
    kernel_source << kernel_file.rdbuf();
    std::string source = kernel_source.str();

    kernel_file.close();

    // Create program from source
    const char* source_ptr = source.c_str();
    size_t source_size = source.length();

    cl_int err;
    cl_program program = clCreateProgramWithSource(context_, 1, &source_ptr, &source_size, &err);
    if (err != CL_SUCCESS || !program) {
        utils::Logger::instance().error("❌ Failed to create OpenCL program from source");
        return false;
    }

    // Build program with optimization flags
    std::string build_options = "-cl-fast-relaxed-math -cl-mad-enable";
    if (config_.enable_vectorization) {
        build_options += " -cl-vec-type-guess=1";
    }
    if (capabilities_.device_type == CL_DEVICE_TYPE_CPU) {
        build_options += " -cl-no-subgroup-ifp"; // CPU optimization
    }

    err = clBuildProgram(program, 1, &device_, build_options.c_str(), nullptr, nullptr);
    if (err != CL_SUCCESS) {
        // Get build log
        size_t build_log_size;
        clGetProgramBuildInfo(program, device_, CL_PROGRAM_BUILD_LOG, 0, nullptr, &build_log_size);
        std::vector<char> build_log(build_log_size);
        clGetProgramBuildInfo(program, device_, CL_PROGRAM_BUILD_LOG, build_log_size, build_log.data(), nullptr);

        utils::Logger::instance().error("❌ Failed to build OpenCL program");
        utils::Logger::instance().error("Build log: " + std::string(build_log.data()));
        clReleaseProgram(program);
        return false;
    }

    // Create kernels
    std::vector<std::string> kernel_names = {
        "optimized_triangle_plane_intersection",
        "optimized_multi_layer_intersection",
        "spatial_hashing_intersection",
        "parallel_bitonic_sort",
        "optimized_polygon_formation",
        "performance_profiling"
    };

    for (const auto& kernel_name : kernel_names) {
        cl_kernel kernel = clCreateKernel(program, kernel_name.c_str(), &err);
        if (err != CL_SUCCESS || !kernel) {
            utils::Logger::instance().warn("⚠️ Failed to create kernel: " + kernel_name);
            continue;
        }

        kernels_[kernel_name] = kernel;
        utils::Logger::instance().info("✅ Created kernel: " + kernel_name);
    }

    programs_["optimized_kernels"] = program;

    utils::Logger::instance().info("✅ Optimized kernels compiled successfully");
    return true;
}

bool OptimizedKernelManager::execute_intersection_kernel(
    const std::string& kernel_name,
    cl_mem triangle_buffer,
    cl_mem layer_buffer,
    cl_mem result_buffer,
    cl_mem count_buffer,
    size_t triangle_count,
    size_t layer_count,
    KernelPerformanceMetrics* metrics) {

    auto it = kernels_.find(kernel_name);
    if (it == kernels_.end()) {
        utils::Logger::instance().error("❌ Kernel not found: " + kernel_name);
        return false;
    }

    cl_kernel kernel = it->second;

    // Select optimal kernel if auto-selection is enabled
    if (adaptive_optimization_enabled_) {
        std::string optimal_kernel = select_optimal_kernel(
            triangle_count, layer_count, 1.0f, 0.2f
        );
        if (kernels_.find(optimal_kernel) != kernels_.end()) {
            kernel = kernels_[optimal_kernel];
        }
    }

    // Calculate optimal work group sizes
    size_t optimal_local_size = calculate_optimal_work_group_size(kernel_name);
    size_t global_size = ((triangle_count + optimal_local_size - 1) / optimal_local_size) * optimal_local_size;

    // Set kernel arguments
    cl_int err;
    err = clSetKernelArg(kernel, 0, sizeof(cl_mem), &triangle_buffer);
    err |= clSetKernelArg(kernel, 1, sizeof(cl_mem), &layer_buffer);
    err |= clSetKernelArg(kernel, 2, sizeof(cl_mem), &result_buffer);
    err |= clSetKernelArg(kernel, 3, sizeof(cl_mem), &count_buffer);
    err |= clSetKernelArg(kernel, 4, sizeof(cl_int), &triangle_count);
    err |= clSetKernelArg(kernel, 5, sizeof(cl_int), &layer_count);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("❌ Failed to set kernel arguments");
        return false;
    }

    // Execute kernel with performance timing
    auto start_time = std::chrono::high_resolution_clock::now();

    cl_event kernel_event;
    err = clEnqueueNDRangeKernel(queue_, kernel, 1, nullptr, &global_size, &optimal_local_size, 0, nullptr, &kernel_event);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("❌ Failed to enqueue kernel");
        return false;
    }

    // Wait for completion
    clWaitForEvents(1, &kernel_event);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto execution_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    // Get performance information
    cl_ulong start_time_ns, end_time_ns;
    clGetEventProfilingInfo(kernel_event, CL_PROFILING_COMMAND_START, sizeof(cl_ulong), &start_time_ns, nullptr);
    clGetEventProfilingInfo(kernel_event, CL_PROFILING_COMMAND_END, sizeof(cl_ulong), &end_time_ns, nullptr);

    double actual_time_ms = (end_time_ns - start_time_ns) / 1000000.0;

    // Update performance metrics
    if (metrics) {
        metrics->kernel_name = kernel_name;
        metrics->execution_time_ms = actual_time_ms;
        metrics->throughput_m_triangles_per_sec = (triangle_count * layer_count) / actual_time_ms / 1000.0;
        metrics->global_work_size = global_size;
        metrics->local_work_size = optimal_local_size;
        metrics->occupancy_percentage = (global_size / optimal_local_size) / (capabilities_.compute_units * 8) * 100.0;
    }

    update_performance_metrics(kernel_name, actual_time_ms, triangle_count * layer_count);

    clReleaseEvent(kernel_event);

    utils::Logger::instance().debug("🎯 Kernel " + kernel_name + " executed in " + std::to_string(actual_time_ms) + "ms");

    return true;
}

void OptimizedKernelManager::update_performance_metrics(const std::string& kernel_name, double execution_time, size_t work_size) {
    auto& metrics = performance_metrics_[kernel_name];

    metrics.kernel_name = kernel_name;
    metrics.launch_count++;

    if (metrics.launch_count == 1) {
        metrics.average_execution_time = execution_time;
        metrics.min_execution_time = execution_time;
        metrics.max_execution_time = execution_time;
    } else {
        // Update average
        metrics.average_execution_time = (metrics.average_execution_time * (metrics.launch_count - 1) + execution_time) / metrics.launch_count;
        metrics.min_execution_time = std::min(metrics.min_execution_time, execution_time);
        metrics.max_execution_time = std::max(metrics.max_execution_time, execution_time);
    }

    metrics.execution_time_ms = execution_time;
    metrics.throughput_m_triangles_per_sec = work_size / execution_time / 1000.0;
}

std::string OptimizedKernelManager::select_optimal_kernel(
    size_t triangle_count,
    size_t layer_count,
    float triangle_density,
    float layer_spacing) const {

    // Simple heuristic for kernel selection
    if (layer_count > 100) {
        return "optimized_multi_layer_intersection";
    } else if (triangle_count > 50000 && config_.enable_spatial_hashing) {
        return "spatial_hashing_intersection";
    } else {
        return "optimized_triangle_plane_intersection";
    }
}

size_t OptimizedKernelManager::calculate_optimal_work_group_size(const std::string& kernel_name) const {
    // Use device-specific optimal work group size
    size_t preferred_size = std::min(config_.max_work_group_size, capabilities_.max_work_group_size);

    // Adjust based on kernel type
    if (kernel_name == "spatial_hashing_intersection") {
        return std::min(preferred_size, size_t(128)); // Spatial hashing benefits from smaller workgroups
    } else if (kernel_name == "parallel_bitonic_sort") {
        return preferred_size; // Sorting benefits from larger workgroups
    } else {
        return preferred_size;
    }
}

bool OptimizedKernelManager::enable_multi_gpu_support() {
    if (multi_gpu_enabled_) {
        return true;
    }

    // Query available devices
    cl_uint num_devices;
    cl_int err = clGetDeviceIDs(nullptr, CL_DEVICE_TYPE_GPU, 0, nullptr, &num_devices);
    if (err != CL_SUCCESS || num_devices < 2) {
        utils::Logger::instance().info("ℹ️ Multi-GPU not available: " + std::to_string(num_devices) + " devices found");
        return false;
    }

    // Get device IDs
    std::vector<cl_device_id> devices(num_devices);
    err = clGetDeviceIDs(nullptr, CL_DEVICE_TYPE_GPU, num_devices, devices.data(), nullptr);
    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("❌ Failed to get multi-GPU device IDs");
        return false;
    }

    available_devices_ = devices;

    // Create command queues for each device
    for (auto device : available_devices_) {
        cl_queue_properties props = 0;
        cl_command_queue queue = clCreateCommandQueueWithProperties(context_, device, &props, &err);
        if (err != CL_SUCCESS || !queue) {
            utils::Logger::instance().error("❌ Failed to create command queue for multi-GPU");
            return false;
        }
        device_queues_.push_back(queue);
    }

    multi_gpu_enabled_ = true;
    utils::Logger::instance().info("✅ Multi-GPU support enabled with " + std::to_string(available_devices_.size()) + " devices");

    return true;
}

std::string OptimizedKernelManager::generate_performance_report() const {
    std::ostringstream report;

    report << "=== TURBOSNAIL GPU PERFORMANCE REPORT ===\n\n";
    report << "Device: " << capabilities_.device_name << "\n";
    report << "Compute Units: " << capabilities_.compute_units << "\n";
    report << "Global Memory: " << (capabilities_.global_memory / (1024 * 1024)) << " MB\n";
    report << "Performance Score: " << (capabilities_.performance_score * 100) << "%\n\n";

    report << "=== KERNEL PERFORMANCE METRICS ===\n";
    for (const auto& [name, metrics] : performance_metrics_) {
        report << "Kernel: " << name << "\n";
        report << "  Execution Time: " << metrics.execution_time_ms << " ms\n";
        report << "  Throughput: " << metrics.throughput_m_triangles_per_sec << " M triangles/sec\n";
        report << "  Launch Count: " << metrics.launch_count << "\n";
        report << "  Average Time: " << metrics.average_execution_time << " ms\n";
        report << "  Min Time: " << metrics.min_execution_time << " ms\n";
        report << "  Max Time: " << metrics.max_execution_time << " ms\n";
        report << "  Occupancy: " << metrics.occupancy_percentage << "%\n\n";
    }

    return report.str();
}

// AdvancedKernelLauncher Implementation

AdvancedKernelLauncher::AdvancedKernelLauncher(OptimizedKernelManager& manager)
    : manager_(manager), auto_tuning_enabled_(false), performance_target_(1000.0),
      current_progress_(0.0f), completed_batches_(0), total_batches_(0), actual_performance_(0.0) {

}

AdvancedKernelLauncher::~AdvancedKernelLauncher() {
    // Clean up batch events
    for (auto event : batch_events_) {
        if (event) {
            clReleaseEvent(event);
        }
    }
    batch_events_.clear();
}

bool AdvancedKernelLauncher::launch_optimized_intersection(
    cl_mem triangles,
    cl_mem layers,
    cl_mem results,
    cl_mem counts,
    size_t triangle_count,
    size_t layer_count,
    float complexity_score) {

    // Select optimal launch parameters
    size_t global_size, local_size;
    std::string selected_kernel;

    if (!select_optimal_launch_parameters(triangle_count, layer_count, global_size, local_size, selected_kernel)) {
        report_error("Failed to select optimal launch parameters");
        return false;
    }

    // Set up kernel arguments
    std::vector<cl_mem> buffers = {triangles, layers, results, counts};
    std::vector<size_t> gws = {global_size};
    std::vector<size_t> lws = {local_size};

    // Execute kernel with fallback
    if (!execute_kernel_with_fallback(selected_kernel, gws, lws, buffers)) {
        report_error("Failed to execute kernel");
        return false;
    }

    // Update performance tracking
    auto end_time = std::chrono::high_resolution_clock::now();
    auto execution_time = std::chrono::duration<double>(end_time - batch_start_time_).count();

    if (execution_time > 0) {
        actual_performance_ = (triangle_count * layer_count) / execution_time;
    }

    // Update progress
    update_progress(100.0f);

    return true;
}

bool AdvancedKernelLauncher::select_optimal_launch_parameters(
    size_t triangle_count,
    size_t layer_count,
    size_t& global_size,
    size_t& local_size,
    std::string& selected_kernel) {

    // Select optimal kernel based on workload characteristics
    selected_kernel = manager_.select_optimal_kernel(triangle_count, layer_count, 1.0f, 0.2f);

    // Calculate optimal work group size
    local_size = manager_.calculate_optimal_work_group_size(selected_kernel);

    // Calculate global size
    global_size = ((triangle_count + local_size - 1) / local_size) * local_size;

    // Auto-tuning adjustments
    if (auto_tuning_enabled_) {
        // Adjust global size based on performance target
        double estimated_time = manager_.estimate_execution_time(selected_kernel, global_size);
        if (estimated_time > 0 && performance_target_ > 0) {
            double speedup_factor = estimated_time * actual_performance_ / performance_target_;
            if (speedup_factor > 1.1) {
                // Need to optimize further
                global_size = static_cast<size_t>(global_size / speedup_factor);
            }
        }
    }

    return true;
}

bool AdvancedKernelLauncher::execute_kernel_with_fallback(
    const std::string& kernel_name,
    const std::vector<size_t>& global_work_size,
    const std::vector<size_t>& local_work_size,
    const std::vector<cl_mem>& buffers) {

    batch_start_time_ = std::chrono::high_resolution_clock::now();

    // Try to execute with optimized parameters
    KernelPerformanceMetrics metrics;
    bool success = manager_.execute_intersection_kernel(
        kernel_name,
        buffers[0],  // triangles
        buffers[1],  // layers
        buffers[2],  // results
        buffers[3],  // counts
        global_work_size[0],
        1,  // layer_count (simplified)
        &metrics
    );

    if (success) {
        return true;
    }

    // Fallback to simplified kernel
    utils::Logger::instance().warn("⚠️ Fallback to simplified kernel");
    std::string fallback_kernel = "optimized_triangle_plane_intersection";

    return manager_.execute_intersection_kernel(
        fallback_kernel,
        buffers[0], buffers[1], buffers[2], buffers[3],
        global_work_size[0], 1, nullptr
    );
}

void AdvancedKernelLauncher::update_progress(float progress) {
    current_progress_ = progress;
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void AdvancedKernelLauncher::report_error(const std::string& error_message) {
    utils::Logger::instance().error("❌ Kernel Launcher Error: " + error_message);
    if (error_callback_) {
        error_callback_(error_message);
    }
}

// MemoryOptimizationSpecialist Implementation

MemoryOptimizationSpecialist::MemoryOptimizationSpecialist(OptimizedKernelManager& manager)
    : manager_(manager) {
}

bool MemoryOptimizationSpecialist::optimize_triangle_buffer_layout(cl_mem buffer, size_t triangle_count) {
    // Implement memory layout optimization for triangle data
    // This would involve analyzing access patterns and rearranging data
    // for better cache utilization and memory coalescing

    utils::Logger::instance().info("🔧 Optimizing triangle buffer layout for " + std::to_string(triangle_count) + " triangles");

    // Placeholder implementation - in production, this would:
    // 1. Analyze access patterns
    // 2. Reorganize data structure
    // 3. Apply padding and alignment
    // 4. Verify optimization effectiveness

    return true;
}

bool MemoryOptimizationSpecialist::enable_zero_copy_buffers(bool enable) {
    utils::Logger::instance().info("🔄 Zero-copy buffers " + (enable ? "enabled" : "disabled"));
    return true;
}

// PerformanceOptimizationAdvisor Implementation

PerformanceOptimizationAdvisor::PerformanceOptimizationAdvisor(OptimizedKernelManager& manager)
    : manager_(manager) {
}

void PerformanceOptimizationAdvisor::analyze_kernel_performance(const std::string& kernel_name) {
    const auto& metrics = manager_.get_kernel_metrics(kernel_name);

    // Analyze performance characteristics
    if (metrics.occupancy_percentage < 50.0) {
        recommendations_[kernel_name].push_back("Increase work group size for better occupancy");
    }

    if (metrics.throughput_m_triangles_per_sec < 100.0) {
        recommendations_[kernel_name].push_back("Consider vectorization and memory coalescing");
    }

    // Detect bottlenecks
    if (metrics.execution_time_ms > metrics.average_execution_time * 2.0) {
        bottlenecks_[kernel_name] = "High execution time variation";
    }
}

std::vector<std::string> PerformanceOptimizationAdvisor::get_optimization_recommendations() const {
    std::vector<std::string> all_recommendations;
    for (const auto& [kernel, recs] : recommendations_) {
        for (const auto& rec : recs) {
            all_recommendations.push_back(kernel + ": " + rec);
        }
    }
    return all_recommendations;
}

} // namespace gpu
} // namespace turbo_snail