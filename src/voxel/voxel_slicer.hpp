#pragma once

#include "../core/geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <unordered_map>

namespace mako {
namespace voxel {

/**
 * @brief Revolutionary Voxel-Based Slicing for Mega-Models
 * 
 * This system converts triangle meshes into 3D voxel grids, then extracts
 * layer polygons directly from the voxel data. This approach scales 
 * logarithmically with triangle count instead of linearly.
 * 
 * Performance Benefits:
 * - O(log n) complexity instead of O(n) for triangle intersection
 * - Massive parallelization opportunities
 * - Memory-efficient for repeated slicing operations
 * - Perfect for models with millions of triangles
 */

struct VoxelGrid {
    struct Voxel {
        bool is_solid = false;
        uint8_t material_id = 0;
        float density = 0.0f;  // For anti-aliasing and smoothing
    };
    
    // Grid parameters
    double voxel_size;          // Size of each voxel in mm
    int grid_x, grid_y, grid_z; // Grid dimensions
    double origin_x, origin_y, origin_z; // Grid origin
    
    // Voxel data (using flat array for cache efficiency)
    std::vector<Voxel> voxels;
    
    // Fast voxel access
    inline size_t get_index(int x, int y, int z) const {
        if (x < 0 || x >= grid_x || y < 0 || y >= grid_y || z < 0 || z >= grid_z) {
            return SIZE_MAX; // Invalid index
        }
        return static_cast<size_t>(z) * grid_x * grid_y + static_cast<size_t>(y) * grid_x + x;
    }
    
    inline Voxel& get_voxel(int x, int y, int z) {
        size_t idx = get_index(x, y, z);
        static Voxel empty_voxel; // Fallback for out-of-bounds
        return (idx != SIZE_MAX) ? voxels[idx] : empty_voxel;
    }
    
    inline const Voxel& get_voxel(int x, int y, int z) const {
        size_t idx = get_index(x, y, z);
        static const Voxel empty_voxel; // Fallback for out-of-bounds
        return (idx != SIZE_MAX) ? voxels[idx] : empty_voxel;
    }
};

struct VoxelSliceResult {
    std::vector<std::vector<mako::geometry::Polygon>> layer_polygons;
    bool used_voxel_approach;
    double voxelization_time_ms;
    double slicing_time_ms;
    size_t total_voxels;
    size_t solid_voxels;
};

class VoxelSlicer {
public:
    /**
     * @brief Determine if voxel approach is beneficial for this model
     */
    static bool should_use_voxel_approach(size_t triangle_count, size_t layer_count);
    
    /**
     * @brief Convert mesh to optimized voxel representation
     * 
     * @param mesh Input triangle mesh
     * @param voxel_size Size of each voxel (smaller = higher quality)
     * @param use_supersampling Use 2x2x2 subsampling for anti-aliasing
     * @return VoxelGrid representation of the mesh
     */
    static VoxelGrid voxelize_mesh(
        const mako::geometry::Mesh& mesh,
        double voxel_size = 0.1, // 0.1mm voxels for high quality
        bool use_supersampling = true
    );
    
    /**
     * @brief Extract layer polygons from voxel grid
     * 
     * @param grid Voxelized mesh
     * @param z_heights Layer heights to extract
     * @return VoxelSliceResult with extracted polygons
     */
    static VoxelSliceResult slice_voxel_grid(
        const VoxelGrid& grid,
        const std::vector<double>& z_heights
    );
    
    /**
     * @brief Complete voxel-based slicing pipeline
     * 
     * @param mesh Input mesh
     * @param z_heights Layer heights
     * @param voxel_size Voxel resolution (auto-calculated if 0)
     * @return VoxelSliceResult with performance metrics
     */
    static VoxelSliceResult slice_mesh_voxel(
        const mako::geometry::Mesh& mesh,
        const std::vector<double>& z_heights,
        double voxel_size = 0.0 // Auto-calculate optimal size
    );
    
private:
    /**
     * @brief Calculate optimal voxel size based on model characteristics
     */
    static double calculate_optimal_voxel_size(
        const mako::geometry::Mesh& mesh,
        double target_accuracy = 0.05 // 0.05mm target accuracy
    );
    
    /**
     * @brief Fast triangle rasterization into voxel grid
     * Uses Bresenham-like 3D rasterization for maximum performance
     */
    static void rasterize_triangle(
        VoxelGrid& grid,
        const mako::geometry::Triangle& triangle,
        uint8_t material_id = 0
    );
    
    /**
     * @brief Extract contour polygons from a voxel layer
     * Uses connected region merging to avoid polygon explosion
     */
    static std::vector<mako::geometry::Polygon> extract_layer_contours(
        const VoxelGrid& grid,
        double z_height
    );
    
    /**
     * @brief Flood-fill connected solid voxels to form regions
     */
    static void flood_fill_region(
        const VoxelGrid& grid,
        int z_layer,
        int start_x,
        int start_y,
        std::vector<std::vector<bool>>& visited,
        std::vector<std::pair<int, int>>& region_voxels
    );
    
    /**
     * @brief Create bounding polygon for connected voxel region
     */
    static mako::geometry::Polygon create_region_polygon(
        const VoxelGrid& grid,
        const std::vector<std::pair<int, int>>& region_voxels
    );
    
    /**
     * @brief Smooth and optimize extracted polygons
     */
    static std::vector<mako::geometry::Polygon> optimize_polygons(
        const std::vector<mako::geometry::Polygon>& raw_polygons
    );
};

/**
 * @brief Voxel-based optimization parameters
 */
struct VoxelOptimizationParams {
    double quality_factor = 1.0;      // 1.0 = standard, 2.0 = high quality, 0.5 = fast
    bool enable_anti_aliasing = true;  // Use supersampling for smooth edges
    bool enable_optimization = true;   // Post-process polygons for smoothness
    bool parallel_processing = true;   // Use multi-threading
    size_t memory_limit_mb = 2048;    // Maximum memory usage for voxel grid
};

} // namespace voxel
} // namespace mako