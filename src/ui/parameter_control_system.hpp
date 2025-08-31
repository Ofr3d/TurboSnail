#pragma once

#include "mode_manager.hpp"
#include "../algorithms/adaptive_layers/cosmetic_layer_optimizer.hpp"
#include "../algorithms/critical_zones/zone_detector.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <variant>
#include <any>

namespace mako {
namespace ui {

/**
 * @brief Universal Parameter Control System
 * 
 * Provides complete user control over all algorithm parameters, thresholds,
 * and settings in both Simple and Expert modes with real-time preview.
 */
class ParameterControlSystem {
public:
    /**
     * @brief Parameter data types
     */
    using ParameterValue = std::variant<
        bool,           // Boolean switches
        int,            // Integer values  
        double,         // Floating point values
        std::string,    // Text/enum selections
        std::vector<double>  // Array values (curves, multi-point)
    >;
    
    /**
     * @brief Parameter definition with constraints and metadata
     */
    struct ParameterDefinition {
        std::string id;                    // Unique parameter identifier
        std::string display_name;          // User-friendly name
        std::string description;           // Detailed description
        std::string tooltip;              // Short tooltip text
        std::string category;              // Category for organization
        std::string subcategory;           // Subcategory for fine grouping
        
        // Value constraints
        ParameterValue default_value;      // Default value
        ParameterValue min_value;          // Minimum allowed value
        ParameterValue max_value;          // Maximum allowed value
        ParameterValue step_size;          // Increment/decrement step
        
        // UI presentation
        std::string unit;                  // Display unit (mm, °C, %, etc.)
        std::string format;               // Display format ("%.2f", "%d", etc.)
        std::vector<std::string> enum_options; // Options for enum parameters
        
        // Visibility and access
        bool visible_in_simple = false;   // Show in simple mode
        bool visible_in_expert = true;    // Show in expert mode
        bool requires_restart = false;    // Requires application restart
        bool affects_quality = true;      // Affects print quality
        bool affects_speed = false;       // Affects print speed
        bool affects_strength = false;    // Affects part strength
        
        // Dependencies and relationships
        std::vector<std::string> depends_on;     // Parameters this depends on
        std::vector<std::string> invalidates;   // Parameters this invalidates
        std::function<bool(const ParameterValue&)> validator; // Custom validation
        
        // Real-time preview
        bool enable_preview = false;       // Show real-time preview of changes
        std::string preview_type;         // Type of preview ("3d", "graph", "text")
    };
    
    /**
     * @brief Parameter categories for organization
     */
    enum class ParameterCategory {
        // Core slicing parameters
        LAYER_SETTINGS,
        PERIMETER_SHELL,
        INFILL_SETTINGS,
        SUPPORT_SETTINGS,
        SPEED_SETTINGS,
        TEMPERATURE_SETTINGS,
        
        // Advanced algorithms
        SMART_WIDTH_DISTRIBUTION,
        TSINGHUA_PATHFINDING,
        CRITICAL_ZONE_ENHANCEMENT,
        ADAPTIVE_LAYER_HEIGHTS,
        
        // AI optimization
        GENETIC_ALGORITHM,
        NEURAL_NETWORKS,
        REINFORCEMENT_LEARNING,
        
        // Quality and surface
        SURFACE_QUALITY,
        DIMENSIONAL_ACCURACY,
        COSMETIC_OPTIMIZATION,
        
        // Hardware and printer
        PRINTER_SETTINGS,
        MATERIAL_PROPERTIES,
        EXTRUDER_SETTINGS,
        BED_SETTINGS,
        
        // Advanced features
        PLUGIN_PARAMETERS,
        EXPERIMENTAL_FEATURES,
        DEBUG_SETTINGS
    };
    
    /**
     * @brief Parameter change event information
     */
    struct ParameterChangeEvent {
        std::string parameter_id;
        ParameterValue old_value;
        ParameterValue new_value;
        std::chrono::system_clock::time_point timestamp;
        std::string change_source;    // "ui", "preset", "ai_recommendation", etc.
        bool is_user_initiated;       // Whether user directly changed this
    };
    
    /**
     * @brief Constructor
     */
    ParameterControlSystem();
    
    /**
     * @brief Initialize parameter system
     * @return true if initialization successful
     */
    bool initialize();
    
    // Parameter Registration
    
    /**
     * @brief Register a new parameter
     * @param definition Parameter definition
     * @return true if registration successful
     */
    bool register_parameter(const ParameterDefinition& definition);
    
    /**
     * @brief Register all standard MakoSlicer parameters
     */
    void register_standard_parameters();
    
    /**
     * @brief Register adaptive layer parameters
     */
    void register_adaptive_layer_parameters();
    
    /**
     * @brief Register AI algorithm parameters
     */
    void register_ai_algorithm_parameters();
    
    /**
     * @brief Register cosmetic optimization parameters
     */
    void register_cosmetic_optimization_parameters();
    
    // Parameter Access and Modification
    
    /**
     * @brief Set parameter value
     * @param parameter_id Parameter identifier
     * @param value New value
     * @param source Source of change
     * @return true if value was set successfully
     */
    bool set_parameter(const std::string& parameter_id, 
                      const ParameterValue& value,
                      const std::string& source = "ui");
    
    /**
     * @brief Get parameter value
     * @param parameter_id Parameter identifier
     * @return Current parameter value
     */
    ParameterValue get_parameter(const std::string& parameter_id) const;
    
    /**
     * @brief Get parameter definition
     * @param parameter_id Parameter identifier
     * @return Parameter definition
     */
    const ParameterDefinition& get_parameter_definition(const std::string& parameter_id) const;
    
    /**
     * @brief Check if parameter exists
     * @param parameter_id Parameter identifier
     * @return true if parameter exists
     */
    bool has_parameter(const std::string& parameter_id) const;
    
    /**
     * @brief Reset parameter to default value
     * @param parameter_id Parameter identifier
     * @return true if reset successful
     */
    bool reset_parameter(const std::string& parameter_id);
    
    /**
     * @brief Reset all parameters in category to defaults
     * @param category Parameter category
     * @return Number of parameters reset
     */
    int reset_category(ParameterCategory category);
    
    // Parameter Discovery and Organization
    
    /**
     * @brief Get all parameters in category
     * @param category Parameter category
     * @param mode Current interface mode (for visibility filtering)
     * @return Vector of parameter IDs
     */
    std::vector<std::string> get_parameters_in_category(
        ParameterCategory category, 
        InterfaceMode mode = InterfaceMode::EXPERT) const;
    
    /**
     * @brief Get all visible parameters for current mode
     * @param mode Interface mode
     * @return Map of category to parameter IDs
     */
    std::unordered_map<ParameterCategory, std::vector<std::string>> 
    get_visible_parameters(InterfaceMode mode) const;
    
    /**
     * @brief Search parameters by name/description
     * @param search_term Search string
     * @param mode Interface mode for visibility filtering
     * @return Vector of matching parameter IDs
     */
    std::vector<std::string> search_parameters(
        const std::string& search_term,
        InterfaceMode mode = InterfaceMode::EXPERT) const;
    
    /**
     * @brief Get parameters modified from defaults
     * @return Vector of modified parameter IDs
     */
    std::vector<std::string> get_modified_parameters() const;
    
    // Validation and Constraints
    
    /**
     * @brief Validate parameter value
     * @param parameter_id Parameter identifier
     * @param value Value to validate
     * @return Validation result with error messages
     */
    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        ParameterValue suggested_value; // Corrected value if applicable
    };
    
    ValidationResult validate_parameter(const std::string& parameter_id,
                                       const ParameterValue& value) const;
    
    /**
     * @brief Validate all parameters for consistency
     * @return Overall validation result
     */
    ValidationResult validate_all_parameters() const;
    
    /**
     * @brief Get parameter dependencies
     * @param parameter_id Parameter identifier
     * @return Vector of parameters this one depends on
     */
    std::vector<std::string> get_parameter_dependencies(const std::string& parameter_id) const;
    
    /**
     * @brief Check if changing parameter affects others
     * @param parameter_id Parameter identifier
     * @return Vector of affected parameters
     */
    std::vector<std::string> get_affected_parameters(const std::string& parameter_id) const;
    
    // Presets and Profiles
    
    /**
     * @brief Save current parameters as preset
     * @param preset_name Name for the preset
     * @param description Preset description
     * @return true if saved successfully
     */
    bool save_preset(const std::string& preset_name, const std::string& description = "");
    
    /**
     * @brief Load parameter preset
     * @param preset_name Preset name
     * @return true if loaded successfully
     */
    bool load_preset(const std::string& preset_name);
    
    /**
     * @brief Get available presets
     * @return Vector of preset names
     */
    std::vector<std::string> get_available_presets() const;
    
    /**
     * @brief Delete preset
     * @param preset_name Preset to delete
     * @return true if deleted successfully
     */
    bool delete_preset(const std::string& preset_name);
    
    /**
     * @brief Export parameters to file
     * @param filename Output file path
     * @param format Export format ("json", "ini", "xml")
     * @return true if exported successfully
     */
    bool export_parameters(const std::string& filename, const std::string& format = "json");
    
    /**
     * @brief Import parameters from file
     * @param filename Input file path
     * @param merge Whether to merge with existing or replace all
     * @return true if imported successfully
     */
    bool import_parameters(const std::string& filename, bool merge = false);
    
    // Real-time Parameter Adjustment
    
    /**
     * @brief Enable real-time parameter adjustment
     * @param parameter_id Parameter to adjust in real-time
     * @param enable Whether to enable real-time adjustment
     */
    void enable_realtime_adjustment(const std::string& parameter_id, bool enable);
    
    /**
     * @brief Temporarily override parameter (for real-time preview)
     * @param parameter_id Parameter identifier
     * @param temporary_value Temporary value
     */
    void set_temporary_override(const std::string& parameter_id, const ParameterValue& temporary_value);
    
    /**
     * @brief Clear temporary override
     * @param parameter_id Parameter identifier
     */
    void clear_temporary_override(const std::string& parameter_id);
    
    /**
     * @brief Apply temporary overrides permanently
     * @param parameter_ids Parameters to apply (empty = apply all)
     */
    void apply_temporary_overrides(const std::vector<std::string>& parameter_ids = {});
    
    // Smart Parameter Suggestions
    
    /**
     * @brief Get AI-recommended parameter values
     * @param model_analysis Model analysis results
     * @param optimization_goal Optimization goal ("quality", "speed", "balanced")
     * @return Map of parameter recommendations
     */
    std::unordered_map<std::string, ParameterValue> get_ai_recommendations(
        const geometry::ModelAnalysis& model_analysis,
        const std::string& optimization_goal = "balanced") const;
    
    /**
     * @brief Apply smart defaults based on material and printer
     * @param material_type Material being used
     * @param printer_profile Printer configuration
     */
    void apply_smart_defaults(const std::string& material_type,
                             const std::string& printer_profile);
    
    /**
     * @brief Get conflicting parameter suggestions
     * @return Map of conflicts and suggested resolutions
     */
    std::unordered_map<std::string, std::vector<std::string>> get_conflict_suggestions() const;
    
    // Event Handling
    
    using ParameterChangeCallback = std::function<void(const ParameterChangeEvent&)>;
    using ValidationCallback = std::function<void(const ValidationResult&)>;
    using PreviewUpdateCallback = std::function<void(const std::string&, const ParameterValue&)>;
    
    /**
     * @brief Set parameter change callback
     * @param callback Callback for parameter changes
     */
    void set_parameter_change_callback(ParameterChangeCallback callback);
    
    /**
     * @brief Set validation callback
     * @param callback Callback for validation events
     */
    void set_validation_callback(ValidationCallback callback);
    
    /**
     * @brief Set preview update callback
     * @param callback Callback for real-time preview updates
     */
    void set_preview_update_callback(PreviewUpdateCallback callback);
    
    // Parameter History and Undo/Redo
    
    /**
     * @brief Get parameter change history
     * @param parameter_id Parameter ID (empty for all parameters)
     * @param limit Maximum number of entries
     * @return Vector of parameter changes
     */
    std::vector<ParameterChangeEvent> get_parameter_history(
        const std::string& parameter_id = "",
        int limit = 100) const;
    
    /**
     * @brief Undo last parameter change
     * @return true if undo successful
     */
    bool undo_last_change();
    
    /**
     * @brief Redo last undone change
     * @return true if redo successful
     */
    bool redo_last_change();
    
    /**
     * @brief Create parameter snapshot for batch operations
     * @param snapshot_name Name for the snapshot
     */
    void create_parameter_snapshot(const std::string& snapshot_name);
    
    /**
     * @brief Restore parameter snapshot
     * @param snapshot_name Snapshot to restore
     */
    void restore_parameter_snapshot(const std::string& snapshot_name);
    
private:
    // Internal data structures
    std::unordered_map<std::string, ParameterDefinition> parameter_definitions_;
    std::unordered_map<std::string, ParameterValue> current_values_;
    std::unordered_map<std::string, ParameterValue> temporary_overrides_;
    std::unordered_map<std::string, bool> realtime_enabled_;
    
    // Change tracking
    std::vector<ParameterChangeEvent> change_history_;
    int current_history_index_ = -1;
    std::unordered_map<std::string, std::unordered_map<std::string, ParameterValue>> snapshots_;
    
    // Callbacks
    ParameterChangeCallback parameter_change_callback_;
    ValidationCallback validation_callback_;
    PreviewUpdateCallback preview_update_callback_;
    
    // Internal methods
    void notify_parameter_change(const ParameterChangeEvent& event);
    void update_dependent_parameters(const std::string& changed_parameter);
    bool is_value_valid(const std::string& parameter_id, const ParameterValue& value) const;
    void register_parameter_internal(const ParameterDefinition& def);
    
    // Standard parameter registration helpers
    void register_layer_parameters();
    void register_speed_parameters();
    void register_temperature_parameters();
    void register_quality_parameters();
    void register_advanced_algorithm_parameters();
};

/**
 * @brief UI widgets for parameter adjustment
 */
class ParameterWidgets {
public:
    /**
     * @brief Render parameter adjustment widget
     * @param param_system Parameter control system
     * @param parameter_id Parameter to render
     * @param compact_mode Whether to use compact layout
     */
    static void render_parameter_widget(ParameterControlSystem& param_system,
                                       const std::string& parameter_id,
                                       bool compact_mode = false);
    
    /**
     * @brief Render category of parameters
     * @param param_system Parameter control system
     * @param category Category to render
     * @param mode Interface mode
     */
    static void render_parameter_category(ParameterControlSystem& param_system,
                                         ParameterControlSystem::ParameterCategory category,
                                         InterfaceMode mode);
    
    /**
     * @brief Render parameter search interface
     * @param param_system Parameter control system
     */
    static void render_parameter_search(ParameterControlSystem& param_system);
    
    /**
     * @brief Render preset management interface
     * @param param_system Parameter control system
     */
    static void render_preset_manager(ParameterControlSystem& param_system);
    
    /**
     * @brief Render real-time parameter adjustment panel
     * @param param_system Parameter control system
     * @param selected_parameters Parameters to show for adjustment
     */
    static void render_realtime_adjustment_panel(
        ParameterControlSystem& param_system,
        const std::vector<std::string>& selected_parameters);
};

} // namespace ui
} // namespace mako