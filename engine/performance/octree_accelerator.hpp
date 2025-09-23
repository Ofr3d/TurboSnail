/**
 * @file octree_accelerator.hpp
 * @brief Dynamic octree with LOD management for spatial queries
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <array>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief Octree node types
 */
enum class OctreeNodeType {
    LEAF,     // Leaf node containing triangles
    INTERNAL, // Internal node with children
    EMPTY     // Empty node (can be pruned)
};

/**
 * @brief Octree node structure
 */
struct OctreeNode {
    OctreeNodeType type = OctreeNodeType::EMPTY;
    geometry::BoundingBox bounds;

    // For leaf nodes
    std::vector<size_t> triangle_indices;
    uint8_t lod_level = 0; // Level of detail

    // For internal nodes
    std::array<std::unique_ptr<OctreeNode>, 8> children;
    uint8_t active_children = 0;

    // Node statistics
    size_t triangle_count = 0;
    double refinement_threshold = 0.0;
    bool is_dirty = false;

    OctreeNode() = default;
    bool is_leaf() const { return type == OctreeNodeType::LEAF; }
    bool is_empty() const { return type == OctreeNodeType::EMPTY; }
};

/**
 * @brief Octree construction parameters
 */
struct OctreeParams {
    double min_cell_size = 1.0;      // Minimum cell size in mm
    size_t max_triangles_per_cell = 16; // Split cells with more triangles
    size_t max_depth = 10;           // Maximum subdivision depth
    bool dynamic_refinement = true;   // Enable dynamic refinement based on query density
    bool enable_lod = true;          // Enable level of detail management
    double lod_threshold = 0.5;      // Distance threshold for LOD selection
    size_t memory_limit_mb = 512;    // Memory limit for dynamic allocation
};

/**
 * @brief Octant index for octree children
 */
enum class Octant {
    BOTTOM_LEFT_FRONT = 0,
    BOTTOM_RIGHT_FRONT = 1,
    BOTTOM_LEFT_BACK = 2,
    BOTTOM_RIGHT_BACK = 3,
    TOP_LEFT_FRONT = 4,
    TOP_RIGHT_FRONT = 5,
    TOP_LEFT_BACK = 6,
    TOP_RIGHT_BACK = 7
};

/**
 * @brief Dynamic octree with LOD management
 */
class OctreeAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param params Octree parameters
     */
    explicit OctreeAccelerator(const geometry::Mesh& mesh,
                              const OctreeParams& params = OctreeParams{});

    /**
     * @brief Destructor - ensures cleanup of dynamic nodes
     */
    ~OctreeAccelerator();

    /**
     * @brief Find closest triangle to point with LOD-aware search
     * @param point Query point
     * @param max_distance Maximum search distance
     * @return Distance and triangle index
     */
    std::pair<double, size_t> find_closest_triangle(
        const geometry::Point3D& point,
        double max_distance = std::numeric_limits<double>::max()
    ) const;

    /**
     * @brief Cast ray with LOD-aware traversal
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
     * @brief Find triangles within radius with adaptive refinement
     * @param point Query point
     * @param radius Search radius
     * @return Triangle indices within radius
     */
    std::vector<size_t> find_triangles_in_radius(
        const geometry::Point3D& point,
        double radius
    ) const;

    /**
     * @brief Find triangles in bounding box with LOD selection
     * @param bbox Query bounding box
     * @return Triangle indices intersecting box
     */
    std::vector<size_t> find_triangles_in_box(
        const geometry::BoundingBox& bbox
    ) const;

    /**
     * @brief Check if point is inside mesh (ray casting with LOD)
     * @param point Query point
     * @return True if point is inside mesh
     */
    bool is_point_inside(const geometry::Point3D& point) const;

    /**
     * @brief Dynamic refinement based on query patterns
     * @param query_points Recent query points for adaptive refinement
     */
    void refine_adaptive(const std::vector<geometry::Point3D>& query_points);

    /**
     * @brief Prune empty nodes to save memory
     */
    void prune_empty_nodes();

    /**
     * @brief Update LOD levels based on camera/view parameters
     * @param view_position Camera position for LOD calculation
     * @param view_direction Camera direction
     */
    void update_lod_levels(const geometry::Point3D& view_position,
                          const geometry::Point3D& view_direction);

    /**
     * @brief Get octree statistics
     */
    struct Stats {
        size_t total_nodes = 0;
        size_t leaf_nodes = 0;
        size_t internal_nodes = 0;
        size_t empty_nodes = 0;
        size_t max_depth = 0;
        double avg_triangles_per_leaf = 0.0;
        double memory_usage_mb = 0.0;
        double build_time_seconds = 0.0;
        double refinement_time_seconds = 0.0;
        size_t pruned_nodes = 0;
        double avg_lod_level = 0.0;
    };

    Stats get_statistics() const;

    /**
     * @brief Validate octree structure
     */
    bool validate() const;

private:
    const geometry::Mesh* mesh_;
    OctreeParams params_;
    std::unique_ptr<OctreeNode> root_;
    mutable Stats stats_;

    // Dynamic refinement tracking
    mutable std::unordered_map<size_t, size_t> query_count_;
    mutable std::vector<geometry::Point3D> recent_queries_;
    mutable size_t query_counter_ = 0;

    /**
     * @brief Build octree recursively
     */
    void build_node(OctreeNode* node, size_t depth);

    /**
     * @brief Subdivide octree node
     */
    void subdivide_node(OctreeNode* node, size_t depth);

    /**
     * @brief Get octant index for point
     */
    Octant get_octant(const geometry::Point3D& point,
                     const geometry::Point3D& center) const;

    /**
     * @brief Create child bounds for octant
     */
    geometry::BoundingBox create_child_bounds(const geometry::BoundingBox& parent_bounds,
                                           Octant octant) const;

    /**
     * @brief Calculate refinement threshold for node
     */
    double calculate_refinement_threshold(const OctreeNode* node) const;

    /**
     * @brief Prune node recursively
     */
    bool prune_node(OctreeNode* node);

    /**
     * @brief Update LOD levels recursively
     */
    void update_lod_recursive(OctreeNode* node,
                             const geometry::Point3D& view_position,
                             const geometry::Point3D& view_direction,
                             uint8_t parent_lod = 0);

    /**
     * @brief Select appropriate LOD for query
     */
    uint8_t select_lod_level(const geometry::Point3D& query_point,
                            const geometry::Point3D& view_position,
                            const geometry::BoundingBox& node_bounds) const;

    /**
     * @brief Ray-octree node intersection
     */
    bool ray_node_intersection(const geometry::Point3D& origin,
                              const geometry::Point3D& direction,
                              const OctreeNode* node,
                              double& t_min, double& t_max) const;

    /**
     * @brief Point-node distance calculation
     */
    double point_node_distance(const geometry::Point3D& point,
                               const OctreeNode* node) const;

    /**
     * @brief Update statistics recursively
     */
    void update_stats(const OctreeNode* node, int depth = 0) const;

    /**
     * @brief Validate node recursively
     */
    bool validate_node(const OctreeNode* node, int depth = 0) const;
};

/**
 * @brief Multi-threaded octree operations
 */
class ParallelOctreeOps {
public:
    /**
     * @brief Process multiple ray casts in parallel using octree
     */
    static std::vector<RayIntersection> parallel_ray_cast(
        const OctreeAccelerator& octree,
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    );

    /**
     * @brief Build multiple octrees in parallel
     */
    static std::vector<std::unique_ptr<OctreeAccelerator>> parallel_build(
        const std::vector<const geometry::Mesh*>& meshes,
        const OctreeParams& params = OctreeParams{}
    );

    /**
     * @brief Parallel adaptive refinement
     */
    static void parallel_refine(
        OctreeAccelerator& octree,
        const std::vector<std::vector<geometry::Point3D>>& query_regions
    );
};

/**
 * @brief Octree-based spatial hashing for fast neighbor queries
 */
class OctreeSpatialHash {
public:
    /**
     * @brief Constructor
     * @param octree Reference to octree accelerator
     * @param hash_size Size of hash table
     */
    explicit OctreeSpatialHash(const OctreeAccelerator& octree,
                              size_t hash_size = 1024);

    /**
     * @brief Find nearest neighbors using spatial hashing
     */
    std::vector<size_t> find_neighbors(
        const geometry::Point3D& point,
        size_t k_neighbors = 10
    ) const;

    /**
     * @brief Insert query point for adaptive refinement
     */
    void insert_query(const geometry::Point3D& point);

    /**
     * @brief Update hash table based on octree changes
     */
    void update_hash_table();

private:
    const OctreeAccelerator& octree_;
    size_t hash_size_;
    std::vector<std::vector<size_t>> hash_table_;

    /**
     * @brief Hash function for 3D points
     */
    size_t hash_point(const geometry::Point3D& point) const;
};

} // namespace performance
} // namespace turbo_snail