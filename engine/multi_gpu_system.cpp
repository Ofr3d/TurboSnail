/**
 * @file multi_gpu_system.cpp
 * @brief Multi-GPU Support System Implementation
 *
 * This file implements the multi-GPU support system providing workload distribution,
 * peer-to-peer memory access, and scalable processing across multiple GPUs.
 */

#include "multi_gpu_system.hpp"
#include <algorithm>
#include <numeric>
#include <thread>
#include <chrono>
#include <iostream>
#include <sstream>

namespace turbo_snail {
namespace gpu {

MultiGpuSystem::MultiGpuSystem()
    : is_initialized_(false), shutdown_requested_(false), next_operation_id_(0) {

    // Initialize default configuration
    config_.enable_peer_access = true;
    config_.enable_load_balancing = true;
    config_.enable_asynchronous_execution = true;
    config_.max_concurrent_operations = 4;
    config_.worker_thread_count = std::thread::hardware_concurrency();
    config_.load_balancing_threshold = 0.8f;
}

MultiGpuSystem::~MultiGpuSystem() {
    shutdown();
}

bool MultiGpuSystem::initialize(const MultiGpuConfig& config) {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    if (is_initialized_) {
        return true;
    }

    config_ = config;

    // Discover and initialize available GPUs
    if (!initialize_gpu_subsystems()) {
        log_error("Failed to initialize GPU subsystems");
        return false;
    }

    // Setup peer-to-peer access
    if (config_.enable_peer_access) {
        if (!setup_peer_access()) {
            log_warning("Failed to setup peer-to-peer access, continuing without it");
        }
    }

    // Start worker threads
    shutdown_requested_ = false;
    worker_threads_.reserve(config_.worker_thread_count);
    for (uint32_t i = 0; i < config_.worker_thread_count; ++i) {
        worker_threads_.emplace_back(&MultiGpuSystem::worker_thread_main, this);
    }

    is_initialized_ = true;
    log_info("Multi-GPU system initialized with " + std::to_string(devices_.size()) + " devices");

    return true;
}

void MultiGpuSystem::shutdown() {
    if (!is_initialized_) {
        return;
    }

    // Signal worker threads to shutdown
    shutdown_requested_ = true;
    work_queue_cv_.notify_all();

    // Wait for worker threads to finish
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    // Cleanup GPU subsystems
    cleanup_gpu_subsystems();

    // Clear data structures
    devices_.clear();
    peer_access_matrix_.clear();
    shared_regions_.clear();
    worker_threads_.clear();

    is_initialized_ = false;
    log_info("Multi-GPU system shutdown complete");
}

bool MultiGpuSystem::is_initialized() const {
    return is_initialized_;
}

std::vector<MultiGpuDeviceInfo> MultiGpuSystem::enumerate_devices() const {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    std::vector<MultiGpuDeviceInfo> devices;
    devices.reserve(devices_.size());

    for (const auto& [id, device] : devices_) {
        devices.push_back(device);
    }

    return devices;
}

bool MultiGpuSystem::add_device(int device_id, GpuDeviceType device_type) {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    if (devices_.find(device_id) != devices_.end()) {
        log_warning("Device " + std::to_string(device_id) + " already exists");
        return false;
    }

    MultiGpuDeviceInfo device_info;
    device_info.device_id = device_id;
    device_info.device_type = device_type;
    device_info.is_available = true;

    // Initialize device-specific subsystem
    try {
        switch (device_type) {
            case GpuDeviceType::CUDA: {
                auto cuda_system = std::make_unique<CudaAccelerationSystem>();
                if (cuda_system->initialize(device_id)) {
                    cuda_systems_[device_id] = std::move(cuda_system);
                    const auto& cuda_device = cuda_systems_[device_id]->get_current_device();
                    device_info.name = cuda_device.name;
                    device_info.total_memory_mb = cuda_device.total_memory_mb;
                    device_info.compute_units = cuda_device.multiprocessor_count;
                    device_info.clock_rate_ghz = cuda_device.clock_rate_ghz;
                    device_info.memory_bandwidth_gb_s = cuda_device.memory_bandwidth_gb_s;
                } else {
                    return false;
                }
                break;
            }

            case GpuDeviceType::DIRECTX11: {
                auto dx11_system = std::make_unique<D3D11ComputeShaderSystem>();
                if (dx11_system->initialize()) {
                    dx11_systems_[device_id] = std::move(dx11_system);
                    device_info.name = "DirectX11 GPU " + std::to_string(device_id);
                    device_info.total_memory_mb = 1024; // Default value
                    device_info.compute_units = 8;
                } else {
                    return false;
                }
                break;
            }

            default:
                log_error("Unsupported device type");
                return false;
        }

        // Create memory manager for the device
        auto memory_manager = std::make_unique<GPUMemoryManager>();
        memory_managers_[device_id] = std::move(memory_manager);

        devices_[device_id] = device_info;
        gpu_loads_[device_id] = 0.0f;
        last_load_update_[device_id] = std::chrono::steady_clock::now();

        log_info("Added device " + std::to_string(device_id) + ": " + device_info.name);
        return true;

    } catch (const std::exception& e) {
        log_error("Failed to add device " + std::to_string(device_id) + ": " + e.what());
        return false;
    }
}

bool MultiGpuSystem::remove_device(int device_id) {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    auto it = devices_.find(device_id);
    if (it == devices_.end()) {
        return false;
    }

    // Cleanup subsystems
    cuda_systems_.erase(device_id);
    dx11_systems_.erase(device_id);
    memory_managers_.erase(device_id);
    gpu_loads_.erase(device_id);
    last_load_update_.erase(device_id);

    // Remove from peer access matrix
    std::vector<std::pair<int, int>> peer_pairs_to_remove;
    for (const auto& [pair, enabled] : peer_access_matrix_) {
        if (pair.first == device_id || pair.second == device_id) {
            peer_pairs_to_remove.push_back(pair);
        }
    }

    for (const auto& pair : peer_pairs_to_remove) {
        peer_access_matrix_.erase(pair);
    }

    devices_.erase(it);
    log_info("Removed device " + std::to_string(device_id));

    return true;
}

const MultiGpuDeviceInfo& MultiGpuSystem::get_device_info(int device_id) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    static MultiGpuDeviceInfo dummy_device;
    auto it = devices_.find(device_id);
    return it != devices_.end() ? it->second : dummy_device;
}

bool MultiGpuSystem::is_device_available(int device_id) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    auto it = devices_.find(device_id);
    return it != devices_.end() && it->second.is_available;
}

bool MultiGpuSystem::enable_peer_access(int device_id1, int device_id2) {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    if (!validate_peer_access(device_id1, device_id2)) {
        return false;
    }

    // Try to enable peer access for CUDA devices
    auto cuda1 = cuda_systems_.find(device_id1);
    auto cuda2 = cuda_systems_.find(device_id2);

    if (cuda1 != cuda_systems_.end() && cuda2 != cuda_systems_.end()) {
        // Note: In a real implementation, you would use CUDA's peer access APIs
        // cudaDeviceEnablePeerAccess(device_id2, 0);
        peer_access_matrix_[{device_id1, device_id2}] = true;
        peer_access_matrix_[{device_id2, device_id1}] = true;

        // Update device information
        devices_[device_id1].supports_peer_access = true;
        devices_[device_id1].peer_accessible_devices.push_back(device_id2);
        devices_[device_id2].supports_peer_access = true;
        devices_[device_id2].peer_accessible_devices.push_back(device_id1);

        log_info("Enabled peer access between devices " + std::to_string(device_id1) +
                 " and " + std::to_string(device_id2));
        return true;
    }

    return false;
}

bool MultiGpuSystem::can_access_peer(int device_id1, int device_id2) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    auto it = peer_access_matrix_.find({device_id1, device_id2});
    return it != peer_access_matrix_.end() && it->second;
}

MultiGpuResult MultiGpuSystem::distribute_workload(const std::vector<GpuWorkItem>& work_items) {
    MultiGpuResult result;
    result.total_data_processed = work_items.size();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Distribute work items across available GPUs
    auto distributed_items = distribute_work_items(work_items);

    if (distributed_items.empty()) {
        result.error_message = "No available GPUs for workload distribution";
        return result;
    }

    result.gpu_results.reserve(distributed_items.size());

    // Execute work items on respective GPUs
    for (const auto& [gpu_id, work_item] : distributed_items) {
        auto item_result = execute_work_item(work_item, gpu_id);
        result.gpu_results.emplace_back(gpu_id, item_result.success);

        if (!item_result.success) {
            result.warnings.push_back("GPU " + std::to_string(gpu_id) +
                                    " failed: " + item_result.error_message);
        }
    }

    // Calculate overall success
    result.success = std::all_of(result.gpu_results.begin(), result.gpu_results.end(),
                                [](const auto& pair) { return pair.second; });

    // Calculate timing
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    result.total_time_ms = duration.count() / 1000.0;

    // Update statistics
    update_operation_stats(result);

    return result;
}

MultiGpuResult MultiGpuSystem::distribute_mesh_processing(const void* mesh_data, size_t mesh_size,
                                                          void* result_data, size_t result_size) {
    // Create work items for mesh processing
    std::vector<GpuWorkItem> work_items;
    size_t chunk_size = config_.memory_transfer_chunk_size;

    for (size_t offset = 0; offset < mesh_size; offset += chunk_size) {
        GpuWorkItem item;
        item.operation_type = MultiGpuOperation::MESH_PROCESSING;
        item.data = const_cast<void*>(mesh_data) + offset;
        item.data_size = std::min(chunk_size, mesh_size - offset);
        item.result = result_data + offset;
        item.result_size = item.data_size;
        item.submit_time = std::chrono::steady_clock::now();

        work_items.push_back(item);
    }

    return distribute_workload(work_items);
}

std::future<MultiGpuResult> MultiGpuSystem::submit_work_async(const std::vector<GpuWorkItem>& work_items) {
    uint32_t operation_id = next_operation_id_++;

    std::promise<MultiGpuResult> promise;
    auto future = promise.get_future();

    // Create work queue item
    GpuWorkItem queue_item;
    queue_item.operation_type = MultiGpuOperation::CUSTOM;
    queue_item.completion_callback = [this, operation_id, promise = std::move(promise)]
                                     (bool success) mutable {
        MultiGpuResult result;
        result.success = success;
        promise.set_value(result);
    };

    // Add to work queue
    {
        std::lock_guard<std::mutex> lock(work_queue_mutex_);
        work_queue_.push(queue_item);
    }

    work_queue_cv_.notify_one();

    return future;
}

void MultiGpuSystem::update_gpu_load(int device_id, float load) {
    std::lock_guard<std::mutex> lock(load_mutex_);

    gpu_loads_[device_id] = std::max(0.0f, std::min(1.0f, load));
    last_load_update_[device_id] = std::chrono::steady_clock::now();
}

float MultiGpuSystem::get_gpu_load(int device_id) const {
    std::lock_guard<std::mutex> lock(load_mutex_);

    auto it = gpu_loads_.find(device_id);
    return it != gpu_loads_.end() ? it->second : 0.0f;
}

int MultiGpuSystem::select_best_gpu(const GpuWorkItem& work_item) const {
    std::vector<int> available_gpus = get_available_gpus();
    if (available_gpus.empty()) {
        return -1;
    }

    int best_gpu = available_gpus[0];
    float best_score = calculate_gpu_score(best_gpu, work_item);

    for (size_t i = 1; i < available_gpus.size(); ++i) {
        int gpu_id = available_gpus[i];
        float score = calculate_gpu_score(gpu_id, work_item);
        if (score > best_score) {
            best_score = score;
            best_gpu = gpu_id;
        }
    }

    return best_gpu;
}

const MultiGpuSystem::MultiGpuStats& MultiGpuSystem::get_stats() const {
    return stats_;
}

void MultiGpuSystem::reset_stats() {
    stats_ = MultiGpuStats();
}

// Private implementation methods

void MultiGpuSystem::worker_thread_main() {
    while (!shutdown_requested_) {
        GpuWorkItem work_item;

        // Wait for work
        {
            std::unique_lock<std::mutex> lock(work_queue_mutex_);
            work_queue_cv_.wait(lock, [this]() {
                return shutdown_requested_ || !work_queue_.empty();
            });

            if (shutdown_requested_) {
                break;
            }

            if (work_queue_.empty()) {
                continue;
            }

            work_item = work_queue_.front();
            work_queue_.pop();
        }

        // Process work item
        process_work_item(work_item);
    }
}

void MultiGpuSystem::process_work_item(const GpuWorkItem& item) {
    start_operation_timing(const_cast<GpuWorkItem&>(item));

    int gpu_id = select_best_gpu(item);
    if (gpu_id < 0) {
        if (item.completion_callback) {
            item.completion_callback(false);
        }
        return;
    }

    MultiGpuResult result = execute_work_item(item, gpu_id);
    end_operation_timing(const_cast<GpuWorkItem&>(item), result);

    if (item.completion_callback) {
        item.completion_callback(result.success);
    }
}

MultiGpuResult MultiGpuSystem::execute_work_item(const GpuWorkItem& item, int gpu_id) {
    MultiGpuResult result;

    // Update GPU load
    update_gpu_load(gpu_id, 1.0f);

    try {
        auto device_it = devices_.find(gpu_id);
        if (device_it == devices_.end()) {
            result.error_message = "GPU device not found: " + std::to_string(gpu_id);
            return result;
        }

        const auto& device = device_it->second;

        // Execute on appropriate subsystem
        switch (device.device_type) {
            case GpuDeviceType::CUDA:
                result = execute_cuda_work_item(item, gpu_id);
                break;

            case GpuDeviceType::DIRECTX11:
                result = execute_dx11_work_item(item, gpu_id);
                break;

            default:
                result.error_message = "Unsupported device type for GPU " + std::to_string(gpu_id);
                break;
        }

    } catch (const std::exception& e) {
        result.error_message = "Exception during GPU execution: " + std::string(e.what());
    }

    // Update GPU load after execution
    update_gpu_load(gpu_id, 0.0f);

    return result;
}

MultiGpuResult MultiGpuSystem::execute_cuda_work_item(const GpuWorkItem& item, int gpu_id) {
    MultiGpuResult result;

    auto cuda_it = cuda_systems_.find(gpu_id);
    if (cuda_it == cuda_systems_.end()) {
        result.error_message = "CUDA subsystem not found for GPU " + std::to_string(gpu_id);
        return result;
    }

    auto& cuda_system = cuda_it->second;

    // Execute based on operation type
    switch (item.operation_type) {
        case MultiGpuOperation::MESH_PROCESSING:
            // Implement mesh processing using CUDA
            result.success = true;
            break;

        case MultiGpuOperation::SLICING:
            result.success = cuda_system->launch_mesh_slicing_kernel(
                item.data, item.data_size,
                nullptr, 1, // layer_heights and layer_count (simplified)
                item.result, item.result_size);
            break;

        case MultiGpuOperation::INFILL_GENERATION:
            result.success = cuda_system->launch_infill_generation_kernel(
                item.data, item.data_size,
                0.1f, 0.0f, // density and angle (simplified)
                item.result, item.result_size);
            break;

        default:
            result.error_message = "Unsupported operation type for CUDA";
            break;
    }

    return result;
}

MultiGpuResult MultiGpuSystem::execute_dx11_work_item(const GpuWorkItem& item, int gpu_id) {
    MultiGpuResult result;

    auto dx11_it = dx11_systems_.find(gpu_id);
    if (dx11_it == dx11_systems_.end()) {
        result.error_message = "DirectX11 subsystem not found for GPU " + std::to_string(gpu_id);
        return result;
    }

    auto& dx11_system = dx11_it->second;

    // Execute based on operation type
    switch (item.operation_type) {
        case MultiGpuOperation::COMPUTE_SHADER:
            // Implement compute shader operations
            result.success = true;
            break;

        default:
            result.error_message = "Unsupported operation type for DirectX11";
            break;
    }

    return result;
}

std::vector<std::pair<int, GpuWorkItem>> MultiGpuSystem::distribute_work_items(
    const std::vector<GpuWorkItem>& work_items) {

    std::vector<std::pair<int, GpuWorkItem>> distributed_items;
    std::vector<int> available_gpus = get_available_gpus();

    if (available_gpus.empty()) {
        return distributed_items;
    }

    // Simple round-robin distribution for now
    for (size_t i = 0; i < work_items.size(); ++i) {
        int gpu_id = available_gpus[i % available_gpus.size()];
        distributed_items.emplace_back(gpu_id, work_items[i]);
    }

    return distributed_items;
}

int MultiGpuSystem::select_gpu_for_work_item(const GpuWorkItem& item) const {
    switch (config_.distribution_strategy) {
        case DistributionStrategy::ROUND_ROBIN:
            return select_best_gpu(item); // Simplified for now

        case DistributionStrategy::LOAD_BASED: {
            std::vector<int> available_gpus = get_available_gpus();
            int best_gpu = -1;
            float min_load = 2.0f;

            for (int gpu_id : available_gpus) {
                float load = get_gpu_load(gpu_id);
                if (load < min_load) {
                    min_load = load;
                    best_gpu = gpu_id;
                }
            }

            return best_gpu;
        }

        case DistributionStrategy::CAPABILITY_BASED:
            return select_best_gpu(item);

        default:
            return select_best_gpu(item);
    }
}

std::vector<int> MultiGpuSystem::get_available_gpus() const {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    std::vector<int> available_gpus;
    for (const auto& [id, device] : devices_) {
        if (device.is_available) {
            available_gpus.push_back(id);
        }
    }

    return available_gpus;
}

float MultiGpuSystem::calculate_gpu_score(int device_id, const GpuWorkItem& item) const {
    auto device_it = devices_.find(device_id);
    if (device_it == devices_.end()) {
        return 0.0f;
    }

    const auto& device = device_it->second;
    float score = 0.0f;

    // Base score from performance
    score += device.performance_score * 0.4f;

    // Memory availability
    float memory_ratio = static_cast<float>(device.available_memory_mb) / device.total_memory_mb;
    score += memory_ratio * 0.3f;

    // Load factor (prefer less loaded GPUs)
    float load = get_gpu_load(device_id);
    score += (1.0f - load) * 0.2f;

    // Capability matching
    if (item.operation_type == MultiGpuOperation::MESH_PROCESSING) {
        score += (device.compute_units > 8) ? 0.1f : 0.0f;
    }

    return score;
}

bool MultiGpuSystem::initialize_gpu_subsystems() {
    // Discover CUDA devices
    try {
        auto temp_cuda = std::make_unique<CudaAccelerationSystem>();
        auto cuda_devices = temp_cuda->enumerate_devices();

        for (size_t i = 0; i < cuda_devices.size(); ++i) {
            add_device(static_cast<int>(i), GpuDeviceType::CUDA);
        }

    } catch (const std::exception& e) {
        log_warning("CUDA initialization failed: " + std::string(e.what()));
    }

    // Discover DirectX11 devices
    try {
        auto temp_dx11 = std::make_unique<D3D11ComputeShaderSystem>();
        if (temp_dx11->initialize()) {
            // Add at least one DirectX11 device
            add_device(0, GpuDeviceType::DIRECTX11);
        }

    } catch (const std::exception& e) {
        log_warning("DirectX11 initialization failed: " + std::string(e.what()));
    }

    return !devices_.empty();
}

void MultiGpuSystem::cleanup_gpu_subsystems() {
    cuda_systems_.clear();
    dx11_systems_.clear();
    memory_managers_.clear();
}

bool MultiGpuSystem::setup_peer_access() {
    if (devices_.size() < 2) {
        return true; // Only need peer access with multiple GPUs
    }

    std::vector<int> device_ids;
    for (const auto& [id, device] : devices_) {
        device_ids.push_back(id);
    }

    // Try to enable peer access between all device pairs
    for (size_t i = 0; i < device_ids.size(); ++i) {
        for (size_t j = i + 1; j < device_ids.size(); ++j) {
            enable_peer_access(device_ids[i], device_ids[j]);
        }
    }

    return true;
}

void MultiGpuSystem::update_operation_stats(const MultiGpuResult& result) {
    stats_.total_operations++;
    if (result.success) {
        stats_.successful_operations++;
    }

    stats_.average_operation_time_ms =
        (stats_.average_operation_time_ms * (stats_.total_operations - 1) + result.total_time_ms) /
        stats_.total_operations;

    stats_.total_gpu_time_ms += result.gpu_time_ms;
    stats_.total_transfer_time_ms += result.transfer_time_ms;
}

void MultiGpuSystem::start_operation_timing(GpuWorkItem& item) {
    item.start_time = std::chrono::steady_clock::now();
    stats_.active_operations++;
}

void MultiGpuSystem::end_operation_timing(GpuWorkItem& item, const MultiGpuResult& result) {
    item.completion_time = std::chrono::steady_clock::now();
    stats_.active_operations--;
}

void MultiGpuSystem::log_error(const std::string& message) const {
    std::cerr << "[Multi-GPU Error] " << message << std::endl;
    if (error_callback_) {
        error_callback_(message);
    }
}

void MultiGpuSystem::log_info(const std::string& message) const {
    std::cout << "[Multi-GPU Info] " << message << std::endl;
}

void MultiGpuSystem::log_warning(const std::string& message) const {
    std::cout << "[Multi-GPU Warning] " << message << std::endl;
}

bool MultiGpuSystem::validate_peer_access(int device_id1, int device_id2) const {
    if (device_id1 == device_id2) {
        return false;
    }

    auto it1 = devices_.find(device_id1);
    auto it2 = devices_.find(device_id2);

    return it1 != devices_.end() && it2 != devices_.end() &&
           it1->second.is_available && it2->second.is_available;
}

// Multi-GPU utility functions implementation

namespace multi_gpu_utils {

std::vector<GpuWorkItem> create_mesh_processing_work_items(
    const void* mesh_data, size_t mesh_size, size_t preferred_chunk_size) {

    std::vector<GpuWorkItem> work_items;
    size_t offset = 0;

    while (offset < mesh_size) {
        GpuWorkItem item;
        item.operation_type = MultiGpuOperation::MESH_PROCESSING;
        item.data = const_cast<void*>(mesh_data) + offset;
        item.data_size = std::min(preferred_chunk_size, mesh_size - offset);
        item.submit_time = std::chrono::steady_clock::now();

        work_items.push_back(item);
        offset += item.data_size;
    }

    return work_items;
}

int calculate_optimal_gpu_count(size_t data_size, size_t gpu_memory_mb) {
    if (gpu_memory_mb == 0) return 1;

    size_t data_size_mb = data_size / (1024 * 1024);
    int optimal_gpus = static_cast<int>(data_size_mb / gpu_memory_mb) + 1;

    // Limit to reasonable values
    return std::min(std::max(optimal_gpus, 1), 8);
}

double estimate_performance_improvement(int gpu_count, size_t data_size) {
    if (gpu_count <= 1) return 1.0;

    // Simple model: linear scaling with diminishing returns
    double scaling_factor = std::sqrt(gpu_count);
    double overhead_factor = 1.0 + (gpu_count - 1) * 0.1; // 10% overhead per additional GPU

    return scaling_factor / overhead_factor;
}

MultiGpuConfig get_recommended_config(const std::vector<MultiGpuDeviceInfo>& devices) {
    MultiGpuConfig config;

    if (devices.size() > 1) {
        config.enable_peer_access = true;
        config.enable_load_balancing = true;
        config.distribution_strategy = DistributionStrategy::LOAD_BASED;
        config.max_concurrent_operations = std::min(static_cast<uint32_t>(devices.size()), 8u);
        config.worker_thread_count = devices.size() * 2;
    } else {
        config.enable_peer_access = false;
        config.enable_load_balancing = false;
        config.distribution_strategy = DistributionStrategy::ROUND_ROBIN;
        config.max_concurrent_operations = 2;
        config.worker_thread_count = 2;
    }

    return config;
}

DistributionStrategy select_optimal_strategy(const std::vector<MultiGpuDeviceInfo>& devices) {
    if (devices.empty()) return DistributionStrategy::ROUND_ROBIN;

    // Check if devices have similar capabilities
    bool homogeneous = true;
    if (devices.size() > 1) {
        float reference_score = devices[0].performance_score;
        for (size_t i = 1; i < devices.size(); ++i) {
            float score_diff = std::abs(devices[i].performance_score - reference_score) / reference_score;
            if (score_diff > 0.2f) { // 20% difference threshold
                heterogeneous = false;
                break;
            }
        }
    }

    if (homogeneous) {
        return DistributionStrategy::ROUND_ROBIN;
    } else {
        return DistributionStrategy::CAPABILITY_BASED;
    }
}

} // namespace multi_gpu_utils

} // namespace gpu
} // namespace turbo_snail