/**
 * @file mesh_plane_intersection_gpu.hpp
 * @brief High-Performance Mesh-Plane Intersection GPU Acceleration
 *
 * This module provides GPU-accelerated mesh-plane intersection algorithms
 * for 3D slicing operations with optimized performance and precision.
 */

#pragma once

#include "gpu_memory_manager.hpp"
#include "d3d11_compute_shader_system.hpp"
#include "cuda_acceleration_system.hpp"
#include "multi_gpu_system.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace gpu {

/**
 * @brief Intersection precision levels
 */
enum class IntersectionPrecision {
    FAST,           // Fast intersection with basic precision
    BALANCED,       // Balanced performance and precision
    HIGH,           // High precision intersection
    ULTRA           // Ultra-high precision for critical operations
};

/**
 * @brief Intersection optimization strategies
 */
enum class IntersectionStrategy {
    NAIVE,          // Simple triangle-by-triangle intersection
    BVH_ACCELERATED, // BVH-accelerated intersection
    SPATIAL_GRID,   // Spatial grid-based intersection
    HYBRID          // Combination of strategies
};

/**
 * @brief Mesh triangle data structure for GPU
 */
struct GPUTriangle {
    float v0[3];     // Vertex 0 (x, y, z)
    float v1[3];     // Vertex 1 (x, y, z)
    float v2[3];     // Vertex 2 (x, y, z)
    float normal[3]; // Triangle normal
    uint32_t id;     // Triangle ID
    float area;      // Triangle area
    float padding[3]; // Alignment padding
};

/**
 * @brief Layer information for intersection
 */
struct GPULayer {
    float z_height;      // Z height of the layer
    float thickness;     // Layer thickness
    uint32_t index;       // Layer index
    uint32_t is_adaptive; // Whether this is an adaptive layer
    float tolerance;     // Intersection tolerance
    float padding[3];    // Alignment padding
};

/**
 * @brief Intersection result data structure
 */
struct GPUIntersection {
    float start_point[2]; // Start point of intersection segment (x, y)
    float end_point[2];   // End point of intersection segment (x, y)
    uint32_t triangle_id; // ID of intersected triangle
    float parameter_t;    // Parameter t along the triangle edge
    uint32_t is_entry;    // Whether this is an entry point
    uint32_t is_valid;    // Whether this intersection is valid
    float padding[2];     // Alignment padding
};

/**
 * @brief Intersection statistics
 */
struct IntersectionStats {
    uint64_t total_triangles_processed = 0;
    uint64_t total_intersections_found = 0;
    uint64_t total_layers_processed = 0;
    double gpu_processing_time_ms = 0.0;
    double memory_transfer_time_ms = 0.0;
    double total_time_ms = 0.0;
    uint32_t kernel_launches = 0;
    float gpu_utilization = 0.0f;
    uint32_t cache_hits = 0;
    uint32_t cache_misses = 0;
    double average_triangles_per_second = 0.0;
    double average_intersections_per_layer = 0.0;
    float memory_usage_mb = 0.0f;

    IntersectionStats() = default;
};

/**
 * @brief Mesh-Plane Intersection GPU Acceleration System
 */
class MeshPlaneIntersectionGPU {
public:
    MeshPlaneIntersectionGPU();
    ~MeshPlaneIntersectionGPU();

    // Initialization and configuration
    bool initialize(GpuDeviceType preferred_device = GpuDeviceType::DIRECTX11);
    void shutdown();
    bool is_initialized() const;

    // Mesh data management
    bool upload_mesh_data(const std::vector<GPUTriangle>& triangles);
    bool upload_mesh_data_async(const std::vector<GPUTriangle>& triangles,
                               std::function<void(bool success)> callback);
    bool update_mesh_data(const std::vector<GPUTriangle>& triangles, size_t start_index);
    bool clear_mesh_data();

    // Layer management
    bool set_layer_data(const std::vector<GPULayer>& layers);
    bool add_layer(const GPULayer& layer);
    bool remove_layer(uint32_t layer_index);
    bool clear_layer_data();

    // Intersection computation
    bool compute_intersections(const std::vector<GPULayer>& layers,
                             std::vector<GPUIntersection>& results);
    bool compute_intersections_async(const std::vector<GPULayer>& layers,
                                   std::function<void(const std::vector<GPUIntersection>&, bool)> callback);

    // Batch processing
    bool compute_all_intersections(std::vector<std::vector<GPUIntersection>>& layer_results);
    bool compute_all_intersections_async(std::function<void(const std::vector<std::vector<GPUIntersection>>&, bool)> callback);

    // Precision and optimization control
    void set_precision_level(IntersectionPrecision precision);
    void set_intersection_strategy(IntersectionStrategy strategy);
    void enable_conservative_rasterization(bool enable);
    void enable_adaptive_tolerance(bool enable);
    void set_tolerance_factor(float factor);

    // Performance optimization
    void enable_gpu_caching(bool enable);
    void enable_memory_optimization(bool enable);
    void enable_streaming_processing(bool enable);
    void set_batch_size(uint32_t batch_size);
    void set_memory_pool_size(size_t size_mb);

    // Multi-GPU support
    bool enable_multi_gpu(bool enable);
    bool set_multi_gpu_config(const MultiGpuConfig& config);
    bool distribute_intersections_across_gpus(const std::vector<GPULayer>& layers,
                                            std::vector<std::vector<GPUIntersection>>& results);

    // Asynchronous operations
    std::future<bool> compute_intersections_future(const std::vector<GPULayer>& layers);
    bool cancel_async_operation();
    bool is_async_operation_complete() const;
    float get_async_operation_progress() const;

    // Progress monitoring
    void set_progress_callback(std::function<void(float)> callback);
    void enable_progress_reporting(bool enable);

    // Statistics and monitoring
    const IntersectionStats& get_stats() const;
    void reset_stats();
    void enable_profiling(bool enable);
    std::string generate_performance_report() const;
    double estimate_processing_time(size_t triangle_count, size_t layer_count) const;

    // Quality control
    bool validate_intersection_results(const std::vector<GPUIntersection>& results,
                                     const std::vector<GPULayer>& layers) const;
    bool check_intersection_quality(const std::vector<GPUIntersection>& results,
                                   const std::vector<GPUTriangle>& triangles) const;
    std::vector<std::string> get_quality_warnings() const;

    // Debug and validation
    bool enable_debug_mode(bool enable);
    bool export_debug_data(const std::string& filename) const;
    bool run_validation_tests();
    std::string generate_debug_report() const;

    // Error handling
    bool get_last_error(std::string& error_message) const;
    void set_error_callback(std::function<void(const std::string&)> callback);
    void clear_errors();

    // Resource management
    bool check_memory_requirements(size_t triangle_count, size_t layer_count) const;
    size_t estimate_memory_usage(size_t triangle_count, size_t layer_count) const;
    bool optimize_memory_layout();

private:
    // System state
    bool is_initialized_ = false;
    GpuDeviceType device_type_ = GpuDeviceType::DIRECTX11;
    IntersectionPrecision precision_ = IntersectionPrecision::BALANCED;
    IntersectionStrategy strategy_ = IntersectionStrategy::BVH_ACCELERATED;
    bool conservative_rasterization_ = false;
    bool adaptive_tolerance_ = true;
    float tolerance_factor_ = 1.0f;

    // Configuration
    bool gpu_caching_enabled_ = true;
    bool memory_optimization_enabled_ = true;
    bool streaming_processing_enabled_ = false;
    uint32_t batch_size_ = 1024;
    size_t memory_pool_size_mb_ = 512;
    bool multi_gpu_enabled_ = false;
    bool debug_mode_enabled_ = false;
    bool profiling_enabled_ = false;
    bool progress_reporting_enabled_ = false;

    // GPU subsystems
    std::unique_ptr<GPUMemoryManager> memory_manager_;
    std::unique_ptr<D3D11ComputeShaderSystem> dx11_system_;
    std::unique_ptr<CudaAccelerationSystem> cuda_system_;
    std::unique_ptr<MultiGpuSystem> multi_gpu_system_;

    // GPU resources
    void* gpu_triangles_ = nullptr;
    void* gpu_layers_ = nullptr;
    void* gpu_intersections_ = nullptr;
    void* gpu_temp_buffer_ = nullptr;
    size_t triangle_count_ = 0;
    size_t layer_count_ = 0;
    size_t max_intersections_ = 0;

    // Statistics
    IntersectionStats stats_;
    mutable std::mutex stats_mutex_;

    // Error handling
    std::string last_error_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(float)> progress_callback_;

    // Asynchronous operation state
    struct AsyncOperation {
        std::future<bool> future;
        std::atomic<float> progress;
        std::atomic<bool> completed;
        std::atomic<bool> cancelled;
        std::chrono::steady_clock::time_point start_time;

        AsyncOperation() : progress(0.0f), completed(false), cancelled(false) {}
    };

    std::unique_ptr<AsyncOperation> async_operation_;
    mutable std::mutex async_mutex_;

    // Private methods
    bool initialize_gpu_subsystems();
    void cleanup_gpu_resources();
    bool allocate_gpu_memory(size_t triangle_count, size_t layer_count);
    bool upload_triangles_to_gpu(const std::vector<GPUTriangle>& triangles);
    bool upload_layers_to_gpu(const std::vector<GPULayer>& layers);
    bool download_intersections_from_gpu(std::vector<GPUIntersection>& results);

    // Intersection computation
    bool compute_intersections_dx11(const std::vector<GPULayer>& layers,
                                   std::vector<GPUIntersection>& results);
    bool compute_intersections_cuda(const std::vector<GPULayer>& layers,
                                   std::vector<GPUIntersection>& results);
    bool compute_intersections_multi_gpu(const std::vector<GPULayer>& layers,
                                        std::vector<GPUIntersection>& results);

    // Compute shader/kernel management
    bool load_intersection_shaders();
    bool configure_shader_parameters(const std::vector<GPULayer>& layers);
    bool dispatch_intersection_kernel(uint32_t triangle_count, uint32_t layer_count);

    // Optimization strategies
    bool build_spatial_acceleration_structures();
    bool optimize_for_adaptive_layers(const std::vector<GPULayer>& layers);
    bool apply_tolerance_optimization(const std::vector<GPULayer>& layers);

    // Performance monitoring
    void start_timing();
    void end_timing();
    void update_performance_stats(const std::chrono::steady_clock::time_point& start,
                                  const std::chrono::steady_clock::time_point& end,
                                  uint32_t triangles_processed, uint32_t intersections_found);

    // Validation and quality control
    bool validate_triangle_data(const std::vector<GPUTriangle>& triangles) const;
    bool validate_layer_data(const std::vector<GPULayer>& layers) const;
    bool check_intersection_topology(const std::vector<GPUIntersection>& results) const;
    bool check_intersection_connectivity(const std::vector<GPUIntersection>& results) const;

    // Utility methods
    size_t calculate_required_memory(size_t triangle_count, size_t layer_count) const;
    uint32_t calculate_optimal_batch_size(size_t triangle_count, size_t layer_count) const;
    float estimate_processing_progress(size_t triangles_processed, size_t total_triangles) const;
    void update_async_progress(float progress);
    void log_error(const std::string& message) const;
    void log_info(const std::string& message) const;
    void log_warning(const std::string& message) const;

    // Debug helpers
    void dump_intersection_data(const std::vector<GPUIntersection>& results,
                               const std::string& filename) const;
    std::string precision_to_string(IntersectionPrecision precision) const;
    std::string strategy_to_string(IntersectionStrategy strategy) const;
};

/**
 * @brief Utility functions for mesh-plane intersection
 */
namespace mesh_intersection_utils {

/**
 * @brief Convert CPU mesh data to GPU format
 */
std::vector<GPUTriangle> convert_to_gpu_triangles(const std::vector<float>& vertices,
                                                 const std::vector<uint32_t>& indices);

/**
 * @brief Convert GPU intersection results to CPU format
 */
std::vector<std::pair<float2, float2>> convert_from_gpu_intersections(
    const std::vector<GPUIntersection>& gpu_intersections);

/**
 * @brief Calculate optimal intersection parameters for given mesh
 */
IntersectionParams calculate_optimal_intersection_params(size_t triangle_count,
                                                       size_t layer_count,
                                                       float mesh_bounds[6]);

/**
 * @brief Estimate intersection quality metrics
 */
struct IntersectionQualityMetrics {
    double average_segment_length = 0.0;
    double max_segment_length = 0.0;
    double min_segment_length = 0.0;
    uint32_t total_intersections = 0;
    uint32_t invalid_intersections = 0;
    double connectivity_score = 0.0;
    double coverage_score = 0.0;

    IntersectionQualityMetrics() = default;
};

IntersectionQualityMetrics calculate_intersection_quality(
    const std::vector<GPUIntersection>& results,
    const std::vector<GPUTriangle>& triangles,
    const std::vector<GPULayer>& layers);

/**
 * @brief Optimize intersection parameters for specific mesh characteristics
 */
void optimize_intersection_parameters(const std::vector<GPUTriangle>& triangles,
                                    IntersectionPrecision& precision,
                                    IntersectionStrategy& strategy,
                                    float& tolerance_factor);

/**
 * @brief Generate intersection visualization data
 */
std::vector<float> generate_intersection_visualization_data(
    const std::vector<GPUIntersection>& results,
    const std::vector<GPULayer>& layers,
    float visualization_scale = 1.0f);

} // namespace mesh_intersection_utils

} // namespace gpu
} // namespace turbo_snail