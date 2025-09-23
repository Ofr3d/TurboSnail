/**
 * @file spatial_hash_grid.hpp
 * @brief Spatial hash grid for fast neighbor finding and proximity queries
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>

namespace turbo_snail {
namespace performance {

/**
 * @brief Hash grid cell structure
 */
struct HashCell {
    std::vector<size_t> triangle_indices;
    geometry::BoundingBox bounds;
    uint32_t cell_hash = 0;
    bool is_active = false;

    bool is_empty() const { return triangle_indices.empty(); }
    void clear() { triangle_indices.clear(); is_active = false; }
};

/**
 * @brief Spatial hash grid parameters
 */
struct SpatialHashParams {
    double cell_size = 2.0;            // Size of grid cells in mm
    bool adaptive_sizing = true;        // Adapt cell size to mesh density
    size_t min_cell_size = 0.5;        // Minimum cell size in mm
    size_t max_cell_size = 10.0;       // Maximum cell size in mm
    size_t expected_density = 8;       // Expected triangles per cell
    size_t hash_table_size = 1024;     // Initial hash table size
    bool enable_caching = true;        // Enable query caching
    double cache_expiration = 5.0;     // Cache expiration time in seconds
    bool enable_compaction = true;     // Enable periodic table compaction
};

/**
 * @brief Query cache entry for spatial hash
 */
struct QueryCacheEntry {
    std::vector<size_t> results;
    double timestamp = 0.0;
    geometry::Point3D query_point;
    double query_radius = 0.0;
};

/**
 * @brief Spatial hash grid for fast geometric queries
 */
class SpatialHashGrid {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param params Hash grid parameters
     */
    explicit SpatialHashGrid(const geometry::Mesh& mesh,
                           const SpatialHashParams& params = SpatialHashParams{});

    /**
     * @brief Destructor
     */
    ~SpatialHashGrid();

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
     * @brief Cast ray and find intersections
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
     * @param use_cache Whether to use query cache
     * @return Triangle indices within radius
     */
    std::vector<size_t> find_triangles_in_radius(
        const geometry::Point3D& point,
        double radius,
        bool use_cache = true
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
     * @brief Check if point is inside mesh
     * @param point Query point
     * @return True if point is inside mesh
     */
    bool is_point_inside(const geometry::Point3D& point) const;

    /**
     * @brief Find k-nearest neighbors
     * @param point Query point
     * @param k Number of neighbors to find
     * @return Vector of (distance, triangle_index) pairs
     */
    std::vector<std::pair<double, size_t>> find_k_nearest_neighbors(
        const geometry::Point3D& point,
        size_t k = 10
    ) const;

    /**
     * @brief Update hash grid (for dynamic meshes)
     * @param updated_triangles List of updated triangle indices
     */
    void update_triangles(const std::vector<size_t>& updated_triangles);

    /**
     * @brief Optimize hash table (rehashing, compaction)
     */
    void optimize_hash_table();

    /**
     * @brief Clear query cache
     */
    void clear_cache();

    /**
     * @brief Get hash grid statistics
     */
    struct Stats {
        size_t total_cells = 0;
        size_t active_cells = 0;
        size_t total_triangles = 0;
        double avg_triangles_per_cell = 0.0;
        double memory_usage_mb = 0.0;
        double build_time_seconds = 0.0;
        size_t hash_table_size = 0;
        double load_factor = 0.0;
        size_t cache_hits = 0;
        size_t cache_misses = 0;
        size_t collision_count = 0;
        double avg_lookup_time = 0.0;
    };

    Stats get_statistics() const;

    /**
     * @brief Validate hash grid structure
     */
    bool validate() const;

private:
    const geometry::Mesh* mesh_;
    SpatialHashParams params_;
    geometry::BoundingBox mesh_bounds_;

    // Hash table storage
    std::vector<HashCell> hash_table_;
    std::vector<uint32_t> occupancy_bitmap_;

    // Query cache
    mutable std::unordered_map<size_t, QueryCacheEntry> query_cache_;
    mutable std::vector<size_t> lru_keys_;
    mutable size_t cache_size_ = 0;

    // Performance tracking
    mutable Stats stats_;

    /**
     * @brief Calculate adaptive cell size based on mesh density
     */
    double calculate_adaptive_cell_size() const;

    /**
     * @brief Hash function for 3D points
     */
    uint32_t hash_point(const geometry::Point3D& point) const;

    /**
     * @brief Hash function for grid coordinates
     */
    uint32_t hash_cell(int x, int y, int z) const;

    /**
     * @brief Get grid coordinates for point
     */
    std::tuple<int, int, int> get_grid_coordinates(const geometry::Point3D& point) const;

    /**
     * @brief Get or create hash cell for point
     */
    HashCell* get_or_create_cell(const geometry::Point3D& point);

    /**
     * @brief Insert triangle into hash grid
     */
    void insert_triangle(size_t triangle_index, const geometry::Triangle& triangle);

    /**
     * @brief Build hash grid from mesh
     */
    void build_hash_grid();

    /**
     * @brief Get neighboring cells for radius query
     */
    std::vector<HashCell*> get_neighboring_cells(const geometry::Point3D& point, double radius) const;

    /**
     * @brief Update cache statistics
     */
    void update_cache_stats(bool cache_hit) const;

    /**
     * @brief Compact hash table (remove empty cells)
     */
    void compact_hash_table();

    /**
     * @brief Rehash hash table to new size
     */
    void rehash_table(size_t new_size);

    /**
     * @brief Calculate optimal hash table size
     */
    size_t calculate_optimal_table_size() const;
};

/**
 * @brief Multi-resolution spatial hash grid
 */
class MultiResolutionSpatialHash {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param resolutions Vector of cell sizes for different resolutions
     */
    explicit MultiResolutionSpatialHash(
        const geometry::Mesh& mesh,
        const std::vector<double>& resolutions = {0.5, 2.0, 8.0}
    );

    /**
     * @brief Find triangles using multi-resolution search
     * @param point Query point
     * @param radius Search radius
     * @return Triangle indices within radius
     */
    std::vector<size_t> find_triangles_multi_resolution(
        const geometry::Point3D& point,
        double radius
    ) const;

    /**
     * @brief Select optimal resolution based on query
     */
    size_t select_optimal_resolution(const geometry::Point3D& point, double radius) const;

private:
    std::vector<std::unique_ptr<SpatialHashGrid>> resolutions_;
    std::vector<double> cell_sizes_;
};

/**
 * @brief Parallel spatial hash operations
 */
class ParallelSpatialHashOps {
public:
    /**
     * @brief Process multiple radius queries in parallel
     */
    static std::vector<std::vector<size_t>> parallel_radius_queries(
        const SpatialHashGrid& hash_grid,
        const std::vector<std::pair<geometry::Point3D, double>>& queries
    );

    /**
     * @brief Build multiple hash grids in parallel
     */
    static std::vector<std::unique_ptr<SpatialHashGrid>> parallel_build(
        const std::vector<const geometry::Mesh*>& meshes,
        const SpatialHashParams& params = SpatialHashParams{}
    );

    /**
     * @brief Parallel k-nearest neighbors search
     */
    static std::vector<std::vector<std::pair<double, size_t>>> parallel_knn_search(
        const SpatialHashGrid& hash_grid,
        const std::vector<std::pair<geometry::Point3D, size_t>>& queries
    );
};

} // namespace performance
} // namespace turbo_snail