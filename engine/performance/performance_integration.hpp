/**
 * @file performance_integration.hpp
 * @brief Master integration file for TurboSnail performance optimization system
 *
 * This file provides the main interface for integrating all performance optimization
 * components into TurboSnail. It includes setup, configuration, and usage examples.
 */

#pragma once

#include "performance_profiler.hpp"
#include "geometric_memory_pools.hpp"
#include "mesh_cache_system.hpp"
#include "slicing_cache.hpp"
#include "optimized_algorithms.hpp"
#include "real_time_monitor.hpp"
#include "regression_detector.hpp"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

namespace turbo_snail {
namespace performance {

/**
 * @brief Master performance system configuration
 */
struct PerformanceSystemConfig {
    // Profiler configuration
    bool enable_profiling = true;
    size_t profiler_max_memory_mb = 512;

    // Memory pool configuration
    bool enable_memory_pools = true;
    size_t point_pool_initial_size = 16384;
    size_t triangle_pool_initial_size = 8192;
    size_t polygon_pool_initial_size = 1024;

    // Cache configuration
    bool enable_mesh_caching = true;
    size_t mesh_cache_max_mb = 512;
    size_t mesh_cache_max_entries = 10000;
    bool enable_disk_cache = true;
    std::string disk_cache_path = "./performance_cache";

    // Slicing cache configuration
    bool enable_slicing_cache = true;
    size_t slicing_cache_max_entries = 50;
    std::chrono::hours slicing_cache_ttl{168};  // 7 days

    // Monitoring configuration
    bool enable_real_time_monitoring = true;
    std::chrono::seconds system_update_interval{1};
    std::chrono::seconds alert_check_interval{30};
    bool enable_performance_dashboard = true;
    int dashboard_port = 8080;

    // Regression detection configuration
    bool enable_regression_detection = true;
    double regression_threshold_percent = 10.0;
    std::chrono::hours baseline_retention{168};
    bool enable_performance_predictions = true;

    // Algorithm optimization
    bool enable_simd_optimization = true;
    bool enable_gpu_acceleration = true;
    bool enable_parallel_processing = true;
    int max_threads = 0;  // 0 = auto-detect

    // Quality and reliability
    bool enable_memory_leak_detection = true;
    bool enable_performance_validation = true;
    bool generate_performance_reports = true;
};

/**
 * @brief Master performance system manager
 */
class PerformanceSystemManager {
public:
    /**
     * @brief Initialize the complete performance system
     */
    static bool initialize_system(const PerformanceSystemConfig& config = PerformanceSystemConfig{});

    /**
     * @brief Shutdown the performance system
     */
    static void shutdown_system();

    /**
     * @brief Check if system is initialized
     */
    static bool is_initialized() { return initialized_; }

    /**
     * @brief Get system configuration
     */
    static PerformanceSystemConfig get_config() { return config_; }

    /**
     * @brief Update system configuration
     */
    static void update_config(const PerformanceSystemConfig& new_config);

    // Component accessors
    static PerformanceProfiler& get_profiler();
    static GeometricMemoryManager& get_memory_manager();
    static MeshCacheSystem& get_mesh_cache();
    static SlicingCache& get_slicing_cache();
    static RealTimePerformanceMonitor& get_monitor();
    static PerformanceRegressionDetector& get_regression_detector();

    /**
     * @brief Get comprehensive performance report
     */
    static std::string generate_comprehensive_report();

    /**
     * @brief Export all performance data
     */
    static bool export_all_data(const std::string& output_directory);

    /**
     * @brief Import performance data from backup
     */
    static bool import_data(const std::string& input_directory);

private:
    static PerformanceSystemConfig config_;
    static bool initialized_;
    static std::unique_ptr<PerformanceProfiler> profiler_;
    static std::unique_ptr<GeometricMemoryManager> memory_manager_;
    static std::unique_ptr<MeshCacheSystem> mesh_cache_;
    static std::unique_ptr<SlicingCache> slicing_cache_;
    static std::unique_ptr<RealTimePerformanceMonitor> monitor_;
    static std::unique_ptr<PerformanceRegressionDetector> regression_detector_;
    static std::unique_ptr<PerformanceDashboard> dashboard_;
};

/**
 * @brief Performance optimization utilities for common operations
 */
class PerformanceUtils {
public:
    /**
     * @brief Optimized mesh loading with caching
     */
    static std::unique_ptr<geometry::Mesh> load_mesh_optimized(
        const std::string& filename,
        bool force_reload = false);

    /**
     * @brief Optimized mesh slicing with all performance features
     */
    static std::unique_ptr<SlicingResult> slice_mesh_optimized(
        const geometry::Mesh& mesh,
        const SlicingConfig& config,
        bool force_recompute = false);

    /**
     * @brief Optimized triangle-plane intersection
     */
    static std::vector<geometry::Point2D> intersect_mesh_plane_optimized(
        const geometry::Mesh& mesh,
        double plane_z,
        const geometry::Point3D& plane_normal = {0, 0, 1});

    /**
     * @brief Optimized BVH construction
     */
    static std::unique_ptr<OptimizedBVH::OptimizedBVHNode[]> build_bvh_optimized(
        const std::vector<geometry::Triangle>& triangles);

    /**
     * @brief Optimized polygon operations
     */
    static std::vector<std::vector<geometry::Point2D>> union_polygons_optimized(
        const std::vector<std::vector<geometry::Point2D>>& polygons_a,
        const std::vector<std::vector<geometry::Point2D>>& polygons_b);

    /**
     * @brief Performance benchmarking suite
     */
    static void run_comprehensive_benchmarks(
        const std::string& output_file = "performance_benchmarks.json");

    /**
     * @brief Get performance metrics summary
     */
    static std::string get_performance_summary();
};

/**
 * @brief Performance-aware mesh wrapper
 */
class PerformanceAwareMesh {
public:
    explicit PerformanceAwareMesh(const std::string& filename);
    explicit PerformanceAwareMesh(const std::vector<geometry::Triangle>& triangles);
    ~PerformanceAwareMesh();

    /**
     * @brief Get mesh with performance optimizations
     */
    const geometry::Mesh& get_mesh() const { return *mesh_; }

    /**
     * @brief Slice with optimal algorithm selection
     */
    std::unique_ptr<SlicingResult> slice(const SlicingConfig& config);

    /**
     * @brief Get cached intersection result
     */
    std::unique_ptr<std::vector<geometry::Point2D>> get_intersection(double z_height);

    /**
     * @brief Get performance statistics for this mesh
     */
    struct MeshPerformanceStats {
        size_t triangle_count = 0;
        double average_slicing_time_ms = 0.0;
        double cache_hit_rate = 0.0;
        double memory_usage_mb = 0.0;
        size_t access_count = 0;
    };

    MeshPerformanceStats get_performance_stats() const;

private:
    std::unique_ptr<geometry::Mesh> mesh_;
    std::string source_filename_;
    size_t mesh_hash_;
    mutable MeshPerformanceStats stats_;
};

/**
 * @brief Performance optimization examples and documentation
 */
class PerformanceExamples {
public:
    /**
     * @brief Example 1: Basic memory pooling
     */
    static void example_memory_pooling();

    /**
     * @brief Example 2: Mesh result caching
     */
    static void example_mesh_caching();

    /**
     * @brief Example 3: Optimized algorithms
     */
    static void example_optimized_algorithms();

    /**
     * @brief Example 4: Real-time monitoring
     */
    static void example_real_time_monitoring();

    /**
     * @brief Example 5: Performance regression detection
     */
    static void example_regression_detection();

    /**
     * @brief Example 6: Complete integration
     */
    static void example_complete_integration();

    /**
     * @brief Get performance optimization guide
     */
    static std::string get_optimization_guide();
};

/**
 * @brief Quick start guide for developers
 */
namespace quick_start {

/**
 * @brief Initialize performance system with default settings
 */
inline void initialize_default_performance_system() {
    PerformanceSystemConfig config;
    config.enable_profiling = true;
    config.enable_memory_pools = true;
    config.enable_mesh_caching = true;
    config.enable_real_time_monitoring = true;

    if (PerformanceSystemManager::initialize_system(config)) {
        std::cout << "Performance system initialized successfully!" << std::endl;
    } else {
        std::cerr << "Failed to initialize performance system" << std::endl;
    }
}

/**
 * @brief Load and slice a mesh with automatic optimization
 */
inline std::unique_ptr<SlicingResult> slice_with_optimization(
    const std::string& mesh_filename,
    double layer_height = 0.2) {

    // Load mesh with optimization
    auto mesh = PerformanceUtils::load_mesh_optimized(mesh_filename);
    if (!mesh) {
        return nullptr;
    }

    // Configure slicing
    SlicingConfig config;
    config.layer_height = layer_height;
    config.nozzle_diameter = 0.4;
    config.perimeters = 2;
    config.infill_density = 0.2;

    // Slice with full optimization
    return PerformanceUtils::slice_mesh_optimized(*mesh, config);
}

/**
 * @brief Enable performance monitoring for an operation
 */
inline void monitor_operation(const std::string& operation_name, std::function<void()> operation) {
    SCOPED_TIMER(operation_name);
    operation();
}

/**
 * @brief Get current performance status
 */
inline std::string get_performance_status() {
    return PerformanceUtils::get_performance_summary();
}

} // namespace quick_start

/**
 * @brief Performance system features overview
 */
namespace features {

/**
 * @brief Available performance features
 */
enum class Feature {
    MEMORY_POOLING,
    MESH_CACHING,
    SLICING_CACHE,
    SIMD_OPTIMIZATION,
    GPU_ACCELERATION,
    PARALLEL_PROCESSING,
    REAL_TIME_MONITORING,
    REGRESSION_DETECTION,
    PERFORMANCE_PREDICTION,
    AUTOMATIC_OPTIMIZATION
};

/**
 * @brief Check if feature is available and enabled
 */
bool is_feature_available(Feature feature);

/**
 * @brief Get feature description
 */
std::string get_feature_description(Feature feature);

/**
 * @brief Get all available features
 */
std::vector<Feature> get_all_features();

/**
 * @brief Enable/disable specific feature
 */
bool set_feature_enabled(Feature feature, bool enabled);

} // namespace features

/**
 * @brief Performance metrics collection
 */
namespace metrics {

/**
 * @brief Collect comprehensive performance metrics
 */
struct ComprehensiveMetrics {
    // System metrics
    double cpu_usage_percent = 0.0;
    double memory_usage_mb = 0.0;
    double gpu_usage_percent = 0.0;

    // Cache metrics
    double mesh_cache_hit_rate = 0.0;
    double slicing_cache_hit_rate = 0.0;
    size_t total_cache_entries = 0;

    // Algorithm metrics
    double average_slicing_time_ms = 0.0;
    double average_intersection_time_ms = 0.0;
    size_t total_operations = 0;

    // Memory pool metrics
    size_t total_pool_memory_mb = 0;
    size_t active_pool_objects = 0;
    double pool_fragmentation_ratio = 0.0;

    // Monitoring metrics
    size_t active_alerts = 0;
    size_t total_regressions_detected = 0;
    double prediction_accuracy = 0.0;

    std::chrono::system_clock::time_point collection_time;
};

/**
 * @brief Collect current metrics
 */
ComprehensiveMetrics collect_comprehensive_metrics();

/**
 * @brief Export metrics to various formats
 */
bool export_metrics(const ComprehensiveMetrics& metrics, const std::string& filename, const std::string& format = "json");

} // namespace metrics

/**
 * @macro Performance optimization macros for easy integration
 */

/**
 * @brief Scoped performance timer with automatic profiling
 */
#define SCOPE_PERFORMANCE_TIMER(op_name) \
    auto& _profiler = turbo_snail::performance::PerformanceSystemManager::get_profiler(); \
    turbo_snail::performance::ScopedOperationTimer _timer_##op_name(op_name)

/**
 * @brief Cache-aware mesh processing
 */
#define PROCESS_MESH_WITH_CACHE(mesh_var, operation_func, result_var) \
    auto result_var = turbo_snail::performance::CachedMeshProcessor::process_with_cache( \
        mesh_var, operation_func, \
        turbo_snail::performance::CachedMeshProcessor::create_slicing_key(mesh_var, 0.0))

/**
 * @brief Memory-aware allocation
 */
#define ALLOC_GEOMETRY(type, ...) \
    turbo_snail::performance::GeometryFactory::create_##type(__VA_ARGS__)

/**
 * @brief Performance-aware loop optimization
 */
#define PARALLEL_FOR_EACH(container, func) \
    turbo_snail::performance::ParallelMeshProcessor::process_mesh_parallel( \
        container, \
        [&](const auto& item, size_t index) { \
            func(item, index); \
            return true; \
        })

} // namespace performance
} // namespace turbo_snail

// Global convenience functions
inline void init_turbo_snail_performance() {
    turbo_snail::performance::quick_start::initialize_default_performance_system();
}

inline auto slice_with_performance_optimization(const std::string& filename, double layer_height = 0.2) {
    return turbo_snail::performance::quick_start::slice_with_optimization(filename, layer_height);
}