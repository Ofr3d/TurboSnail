/**
 * @file gpu_settings.hpp
 * @brief GPU acceleration settings and configuration for TurboSnail
 *
 * Comprehensive GPU configuration system including:
 * - Performance and quality settings
 * - Memory management options
 * - Feature enable/disable controls
 * - Preset configurations
 * - Validation and optimization
 */

#pragma once

#include "../engine/gpu_slice_engine_integration.hpp"
#include "../engine/gpu_geometry_integration.hpp"
#include "../engine/gpu_performance_monitoring.hpp"
#include "print_config.hpp"
#include <string>
#include <vector>
#include <memory>

namespace turbo_snail {
namespace config {

/**
 * @brief GPU acceleration modes
 */
enum class GPUAccelerationMode {
    DISABLED,        // GPU acceleration completely disabled
    ENABLED,         // GPU acceleration enabled
    HYBRID,         // GPU + CPU hybrid processing
    ADAPTIVE        // Automatically choose best mode
};

/**
 * @brief GPU memory strategies
 */
enum class GPUMemoryStrategy {
    CONSERVATIVE,    // Minimal memory usage
    BALANCED,       // Balanced performance/memory
    AGGRESSIVE,      // Maximum performance
    ADAPTIVE        // Dynamic memory management
};

/**
 * @brief GPU quality modes
 */
enum class GPUQualityMode {
    FAST,            // Fastest processing, lower quality
    BALANCED,        // Good balance of speed and quality
    QUALITY,         // High quality processing
    PRECISION        // Maximum precision
};

/**
 * @brief GPU feature flags
 */
struct GPUFeatures {
    bool mesh_processing = true;        // GPU mesh optimization and repair
    bool adaptive_slicing = true;        // Adaptive layer height generation
    bool support_optimization = true;     // GPU-accelerated support generation
    bool geometry_queries = true;        // GPU spatial queries
    bool parallel_processing = true;     // Multi-threaded GPU operations
    bool memory_optimization = true;      // Dynamic memory management
    bool performance_monitoring = true;   // Real-time performance tracking
    bool error_correction = true;        // GPU error detection and correction
    bool caching = true;                 // GPU result caching
    bool async_processing = true;        // Asynchronous GPU operations

    GPUFeatures() = default;
};

/**
 * @brief GPU performance settings
 */
struct GPUPerformanceSettings {
    int max_gpu_memory_mb = 2048;        // Maximum GPU memory to use
    int triangle_batch_size = 50000;      // Triangles per GPU batch
    int layer_batch_size = 100;           // Layers per GPU batch
    int max_concurrent_operations = 4;     // Concurrent GPU operations
    double memory_threshold = 0.8;        // Memory usage threshold (0.0-1.0)
    double gpu_cpu_threshold = 0.7;       // GPU vs CPU decision threshold
    int worker_threads = 4;               // Background worker threads
    bool enable_gpu_threading = true;      // Multi-threaded GPU operations
    bool enable_streaming = true;          // Stream large meshes to GPU

    GPUPerformanceSettings() = default;
};

/**
 * @brief GPU quality and accuracy settings
 */
struct GPUQualitySettings {
    double geometric_tolerance = 1e-6;     // Geometric computation tolerance
    double intersection_tolerance = 1e-6;   // Intersection calculation tolerance
    double support_angle_threshold = 45.0;  // Support generation angle (degrees)
    double mesh_cleanup_threshold = 1e-5;   // Mesh cleanup tolerance
    bool enable_validation = true;          // Enable result validation
    bool enable_error_correction = true;    // Enable automatic error correction
    bool enable_quality_metrics = true;     // Calculate quality metrics
    int quality_validation_level = 1;        // Validation strictness (1-3)
    bool enable_consistency_checks = true;   // GPU-CPU consistency checks

    GPUQualitySettings() = default;
};

/**
 * @brief GPU memory management settings
 */
struct GPUMemorySettings {
    GPUMemoryStrategy strategy = GPUMemoryStrategy::BALANCED;
    size_t cache_size_mb = 512;             // GPU cache size
    bool enable_memory_pooling = true;       // GPU memory pooling
    bool enable_defragmentation = true;      // GPU memory defragmentation
    double cleanup_threshold = 0.9;         // Trigger cleanup at this usage
    int max_cached_meshes = 10;             // Maximum cached meshes
    bool enable_async_cleanup = true;        // Background memory cleanup
    bool enable_memory_monitoring = true;    // Real-time memory tracking
    int memory_cleanup_interval_ms = 5000;  // Cleanup interval in milliseconds

    GPUMemorySettings() = default;
};

/**
 * @brief GPU fallback and compatibility settings
 */
struct GPUFallbackSettings {
    bool enable_cpu_fallback = true;         // Enable CPU fallback
    int cpu_fallback_threshold = 10000;     // Triangle count for CPU fallback
    bool enable_hybrid_processing = true;    // Hybrid GPU/CPU mode
    bool enable_graceful_degradation = true; // Graceful performance degradation
    int max_retry_attempts = 3;              // Maximum GPU retry attempts
    double fallback_timeout_ms = 5000.0;     // Fallback timeout in milliseconds
    bool enable_automatic_recovery = true;   // Automatic error recovery
    bool log_fallback_events = true;         // Log fallback events

    GPUFallbackSettings() = default;
};

/**
 * @brief Comprehensive GPU acceleration settings
 */
struct GPUSettings {
    // Basic configuration
    GPUAccelerationMode acceleration_mode = GPUAccelerationMode::ADAPTIVE;
    GPUQualityMode quality_mode = GPUQualityMode::BALANCED;
    bool enabled = true;

    // Feature flags
    GPUFeatures features;

    // Performance settings
    GPUPerformanceSettings performance;

    // Quality settings
    GPUQualitySettings quality;

    // Memory settings
    GPUMemorySettings memory;

    // Fallback settings
    GPUFallbackSettings fallback;

    // Debug and development
    bool enable_debug_output = false;
    bool enable_profiling = false;
    bool enable_logging = true;
    std::string log_level = "INFO";
    bool enable_gpu_validation = false;      // Additional GPU validation
    bool enable_timing_benchmarks = false;  // Detailed timing benchmarks

    GPUSettings() = default;
};

/**
 * @brief GPU configuration manager
 */
class GPUSettingsManager {
public:
    GPUSettingsManager();
    ~GPUSettingsManager();

    // Configuration management
    bool load_settings(const std::string& config_file_path = "");
    bool save_settings(const std::string& config_file_path = "") const;
    void reset_to_defaults();
    void reset_to_recommended();

    // Settings access
    const GPUSettings& get_settings() const;
    GPUSettings& get_mutable_settings();
    void set_settings(const GPUSettings& settings);

    // Preset configurations
    void apply_performance_preset();
    void apply_quality_preset();
    void apply_balanced_preset();
    void apply_memory_optimized_preset();
    void apply_custom_preset(const std::string& preset_name);

    // Validation and optimization
    bool validate_settings() const;
    std::vector<std::string> get_validation_issues() const;
    void optimize_settings_for_hardware();
    void optimize_settings_for_mesh(const std::string& mesh_complexity);
    GPUSettings get_optimal_settings() const;

    // Hardware detection and configuration
    bool detect_gpu_capabilities();
    std::vector<std::string> get_gpu_capabilities() const;
    std::string get_recommended_configuration() const;
    bool is_gpu_acceleration_recommended() const;
    bool is_gpu_acceleration_supported() const;

    // Integration with other systems
    engine::GPUSliceEngineConfig get_slice_engine_config() const;
    geometry::GPUGeometryConfig get_geometry_config() const;
    gpu_monitoring::MonitoringConfig get_monitoring_config() const;

    // Settings migration and compatibility
    bool migrate_from_legacy_config(const std::string& legacy_config_path);
    bool export_to_legacy_format(const std::string& legacy_config_path) const;
    std::string get_settings_version() const;

    // Configuration presets
    struct ConfigPreset {
        std::string name;
        std::string description;
        GPUSettings settings;
        std::vector<std::string> recommended_use_cases;
    };

    std::vector<ConfigPreset> get_available_presets() const;
    bool create_custom_preset(const std::string& name, const GPUSettings& settings);
    bool delete_custom_preset(const std::string& name);

private:
    // Settings storage
    GPUSettings current_settings_;
    GPUSettings default_settings_;
    GPUSettings recommended_settings_;

    // Hardware information
    struct GPUHardwareInfo {
        std::string device_name;
        std::string vendor;
        size_t total_memory_mb = 0;
        int compute_units = 0;
        bool is_available = false;
        bool is_integrated = false;
        std::string driver_version;
        std::string opencl_version;
        double performance_score = 0.0;
    };

    GPUHardwareInfo gpu_hardware_info_;
    bool hardware_detected_ = false;

    // Configuration presets
    std::unordered_map<std::string, ConfigPreset> preset_configs_;

    // Validation and optimization
    bool validate_memory_settings() const;
    bool validate_performance_settings() const;
    bool validate_quality_settings() const;
    std::vector<std::string> get_memory_warnings() const;
    std::vector<std::string> get_performance_warnings() const;
    std::vector<std::string> get_quality_warnings() const;

    // Hardware detection
    bool detect_opencl_capabilities();
    bool detect_directx_capabilities();
    bool detect_vulkan_capabilities();
    void calculate_hardware_performance_score();

    // Settings optimization
    void optimize_for_low_end_gpu();
    void optimize_for_high_end_gpu();
    void optimize_for_integrated_gpu();
    void optimize_for_discrete_gpu();

    // Configuration file I/O
    bool parse_config_file(const std::string& file_path);
    bool write_config_file(const std::string& file_path) const;
    std::string settings_to_json() const;
    bool settings_from_json(const std::string& json_str);

    // Preset management
    void initialize_builtin_presets();
    void load_custom_presets();
    void save_custom_presets() const;

    // Utility functions
    std::string get_config_file_path() const;
    std::string get_preset_file_path() const;
    void log_settings_change(const std::string& change_description) const;
    void apply_hardware_specific_optimizations();
};

/**
 * @brief GPU settings validator
 */
class GPUSettingsValidator {
public:
    static bool validate_settings(const GPUSettings& settings);
    static std::vector<std::string> get_validation_errors(const GPUSettings& settings);
    static std::vector<std::string> get_warnings(const GPUSettings& settings);
    static bool is_compatible_with_hardware(const GPUSettings& settings);
    static GPUSettings get_safe_default_settings();
    static GPUSettings get_minimal_compatible_settings();
};

/**
 * @brief GPU settings optimization
 */
class GPUSettingsOptimizer {
public:
    static GPUSettings optimize_for_performance(const GPUSettings& base_settings);
    static GPUSettings optimize_for_quality(const GPUSettings& base_settings);
    static GPUSettings optimize_for_memory(const GPUSettings& base_settings);
    static GPUSettings optimize_for_mesh_size(const GPUSettings& base_settings, size_t triangle_count);
    static GPUSettings optimize_for_battery_life(const GPUSettings& base_settings);
    static std::vector<std::string> get_optimization_suggestions(const GPUSettings& current_settings);
    static double estimate_performance_improvement(const GPUSettings& old_settings, const GPUSettings& new_settings);
};

/**
 * @brief GPU settings migration
 */
class GPUSettingsMigrator {
public:
    static bool migrate_from_v1_to_v2(const std::string& old_config_path, const std::string& new_config_path);
    static bool migrate_from_v2_to_v3(const std::string& old_config_path, const std::string& new_config_path);
    static bool is_migration_needed(const std::string& config_path);
    static std::string get_latest_version();
    static std::vector<std::string> get_migration_notes(const std::string& from_version, const std::string& to_version);
};

/**
 * @brief GPU settings factory functions
 */
namespace gpu_settings_factory {

// Create settings for specific use cases
GPUSettings create_fast_settings();
GPUSettings create_quality_settings();
GPUSettings create_balanced_settings();
GPUSettings create_memory_efficient_settings();
GPUSettings create_production_settings();
GPUSettings create_development_settings();

// Create settings for hardware profiles
GPUSettings create_low_end_gpu_settings();
GPUSettings create_integrated_gpu_settings();
GPUSettings create_mid_range_gpu_settings();
GPUSettings create_high_end_gpu_settings();
GPUSettings create_workstation_gpu_settings();

// Create settings for specific workflows
GPUSettings create_large_mesh_settings();
GPUSettings create_high_precision_settings();
GPUSettings create_batch_processing_settings();
GPUSettings create_real_time_settings();
GPUSettings create_offline_rendering_settings();

} // namespace gpu_settings_factory

/**
 * @brief Global GPU settings instance
 */
extern GPUSettingsManager g_gpu_settings_manager;

/**
 * @brief Convenience functions for GPU settings access
 */
const GPUSettings& get_gpu_settings();
void set_gpu_settings(const GPUSettings& settings);
void apply_gpu_preset(const std::string& preset_name);
bool are_gpu_settings_valid();
std::vector<std::string> get_gpu_settings_warnings();
void optimize_gpu_settings();

} // namespace config
} // namespace turbo_snail