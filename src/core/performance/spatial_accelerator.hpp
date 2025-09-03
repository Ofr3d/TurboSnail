/**
 * @file spatial_accelerator.hpp
 * @brief Spatial acceleration structures for fast geometric queries
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief 3D grid cell for spatial partitioning
 */
struct GridCell {
    std::vector<size_t> triangle_indices;
    geometry::BoundingBox bounds;
    bool is_empty() const { return triangle_indices.empty(); }
};

/**
 * @brief Spatial grid parameters
 */
struct SpatialGridParams {
    double cell_size = 1.0;  // Size of grid cells in mm
    bool adaptive_sizing = true;  // Automatically determine cell size
    size_t max_triangles_per_cell = 50;  // Split cells with more triangles
    size_t max_depth = 8;  // Maximum subdivision depth
};

/**
 * @brief Ray-triangle intersection result
 */
struct RayIntersection {
    bool hit = false;
    double distance = 0.0;
    geometry::Point3D point;
    geometry::Point3D normal;
    size_t triangle_index = 0;
};

/**
 * @brief Spatial acceleration structure for fast geometric queries
 */
class SpatialAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh to accelerate
     * @param params Grid parameters
     */
    explicit SpatialAccelerator(const geometry::Mesh& mesh, 
                                const SpatialGridParams& params = SpatialGridParams{});
    
    /**
     * @brief Find closest triangle to point
     * @param point Query point
     * @param max_distance Maximum search distance
     * @return Distance and triangle index, or -1 if none found
     */
    std::pair<double, size_t> find_closest_triangle(
        const geometry::Point3D& point,
        double max_distance = std::numeric_limits<double>::max()
    ) const;
    
    /**
     * @brief Cast ray and find first intersection
     * @param origin Ray origin
     * @param direction Ray direction (should be normalized)
     * @param max_distance Maximum ray distance
     * @return Intersection result
     */
    RayIntersection cast_ray(
        const geometry::Point3D& origin,
        const geometry::Point3D& direction,
        double max_distance = std::numeric_limits<double>::max()
    ) const;
    
    /**
     * @brief Find all triangles within radius of point
     * @param point Query point
     * @param radius Search radius
     * @return Triangle indices within radius
     */
    std::vector<size_t> find_triangles_in_radius(
        const geometry::Point3D& point,
        double radius
    ) const;
    
    /**
     * @brief Find triangles intersecting bounding box
     * @param bbox Query bounding box
     * @return Triangle indices intersecting box
     */
    std::vector<size_t> find_triangles_in_box(
        const geometry::BoundingBox& bbox
    ) const;
    
    /**
     * @brief Check if point is inside mesh (ray casting method)
     * @param point Query point
     * @return True if point is inside mesh
     */
    bool is_point_inside(const geometry::Point3D& point) const;
    
    /**
     * @brief Get acceleration structure statistics
     */
    struct Stats {
        size_t total_cells = 0;
        size_t occupied_cells = 0;
        size_t total_triangles = 0;
        double avg_triangles_per_cell = 0.0;
        double memory_usage_mb = 0.0;
        double build_time_seconds = 0.0;
    };
    
    Stats get_statistics() const;

private:
    const geometry::Mesh* mesh_;
    SpatialGridParams params_;
    
    // 3D grid structure
    std::vector<std::vector<std::vector<GridCell>>> grid_;
    geometry::BoundingBox bounds_;
    geometry::Point3D grid_size_;
    geometry::Point3D cell_dimensions_;
    
    // Performance statistics
    mutable Stats stats_;
    
    /**
     * @brief Build the spatial grid
     */
    void build_grid();
    
    /**
     * @brief Get grid coordinates for point
     * @param point 3D point
     * @return Grid coordinates (i, j, k)
     */
    std::tuple<int, int, int> get_grid_coordinates(const geometry::Point3D& point) const;
    
    /**
     * @brief Get grid cell at coordinates
     * @param i, j, k Grid coordinates
     * @return Pointer to cell or nullptr if out of bounds
     */
    const GridCell* get_cell(int i, int j, int k) const;
    
    /**
     * @brief Check if triangle intersects cell
     * @param triangle Triangle to check
     * @param cell_bounds Cell bounding box
     * @return True if triangle intersects cell
     */
    bool triangle_intersects_cell(const geometry::Triangle& triangle,
                                  const geometry::BoundingBox& cell_bounds) const;
    
    /**
     * @brief Ray-triangle intersection test
     * @param ray_origin Ray origin
     * @param ray_direction Ray direction
     * @param triangle Triangle to test
     * @param distance Output distance if intersection found
     * @return True if intersection found
     */
    bool ray_triangle_intersection(const geometry::Point3D& ray_origin,
                                   const geometry::Point3D& ray_direction,
                                   const geometry::Triangle& triangle,
                                   double& distance) const;
    
    /**
     * @brief Distance from point to triangle
     * @param point Query point
     * @param triangle Triangle
     * @return Shortest distance
     */
    double point_triangle_distance(const geometry::Point3D& point,
                                   const geometry::Triangle& triangle) const;
    
    static constexpr double EPSILON = 1e-10;
};

/**
 * @brief Multi-threaded spatial operations
 */
class ParallelSpatialOps {
public:
    /**
     * @brief Process multiple ray casts in parallel
     * @param accelerator Spatial accelerator
     * @param rays Vector of (origin, direction) pairs
     * @return Vector of intersection results
     */
    static std::vector<RayIntersection> parallel_ray_cast(
        const SpatialAccelerator& accelerator,
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    );
    
    /**
     * @brief Find closest triangles for multiple points in parallel
     * @param accelerator Spatial accelerator
     * @param points Query points
     * @param max_distance Maximum search distance
     * @return Vector of (distance, triangle_index) pairs
     */
    static std::vector<std::pair<double, size_t>> parallel_closest_triangles(
        const SpatialAccelerator& accelerator,
        const std::vector<geometry::Point3D>& points,
        double max_distance = std::numeric_limits<double>::max()
    );
    
    /**
     * @brief Check multiple points for inside/outside in parallel
     * @param accelerator Spatial accelerator
     * @param points Query points
     * @return Vector of boolean results
     */
    static std::vector<bool> parallel_inside_test(
        const SpatialAccelerator& accelerator,
        const std::vector<geometry::Point3D>& points
    );
};

} // namespace performance
} // namespace turbo_snail