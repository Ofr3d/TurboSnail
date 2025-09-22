/**
 * @file macro_system.hpp
 * @brief Comprehensive macro system for customizable G-code generation
 * 
 * Provides pre-printing, during-printing, and post-printing macro support
 * with per-printer customization and variable substitution.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <functional>

namespace turbo_snail::config {

/**
 * @brief Macro execution points during print process
 */
enum class MacroType {
    // Pre-printing macros
    BEFORE_PRINT_START,     // Before any initialization
    AFTER_STARTUP,          // After printer startup/homing
    AFTER_HEATING,          // After temperatures reached
    BEFORE_PRIME,           // Before nozzle priming
    AFTER_PRIME,            // After nozzle priming
    
    // During-printing macros  
    BEFORE_LAYER,           // Before each layer starts
    AFTER_LAYER,            // After each layer completes
    ON_LAYER_CHANGE,        // During layer transitions
    BEFORE_PERIMETER,       // Before printing perimeters
    AFTER_PERIMETER,        // After printing perimeters
    BEFORE_INFILL,          // Before printing infill
    AFTER_INFILL,           // After printing infill
    BEFORE_SUPPORT,         // Before printing supports
    AFTER_SUPPORT,          // After printing supports
    
    // Event-based macros
    ON_PAUSE,               // When print is paused
    ON_RESUME,              // When print is resumed
    ON_FILAMENT_CHANGE,     // During filament changes
    ON_TOOL_CHANGE,         // During tool/extruder changes
    ON_ERROR,               // When errors occur
    ON_CANCEL,              // When print is cancelled
    
    // Post-printing macros
    BEFORE_END,             // Before end sequence starts
    AFTER_RETRACT,          // After final retraction
    BEFORE_COOLING,         // Before heaters turn off
    AFTER_COOLING,          // After heaters turn off
    BEFORE_MOVE_AWAY,       // Before moving to park position
    AFTER_PRINT_COMPLETE    // After everything is done
};

/**
 * @brief Individual macro definition with metadata
 */
struct Macro {
    MacroType type;
    std::string name;                    // Human-readable name
    std::string description;             // What this macro does
    std::string gcode;                   // G-code content with variables
    bool enabled = true;                 // Whether to execute this macro
    int priority = 0;                    // Execution order (higher = later)
    std::vector<std::string> variables;  // Required variables for substitution
    
    // Conditional execution
    std::string condition;               // Optional condition (e.g., "layer_index > 0")
    std::string printer_type_filter;     // Only run on specific printer types
    std::string material_filter;         // Only run with specific materials
};

/**
 * @brief Complete macro collection for a printer profile
 */
struct MacroProfile {
    std::string printer_name;            // Associated printer profile name
    std::string version = "1.0";         // Macro profile version
    std::string created_by = "system";   // Who created this profile
    std::string last_modified;          // Last modification date
    
    std::vector<Macro> macros;           // All macros for this printer
    std::map<MacroType, std::vector<size_t>> macro_indices; // Fast lookup by type
    
    // Default settings
    bool enable_layer_notifications = false;  // Add layer change notifications
    bool enable_time_estimates = true;        // Add time estimation comments
    bool enable_error_recovery = true;        // Add error recovery macros
    bool enable_advanced_features = false;    // Enable experimental macros
};

/**
 * @brief Variable substitution context for macro execution
 */
struct MacroContext {
    // Print state variables
    size_t layer_index = 0;
    size_t total_layers = 0;
    double layer_height = 0.0;
    double current_z = 0.0;
    double progress_percentage = 0.0;
    
    // Printer settings
    double nozzle_temperature = 0.0;
    double bed_temperature = 0.0;
    double print_speed = 0.0;
    std::string material_type;
    std::string printer_name;
    
    // Current position
    double current_x = 0.0;
    double current_y = 0.0;
    double current_z_pos = 0.0;
    double current_e = 0.0;
    
    // Print statistics
    double estimated_time = 0.0;
    double filament_used = 0.0;
    size_t total_moves = 0;
    
    // Build volume limits
    double max_x = 200.0;
    double max_y = 200.0;
    double max_z = 200.0;
    
    // Custom user variables
    std::map<std::string, std::string> custom_variables;
};

/**
 * @brief Manages macro profiles and execution
 */
class MacroManager {
public:
    MacroManager();
    ~MacroManager() = default;
    
    // Profile management
    bool load_macro_profile(const std::string& printer_name);
    bool save_macro_profile(const MacroProfile& profile);
    MacroProfile get_macro_profile(const std::string& printer_name) const;
    std::vector<std::string> get_available_profiles() const;
    
    // Macro execution
    std::string execute_macros(MacroType type, const MacroContext& context) const;
    std::vector<std::string> get_macros_for_type(MacroType type, const std::string& printer_name) const;
    
    // Macro customization
    bool add_custom_macro(const std::string& printer_name, const Macro& macro);
    bool update_macro(const std::string& printer_name, const std::string& macro_name, const Macro& updated_macro);
    bool remove_macro(const std::string& printer_name, const std::string& macro_name);
    bool enable_macro(const std::string& printer_name, const std::string& macro_name, bool enabled);
    
    // Variable substitution
    std::string substitute_variables(const std::string& gcode, const MacroContext& context) const;
    std::vector<std::string> extract_variables(const std::string& gcode) const;
    bool validate_macro_variables(const Macro& macro, const MacroContext& context, std::string& error) const;
    
    // Template management
    void initialize_default_profiles();
    MacroProfile create_default_profile(const std::string& printer_name, const std::string& printer_type) const;
    
    // Validation
    bool validate_macro_profile(const MacroProfile& profile, std::string& error_message) const;
    bool validate_gcode_syntax(const std::string& gcode, std::string& error_message) const;
    
private:
    std::map<std::string, MacroProfile> profiles_;  // printer_name -> profile
    std::map<std::string, std::string> printer_type_mapping_; // printer_name -> type
    
    // Helper methods
    void create_prusa_profile();
    void create_creality_profile();
    void create_bambu_profile();
    void create_voron_profile();
    void create_generic_profile();
    void add_common_macros(MacroProfile& profile) const;
    
    MacroProfile load_profile_from_file(const std::string& filename) const;
    bool save_profile_to_file(const MacroProfile& profile, const std::string& filename) const;
    
    std::string get_profile_filename(const std::string& printer_name) const;
    std::string evaluate_condition(const std::string& condition, const MacroContext& context) const;
};

/**
 * @brief Utility functions for macro system
 */
namespace macro_utils {
    std::string macro_type_to_string(MacroType type);
    MacroType string_to_macro_type(const std::string& type_str);
    
    std::string format_time_estimate(double seconds);
    std::string format_layer_info(size_t current, size_t total, double height);
    std::string format_progress(double percentage);
    
    bool is_conditional_macro(const Macro& macro);
    bool should_execute_macro(const Macro& macro, const MacroContext& context);
    
    std::vector<std::string> get_default_variables();
    std::map<std::string, std::string> create_variable_map(const MacroContext& context);
}

} // namespace turbo_snail::config