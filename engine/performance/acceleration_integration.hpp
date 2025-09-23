/**
 * @file acceleration_integration.hpp
 * @brief Integration layer for spatial acceleration structures with mesh processing systems
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "spatial_accelerator.hpp"
#include "bvh_accelerator.hpp"
#include "octree_accelerator.hpp"
#include "spatial_hash_grid.hpp"
#include "kdtree_accelerator.hpp"
#include "simd_accelerator.hpp"
#include "parallel_accelerator.hpp"
#include "collision_detection.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief Acceleration strategy selection
 */
enum class AccelerationStrategy {
    NONE,           // No acceleration (baseline)
    BVH,            // Bounding Volume Hierarchy
    OCTREE,         // Dynamic Octree
    SPATIAL_HASH,   // Spatial Hash Grid
    KDTREE,         // KD-Tree
    HYBRID,         // Multiple acceleration structures
    AUTO            // Automatically select best strategy
};

/**
 * @brief Integration configuration
 */
struct IntegrationConfig {
    AccelerationStrategy strategy = AccelerationStrategy::AUTO;
    bool enable_parallel_processing = true;
    bool enable_simd_optimization = true;
    bool enable_collision_detection = true;
    bool enable_spatial_caching = true;
    size_t max_cache_size_mb = 512;
    double cache_timeout_seconds = 300.0;
    size_t num_threads = 0;  // 0 = auto-detect
    bool adaptive_strategy_selection = true;
    bool enable_profiling = true;
};

/**
 * @brief Performance metrics for acceleration structures
 */
struct AccelerationMetrics {
    double construction_time_ms = 0.0;
    double query_time_ms = 0.0;
    size_t memory_usage_mb = 0;
    double hit_rate = 0.0;
    double speedup_factor = 1.0;
    size_t total_queries = 0;
    size_t cache_hits = 0;
    double parallel_efficiency = 0.0;
    double simd_utilization = 0.0;
};

/**
 * @brief Integrated acceleration system for mesh processing
 */
class AccelerationIntegration {
public:
    /**
     * @brief Constructor
     */
    explicit AccelerationIntegration(const IntegrationConfig& config = IntegrationConfig{});

    /**
     * @brief Destructor
     */
    ~AccelerationIntegration();

    /**
     * @brief Initialize acceleration structures for a mesh
     */
    void initialize_for_mesh(const geometry::Mesh& mesh);

    /**
     * @brief Optimize mesh-plane intersections using spatial acceleration
     */
    class OptimizedMeshIntersector {
    public:
        explicit OptimizedMeshIntersector(AccelerationIntegration& integration);

        std::vector<geometry::Point2D> intersect_plane(
            const geometry::Mesh& mesh,
            double z_height,
            double tolerance = 1e-6);

        std::vector<size_t> get_candidate_triangles(
            const geometry::Mesh& mesh,
            double z_height,
            double tolerance);

    private:
        AccelerationIntegration& integration_;
    };

    /**
     * @brief Optimized ray casting system
     */
    class OptimizedRayCaster {
    public:
        explicit OptimizedRayCaster(AccelerationIntegration& integration);

        RayIntersection cast_ray(
            const geometry::Point3D& origin,
            const geometry::Point3D& direction,
            double max_distance = std::numeric_limits<double>::max());

        std::vector<RayIntersection> cast_rays(
            const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays);

    private:
        AccelerationIntegration& integration_;
    };

    /**
     * @brief Optimized nearest neighbor search
     */
    class OptimizedNearestNeighbor {
    public:
        explicit OptimizedNearestNeighbor(AccelerationIntegration& integration);

        std::pair<double, size_t> find_nearest(
            const geometry::Point3D& point,
            double max_distance = std::numeric_limits<double>::max());

        std::vector<std::pair<double, size_t>> find_k_nearest(
            const geometry::Point3D& point,
            size_t k = 10);

    private:
        AccelerationIntegration& integration_;
    };

    /**
     * @brief Optimized collision detection
     */
    class OptimizedCollisionDetector {
    public:
        explicit OptimizedCollisionDetector(AccelerationIntegration& integration);

        void add_mesh(const geometry::Mesh& mesh, size_t mesh_id);
        void update_mesh(const geometry::Mesh& mesh, size_t mesh_id);
        void remove_mesh(size_t mesh_id);

        std::vector<size_t> find_collisions(size_t mesh_id);
        std::vector<CollisionPair> get_all_collision_pairs();

    private:
        AccelerationIntegration& integration_;
        std::unordered_map<size_t, std::shared_ptr<CollisionObject>> collision_objects_;
    };

    /**
     * @brief Get acceleration metrics
     */
    const AccelerationMetrics& get_metrics() const;

    /**
     * @brief Get optimal acceleration strategy for workload
     */
    AccelerationStrategy get_optimal_strategy(
        const geometry::Mesh& mesh,
        const std::string& operation_type) const;

    /**
     * @brief Update configuration
     */
    void update_config(const IntegrationConfig& config);

    /**
     * @brief Clear all acceleration structures
     */
    void clear();

    /**
     * @brief Get memory usage information
     */
    std::unordered_map<std::string, size_t> get_memory_usage() const;

    /**
     * @brief Get performance report
     */
    std::string get_performance_report() const;

private:
    IntegrationConfig config_;
    geometry::Mesh current_mesh_;
    AccelerationStrategy current_strategy_;
    AccelerationMetrics metrics_;

    // Acceleration structures
    std::unique_ptr<BVHAccelerator> bvh_;
    std::unique_ptr<OctreeAccelerator> octree_;
    std::unique_ptr<SpatialHashGrid> spatial_hash_;
    std::unique_ptr<KDTreeAccelerator> kdtree_;
    std::unique_ptr<ParallelSpatialAccelerator> parallel_accel_;
    std::unique_ptr<CollisionDetectionSystem> collision_system_;

    // Cache system
    struct CacheEntry {
        std::vector<size_t> candidate_triangles;
        double timestamp;
        double z_height;
        double tolerance;
    };
    std::unordered_map<std::string, CacheEntry> spatial_cache_;

    // Analysis functions
    void analyze_mesh_characteristics(const geometry::Mesh& mesh);
    void select_optimal_strategy(const geometry::Mesh& mesh);
    void build_acceleration_structures(const geometry::Mesh& mesh);
    void update_metrics(const std::string& operation, double time_ms);

    // Strategy selection helpers
    AccelerationStrategy recommend_strategy_for_mesh_plane_intersection(const geometry::Mesh& mesh) const;
    AccelerationStrategy recommend_strategy_for_ray_casting(const geometry::Mesh& mesh) const;
    AccelerationStrategy recommend_strategy_for_nearest_neighbor(const geometry::Mesh& mesh) const;
    AccelerationStrategy recommend_strategy_for_collision_detection(const geometry::Mesh& mesh) const;

    // Cache management
    std::string generate_cache_key(double z_height, double tolerance) const;
    void cleanup_expired_cache_entries();
    void add_to_cache(double z_height, double tolerance, const std::vector<size_t>& triangles);

    // Performance monitoring
    void start_timing();
    void end_timing(const std::string& operation);
    std::chrono::high_resolution_clock::time_point timing_start_;

    // Friends for inner class access
    friend class OptimizedMeshIntersector;
    friend class OptimizedRayCaster;
    friend class OptimizedNearestNeighbor;
    friend class OptimizedCollisionDetector;
};

/**
 * @brief Factory function for creating optimized intersector
 */
std::unique_ptr<AccelerationIntegration::OptimizedMeshIntersector> create_optimized_intersector(
    AccelerationIntegration& integration);

/**
 * @brief Factory function for creating optimized ray caster
 */
std::unique_ptr<AccelerationIntegration::OptimizedRayCaster> create_optimized_ray_caster(
    AccelerationIntegration& integration);

/**
 * @brief Factory function for creating optimized nearest neighbor search
 */
std::unique_ptr<AccelerationIntegration::OptimizedNearestNeighbor> create_optimized_nearest_neighbor(
    AccelerationIntegration& integration);

/**
 * @brief Factory function for creating optimized collision detector
 */
std::unique_ptr<AccelerationIntegration::OptimizedCollisionDetector> create_optimized_collision_detector(
    AccelerationIntegration& integration);

/**
 * @brief Global acceleration integration manager
 */
class GlobalAccelerationManager {
public:
    /**
     * @brief Get singleton instance
     */
    static GlobalAccelerationManager& instance();

    /**
     * @brief Initialize global acceleration system
     */
    void initialize(const IntegrationConfig& config = IntegrationConfig{});

    /**
     * @brief Get acceleration integration for mesh
     */
    AccelerationIntegration& get_integration(const geometry::Mesh& mesh);

    /**
     * @brief Clear all cached integrations
     */
    void clear_all();

    /**
     * @brief Get global performance summary
     */
    std::string get_global_performance_summary() const;

private:
    GlobalAccelerationManager() = default;
    ~GlobalAccelerationManager() = default;

    // Non-copyable
    GlobalAccelerationManager(const GlobalAccelerationManager&) = delete;
    GlobalAccelerationManager& operator=(const GlobalAccelerationManager&) = delete;

    std::unordered_map<size_t, std::unique_ptr<AccelerationIntegration>> integrations_;
    IntegrationConfig global_config_;
};

} // namespace performance
} // namespace turbo_snail