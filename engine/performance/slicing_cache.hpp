/**
 * @file slicing_cache.hpp
 * @brief High-performance slicing computation cache system
 *
 * Provides intelligent caching for slicing operations including layer generation,
 * toolpath planning, and G-code generation to eliminate redundant computations.
 */

#pragma once

#include "mesh_cache_system.hpp"
#include "../geometry/geometry_types.hpp"
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>
#include <chrono>

namespace turbo_snail {
namespace performance {

/**
 * @brief Slicing configuration for cache key generation
 */
struct SlicingConfig {
    double layer_height = 0.2;
    double nozzle_diameter = 0.4;
    double filament_diameter = 1.75;
    double print_speed = 50.0;
    double travel_speed = 150.0;
    double extrusion_multiplier = 1.0;
    double bed_temperature = 60.0;
    double nozzle_temperature = 200.0;
    int perimeters = 2;
    int top_layers = 3;
    int bottom_layers = 3;
    double infill_density = 0.2;
    std::string infill_pattern = "rectilinear";
    bool support_enabled = false;
    double support_threshold_angle = 45.0;
    bool spiral_vase = false;
    double z_hop_height = 0.0;
    double retraction_distance = 1.0;
    double retraction_speed = 25.0;
    double wipe_distance = 0.0;

    bool operator==(const SlicingConfig& other) const {
        return layer_height == other.layer_height &&
               nozzle_diameter == other.nozzle_diameter &&
               filament_diameter == other.filament_diameter &&
               print_speed == other.print_speed &&
               travel_speed == other.travel_speed &&
               extrusion_multiplier == other.extrusion_multiplier &&
               bed_temperature == other.bed_temperature &&
               nozzle_temperature == other.nozzle_temperature &&
               perimeters == other.perimeters &&
               top_layers == other.top_layers &&
               bottom_layers == other.bottom_layers &&
               infill_density == other.infill_density &&
               infill_pattern == other.infill_pattern &&
               support_enabled == other.support_enabled &&
               support_threshold_angle == other.support_threshold_angle &&
               spiral_vase == other.spiral_vase &&
               z_hop_height == other.z_hop_height &&
               retraction_distance == other.retraction_distance &&
               retraction_speed == other.retraction_speed &&
               wipe_distance == other.wipe_distance;
    }
};

/**
 * @brief Hash function for SlicingConfig
 */
struct SlicingConfigHash {
    size_t operator()(const SlicingConfig& config) const {
        size_t hash = 0;
        hash ^= std::hash<double>{}(config.layer_height);
        hash ^= std::hash<double>{}(config.nozzle_diameter);
        hash ^= std::hash<double>{}(config.filament_diameter);
        hash ^= std::hash<double>{}(config.print_speed);
        hash ^= std::hash<double>{}(config.travel_speed);
        hash ^= std::hash<double>{}(config.extrusion_multiplier);
        hash ^= std::hash<double>{}(config.bed_temperature);
        hash ^= std::hash<double>{}(config.nozzle_temperature);
        hash ^= std::hash<int>{}(config.perimeters);
        hash ^= std::hash<int>{}(config.top_layers);
        hash ^= std::hash<int>{}(config.bottom_layers);
        hash ^= std::hash<double>{}(config.infill_density);
        hash ^= std::hash<std::string>{}(config.infill_pattern);
        hash ^= std::hash<bool>{}(config.support_enabled);
        hash ^= std::hash<double>{}(config.support_threshold_angle);
        hash ^= std::hash<bool>{}(config.spiral_vase);
        hash ^= std::hash<double>{}(config.z_hop_height);
        hash ^= std::hash<double>{}(config.retraction_distance);
        hash ^= std::hash<double>{}(config.retraction_speed);
        hash ^= std::hash<double>{}(config.wipe_distance);
        return hash;
    }
};

/**
 * @brief Slicing cache key combining mesh and configuration
 */
struct SlicingCacheKey {
    size_t mesh_hash = 0;
    SlicingConfig config;
    std::vector<double> layer_heights;
    size_t precision_level = 1;  // For quality variations

    bool operator==(const SlicingCacheKey& other) const {
        return mesh_hash == other.mesh_hash &&
               config == other.config &&
               layer_heights == other.layer_heights &&
               precision_level == other.precision_level;
    }
};

/**
 * @brief Hash function for SlicingCacheKey
 */
struct SlicingCacheKeyHash {
    size_t operator()(const SlicingCacheKey& key) const {
        size_t hash = std::hash<size_t>{}(key.mesh_hash);
        hash ^= SlicingConfigHash{}(key.config) + 0x9e3779b9 + (hash << 6) + (hash >> 2);

        // Hash layer heights
        for (double height : key.layer_heights) {
            hash ^= std::hash<double>{}(height) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        }

        hash ^= std::hash<size_t>{}(key.precision_level) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        return hash;
    }
};

/**
 * @brief Cached slicing result
 */
struct SlicingResult {
    std::chrono::system_clock::time_point creation_time;
    std::chrono::system_clock::time_point last_access_time;
    size_t access_count = 0;
    double total_computation_time_ms = 0.0;
    size_t memory_usage_bytes = 0;
    bool is_complete = true;
    std::string quality_grade;  // "fast", "standard", "quality", "ultra_quality"

    // Layer data
    struct LayerData {
        double z_height = 0.0;
        std::vector<std::vector<geometry::Point2D>> perimeters;
        std::vector<std::vector<geometry::Point2D>> infill;
        std::vector<std::vector<geometry::Point2D>> support;
        std::vector<geometry::Point2D> travel_moves;
        double layer_time_seconds = 0.0;
        double filament_used_mm = 0.0;
        size_t estimated_gcode_lines = 0;
    };

    std::vector<LayerData> layers;
    std::vector<double> actual_layer_heights;

    // Summary statistics
    struct Summary {
        double total_filament_used_mm = 0.0;
        double total_print_time_hours = 0.0;
        double estimated_material_usage_g = 0.0;
        size_t total_layers = 0;
        size_t total_gcode_lines = 0;
        geometry::BoundingBox print_bounds;
        double support_material_volume_mm3 = 0.0;
        double efficiency_score = 1.0;  // 0.0 to 1.0
    } summary;

    // Serialization
    nlohmann::json serialize() const;
    static std::unique_ptr<SlicingResult> deserialize(const nlohmann::json& j);
};

/**
 * @brief High-performance slicing cache system
 */
class SlicingCache {
public:
    /**
     * @brief Cache configuration
     */
    struct Config {
        size_t max_cache_entries = 50;           // Maximum cached slicing jobs
        size_t max_memory_mb = 2048;             // 2GB memory limit
        std::chrono::hours default_ttl{168};     // 7 days default
        bool enable_disk_storage = true;          // Store large results on disk
        std::string disk_cache_path = "./slicing_cache";
        bool enable_incremental_updates = true;  // Cache individual layers
        double similarity_threshold = 0.95;      // For config similarity matching
    };

    explicit SlicingCache(const Config& config = Config{});
    ~SlicingCache();

    /**
     * @brief Get cache instance
     */
    static SlicingCache& instance();

    /**
     * @brief Check if slicing result is cached
     */
    bool is_cached(const SlicingCacheKey& key) const;

    /**
     * @brief Retrieve cached slicing result
     */
    std::unique_ptr<SlicingResult> get(const SlicingCacheKey& key);

    /**
     * @brief Store slicing result in cache
     */
    void put(const SlicingCacheKey& key, std::unique_ptr<SlicingResult> result);

    /**
     * @brief Find similar cached configurations
     */
    std::vector<SlicingCacheKey> find_similar_configs(const SlicingConfig& config, double similarity_threshold = 0.9);

    /**
     * @brief Cache individual layer result (for incremental updates)
     */
    void cache_layer_result(const SlicingCacheKey& key, size_t layer_index,
                           const SlicingResult::LayerData& layer_data);

    /**
     * @brief Get cached individual layer
     */
    std::unique_ptr<SlicingResult::LayerData> get_cached_layer(const SlicingCacheKey& key, size_t layer_index);

    /**
     * @brief Generate slicing cache key from mesh and config
     */
    SlicingCacheKey generate_key(const geometry::Mesh& mesh, const SlicingConfig& config,
                                 const std::vector<double>& layer_heights);

    /**
     * @brief Invalidate cache entries for a specific mesh
     */
    void invalidate_mesh_cache(size_t mesh_hash);

    /**
     * @brief Clear all cache entries
     */
    void clear();

    /**
     * @brief Get cache statistics
     */
    struct CacheStats {
        size_t total_entries = 0;
        size_t hit_count = 0;
        size_t miss_count = 0;
        size_t eviction_count = 0;
        double hit_rate() const { return hit_count + miss_count > 0 ? static_cast<double>(hit_count) / (hit_count + miss_count) : 0.0; }
        size_t total_memory_bytes = 0;
        double average_computation_time_saved_ms = 0.0;
        size_t incremental_hits = 0;
        size_t similarity_hits = 0;
    };

    CacheStats get_statistics() const;

    /**
     * @brief Export cache to persistent storage
     */
    bool export_cache(const std::string& filename) const;

    /**
     * @brief Import cache from persistent storage
     */
    bool import_cache(const std::string& filename);

private:
    Config config_;
    std::unordered_map<SlicingCacheKey, std::unique_ptr<SlicingResult>, SlicingCacheKeyHash> cache_;
    mutable std::mutex cache_mutex_;
    mutable CacheStats stats_;

    // Layer-specific cache for incremental updates
    std::unordered_map<size_t, std::unordered_map<size_t, SlicingResult::LayerData>> layer_cache_; // mesh_hash -> layer_index -> layer_data
    mutable std::mutex layer_cache_mutex_;

    // Helper methods
    void cleanup_expired_entries();
    void evict_lru_entries();
    size_t calculate_memory_usage() const;
    bool configs_are_similar(const SlicingConfig& a, const SlicingConfig& b, double threshold) const;
    size_t calculate_mesh_hash(const geometry::Mesh& mesh) const;
};

/**
 * @brief Automatic slicing with intelligent caching
 */
class CachedSlicer {
public:
    /**
     * @brief Slice mesh with automatic caching and optimization
     * @param mesh Input mesh to slice
     * @param config Slicing configuration
     * @param force_recompute Force recomputation even if cached
     * @return Slicing result
     */
    static std::unique_ptr<SlicingResult> slice_with_cache(
        const geometry::Mesh& mesh,
        const SlicingConfig& config,
        bool force_recompute = false);

    /**
     * @brief Slice mesh with incremental layer updates
     * @param mesh Input mesh to slice
     * @param config Slicing configuration
     * @param modified_layers Set of layer indices that were modified
     * @return Updated slicing result
     */
    static std::unique_ptr<SlicingResult> slice_incremental(
        const geometry::Mesh& mesh,
        const SlicingConfig& config,
        const std::unordered_set<size_t>& modified_layers);

    /**
     * @brief Find optimal slicing configuration from cache
     * @param mesh Input mesh
     * @param target_quality Target quality level ("fast", "standard", "quality", "ultra_quality")
     * @return Best matching configuration or nullptr
     */
    static std::unique_ptr<SlicingConfig> find_optimal_cached_config(
        const geometry::Mesh& mesh,
        const std::string& target_quality);

    /**
     * @brief Estimate slicing time based on cache statistics
     * @param mesh Input mesh
     * @param config Slicing configuration
     * @return Estimated time in milliseconds
     */
    static double estimate_slicing_time(
        const geometry::Mesh& mesh,
        const SlicingConfig& config);

    /**
     * @brief Precompute and cache multiple quality levels
     * @param mesh Input mesh
     * @param base_config Base configuration
     * @param quality_levels Vector of quality levels to precompute
     */
    static void precompute_quality_levels(
        const geometry::Mesh& mesh,
        const SlicingConfig& base_config,
        const std::vector<std::string>& quality_levels = {"fast", "standard", "quality"});
};

/**
 * @brief Slicing configuration optimizer
 */
class SlicingConfigOptimizer {
public:
    /**
     * @brief Optimization goal
     */
    enum class OptimizationGoal {
        SPEED,          // Minimize print time
        QUALITY,        // Maximize print quality
        EFFICIENCY,     // Balance of speed and quality
        MATERIAL,       // Minimize material usage
        STRENGTH        // Maximize part strength
    };

    /**
     * @brief Optimize slicing configuration based on goals
     * @param mesh Input mesh
     * @param base_config Base configuration to optimize
     * @param goals Optimization goals (can have multiple)
     * @param constraints Manufacturing constraints
     * @return Optimized configuration
     */
    static SlicingConfig optimize_config(
        const geometry::Mesh& mesh,
        const SlicingConfig& base_config,
        const std::vector<OptimizationGoal>& goals,
        const std::unordered_map<std::string, double>& constraints = {});

    /**
     * @brief Get recommended configurations for different use cases
     * @param mesh Input mesh
     * @return Map of use case to recommended configuration
     */
    static std::unordered_map<std::string, SlicingConfig> get_recommended_configs(
        const geometry::Mesh& mesh);

    /**
     * @brief Validate slicing configuration for manufacturability
     * @param config Configuration to validate
     * @return Validation result with warnings and errors
     */
    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        double confidence_score = 1.0;  // 0.0 to 1.0
    };

    static ValidationResult validate_config(const SlicingConfig& config);

private:
    /**
     * @brief Analyze mesh geometry for optimal configuration
     */
    static struct MeshAnalysis {
        double volume_mm3 = 0.0;
        double surface_area_mm2 = 0.0;
        double bounding_box_volume_mm3 = 0.0;
        double aspect_ratio = 1.0;
        double overhang_angle_degrees = 0.0;
        size_t fine_features_count = 0;
        double minimum_feature_size_mm = 0.0;
    } analyze_mesh(const geometry::Mesh& mesh);

    /**
     * @brief Calculate configuration score for optimization goals
     */
    static double calculate_config_score(
        const SlicingConfig& config,
        const MeshAnalysis& analysis,
        const std::vector<OptimizationGoal>& goals,
        const std::unordered_map<std::string, double>& constraints);
};

/**
 * @brief Performance metrics for slicing operations
 */
struct SlicingPerformanceMetrics {
    double total_time_ms = 0.0;
    double mesh_loading_time_ms = 0.0;
    double layer_generation_time_ms = 0.0;
    double perimeter_generation_time_ms = 0.0;
    double infill_generation_time_ms = 0.0;
    double support_generation_time_ms = 0.0;
    double toolpath_planning_time_ms = 0.0;
    double gcode_generation_time_ms = 0.0;
    double cache_hit_time_saved_ms = 0.0;
    size_t cache_hits = 0;
    size_t cache_misses = 0;
    size_t layers_processed = 0;
    size_t triangles_processed = 0;
    double memory_usage_mb = 0.0;
    double cpu_usage_percent = 0.0;
    bool gpu_accelerated = false;
    double gpu_time_ms = 0.0;
};

/**
 * @brief Slicing performance profiler
 */
class SlicingProfiler {
public:
    /**
     * @brief Start profiling a slicing operation
     */
    static void start_slicing_profile(const std::string& operation_id);

    /**
     * @brief End profiling and record metrics
     */
    static void end_slicing_profile(const std::string& operation_id, const SlicingPerformanceMetrics& metrics);

    /**
     * @brief Get performance metrics for operation
     */
    static std::unique_ptr<SlicingPerformanceMetrics> get_metrics(const std::string& operation_id);

    /**
     * @brief Get aggregate performance statistics
     */
    static struct AggregateStats {
        size_t total_operations = 0;
        double average_total_time_ms = 0.0;
        double fastest_time_ms = std::numeric_limits<double>::max();
        double slowest_time_ms = 0.0;
        double total_cache_hits = 0;
        double total_cache_misses = 0;
        double overall_cache_hit_rate = 0.0;
        std::unordered_map<std::string, double> phase_times_ms;
    } get_aggregate_stats();

    /**
     * @brief Export performance report
     */
    static bool export_performance_report(const std::string& filename);

private:
    static std::unordered_map<std::string, SlicingPerformanceMetrics> active_profiles_;
    static std::unordered_map<std::string, SlicingPerformanceMetrics> completed_profiles_;
    static std::mutex profiles_mutex_;
};

} // namespace performance
} // namespace turbo_snail