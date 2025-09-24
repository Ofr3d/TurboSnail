/**
 * @file ai_config_manager.cpp
 * @brief AI Optimization Configuration Management Implementation
 */

#include "ai_config_manager.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <mutex>

namespace turbo_snail {
namespace ai {

// Preset definitions
namespace ai_presets {

AIOptimizationConfig ULTIMATE_QUALITY = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::ULTIMATE;
    config.adaptation_mode = AdaptationMode::BALANCED;
    config.quality_weight = 0.9;
    config.time_weight = 0.1;
    config.max_speed_reduction = 0.3;
    config.feature_detection_threshold = 0.2;
    config.curvature_sensitivity = 0.8;
    config.validation_threshold = 0.9;
    config.safety_margin = 0.3;
    return config;
}();

AIOptimizationConfig HIGH_QUALITY = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::EXPERT;
    config.adaptation_mode = AdaptationMode::BALANCED;
    config.quality_weight = 0.8;
    config.time_weight = 0.2;
    config.max_speed_reduction = 0.4;
    config.feature_detection_threshold = 0.3;
    config.curvature_sensitivity = 0.7;
    config.validation_threshold = 0.85;
    config.safety_margin = 0.25;
    return config;
}();

AIOptimizationConfig BALANCED_QUALITY = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::ADVANCED;
    config.adaptation_mode = AdaptationMode::BALANCED;
    config.quality_weight = 0.6;
    config.time_weight = 0.4;
    config.max_speed_reduction = 0.5;
    config.feature_detection_threshold = 0.4;
    config.curvature_sensitivity = 0.5;
    config.validation_threshold = 0.8;
    config.safety_margin = 0.2;
    return config;
}();

AIOptimizationConfig MAXIMUM_SPEED = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::BASIC;
    config.adaptation_mode = AdaptationMode::AGGRESSIVE;
    config.quality_weight = 0.2;
    config.time_weight = 0.8;
    config.max_speed_reduction = 0.7;
    config.feature_detection_threshold = 0.6;
    config.curvature_sensitivity = 0.3;
    config.validation_threshold = 0.6;
    config.safety_margin = 0.1;
    return config;
}();

AIOptimizationConfig FAST_PRODUCTION = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::ADVANCED;
    config.adaptation_mode = AdaptationMode::AGGRESSIVE;
    config.quality_weight = 0.3;
    config.time_weight = 0.7;
    config.max_speed_reduction = 0.6;
    config.feature_detection_threshold = 0.5;
    config.curvature_sensitivity = 0.4;
    config.validation_threshold = 0.7;
    config.safety_margin = 0.15;
    return config;
}();

AIOptimizationConfig BALANCED_SPEED = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::ADVANCED;
    config.adaptation_mode = AdaptationMode::BALANCED;
    config.quality_weight = 0.5;
    config.time_weight = 0.5;
    config.max_speed_reduction = 0.5;
    config.feature_detection_threshold = 0.4;
    config.curvature_sensitivity = 0.5;
    config.validation_threshold = 0.75;
    config.safety_margin = 0.2;
    return config;
}();

AIOptimizationConfig DETAIL_FOCUSED = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::EXPERT;
    config.adaptation_mode = AdaptationMode::CONSERVATIVE;
    config.quality_weight = 0.85;
    config.time_weight = 0.15;
    config.max_speed_reduction = 0.3;
    config.feature_detection_threshold = 0.15;
    config.curvature_sensitivity = 0.9;
    config.validation_threshold = 0.9;
    config.safety_margin = 0.35;
    return config;
}();

AIOptimizationConfig RESOURCE_EFFICIENT = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::BASIC;
    config.adaptation_mode = AdaptationMode::CONSERVATIVE;
    config.quality_weight = 0.4;
    config.time_weight = 0.6;
    config.max_speed_reduction = 0.4;
    config.enable_online_learning = false;
    config.validation_threshold = 0.7;
    config.safety_margin = 0.25;
    return config;
}();

AIOptimizationConfig CONSERVATIVE = [] {
    AIOptimizationConfig config;
    config.optimization_level = OptimizationLevel::BASIC;
    config.adaptation_mode = AdaptationMode::PASSIVE;
    config.quality_weight = 0.7;
    config.time_weight = 0.3;
    config.max_speed_reduction = 0.3;
    config.enable_real_time_adaptation = false;
    config.enable_online_learning = false;
    config.validation_threshold = 0.85;
    config.safety_margin = 0.4;
    return config;
}();

} // namespace ai_presets

// AIConfigManager implementation
AIConfigManager::AIConfigManager()
    : unified_config_(nullptr)
    , is_initialized_(false) {

    initialize_defaults();
    initialize_presets();
}

AIConfigManager::~AIConfigManager() {
    if (unified_config_) {
        // Unregister from unified config changes
        // This would need proper callback handling in the unified config
    }
}

AIConfigManager& AIConfigManager::instance() {
    static AIConfigManager instance;
    return instance;
}

bool AIConfigManager::initialize(config::UnifiedConfig& unified_config) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    if (is_initialized_) {
        return true;
    }

    unified_config_ = &unified_config;

    // Initialize metadata
    initialize_metadata();

    // Setup configuration synchronization
    setup_config_sync();

    // Load existing configuration or use defaults
    sync_from_unified_config();

    // Validate and fix configuration
    validate_and_fix_config();

    is_initialized_ = true;

    LOG_INFO("AI Configuration Manager initialized successfully");
    return true;
}

AIOptimizationConfig AIConfigManager::get_ai_config() const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    return current_config_;
}

bool AIConfigManager::set_ai_config(const AIOptimizationConfig& config) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    // Validate configuration
    AIConfigValidationResult validation = validate_config_internal(config);
    if (!validation.is_valid) {
        LOG_ERROR("Cannot set AI configuration: validation failed");
        for (const auto& error : validation.errors) {
            LOG_ERROR("Validation error: {}", error);
        }
        return false;
    }

    // Apply configuration
    current_config_ = config;

    // Synchronize with unified config
    sync_to_unified_config();

    // Notify callbacks
    notify_config_change();

    LOG_INFO("AI configuration updated successfully");
    return true;
}

bool AIConfigManager::set_feature_enabled(const std::string& feature_name, bool enabled) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = feature_states_.find(feature_name);
    if (it == feature_states_.end()) {
        LOG_WARNING("Unknown AI feature: {}", feature_name);
        return false;
    }

    if (it->second != enabled) {
        it->second = enabled;

        // Update configuration based on feature state
        if (feature_name == "ai_optimization") {
            current_config_.enable_ai_optimization = enabled;
        } else if (feature_name == "real_time_adaptation") {
            current_config_.enable_real_time_adaptation = enabled;
        } else if (feature_name == "quality_prediction") {
            current_config_.enable_quality_prediction = enabled;
        } else if (feature_name == "online_learning") {
            current_config_.enable_online_learning = enabled;
        }

        // Synchronize with unified config
        sync_to_unified_config();
        notify_config_change();

        LOG_INFO("AI feature '{}' {}", feature_name, enabled ? "enabled" : "disabled");
    }

    return true;
}

bool AIConfigManager::is_feature_enabled(const std::string& feature_name) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = feature_states_.find(feature_name);
    if (it == feature_states_.end()) {
        return false;
    }

    return it->second;
}

std::vector<std::string> AIConfigManager::get_available_features() const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    std::vector<std::string> features;
    for (const auto& [name, enabled] : feature_states_) {
        features.push_back(name);
    }

    std::sort(features.begin(), features.end());
    return features;
}

bool AIConfigManager::apply_quality_preset(const std::string& preset_name) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = quality_presets_.find(preset_name);
    if (it == quality_presets_.end()) {
        LOG_ERROR("Unknown quality preset: {}", preset_name);
        return false;
    }

    return set_ai_config(it->second);
}

bool AIConfigManager::apply_performance_preset(const std::string& preset_name) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = performance_presets_.find(preset_name);
    if (it == performance_presets_.end()) {
        LOG_ERROR("Unknown performance preset: {}", preset_name);
        return false;
    }

    return set_ai_config(it->second);
}

AIConfigValidationResult AIConfigManager::validate_config() const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    return validate_config_internal(current_config_);
}

bool AIConfigManager::optimize_config(const std::string& goal) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    AIOptimizationConfig optimized_config = create_optimized_config(goal);

    if (!validate_config_internal(optimized_config).is_valid) {
        LOG_ERROR("Cannot optimize configuration: optimized config is invalid");
        return false;
    }

    current_config_ = optimized_config;
    sync_to_unified_config();
    notify_config_change();

    LOG_INFO("AI configuration optimized for goal: {}", goal);
    return true;
}

bool AIConfigManager::export_config(const std::string& filepath) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            LOG_ERROR("Cannot open file for export: {}", filepath);
            return false;
        }

        // Export as JSON-like format
        file << "{\n";
        file << "  \"optimization_level\": " << static_cast<int>(current_config_.optimization_level) << ",\n";
        file << "  \"adaptation_mode\": " << static_cast<int>(current_config_.adaptation_mode) << ",\n";
        file << "  \"enable_ai_optimization\": " << (current_config_.enable_ai_optimization ? "true" : "false") << ",\n";
        file << "  \"enable_real_time_adaptation\": " << (current_config_.enable_real_time_adaptation ? "true" : "false") << ",\n";
        file << "  \"quality_weight\": " << current_config_.quality_weight << ",\n";
        file << "  \"time_weight\": " << current_config_.time_weight << ",\n";
        file << "  \"max_speed_reduction\": " << current_config_.max_speed_reduction << ",\n";
        file << "  \"feature_detection_threshold\": " << current_config_.feature_detection_threshold << ",\n";
        file << "  \"validation_threshold\": " << current_config_.validation_threshold << "\n";
        file << "}";

        file.close();
        LOG_INFO("AI configuration exported to: {}", filepath);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to export AI configuration: {}", e.what());
        return false;
    }
}

bool AIConfigManager::import_config(const std::string& filepath) {
    // Simplified import - in a real implementation, this would parse JSON
    // For now, we'll apply a preset based on filename hints
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    if (filepath.find("quality") != std::string::npos) {
        return apply_quality_preset("HIGH_QUALITY");
    } else if (filepath.find("speed") != std::string::npos) {
        return apply_performance_preset("FAST_PRODUCTION");
    } else {
        return apply_quality_preset("BALANCED_QUALITY");
    }
}

void AIConfigManager::reset_to_defaults() {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    initialize_defaults();
    sync_to_unified_config();
    notify_config_change();

    LOG_INFO("AI configuration reset to defaults");
}

void AIConfigManager::register_config_change_callback(std::function<void(const AIOptimizationConfig&)> callback) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    config_change_callbacks_.push_back(callback);
}

void AIConfigManager::unregister_config_change_callback(std::function<void(const AIOptimizationConfig&)> callback) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = std::find_if(config_change_callbacks_.begin(), config_change_callbacks_.end(),
        [&callback](const auto& cb) { return &cb == &callback; });

    if (it != config_change_callbacks_.end()) {
        config_change_callbacks_.erase(it);
    }
}

config::ConfigMetadata AIConfigManager::get_config_metadata(const std::string& category, const std::string& key) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    std::string full_key = get_ai_config_key(category, key);
    auto it = config_metadata_.find(full_key);

    if (it == config_metadata_.end()) {
        return config::ConfigMetadata();
    }

    return it->second;
}

std::vector<config::ConfigMetadata> AIConfigManager::get_category_metadata(const std::string& category) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    std::vector<config::ConfigMetadata> metadata;
    std::string category_prefix = category + ".";

    for (const auto& [key, meta] : config_metadata_) {
        if (key.substr(0, category_prefix.length()) == category_prefix) {
            metadata.push_back(meta);
        }
    }

    return metadata;
}

// Private methods
void AIConfigManager::initialize_defaults() {
    current_config_ = AIOptimizationConfig();

    // Initialize feature states
    feature_states_["ai_optimization"] = true;
    feature_states_["real_time_adaptation"] = true;
    feature_states_["quality_prediction"] = true;
    feature_states_["online_learning"] = true;
    feature_states_["performance_monitoring"] = true;
    feature_states_["corner_optimization"] = true;
    feature_states_["speed_adaptation"] = true;
    feature_states_["resource_management"] = true;
}

void AIConfigManager::initialize_presets() {
    // Quality presets
    quality_presets_["ULTIMATE_QUALITY"] = ai_presets::ULTIMATE_QUALITY;
    quality_presets_["HIGH_QUALITY"] = ai_presets::HIGH_QUALITY;
    quality_presets_["BALANCED_QUALITY"] = ai_presets::BALANCED_QUALITY;
    quality_presets_["DETAIL_FOCUSED"] = ai_presets::DETAIL_FOCUSED;

    // Performance presets
    performance_presets_["MAXIMUM_SPEED"] = ai_presets::MAXIMUM_SPEED;
    performance_presets_["FAST_PRODUCTION"] = ai_presets::FAST_PRODUCTION;
    performance_presets_["BALANCED_SPEED"] = ai_presets::BALANCED_SPEED;

    // Specialized presets
    quality_presets_["CONSERVATIVE"] = ai_presets::CONSERVATIVE;
    performance_presets_["RESOURCE_EFFICIENT"] = ai_presets::RESOURCE_EFFICIENT;
}

void AIConfigManager::initialize_metadata() {
    // This would register all AI configuration metadata with the unified config system
    // For brevity, this is a simplified version
    register_ai_config_metadata();
}

void AIConfigManager::setup_config_sync() {
    // This would set up listeners for unified config changes
    // For now, we'll just ensure synchronization on demand
}

AIConfigValidationResult AIConfigManager::validate_config_internal(const AIOptimizationConfig& config) const {
    AIConfigValidationResult result;
    result.validation_score = 1.0;

    // Validate speed parameters
    if (!validate_speed_params(config.speed_params)) {
        result.speed_settings_valid = false;
        result.errors.push_back("Invalid speed optimization parameters");
        result.validation_score -= 0.2;
    }

    // Validate adaptation mode
    if (!validate_adaptation_mode(config.adaptation_mode)) {
        result.adaptation_settings_valid = false;
        result.errors.push_back("Invalid adaptation mode");
        result.validation_score -= 0.15;
    }

    // Validate resource limits
    if (!validate_resource_limits()) {
        result.resource_settings_valid = false;
        result.errors.push_back("Resource limits exceed system capabilities");
        result.validation_score -= 0.1;
    }

    // Validate learning parameters
    if (!validate_learning_parameters()) {
        result.learning_settings_valid = false;
        result.errors.push_back("Invalid learning parameters");
        result.validation_score -= 0.1;
    }

    // Validate parameter ranges
    if (config.quality_weight < 0.0 || config.quality_weight > 1.0) {
        result.errors.push_back("Quality weight must be between 0.0 and 1.0");
        result.validation_score -= 0.1;
    }

    if (config.time_weight < 0.0 || config.time_weight > 1.0) {
        result.errors.push_back("Time weight must be between 0.0 and 1.0");
        result.validation_score -= 0.1;
    }

    if (std::abs(config.quality_weight + config.time_weight - 1.0) > 0.01) {
        result.warnings.push_back("Quality and time weights should sum to 1.0");
        result.validation_score -= 0.05;
    }

    result.is_valid = result.validation_score >= 0.7;
    return result;
}

bool AIConfigManager::validate_speed_params(const SpeedOptimizationParams& params) const {
    return params.min_speed_multiplier >= 0.1 && params.min_speed_multiplier <= 1.0 &&
           params.max_speed_multiplier >= 0.5 && params.max_speed_multiplier <= 2.0 &&
           params.min_speed_multiplier <= params.max_speed_multiplier;
}

bool AIConfigManager::validate_adaptation_mode(AdaptationMode mode) const {
    return mode >= AdaptationMode::PASSIVE && mode <= AdaptationMode::ULTIMATE;
}

bool AIConfigManager::validate_resource_limits() const {
    // Simplified resource validation
    return current_config_.max_memory_usage_mb >= 256 && current_config_.max_memory_usage_mb <= 8192;
}

bool AIConfigManager::validate_learning_parameters() const {
    return current_config_.learning_rate > 0.0 && current_config_.learning_rate <= 1.0 &&
           current_config_.adaptation_rate > 0.0 && current_config_.adaptation_rate <= 1.0;
}

void AIConfigManager::sync_from_unified_config() {
    if (!unified_config_) return;

    // Load configuration from unified config
    current_config_.optimization_level = unified_config_->get_category<OptimizationLevel>(
        AIConfigCategories::AI_OPTIMIZATION, "optimization_level", current_config_.optimization_level);

    current_config_.adaptation_mode = unified_config_->get_category<AdaptationMode>(
        AIConfigCategories::AI_OPTIMIZATION, "adaptation_mode", current_config_.adaptation_mode);

    current_config_.enable_ai_optimization = unified_config_->get_category<bool>(
        AIConfigCategories::AI_OPTIMIZATION, "enable_ai_optimization", current_config_.enable_ai_optimization);

    current_config_.quality_weight = unified_config_->get_category<double>(
        AIConfigCategories::SPEED_ADAPTATION, "quality_weight", current_config_.quality_weight);

    current_config_.time_weight = unified_config_->get_category<double>(
        AIConfigCategories::SPEED_ADAPTATION, "time_weight", current_config_.time_weight);
}

void AIConfigManager::sync_to_unified_config() {
    if (!unified_config_) return;

    // Save configuration to unified config
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, "optimization_level", current_config_.optimization_level);
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, "adaptation_mode", current_config_.adaptation_mode);
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, "enable_ai_optimization", current_config_.enable_ai_optimization);
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, "enable_real_time_adaptation", current_config_.enable_real_time_adaptation);
    unified_config_->set_category(AIConfigCategories::AI_OPTIMIZATION, "enable_quality_prediction", current_config_.enable_quality_prediction);

    unified_config_->set_category(AIConfigCategories::SPEED_ADAPTATION, "quality_weight", current_config_.quality_weight);
    unified_config_->set_category(AIConfigCategories::SPEED_ADAPTATION, "time_weight", current_config_.time_weight);
    unified_config_->set_category(AIConfigCategories::SPEED_ADAPTATION, "max_speed_reduction", current_config_.max_speed_reduction);
    unified_config_->set_category(AIConfigCategories::SPEED_ADAPTATION, "min_speed_increase", current_config_.min_speed_increase);

    unified_config_->set_category(AIConfigCategories::MACHINE_LEARNING, "enable_online_learning", current_config_.enable_online_learning);
    unified_config_->set_category(AIConfigCategories::MACHINE_LEARNING, "learning_rate", current_config_.learning_rate);
    unified_config_->set_category(AIConfigCategories::MACHINE_LEARNING, "adaptation_rate", current_config_.adaptation_rate);
}

std::string AIConfigManager::get_ai_config_key(const std::string& category, const std::string& key) const {
    return category + "." + key;
}

void AIConfigManager::notify_config_change() {
    for (const auto& callback : config_change_callbacks_) {
        try {
            callback(current_config_);
        } catch (const std::exception& e) {
            LOG_ERROR("Error in AI config change callback: {}", e.what());
        }
    }
}

void AIConfigManager::validate_and_fix_config() {
    AIConfigValidationResult validation = validate_config_internal(current_config_);

    if (!validation.is_valid) {
        LOG_WARNING("AI configuration validation failed, applying fixes");

        // Apply automatic fixes
        if (current_config_.quality_weight < 0.0) current_config_.quality_weight = 0.0;
        if (current_config_.quality_weight > 1.0) current_config_.quality_weight = 1.0;
        if (current_config_.time_weight < 0.0) current_config_.time_weight = 0.0;
        if (current_config_.time_weight > 1.0) current_config_.time_weight = 1.0;

        // Normalize weights
        double total = current_config_.quality_weight + current_config_.time_weight;
        if (total > 0.0) {
            current_config_.quality_weight /= total;
            current_config_.time_weight /= total;
        }

        sync_to_unified_config();
    }
}

AIOptimizationConfig AIConfigManager::create_optimized_config(const std::string& goal) const {
    AIOptimizationConfig config = current_config_;

    if (goal == "quality") {
        config.optimization_level = OptimizationLevel::ULTIMATE;
        config.adaptation_mode = AdaptationMode::CONSERVATIVE;
        config.quality_weight = 0.9;
        config.time_weight = 0.1;
        config.feature_detection_threshold = 0.2;
        config.safety_margin = 0.3;
    } else if (goal == "speed") {
        config.optimization_level = OptimizationLevel::BASIC;
        config.adaptation_mode = AdaptationMode::AGGRESSIVE;
        config.quality_weight = 0.2;
        config.time_weight = 0.8;
        config.feature_detection_threshold = 0.6;
        config.safety_margin = 0.1;
    } else if (goal == "balanced") {
        config.optimization_level = OptimizationLevel::ADVANCED;
        config.adaptation_mode = AdaptationMode::BALANCED;
        config.quality_weight = 0.6;
        config.time_weight = 0.4;
        config.feature_detection_threshold = 0.4;
        config.safety_margin = 0.2;
    } else if (goal == "resource_efficient") {
        config.optimization_level = OptimizationLevel::BASIC;
        config.adaptation_mode = AdaptationMode::CONSERVATIVE;
        config.enable_online_learning = false;
        config.enable_real_time_adaptation = false;
        config.quality_weight = 0.4;
        config.time_weight = 0.6;
    }

    return config;
}

void AIConfigManager::register_ai_config_metadata() {
    // This would register all configuration metadata with the unified config
    // For brevity, this is a simplified implementation
    config_metadata_["optimization_level"] = config::ConfigMetadata{
        "AI optimization level", AIConfigCategories::AI_OPTIMIZATION,
        static_cast<int>(OptimizationLevel::ADVANCED),
        static_cast<int>(OptimizationLevel::NONE), static_cast<int>(OptimizationLevel::ULTIMATE),
        {}, false, false, "", {}, "general", 1, false, false
    };

    config_metadata_["adaptation_mode"] = config::ConfigMetadata{
        "Real-time adaptation mode", AIConfigCategories::AI_OPTIMIZATION,
        static_cast<int>(AdaptationMode::BALANCED),
        static_cast<int>(AdaptationMode::PASSIVE), static_cast<int>(AdaptationMode::ULTIMATE),
        {}, false, false, "", {}, "general", 2, false, false
    };
}

// AIOptimizationConfig constructor implementation
AIOptimizationConfig::AIOptimizationConfig() {
    // Initialize with sensible defaults
    speed_params.min_speed_multiplier = 0.5;
    speed_params.max_speed_multiplier = 1.5;
    speed_params.acceleration_factor = 1.0;
    speed_params.deceleration_factor = 1.0;
    speed_params.quality_weight = 0.6;
    speed_params.time_weight = 0.4;

    max_memory_usage_mb = 1024;
    max_processing_threads = 4;
}

// Global initialization functions
void initialize_ai_config_system() {
    AIConfigManager::instance().initialize(config::UnifiedConfig::instance());
}

void shutdown_ai_config_system() {
    // Cleanup if needed
}

// AI config utilities implementation
namespace ai_config_utils {

std::string optimization_level_to_string(OptimizationLevel level) {
    switch (level) {
        case OptimizationLevel::NONE: return "None";
        case OptimizationLevel::BASIC: return "Basic";
        case OptimizationLevel::ADVANCED: return "Advanced";
        case OptimizationLevel::EXPERT: return "Expert";
        case OptimizationLevel::ULTIMATE: return "Ultimate";
        default: return "Unknown";
    }
}

OptimizationLevel string_to_optimization_level(const std::string& str) {
    if (str == "None" || str == "NONE") return OptimizationLevel::NONE;
    if (str == "Basic" || str == "BASIC") return OptimizationLevel::BASIC;
    if (str == "Advanced" || str == "ADVANCED") return OptimizationLevel::ADVANCED;
    if (str == "Expert" || str == "EXPERT") return OptimizationLevel::EXPERT;
    if (str == "Ultimate" || str == "ULTIMATE") return OptimizationLevel::ULTIMATE;
    return OptimizationLevel::ADVANCED; // Default
}

std::string adaptation_mode_to_string(AdaptationMode mode) {
    switch (mode) {
        case AdaptationMode::PASSIVE: return "Passive";
        case AdaptationMode::CONSERVATIVE: return "Conservative";
        case AdaptationMode::BALANCED: return "Balanced";
        case AdaptationMode::AGGRESSIVE: return "Aggressive";
        case AdaptationMode::ULTIMATE: return "Ultimate";
        default: return "Unknown";
    }
}

AdaptationMode string_to_adaptation_mode(const std::string& str) {
    if (str == "Passive" || str == "PASSIVE") return AdaptationMode::PASSIVE;
    if (str == "Conservative" || str == "CONSERVATIVE") return AdaptationMode::CONSERVATIVE;
    if (str == "Balanced" || str == "BALANCED") return AdaptationMode::BALANCED;
    if (str == "Aggressive" || str == "AGGRESSIVE") return AdaptationMode::AGGRESSIVE;
    if (str == "Ultimate" || str == "ULTIMATE") return AdaptationMode::ULTIMATE;
    return AdaptationMode::BALANCED; // Default
}

bool validate_ai_config_param(const std::string& category, const std::string& key,
                             const config::ConfigValue& value) {
    // Basic validation based on category and key
    try {
        if (category == AIConfigCategories::AI_OPTIMIZATION) {
            if (key == "optimization_level") {
                int level = std::get<int>(value);
                return level >= static_cast<int>(OptimizationLevel::NONE) &&
                       level <= static_cast<int>(OptimizationLevel::ULTIMATE);
            } else if (key == "adaptation_mode") {
                int mode = std::get<int>(value);
                return mode >= static_cast<int>(AdaptationMode::PASSIVE) &&
                       mode <= static_cast<int>(AdaptationMode::ULTIMATE);
            } else if (key == "enable_ai_optimization" || key == "enable_real_time_adaptation") {
                return std::holds_alternative<bool>(value);
            }
        } else if (category == AIConfigCategories::SPEED_ADAPTATION) {
            if (key == "quality_weight" || key == "time_weight" || key == "max_speed_reduction") {
                double val = std::get<double>(value);
                return val >= 0.0 && val <= 1.0;
            }
        }

        return true; // Default to valid for unknown parameters
    } catch (const std::exception&) {
        return false;
    }
}

std::optional<AIOptimizationConfig> get_recommended_config(const std::string& printer_profile) {
    // Simplified recommendation system
    if (printer_profile.find("bambu") != std::string::npos) {
        return ai_presets::FAST_PRODUCTION;
    } else if (printer_profile.find("prusa") != std::string::npos) {
        return ai_presets::HIGH_QUALITY;
    } else if (printer_profile.find("ender") != std::string::npos) {
        return ai_presets::BALANCED_QUALITY;
    }

    return ai_presets::BALANCED_QUALITY; // Default
}

double calculate_config_compatibility(const AIOptimizationConfig& config,
                                      const std::string& printer_profile) {
    // Simplified compatibility calculation
    double compatibility = 0.5; // Base compatibility

    // Adjust based on printer capabilities (simplified)
    if (printer_profile.find("bambu") != std::string::npos) {
        // Bambu printers can handle aggressive optimization
        if (config.adaptation_mode == AdaptationMode::AGGRESSIVE) {
            compatibility += 0.3;
        }
    } else if (printer_profile.find("ender") != std::string::npos) {
        // Ender printers benefit from conservative settings
        if (config.adaptation_mode == AdaptationMode::CONSERVATIVE) {
            compatibility += 0.3;
        }
    }

    return std::clamp(compatibility, 0.0, 1.0);
}

} // namespace ai_config_utils

} // namespace ai
} // namespace turbo_snail