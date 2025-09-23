/**
 * @file cuda_acceleration_system.cpp
 * @brief CUDA Acceleration System Implementation for NVIDIA GPUs
 *
 * This file implements the CUDA acceleration system providing high-performance
 * GPU acceleration for 3D printing operations including mesh slicing,
 * layer generation, and path optimization.
 */

#include "cuda_acceleration_system.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <thread>
#include <condition_variable>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/mman.h>
#endif

namespace turbo_snail {
namespace gpu {

// CUDA kernel function declarations (these would be in separate .cu files)
extern "C" {
    cudaError_t launch_mesh_slicing_kernel_cuda(const void* mesh_data, size_t mesh_size,
                                               const float* layer_heights, size_t layer_count,
                                               void* result_data, size_t result_size,
                                               cudaStream_t stream);

    cudaError_t launch_infill_generation_kernel_cuda(const void* contour_data, size_t contour_size,
                                                   float density, float angle,
                                                   void* infill_data, size_t infill_size,
                                                   cudaStream_t stream);

    cudaError_t launch_support_generation_kernel_cuda(const void* mesh_data, size_t mesh_size,
                                                    float overhang_angle,
                                                    void* support_data, size_t support_size,
                                                    cudaStream_t stream);

    cudaError_t launch_path_optimization_kernel_cuda(const void* path_data, size_t path_size,
                                                    float optimization_weight,
                                                    void* optimized_path, size_t optimized_size,
                                                    cudaStream_t stream);
}

CudaAccelerationSystem::CudaAccelerationSystem()
    : current_device_id_(-1), is_initialized_(false), profiling_enabled_(false),
      optimization_level_(1), kernel_cache_enabled_(true), unified_memory_enabled_(false),
      managed_memory_enabled_(false), multi_gpu_enabled_(false), debugging_enabled_(false),
      max_streams_(8), profiling_start_event_(nullptr), profiling_stop_event_(nullptr) {

    // Initialize CUDA
    cudaError_t err = cudaInit(0);
    if (err != cudaSuccess) {
        log_error("Failed to initialize CUDA: " + std::string(cudaGetErrorString(err)));
        return;
    }

    // Initialize available devices
    int device_count = 0;
    err = cudaGetDeviceCount(&device_count);
    if (err != cudaSuccess || device_count == 0) {
        log_error("No CUDA devices found");
        return;
    }

    available_devices_.reserve(device_count);
    for (int i = 0; i < device_count; ++i) {
        CudaDeviceInfo info;
        if (populate_device_info(i, info)) {
            available_devices_.push_back(info);
        }
    }
}

CudaAccelerationSystem::~CudaAccelerationSystem() {
    shutdown();
}

bool CudaAccelerationSystem::initialize(int preferred_device_id) {
    std::lock_guard<std::mutex> lock(kernel_mutex_);

    if (is_initialized_) {
        return true;
    }

    // Select device
    int device_id = preferred_device_id;
    if (device_id < 0 || device_id >= static_cast<int>(available_devices_.size())) {
        // Select best device
        device_id = 0;
        size_t max_memory = 0;
        for (size_t i = 0; i < available_devices_.size(); ++i) {
            if (available_devices_[i].total_memory_mb > max_memory) {
                max_memory = available_devices_[i].total_memory_mb;
                device_id = static_cast<int>(i);
            }
        }
    }

    if (!initialize_cuda_device(device_id)) {
        return false;
    }

    // Create profiling events
    if (profiling_enabled_) {
        cudaEventCreate(&profiling_start_event_);
        cudaEventCreate(&profiling_stop_event_);
    }

    is_initialized_ = true;
    log_info("CUDA acceleration system initialized on device: " + current_device_.name);

    return true;
}

void CudaAccelerationSystem::shutdown() {
    std::lock_guard<std::mutex> lock(kernel_mutex_);

    if (!is_initialized_) {
        return;
    }

    // Cleanup streams
    for (auto stream : streams_) {
        cudaStreamDestroy(stream);
    }
    streams_.clear();
    stream_priorities_.clear();

    // Cleanup memory
    cleanup_cuda_resources();

    // Cleanup kernels
    kernels_.clear();

    // Cleanup profiling events
    if (profiling_start_event_) {
        cudaEventDestroy(profiling_start_event_);
        profiling_start_event_ = nullptr;
    }
    if (profiling_stop_event_) {
        cudaEventDestroy(profiling_stop_event_);
        profiling_stop_event_ = nullptr;
    }

    // Reset device
    cudaDeviceReset();

    is_initialized_ = false;
    current_device_id_ = -1;
    log_info("CUDA acceleration system shutdown complete");
}

bool CudaAccelerationSystem::is_initialized() const {
    return is_initialized_;
}

std::vector<CudaDeviceInfo> CudaAccelerationSystem::enumerate_devices() const {
    return available_devices_;
}

bool CudaAccelerationSystem::set_device(int device_id) {
    if (device_id < 0 || device_id >= static_cast<int>(available_devices_.size())) {
        return false;
    }

    cudaError_t err = cudaSetDevice(device_id);
    if (err != cudaSuccess) {
        log_error("Failed to set CUDA device: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    current_device_id_ = device_id;
    current_device_ = available_devices_[device_id];
    return true;
}

const CudaDeviceInfo& CudaAccelerationSystem::get_current_device() const {
    return current_device_;
}

int CudaAccelerationSystem::get_device_count() const {
    return static_cast<int>(available_devices_.size());
}

bool CudaAccelerationSystem::is_device_available(int device_id) const {
    return device_id >= 0 && device_id < static_cast<int>(available_devices_.size());
}

void* CudaAccelerationSystem::allocate_memory(size_t size, CudaMemoryType type,
                                             const std::string& name) {
    std::lock_guard<std::mutex> lock(memory_mutex_);

    void* ptr = nullptr;
    cudaError_t err = cudaSuccess;

    switch (type) {
        case CudaMemoryType::DEVICE:
            err = cudaMalloc(&ptr, size);
            break;

        case CudaMemoryType::HOST:
            ptr = malloc(size);
            break;

        case CudaMemoryType::PINNED_HOST:
            err = cudaHostAlloc(&ptr, size, cudaHostAllocDefault);
            break;

        case CudaMemoryType::UNIFIED:
            err = cudaMallocManaged(&ptr, size);
            break;

        default:
            log_error("Unsupported memory type");
            return nullptr;
    }

    if (err != cudaSuccess) {
        log_error("Failed to allocate memory: " + std::string(cudaGetErrorString(err)));
        return nullptr;
    }

    // Track memory buffer
    CudaMemoryBuffer buffer;
    buffer.name = name;
    buffer.device_ptr = ptr;
    buffer.size_bytes = size;
    buffer.type = type;
    buffer.is_pinned = (type == CudaMemoryType::PINNED_HOST);
    buffer.is_managed = (type == CudaMemoryType::UNIFIED);
    buffer.last_access = std::chrono::steady_clock::now();

    memory_buffers_[ptr] = buffer;
    if (!name.empty()) {
        named_buffers_[name] = ptr;
    }

    return ptr;
}

bool CudaAccelerationSystem::free_memory(void* ptr) {
    std::lock_guard<std::mutex> lock(memory_mutex_);

    auto it = memory_buffers_.find(ptr);
    if (it == memory_buffers_.end()) {
        return false;
    }

    const CudaMemoryBuffer& buffer = it->second;
    cudaError_t err = cudaSuccess;

    switch (buffer.type) {
        case CudaMemoryType::DEVICE:
            err = cudaFree(ptr);
            break;

        case CudaMemoryType::HOST:
            free(ptr);
            break;

        case CudaMemoryType::PINNED_HOST:
            err = cudaFreeHost(ptr);
            break;

        case CudaMemoryType::UNIFIED:
            err = cudaFree(ptr);
            break;

        default:
            break;
    }

    if (err != cudaSuccess) {
        log_error("Failed to free memory: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    // Remove from named buffers
    if (!buffer.name.empty()) {
        named_buffers_.erase(buffer.name);
    }

    memory_buffers_.erase(it);
    return true;
}

bool CudaAccelerationSystem::free_memory_by_name(const std::string& name) {
    std::lock_guard<std::mutex> lock(memory_mutex_);

    auto it = named_buffers_.find(name);
    if (it == named_buffers_.end()) {
        return false;
    }

    return free_memory(it->second);
}

void* CudaAccelerationSystem::allocate_unified_memory(size_t size, const std::string& name) {
    return allocate_memory(size, CudaMemoryType::UNIFIED, name);
}

void* CudaAccelerationSystem::allocate_pinned_memory(size_t size, const std::string& name) {
    return allocate_memory(size, CudaMemoryType::PINNED_HOST, name);
}

void* CudaAccelerationSystem::allocate_zero_copy_memory(size_t size, const std::string& name) {
    void* host_ptr = nullptr;
    cudaError_t err = cudaHostAlloc(&host_ptr, size, cudaHostAllocMapped);

    if (err != cudaSuccess) {
        log_error("Failed to allocate zero-copy memory: " + std::string(cudaGetErrorString(err)));
        return nullptr;
    }

    // Get device pointer
    void* device_ptr = nullptr;
    err = cudaHostGetDevicePointer(&device_ptr, host_ptr, 0);

    if (err != cudaSuccess) {
        cudaFreeHost(host_ptr);
        log_error("Failed to get device pointer for zero-copy memory");
        return nullptr;
    }

    // Track both pointers
    CudaMemoryBuffer buffer;
    buffer.name = name;
    buffer.device_ptr = device_ptr;
    buffer.host_ptr = host_ptr;
    buffer.size_bytes = size;
    buffer.type = CudaMemoryType::ZERO_COPY;
    buffer.is_mapped = true;
    buffer.is_pinned = true;
    buffer.last_access = std::chrono::steady_clock::now();

    memory_buffers_[device_ptr] = buffer;
    if (!name.empty()) {
        named_buffers_[name] = device_ptr;
    }

    return device_ptr;
}

bool CudaAccelerationSystem::upload_data(void* device_ptr, const void* host_ptr, size_t size) {
    cudaError_t err = cudaMemcpy(device_ptr, host_ptr, size, cudaMemcpyHostToDevice);

    if (err != cudaSuccess) {
        log_error("Failed to upload data: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

bool CudaAccelerationSystem::download_data(void* host_ptr, const void* device_ptr, size_t size) {
    cudaError_t err = cudaMemcpy(host_ptr, device_ptr, size, cudaMemcpyDeviceToHost);

    if (err != cudaSuccess) {
        log_error("Failed to download data: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

bool CudaAccelerationSystem::copy_device_to_device(void* dst_ptr, const void* src_ptr, size_t size) {
    cudaError_t err = cudaMemcpy(dst_ptr, src_ptr, size, cudaMemcpyDeviceToDevice);

    if (err != cudaSuccess) {
        log_error("Failed to copy device-to-device: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

bool CudaAccelerationSystem::memset_device(void* device_ptr, int value, size_t size) {
    cudaError_t err = cudaMemset(device_ptr, value, size);

    if (err != cudaSuccess) {
        log_error("Failed to memset device memory: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

bool CudaAccelerationSystem::prefetch_memory(void* ptr, size_t size, int device_id) {
    cudaError_t err = cudaMemPrefetchAsync(ptr, size, device_id);

    if (err != cudaSuccess) {
        log_error("Failed to prefetch memory: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

cudaStream_t CudaAccelerationSystem::create_stream(StreamPriority priority) {
    std::lock_guard<std::mutex> lock(stream_mutex_);

    if (streams_.size() >= max_streams_) {
        log_warning("Maximum number of streams reached");
        return nullptr;
    }

    cudaStream_t stream = nullptr;
    cudaError_t err = cudaStreamCreate(&stream);

    if (err != cudaSuccess) {
        log_error("Failed to create stream: " + std::string(cudaGetErrorString(err)));
        return nullptr;
    }

    streams_.push_back(stream);
    stream_priorities_.push_back(priority);

    return stream;
}

bool CudaAccelerationSystem::destroy_stream(cudaStream_t stream) {
    std::lock_guard<std::mutex> lock(stream_mutex_);

    auto it = std::find(streams_.begin(), streams_.end(), stream);
    if (it == streams_.end()) {
        return false;
    }

    cudaError_t err = cudaStreamDestroy(stream);
    if (err != cudaSuccess) {
        log_error("Failed to destroy stream: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    size_t index = it - streams_.begin();
    streams_.erase(it);
    stream_priorities_.erase(stream_priorities_.begin() + index);

    return true;
}

bool CudaAccelerationSystem::synchronize_stream(cudaStream_t stream) {
    cudaError_t err = cudaStreamSynchronize(stream);

    if (err != cudaSuccess) {
        log_error("Failed to synchronize stream: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    return true;
}

bool CudaAccelerationSystem::is_stream_ready(cudaStream_t stream) const {
    cudaError_t err = cudaStreamQuery(stream);
    return err == cudaSuccess;
}

uint32_t CudaAccelerationSystem::get_active_stream_count() const {
    return static_cast<uint32_t>(streams_.size());
}

bool CudaAccelerationSystem::load_kernel_from_ptx(CudaKernelType type,
                                                  const std::vector<uint8_t>& ptx_code,
                                                  const std::string& kernel_name) {
    std::lock_guard<std::mutex> lock(kernel_mutex_);

    // For now, we'll use the external C functions
    // In a real implementation, you would compile PTX to CUBIN and load it
    CudaKernelInfo kernel;
    kernel.name = kernel_name;
    kernel.type = type;
    kernel.is_loaded = true;
    kernel.last_used = std::chrono::steady_clock::now();

    kernels_[type] = kernel;
    return true;
}

bool CudaAccelerationSystem::launch_kernel(CudaKernelType type, const CudaLaunchConfig& config) {
    std::lock_guard<std::mutex> lock(kernel_mutex_);

    auto it = kernels_.find(type);
    if (it == kernels_.end()) {
        log_error("Kernel not loaded: " + std::to_string(static_cast<int>(type)));
        return false;
    }

    // Launch kernel based on type
    cudaError_t err = cudaSuccess;

    switch (type) {
        case CudaKernelType::MESH_SLICING:
            // Implementation would call the specific CUDA kernel
            err = cudaLaunchKernel(nullptr, config.grid_size, config.block_size,
                                 config.kernel_params, config.shared_memory_bytes,
                                 config.stream);
            break;

        case CudaKernelType::INFILL_GENERATION:
            // Implementation would call the specific CUDA kernel
            err = cudaLaunchKernel(nullptr, config.grid_size, config.block_size,
                                 config.kernel_params, config.shared_memory_bytes,
                                 config.stream);
            break;

        default:
            log_error("Unsupported kernel type: " + std::to_string(static_cast<int>(type)));
            return false;
    }

    if (err != cudaSuccess) {
        log_error("Failed to launch kernel: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    // Update performance stats
    if (profiling_enabled_) {
        stats_.total_kernel_launches++;
        stats_.total_threads_executed +=
            config.grid_size.x * config.grid_size.y * config.grid_size.z *
            config.block_size.x * config.block_size.y * config.block_size.z;
    }

    return true;
}

bool CudaAccelerationSystem::launch_mesh_slicing_kernel(const void* mesh_data, size_t mesh_size,
                                                       const float* layer_heights, size_t layer_count,
                                                       void* result_data, size_t result_size) {
    cudaStream_t stream = create_stream(StreamPriority::NORMAL);
    if (!stream) {
        return false;
    }

    cudaError_t err = launch_mesh_slicing_kernel_cuda(mesh_data, mesh_size,
                                                     layer_heights, layer_count,
                                                     result_data, result_size, stream);

    if (err != cudaSuccess) {
        log_error("Failed to launch mesh slicing kernel: " + std::string(cudaGetErrorString(err)));
        destroy_stream(stream);
        return false;
    }

    // Synchronize and cleanup
    synchronize_stream(stream);
    destroy_stream(stream);

    return true;
}

bool CudaAccelerationSystem::launch_infill_generation_kernel(const void* contour_data, size_t contour_size,
                                                            float density, float angle,
                                                            void* infill_data, size_t infill_size) {
    cudaStream_t stream = create_stream(StreamPriority::NORMAL);
    if (!stream) {
        return false;
    }

    cudaError_t err = launch_infill_generation_kernel_cuda(contour_data, contour_size,
                                                          density, angle,
                                                          infill_data, infill_size, stream);

    if (err != cudaSuccess) {
        log_error("Failed to launch infill generation kernel: " + std::string(cudaGetErrorString(err)));
        destroy_stream(stream);
        return false;
    }

    // Synchronize and cleanup
    synchronize_stream(stream);
    destroy_stream(stream);

    return true;
}

bool CudaAccelerationSystem::launch_support_generation_kernel(const void* mesh_data, size_t mesh_size,
                                                             float overhang_angle,
                                                             void* support_data, size_t support_size) {
    cudaStream_t stream = create_stream(StreamPriority::NORMAL);
    if (!stream) {
        return false;
    }

    cudaError_t err = launch_support_generation_kernel_cuda(mesh_data, mesh_size,
                                                           overhang_angle,
                                                           support_data, support_size, stream);

    if (err != cudaSuccess) {
        log_error("Failed to launch support generation kernel: " + std::string(cudaGetErrorString(err)));
        destroy_stream(stream);
        return false;
    }

    // Synchronize and cleanup
    synchronize_stream(stream);
    destroy_stream(stream);

    return true;
}

bool CudaAccelerationSystem::launch_path_optimization_kernel(const void* path_data, size_t path_size,
                                                            float optimization_weight,
                                                            void* optimized_path, size_t optimized_size) {
    cudaStream_t stream = create_stream(StreamPriority::NORMAL);
    if (!stream) {
        return false;
    }

    cudaError_t err = launch_path_optimization_kernel_cuda(path_data, path_size,
                                                          optimization_weight,
                                                          optimized_path, optimized_size, stream);

    if (err != cudaSuccess) {
        log_error("Failed to launch path optimization kernel: " + std::string(cudaGetErrorString(err)));
        destroy_stream(stream);
        return false;
    }

    // Synchronize and cleanup
    synchronize_stream(stream);
    destroy_stream(stream);

    return true;
}

const CudaPerformanceStats& CudaAccelerationSystem::get_stats() const {
    return stats_;
}

void CudaAccelerationSystem::reset_stats() {
    stats_ = CudaPerformanceStats();
}

void CudaAccelerationSystem::enable_profiling(bool enable) {
    profiling_enabled_ = enable;

    if (enable && !profiling_start_event_) {
        cudaEventCreate(&profiling_start_event_);
        cudaEventCreate(&profiling_stop_event_);
    } else if (!enable && profiling_start_event_) {
        cudaEventDestroy(profiling_start_event_);
        cudaEventDestroy(profiling_stop_event_);
        profiling_start_event_ = nullptr;
        profiling_stop_event_ = nullptr;
    }
}

// Private implementation methods

bool CudaAccelerationSystem::initialize_cuda_device(int device_id) {
    cudaError_t err = cudaSetDevice(device_id);
    if (err != cudaSuccess) {
        log_error("Failed to set CUDA device: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    current_device_id_ = device_id;
    if (!populate_device_info(device_id, current_device_)) {
        return false;
    }

    // Check device capabilities
    if (current_device_.compute_capability_major < 3) {
        log_warning("Device has low compute capability, some features may not work");
    }

    return true;
}

void CudaAccelerationSystem::cleanup_cuda_resources() {
    // Cleanup all allocated memory
    auto buffers_copy = memory_buffers_;
    for (auto& [ptr, buffer] : buffers_copy) {
        free_memory(ptr);
    }

    memory_buffers_.clear();
    named_buffers_.clear();
}

bool CudaAccelerationSystem::populate_device_info(int device_id, CudaDeviceInfo& info) {
    cudaDeviceProp props;
    cudaError_t err = cudaGetDeviceProperties(&props, device_id);

    if (err != cudaSuccess) {
        log_error("Failed to get device properties: " + std::string(cudaGetErrorString(err)));
        return false;
    }

    info.device_id = device_id;
    info.name = props.name;
    info.compute_capability_major = props.major;
    info.compute_capability_minor = props.minor;
    info.total_memory_mb = props.totalGlobalMem / (1024 * 1024);
    info.max_threads_per_block = props.maxThreadsPerBlock;
    info.max_shared_memory_per_block = props.sharedMemPerBlock;
    info.max_registers_per_block = props.regsPerBlock;
    info.warp_size = props.warpSize;
    info.multiprocessor_count = props.multiProcessorCount;
    info.max_threads_per_multiprocessor = props.maxThreadsPerMultiProcessor;
    info.clock_rate_ghz = props.clockRate / 1e6f;
    info.memory_clock_rate_ghz = props.memoryClockRate / 1e6f;
    info.is_unified_memory_supported = (props.managedMemory != 0);
    info.is_managed_memory_supported = (props.managedMemory != 0);
    info.is_concurrent_managed_supported = (props.concurrentManagedAccess != 0);
    info.is_available = true;

    // Calculate memory bandwidth (approximate)
    info.memory_bandwidth_gb_s = (props.memoryBusWidth * props.memoryClockRate) / (8.0f * 1e6f);

    return true;
}

bool CudaAccelerationSystem::check_cuda_error(cudaError_t error, const std::string& operation) const {
    if (error != cudaSuccess) {
        last_error_ = operation + ": " + cudaGetErrorString(error);
        log_error(last_error_);
        return false;
    }
    return true;
}

std::string CudaAccelerationSystem::get_cuda_error_string(cudaError_t error) const {
    return cudaGetErrorString(error);
}

void CudaAccelerationSystem::log_error(const std::string& message) {
    std::cerr << "[CUDA Error] " << message << std::endl;
    if (error_callback_) {
        error_callback_(message);
    }
}

void CudaAccelerationSystem::log_info(const std::string& message) {
    std::cout << "[CUDA Info] " << message << std::endl;
}

void CudaAccelerationSystem::log_warning(const std::string& message) {
    std::cout << "[CUDA Warning] " << message << std::endl;
}

// CUDA utility functions implementation

namespace cuda_utils {

bool launch_optimized(CudaAccelerationSystem& cuda_system,
                     CudaKernelType type,
                     uint32_t element_count,
                     size_t shared_memory_per_thread) {

    // Calculate optimal launch configuration
    CudaLaunchConfig config;
    config.block_size = dim3(256, 1, 1);
    config.grid_size = dim3((element_count + 255) / 256, 1, 1);
    config.shared_memory_bytes = shared_memory_per_thread * 256;

    return cuda_system.launch_kernel(type, config);
}

bool synchronize_device(CudaAccelerationSystem& cuda_system) {
    cudaError_t err = cudaDeviceSynchronize();
    return err == cudaSuccess;
}

std::vector<cudaStream_t> create_concurrent_streams(CudaAccelerationSystem& cuda_system,
                                                   uint32_t count,
                                                   StreamPriority priority) {
    std::vector<cudaStream_t> streams;
    streams.reserve(count);

    for (uint32_t i = 0; i < count; ++i) {
        cudaStream_t stream = cuda_system.create_stream(priority);
        if (stream) {
            streams.push_back(stream);
        }
    }

    return streams;
}

double benchmark_kernel(CudaAccelerationSystem& cuda_system,
                       CudaKernelType type,
                       uint32_t element_count,
                       uint32_t iterations) {

    // Warm-up
    launch_optimized(cuda_system, type, element_count);
    synchronize_device(cuda_system);

    // Benchmark
    auto start = std::chrono::high_resolution_clock::now();

    for (uint32_t i = 0; i < iterations; ++i) {
        launch_optimized(cuda_system, type, element_count);
    }

    synchronize_device(cuda_system);
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    return duration.count() / 1000.0 / iterations; // Return average time in milliseconds
}

void print_device_capabilities(const CudaDeviceInfo& device) {
    std::cout << "CUDA Device: " << device.name << std::endl;
    std::cout << "  Compute Capability: " << device.compute_capability_major
              << "." << device.compute_capability_minor << std::endl;
    std::cout << "  Total Memory: " << device.total_memory_mb << " MB" << std::endl;
    std::cout << "  Multiprocessors: " << device.multiprocessor_count << std::endl;
    std::cout << "  Max Threads Per Block: " << device.max_threads_per_block << std::endl;
    std::cout << "  Max Shared Memory Per Block: " << device.max_shared_memory_per_block << " bytes" << std::endl;
    std::cout << "  Clock Rate: " << device.clock_rate_ghz << " GHz" << std::endl;
    std::cout << "  Memory Bandwidth: " << device.memory_bandwidth_gb_s << " GB/s" << std::endl;
    std::cout << "  Unified Memory: " << (device.is_unified_memory_supported ? "Yes" : "No") << std::endl;
}

} // namespace cuda_utils

} // namespace gpu
} // namespace turbo_snail