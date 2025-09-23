/**
 * @file cache_key_manager.hpp
 * @brief Cache key generation and management system
 */

#pragma once

#include "cache_types.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <filesystem>
#include <chrono>
#include <functional>
#include <optional>
#include <mutex>
#include <shared_mutex>
#include <atomic>

namespace turbo_snail {
namespace cache {

/**
 * @brief Key hash function types
 */
enum class KeyHashAlgorithm {
    SHA256,     // SHA-256 (default, secure)
    XXH3_64,    // xxHash 64-bit (fast)
    XXH3_128,   // xxHash 128-bit (fast and secure)
    CITY_64,    // CityHash 64-bit (fast)
    FNV1A_64,   // FNV-1a 64-bit (simple and fast)
    CUSTOM      // Custom hash function
};

/**
 * @brief Key generation strategies
 */
enum class KeyGenerationStrategy {
    STANDARD,      // Standard hash of parameters
    DETERMINISTIC, // Deterministic with version control
    CONTENT_BASED, // Based on actual content (when possible)
    HIERARCHICAL,  // Hierarchical key structure
    CUSTOM         // Custom key generation
};

/**
 * @brief Key validation result
 */
struct KeyValidationResult {
    bool is_valid;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::optional<std::string> normalized_key;
};

/**
 * @brief Key metadata for debugging and analysis
 */
struct KeyMetadata {
    std::string generated_key;
    std::string generation_strategy;
    std::chrono::system_clock::time_point generated_at;
    size_t key_length;
    KeyHashAlgorithm hash_algorithm;
    std::vector<std::string> input_components;
    double generation_time_ms;
    std::string source_context; // Which part of the system generated this key
    uint32_t generation_count;
};

/**
 * @brief Key collision detection information
 */
struct KeyCollisionInfo {
    std::string key;
    std::vector<CacheKeyParams> colliding_params;
    double collision_probability;
    std::chrono::system_clock::time_point first_detected;
    uint32_t detection_count;
};

/**
 * @brief Cache key manager for intelligent key generation and management
 *
 * Features:
 * - Multiple key generation strategies
 * - Collision detection and prevention
 * - Key validation and normalization
 * - Performance optimization
 * - Debugging and analysis tools
 */
class CacheKeyManager {
public:
    /**
     * @brief Key generation context
     */
    struct GenerationContext {
        std::string operation_name;
        std::string caller_function;
        std::string caller_file;
        int caller_line;
        std::chrono::system_clock::time_point timestamp;
        std::string session_id;
        std::unordered_map<std::string, std::string> context_metadata;
    };

    /**
     * @brief Key collision detector
     */
    class CollisionDetector {
    public:
        CollisionDetector();
        ~CollisionDetector();

        void register_key_generation(const CacheKey& key, const CacheKeyParams& params);
        bool detect_collision(const CacheKey& key, const CacheKeyParams& params) const;
        std::vector<KeyCollisionInfo> get_active_collisions() const;
        void clear_collision_history();
        void set_collision_threshold(double probability_threshold);

    private:
        mutable std::shared_mutex collision_mutex_;
        std::unordered_map<std::string, std::vector<CacheKeyParams>> key_registry_;
        std::unordered_map<std::string, KeyCollisionInfo> collision_info_;
        double collision_threshold_ = 1e-9; // Very low threshold for 64-bit hashes

        double calculate_collision_probability(const std::string& key) const;
    };

    /**
     * @brief Key performance optimizer
     */
    class PerformanceOptimizer {
    public:
        PerformanceOptimizer();
        ~PerformanceOptimizer();

        void record_generation_time(KeyHashAlgorithm algorithm, double time_ms);
        KeyHashAlgorithm get_fastest_algorithm() const;
        void enable_adaptive_algorithm_selection(bool enable);
        void set_algorithm_performance_threshold(double threshold_ms);

    private:
        mutable std::mutex performance_mutex_;
        std::unordered_map<KeyHashAlgorithm, std::vector<double>> performance_data_;
        bool adaptive_selection_enabled_ = true;
        double performance_threshold_ms_ = 0.1; // 0.1ms threshold

        KeyHashAlgorithm select_optimal_algorithm() const;
    };

    /**
     * @brief Key normalizer for consistent key generation
     */
    class KeyNormalizer {
    public:
        static std::string normalize_key(const std::string& key);
        static std::string normalize_file_path(const std::filesystem::path& path);
        static std::string normalize_parameters(const std::vector<std::string>& params);
        static std::string normalize_numeric_parameters(const std::vector<std::pair<std::string, double>>& params);
        static std::string escape_special_characters(const std::string& input);
        static std::string convert_to_case(const std::string& input, bool lower_case = true);
    };

    /**
     * @brief Construct a new Cache Key Manager
     */
    CacheKeyManager(KeyHashAlgorithm default_algorithm = KeyHashAlgorithm::SHA256,
                    KeyGenerationStrategy default_strategy = KeyGenerationStrategy::STANDARD);

    /**
     * @brief Destroy the Cache Key Manager
     */
    ~CacheKeyManager();

    // Core key generation
    CacheKey generate_key(const CacheKeyParams& params,
                         const GenerationContext& context = GenerationContext{});
    CacheKey generate_key_simple(const std::string& operation_name,
                                const std::vector<std::string>& parameters = {});
    CacheKey generate_file_based_key(const std::filesystem::path& file_path,
                                    const std::string& operation_name = "",
                                    bool include_timestamps = true);
    CacheKey generate_composite_key(const std::vector<CacheKey>& component_keys,
                                   const std::string& separator = "|");

    // Key validation
    KeyValidationResult validate_key(const CacheKey& key) const;
    KeyValidationResult validate_key_params(const CacheKeyParams& params) const;
    bool is_key_format_valid(const CacheKey& key) const;
    bool are_key_params_valid(const CacheKeyParams& params) const;

    // Key analysis
    KeyMetadata get_key_metadata(const CacheKey& key) const;
    std::string analyze_key_structure(const CacheKey& key) const;
    std::vector<std::string> extract_key_components(const CacheKey& key) const;
    std::string get_key_source_info(const CacheKey& key) const;

    // Key transformation
    CacheKey transform_key(const CacheKey& key,
                         KeyHashAlgorithm new_algorithm,
                         const std::string& salt = "") const;
    CacheKey add_key_prefix(const CacheKey& key, const std::string& prefix);
    CacheKey add_key_suffix(const CacheKey& key, const std::string& suffix);
    CacheKey create_derived_key(const CacheKey& base_key, const std::string& derivation_info);

    // Key pattern matching
    std::vector<CacheKey> find_keys_by_pattern(const std::string& pattern) const;
    bool key_matches_pattern(const CacheKey& key, const std::string& pattern) const;
    std::vector<CacheKey> get_keys_by_operation(const std::string& operation_name) const;
    std::vector<CacheKey> get_keys_by_content_type(CacheContentType content_type) const;

    // Configuration
    void set_default_hash_algorithm(KeyHashAlgorithm algorithm);
    void set_default_generation_strategy(KeyGenerationStrategy strategy);
    void set_key_salt(const std::string& salt);
    void set_version_string(const std::string& version);
    void enable_debug_mode(bool enable);

    KeyHashAlgorithm get_default_hash_algorithm() const;
    KeyGenerationStrategy get_default_generation_strategy() const;
    std::string get_key_salt() const;
    std::string get_version_string() const;
    bool is_debug_mode_enabled() const;

    // Performance optimization
    void enable_adaptive_algorithm_selection(bool enable);
    KeyHashAlgorithm get_recommended_algorithm() const;
    void benchmark_algorithms();
    std::unordered_map<KeyHashAlgorithm, double> get_algorithm_performance() const;

    // Collision management
    size_t get_collision_count() const;
    std::vector<KeyCollisionInfo> get_collision_report() const;
    void clear_collision_history();
    void set_collision_detection_enabled(bool enable);

    // Statistics and monitoring
    size_t get_keys_generated_count() const;
    double get_average_generation_time() const;
    std::unordered_map<KeyHashAlgorithm, size_t> get_algorithm_usage() const;
    void reset_statistics();
    void export_statistics(const std::filesystem::path& export_path) const;

    // Debugging and diagnostics
    void dump_key_registry(const std::filesystem::path& dump_path) const;
    void validate_all_keys() const;
    std::string generate_diagnostic_report() const;
    void set_key_generation_callback(std::function<void(const CacheKey&, const KeyMetadata&)> callback);

    // Key lifecycle management
    void register_key_usage(const CacheKey& key);
    void unregister_key(const CacheKey& key);
    std::vector<CacheKey> get_unused_keys(std::chrono::hours max_age = std::chrono::hours(24)) const;
    void cleanup_old_keys();

private:
    // Configuration
    KeyHashAlgorithm default_algorithm_;
    KeyGenerationStrategy default_strategy_;
    std::string key_salt_;
    std::string version_string_;
    bool debug_mode_enabled_;
    bool collision_detection_enabled_;

    // Key registry and metadata
    mutable std::shared_mutex registry_mutex_;
    std::unordered_map<CacheKey, KeyMetadata> key_metadata_registry_;
    std::unordered_map<std::string, std::vector<CacheKey>> operation_key_map_;
    std::unordered_map<CacheContentType, std::vector<CacheKey>> content_type_key_map_;

    // Statistics
    std::atomic<size_t> keys_generated_count_{0};
    std::atomic<double> total_generation_time_ms_{0.0};
    std::unordered_map<KeyHashAlgorithm, std::atomic<size_t>> algorithm_usage_;

    // Sub-components
    std::unique_ptr<CollisionDetector> collision_detector_;
    std::unique_ptr<PerformanceOptimizer> performance_optimizer_;

    // Callbacks
    std::function<void(const CacheKey&, const KeyMetadata&)> key_generation_callback_;
    mutable std::mutex callback_mutex_;

    // Private helper methods
    std::string compute_hash(const std::string& input, KeyHashAlgorithm algorithm) const;
    std::string build_key_string(const CacheKeyParams& params, const GenerationContext& context) const;
    std::string apply_generation_strategy(const std::string& base_key,
                                       const CacheKeyParams& params,
                                       KeyGenerationStrategy strategy) const;
    void record_key_generation(const CacheKey& key, const CacheKeyParams& params,
                             const GenerationContext& context, double generation_time_ms);

    // Hash algorithm implementations
    std::string compute_sha256(const std::string& input) const;
    std::string compute_xxh3_64(const std::string& input) const;
    std::string compute_xxh3_128(const std::string& input) const;
    std::string compute_city_64(const std::string& input) const;
    std::string compute_fnv1a_64(const std::string& input) const;

    // Key validation helpers
    bool is_key_length_valid(const std::string& key) const;
    bool is_key_character_set_valid(const std::string& key) const;
    bool is_key_structure_valid(const std::string& key) const;

    // Performance helpers
    template<typename Func>
    auto measure_execution_time(const std::string& operation_name, Func&& func) const;
};

/**
 * @brief Key generation helpers for common TurboSnail operations
 */
class CacheKeyHelpers {
public:
    // Mesh processing keys
    static CacheKeyParams create_mesh_processing_key(
        const std::filesystem::path& mesh_file,
        const std::string& operation,
        double layer_height,
        double tolerance = 1e-6);

    static CacheKeyParams create_slice_key(
        const std::filesystem::path& mesh_file,
        double z_height,
        const std::string& slice_algorithm = "standard");

    static CacheKeyParams create_infill_key(
        const std::string& infill_pattern,
        double density,
        double nozzle_diameter,
        const std::vector<std::string>& additional_params = {});

    static CacheKeyParams create_support_key(
        const std::filesystem::path& mesh_file,
        double support_angle,
        double support_density,
        const std::string& support_pattern = "grid");

    // Geometric computation keys
    static CacheKeyParams create_intersection_key(
        const std::string& mesh_id,
        double plane_z,
        const std::string& intersection_algorithm = "standard");

    static CacheKeyParams create_bounding_box_key(
        const std::string& mesh_id,
        const std::string& coordinate_system = "world");

    static CacheKeyParams create_normal_calculation_key(
        const std::string& mesh_id,
        const std::string& calculation_method = "area_weighted");

    // File I/O keys
    static CacheKeyParams create_file_loading_key(
        const std::filesystem::path& file_path,
        const std::string& loader_type,
        bool include_validation = true);

    static CacheKeyParams create_format_conversion_key(
        const std::filesystem::path& input_file,
        const std::string& output_format,
        const std::string& conversion_options = "");

    // Configuration keys
    static CacheKeyParams create_settings_key(
        const std::string& settings_category,
        const std::vector<std::string>& setting_names,
        const std::string& version_hash = "");

    static CacheKeyParams create_preset_key(
        const std::string& preset_name,
        const std::string& material_type,
        const std::string& printer_profile = "");

    // GPU computation keys
    static CacheKeyParams create_gpu_computation_key(
        const std::string& computation_type,
        const std::vector<size_t>& grid_dimensions,
        const std::string& kernel_name,
        const std::vector<std::pair<std::string, double>>& parameters = {});

    // Toolpath optimization keys
    static CacheKeyParams create_toolpath_key(
        const std::string& mesh_id,
        const std::string& print_speed,
        double extrusion_width,
        const std::string& optimization_strategy = "default");

    // Rendering keys
    static CacheKeyParams create_render_key(
        const std::string& scene_id,
        const std::string& render_quality,
        const std::string& camera_angle,
        bool include_shadows = true);
};

// Factory functions
std::unique_ptr<CacheKeyManager> create_key_manager(
    KeyHashAlgorithm algorithm = KeyHashAlgorithm::SHA256,
    KeyGenerationStrategy strategy = KeyGenerationStrategy::STANDARD);

} // namespace cache
} // namespace turbo_snail

#include "cache_key_manager.ipp" // Implementation file