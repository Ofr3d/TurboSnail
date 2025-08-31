#pragma once

#include "mode_manager.hpp"
#include "../printers/printer_database.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include "../algorithms/critical_zones/zone_detector.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako {
namespace ui {

/**
 * @brief Expert mode UI components and widgets
 * 
 * This provides full control over all MakoSlicer features and parameters
 * with advanced visualization and debugging tools.
 */
class ExpertUI {
public:
    /**
     * @brief Expert UI layout configuration
     */
    struct ExpertUIConfig {
        bool show_advanced_tooltips = true;
        bool show_parameter_graphs = true;
        bool show_algorithm_visualizations = true;
        bool enable_real_time_preview = true;
        bool show_performance_metrics = true;
        bool enable_debug_mode = false;
        std::string layout_style = "tabbed"; // "tabbed", "docked", "floating"
        std::string theme = "dark";
    };

    /**
     * @brief Advanced tab configuration
     */
    enum class ExpertTab {
        PRINTER_CONFIG,
        LAYER_SETTINGS,
        SPEED_SETTINGS,
        TEMPERATURE_SETTINGS,
        PERIMETER_SHELL,
        INFILL_SETTINGS,
        SUPPORT_SETTINGS,
        ADVANCED_ALGORITHMS,
        AI_OPTIMIZATION,
        MATERIAL_SETTINGS,
        OUTPUT_SETTINGS,
        DEBUG_TOOLS
    };

    /**
     * @brief Constructor
     * @param mode_manager Reference to mode manager
     * @param config UI configuration
     */
    ExpertUI(std::shared_ptr<ModeManager> mode_manager,
            const ExpertUIConfig& config = ExpertUIConfig{});

    /**
     * @brief Initialize expert UI
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Render expert mode interface
     */
    void render();

    /**
     * @brief Handle user input events
     * @param event_type Type of input event
     * @param event_data Event data
     * @return true if event was handled
     */
    bool handle_input_event(const std::string& event_type, const std::any& event_data);

    // Main tab rendering methods

    /**
     * @brief Render printer configuration tab
     */
    void render_printer_config_tab();

    /**
     * @brief Render layer settings tab
     */
    void render_layer_settings_tab();

    /**
     * @brief Render speed settings tab
     */
    void render_speed_settings_tab();

    /**
     * @brief Render temperature settings tab
     */
    void render_temperature_settings_tab();

    /**
     * @brief Render perimeter and shell settings tab
     */
    void render_perimeter_shell_tab();

    /**
     * @brief Render infill settings tab
     */
    void render_infill_settings_tab();

    /**
     * @brief Render support settings tab
     */
    void render_support_settings_tab();

    /**
     * @brief Render advanced algorithms tab
     */
    void render_advanced_algorithms_tab();

    /**
     * @brief Render AI optimization tab
     */
    void render_ai_optimization_tab();

    /**
     * @brief Render material settings tab
     */
    void render_material_settings_tab();

    /**
     * @brief Render output settings tab
     */
    void render_output_settings_tab();

    /**
     * @brief Render debug tools tab
     */
    void render_debug_tools_tab();

    // Advanced algorithm controls

    /**
     * @brief Render smart width distribution controls
     */
    void render_width_distribution_controls();

    /**
     * @brief Render Tsinghua pathfinding controls
     */
    void render_pathfinding_controls();

    /**
     * @brief Render critical zone enhancement controls
     */
    void render_critical_zone_controls();

    /**
     * @brief Render algorithm performance metrics
     */
    void render_algorithm_metrics();

    /**
     * @brief Render algorithm visualization panel
     */
    void render_algorithm_visualization();

    // AI optimization controls

    /**
     * @brief Render genetic algorithm controls
     */
    void render_genetic_algorithm_controls();

    /**
     * @brief Render neural network controls
     */
    void render_neural_network_controls();

    /**
     * @brief Render reinforcement learning controls
     */
    void render_reinforcement_learning_controls();

    /**
     * @brief Render AI training progress
     */
    void render_ai_training_progress();

    /**
     * @brief Render AI prediction results
     */
    void render_ai_predictions();

    // Advanced parameter widgets

    /**
     * @brief Render numeric parameter with validation
     * @param label Parameter label
     * @param value Current value
     * @param min_value Minimum allowed value
     * @param max_value Maximum allowed value
     * @param step Step size for increment/decrement
     * @param format Display format string
     * @param tooltip Tooltip text
     */
    void render_numeric_parameter(const std::string& label, double& value,
                                 double min_value, double max_value, double step,
                                 const std::string& format = "%.2f",
                                 const std::string& tooltip = "");

    /**
     * @brief Render integer parameter with validation
     * @param label Parameter label
     * @param value Current value
     * @param min_value Minimum allowed value
     * @param max_value Maximum allowed value
     * @param tooltip Tooltip text
     */
    void render_integer_parameter(const std::string& label, int& value,
                                 int min_value, int max_value,
                                 const std::string& tooltip = "");

    /**
     * @brief Render dropdown selection parameter
     * @param label Parameter label
     * @param options Available options
     * @param selected_option Currently selected option
     * @param tooltip Tooltip text
     */
    void render_dropdown_parameter(const std::string& label,
                                  const std::vector<std::string>& options,
                                  std::string& selected_option,
                                  const std::string& tooltip = "");

    /**
     * @brief Render boolean toggle parameter
     * @param label Parameter label
     * @param value Current value
     * @param tooltip Tooltip text
     */
    void render_boolean_parameter(const std::string& label, bool& value,
                                 const std::string& tooltip = "");

    /**
     * @brief Render advanced slider with curve visualization
     * @param label Parameter label
     * @param value Current value
     * @param min_value Minimum value
     * @param max_value Maximum value
     * @param curve_type Curve type for non-linear scaling
     */
    void render_curve_slider(const std::string& label, double& value,
                            double min_value, double max_value,
                            const std::string& curve_type = "linear");

    // Printer configuration

    /**
     * @brief Render detailed printer profile editor
     */
    void render_printer_profile_editor();

    /**
     * @brief Render extruder configuration
     */
    void render_extruder_configuration();

    /**
     * @brief Render bed configuration
     */
    void render_bed_configuration();

    /**
     * @brief Render kinematics configuration
     */
    void render_kinematics_configuration();

    /**
     * @brief Render custom G-code editor
     */
    void render_gcode_editor();

    // Material configuration

    /**
     * @brief Render material property editor
     */
    void render_material_property_editor();

    /**
     * @brief Render temperature tower generator
     */
    void render_temperature_tower();

    /**
     * @brief Render flow rate calibration
     */
    void render_flow_rate_calibration();

    /**
     * @brief Render pressure advance tuning
     */
    void render_pressure_advance_tuning();

    // Advanced visualizations

    /**
     * @brief Render 3D toolpath preview
     */
    void render_3d_toolpath_preview();

    /**
     * @brief Render layer-by-layer visualization
     */
    void render_layer_visualization();

    /**
     * @brief Render speed profile graph
     */
    void render_speed_profile();

    /**
     * @brief Render temperature profile graph
     */
    void render_temperature_profile();

    /**
     * @brief Render critical zone heatmap
     */
    void render_critical_zone_heatmap();

    /**
     * @brief Render AI confidence visualization
     */
    void render_ai_confidence_map();

    // Performance analysis

    /**
     * @brief Render performance metrics dashboard
     */
    void render_performance_dashboard();

    /**
     * @brief Render algorithm timing breakdown
     */
    void render_timing_breakdown();

    /**
     * @brief Render memory usage statistics
     */
    void render_memory_usage();

    /**
     * @brief Render quality prediction graphs
     */
    void render_quality_predictions();

    // Debug and diagnostic tools

    /**
     * @brief Render mesh analysis tools
     */
    void render_mesh_analysis();

    /**
     * @brief Render layer inspection tools
     */
    void render_layer_inspection();

    /**
     * @brief Render G-code analysis tools
     */
    void render_gcode_analysis();

    /**
     * @brief Render algorithm debug output
     */
    void render_algorithm_debug();

    /**
     * @brief Render AI model inspection
     */
    void render_ai_model_inspection();

    /**
     * @brief Render performance profiling
     */
    void render_performance_profiling();

    // Preset and profile management

    /**
     * @brief Render preset management panel
     */
    void render_preset_management();

    /**
     * @brief Save current settings as preset
     * @param preset_name Name for the new preset
     */
    void save_settings_preset(const std::string& preset_name);

    /**
     * @brief Load settings preset
     * @param preset_name Name of preset to load
     */
    void load_settings_preset(const std::string& preset_name);

    /**
     * @brief Export settings to file
     * @param filename Output filename
     */
    void export_settings(const std::string& filename);

    /**
     * @brief Import settings from file
     * @param filename Input filename
     */
    void import_settings(const std::string& filename);

    // Advanced search and filtering

    /**
     * @brief Render parameter search interface
     */
    void render_parameter_search();

    /**
     * @brief Filter parameters by category
     * @param category Category to filter by
     */
    void filter_by_category(const std::string& category);

    /**
     * @brief Search parameters by name
     * @param search_term Search term
     */
    void search_parameters(const std::string& search_term);

    /**
     * @brief Show only modified parameters
     * @param show_only_modified Whether to show only modified parameters
     */
    void show_modified_parameters(bool show_only_modified);

    // Validation and warnings

    /**
     * @brief Render validation panel
     */
    void render_validation_panel();

    /**
     * @brief Show parameter compatibility warnings
     */
    void render_compatibility_warnings();

    /**
     * @brief Render performance impact warnings
     */
    void render_performance_warnings();

    /**
     * @brief Validate all current settings
     * @return Validation result
     */
    SettingsValidator::ValidationResult validate_all_settings();

    // Expert mode workflows

    /**
     * @brief Start calibration workflow
     * @param calibration_type Type of calibration to run
     */
    void start_calibration_workflow(const std::string& calibration_type);

    /**
     * @brief Start optimization workflow
     * @param optimization_target Target to optimize for
     */
    void start_optimization_workflow(const std::string& optimization_target);

    /**
     * @brief Start troubleshooting workflow
     * @param issue_description Description of the issue
     */
    void start_troubleshooting_workflow(const std::string& issue_description);

    // Event callbacks

    using ParameterChangedCallback = std::function<void(const std::string&, const std::any&)>;
    using ValidationCallback = std::function<void(const SettingsValidator::ValidationResult&)>;
    using OptimizationCallback = std::function<void(const ai::GeneticOptimizer::OptimizationResult&)>;

    /**
     * @brief Set parameter changed callback
     */
    void set_parameter_changed_callback(ParameterChangedCallback callback);

    /**
     * @brief Set validation callback
     */
    void set_validation_callback(ValidationCallback callback);

    /**
     * @brief Set optimization callback
     */
    void set_optimization_callback(OptimizationCallback callback);

private:
    std::shared_ptr<ModeManager> mode_manager_;
    ExpertUIConfig config_;

    // UI state
    ExpertTab current_tab_ = ExpertTab::PRINTER_CONFIG;
    std::unordered_map<std::string, bool> collapsed_sections_;
    std::string parameter_search_term_;
    std::string selected_category_filter_;
    bool show_only_modified_params_ = false;

    // Validation state
    SettingsValidator::ValidationResult last_validation_;
    bool validation_dirty_ = true;

    // Performance tracking
    std::unordered_map<std::string, double> algorithm_timings_;
    std::unordered_map<std::string, size_t> memory_usage_;

    // Callbacks
    ParameterChangedCallback parameter_changed_callback_;
    ValidationCallback validation_callback_;
    OptimizationCallback optimization_callback_;

    // Helper methods
    void handle_parameter_change(const std::string& parameter_name, const std::any& value);
    void update_validation();
    void update_performance_metrics();
    
    // UI rendering helpers
    void render_tab_header();
    void render_section_collapsible(const std::string& title, const std::string& section_id,
                                   std::function<void()> content_renderer);
    void render_parameter_group(const std::string& group_name,
                               const std::vector<std::string>& parameters);
    void render_advanced_tooltip(const std::string& parameter_name);
    
    // Parameter management
    bool is_parameter_modified(const std::string& parameter_name) const;
    std::any get_parameter_default_value(const std::string& parameter_name) const;
    void reset_parameter_to_default(const std::string& parameter_name);
    
    // Data visualization helpers
    void render_line_chart(const std::string& title, const std::vector<double>& data);
    void render_bar_chart(const std::string& title,
                         const std::unordered_map<std::string, double>& data);
    void render_heatmap(const std::string& title, const std::vector<std::vector<double>>& data);
    
    // Algorithm visualization
    void visualize_width_distribution(const geometry::ToolPath& toolpath);
    void visualize_pathfinding_optimization(const geometry::ToolPath& original,
                                          const geometry::ToolPath& optimized);
    void visualize_critical_zones(const std::vector<algorithms::CriticalZone>& zones);
    
    // AI visualization
    void visualize_genetic_algorithm_progress(const ai::GeneticOptimizer::OptimizationResult& result);
    void visualize_neural_network_predictions(const ai::neural::PredictionResult& result);
    void visualize_feature_importance(const std::vector<ai::neural::PathFeature>& features);
    
    // Import/export helpers
    std::string serialize_expert_settings() const;
    bool deserialize_expert_settings(const std::string& serialized_data);
    
    // Workflow management
    struct WorkflowStep {
        std::string name;
        std::string description;
        std::function<bool()> execute;
        std::function<bool()> validate;
    };
    
    std::vector<WorkflowStep> current_workflow_;
    int current_workflow_step_ = 0;
    void execute_workflow_step();
    void advance_workflow();
    
    // Theme and styling
    void apply_expert_theme();
    void setup_custom_styling();
};

/**
 * @brief Expert mode layout manager
 */
class ExpertLayoutManager {
public:
    enum class LayoutType {
        TABBED,         // Traditional tabbed interface
        DOCKED,         // Dockable panels
        FLOATING,       // Floating windows
        CUSTOM          // Custom layout
    };

    /**
     * @brief Layout configuration
     */
    struct LayoutConfig {
        LayoutType type = LayoutType::TABBED;
        std::vector<std::string> panel_order;
        std::unordered_map<std::string, bool> panel_visibility;
        std::unordered_map<std::string, std::pair<int, int>> panel_sizes;
        bool remember_layout = true;
    };

    /**
     * @brief Apply layout configuration
     * @param config Layout configuration to apply
     */
    void apply_layout(const LayoutConfig& config);

    /**
     * @brief Save current layout
     * @param name Layout name
     */
    void save_layout(const std::string& name);

    /**
     * @brief Load saved layout
     * @param name Layout name
     */
    void load_layout(const std::string& name);

    /**
     * @brief Reset to default layout
     */
    void reset_to_default_layout();

private:
    LayoutConfig current_layout_;
    std::unordered_map<std::string, LayoutConfig> saved_layouts_;
    void initialize_default_layouts();
};

/**
 * @brief Expert mode parameter history and undo system
 */
class ParameterHistoryManager {
public:
    /**
     * @brief Parameter change record
     */
    struct ParameterChange {
        std::string parameter_name;
        std::any old_value;
        std::any new_value;
        std::chrono::system_clock::time_point timestamp;
        std::string user_comment;
    };

    /**
     * @brief Record parameter change
     * @param change Parameter change to record
     */
    void record_change(const ParameterChange& change);

    /**
     * @brief Undo last parameter change
     * @return true if undo was successful
     */
    bool undo_last_change();

    /**
     * @brief Redo last undone change
     * @return true if redo was successful
     */
    bool redo_last_change();

    /**
     * @brief Get parameter change history
     * @param parameter_name Parameter name (empty for all parameters)
     * @return List of changes
     */
    std::vector<ParameterChange> get_change_history(const std::string& parameter_name = "") const;

    /**
     * @brief Create checkpoint for batch operations
     * @param checkpoint_name Name for the checkpoint
     */
    void create_checkpoint(const std::string& checkpoint_name);

    /**
     * @brief Restore to checkpoint
     * @param checkpoint_name Checkpoint name
     */
    void restore_checkpoint(const std::string& checkpoint_name);

private:
    std::vector<ParameterChange> change_history_;
    int current_history_index_ = -1;
    std::unordered_map<std::string, std::vector<ParameterChange>> checkpoints_;
    static constexpr size_t MAX_HISTORY_SIZE = 1000;
    
    void trim_history_if_needed();
};

} // namespace ui
} // namespace mako