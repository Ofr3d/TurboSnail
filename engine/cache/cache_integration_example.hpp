/**
 * @file cache_integration_example.hpp
 * @brief Integration examples for TurboSnail caching system
 */

#pragma once

#include "cache_manager.hpp"
#include "cache_key_manager.hpp"
#include "../slicing/mesh_plane_intersection.hpp"
#include "../input/multi_format_loader.hpp"
#include "../../utils/logging.hpp"
#include <memory>
#include <chrono>
#include <vector>
#include <string>

namespace turbo_snail {
namespace cache_integration {

/**
 * @brief Cached mesh loader with intelligent caching
 */
class CachedMeshLoader {
public:
    CachedMeshLoader(const cache::CacheConfig& cache_config = cache::CacheConfig{});

    // Load mesh with caching
    std::pair<io::LoadedModel, bool> load_mesh_cached(const std::string& filename,
                                                      const io::LoadingParameters& params = io::LoadingParameters{});

    // Preload frequently used meshes
    void preload_meshes(const std::vector<std::string>& mesh_files);
    void clear_mesh_cache();

    // Statistics
    size_t get_cache_hit_count() const;
    size_t get_cache_miss_count() const;
    double get_cache_hit_rate() const;

private:
    std::unique_ptr<cache::FileCacheManager> cache_manager_;
    std::unique_ptr<cache::CacheKeyManager> key_manager_;
    std::atomic<size_t> hit_count_{0};
    std::atomic<size_t> miss_count_{0};

    cache::CacheKey generate_mesh_key(const std::string& filename, const io::LoadingParameters& params) const;
    std::vector<char> serialize_model(const io::LoadedModel& model) const;
    io::LoadedModel deserialize_model(const std::vector<char>& data) const;
};

/**
 * @brief Cached mesh plane intersector with multi-level caching
 */
class CachedMeshIntersector {
public:
    CachedMeshIntersector(const cache::CacheConfig& cache_config = cache::CacheConfig{});

    // Intersect mesh with caching
    geometry::SliceIntersectionResult intersect_mesh_cached(
        const geometry::Mesh& mesh,
        double z_height,
        const geometry::IntersectionParameters& params = geometry::IntersectionParameters{});

    // Batch intersect with caching
    std::vector<geometry::SliceIntersectionResult> intersect_mesh_bulk_cached(
        const geometry::Mesh& mesh,
        const std::vector<double>& z_heights,
        const geometry::IntersectionParameters& params = geometry::IntersectionParameters{});

    // Prefetch frequently used slice heights
    void prefetch_slice_heights(const geometry::Mesh& mesh,
                               const std::vector<double>& heights);
    void clear_intersection_cache();

    // Cache management
    void enable_predictive_caching(bool enable);
    void set_cache_warming(bool enable);
    size_t get_cached_intersection_count() const;

    // Statistics
    std::unordered_map<std::string, size_t> get_cache_statistics() const;
    double get_average_access_time_ms() const;

private:
    std::unique_ptr<cache::SliceCacheManager> cache_manager_;
    std::unique_ptr<cache::CacheKeyManager> key_manager_;
    std::unique_ptr<geometry::MeshPlaneIntersector> intersector_;

    // Performance tracking
    mutable std::mutex stats_mutex_;
    std::unordered_map<std::string, size_t> operation_stats_;
    std::vector<double> access_times_ms_;

    cache::CacheKey generate_intersection_key(
        const std::string& mesh_id,
        double z_height,
        const geometry::IntersectionParameters& params) const;

    std::vector<char> serialize_intersection_result(const geometry::SliceIntersectionResult& result) const;
    geometry::SliceIntersectionResult deserialize_intersection_result(const std::vector<char>& data) const;

    void record_access_time(double time_ms);
    void train_access_patterns();
};

/**
 * @brief Cached geometric operations with intelligent caching
 */
class CachedGeometricOperations {
public:
    CachedGeometricOperations(const cache::CacheConfig& cache_config = cache::CacheConfig{});

    // Bounding box calculation with caching
    geometry::BoundingBox get_bounding_box_cached(const geometry::Mesh& mesh);

    // Volume calculation with caching
    double calculate_volume_cached(const geometry::Mesh& mesh);

    // Surface area calculation with caching
    double calculate_surface_area_cached(const geometry::Mesh& mesh);

    // Mesh validation with caching
    bool validate_mesh_cached(const geometry::Mesh& mesh);

    // Mesh optimization with caching
    geometry::Mesh optimize_mesh_cached(const geometry::Mesh& mesh,
                                        const std::string& optimization_strategy = "default");

    // Clear cache for specific mesh
    void clear_mesh_cache(const std::string& mesh_id);
    void clear_all_caches();

    // Cache warming
    void warm_up_cache_for_mesh(const geometry::Mesh& mesh);
    void prefetch_frequent_operations();

    // Statistics
    size_t get_total_operations_cached() const;
    double get_cache_savings_percentage() const;

private:
    std::unique_ptr<cache::GeometricCacheManager> cache_manager_;
    std::unique_ptr<cache::CacheKeyManager> key_manager_;

    std::atomic<size_t> total_cached_operations_{0};
    std::atomic<size_t> total_uncached_operations_{0};

    std::string generate_mesh_id(const geometry::Mesh& mesh) const;
    cache::CacheKey generate_operation_key(const std::string& mesh_id,
                                          const std::string& operation_name,
                                          const std::unordered_map<std::string, double>& parameters) const;
};

/**
 * @brief Cached infill pattern generator with adaptive caching
 */
class CachedInfillGenerator {
public:
    CachedInfillGenerator(const cache::CacheConfig& cache_config = cache::CacheConfig{});

    // Generate infill pattern with caching
    std::vector<geometry::Polygon> generate_infill_cached(
        const geometry::Polygon& boundary,
        const std::string& pattern_type,
        double density,
        double line_width,
        const std::unordered_map<std::string, double>& additional_params = {});

    // Batch generate infill patterns
    std::vector<std::vector<geometry::Polygon>> generate_infill_bulk_cached(
        const std::vector<geometry::Polygon>& boundaries,
        const std::string& pattern_type,
        double density,
        double line_width);

    // Adaptive caching based on complexity
    void enable_adaptive_caching(bool enable);
    void set_complexity_threshold(double threshold);

    // Pattern library management
    void add_pattern_to_library(const std::string& pattern_name,
                                const std::vector<geometry::Polygon>& pattern);
    bool remove_pattern_from_library(const std::string& pattern_name);
    std::vector<std::string> get_available_patterns() const;

    // Statistics
    size_t get_patterns_generated() const;
    size_t get_patterns_cached() const;
    double get_complexity_score(const geometry::Polygon& boundary) const;

private:
    struct PatternMetadata {
        std::vector<geometry::Polygon> pattern;
        double generation_time_ms;
        double complexity_score;
        std::chrono::system_clock::time_point created_at;
        uint32_t usage_count;
    };

    std::unique_ptr<cache::GeometricCacheManager> cache_manager_;
    std::unique_ptr<cache::CacheKeyManager> key_manager_;
    std::unordered_map<std::string, PatternMetadata> pattern_library_;

    bool adaptive_caching_enabled_;
    double complexity_threshold_;

    std::atomic<size_t> patterns_generated_{0};
    std::atomic<size_t> patterns_cached_{0};

    cache::CacheKey generate_infill_key(const geometry::Polygon& boundary,
                                      const std::string& pattern_type,
                                      double density,
                                      double line_width,
                                      const std::unordered_map<std::string, double>& additional_params) const;

    double calculate_pattern_complexity(const std::vector<geometry::Polygon>& pattern) const;
    bool should_cache_pattern(double complexity_score) const;
};

/**
 * @brief Performance benchmarking for the caching system
 */
class CacheBenchmark {
public:
    struct BenchmarkResult {
        std::string test_name;
        double cached_time_ms;
        double uncached_time_ms;
        double speedup_factor;
        size_t memory_usage_mb;
        double hit_rate;
        std::vector<std::string> observations;
    };

    CacheBenchmark(const cache::CacheConfig& cache_config = cache::CacheConfig{});

    // Run comprehensive benchmarks
    std::vector<BenchmarkResult> run_benchmarks(const std::string& test_mesh_path = "");

    // Specific benchmark tests
    BenchmarkResult benchmark_mesh_loading(const std::string& test_mesh_path);
    BenchmarkResult benchmark_mesh_intersection(const std::string& test_mesh_path);
    BenchmarkResult benchmark_geometric_operations(const std::string& test_mesh_path);
    BenchmarkResult benchmark_infill_generation();

    // Memory and performance analysis
    void analyze_memory_usage();
    void analyze_cache_efficiency();
    void generate_performance_report(const std::filesystem::path& report_path);

    // Stress testing
    void stress_test_cache(size_t operations_count = 10000);
    void test_concurrent_access(size_t thread_count = 8);

private:
    cache::CacheConfig cache_config_;
    std::vector<BenchmarkResult> results_;

    geometry::Mesh generate_test_mesh(size_t complexity_level = 1000);
    void log_benchmark_result(const BenchmarkResult& result);
    double measure_execution_time(std::function<void()> operation) const;
};

/**
 * @brief Cache integration manager for coordinating all caching operations
 */
class CacheIntegrationManager {
public:
    CacheIntegrationManager(const cache::CacheConfig& config = cache::CacheConfig{});

    // Access to individual cache managers
    std::shared_ptr<CachedMeshLoader> get_mesh_loader() { return mesh_loader_; }
    std::shared_ptr<CachedMeshIntersector> get_mesh_intersector() { return mesh_intersector_; }
    std::shared_ptr<CachedGeometricOperations> get_geometric_ops() { return geometric_ops_; }
    std::shared_ptr<CachedInfillGenerator> get_infill_generator() { return infill_generator_; }

    // Global cache management
    void enable_all_caching(bool enable);
    void clear_all_caches();
    void optimize_all_caches();

    // Configuration management
    void update_cache_config(const cache::CacheConfig& new_config);
    cache::CacheConfig get_current_config() const;

    // Performance monitoring
    void start_performance_monitoring();
    void stop_performance_monitoring();
    std::string get_performance_summary() const;

    // Cache warming and optimization
    void warm_up_caches();
    void enable_predictive_caching(bool enable);
    void set_cache_priorities();

    // Statistics and reporting
    std::unordered_map<std::string, double> get_global_statistics() const;
    void generate_cache_report(const std::filesystem::path& report_path) const;

private:
    cache::CacheConfig config_;
    std::shared_ptr<CachedMeshLoader> mesh_loader_;
    std::shared_ptr<CachedMeshIntersector> mesh_intersector_;
    std::shared_ptr<CachedGeometricOperations> geometric_ops_;
    std::shared_ptr<CachedInfillGenerator> infill_generator_;

    std::unique_ptr<cache::CacheKeyManager> global_key_manager_;

    bool performance_monitoring_enabled_;
    std::thread monitoring_thread_;
    std::atomic<bool> monitoring_running_{false};

    void start_monitoring_thread();
    void stop_monitoring_thread();
    void monitoring_worker();
    void monitor_cache_performance();
};

// Factory functions
std::shared_ptr<CacheIntegrationManager> create_cache_integration_manager(
    const cache::CacheConfig& config = cache::CacheConfig{});

// Utility functions
void setup_default_cache_config(cache::CacheConfig& config);
void optimize_cache_config_for_memory(cache::CacheConfig& config, size_t available_memory_mb);
void optimize_cache_config_for_performance(cache::CacheConfig& config);
void enable_debug_logging_for_caching();

} // namespace cache_integration
} // namespace turbo_snail

#include "cache_integration_example.ipp" // Implementation