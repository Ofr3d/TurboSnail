/**
 * @file gpu_spatial_accelerator.hpp
 * @brief GPU-Accelerated Spatial Indexing Header for TurboSnail
 *
 * Provides spatial acceleration structures (BVH, spatial hashing) for
 * efficient triangle filtering and early rejection on GPU.
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "opencl_acceleration_system.hpp"
#include <vector>
#include <memory>
#include <cstdint>

namespace turbo_snail {
namespace gpu {

/**
 * @brief Configuration for GPU spatial acceleration
 */
struct SpatialAccelerationConfig {
    size_t grid_size = 64;                    // Spatial grid resolution
    size_t max_triangles_per_cell = 1000;    // Max triangles per grid cell
    bool enable_bvh = true;                   // Enable BVH acceleration
    bool enable_spatial_hashing = true;       // Enable spatial grid hashing
    float cell_size_threshold = 0.1f;        // Minimum cell size threshold
};

/**
 * @brief GPU-friendly triangle structure with precomputed bounds
 */
struct GPUTriangle {
    cl_float4 v0, v1, v2;      // Triangle vertices
    int triangle_id;            // Original triangle ID
    float min_z, max_z;        // Precomputed Z bounds
    float min_x, max_x;        // Precomputed X bounds
    float min_y, max_y;        // Precomputed Y bounds
};

/**
 * @brief Mesh bounding volume structure
 */
struct MeshBounds {
    float min_x, max_x;
    float min_y, max_y;
    float min_z, max_z;
};

/**
 * @brief BVH node structure for hierarchical spatial queries
 */
struct BVHNode {
    float min_x, max_x;
    float min_y, max_y;
    float min_z, max_z;
    int triangle_count;
    int first_triangle;
    int left_child, right_child;
    int is_leaf;
};

/**
 * @brief Spatial grid information structure
 */
struct SpatialGridInfo {
    int grid_size;
    float cell_size_x, cell_size_y;
    float bounds_min_x, bounds_min_y;
    int total_triangles;
};

/**
 * @brief GPU-Accelerated Spatial Indexing System
 *
 * Provides efficient spatial indexing for triangle filtering and early rejection
 * during GPU slicing operations. Dramatically reduces the number of triangles
 * processed per layer through spatial subdivision and hierarchical queries.
 */
class GPUSpatialAccelerator {
public:
    explicit GPUSpatialAccelerator();
    ~GPUSpatialAccelerator();

    /**
     * @brief Initialize spatial accelerator with OpenCL system
     */
    bool initialize(OpenCLAccelerationSystem* opencl_system);

    /**
     * @brief Build spatial structures for given mesh
     */
    bool build_spatial_structure(const geometry::Mesh& mesh);

    /**
     * @brief Filter triangles that could intersect a specific layer
     */
    std::vector<int> filter_triangles_for_layer(double layer_z, double tolerance = 1e-6f) const;

    /**
     * @brief Check if spatial accelerator is ready
     */
    bool is_initialized() const { return initialized_; }

    /**
     * @brief Get spatial filtering statistics
     */
    SpatialAccelerationStats get_stats() const { return stats_; }

    // Configuration setters
    void set_grid_size(size_t size) { spatial_grid_size_ = size; }
    void set_max_triangles_per_cell(size_t max) { max_triangles_per_cell_ = max; }
    void enable_bvh(bool enable) { enable_bvh_acceleration_ = enable; }
    void enable_spatial_hashing(bool enable) { enable_spatial_hashing_ = enable; }

private:
    // GPU system reference
    OpenCLAccelerationSystem* opencl_system_;

    // Spatial configuration
    size_t spatial_grid_size_;
    size_t max_triangles_per_cell_;
    bool enable_bvh_acceleration_;
    bool enable_spatial_hashing_;
    float cell_size_threshold_;

    // GPU buffers for spatial structures
    std::vector<cl_mem> spatial_buffers_;
    cl_mem spatial_grid_data_buffer_;
    cl_mem spatial_grid_offsets_buffer_;
    cl_mem spatial_grid_counts_buffer_;
    cl_mem bvh_buffer_;
    cl_mem z_sorted_indices_buffer_;
    std::vector<cl_mem> index_buffers_;

    // Spatial metadata
    SpatialGridInfo spatial_grid_info_;
    MeshBounds mesh_bounds_;

    // Statistics
    mutable SpatialAccelerationStats stats_;

    // State
    bool initialized_;

    // Private methods
    void cleanup();

    std::vector<GPUTriangle> prepare_gpu_triangles(const geometry::Mesh& mesh) const;
    MeshBounds calculate_mesh_bounds(const geometry::Mesh& mesh) const;

    bool build_spatial_grid(const std::vector<GPUTriangle>& triangles, const MeshBounds& bounds);
    bool build_bvh_structure(const std::vector<GPUTriangle>& triangles, const MeshBounds& bounds);
    bool create_z_sorted_indices(const std::vector<GPUTriangle>& triangles);

    bool compile_spatial_kernels();
};

/**
 * @brief Spatial acceleration performance statistics
 */
struct SpatialAccelerationStats {
    size_t total_triangles_processed = 0;
    size_t triangles_early_rejected = 0;
    double spatial_filter_time_ms = 0.0;
    double grid_construction_time_ms = 0.0;
    double average_filter_efficiency = 0.0; // 0.0 to 1.0
    size_t memory_usage_bytes = 0;
};

/**
 * @brief Utility functions for GPU spatial acceleration
 */
namespace gpu_utils {

/**
 * @brief Create spatial accelerator with given configuration
 */
std::unique_ptr<GPUSpatialAccelerator> create_spatial_accelerator(
    OpenCLAccelerationSystem& opencl_system,
    const SpatialAccelerationConfig& config = SpatialAccelerationConfig{}
);

/**
 * @brief Estimate spatial acceleration benefit for given mesh
 */
double estimate_spatial_acceleration_benefit(
    size_t triangle_count,
    size_t layer_count,
    double avg_triangle_area = 1.0
);

/**
 * @brief Calculate optimal grid size for given triangle count
 */
size_t calculate_optimal_grid_size(size_t triangle_count, float mesh_volume = 1.0f);

/**
 * @brief Check if spatial acceleration is beneficial for given mesh
 */
bool is_spatial_acceleration_beneficial(
    size_t triangle_count,
    size_t layer_count,
    float spatial_complexity = 1.0f
);

} // namespace gpu_utils

} // namespace gpu
} // namespace turbo_snail