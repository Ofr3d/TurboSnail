/**
 * @file config_types.hpp
 * @brief Core configuration types and data structures
 */

#ifndef CONFIG_TYPES_HPP
#define CONFIG_TYPES_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <optional>
#include <chrono>

namespace turbo_snail {
namespace config {

/**
 * @brief Configuration value type supporting multiple data types
 */
using ConfigValue = std::variant<
    bool,
    int,
    double,
    std::string,
    std::vector<bool>,
    std::vector<int>,
    std::vector<double>,
    std::vector<std::string>
>;

/**
 * @brief Configuration metadata and validation rules
 */
struct ConfigMetadata {
    std::string description;
    std::string category;
    ConfigValue default_value;
    ConfigValue min_value;
    ConfigValue max_value;
    std::vector<ConfigValue> allowed_values;
    bool read_only;
    bool requires_restart;
    std::string unit;
    std::vector<std::string> dependencies;
    std::string group;
    int display_order;
    bool advanced;
    bool experimental;

    ConfigMetadata() : read_only(false), requires_restart(false), display_order(0), advanced(false), experimental(false) {}
};

/**
 * @brief Validation levels
 */
enum class ValidationLevel {
    NONE,       // No validation
    BASIC,      // Basic type and range checking
    STRICT,     // Full validation including physics constraints
    PARANOID    // Maximum validation with cross-parameter checks
};

/**
 * @brief Validation result
 */
struct ValidationResult {
    bool is_valid;
    std::string error_message;
    std::string warning_message;
    std::vector<std::string> suggestions;
    double confidence_score;  // 0.0-1.0

    ValidationResult() : is_valid(true), confidence_score(1.0) {}
};

/**
 * @brief Configuration categories for organization
 */
enum class ConfigCategory {
    PRINT,       // Print settings (layer height, speed, etc.)
    MATERIAL,    // Material properties
    PRINTER,     // Printer capabilities
    QUALITY,     // Quality presets
    SUPPORT,      // Support generation
    COOLING,     // Cooling settings
    ADHESION,    // Bed adhesion
    ADVANCED,    // Advanced features
    UI,          // User interface
    SYSTEM       // System settings
};

/**
 * @brief Configuration version information
 */
struct ConfigVersion {
    int major;
    int minor;
    int patch;
    std::string build_date;
    std::string compatibility_version;

    ConfigVersion() : major(1), minor(0), patch(0) {}
    std::string to_string() const;
    bool is_compatible_with(const ConfigVersion& other) const;
};

/**
 * @brief Configuration transaction for undo/redo support
 */
struct ConfigTransaction {
    std::string id;
    std::string description;
    std::chrono::system_clock::time_point timestamp;
    std::unordered_map<std::string, ConfigValue> before_state;
    std::unordered_map<std::string, ConfigValue> after_state;
    bool is_committed;

    ConfigTransaction() : is_committed(false) {}
};

/**
 * @brief Configuration change event
 */
struct ConfigChangeEvent {
    std::string key;
    ConfigValue old_value;
    ConfigValue new_value;
    std::string category;
    std::chrono::system_clock::time_point timestamp;
    std::string transaction_id;
    bool is_undo;
    bool is_redo;

    ConfigChangeEvent() : is_undo(false), is_redo(false) {}
};

/**
 * @brief Configuration statistics and usage data
 */
struct ConfigStats {
    size_t total_keys;
    size_t modified_keys;
    size_t validation_errors;
    size_t auto_saves;
    size_t manual_saves;
    std::chrono::system_clock::time_point last_modified;
    std::chrono::system_clock::time_point last_validated;
    std::unordered_map<std::string, size_t> access_counts;

    ConfigStats() : total_keys(0), modified_keys(0), validation_errors(0),
                   auto_saves(0), manual_saves(0) {}
};

/**
 * @brief Type conversion utilities
 */
namespace config_utils {

    // Convert ConfigValue to specific type
    template<typename T>
    T config_value_to(const ConfigValue& value);

    // Convert specific type to ConfigValue
    template<typename T>
    ConfigValue config_value_from(const T& value);

    // Check if ConfigValue can be converted to type
    template<typename T>
    bool can_convert_config_value(const ConfigValue& value);

    // Get string representation of ConfigValue
    std::string config_value_to_string(const ConfigValue& value);

    // Parse ConfigValue from string
    std::optional<ConfigValue> config_value_from_string(const std::string& str, const std::string& type_hint);

    // Compare two ConfigValues
    bool config_values_equal(const ConfigValue& a, const ConfigValue& b);

    // Check if ConfigValue is within range
    bool is_config_value_in_range(const ConfigValue& value, const ConfigValue& min, const ConfigValue& max);

    // Validate ConfigValue against allowed values
    bool is_config_value_allowed(const ConfigValue& value, const std::vector<ConfigValue>& allowed_values);

} // namespace config_utils

/**
 * @brief Configuration constants
 */
namespace config_constants {
    constexpr const char* DEFAULT_CONFIG_FILE = "turbo_snail_config.json";
    constexpr const char* BACKUP_CONFIG_FILE = "turbo_snail_config_backup.json";
    constexpr const char* CONFIG_VERSION = "1.0.0";
    constexpr const char* CONFIG_DIR = "config";
    constexpr const char* PRESETS_DIR = "presets";
    constexpr const char* PROFILES_DIR = "profiles";
    constexpr int MAX_UNDO_STACK_SIZE = 50;
    constexpr int MAX_REDO_STACK_SIZE = 50;
    constexpr std::chrono::seconds DEFAULT_AUTO_SAVE_INTERVAL{300}; // 5 minutes
    constexpr ValidationLevel DEFAULT_VALIDATION_LEVEL = ValidationLevel::STRICT;
}

/**
 * @brief Stream operators for ConfigValue
 */
std::ostream& operator<<(std::ostream& os, const ConfigValue& value);
std::istream& operator>>(std::istream& is, ConfigValue& value);

/**
 * @brief Hash function for ConfigValue
 */
struct ConfigValueHash {
    size_t operator()(const ConfigValue& value) const;
};

/**
 * @brief Equality comparison for ConfigValue
 */
bool operator==(const ConfigValue& a, const ConfigValue& b);
bool operator!=(const ConfigValue& a, const ConfigValue& b);

} // namespace config
} // namespace turbo_snail

#endif // CONFIG_TYPES_HPP