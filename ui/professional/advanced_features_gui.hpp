/**
 * @file advanced_features_gui.hpp
 * @brief Professional GUI integration for advanced TurboSnail features
 *
 * This module provides the user interface for all advanced features:
 * - AI orientation optimization interface
 * - Multi-material system control panel
 * - Calibration workflow management
 * - Advanced infill pattern selection
 * - Surface optimization controls
 * - Real-time optimization feedback
 */

#pragma once

#include "../imgui/imgui.h"
#include "../../engine/ai/orientation_optimizer.hpp"
#include "../../engine/multimat/multi_material_system.hpp"
#include "../../engine/calibration/calibration_integration.hpp"
#include "../../engine/surface/surface_optimizer.hpp"
#include "../../engine/infill/specialized_infill_patterns.hpp"
#include "../../config/print_config.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>

namespace turbo_snail {
namespace ui {
namespace professional {

/**
 * @brief GUI panel types for advanced features
 */
enum class AdvancedPanel {
    ORIENTATION_OPTIMIZER,   // AI orientation optimization
    MULTI_MATERIAL,         // Multi-material system
    CALIBRATION,            // Calibration system
    ADVANCED_INFILL,        // Advanced infill patterns
    SURFACE_OPTIMIZATION,   // Surface optimization
    REAL_TIME_FEEDBACK,     // Real-time feedback
    ANALYTICS_DASHBOARD     // Analytics and insights
};

/**
 * @brief GUI display modes
 */
enum class DisplayMode {
    OVERVIEW,               // Overview of all features
    DETAILED,               // Detailed view of current feature
    COMPARISON,             // Comparison mode
    VISUALIZATION,          // 3D visualization mode
    ANALYTICS               // Analytics and metrics mode
};

/**
 * @brief Advanced features GUI configuration
 */
struct AdvancedFeaturesGUIConfig {
    // Display settings
    AdvancedPanel default_panel = AdvancedPanel::ORIENTATION_OPTIMIZER;
    DisplayMode display_mode = DisplayMode::OVERVIEW;
    bool enable_real_time_updates = true;
    bool enable_3d_visualization = true;
    bool enable_progress_indicators = true;

    // Panel visibility
    bool show_orientation_panel = true;
    bool show_multimaterial_panel = true;
    bool show_calibration_panel = true;
    bool show_infill_panel = true;
    bool show_surface_panel = true;
    bool show_feedback_panel = true;
    bool show_analytics_panel = true;

    // Interaction settings
    bool enable_tooltips = true;
    bool enable_context_help = true;
    bool enable_wizard_mode = false;
    bool enable_expert_controls = false;

    // Performance settings
    bool enable_gpu_acceleration = false;
    bool enable_background_processing = true;
    double update_frequency_ms = 100.0;   // GUI update frequency

    // Visualization settings
    float color_scheme[4] = {0.2f, 0.3f, 0.8f, 1.0f}; // Default color scheme
    bool enable_transparency = true;
    bool enable_animation = true;
    float animation_speed = 1.0f;

    AdvancedFeaturesGUIConfig() = default;
};

/**
 * @brief Advanced features event callbacks
 */
struct AdvancedFeaturesCallbacks {
    std::function<void(const std::string&)> on_status_changed;
    std::function<void(double)> on_progress_updated;
    std::function<void(const std::string&)> on_error_occurred;
    std::function<void(const std::string&)> on_feature_completed;
    std::function<void(const std::string&, const std::string&)> on_parameter_changed;

    AdvancedFeaturesCallbacks() = default;
};

/**
 * @brief Professional GUI for advanced features
 */
class AdvancedFeaturesGUI {
public:
    explicit AdvancedFeaturesGUI(const AdvancedFeaturesGUIConfig& config = AdvancedFeaturesGUIConfig());
    ~AdvancedFeaturesGUI();

    // Main rendering interface
    void render();
    void render_dockable_interface();
    void render_standalone_interface();

    // Panel-specific rendering
    void render_orientation_optimizer_panel();
    void render_multi_material_panel();
    void render_calibration_panel();
    void render_advanced_infill_panel();
    void render_surface_optimization_panel();
    void render_real_time_feedback_panel();
    void render_analytics_dashboard();

    // Feature control methods
    void start_orientation_optimization();
    void cancel_orientation_optimization();
    bool is_orientation_optimization_running() const;

    void start_multi_material_job();
    void pause_multi_material_job();
    void cancel_multi_material_job();
    bool is_multi_material_job_active() const;

    void start_calibration_workflow();
    void pause_calibration_workflow();
    void cancel_calibration_workflow();
    bool is_calibration_active() const;

    // Visualization methods
    void render_3d_optimization_preview();
    void render_multi_material_preview();
    void render_calibration_preview();
    void render_infill_pattern_preview();
    void render_surface_quality_preview();

    // Configuration management
    void set_gui_config(const AdvancedFeaturesGUIConfig& config);
    const AdvancedFeaturesGUIConfig& get_gui_config() const;
    void set_callbacks(const AdvancedFeaturesCallbacks& callbacks);

    // Feature state management
    void update_feature_states();
    void refresh_all_panels();
    void reset_all_settings();

    // Data import/export
    bool export_configuration(const std::string& filepath) const;
    bool import_configuration(const std::string& filepath);
    bool export_optimization_report(const std::string& filepath) const;

    // Help and documentation
    void show_context_help(const std::string& feature_name);
    void show_wizard_dialog();
    void show_feature_tutorial(AdvancedPanel panel_type);

    // Analytics and reporting
    void generate_performance_report();
    void show_optimization_history();
    void show_usage_statistics();

    // Integration with main application
    void set_optimization_engine(std::shared_ptr<ai::OrientationOptimizer> optimizer);
    void set_multi_material_system(std::shared_ptr<multimat::MultiMaterialSystem> mm_system);
    void set_calibration_system(std::shared_ptr<calibration::CalibrationIntegration> cal_system);
    void set_surface_optimizer(std::shared_ptr<surface::SurfaceOptimizer> surf_optimizer);
    void set_infill_generator(std::shared_ptr<infill::SpecializedInfillGenerator> infill_gen);

private:
    // Orientation optimizer GUI components
    void render_orientation_settings();
    void render_orientation_results();
    void render_orientation_visualization();
    void render_orientation_progress();

    // Multi-material GUI components
    void render_material_assignment_panel();
    void render_ams_status_panel();
    void render_purge_tower_settings();
    void render_tool_change_optimization();

    // Calibration GUI components
    void render_calibration_workflow_selector();
    void render_calibration_progress();
    void render_calibration_results();
    void render_calibration_history();

    // Advanced infill GUI components
    void render_infill_pattern_selector();
    void render_infill_parameters();
    void render_infill_performance_preview();
    void render_infill_material_settings();

    // Surface optimization GUI components
    void render_surface_strategy_selector();
    void render_seam_optimization_controls();
    void render_arc_welding_settings();
    void render_vibration_compensation();

    // Real-time feedback GUI components
    void render_optimization_status();
    void render_quality_metrics();
    void render_performance_indicators();
    void render_error_log();

    // Analytics dashboard components
    void render_performance_charts();
    void render_optimization_insights();
    void render_usage_analytics();
    void render_recommendations_panel();

    // Utility GUI components
    void render_progress_bar(const std::string& label, double progress, const ImVec4& color);
    void render_metric_card(const std::string& title, const std::string& value, const std::string& unit);
    void render_status_indicator(const std::string& status, bool is_active);
    void render_parameter_slider(const std::string& name, float& value, float min, float max);
    void render_tooltip(const std::string& text);

    // Helper methods
    ImVec4 get_status_color(bool is_good) const;
    ImVec4 get_progress_color(double progress) const;
    std::string format_metric_value(double value, const std::string& unit) const;
    void push_feature_style();
    void pop_feature_style();
    void render_help_marker(const std::string& help_text);

    // Member variables
    AdvancedFeaturesGUIConfig config_;
    AdvancedFeaturesCallbacks callbacks_;

    // Feature engines
    std::shared_ptr<ai::OrientationOptimizer> orientation_optimizer_;
    std::shared_ptr<multimat::MultiMaterialSystem> multi_material_system_;
    std::shared_ptr<calibration::CalibrationIntegration> calibration_system_;
    std::shared_ptr<surface::SurfaceOptimizer> surface_optimizer_;
    std::shared_ptr<infill::SpecializedInfillGenerator> infill_generator_;

    // GUI state
    AdvancedPanel current_panel_;
    DisplayMode current_display_mode_;
    bool show_context_menu_;
    ImVec2 context_menu_position_;

    // Panel states
    struct {
        bool orientation_expanded;
        bool multimaterial_expanded;
        bool calibration_expanded;
        bool infill_expanded;
        bool surface_expanded;
        bool feedback_expanded;
        bool analytics_expanded;
    } panel_states_;

    // Optimization state
    struct {
        bool orientation_running;
        bool multimaterial_running;
        bool calibration_running;
        double orientation_progress;
        double multimaterial_progress;
        double calibration_progress;
        std::string current_status;
        std::vector<std::string> status_log;
    } optimization_state_;

    // Visualization state
    struct {
        bool show_3d_preview;
        bool show_wireframe;
        bool show_transparency;
        float camera_distance;
        float camera_rotation[2];
        ImVec4 preview_color;
    } visualization_state_;

    // Analytics data
    struct {
        std::vector<double> optimization_history;
        std::vector<std::string> feature_usage_stats;
        std::vector<std::pair<std::string, double>> performance_metrics;
        std::vector<std::string> recommendations;
    } analytics_data_;

    // Animation state
    struct {
        bool enabled;
        float time;
        float speed;
        std::vector<float> animation_values;
    } animation_state_;

    // UI resources
    struct {
        ImFont* heading_font;
        ImFont* body_font;
        ImFont* mono_font;
        std::map<std::string, ImTextureID> icons;
        std::map<std::string, ImVec4> colors;
    } ui_resources_;
};

/**
 * @brief Advanced features wizard for guided setup
 */
class AdvancedFeaturesWizard {
public:
    AdvancedFeaturesWizard();
    ~AdvancedFeaturesWizard();

    void render_wizard();
    void start_wizard();
    void next_step();
    void previous_step();
    void cancel_wizard();
    bool is_wizard_active() const;
    bool is_wizard_completed() const;

    // Wizard steps
    enum class WizardStep {
        WELCOME,
        FEATURE_SELECTION,
        BASIC_CONFIGURATION,
        ADVANCED_CONFIGURATION,
        SUMMARY,
        COMPLETION
    };

private:
    void render_welcome_step();
    void render_feature_selection_step();
    void render_basic_configuration_step();
    void render_advanced_configuration_step();
    void render_summary_step();
    void render_completion_step();

    void render_step_navigation();
    void render_step_progress();

    WizardStep current_step_;
    bool wizard_active_;
    bool wizard_completed_;

    // Wizard configuration
    struct {
        bool enable_orientation_optimizer;
        bool enable_multi_material;
        bool enable_calibration;
        bool enable_advanced_infill;
        bool enable_surface_optimization;
        AdvancedFeaturesGUIConfig gui_config;
    } wizard_config_;
};

/**
 * @brief Advanced features context menu system
 */
class AdvancedFeaturesContextMenu {
public:
    AdvancedFeaturesContextMenu();
    ~AdvancedFeaturesContextMenu();

    void render_context_menu(const ImVec2& position);
    void show_context_menu(const ImVec2& position, AdvancedPanel context_panel);
    bool is_context_menu_open() const;

    void set_menu_actions(std::function<void(const std::string&)> action_callback);

private:
    void render_orientation_menu();
    void render_multimaterial_menu();
    void render_calibration_menu();
    void render_infill_menu();
    void render_surface_menu();
    void render_general_menu();

    bool context_menu_open_;
    ImVec2 menu_position_;
    AdvancedPanel context_panel_;
    std::function<void(const std::string&)> action_callback_;
};

/**
 * @brief Advanced features tooltip system
 */
class AdvancedFeaturesTooltips {
public:
    AdvancedFeaturesTooltips();
    ~AdvancedFeaturesTooltips();

    void render_tooltip(const std::string& feature_name, const ImVec2& position);
    void register_tooltip(const std::string& feature_name, const std::string& tooltip_text);
    void enable_tooltips(bool enable);
    bool are_tooltips_enabled() const;

private:
    std::map<std::string, std::string> tooltip_database_;
    bool tooltips_enabled_;
    std::string current_tooltip_;
    ImVec2 tooltip_position_;
};

// Factory functions
AdvancedFeaturesGUIConfig create_default_gui_config();
AdvancedFeaturesGUIConfig create_expert_gui_config();
AdvancedFeaturesGUIConfig create_simplified_gui_config();

// Utility functions
ImVec4 lerp_color(const ImVec4& color1, const ImVec4& color2, float t);
std::string get_feature_display_name(AdvancedPanel panel);
std::string get_feature_description(AdvancedPanel panel);
bool validate_gui_config(const AdvancedFeaturesGUIConfig& config);

} // namespace professional
} // namespace ui
} // namespace turbo_snail