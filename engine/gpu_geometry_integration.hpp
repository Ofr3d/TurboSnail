/**
 * @file gpu_geometry_integration.hpp
 * @brief GPU-accelerated geometry queries integration for TurboSnail
 *
 * Integration layer between GPU acceleration framework and geometry queries system.
 * Provides GPU acceleration for spatial intersection and proximity detection algorithms.
 */

#pragma once

#include "../geometry/geometry_queries.hpp"
#include "gpu_mesh_processing_kernels.cl"
#include "gpu_slice_engine_integration.hpp"
#include "../utils/logging.hpp"
#include <memory>
#include <vector>
#include <chrono>

namespace turbo_snail {
namespace geometry {

/**
 * @brief GPU geometry query configuration
 */
struct GPUGeometryConfig {
    // Acceleration settings
    bool enable_gpu_queries = true;
    bool enable_bvh_acceleration = true;
    bool enable_spatial_indexing = true;

    // Performance settings
    int max_bvh_depth = 20;
    int min_triangles_per_node = 8;
    int max_queries_per_batch = 10000;
    float memory_threshold = 0.8f;

    // Quality settings
    double intersection_tolerance = 1e-6;
    double proximity_threshold = 1e-3;
    bool enable_result_validation = true;
    bool enable_fallback_to_cpu = true;

    GPUGeometryConfig() = default;
};

/**
 * @brief GPU geometry query statistics
 */
struct GPUGeometryStats {
    // Query performance
    double total_query_time = 0.0;
    double gpu_query_time = 0.0;
    double cpu_query_time = 0.0;
    size_t total_queries = 0;
    size_t gpu_queries = 0;
    size_t cpu_queries = 0;

    // Acceleration structure performance
    double bvh_construction_time = 0.0;
    size_t bvh_nodes_created = 0;
    double memory_transfer_time = 0.0;
    size_t gpu_memory_used_mb = 0;

    // Query results
    size_t ray_intersections_found = 0;
    size_t proximity_detections = 0;
    size_t volume_calculations = 0;

    // Performance metrics
    double average_query_time = 0.0;
    double gpu_speedup_factor = 1.0;
    double cache_hit_rate = 0.0;

    GPUGeometryStats() = default;
};

/**
 * @brief GPU-accelerated geometry queries system
 */
class GPUGeometryQueries {
public:
    explicit GPUGeometryQueries(const GPUGeometryConfig& config = GPUGeometryConfig());
    ~GPUGeometryQueries();

    // Initialization
    bool initialize();
    bool is_gpu_available() const;

    // Core GPU-accelerated queries
    RayMeshIntersection ray_mesh_intersection_gpu(
        const Ray& ray,
        const Mesh& mesh,
        double max_distance = std::numeric_limits<double>::max()
    );

    std::vector<DistanceResult> batch_point_mesh_distance_gpu(
        const std::vector<Point3D>& points,
        const Mesh& mesh
    );

    std::vector<ProximityResult> batch_proximity_detection_gpu(
        const std::vector<Point3D>& query_points,
        const Mesh& mesh,
        double max_distance
    );

    double calculate_mesh_volume_gpu(const Mesh& mesh);
    double calculate_mesh_surface_area_gpu(const Mesh& mesh);
    Point3D calculate_mesh_center_of_mass_gpu(const Mesh& mesh);

    // Advanced GPU-accelerated queries
    std::vector<bool> batch_point_inside_mesh_gpu(
        const std::vector<Point3D>& points,
        const Mesh& mesh
    );

    std::vector<RayTriangleIntersection> batch_ray_triangle_intersection_gpu(
        const std::vector<Ray>& rays,
        const std::vector<Triangle>& triangles
    );

    std::vector<Sphere> generate_spheres_for_support_gpu(
        const Mesh& mesh,
        float sphere_radius,
        float min_separation
    );

    // BVH construction and management
    bool build_bvh_gpu(const Mesh& mesh);
    bool update_bvh_gpu(const Mesh& mesh);
    void clear_bvh_cache();

    // Configuration and statistics
    void set_config(const GPUGeometryConfig& config);
    const GPUGeometryConfig& get_config() const;
    const GPUGeometryStats& get_stats() const;
    void reset_stats();

    // Performance optimization
    void optimize_for_mesh(const Mesh& mesh);
    void enable_caching(bool enable);
    void preload_mesh_data(const Mesh& mesh);

    // Memory management
    size_t estimate_memory_requirements(const Mesh& mesh) const;
    void optimize_memory_usage();
    size_t get_current_memory_usage() const;

private:
    // Core GPU processing methods
    bool upload_mesh_to_gpu(const Mesh& mesh);
    bool upload_rays_to_gpu(const std::vector<Ray>& rays);
    bool upload_queries_to_gpu(const std::vector<Point3D>& points);

    template<typename T>
    std::vector<T> download_results_from_gpu(size_t result_count);

    // BVH construction
    bool construct_bvh_nodes_gpu(const Mesh& mesh);
    bool optimize_bvh_structure_gpu();
    void calculate_bvh_statistics();

    // Ray casting acceleration
    std::vector<float> execute_ray_casting_gpu(
        const std::vector<Ray>& rays,
        size_t max_results_per_ray
    );

    // Distance calculations
    std::vector<float> execute_distance_calculations_gpu(
        const std::vector<Point3D>& points,
        const Mesh& mesh
    );

    // Proximity detection
    std::vector<int> execute_proximity_detection_gpu(
        const std::vector<Point3D>& query_points,
        const Mesh& mesh,
        double max_distance
    );

    // Volume and surface area calculations
    std::vector<float> execute_mesh_property_calculations_gpu(const Mesh& mesh);

    // Spatial indexing
    bool build_spatial_index_gpu(const Mesh& mesh);
    std::vector<int> query_spatial_index_gpu(
        const Point3D& query_point,
        double search_radius
    );

    // Memory management
    bool allocate_gpu_memory(size_t required_size);
    void deallocate_gpu_memory();
    void* map_gpu_buffer(size_t buffer_id);
    void unmap_gpu_buffer(size_t buffer_id);

    // Validation and error handling
    bool validate_gpu_results(
        const std::vector<float>& gpu_results,
        const std::vector<float>& cpu_reference
    ) const;

    std::vector<float> fallback_to_cpu(
        const std::string& query_type,
        const Mesh& mesh,
        const std::vector<Point3D>& points
    );

    // Performance monitoring
    void start_query_timing();
    void end_query_timing(const std::string& query_type);
    void update_query_stats(const std::string& query_type, double duration, bool used_gpu);

    // GPU resource management
    bool initialize_gpu_resources();
    void cleanup_gpu_resources();
    bool check_gpu_capabilities() const;

    // Caching system
    struct MeshCache {
        Mesh cached_mesh;
        std::chrono::steady_clock::time_point cache_time;
        size_t memory_usage = 0;
        bool is_valid = false;
        bool bvh_built = false;
    };

    mutable std::mutex cache_mutex_;
    std::unordered_map<size_t, MeshCache> mesh_cache_;
    size_t current_cache_size_ = 0;
    size_t max_cache_size_ = 1024 * 1024 * 1024; // 1GB default

    // Configuration and state
    GPUGeometryConfig config_;
    GPUGeometryStats stats_;
    bool gpu_initialized_ = false;
    bool caching_enabled_ = true;

    // GPU resource handles (simplified - would be proper GPU objects in full implementation)
    std::vector<void*> gpu_buffers_;
    std::vector<size_t> buffer_sizes_;
    size_t total_gpu_memory_ = 0;
    size_t available_gpu_memory_ = 0;

    // Query optimization
    struct QueryOptimization {
        bool use_bvh = true;
        bool use_spatial_index = true;
        bool batch_processing = true;
        int optimal_batch_size = 1000;
        float gpu_cpu_threshold = 0.7f;
    };

    QueryOptimization query_optimization_;

    // Worker threads for async processing
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> stop_workers_{false};
    std::mutex gpu_mutex_;
    std::mutex stats_mutex_;

    void setup_worker_threads();
    void process_query_queue();
    void stop_worker_threads();

    // Utility functions
    size_t calculate_mesh_hash(const Mesh& mesh) const;
    bool is_mesh_cached(const Mesh& mesh) const;
    void update_mesh_cache(const Mesh& mesh);
    bool should_use_gpu_for_query(size_t query_size) const;
    double estimate_gpu_query_time(size_t query_size) const;
    double estimate_cpu_query_time(size_t query_size) const;

    // BVH structure management
    struct BVHData {
        std::vector<BVHNode> nodes;
        std::vector<int> triangle_indices;
        Mesh source_mesh;
        std::chrono::steady_clock::time_point construction_time;
        bool is_valid = false;
    };

    std::unordered_map<size_t, BVHData> bvh_cache_;
    mutable std::mutex bvh_mutex_;

    // Integration with CPU geometry queries
    std::unique_ptr<GeometryQueries> cpu_fallback_queries_;

    // Error handling and recovery
    void handle_gpu_error(const std::string& operation, const std::exception& e);
    bool attempt_gpu_recovery();
    void log_query_performance(const std::string& query_type, double duration, bool success);
};

/**
 * @brief GPU-accelerated spatial query batch processor
 */
class GPUSpatialQueryBatch {
public:
    explicit GPUSpatialQueryBatch(GPUGeometryQueries& gpu_queries, size_t batch_size = 1000);

    // Batch ray casting
    std::vector<RayMeshIntersection> batch_ray_cast(
        const std::vector<Ray>& rays,
        const Mesh& mesh
    );

    // Batch distance calculations
    std::vector<DistanceResult> batch_distance_queries(
        const std::vector<Point3D>& points,
        const Mesh& mesh
    );

    // Batch proximity detection
    std::vector<ProximityResult> batch_proximity_queries(
        const std::vector<Point3D>& points,
        const Mesh& mesh,
        double max_distance
    );

    // Batch point-in-mesh tests
    std::vector<bool> batch_point_in_mesh(
        const std::vector<Point3D>& points,
        const Mesh& mesh
    );

    // Configuration
    void set_batch_size(size_t batch_size);
    size_t get_batch_size() const;
    void enable_auto_batching(bool enable);

private:
    GPUGeometryQueries& gpu_queries_;
    size_t batch_size_;
    bool auto_batching_enabled_;

    std::vector<Ray> ray_batch_;
    std::vector<Point3D> point_batch_;
    std::vector<double> max_distance_batch_;

    void process_ray_batch(const Mesh& mesh, std::vector<RayMeshIntersection>& results);
    void process_distance_batch(const Mesh& mesh, std::vector<DistanceResult>& results);
    void process_proximity_batch(const Mesh& mesh, double max_distance, std::vector<ProximityResult>& results);
};

/**
 * @brief GPU mesh analysis utilities
 */
namespace gpu_mesh_analysis {

// Mesh quality assessment
struct MeshQualityMetrics {
    double aspect_ratio_average = 0.0;
    double aspect_ratio_std_dev = 0.0;
    double triangle_area_variance = 0.0;
    double normal_deviation = 0.0;
    int degenerate_triangles = 0;
    int intersecting_triangles = 0;
    double watertightness_score = 1.0;
    double overall_quality_score = 1.0;
};

MeshQualityMetrics analyze_mesh_quality_gpu(const Mesh& mesh, GPUGeometryQueries& gpu_queries);
std::vector<std::string> get_mesh_quality_report(const MeshQualityMetrics& metrics);
std::vector<size_t> find_problematic_triangles_gpu(const Mesh& mesh, GPUGeometryQueries& gpu_queries);

// Mesh optimization recommendations
struct OptimizationRecommendation {
    std::string operation;
    double estimated_improvement;
    int complexity_level;  // 1=simple, 2=moderate, 3=complex
    bool recommended_for_gpu;
};

std::vector<OptimizationRecommendation> get_optimization_recommendations_gpu(
    const Mesh& mesh,
    GPUGeometryQueries& gpu_queries
);

} // namespace gpu_mesh_analysis

/**
 * @brief Factory functions for common GPU geometry configurations
 */
GPUGeometryConfig create_performance_geometry_config();
GPUGeometryConfig create_quality_geometry_config();
GPUGeometryConfig create_memory_optimized_geometry_config();

/**
 * @brief GPU geometry utility functions
 */
bool is_gpu_geometry_acceleration_supported();
size_t get_optimal_query_batch_size(const Mesh& mesh);
double estimate_gpu_geometry_speedup(size_t query_count, size_t mesh_complexity);
std::string get_gpu_geometry_capabilities();

} // namespace geometry
} // namespace turbo_snail