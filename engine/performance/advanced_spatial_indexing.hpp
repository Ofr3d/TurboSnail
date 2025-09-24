/**
 * @file advanced_spatial_indexing.hpp
 * @brief Advanced Spatial Indexing Optimization for Large Meshes (100K+ triangles)
 *
 * High-performance spatial indexing system specifically optimized for large mesh processing.
 * Features hybrid acceleration structures, multi-level caching, and GPU-accelerated
 * queries for maximum performance with complex 3D models.
 *
 * Key Features:
 * - Hybrid BVH-Grid acceleration structures
 * - Multi-level spatial caching system
 * - GPU-accelerated spatial queries
 * - Adaptive resolution based on mesh complexity
 * - Frustum culling and view-dependent optimization
 * - Progressive refinement for real-time applications
 * - Memory-efficient compressed representations
 * - Thread-safe concurrent queries
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "bvh_accelerator.hpp"
#include "spatial_accelerator.hpp"
#include "large_mesh_memory_pool.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <CL/cl.h>

namespace turbo_snail {
namespace performance {

/**
 * @brief Spatial indexing strategies for different use cases
 */
enum class SpatialIndexingStrategy {
    HYBRID_BVH_GRID,     // Combined BVH and grid for optimal performance
    OCTREE,              // Octree for uniform spatial division
    KD_TREE,             // KD-tree for optimal splitting
    SPATIAL_HASH,        // Spatial hash grid for dynamic scenes
    GPU_ACCELERATED,     // GPU-accelerated queries
    ADAPTIVE            // Automatically choose best strategy
};

/**
 * @brief Query types supported by the spatial indexing system
 */
enum class SpatialQueryType {
    NEAREST_NEIGHBOR,    // Find nearest triangle/point
    RANGE_QUERY,          // Find all objects within radius
    RAY_CAST,            // Ray intersection queries
    FRUSTUM_CULL,        // View frustum culling
    POINT_CONTAINMENT,   // Point-in-mesh tests
    PROXIMITY_QUERY,     // Find nearby objects
    OCCLUSION_QUERY      // Visibility/occlusion tests
};

/**
 * @brief Optimization levels for spatial indexing
 */
enum class OptimizationLevel {
    FAST_BUILD,           // Prioritize build speed over query performance
    BALANCED,            // Balance between build and query performance
    FAST_QUERY,          // Prioritize query performance over build speed
    MAXIMUM_QUALITY      // Maximum quality, slower build and higher memory usage
};

/**
 * @brief Spatial indexing configuration parameters
 */
struct SpatialIndexingConfig {
    SpatialIndexingStrategy strategy = SpatialIndexingStrategy::HYBRID_BVH_GRID;
    OptimizationLevel optimization_level = OptimizationLevel::BALANCED;

    // BVH parameters
    size_t max_triangles_per_leaf = 8;
    size_t max_bvh_depth = 20;
    bool use_sah_optimization = true;
    double sah_intersection_cost = 1.0;
    double sah_traversal_cost = 0.125;

    // Grid parameters
    double base_cell_size = 1.0;  // mm
    bool adaptive_cell_sizing = true;
    size_t max_triangles_per_cell = 32;
    size_t max_grid_depth = 6;

    // GPU acceleration
    bool enable_gpu_acceleration = true;
    size_t gpu_query_batch_size = 1024;
    bool enable_async_gpu_queries = true;

    // Caching and memory
    size_t query_cache_size = 10000;
    bool enable_result_caching = true;
    size_t max_memory_mb = 2048;

    // Parallel processing
    bool enable_multithreading = true;
    size_t max_threads = std::thread::hardware_concurrency();
    bool enable_work_stealing = true;

    // Progressive refinement
    bool enable_progressive_refinement = true;
    double quality_threshold = 0.95;
    size_t max_refinement_iterations = 5;
};

/**
 * @brief Query result with metadata
 */
template<typename T>
struct SpatialQueryResult {
    std::vector<T> results;
    double query_time_ms = 0.0;
    size_t nodes_visited = 0;
    size_t objects_tested = 0;
    bool cache_hit = false;
    double accuracy_score = 1.0;  // For progressive queries
    bool from_gpu = false;
};

/**
 * @brief Multi-level spatial cache entry
 */
struct SpatialCacheEntry {
    std::vector<size_t> triangle_indices;
    geometry::BoundingBox query_bounds;
    SpatialQueryType query_type;
    std::chrono::steady_clock::time_point timestamp;
    size_t access_count;
    double accuracy_score;
    bool is_gpu_resident;
};

/**
 * @brief Performance metrics for spatial indexing
 */
struct SpatialIndexingMetrics {
    // Build statistics
    double build_time_ms = 0.0;
    size_t total_nodes = 0;
    size_t leaf_nodes = 0;
    size_t memory_usage_bytes = 0;
    double tree_quality_score = 0.0;

    // Query statistics
    size_t total_queries = 0;
    double average_query_time_ms = 0.0;
    size_t cache_hits = 0;
    size_t cache_misses = 0;
    double cache_hit_rate = 0.0;
    size_t gpu_accelerated_queries = 0;

    // Performance indicators
    double query_throughput_per_second = 0.0;
    double memory_efficiency = 0.0;
    double accuracy_score = 1.0;
    std::vector<double> query_time_samples;

    // Resource usage
    size_t active_cache_entries = 0;
    double cache_memory_mb = 0.0;
    size_t gpu_memory_usage = 0;
};

/**
 * @brief Advanced Spatial Indexing System for Large Meshes
 */
class AdvancedSpatialIndexing {
public:
    /**
     * @brief Constructor
     * @param config Spatial indexing configuration
     */
    explicit AdvancedSpatialIndexing(const SpatialIndexingConfig& config = SpatialIndexingConfig{});

    /**
     * @brief Destructor
     */
    ~AdvancedSpatialIndexing();

    /**
     * @brief Initialize the spatial indexing system
     * @param mesh Input mesh to index
     * @param memory_pool Memory pool for large allocations
     * @param context OpenCL context for GPU acceleration
     * @return true if initialization successful
     */
    bool initialize(const geometry::Mesh& mesh,
                   LargeMeshMemoryPool* memory_pool = nullptr,
                   cl_context context = nullptr,
                   cl_device_id device = nullptr,
                   cl_command_queue queue = nullptr);

    /**
     * @brief Build or rebuild the spatial index
     * @return true if build successful
     */
    bool build_index();

    /**
     * @brief Find nearest triangle to point with high performance
     * @param point Query point
     * @param max_distance Maximum search distance
     * @return Query result with nearest triangle information
     */
    SpatialQueryResult<size_t> find_nearest_triangle(
        const geometry::Point3D& point,
        double max_distance = std::numeric_limits<double>::max()
    );

    /**
     * @brief Batch nearest neighbor queries for multiple points
     * @param points Query points
     * @param max_distance Maximum search distance
     * @return Vector of query results
     */
    std::vector<SpatialQueryResult<size_t>> batch_nearest_triangles(
        const std::vector<geometry::Point3D>& points,
        double max_distance = std::numeric_limits<double>::max()
    );

    /**
     * @brief Find all triangles within radius of point
     * @param point Query point
     * @param radius Search radius
     * @return Query result with triangle indices
     */
    SpatialQueryResult<size_t> find_triangles_in_radius(
        const geometry::Point3D& point,
        double radius
    );

    /**
     * @brief Efficient ray casting with early termination
     * @param origin Ray origin
     * @param direction Ray direction
     * @param max_distance Maximum ray distance
     * @return Ray intersection result
     */
    SpatialQueryResult<RayIntersection> cast_ray(
        const geometry::Point3D& origin,
        const geometry::Point3D& direction,
        double max_distance = std::numeric_limits<double>::max()
    );

    /**
     * @brief Batch ray casting for maximum throughput
     * @param rays Vector of (origin, direction) pairs
     * @return Vector of intersection results
     */
    std::vector<SpatialQueryResult<RayIntersection>> batch_ray_cast(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    );

    /**
     * @brief Frustum culling for view-dependent optimization
     * @param view_matrix View transformation matrix
     * @param projection_matrix Projection matrix
     * @return Triangle indices visible in frustum
     */
    SpatialQueryResult<size_t> frustum_cull(
        const std::array<double, 16>& view_matrix,
        const std::array<double, 16>& projection_matrix
    );

    /**
     * @brief Point containment test with caching
     * @param point Query point
     * @return True if point is inside mesh
     */
    SpatialQueryResult<bool> is_point_inside(
        const geometry::Point3D& point
    );

    /**
     * @brief Update spatial index for dynamic meshes
     * @param updated_triangles Indices of updated triangles
     * @param new_triangles New triangle data
     * @return true if update successful
     */
    bool update_dynamic_triangles(
        const std::vector<size_t>& updated_triangles,
        const std::vector<geometry::Triangle>& new_triangles
    );

    /**
     * @brief Optimize spatial index based on query patterns
     * @return true if optimization successful
     */
    bool optimize_index();

    /**
     * @brief Enable/disable GPU acceleration
     * @param enable Whether to enable GPU acceleration
     * @return true if successful
     */
    bool enable_gpu_acceleration(bool enable);

    /**
     * @brief Enable/disable progressive refinement
     * @param enable Whether to enable progressive refinement
     * @return true if successful
     */
    bool enable_progressive_refinement(bool enable);

    /**
     * @brief Clear query cache
     */
    void clear_cache();

    /**
     * @brief Get spatial indexing statistics
     * @return Statistics string
     */
    std::string get_statistics() const;

    /**
     * @brief Get performance metrics
     * @return Reference to performance metrics
     */
    const SpatialIndexingMetrics& get_metrics() const { return metrics_; }

    /**
     * @brief Check if spatial index is built
     * @return true if built
     */
    bool is_built() const { return index_built_; }

    /**
     * @brief Validate spatial index structure
     * @return true if valid
     */
    bool validate() const;

private:
    // System state
    bool initialized_;
    bool index_built_;
    const geometry::Mesh* mesh_;
    LargeMeshMemoryPool* memory_pool_;

    // Configuration
    SpatialIndexingConfig config_;

    // OpenCL context for GPU acceleration
    cl_context context_;
    cl_device_id device_;
    cl_command_queue queue_;

    // Core acceleration structures
    std::unique_ptr<BVHAccelerator> bvh_accelerator_;
    std::unique_ptr<SpatialAccelerator> spatial_accelerator_;

    // Hybrid acceleration structures
    std::vector<std::unique_ptr<BVHAccelerator>> regional_bvhs_;
    std::vector<geometry::BoundingBox> region_bounds_;

    // Multi-level caching system
    std::unordered_map<std::string, SpatialCacheEntry> query_cache_;
    mutable std::mutex cache_mutex_;
    std::vector<SpatialCacheEntry> lru_cache_list_;

    // GPU acceleration resources
    bool gpu_acceleration_enabled_;
    cl_mem gpu_triangle_buffer_;
    cl_mem gpu_bvh_buffer_;
    cl_program gpu_query_program_;
    cl_kernel gpu_nearest_neighbor_kernel_;
    cl_kernel gpu_ray_cast_kernel_;

    // Progressive refinement
    bool progressive_refinement_enabled_;
    std::vector<size_t> refinement_queue_;
    mutable std::mutex refinement_mutex_;

    // Performance monitoring
    SpatialIndexingMetrics metrics_;
    std::thread monitoring_thread_;
    std::atomic<bool> shutdown_requested_;
    bool monitoring_enabled_;

    // Thread pool for parallel queries
    std::vector<std::thread> worker_threads_;
    std::mutex work_queue_mutex_;
    std::condition_variable work_condition_;
    struct QueryTask {
        std::function<void()> task;
        std::promise<void> promise;
    };
    std::queue<QueryTask> work_queue_;
    std::atomic<bool> workers_running_;

    // Internal helper functions
    bool detect_optimal_strategy();
    bool build_hybrid_index();
    bool build_bvh_index();
    bool build_grid_index();
    bool build_regional_bvhs();

    // GPU acceleration setup
    bool initialize_gpu_resources();
    bool setup_gpu_kernels();
    bool upload_mesh_to_gpu();
    void cleanup_gpu_resources();

    // Query optimization
    std::string generate_cache_key(const geometry::Point3D& point,
                                 SpatialQueryType query_type,
                                 double radius) const;

    bool check_query_cache(const std::string& cache_key,
                          std::vector<size_t>& results) const;

    void update_query_cache(const std::string& cache_key,
                           const std::vector<size_t>& results,
                           double accuracy_score = 1.0);

    // Progressive refinement
    void enqueue_for_refinement(size_t triangle_index);
    void process_refinement_queue();
    double calculate_refinement_priority(size_t triangle_index) const;

    // Performance optimization
    void analyze_query_patterns();
    void optimize_cache_eviction_policy();
    void balance_workload();

    // Thread management
    bool initialize_worker_threads();
    void worker_thread_function();
    void enqueue_query_task(std::function<void()> task);

    // Monitoring and diagnostics
    void start_monitoring();
    void stop_monitoring();
    void monitoring_thread_function();
    void update_metrics(const SpatialQueryResultBase& result);

    // Utility functions
    geometry::BoundingBox calculate_region_bounds(
        const std::vector<size_t>& triangle_indices) const;

    double estimate_query_complexity(const geometry::Point3D& point,
                                   const geometry::BoundingBox& bounds) const;

    bool should_use_gpu_query(const std::vector<geometry::Point3D>& points) const;

    void log_query_performance(const std::string& query_type,
                              double query_time_ms,
                              bool cache_hit,
                              bool gpu_accelerated) const;
};

/**
 * @brief Smart pointer for spatial indexing results with automatic caching
 */
template<typename T>
class SpatialQueryHandle {
public:
    SpatialQueryHandle(AdvancedSpatialIndexing& indexer,
                      const std::function<SpatialQueryResult<T>()>& query_func)
        : indexer_(indexer), query_func_(query_func), cached_(false) {}

    SpatialQueryResult<T> execute() {
        if (!cached_) {
            result_ = query_func_();
            cached_ = true;
        }
        return result_;
    }

    void invalidate() { cached_ = false; }

private:
    AdvancedSpatialIndexing& indexer_;
    std::function<SpatialQueryResult<T>()> query_func_;
    SpatialQueryResult<T> result_;
    bool cached_;
};

/**
 * @brief Spatial indexing manager for coordinated access
 */
class SpatialIndexingManager {
public:
    /**
     * @brief Get singleton instance
     * @return Reference to spatial indexing manager
     */
    static SpatialIndexingManager& get_instance();

    /**
     * @brief Initialize spatial indexing system
     * @param mesh Input mesh
     * @param config Spatial indexing configuration
     * @return true if initialization successful
     */
    bool initialize(const geometry::Mesh& mesh,
                   const SpatialIndexingConfig& config = SpatialIndexingConfig{});

    /**
     * @brief Initialize with memory pool and GPU support
     * @param mesh Input mesh
     * @param memory_pool Memory pool for large allocations
     * @param context OpenCL context
     * @return true if initialization successful
     */
    bool initialize_with_acceleration(const geometry::Mesh& mesh,
                                    LargeMeshMemoryPool& memory_pool,
                                    cl_context context = nullptr,
                                    cl_device_id device = nullptr,
                                    cl_command_queue queue = nullptr,
                                    const SpatialIndexingConfig& config = SpatialIndexingConfig{});

    /**
     * @brief Get spatial indexing instance
     * @return Reference to spatial indexing system
     */
    AdvancedSpatialIndexing& get_indexer() { return *indexer_; }

    /**
     * @brief Get combined statistics
     * @return Statistics string
     */
    std::string get_statistics() const;

    /**
     * @brief Optimize all spatial indices
     * @return true if optimization successful
     */
    bool optimize_all_indices();

    /**
     * @brief Check if manager is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

private:
    SpatialIndexingManager();
    ~SpatialIndexingManager();

    std::unique_ptr<AdvancedSpatialIndexing> indexer_;
    bool initialized_;
    mutable std::mutex init_mutex_;

    // Delete copy constructor and assignment operator
    SpatialIndexingManager(const SpatialIndexingManager&) = delete;
    SpatialIndexingManager& operator=(const SpatialIndexingManager&) = delete;
};

/**
 * @brief Base class for spatial query results
 */
struct SpatialQueryResultBase {
    double query_time_ms = 0.0;
    size_t nodes_visited = 0;
    size_t objects_tested = 0;
    bool cache_hit = false;
    double accuracy_score = 1.0;
    bool from_gpu = false;
};

} // namespace performance
} // namespace turbo_snail