/**
 * @file unified_config.hpp
 * @brief Unified configuration system for TurboSnail
 *
 * Provides a single, consistent configuration management system with:
 * - Type-safe configuration access
 * - Centralized validation and defaults
 * - Profile management (quality, material, printer)
 * - Settings persistence and migration
 * - Runtime configuration updates
 */

#ifndef UNIFIED_CONFIG_HPP
#define UNIFIED_CONFIG_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <variant>
#include <optional>
#include <filesystem>
#include <chrono>

#include "config_types.hpp"
#include "config_validator.hpp"
#include "profile_manager.hpp"
#include "settings_persistence_manager.hpp"

namespace turbo_snail {
namespace config {

/**
 * @brief Configuration change notification system
 */
class ConfigNotifier {
public:
    using ChangeCallback = std::function<void(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value)>;

    void register_callback(const std::string& key, ChangeCallback callback);
    void unregister_callback(const std::string& key, ChangeCallback callback);
    void notify_change(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value);

private:
    std::unordered_map<std::string, std::vector<ChangeCallback>> callbacks_;
};

/**
 * @brief Main unified configuration manager
 *
 * Centralizes all configuration access with type safety, validation,
 * and automatic persistence. Replaces fragmented configuration systems.
 */
class UnifiedConfig {
public:
    static UnifiedConfig& instance();

    // Configuration access methods
    template<typename T>
    T get(const std::string& key, const T& default_value = T{}) const;

    template<typename T>
    void set(const std::string& key, const T& value);

    template<typename T>
    std::optional<T> try_get(const std::string& key) const;

    bool has(const std::string& key) const;
    void remove(const std::string& key);
    void clear();

    // Configuration categories
    struct Categories {
        static constexpr const char* PRINT = "print";
        static constexpr const char* MATERIAL = "material";
        static constexpr const char* PRINTER = "printer";
        static constexpr const char* QUALITY = "quality";
        static constexpr const char* SUPPORT = "support";
        static constexpr const char* COOLING = "cooling";
        static constexpr const char* ADHESION = "adhesion";
        static constexpr const char* ADVANCED = "advanced";
        static constexpr const char* UI = "ui";
        static constexpr const char* SYSTEM = "system";
    };

    // Configuration access with category
    template<typename T>
    T get_category(const std::string& category, const std::string& key, const T& default_value = T{}) const;

    template<typename T>
    void set_category(const std::string& category, const std::string& key, const T& value);

    // Profile management
    bool apply_quality_preset(const std::string& preset_name);
    bool apply_material_profile(const std::string& profile_name);
    bool apply_printer_profile(const std::string& profile_name);

    std::vector<std::string> get_available_quality_presets() const;
    std::vector<std::string> get_available_material_profiles() const;
    std::vector<std::string> get_available_printer_profiles() const;

    // Validation and state
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
    bool is_valid() const;
    void reset_to_defaults();

    // Persistence
    bool save_to_file(const std::string& filepath) const;
    bool load_from_file(const std::string& filepath);
    bool auto_save() const;
    bool auto_load();

    // Configuration versioning and migration
    std::string get_version() const;
    bool migrate_from_version(const std::string& from_version);
    void backup_config() const;
    bool restore_from_backup();

    // Change tracking and undo/redo
    void begin_transaction(const std::string& description);
    void commit_transaction();
    void rollback_transaction();
    bool undo();
    bool redo();
    std::vector<std::string> get_undo_history() const;
    std::vector<std::string> get_redo_history() const;

    // Configuration export/import
    bool export_to_orcaslicer(const std::string& filepath) const;
    bool import_from_orcaslicer(const std::string& filepath);
    bool export_to_json(const std::string& filepath) const;
    bool import_from_json(const std::string& filepath);

    // Runtime configuration
    void enable_auto_save(bool enable);
    void set_auto_save_interval(std::chrono::seconds interval);
    void enable_validation(bool enable);
    void set_validation_level(ValidationLevel level);

    // Configuration metadata
    std::vector<std::string> get_all_keys() const;
    std::vector<std::string> get_keys_in_category(const std::string& category) const;
    std::string get_description(const std::string& key) const;
    ConfigMetadata get_metadata(const std::string& key) const;

    // Notification system
    using ConfigChangeCallback = std::function<void(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value)>;
    void register_change_callback(ConfigChangeCallback callback);
    void unregister_change_callback(ConfigChangeCallback callback);

    // Configuration optimization
    void optimize_for_performance();
    void optimize_for_quality();
    void optimize_for_strength();
    void optimize_for_speed();

    // Configuration diagnostics
    void print_config_summary() const;
    std::string generate_config_report() const;
    void log_usage_statistics() const;

    // Configuration comparison
    std::vector<std::string> compare_with_defaults() const;
    std::vector<std::string> compare_with_file(const std::string& filepath) const;
    std::vector<std::string> find_incompatible_settings() const;

private:
    UnifiedConfig();
    ~UnifiedConfig();

    // Core configuration storage
    std::unordered_map<std::string, ConfigValue> config_values_;
    std::unordered_map<std::string, ConfigMetadata> config_metadata_;

    // Subsystems
    std::unique_ptr<ConfigValidator> validator_;
    std::unique_ptr<ProfileManager> profile_manager_;
    std::unique_ptr<SettingsPersistenceManager> persistence_manager_;
    std::unique_ptr<ConfigNotifier> notifier_;

    // Transaction management
    struct Transaction {
        std::string description;
        std::unordered_map<std::string, ConfigValue> saved_state;
        std::chrono::system_clock::time_point timestamp;
    };
    std::vector<Transaction> undo_stack_;
    std::vector<Transaction> redo_stack_;
    Transaction* current_transaction_;

    // Configuration state
    bool auto_save_enabled_;
    std::chrono::seconds auto_save_interval_;
    bool validation_enabled_;
    ValidationLevel validation_level_;
    std::string config_version_;
    mutable std::chrono::system_clock::time_point last_save_time_;

    // Internal methods
    void initialize_defaults();
    void initialize_metadata();
    void load_builtin_presets();
    void setup_validation_rules();

    // Helper methods
    std::string get_full_key(const std::string& category, const std::string& key) const;
    void validate_value(const std::string& key, const ConfigValue& value) const;
    void on_value_changed(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value);
    void save_transaction_state();
    void restore_transaction_state(const Transaction& transaction);

    // Configuration categories management
    void categorize_configuration();
    std::string get_category_for_key(const std::string& key) const;

    // Performance optimization
    void cleanup_unused_metadata();
    void compact_storage();

    // File operations
    std::filesystem::path get_config_directory() const;
    std::filesystem::path get_config_file_path() const;
    std::filesystem::path get_backup_file_path() const;

    // Thread safety
    mutable std::recursive_mutex config_mutex_;
};

// Template implementations
template<typename T>
T UnifiedConfig::get(const std::string& key, const T& default_value) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = config_values_.find(key);
    if (it == config_values_.end()) {
        return default_value;
    }

    try {
        return std::get<T>(it->second);
    } catch (const std::bad_variant_access&) {
        // Type mismatch, try to convert
        return config_value_to<T>(it->second);
    }
}

template<typename T>
void UnifiedConfig::set(const std::string& key, const T& value) {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    ConfigValue new_value = value;
    validate_value(key, new_value);

    ConfigValue old_value = config_values_[key];
    config_values_[key] = new_value;

    on_value_changed(key, old_value, new_value);
}

template<typename T>
std::optional<T> UnifiedConfig::try_get(const std::string& key) const {
    std::lock_guard<std::recursive_mutex> lock(config_mutex_);

    auto it = config_values_.find(key);
    if (it == config_values_.end()) {
        return std::nullopt;
    }

    try {
        return std::get<T>(it->second);
    } catch (const std::bad_variant_access&) {
        // Type mismatch, try to convert
        return config_value_to<T>(it->second);
    }
}

template<typename T>
T UnifiedConfig::get_category(const std::string& category, const std::string& key, const T& default_value) const {
    return get<T>(get_full_key(category, key), default_value);
}

template<typename T>
void UnifiedConfig::set_category(const std::string& category, const std::string& key, const T& value) {
    set<T>(get_full_key(category, key), value);
}

/**
 * @brief Configuration convenience macros
 */
#define CONFIG_GET(category, key, default) turbo_snail::config::UnifiedConfig::instance().get_category<category>(#category, #key, default)
#define CONFIG_SET(category, key, value) turbo_snail::config::UnifiedConfig::instance().set_category<category>(#category, #key, value)
#define CONFIG_HAS(category, key) turbo_snail::config::UnifiedConfig::instance().has(turbo_snail::config::UnifiedConfig::instance().get_full_key(#category, #key))

/**
 * @brief Configuration initialization
 */
void initialize_unified_config();
void shutdown_unified_config();

} // namespace config
} // namespace turbo_snail

#endif // UNIFIED_CONFIG_HPP