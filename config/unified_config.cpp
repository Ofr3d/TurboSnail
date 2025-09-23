/**
 * @file unified_config.cpp
 * @brief Implementation of the unified configuration system
 */

#include "unified_config.hpp"
#include "config_types.hpp"
#include "config_validator.hpp"
#include "profile_manager.hpp"
#include "settings_persistence_manager.hpp"
#include "gcode/print_config.hpp"
#include "materials/material_profile.hpp"
#include "printers/printer_profile.hpp"
#include "presets/quality_preset.hpp"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <thread>
#include <mutex>

namespace turbo_snail {
namespace config {

// Singleton instance
UnifiedConfig& UnifiedConfig::instance() {
    static UnifiedConfig instance;
    return instance;
}

UnifiedConfig::UnifiedConfig()
    : validator_(std::make_unique<ConfigValidator>())
    , profile_manager_(std::make_unique<ProfileManager>())
    , persistence_manager_(std::make_unique<SettingsPersistenceManager>())
    , notifier_(std::make_unique<ConfigNotifier>())
    , current_transaction_(nullptr)
    , auto_save_enabled_(true)
    , auto_save_interval_(config_constants::DEFAULT_AUTO_SAVE_INTERVAL)
    , validation_enabled_(true)
    , validation_level_(config_constants::DEFAULT_VALIDATION_LEVEL)
    , config_version_(config_constants::CONFIG_VERSION) {

    // Initialize the persistence manager first
    persistence_manager_->initialize();

    initialize_defaults();
    initialize_metadata();
    load_builtin_presets();
    setup_validation_rules();
    categorize_configuration();

    // Try to load existing configuration
    if (!auto_load()) {
        // If loading fails, save defaults
        save_to_file(get_config_file_path().string());
    }
}

UnifiedConfig::~UnifiedConfig() {
    // Final auto-save before destruction
    if (auto_save_enabled_) {
        save_to_file(get_config_file_path().string());
    }

    // Shutdown the persistence manager
    if (persistence_manager_) {
        persistence_manager_->shutdown();
    }
}

void UnifiedConfig::initialize_defaults() {
    // Print settings
    set_category(Categories::PRINT, "layer_height", 0.2);
    set_category(Categories::PRINT, "first_layer_height", 0.3);
    set_category(Categories::PRINT, "line_width", 0.4);
    set_category(Categories::PRINT, "nozzle_diameter", 0.4);
    set_category(Categories::PRINT, "perimeter_count", 2);
    set_category(Categories::PRINT, "infill_density", 0.15);
    set_category(Categories::PRINT, "infill_pattern", std::string("grid"));
    set_category(Categories::PRINT, "print_speed", 50.0);
    set_category(Categories::PRINT, "travel_speed", 150.0);
    set_category(Categories::PRINT, "first_layer_speed", 25.0);
    set_category(Categories::PRINT, "outer_perimeter_speed", 30.0);
    set_category(Categories::PRINT, "inner_perimeter_speed", 45.0);

    // Temperature settings
    set_category(Categories::PRINT, "nozzle_temperature", 210.0);
    set_category(Categories::PRINT, "bed_temperature", 60.0);
    set_category(Categories::PRINT, "chamber_temperature", 0.0);

    // Material settings
    set_category(Categories::MATERIAL, "material_type", std::string("PLA"));
    set_category(Categories::MATERIAL, "material_name", std::string("PLA Standard"));
    set_category(Categories::MATERIAL, "filament_diameter", 1.75);
    set_category(Categories::MATERIAL, "flow_rate", 1.0);

    // Printer settings
    set_category(Categories::PRINTER, "printer_name", std::string("Generic FDM"));
    set_category(Categories::PRINTER, "printer_model", std::string("Generic"));
    set_category(Categories::PRINTER, "nozzle_diameter", 0.4);
    set_category(Categories::PRINTER, "build_volume_x", 220.0);
    set_category(Categories::PRINTER, "build_volume_y", 220.0);
    set_category(Categories::PRINTER, "build_volume_z", 250.0);

    // Quality presets
    set_category(Categories::QUALITY, "quality_preset", std::string("Standard"));
    set_category(Categories::QUALITY, "resolution", 0.01);
    set_category(Categories::QUALITY, "adaptive_layer_heights", false);

    // Support settings
    set_category(Categories::SUPPORT, "enable_support", false);
    set_category(Categories::SUPPORT, "support_overhang_threshold", 45.0);
    set_category(Categories::SUPPORT, "support_density", 0.15);
    set_category(Categories::SUPPORT, "support_pattern", std::string("grid"));
    set_category(Categories::SUPPORT, "support_distance", 0.2);

    // Cooling settings
    set_category(Categories::COOLING, "enable_cooling", true);
    set_category(Categories::COOLING, "fan_speed", 100.0);
    set_category(Categories::COOLING, "min_fan_speed", 35.0);
    set_category(Categories::COOLING, "min_layer_time", 10.0);
    set_category(Categories::COOLING, "cooling_start_layer", 2);

    // Adhesion settings
    set_category(Categories::ADHESION, "bed_adhesion_type", std::string("skirt"));
    set_category(Categories::ADHESION, "skirt_line_count", 2);
    set_category(Categories::ADHESION, "skirt_distance", 6.0);
    set_category(Categories::ADHESION, "brim_width", 8.0);

    // Advanced settings
    set_category(Categories::ADVANCED, "enable_ai_optimization", false);
    set_category(Categories::ADVANCED, "enable_smart_width_distribution", true);
    set_category(Categories::ADVANCED, "enable_intelligent_toolpath", true);
    set_category(Categories::ADVANCED, "enable_critical_zone_enhancement", true);

    // Retraction settings
    set_category(Categories::ADVANCED, "retraction_distance", 2.0);
    set_category(Categories::ADVANCED, "retraction_speed", 40.0);
    set_category(Categories::ADVANCED, "retraction_lift", 0.0);

    // UI settings
    set_category(Categories::UI, "theme", std::string("default"));
    set_category(Categories::UI, "window_width", 1200);
    set_category(Categories::UI, "window_height", 800);
    set_category(Categories::UI, "sidebar_width", 300);
    set_category(Categories::UI, "auto_save_ui_state", true);

    // System settings
    set_category(Categories::SYSTEM, "log_level", std::string("info"));
    set_category(Categories::SYSTEM, "max_log_files", 10);
    set_category(Categories::SYSTEM, "enable_telemetry", false);
    set_category(Categories::SYSTEM, "check_for_updates", true);

    // Initialize profile selections
    set_category(Categories::SYSTEM, "selected_quality_preset", std::string("Standard"));
    set_category(Categories::SYSTEM, "selected_material_profile", std::string("PLA Standard"));
    set_category(Categories::SYSTEM, "selected_printer_profile", std::string("Generic FDM"));
}

void UnifiedConfig::initialize_metadata() {
    // Print settings metadata
    config_metadata_["print.layer_height"] = ConfigMetadata{
        "Height of each layer in millimeters",
        Categories::PRINT,
        0.2, 0.05, 0.6, {}, false, false, "mm", {"print.nozzle_diameter"}, "Layer Settings", 1, false, false
    };

    config_metadata_["print.nozzle_temperature"] = ConfigMetadata{
        "Nozzle temperature in degrees Celsius",
        Categories::PRINT,
        210.0, 180.0, 300.0, {}, false, false, "°C", {"material.material_type"}, "Temperature Settings", 2, false, false
    };

    config_metadata_["print.bed_temperature"] = ConfigMetadata{
        "Bed temperature in degrees Celsius",
        Categories::PRINT,
        60.0, 0.0, 120.0, {}, false, false, "°C", {"material.material_type"}, "Temperature Settings", 3, false, false
    };

    config_metadata_["print.print_speed"] = ConfigMetadata{
        "General print speed in millimeters per second",
        Categories::PRINT,
        50.0, 10.0, 150.0, {}, false, false, "mm/s", {}, "Speed Settings", 4, false, false
    };

    config_metadata_["print.infill_density"] = ConfigMetadata{
        "Density of infill as a percentage (0-1)",
        Categories::PRINT,
        0.15, 0.0, 1.0, {}, false, false, "%", {}, "Infill Settings", 5, false, false
    };

    // Material metadata
    config_metadata_["material.material_type"] = ConfigMetadata{
        "Type of printing material",
        Categories::MATERIAL,
        std::string("PLA"), {}, {}, {std::string("PLA"), std::string("ABS"), std::string("PETG"), std::string("TPU")}, false, false, "", {}, "Material Settings", 1, false, false
    };

    // Printer metadata
    config_metadata_["printer.nozzle_diameter"] = ConfigMetadata{
        "Diameter of the printer nozzle in millimeters",
        Categories::PRINTER,
        0.4, 0.1, 1.2, {}, false, false, "mm", {}, "Printer Settings", 1, false, false
    };

    // Advanced metadata
    config_metadata_["advanced.enable_ai_optimization"] = ConfigMetadata{
        "Enable AI-powered print optimization",
        Categories::ADVANCED,
        false, {}, {}, {}, false, false, "", {}, "AI Features", 1, true, true
    };
}

void UnifiedConfig::load_builtin_presets() {
    if (profile_manager_) {
        profile_manager_->initialize_builtin_profiles();
    }
}

void UnifiedConfig::setup_validation_rules() {
    if (validator_) {
        validator_->initialize_builtin_rules();
        validator_->initialize_printing_rules();
        validator_->initialize_physics_rules();
        validator_->initialize_safety_rules();
    }
}

void UnifiedConfig::categorize_configuration() {
    // Ensure all configuration keys have proper categories
    for (auto& [key, value] : config_values_) {
        if (config_metadata_.find(key) == config_metadata_.end()) {
            // Assign default metadata
            config_metadata_[key] = ConfigMetadata{
                "User-defined setting",
                Categories::ADVANCED,
                value, {}, {}, {}, false, false, "", {}, "User Settings", 999, true, false
            };
        }
    }
}

// Public interface implementation
bool UnifiedConfig::has(const std::string& key) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    return config_values_.find(key) != config_values_.end();
}

void UnifiedConfig::remove(const std::string& key) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = config_values_.find(key);
    if (it != config_values_.end()) {
        ConfigValue old_value = it->second;
        config_values_.erase(it);
        on_value_changed(key, old_value, ConfigValue());
    }
}

void UnifiedConfig::clear() {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    config_values_.clear();
    initialize_defaults();
}

// Profile management implementation
bool UnifiedConfig::apply_quality_preset(const std::string& preset_name) {
    if (!profile_manager_) return false;

    auto preset = profile_manager_->load_quality_preset(preset_name);
    if (!preset) return false;

    // Convert preset to config values and apply
    // This is a simplified implementation - in practice you'd need more sophisticated conversion
    set_category(Categories::QUALITY, "quality_preset", preset_name);
    set_category(Categories::PRINT, "layer_height", preset->layer_height);
    set_category(Categories::PRINT, "print_speed", preset->print_speed);

    return true;
}

bool UnifiedConfig::apply_material_profile(const std::string& profile_name) {
    if (!profile_manager_) return false;

    auto profile = profile_manager_->load_material_profile(profile_name);
    if (!profile) return false;

    // Apply material settings
    set_category(Categories::MATERIAL, "material_name", profile_name);
    set_category(Categories::PRINT, "nozzle_temperature", profile->thermal.nozzle_temperature);
    set_category(Categories::PRINT, "bed_temperature", profile->thermal.bed_temperature);

    return true;
}

bool UnifiedConfig::apply_printer_profile(const std::string& profile_name) {
    if (!profile_manager_) return false;

    auto profile = profile_manager_->load_printer_profile(profile_name);
    if (!profile) return false;

    // Apply printer settings
    set_category(Categories::PRINTER, "printer_name", profile_name);
    set_category(Categories::PRINTER, "nozzle_diameter", profile->extruders[0].nozzle_diameter);
    set_category(Categories::PRINTER, "build_volume_x", profile->build_volume_x);
    set_category(Categories::PRINTER, "build_volume_y", profile->build_volume_y);
    set_category(Categories::PRINTER, "build_volume_z", profile->build_volume_z);

    return true;
}

std::vector<std::string> UnifiedConfig::get_available_quality_presets() const {
    if (!profile_manager_) return {};
    auto profiles = profile_manager_->get_profiles_by_type(ProfileType::QUALITY);
    std::vector<std::string> names;
    for (const auto& profile : profiles) {
        names.push_back(profile.name);
    }
    return names;
}

std::vector<std::string> UnifiedConfig::get_available_material_profiles() const {
    if (!profile_manager_) return {};
    auto profiles = profile_manager_->get_profiles_by_type(ProfileType::MATERIAL);
    std::vector<std::string> names;
    for (const auto& profile : profiles) {
        names.push_back(profile.name);
    }
    return names;
}

std::vector<std::string> UnifiedConfig::get_available_printer_profiles() const {
    if (!profile_manager_) return {};
    auto profiles = profile_manager_->get_profiles_by_type(ProfileType::PRINTER);
    std::vector<std::string> names;
    for (const auto& profile : profiles) {
        names.push_back(profile.name);
    }
    return names;
}

// Validation implementation
bool UnifiedConfig::validate() const {
    if (!validator_ || !validation_enabled_) return true;

    return validator_->is_valid(config_values_);
}

std::vector<std::string> UnifiedConfig::get_validation_errors() const {
    std::vector<std::string> errors;

    if (!validator_ || !validation_enabled_) return errors;

    auto results = validator_->validate_all(config_values_);
    for (const auto& result : results) {
        if (!result.is_valid) {
            errors.push_back(result.error_message);
        }
    }

    return errors;
}

bool UnifiedConfig::is_valid() const {
    return validate();
}

void UnifiedConfig::reset_to_defaults() {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);
    config_values_.clear();
    initialize_defaults();
}

// Persistence implementation
bool UnifiedConfig::save_to_file(const std::string& filepath) const {
    if (!persistence_manager_) return false;

    auto result = persistence_manager_->save_settings(config_values_, filepath);
    if (result.success) {
        last_save_time_ = std::chrono::system_clock::now();
        return true;
    }
    return false;
}

bool UnifiedConfig::load_from_file(const std::string& filepath) {
    if (!persistence_manager_) return false;

    auto result = persistence_manager_->load_settings(config_values_, filepath);
    if (result.success) {
        last_save_time_ = std::chrono::system_clock::now();
        return true;
    }
    return false;
}

bool UnifiedConfig::auto_save() const {
    if (!auto_save_enabled_) return false;

    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_save_time_);

    if (elapsed >= auto_save_interval_) {
        return const_cast<UnifiedConfig*>(this)->save_to_file(get_config_file_path().string());
    }

    return false;
}

bool UnifiedConfig::auto_load() {
    auto config_file = get_config_file_path();
    if (std::filesystem::exists(config_file)) {
        return load_from_file(config_file.string());
    }
    return false;
}

// Versioning and migration implementation
std::string UnifiedConfig::get_version() const {
    return config_version_;
}

bool UnifiedConfig::migrate_from_version(const std::string& from_version) {
    // Simple migration logic - in practice this would be more sophisticated
    if (from_version == "1.0.0") {
        // Already at current version
        return true;
    }

    // Add migration logic for older versions here
    return false;
}

void UnifiedConfig::backup_config() const {
    if (persistence_manager_) {
        persistence_manager_->create_backup(get_config_file_path());
    }
}

bool UnifiedConfig::restore_from_backup() {
    if (!persistence_manager_) return false;

    auto backups = persistence_manager_->get_available_backups();
    if (!backups.empty()) {
        auto result = persistence_manager_->restore_backup(backups.back(), get_config_file_path());
        return result.success;
    }
    return false;
}

// Helper methods implementation
std::string UnifiedConfig::get_full_key(const std::string& category, const std::string& key) const {
    return category + "." + key;
}

void UnifiedConfig::validate_value(const std::string& key, const ConfigValue& value) const {
    if (validator_ && validation_enabled_) {
        auto result = validator_->validate_value(key, value);
        if (!result.is_valid) {
            throw std::runtime_error("Validation failed for " + key + ": " + result.error_message);
        }
    }
}

void UnifiedConfig::on_value_changed(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value) {
    // Notify listeners
    if (notifier_) {
        notifier_->notify_change(key, old_value, new_value);
    }

    // Update auto-save system if enabled
    if (auto_save_enabled_ && persistence_manager_) {
        persistence_manager_->update_settings_for_auto_save(config_values_);
    }

    // Auto-save if enabled
    if (auto_save_enabled_) {
        auto_save();
    }

    // Update transaction if active
    if (current_transaction_) {
        current_transaction_->after_state[key] = new_value;
    }
}

void UnifiedConfig::save_transaction_state() {
    if (current_transaction_) {
        current_transaction_->saved_state = config_values_;
    }
}

void UnifiedConfig::restore_transaction_state(const Transaction& transaction) {
    config_values_ = transaction.saved_state;
}

// Runtime configuration methods
void UnifiedConfig::enable_auto_save(bool enable) {
    auto_save_enabled_ = enable;
    if (persistence_manager_) {
        persistence_manager_->enable_auto_save(enable);
    }
}

void UnifiedConfig::set_auto_save_interval(std::chrono::seconds interval) {
    auto_save_interval_ = interval;
    if (persistence_manager_) {
        persistence_manager_->set_auto_save_interval(interval);
    }
}

std::string UnifiedConfig::get_category_for_key(const std::string& key) const {
    auto dot_pos = key.find('.');
    if (dot_pos != std::string::npos) {
        return key.substr(0, dot_pos);
    }
    return Categories::ADVANCED; // Default category
}

// File system helper methods
std::filesystem::path UnifiedConfig::get_config_directory() const {
    auto user_path = std::filesystem::path(persistence_utils::get_user_config_path());
    return user_path / config_constants::CONFIG_DIR;
}

std::filesystem::path UnifiedConfig::get_config_file_path() const {
    return get_config_directory() / config_constants::DEFAULT_CONFIG_FILE;
}

std::filesystem::path UnifiedConfig::get_backup_file_path() const {
    return get_config_directory() / config_constants::BACKUP_CONFIG_FILE;
}

// Configuration management functions
void initialize_unified_config() {
    // Initialize the singleton instance
    UnifiedConfig::instance();
}

void shutdown_unified_config() {
    // The singleton will be automatically destroyed
    // Any additional cleanup can be done here
}

} // namespace config
} // namespace turbo_snail