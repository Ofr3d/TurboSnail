/**
 * @file kdtree_accelerator.hpp
 * @brief KD-tree for efficient nearest neighbor and range queries
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <algorithm>
#include <queue>
#include <limits>

namespace turbo_snail {
namespace performance {

/**
 * @brief KD-tree node types
 */
enum class KDTreeNodeType {
    LEAF,     // Leaf node containing points/triangles
    INTERNAL  // Internal node with splitting plane
};

/**
 * @brief KD-tree node structure
 */
struct KDTreeNode {
    KDTreeNodeType type = KDTreeNodeType::LEAF;

    // For internal nodes
    int split_axis = -1;           // 0=X, 1=Y, 2=Z
    double split_position = 0.0;   // Position of splitting plane
    std::unique_ptr<KDTreeNode> left = nullptr;
    std::unique_ptr<KDTreeNode> right = nullptr;

    // For leaf nodes
    std::vector<size_t> triangle_indices;
    geometry::BoundingBox bounds;

    // Node statistics
    size_t depth = 0;
    size_t triangle_count = 0;

    KDTreeNode() = default;
    bool is_leaf() const { return type == KDTreeNodeType::LEAF; }
    bool is_internal() const { return type == KDTreeNodeType::INTERNAL; }
};

/**
 * @brief KD-tree construction parameters
 */
struct KDTreeParams {
    size_t max_triangles_per_leaf = 8;   // Maximum triangles in leaf node
    size_t max_depth = 20;               // Maximum tree depth
    bool use_surface_area_heuristic = true; // Use SAH for splitting
    bool enable_approximate_search = false; // Enable approximate nearest neighbor
    double approximation_epsilon = 0.1;  // Approximation tolerance
    size_t max_leaf_visits = 50;         // Maximum leaf visits for search
};

/**
 * @brief Nearest neighbor search result
 */
struct NearestNeighborResult {
    size_t triangle_index = SIZE_MAX;
    double distance = std::numeric_limits<double>::max();
    geometry::Point3D closest_point;
};

/**
 * @brief Priority queue entry for KNN search
 */
struct KNNQueueEntry {
    double distance;
    const KDTreeNode* node;

    KNNQueueEntry(double d, const KDTreeNode* n) : distance(d), node(n) {}
    bool operator<(const KNNQueueEntry& other) const {
        return distance < other.distance; // Max-heap behavior
    }
};

/**
 * @brief KD-tree accelerator for spatial queries
 */
class KDTreeAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param params KD-tree parameters
     */
    explicit KDTreeAccelerator(const geometry::Mesh& mesh,
                              const KDTreeParams& params = KDTreeParams{});

    /**
     * @brief Find single nearest neighbor
     * @param point Query point
     * @return Nearest neighbor result
     */
    NearestNeighborResult find_nearest_neighbor(const geometry::Point3D& point) const;

    /**
     * @brief Find k-nearest neighbors
     * @param point Query point
     * @param k Number of neighbors to find
     * @return Vector of nearest neighbors sorted by distance
     */
    std::vector<NearestNeighborResult> find_k_nearest_neighbors(
        const geometry::Point3D& point,
        size_t k = 10
    ) const;

    /**
     * @brief Find all neighbors within radius
     * @param point Query point
     * @param radius Search radius
     * @return Vector of neighbors within radius
     */
    std::vector<NearestNeighborResult> find_neighbors_in_radius(
        const geometry::Point3D& point,
        double radius
    ) const;

    /**
     * @brief Range search (axis-aligned bounding box)
     * @param bbox Search bounding box
     * @return Triangle indices within bounding box
     */
    std::vector<size_t> range_search(const geometry::BoundingBox& bbox) const;

    /**
     * @brief Ray intersection (using KD-tree acceleration)
     * @param origin Ray origin
     * @param direction Ray direction
     * @param max_distance Maximum ray distance
     * @return Intersection result
     */
    RayIntersection ray_intersection(
        const geometry::Point3D& origin,
        const geometry::Point3D& direction,
        double max_distance = std::numeric_limits<double>::max()
    ) const;

    /**
     * @frustum
     * @brief Frustum culling for view-dependent queries
     * @param view_matrix View matrix
     * @param projection_matrix Projection matrix
     * @param viewport Viewport dimensions
     * @return Triangle indices visible in frustum
     */
    std::vector<size_t> frustum_cull(
        const std::array<std::array<double, 4>, 4>& view_matrix,
        const std::array<std::array<double, 4>, 4>& projection_matrix,
        const std::array<int, 4>& viewport
    ) const;

    /**
     * @brief Check if point is inside mesh (using KD-tree)
     * @param point Query point
     * @return True if point is inside mesh
     */
    bool is_point_inside(const geometry::Point3D& point) const;

    /**
     * @brief Get KD-tree statistics
     */
    struct Stats {
        size_t total_nodes = 0;
        size_t leaf_nodes = 0;
        size_t internal_nodes = 0;
        size_t max_depth = 0;
        double avg_triangles_per_leaf = 0.0;
        double memory_usage_mb = 0.0;
        double build_time_seconds = 0.0;
        double avg_search_time = 0.0;
        size_t total_searches = 0;
        double balance_factor = 0.0; // 0.0 = perfectly balanced, 1.0 = completely unbalanced
    };

    Stats get_statistics() const;

    /**
     * @brief Validate KD-tree structure
     */
    bool validate() const;

    /**
     * @brief Balance tree (rebuild for better structure)
     */
    void balance_tree();

private:
    const geometry::Mesh* mesh_;
    KDTreeParams params_;
    std::unique_ptr<KDTreeNode> root_;
    mutable Stats stats_;

    // Triangle data for efficient access
    std::vector<geometry::Point3D> triangle_centroids_;

    /**
     * @brief Build KD-tree recursively
     */
    void build_node(KDTreeNode* node,
                    std::vector<size_t>& triangle_indices,
                    size_t depth);

    /**
     * @brief Find best splitting plane using SAH
     */
    std::pair<int, double> find_best_split(
        const std::vector<size_t>& triangle_indices,
        const geometry::BoundingBox& bounds,
        size_t depth
    ) const;

    /**
     * @brief Partition triangles by splitting plane
     */
    void partition_triangles(const std::vector<size_t>& input,
                           std::vector<size_t>& left,
                           std::vector<size_t>& right,
                           int axis, double position) const;

    /**
     * @brief Calculate surface area heuristic cost
     */
    double calculate_sah_cost(const geometry::BoundingBox& bounds,
                             int axis, double position,
                             size_t left_count, size_t right_count) const;

    /**
     * @brief Nearest neighbor search (recursive)
     */
    void nearest_neighbor_search(const KDTreeNode* node,
                                const geometry::Point3D& point,
                                NearestNeighborResult& best,
                                size_t& leaf_visits) const;

    /**
     * @brief K-nearest neighbors search (recursive)
     */
    void knn_search(const KDTreeNode* node,
                   const geometry::Point3D& point,
                   std::priority_queue<KNNQueueEntry>& queue,
                   size_t k) const;

    /**
     * @brief Radius search (recursive)
     */
    void radius_search(const KDTreeNode* node,
                      const geometry::Point3D& point,
                      double radius,
                      std::vector<NearestNeighborResult>& results) const;

    /**
     * @brief Range search (recursive)
     */
    void range_search_recursive(const KDTreeNode* node,
                              const geometry::BoundingBox& bbox,
                              std::vector<size_t>& results) const;

    /**
     * @brief Ray intersection (recursive)
     */
    void ray_intersection_recursive(const KDTreeNode* node,
                                   const geometry::Point3D& origin,
                                   const geometry::Point3D& direction,
                                   double max_distance,
                                   RayIntersection& best) const;

    /**
     * @brief Calculate point to triangle distance
     */
    double point_to_triangle_distance(const geometry::Point3D& point,
                                     const geometry::Triangle& triangle,
                                     geometry::Point3D& closest_point) const;

    /**
     * @brief Update statistics
     */
    void update_stats(const KDTreeNode* node, int depth = 0);

    /**
     * @brief Validate node recursively
     */
    bool validate_node(const KDTreeNode* node) const;

    /**
     * @brief Calculate tree balance factor
     */
    double calculate_balance_factor(const KDTreeNode* node) const;
};

/**
 * @brief Dynamic KD-tree for animated/deforming meshes
 */
class DynamicKDTree {
public:
    /**
     * @brief Constructor
     * @param initial_mesh Initial mesh
     * @param params KD-tree parameters
     */
    explicit DynamicKDTree(const geometry::Mesh& initial_mesh,
                          const KDTreeParams& params = KDTreeParams{});

    /**
     * @brief Update triangle positions
     * @param updated_triangles Map of triangle index to new triangle
     */
    void update_triangles(const std::unordered_map<size_t, geometry::Triangle>& updated_triangles);

    /**
     * @brief Incremental update (optimized for small changes)
     */
    void incremental_update();

    /**
     * @brief Full rebuild if changes are too large
     */
    void full_rebuild();

    /**
     * @brief Get reference to underlying KD-tree
     */
    const KDTreeAccelerator& get_tree() const { return *tree_; }

private:
    std::unique_ptr<KDTreeAccelerator> tree_;
    KDTreeParams params_;
    std::unordered_map<size_t, geometry::Point3D> old_centroids_;
    size_t update_count_ = 0;
    const size_t max_incremental_updates_ = 100; // Rebuild after this many updates

    /**
     * @brief Check if rebuild is needed
     */
    bool needs_rebuild() const;
};

/**
 * @brief Multi-threaded KD-tree operations
 */
class ParallelKDTreeOps {
public:
    /**
     * @brief Build multiple KD-trees in parallel
     */
    static std::vector<std::unique_ptr<KDTreeAccelerator>> parallel_build(
        const std::vector<const geometry::Mesh*>& meshes,
        const KDTreeParams& params = KDTreeParams{}
    );

    /**
     * @brief Parallel nearest neighbor search
     */
    static std::vector<NearestNeighborResult> parallel_nearest_neighbors(
        const KDTreeAccelerator& kdtree,
        const std::vector<geometry::Point3D>& query_points
    );

    /**
     * @brief Parallel KNN search
     */
    static std::vector<std::vector<NearestNeighborResult>> parallel_knn_search(
        const KDTreeAccelerator& kdtree,
        const std::vector<std::pair<geometry::Point3D, size_t>>& queries
    );

    /**
     * @brief Parallel radius search
     */
    static std::vector<std::vector<NearestNeighborResult>> parallel_radius_search(
        const KDTreeAccelerator& kdtree,
        const std::vector<std::pair<geometry::Point3D, double>>& queries
    );
};

/**
 * @brief KD-tree for point clouds (alternative interface)
 */
class PointCloudKDTree {
public:
    /**
     * @brief Constructor from points
     */
    explicit PointCloudKDTree(const std::vector<geometry::Point3D>& points,
                             const KDTreeParams& params = KDTreeParams{});

    /**
     * @brief Find nearest point
     */
    size_t find_nearest_point(const geometry::Point3D& point) const;

    /**
     * @brief Find k-nearest points
     */
    std::vector<size_t> find_k_nearest_points(const geometry::Point3D& point, size_t k) const;

    /**
     * @brief Find points within radius
     */
    std::vector<size_t> find_points_in_radius(const geometry::Point3D& point, double radius) const;

private:
    std::vector<geometry::Point3D> points_;
    std::unique_ptr<KDTreeAccelerator> kdtree_;
};

} // namespace performance
} // namespace turbo_snail