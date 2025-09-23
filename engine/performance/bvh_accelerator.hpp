/**
 * @file bvh_accelerator.hpp
 * @brief Bounding Volume Hierarchy (BVH) with SAH optimization
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <algorithm>
#include <limits>
#include <array>

namespace turbo_snail {
namespace performance {

/**
 * @brief BVH node types
 */
enum class BVHNodeType {
    LEAF,    // Leaf node containing triangles
    INTERNAL // Internal node with children
};

/**
 * @brief BVH node structure
 */
struct BVHNode {
    BVHNodeType type = BVHNodeType::LEAF;
    geometry::BoundingBox bounds;

    // For leaf nodes
    size_t triangle_start = 0;
    size_t triangle_count = 0;

    // For internal nodes
    std::unique_ptr<BVHNode> left = nullptr;
    std::unique_ptr<BVHNode> right = nullptr;

    // Splitting information for debugging
    int split_axis = -1;
    double split_position = 0.0;

    BVHNode() = default;
    bool is_leaf() const { return type == BVHNodeType::LEAF; }
};

/**
 * @brief BVH construction parameters
 */
struct BVHParams {
    size_t max_triangles_per_leaf = 8;
    size_t max_depth = 20;
    bool use_sah = true;  // Use Surface Area Heuristic
    double sah_cost_intersection = 1.0;
    double sah_cost_traversal = 0.125;
    size_t bin_count = 32;  // For SAH binning
};

/**
 * @brief BVH traversal state for iterative traversal
 */
struct BVHTraversalState {
    const BVHNode* node;
    double t_min;
    double t_max;
};

/**
 * @brief Bounding Volume Hierarchy accelerator
 */
class BVHAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param params BVH construction parameters
     */
    explicit BVHAccelerator(const geometry::Mesh& mesh,
                           const BVHParams& params = BVHParams{});

    /**
     * @brief Find closest triangle to point
     * @param point Query point
     * @param max_distance Maximum search distance
     * @return Distance and triangle index
     */
    std::pair<double, size_t> find_closest_triangle(
        const geometry::Point3D& point,
        double max_distance = std::numeric_limits<double>::max()
    ) const;

    /**
     * @brief Cast ray and find first intersection
     * @param origin Ray origin
     * @param direction Ray direction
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
     * @brief Get BVH statistics
     */
    struct Stats {
        size_t total_nodes = 0;
        size_t leaf_nodes = 0;
        size_t internal_nodes = 0;
        size_t max_depth = 0;
        double avg_triangles_per_leaf = 0.0;
        double memory_usage_mb = 0.0;
        double build_time_seconds = 0.0;
        double sah_cost = 0.0;
    };

    Stats get_statistics() const;

    /**
     * @brief Validate BVH structure (for debugging)
     */
    bool validate() const;

private:
    const geometry::Mesh* mesh_;
    BVHParams params_;
    std::unique_ptr<BVHNode> root_;
    mutable Stats stats_;

    // Triangle indices for leaf nodes
    std::vector<size_t> triangle_indices_;

    /**
     * @brief Build BVH recursively
     * @param node Current node to build
     * @param start Start index of triangles
     * @param end End index of triangles
     * @param depth Current depth
     */
    void build_node(BVHNode* node, size_t start, size_t end, int depth);

    /**
     * @brief Calculate bounding box for triangle range
     */
    geometry::BoundingBox calculate_bounds(size_t start, size_t end) const;

    /**
     * @brief Find best split using SAH
     */
    std::pair<int, double> find_sah_split(size_t start, size_t end,
                                         const geometry::BoundingBox& bounds) const;

    /**
     * @brief Partition triangles by axis
     */
    size_t partition_triangles(size_t start, size_t end, int axis, double position);

    /**
     * @brief Ray-AABB intersection test
     */
    bool ray_aabb_intersection(const geometry::Point3D& origin,
                              const geometry::Point3D& direction,
                              const geometry::BoundingBox& bbox,
                              double& t_min, double& t_max) const;

    /**
     * @brief Point-AABB distance
     */
    double point_aabb_distance(const geometry::Point3D& point,
                               const geometry::BoundingBox& bbox) const;

    /**
     * @brief Update statistics recursively
     */
    void update_stats(const BVHNode* node, int depth = 0);

    /**
     * @brief Validate node recursively
     */
    bool validate_node(const BVHNode* node) const;
};

/**
 * @brief Multi-threaded BVH operations
 */
class ParallelBVHOps {
public:
    /**
     * @brief Process multiple ray casts in parallel using BVH
     */
    static std::vector<RayIntersection> parallel_ray_cast(
        const BVHAccelerator& bvh,
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    );

    /**
     * @brief Find closest triangles for multiple points in parallel
     */
    static std::vector<std::pair<double, size_t>> parallel_closest_triangles(
        const BVHAccelerator& bvh,
        const std::vector<geometry::Point3D>& points,
        double max_distance = std::numeric_limits<double>::max()
    );

    /**
     * @brief Build multiple BVHs in parallel (for batch processing)
     */
    static std::vector<std::unique_ptr<BVHAccelerator>> parallel_build(
        const std::vector<const geometry::Mesh*>& meshes,
        const BVHParams& params = BVHParams{}
    );
};

} // namespace performance
} // namespace turbo_snail