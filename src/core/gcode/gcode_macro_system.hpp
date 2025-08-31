#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <chrono>
#include <variant>

namespace mako {
namespace gcode {

/**
 * @brief Advanced G-code Macro System with Layer-by-Layer Control
 * 
 * Provides comprehensive macro support for:
 * - Start/End/Layer change sequences
 * - Per-layer parameter modifications
 * - Tool change macros
 * - Real-time parameter adjustments
 * - Custom user-defined macros
 * - Visual layer-by-layer preview with slider
 */
class GCodeMacroSystem {
public:
    /**
     * @brief Types of macro triggers
     */
    enum class MacroTrigger {
        PRINT_START,           // Beginning of print
        PRINT_END,             // End of print
        LAYER_CHANGE,          // Before each layer
        TOOL_CHANGE,           // Tool/extruder change
        FILAMENT_CHANGE,       // Filament change (manual or automatic)
        TEMPERATURE_CHANGE,    // Temperature adjustment
        SPEED_CHANGE,          // Speed/acceleration change
        RETRACTION_CHANGE,     // Retraction parameter change
        PAUSE_PRINT,           // Print pause
        RESUME_PRINT,          // Print resume
        CUSTOM_TRIGGER,        // User-defined trigger
        LAYER_SPECIFIC,        // Specific layer number
        HEIGHT_SPECIFIC,       // Specific Z height
        TIME_SPECIFIC,         // Specific print time
        PERCENTAGE_SPECIFIC    // Specific completion percentage
    };
    
    /**
     * @brief Parameter types that can be modified
     */
    enum class ParameterType {
        TEMPERATURE_HOTEND,    // Hotend temperature
        TEMPERATURE_BED,       // Bed temperature
        TEMPERATURE_CHAMBER,   // Chamber temperature
        SPEED_PRINT,           // Print speed
        SPEED_TRAVEL,          // Travel speed
        ACCELERATION,          // Acceleration settings
        JERK,                  // Jerk settings
        FLOW_RATE,             // Extrusion multiplier
        FAN_SPEED,             // Part cooling fan
        RETRACTION_DISTANCE,   // Retraction distance
        RETRACTION_SPEED,      // Retraction speed
        Z_OFFSET,              // Z offset adjustment
        LINEAR_ADVANCE,        // Pressure advance
        LAYER_HEIGHT,          // Layer height (adaptive)
        INFILL_DENSITY,        // Infill percentage
        SUPPORT_SETTINGS,      // Support parameters
        CUSTOM_PARAMETER       // User-defined parameter
    };
    
    /**
     * @brief Macro action definition
     */
    struct MacroAction {
        std::string action_id;                    // Unique identifier
        std::string name;                         // Display name
        std::string description;                  // Action description
        
        // Parameter modification
        ParameterType parameter_type;
        std::variant<double, int, std::string, bool> new_value;
        std::variant<double, int, std::string, bool> original_value; // For restoration
        
        // G-code commands
        std::vector<std::string> gcode_commands;  // Direct G-code insertion
        
        // Conditional execution
        std::string condition;                    // Condition for execution
        bool is_temporary = false;               // Revert after layer/time
        std::chrono::seconds duration{0};        // How long to maintain change
        
        // Visual feedback
        std::string icon;                        // Icon for UI
        std::string color;                       // Color coding
        bool show_notification = true;          // Show user notification
    };
    
    /**
     * @brief Macro sequence definition
     */
    struct MacroSequence {
        std::string sequence_id;                 // Unique identifier
        std::string name;                        // Display name
        std::string description;                 // Sequence description
        MacroTrigger trigger_type;               // When to execute
        
        // Trigger conditions
        int layer_number = -1;                   // Specific layer (-1 = all)
        double z_height = -1.0;                  // Specific height (-1 = ignore)
        std::chrono::seconds print_time{-1};     // Specific time (-1 = ignore)
        double completion_percentage = -1.0;     // Completion % (-1 = ignore)
        
        // Actions to execute
        std::vector<MacroAction> actions;        // Actions in sequence
        
        // Execution settings
        bool enabled = true;                     // Whether sequence is active
        bool repeat = false;                     // Repeat on every trigger
        int max_executions = 1;                  // Maximum times to execute
        int execution_count = 0;                 // Current execution count
        
        // Dependencies
        std::vector<std::string> prerequisites;  // Required sequences to run first
        std::vector<std::string> conflicts_with; // Conflicting sequences
        
        // User customization
        bool user_created = false;               // User vs system macro
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point modified_at;
    };
    
    /**
     * @brief Layer-specific macro configuration
     */
    struct LayerMacroConfig {
        int layer_number;
        std::vector<std::string> active_sequences; // Sequences active on this layer
        std::unordered_map<ParameterType, std::variant<double, int, std::string, bool>> parameter_overrides;
        std::string custom_gcode;                   // Custom G-code for this layer
        std::string notes;                          // User notes for this layer
    };
    
    /**
     * @brief Macro preset for common scenarios
     */
    struct MacroPreset {
        std::string preset_id;
        std::string name;
        std::string description;
        std::string category;                    // "filament_change", "speed_control", etc.
        
        std::vector<MacroSequence> sequences;   // Pre-configured macro sequences
        std::string usage_instructions;         // How to use this preset
        std::vector<std::string> compatible_printers;
        std::vector<std::string> tags;
        
        bool is_builtin = false;
        double rating = 0.0;
        int usage_count = 0;
    };
    
    /**
     * @brief Constructor
     */
    GCodeMacroSystem();
    
    /**
     * @brief Initialize macro system
     * @return true if initialization successful
     */
    bool initialize();
    
    // Macro Management
    
    /**
     * @brief Create new macro sequence
     * @param name Sequence name
     * @param trigger_type When to trigger
     * @return Sequence ID if created successfully
     */
    std::string create_macro_sequence(const std::string& name, MacroTrigger trigger_type);
    
    /**
     * @brief Add action to macro sequence
     * @param sequence_id Target sequence
     * @param action Action to add
     * @return true if added successfully
     */
    bool add_action_to_sequence(const std::string& sequence_id, const MacroAction& action);
    
    /**
     * @brief Remove action from sequence
     * @param sequence_id Target sequence
     * @param action_id Action to remove
     * @return true if removed successfully
     */
    bool remove_action_from_sequence(const std::string& sequence_id, const std::string& action_id);
    
    /**
     * @brief Update macro sequence
     * @param sequence_id Sequence to update
     * @param updated_sequence New sequence data
     * @return true if updated successfully
     */
    bool update_macro_sequence(const std::string& sequence_id, const MacroSequence& updated_sequence);
    
    /**
     * @brief Delete macro sequence
     * @param sequence_id Sequence to delete
     * @return true if deleted successfully
     */
    bool delete_macro_sequence(const std::string& sequence_id);
    
    /**
     * @brief Get all macro sequences
     * @param trigger_type Filter by trigger type (optional)
     * @return Vector of macro sequences
     */
    std::vector<MacroSequence> get_macro_sequences(MacroTrigger trigger_type = static_cast<MacroTrigger>(-1)) const;
    
    // Layer-by-Layer Control
    
    /**
     * @brief Set layer-specific macro configuration
     * @param layer_number Target layer
     * @param config Layer configuration
     */
    void set_layer_macro_config(int layer_number, const LayerMacroConfig& config);
    
    /**
     * @brief Get layer-specific configuration
     * @param layer_number Target layer
     * @return Layer configuration
     */
    LayerMacroConfig get_layer_macro_config(int layer_number) const;
    
    /**
     * @brief Get all layer configurations
     * @return Map of layer number to configuration
     */
    std::unordered_map<int, LayerMacroConfig> get_all_layer_configs() const;
    
    /**
     * @brief Clear layer-specific configuration
     * @param layer_number Target layer
     */
    void clear_layer_macro_config(int layer_number);
    
    /**
     * @brief Copy configuration from one layer to another
     * @param source_layer Source layer
     * @param target_layer Target layer
     * @return true if copied successfully
     */
    bool copy_layer_config(int source_layer, int target_layer);
    
    // Macro Execution
    
    /**
     * @brief Execute macros for specific trigger
     * @param trigger Trigger type
     * @param layer_number Current layer (if applicable)
     * @param z_height Current Z height
     * @param print_time Current print time
     * @return Generated G-code commands
     */
    std::vector<std::string> execute_macros_for_trigger(
        MacroTrigger trigger,
        int layer_number = -1,
        double z_height = -1.0,
        std::chrono::seconds print_time = std::chrono::seconds(-1)
    );
    
    /**
     * @brief Execute layer-specific macros
     * @param layer_number Layer to process
     * @return Generated G-code commands
     */
    std::vector<std::string> execute_layer_macros(int layer_number);
    
    /**
     * @brief Preview macro execution without applying
     * @param sequence_id Sequence to preview
     * @param context Execution context
     * @return Preview of generated G-code
     */
    std::vector<std::string> preview_macro_execution(
        const std::string& sequence_id,
        const std::unordered_map<std::string, std::string>& context = {}
    );
    
    // Preset Management
    
    /**
     * @brief Load built-in macro presets
     */
    void load_builtin_presets();
    
    /**
     * @brief Get available macro presets
     * @param category Filter by category (empty for all)
     * @return Vector of available presets
     */
    std::vector<MacroPreset> get_macro_presets(const std::string& category = "") const;
    
    /**
     * @brief Apply macro preset
     * @param preset_id Preset to apply
     * @return true if applied successfully
     */
    bool apply_macro_preset(const std::string& preset_id);
    
    /**
     * @brief Create custom preset from current macros
     * @param name Preset name
     * @param description Preset description
     * @param category Preset category
     * @return Preset ID if created successfully
     */
    std::string create_custom_preset(const std::string& name, 
                                   const std::string& description,
                                   const std::string& category);
    
    // Parameter Templates
    
    /**
     * @brief Get available parameter actions
     * @param parameter_type Type of parameter
     * @return Vector of available actions
     */
    std::vector<MacroAction> get_parameter_action_templates(ParameterType parameter_type) const;
    
    /**
     * @brief Create parameter change action
     * @param parameter_type Type of parameter to change
     * @param new_value New value to set
     * @param name Action name
     * @return Macro action
     */
    MacroAction create_parameter_action(ParameterType parameter_type,
                                      const std::variant<double, int, std::string, bool>& new_value,
                                      const std::string& name);
    
    /**
     * @brief Create G-code insertion action
     * @param gcode_commands Commands to insert
     * @param name Action name
     * @return Macro action
     */
    MacroAction create_gcode_action(const std::vector<std::string>& gcode_commands,
                                  const std::string& name);
    
    // Visual Preview System
    
    /**
     * @brief Get layer preview information
     * @param layer_number Layer to preview
     * @return Preview information
     */
    struct LayerPreview {
        int layer_number;
        double z_height;
        std::vector<std::string> active_macros;
        std::unordered_map<std::string, std::string> parameter_changes;
        std::vector<std::string> gcode_insertions;
        std::string preview_summary;
        bool has_changes;
    };
    
    LayerPreview get_layer_preview(int layer_number) const;
    
    /**
     * @brief Get overview of all layers with macros
     * @return Map of layer number to preview
     */
    std::unordered_map<int, LayerPreview> get_all_layer_previews() const;
    
    /**
     * @brief Export macro configuration
     * @param filename Output filename
     * @param format Export format ("json", "yaml", "gcode")
     * @return true if exported successfully
     */
    bool export_macro_config(const std::string& filename, const std::string& format = "json");
    
    /**
     * @brief Import macro configuration
     * @param filename Input filename
     * @return true if imported successfully
     */
    bool import_macro_config(const std::string& filename);
    
    // Event Callbacks
    
    using MacroExecutedCallback = std::function<void(const std::string& sequence_id, int layer)>;
    using ParameterChangedCallback = std::function<void(ParameterType param, const std::variant<double, int, std::string, bool>& value, int layer)>;
    using MacroErrorCallback = std::function<void(const std::string& error_message, const std::string& sequence_id)>;
    
    void set_macro_executed_callback(MacroExecutedCallback callback);
    void set_parameter_changed_callback(ParameterChangedCallback callback);
    void set_macro_error_callback(MacroErrorCallback callback);
    
private:
    std::unordered_map<std::string, MacroSequence> macro_sequences_;
    std::unordered_map<int, LayerMacroConfig> layer_configs_;
    std::unordered_map<std::string, MacroPreset> macro_presets_;
    
    // Execution context
    std::unordered_map<ParameterType, std::variant<double, int, std::string, bool>> current_parameters_;
    int current_layer_ = 0;
    double current_z_height_ = 0.0;
    std::chrono::seconds current_print_time_{0};
    
    // Callbacks
    MacroExecutedCallback macro_executed_callback_;
    ParameterChangedCallback parameter_changed_callback_;
    MacroErrorCallback macro_error_callback_;
    
    // Internal methods
    std::string generate_sequence_id(const std::string& name, MacroTrigger trigger);
    bool validate_macro_sequence(const MacroSequence& sequence);
    std::string parameter_type_to_gcode(ParameterType type, const std::variant<double, int, std::string, bool>& value);
    void initialize_builtin_actions();
    void create_filament_change_preset();
    void create_temperature_control_preset();
    void create_speed_control_preset();
    void create_tool_change_preset();
    bool check_sequence_dependencies(const std::string& sequence_id);
    void update_execution_count(const std::string& sequence_id);
};

/**
 * @brief Built-in macro templates for common operations
 */
class MacroTemplates {
public:
    /**
     * @brief Get filament change macro sequence
     * @param trigger_layer Layer to change filament
     * @param new_temperature Temperature for new filament
     * @return Complete filament change sequence
     */
    static GCodeMacroSystem::MacroSequence create_filament_change_sequence(
        int trigger_layer, int new_temperature);
    
    /**
     * @brief Get temperature ramp macro sequence
     * @param start_temp Starting temperature
     * @param end_temp Target temperature
     * @param start_layer Starting layer
     * @param end_layer Ending layer
     * @return Temperature ramp sequence
     */
    static GCodeMacroSystem::MacroSequence create_temperature_ramp_sequence(
        int start_temp, int end_temp, int start_layer, int end_layer);
    
    /**
     * @brief Get speed adjustment sequence
     * @param new_speed New print speed
     * @param trigger_layer Layer to apply change
     * @param duration How long to maintain speed
     * @return Speed adjustment sequence
     */
    static GCodeMacroSystem::MacroSequence create_speed_adjustment_sequence(
        double new_speed, int trigger_layer, std::chrono::seconds duration);
    
    /**
     * @brief Get pause and filament change sequence
     * @param pause_layer Layer to pause
     * @param resume_temperature Temperature to resume at
     * @return Pause/resume sequence
     */
    static GCodeMacroSystem::MacroSequence create_pause_filament_change_sequence(
        int pause_layer, int resume_temperature);
    
    /**
     * @brief Get support removal sequence
     * @param support_end_layer Last layer with supports
     * @return Support completion sequence
     */
    static GCodeMacroSystem::MacroSequence create_support_completion_sequence(
        int support_end_layer);
};

} // namespace gcode
} // namespace mako