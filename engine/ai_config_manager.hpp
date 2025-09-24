/**
 * @file ai_config_manager.hpp
 * @brief AI Optimization Configuration Management System
 *
 * Provides comprehensive configuration management for AI optimization features:
 * - Feature-specific AI optimization settings
 * - Real-time adaptation parameters
 * - Machine learning model configurations
 * - Performance monitoring settings
 * - Integration with unified configuration system
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <functional>

#include "ai_toolpath_optimizer.hpp"
#include "smart_corner_optimizer.hpp"
#include "real_time_adaptation_system.hpp"
#include "ai_performance_monitor.hpp"
#include "../config/config_types.hpp"
#include "../config/unified_config.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief AI configuration categories
 */
struct AIConfigCategories {
    static constexpr const char* AI_OPTIMIZATION = "ai_optimization";
    static constexpr const char* SPEED_ADAPTATION = "speed_adaptation";
    static constexpr const char* CORNER_HANDLING = "corner_handling";
    static constexpr const char* REAL_TIME_ADAPTATION = "real_time_adaptation";
    static constexpr const char* MACHINE_LEARNING = "machine_learning";
    static constexpr const char* PERFORMANCE_MONITORING = "performance_monitoring";
    static constexpr const char* QUALITY_PREDICTION = "quality_prediction";
    static constexpr const char* RESOURCE_MANAGEMENT = "resource_management";
};

/**
 * @brief AI optimization configuration parameters
 */
struct AIOptimizationConfig {
    // General AI settings
    OptimizationLevel optimization_level = OptimizationLevel::ADVANCED;
    AdaptationMode adaptation_mode = AdaptationMode::BALANCED;
    bool enable_ai_optimization = true;
    bool enable_real_time_adaptation = true;
    bool enable_quality_prediction = true;

    // Speed optimization parameters
    SpeedOptimizationParams speed_params;
    double max_speed_reduction = 0.5;      // Maximum speed reduction factor (0-1)
    double min_speed_increase = 0.1;      // Minimum speed increase factor (0-1)
    double quality_weight = 0.6;          // Quality vs speed tradeoff (0-1)
    double time_weight = 0.4;             // Time optimization weight (0-1)

    // Feature detection parameters
    double feature_detection_threshold = 0.3;  // Threshold for feature detection (0-1)
    double curvature_sensitivity = 0.5;        // Sensitivity to curvature changes (0-1)
    double sharpness_threshold = 0.7;          // Threshold for sharp feature detection (0-1)

    // Learning parameters
    bool enable_online_learning = true;
    double learning_rate = 0.01;           // Learning rate for ML models
    double adaptation_rate = 0.1;           // Rate of adaptation to new data
    size_t training_data_window = 1000;    // Number of samples for training

    // Validation and safety
    bool enable_validation = true;
    double validation_threshold = 0.8;     // Minimum validation score (0-1)
    bool enable_fallback_to_legacy = true;  // Fall back to legacy optimization if AI fails
    double safety_margin = 0.2;            // Safety margin for speed adjustments (0-1)

    AIOptimizationConfig();
};

/**
 * @brief AI configuration validation result
 */
struct AIConfigValidationResult {
    bool is_valid = true;
    double validation_score = 1.0;           // Overall validation score (0-1)
    std::vector<std::string> warnings;        // Configuration warnings
    std::vector<std::string> errors;          // Configuration errors
    std::vector<std::string> recommendations; // Improvement recommendations

    // Specific validations
    bool speed_settings_valid = true;
    bool adaptation_settings_valid = true;
    bool resource_settings_valid = true;
    bool learning_settings_valid = true;
};

/**
 * @brief AI Configuration Manager
 *
 * Manages all AI optimization configuration settings with integration
 * to the unified configuration system and validation.
 */
class AIConfigManager {
public:
    /**
     * @brief Get singleton instance
     */
    static AIConfigManager& instance();

    /**
     * @brief Initialize AI configuration system
     * @param unified_config Reference to unified configuration system
     * @return True if initialization successful
     */
    bool initialize(config::UnifiedConfig& unified_config);

    /**
     * @brief Get AI optimization configuration
     * @return Current AI optimization configuration
     */
    AIOptimizationConfig get_ai_config() const;

    /**
     * @brief Set AI optimization configuration
     * @param config New AI optimization configuration
     * @return True if configuration was applied successfully
     */
    bool set_ai_config(const AIOptimizationConfig& config);

    /**
     * @brief Update specific AI configuration parameters
     * @param category Configuration category
     * @param key Configuration key
     * @param value New value
     * @return True if update successful
     */
    template<typename T>
    bool update_ai_config(const std::string& category, const std::string& key, const T& value);

    /**
     * @brief Get specific AI configuration parameter
     * @param category Configuration category
     * @param key Configuration key
     * @param default_value Default value if not found
     * @return Configuration value
     */
    template<typename T>
    T get_ai_config_param(const std::string& category, const std::string& key, const T& default_value) const;

    /**
     * @brief Enable/disable AI optimization features
     * @param feature_name Name of the feature
     * @param enabled Whether to enable the feature
     * @return True if feature state changed successfully
     */
    bool set_feature_enabled(const std::string& feature_name, bool enabled);

    /**
     * @brief Check if an AI feature is enabled
     * @param feature_name Name of the feature
     * @return True if feature is enabled
     */
    bool is_feature_enabled(const std::string& feature_name) const;

    /**
     * @brief Get all available AI features
     * @return List of available AI features
     */
    std::vector<std::string> get_available_features() const;

    /**
     * @brief Apply quality preset to AI configuration
     * @param preset_name Name of the quality preset
     * @return True if preset applied successfully
     */
    bool apply_quality_preset(const std::string& preset_name);

    /**
     * @brief Apply performance preset to AI configuration
     * @param preset_name Name of the performance preset
     * @return True if preset applied successfully
     */
    bool apply_performance_preset(const std::string& preset_name);

    /**
     * @brief Validate current AI configuration
     * @return Configuration validation result
     */
    AIConfigValidationResult validate_config() const;

    /**
     * @brief Optimize AI configuration for specific goals
     * @param goal Optimization goal ("quality", "speed", "balanced", "resource_efficient")
     * @return True if optimization successful
     */
    bool optimize_config(const std::string& goal);

    /**
     * @brief Export AI configuration to file
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_config(const std::string& filepath) const;

    /**
     * @brief Import AI configuration from file
     * @param filepath Input file path
     * @return True if import successful
     */
    bool import_config(const std::string& filepath);

    /**
     * @brief Reset AI configuration to defaults
     */
    void reset_to_defaults();

    /**
     * @brief Get configuration change callback registration
     * @param callback Configuration change callback
     */
    void register_config_change_callback(std::function<void(const AIOptimizationConfig&)> callback);

    /**
     * @brief Unregister configuration change callback
     * @param callback Configuration change callback
     */
    void unregister_config_change_callback(std::function<void(const AIOptimizationConfig&)> callback);

    /**
     * @brief Get AI configuration metadata
     * @param category Configuration category
     * @param key Configuration key
     * @return Configuration metadata
     */
    config::ConfigMetadata get_config_metadata(const std::string& category, const std::string& key) const;

    /**
     * @brief Get all configuration metadata for a category
     * @param category Configuration category
     * @return List of configuration metadata
     */
    std::vector<config::ConfigMetadata> get_category_metadata(const std::string& category) const;

private:
    AIConfigManager();
    ~AIConfigManager();

    // Configuration state
    AIOptimizationConfig current_config_;
    config::UnifiedConfig* unified_config_;
    bool is_initialized_;

    // Feature state tracking
    std::unordered_map<std::string, bool> feature_states_;

    // Presets
    std::unordered_map<std::string, AIOptimizationConfig> quality_presets_;
    std::unordered_map<std::string, AIOptimizationConfig> performance_presets_;

    // Callbacks
    std::vector<std::function<void(const AIOptimizationConfig&)>> config_change_callbacks_;

    // Internal methods
    void initialize_defaults();
    void initialize_presets();
    void initialize_metadata();
    void setup_config_sync();

    // Configuration validation
    bool validate_speed_params(const SpeedOptimizationParams& params) const;
    bool validate_adaptation_mode(AdaptationMode mode) const;
    bool validate_resource_limits() const;
    bool validate_learning_parameters() const;

    // Configuration synchronization
    void sync_from_unified_config();
    void sync_to_unified_config();
    void on_unified_config_changed(const std::string& key,
                                   const config::ConfigValue& old_value,
                                   const config::ConfigValue& new_value);

    // Helper methods
    std::string get_ai_config_key(const std::string& category, const std::string& key) const;
    void notify_config_change();
    void validate_and_fix_config();

    // Configuration utilities
    AIOptimizationConfig merge_configs(const AIOptimizationConfig& base,
                                       const AIOptimizationConfig& override) const;
    AIOptimizationConfig create_optimized_config(const std::string& goal) const;

    // Metadata management
    void register_ai_config_metadata();
    std::unordered_map<std::string, config::ConfigMetadata> config_metadata_;

    // Thread safety
    mutable std::recursive_mutex config_mutex_;
};

// Template implementations
template<typename T>
bool AIConfigManager::update_ai_config(const std::string& category, const std::string& key, const T& value) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    if (!unified_config_) {
        return false;
    }

    std::string full_key = get_ai_config_key(category, key);

    // Update unified config
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, full_key, value);

    // Update local config
    sync_from_unified_config();

    return true;
}

template<typename T>
T AIConfigManager::get_ai_config_param(const std::string& category, const std::string& key, const T& default_value) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    if (!unified_config_) {
        return default_value;
    }

    std::string full_key = get_ai_config_key(category, key);
    return unified_config_->get_category<T>(AIConfigCategories::AI_OPTIMIZATION, full_key, default_value);
}

/**
 * @brief AI configuration presets
 */
namespace ai_presets {

    // Quality-focused presets
    extern AIOptimizationConfig ULTIMATE_QUALITY;
    extern AIOptimizationConfig HIGH_QUALITY;
    extern AIOptimizationConfig BALANCED_QUALITY;

    // Performance-focused presets
    extern AIOptimizationConfig MAXIMUM_SPEED;
    extern AIOptimizationConfig FAST_PRODUCTION;
    extern AIOptimizationConfig BALANCED_SPEED;

    // Specialized presets
    extern AIOptimizationConfig DETAIL_FOCUSED;
    extern AIOptimizationConfig RESOURCE_EFFICIENT;
    extern AIOptimizationConfig CONSERVATIVE;
}

/**
 * @brief AI configuration utilities
 */
namespace ai_config_utils {

    /**
     * @brief Convert optimization level to string
     */
    std::string optimization_level_to_string(OptimizationLevel level);

    /**
     * @brief Convert string to optimization level
     */
    OptimizationLevel string_to_optimization_level(const std::string& str);

    /**
     * @brief Convert adaptation mode to string
     */
    std::string adaptation_mode_to_string(AdaptationMode mode);

    /**
     * @brief Convert string to adaptation mode
     */
    AdaptationMode string_to_adaptation_mode(const std::string& str);

    /**
     * @brief Validate AI configuration parameters
     */
    bool validate_ai_config_param(const std::string& category, const std::string& key,
                                 const config::ConfigValue& value);

    /**
     * @brief Get recommended AI configuration for printer profile
     */
    std::optional<AIOptimizationConfig> get_recommended_config(const std::string& printer_profile);

    /**
     * @brief Calculate configuration compatibility score
     */
    double calculate_config_compatibility(const AIOptimizationConfig& config,
                                        const std::string& printer_profile);
}

/**
 * @brief Initialize AI configuration system
 */
void initialize_ai_config_system();
void shutdown_ai_config_system();

} // namespace ai
} // namespace turbo_snail