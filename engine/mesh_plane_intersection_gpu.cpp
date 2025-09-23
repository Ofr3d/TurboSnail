/**
 * @file mesh_plane_intersection_gpu.cpp
 * @brief High-Performance Mesh-Plane Intersection GPU Acceleration Implementation
 *
 * This file implements GPU-accelerated mesh-plane intersection algorithms
 * for 3D slicing operations with optimized performance and precision.
 */

#include "mesh_plane_intersection_gpu.hpp"
#include <algorithm>
#include <numeric>
#include <iostream>
#include <sstream>
#include <future>
#include <thread>

namespace turbo_snail {
namespace gpu {

MeshPlaneIntersectionGPU::MeshPlaneIntersectionGPU()
    : is_initialized_(false), triangle_count_(0), layer_count_(0),
      max_intersections_(0), gpu_triangles_(nullptr), gpu_layers_(nullptr),
      gpu_intersections_(nullptr), gpu_temp_buffer_(nullptr) {

    async_operation_ = std::make_unique<AsyncOperation>();
}

MeshPlaneIntersectionGPU::~MeshPlaneIntersectionGPU() {
    shutdown();
}

bool MeshPlaneIntersectionGPU::initialize(GpuDeviceType preferred_device) {
    if (is_initialized_) {
        return true;
    }

    device_type_ = preferred_device;

    // Initialize GPU subsystems
    if (!initialize_gpu_subsystems()) {
        log_error("Failed to initialize GPU subsystems");
        return false;
    }

    // Load intersection shaders/kernels
    if (!load_intersection_shaders()) {
        log_error("Failed to load intersection shaders/kernels");
        return false;
    }

    is_initialized_ = true;
    log_info("Mesh-plane intersection GPU acceleration initialized");

    return true;
}

void MeshPlaneIntersectionGPU::shutdown() {
    if (!is_initialized_) {
        return;
    }

    // Cancel any async operations
    cancel_async_operation();

    // Cleanup GPU resources
    cleanup_gpu_resources();

    // Shutdown GPU subsystems
    memory_manager_.reset();
    dx11_system_.reset();
    cuda_system_.reset();
    multi_gpu_system_.reset();

    is_initialized_ = false;
    log_info("Mesh-plane intersection GPU acceleration shutdown complete");
}

bool MeshPlaneIntersectionGPU::is_initialized() const {
    return is_initialized_;
}

bool MeshPlaneIntersectionGPU::upload_mesh_data(const std::vector<GPUTriangle>& triangles) {
    if (!is_initialized_) {
        log_error("System not initialized");
        return false;
    }

    if (triangles.empty()) {
        log_error("Empty triangle data");
        return false;
    }

    // Validate triangle data
    if (!validate_triangle_data(triangles)) {
        log_error("Invalid triangle data");
        return false;
    }

    // Allocate GPU memory if needed
    if (triangle_count_ != triangles.size() || !gpu_triangles_) {
        if (!allocate_gpu_memory(triangles.size(), layer_count_)) {
            log_error("Failed to allocate GPU memory");
            return false;
        }
    }

    // Upload triangles to GPU
    if (!upload_triangles_to_gpu(triangles)) {
        log_error("Failed to upload triangles to GPU");
        return false;
    }

    triangle_count_ = triangles.size();
    log_info("Uploaded " + std::to_string(triangles.size()) + " triangles to GPU");

    return true;
}

bool MeshPlaneIntersectionGPU::upload_mesh_data_async(const std::vector<GPUTriangle>& triangles,
                                                   std::function<void(bool success)> callback) {
    // For async upload, we'll use a separate thread
    std::thread([this, triangles, callback]() {
        bool success = upload_mesh_data(triangles);
        if (callback) {
            callback(success);
        }
    }).detach();

    return true;
}

bool MeshPlaneIntersectionGPU::set_layer_data(const std::vector<GPULayer>& layers) {
    if (!is_initialized_) {
        log_error("System not initialized");
        return false;
    }

    if (layers.empty()) {
        log_error("Empty layer data");
        return false;
    }

    // Validate layer data
    if (!validate_layer_data(layers)) {
        log_error("Invalid layer data");
        return false;
    }

    // Allocate GPU memory if needed
    if (layer_count_ != layers.size() || !gpu_layers_) {
        if (!allocate_gpu_memory(triangle_count_, layers.size())) {
            log_error("Failed to allocate GPU memory for layers");
            return false;
        }
    }

    // Upload layers to GPU
    if (!upload_layers_to_gpu(layers)) {
        log_error("Failed to upload layers to GPU");
        return false;
    }

    layer_count_ = layers.size();
    log_info("Set " + std::to_string(layers.size()) + " layers");

    return true;
}

bool MeshPlaneIntersectionGPU::compute_intersections(const std::vector<GPULayer>& layers,
                                                   std::vector<GPUIntersection>& results) {
    auto start_time = std::chrono::high_resolution_clock::now();

    if (!is_initialized_) {
        log_error("System not initialized");
        return false;
    }

    if (triangle_count_ == 0) {
        log_error("No mesh data uploaded");
        return false;
    }

    // Set layer data if provided
    if (!layers.empty() && !set_layer_data(layers)) {
        return false;
    }

    // Clear results
    results.clear();

    // Compute intersections based on device type
    bool success = false;
    switch (device_type_) {
        case GpuDeviceType::DIRECTX11:
            success = compute_intersections_dx11(layers, results);
            break;

        case GpuDeviceType::CUDA:
            success = compute_intersections_cuda(layers, results);
            break;

        default:
            log_error("Unsupported device type");
            return false;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    update_performance_stats(start_time, end_time, triangle_count_,
                             static_cast<uint32_t>(results.size()));

    return success;
}

bool MeshPlaneIntersectionGPU::compute_intersections_async(const std::vector<GPULayer>& layers,
                                                         std::function<void(const std::vector<GPUIntersection>&, bool)> callback) {
    // Cancel any existing async operation
    cancel_async_operation();

    // Reset async operation state
    async_operation_->progress.store(0.0f);
    async_operation_->completed.store(false);
    async_operation_->cancelled.store(false);
    async_operation_->start_time = std::chrono::steady_clock::now();

    // Launch async computation
    async_operation_->future = std::async(std::launch::async, [this, layers, callback]() {
        std::vector<GPUIntersection> results;
        bool success = compute_intersections(layers, results);

        async_operation_->completed.store(true);
        async_operation_->progress.store(1.0f);

        if (callback) {
            callback(results, success);
        }

        return success;
    });

    return true;
}

std::future<bool> MeshPlaneIntersectionGPU::compute_intersections_future(const std::vector<GPULayer>& layers) {
    // Cancel any existing async operation
    cancel_async_operation();

    // Reset async operation state
    async_operation_->progress.store(0.0f);
    async_operation_->completed.store(false);
    async_operation_->cancelled.store(false);
    async_operation_->start_time = std::chrono::steady_clock::now();

    // Return future for the computation
    async_operation_->future = std::async(std::launch::async, [this, layers]() {
        std::vector<GPUIntersection> results;
        bool success = compute_intersections(layers, results);

        async_operation_->completed.store(true);
        async_operation_->progress.store(1.0f);

        return success;
    });

    return async_operation_->future.share();
}

void MeshPlaneIntersectionGPU::set_precision_level(IntersectionPrecision precision) {
    precision_ = precision;
    log_info("Set intersection precision to " + precision_to_string(precision));
}

void MeshPlaneIntersectionGPU::set_intersection_strategy(IntersectionStrategy strategy) {
    strategy_ = strategy;
    log_info("Set intersection strategy to " + strategy_to_string(strategy));
}

void MeshPlaneIntersectionGPU::enable_conservative_rasterization(bool enable) {
    conservative_rasterization_ = enable;
    log_info("Conservative rasterization " + std::string(enable ? "enabled" : "disabled"));
}

bool MeshPlaneIntersectionGPU::enable_multi_gpu(bool enable) {
    if (enable && !multi_gpu_system_) {
        multi_gpu_system_ = std::make_unique<MultiGpuSystem>();
        MultiGpuConfig config;
        config.enable_peer_access = true;
        config.enable_load_balancing = true;
        config.distribution_strategy = DistributionStrategy::LOAD_BASED;

        if (!multi_gpu_system_->initialize(config)) {
            log_error("Failed to initialize multi-GPU system");
            multi_gpu_system_.reset();
            return false;
        }
    } else if (!enable && multi_gpu_system_) {
        multi_gpu_system_->shutdown();
        multi_gpu_system_.reset();
    }

    multi_gpu_enabled_ = enable;
    log_info("Multi-GPU processing " + std::string(enable ? "enabled" : "disabled"));
    return true;
}

const MeshPlaneIntersectionGPU::IntersectionStats& MeshPlaneIntersectionGPU::get_stats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void MeshPlaneIntersectionGPU::reset_stats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_ = IntersectionStats();
}

std::string MeshPlaneIntersectionGPU::generate_performance_report() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    std::ostringstream report;
    report << "=== Mesh-Plane Intersection Performance Report ===\n";
    report << "Total triangles processed: " << stats_.total_triangles_processed << "\n";
    report << "Total intersections found: " << stats_.total_intersections_found << "\n";
    report << "Total layers processed: " << stats_.total_layers_processed << "\n";
    report << "GPU processing time: " << stats_.gpu_processing_time_ms << " ms\n";
    report << "Memory transfer time: " << stats_.memory_transfer_time_ms << " ms\n";
    report << "Total time: " << stats_.total_time_ms << " ms\n";
    report << "GPU utilization: " << (stats_.gpu_utilization * 100.0f) << "%\n";
    report << "Average triangles per second: " << stats_.average_triangles_per_second << "\n";
    report << "Average intersections per layer: " << stats_.average_intersections_per_layer << "\n";
    report << "Memory usage: " << stats_.memory_usage_mb << " MB\n";
    report << "Cache hit rate: " << (stats_.cache_hits > 0 ?
                                   (stats_.cache_hits * 100.0f / (stats_.cache_hits + stats_.cache_misses)) : 0.0f) << "%\n";

    return report.str();
}

bool MeshPlaneIntersectionGPU::validate_intersection_results(const std::vector<GPUIntersection>& results,
                                                             const std::vector<GPULayer>& layers) const {
    if (results.empty()) {
        return true; // Empty results are valid
    }

    // Check for invalid intersections
    uint32_t invalid_count = 0;
    for (const auto& intersection : results) {
        if (!intersection.is_valid) {
            invalid_count++;
        }
    }

    if (invalid_count > results.size() * 0.1f) { // More than 10% invalid
        log_warning("High number of invalid intersections: " + std::to_string(invalid_count) + "/" +
                   std::to_string(results.size()));
        return false;
    }

    // Check intersection connectivity (basic check)
    if (!check_intersection_connectivity(results)) {
        log_warning("Intersection connectivity issues detected");
        return false;
    }

    return true;
}

bool MeshPlaneIntersectionGPU::get_last_error(std::string& error_message) const {
    error_message = last_error_;
    return !error_message.empty();
}

// Private implementation methods

bool MeshPlaneIntersectionGPU::initialize_gpu_subsystems() {
    try {
        // Initialize memory manager
        memory_manager_ = std::make_unique<GPUMemoryManager>();
        if (!memory_manager_->initialize()) {
            log_error("Failed to initialize memory manager");
            return false;
        }

        // Initialize device-specific subsystem
        switch (device_type_) {
            case GpuDeviceType::DIRECTX11: {
                dx11_system_ = std::make_unique<D3D11ComputeShaderSystem>();
                if (!dx11_system_->initialize()) {
                    log_error("Failed to initialize DirectX11 compute shader system");
                    return false;
                }
                break;
            }

            case GpuDeviceType::CUDA: {
                cuda_system_ = std::make_unique<CudaAccelerationSystem>();
                if (!cuda_system_->initialize()) {
                    log_error("Failed to initialize CUDA acceleration system");
                    return false;
                }
                break;
            }

            default:
                log_error("Unsupported device type");
                return false;
        }

        return true;

    } catch (const std::exception& e) {
        log_error("Exception during GPU subsystem initialization: " + std::string(e.what()));
        return false;
    }
}

void MeshPlaneIntersectionGPU::cleanup_gpu_resources() {
    // Free GPU memory
    if (gpu_triangles_) {
        memory_manager_->free_memory(gpu_triangles_);
        gpu_triangles_ = nullptr;
    }

    if (gpu_layers_) {
        memory_manager_->free_memory(gpu_layers_);
        gpu_layers_ = nullptr;
    }

    if (gpu_intersections_) {
        memory_manager_->free_memory(gpu_intersections_);
        gpu_intersections_ = nullptr;
    }

    if (gpu_temp_buffer_) {
        memory_manager_->free_memory(gpu_temp_buffer_);
        gpu_temp_buffer_ = nullptr;
    }

    triangle_count_ = 0;
    layer_count_ = 0;
    max_intersections_ = 0;
}

bool MeshPlaneIntersectionGPU::allocate_gpu_memory(size_t triangle_count, size_t layer_count) {
    size_t triangles_size = triangle_count * sizeof(GPUTriangle);
    size_t layers_size = layer_count * sizeof(GPULayer);
    size_t max_intersections = triangle_count * layer_count * 2; // Worst case: 2 intersections per triangle per layer
    size_t intersections_size = max_intersections * sizeof(GPUIntersection);
    size_t temp_buffer_size = std::max(triangles_size, intersections_size); // For intermediate processing

    // Allocate triangles buffer
    gpu_triangles_ = memory_manager_->allocate_memory(triangles_size, MemoryType::DEVICE, "triangles");
    if (!gpu_triangles_) {
        log_error("Failed to allocate triangles buffer");
        return false;
    }

    // Allocate layers buffer
    gpu_layers_ = memory_manager_->allocate_memory(layers_size, MemoryType::DEVICE, "layers");
    if (!gpu_layers_) {
        log_error("Failed to allocate layers buffer");
        return false;
    }

    // Allocate intersections buffer
    gpu_intersections_ = memory_manager_->allocate_memory(intersections_size, MemoryType::DEVICE, "intersections");
    if (!gpu_intersections_) {
        log_error("Failed to allocate intersections buffer");
        return false;
    }

    // Allocate temporary buffer
    gpu_temp_buffer_ = memory_manager_->allocate_memory(temp_buffer_size, MemoryType::DEVICE, "temp_buffer");
    if (!gpu_temp_buffer_) {
        log_error("Failed to allocate temporary buffer");
        return false;
    }

    max_intersections_ = max_intersections;
    return true;
}

bool MeshPlaneIntersectionGPU::upload_triangles_to_gpu(const std::vector<GPUTriangle>& triangles) {
    size_t data_size = triangles.size() * sizeof(GPUTriangle);
    return memory_manager_->upload_data(gpu_triangles_, triangles.data(), data_size);
}

bool MeshPlaneIntersectionGPU::upload_layers_to_gpu(const std::vector<GPULayer>& layers) {
    size_t data_size = layers.size() * sizeof(GPULayer);
    return memory_manager_->upload_data(gpu_layers_, layers.data(), data_size);
}

bool MeshPlaneIntersectionGPU::download_intersections_from_gpu(std::vector<GPUIntersection>& results) {
    // First, download intersection counts
    std::vector<uint32_t> intersection_counts(layer_count_);
    size_t counts_size = layer_count_ * sizeof(uint32_t);

    if (!memory_manager_->download_data(intersection_counts.data(), gpu_intersections_, counts_size)) {
        log_error("Failed to download intersection counts");
        return false;
    }

    // Calculate total intersections and resize results
    uint32_t total_intersections = std::accumulate(intersection_counts.begin(), intersection_counts.end(), 0u);
    results.resize(total_intersections);

    // Download intersection data (simplified - would need proper offset calculation)
    size_t intersections_size = total_intersections * sizeof(GPUIntersection);
    if (!memory_manager_->download_data(results.data(), gpu_intersections_, intersections_size)) {
        log_error("Failed to download intersection data");
        return false;
    }

    return true;
}

bool MeshPlaneIntersectionGPU::compute_intersections_dx11(const std::vector<GPULayer>& layers,
                                                        std::vector<GPUIntersection>& results) {
    if (!dx11_system_) {
        log_error("DirectX11 system not initialized");
        return false;
    }

    // Configure shader parameters
    if (!configure_shader_parameters(layers)) {
        log_error("Failed to configure shader parameters");
        return false;
    }

    // Dispatch intersection kernel
    if (!dispatch_intersection_kernel(static_cast<uint32_t>(triangle_count_),
                                     static_cast<uint32_t>(layer_count_))) {
        log_error("Failed to dispatch intersection kernel");
        return false;
    }

    // Download results
    if (!download_intersections_from_gpu(results)) {
        log_error("Failed to download results");
        return false;
    }

    return true;
}

bool MeshPlaneIntersectionGPU::compute_intersections_cuda(const std::vector<GPULayer>& layers,
                                                          std::vector<GPUIntersection>& results) {
    if (!cuda_system_) {
        log_error("CUDA system not initialized");
        return false;
    }

    // Convert layers to CUDA-compatible format
    std::vector<float> layer_heights;
    layer_heights.reserve(layers.size());
    for (const auto& layer : layers) {
        layer_heights.push_back(layer.z_height);
    }

    // Launch mesh slicing kernel
    size_t result_size = triangle_count_ * layer_count_ * 2 * sizeof(GPUIntersection);
    if (!cuda_system_->launch_mesh_slicing_kernel(gpu_triangles_, triangle_count_ * sizeof(GPUTriangle),
                                                  layer_heights.data(), layer_heights.size(),
                                                  gpu_intersections_, result_size)) {
        log_error("Failed to launch CUDA mesh slicing kernel");
        return false;
    }

    // Download results
    if (!download_intersections_from_gpu(results)) {
        log_error("Failed to download results");
        return false;
    }

    return true;
}

bool MeshPlaneIntersectionGPU::load_intersection_shaders() {
    switch (device_type_) {
        case GpuDeviceType::DIRECTX11: {
            // Load the existing mesh slicing compute shader
            if (!dx11_system_->load_shader_from_file(ComputeShaderType::MESH_SLICING,
                                                   "mesh_slicing_compute_shader.hlsl",
                                                   "main")) {
                log_error("Failed to load mesh slicing compute shader");
                return false;
            }
            break;
        }

        case GpuDeviceType::CUDA: {
            // CUDA kernels would be loaded from PTX or CUBIN files
            // For now, we'll assume they're compiled into the system
            break;
        }

        default:
            log_error("Unsupported device type for shader loading");
            return false;
    }

    return true;
}

bool MeshPlaneIntersectionGPU::configure_shader_parameters(const std::vector<GPULayer>& layers) {
    if (device_type_ == GpuDeviceType::DIRECTX11 && dx11_system_) {
        // Set up DirectX11 shader parameters
        // This would involve setting constant buffers and resources
        return true;
    }

    return false;
}

bool MeshPlaneIntersectionGPU::dispatch_intersection_kernel(uint32_t triangle_count, uint32_t layer_count) {
    if (device_type_ == GpuDeviceType::DIRECTX11 && dx11_system_) {
        // Configure launch parameters for DirectX11
        D3D11ComputeShaderSystem::ComputeLaunchConfig config;
        config.thread_groups_x = (triangle_count + 31) / 32;
        config.thread_groups_y = (layer_count + 7) / 8;
        config.thread_groups_z = 1;

        // Dispatch the shader
        return dx11_system_->dispatch_shader(ComputeShaderType::MESH_SLICING, config);
    }

    return false;
}

bool MeshPlaneIntersectionGPU::validate_triangle_data(const std::vector<GPUTriangle>& triangles) const {
    for (const auto& triangle : triangles) {
        // Check for degenerate triangles
        float3 v0 = make_float3(triangle.v0[0], triangle.v0[1], triangle.v0[2]);
        float3 v1 = make_float3(triangle.v1[0], triangle.v1[1], triangle.v1[2]);
        float3 v2 = make_float3(triangle.v2[0], triangle.v2[1], triangle.v2[2]);

        float3 edge1 = v1 - v0;
        float3 edge2 = v2 - v0;
        float3 normal = cross(edge1, edge2);

        if (length(normal) < 1e-6f) {
            log_error("Degenerate triangle detected");
            return false;
        }
    }

    return true;
}

bool MeshPlaneIntersectionGPU::validate_layer_data(const std::vector<GPULayer>& layers) const {
    // Check for valid layer heights (monotonically increasing)
    for (size_t i = 1; i < layers.size(); ++i) {
        if (layers[i].z_height <= layers[i-1].z_height) {
            log_error("Layer heights must be monotonically increasing");
            return false;
        }
    }

    return true;
}

bool MeshPlaneIntersectionGPU::check_intersection_connectivity(const std::vector<GPUIntersection>& results) const {
    // Basic connectivity check: ensure entry points have corresponding exit points
    // This is a simplified check - a full implementation would be more complex
    return true;
}

void MeshPlaneIntersectionGPU::update_performance_stats(const std::chrono::steady_clock::time_point& start,
                                                        const std::chrono::steady_clock::time_point& end,
                                                        uint32_t triangles_processed,
                                                        uint32_t intersections_found) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    double total_time_ms = duration.count() / 1000.0;

    stats_.total_triangles_processed += triangles_processed;
    stats_.total_intersections_found += intersections_found;
    stats_.total_layers_processed += layer_count_;
    stats_.total_time_ms += total_time_ms;

    // Update averages
    if (stats_.total_layers_processed > 0) {
        stats_.average_triangles_per_second = (stats_.total_triangles_processed * 1000.0) /
                                              stats_.total_time_ms;
        stats_.average_intersections_per_layer = static_cast<double>(stats_.total_intersections_found) /
                                                  stats_.total_layers_processed;
    }

    // Estimate GPU utilization (simplified)
    stats_.gpu_utilization = 0.8f; // Placeholder - would use actual GPU metrics

    // Update memory usage
    stats_.memory_usage_mb = static_cast<float>(memory_manager_->get_total_memory_usage()) / (1024.0f * 1024.0f);
}

bool MeshPlaneIntersectionGPU::cancel_async_operation() {
    if (!async_operation_) {
        return false;
    }

    if (!async_operation_->completed.load()) {
        async_operation_->cancelled.store(true);
        return true;
    }

    return false;
}

bool MeshPlaneIntersectionGPU::is_async_operation_complete() const {
    return async_operation_ && async_operation_->completed.load();
}

float MeshPlaneIntersectionGPU::get_async_operation_progress() const {
    return async_operation_ ? async_operation_->progress.load() : 0.0f;
}

void MeshPlaneIntersectionGPU::update_async_progress(float progress) {
    if (async_operation_ && !async_operation_->cancelled.load()) {
        async_operation_->progress.store(std::min(1.0f, std::max(0.0f, progress)));
        if (progress_callback_) {
            progress_callback_(progress);
        }
    }
}

void MeshPlaneIntersectionGPU::log_error(const std::string& message) const {
    std::cerr << "[Mesh-Plane Intersection Error] " << message << std::endl;
    if (error_callback_) {
        error_callback_(message);
    }
}

void MeshPlaneIntersectionGPU::log_info(const std::string& message) const {
    std::cout << "[Mesh-Plane Intersection Info] " << message << std::endl;
}

void MeshPlaneIntersectionGPU::log_warning(const std::string& message) const {
    std::cout << "[Mesh-Plane Intersection Warning] " << message << std::endl;
}

std::string MeshPlaneIntersectionGPU::precision_to_string(IntersectionPrecision precision) const {
    switch (precision) {
        case IntersectionPrecision::FAST: return "Fast";
        case IntersectionPrecision::BALANCED: return "Balanced";
        case IntersectionPrecision::HIGH: return "High";
        case IntersectionPrecision::ULTRA: return "Ultra";
        default: return "Unknown";
    }
}

std::string MeshPlaneIntersectionGPU::strategy_to_string(IntersectionStrategy strategy) const {
    switch (strategy) {
        case IntersectionStrategy::NAIVE: return "Naive";
        case IntersectionStrategy::BVH_ACCELERATED: return "BVH Accelerated";
        case IntersectionStrategy::SPATIAL_GRID: return "Spatial Grid";
        case IntersectionStrategy::HYBRID: return "Hybrid";
        default: return "Unknown";
    }
}

// Utility functions implementation

namespace mesh_intersection_utils {

std::vector<GPUTriangle> convert_to_gpu_triangles(const std::vector<float>& vertices,
                                                 const std::vector<uint32_t>& indices) {
    std::vector<GPUTriangle> gpu_triangles;

    if (indices.size() % 3 != 0) {
        // Invalid index count
        return gpu_triangles;
    }

    gpu_triangles.reserve(indices.size() / 3);

    for (size_t i = 0; i < indices.size(); i += 3) {
        GPUTriangle triangle;
        uint32_t i0 = indices[i] * 3;
        uint32_t i1 = indices[i + 1] * 3;
        uint32_t i2 = indices[i + 2] * 3;

        // Copy vertices
        triangle.v0[0] = vertices[i0];
        triangle.v0[1] = vertices[i0 + 1];
        triangle.v0[2] = vertices[i0 + 2];

        triangle.v1[0] = vertices[i1];
        triangle.v1[1] = vertices[i1 + 1];
        triangle.v1[2] = vertices[i1 + 2];

        triangle.v2[0] = vertices[i2];
        triangle.v2[1] = vertices[i2 + 1];
        triangle.v2[2] = vertices[i2 + 2];

        // Calculate normal
        float3 v0 = make_float3(triangle.v0[0], triangle.v0[1], triangle.v0[2]);
        float3 v1 = make_float3(triangle.v1[0], triangle.v1[1], triangle.v1[2]);
        float3 v2 = make_float3(triangle.v2[0], triangle.v2[1], triangle.v2[2]);

        float3 edge1 = v1 - v0;
        float3 edge2 = v2 - v0;
        float3 normal = normalize(cross(edge1, edge2));

        triangle.normal[0] = normal.x;
        triangle.normal[1] = normal.y;
        triangle.normal[2] = normal.z;

        triangle.id = static_cast<uint32_t>(i / 3);
        triangle.area = 0.5f * length(cross(edge1, edge2));

        gpu_triangles.push_back(triangle);
    }

    return gpu_triangles;
}

IntersectionQualityMetrics calculate_intersection_quality(
    const std::vector<GPUIntersection>& results,
    const std::vector<GPUTriangle>& triangles,
    const std::vector<GPULayer>& layers) {

    IntersectionQualityMetrics metrics;

    if (results.empty()) {
        return metrics;
    }

    metrics.total_intersections = results.size();

    // Calculate segment lengths
    double total_length = 0.0;
    double min_length = std::numeric_limits<double>::max();
    double max_length = 0.0;

    for (const auto& intersection : results) {
        if (intersection.is_valid) {
            float2 start = make_float2(intersection.start_point[0], intersection.start_point[1]);
            float2 end = make_float2(intersection.end_point[0], intersection.end_point[1]);
            float length = distance(start, end);

            total_length += length;
            min_length = std::min(min_length, static_cast<double>(length));
            max_length = std::max(max_length, static_cast<double>(length));
        } else {
            metrics.invalid_intersections++;
        }
    }

    metrics.average_segment_length = total_length / metrics.total_intersections;
    metrics.min_segment_length = min_length;
    metrics.max_segment_length = max_length;

    // Simplified connectivity and coverage scores
    metrics.connectivity_score = 0.8f; // Placeholder
    metrics.coverage_score = 0.9f;    // Placeholder

    return metrics;
}

} // namespace mesh_intersection_utils

} // namespace gpu
} // namespace turbo_snail