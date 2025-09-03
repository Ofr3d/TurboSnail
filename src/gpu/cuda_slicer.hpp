#pragma once

#include "../core/geometry/geometry_types.hpp"
#include <vector>
#include <memory>

#ifdef CUDA_AVAILABLE
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#endif

namespace mako {
namespace gpu {

/**
 * @brief GPU-Accelerated Triangle-Plane Intersection for massive models
 * 
 * This system provides CUDA-accelerated slicing for models with >1M triangles.
 * Falls back to CPU processing if CUDA is not available.
 */
class CUDASlicer {
public:
    struct GPUTriangle {
        float v0[3], v1[3], v2[3];  // Vertices (32-bit for GPU efficiency)
        int material_id;
    };
    
    struct SliceResult {
        std::vector<std::vector<mako::geometry::Point2D>> layer_polygons;
        bool used_gpu;
        float gpu_time_ms;
        size_t triangles_processed;
    };
    
    /**
     * @brief Initialize CUDA context and check GPU capability
     */
    static bool initialize();
    
    /**
     * @brief Check if CUDA is available and suitable for acceleration
     */
    static bool is_cuda_available();
    
    /**
     * @brief Get GPU memory info for large model handling
     */
    static size_t get_gpu_memory_mb();
    
    /**
     * @brief GPU-accelerated multi-layer slicing
     * 
     * @param mesh Input mesh (automatically converted to GPU format)
     * @param z_heights Layer heights to slice at
     * @param batch_size Number of layers to process simultaneously
     * @return SliceResult with polygons and performance metrics
     */
    static SliceResult slice_mesh_gpu(
        const mako::geometry::Mesh& mesh,
        const std::vector<double>& z_heights,
        size_t batch_size = 16
    );
    
    /**
     * @brief Estimate if GPU acceleration will be beneficial
     * 
     * @param triangle_count Number of triangles in model
     * @param layer_count Number of layers to slice
     * @return true if GPU acceleration recommended
     */
    static bool should_use_gpu(size_t triangle_count, size_t layer_count);
    
    /**
     * @brief Clean up GPU resources
     */
    static void cleanup();
    
private:
    static bool cuda_initialized_;
    static int device_count_;
    static size_t gpu_memory_bytes_;
    
    /**
     * @brief Convert mesh to GPU-optimized format
     */
    static std::vector<GPUTriangle> convert_to_gpu_format(const mako::geometry::Mesh& mesh);
    
    /**
     * @brief CPU fallback for systems without CUDA
     */
    static SliceResult slice_mesh_cpu_fallback(
        const mako::geometry::Mesh& mesh,
        const std::vector<double>& z_heights
    );
};

// CUDA kernel declarations (only compiled with NVCC)
#ifdef CUDA_AVAILABLE
extern "C" {
    /**
     * @brief CUDA kernel for parallel triangle-plane intersection
     * 
     * Each CUDA thread processes one triangle against one layer height.
     * This provides massive parallelization for large models.
     * 
     * @param triangles Array of triangles in GPU memory
     * @param triangle_count Number of triangles
     * @param z_heights Array of layer heights
     * @param layer_count Number of layers
     * @param intersections Output array for intersection results
     */
    void launch_triangle_plane_intersection_kernel(
        const CUDASlicer::GPUTriangle* triangles,
        size_t triangle_count,
        const float* z_heights,
        size_t layer_count,
        float* intersections,
        int* intersection_counts
    );
}
#endif

} // namespace gpu
} // namespace mako