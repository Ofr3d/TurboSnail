#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "../../engine/multimat/multi_material_mesh.hpp"
#include "../../engine/config/material_profile.hpp"
#include "../../output/printer_multi_material_integration.hpp"

namespace turbo_snail {
namespace gui {

// Material assignment UI state
struct MaterialAssignmentUIState {
    bool is_paint_mode = false;
    int selected_material_id = 0;
    int selected_tool = 0;
    float brush_size = 1.0f;
    float brush_strength = 1.0f;
    bool show_material_palette = true;
    bool show_tool_assignment = true;
    bool show_usage_estimation = true;
    bool show_optimization_settings = true;

    // Current operation state
    enum class OperationMode {
        NONE,
        PAINT_FACE,
        PAINT_OBJECT,
        ASSIGN_TOOL,
        CREATE_GRADIENT,
        EDIT_MATERIAL
    } current_mode = OperationMode::NONE;

    // Gradient painting state
    struct GradientState {
        bool is_active = false;
        int start_material_id = 0;
        int end_material_id = 1;
        ImVec2 start_pos;
        ImVec2 end_pos;
        float gradient_angle = 0.0f;
        float gradient_feather = 0.1f;
    } gradient_state;

    // Material assignment visualization
    std::map<int, ImVec4> material_colors;
    std::map<int, std::string> material_names;
    std::map<int, bool> material_visibility;

    // Tool assignment state
    std::map<int, int> tool_to_material_map;
    std::map<int, bool> tool_enabled;
    std::map<int, double> tool_filament_remaining;

    // Usage estimation
    std::map<int, double> material_usage_mm;
    std::map<int, double> material_usage_grams;
    std::map<int, double> material_cost;
    double total_estimated_time = 0.0;
    double total_cost = 0.0;
    double waste_percentage = 0.0;

    // Optimization settings
    multimat::ToolChangeOptimizer::OptimizationStrategy optimization_strategy =
        multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED;
    bool enable_smart_tool_change = true;
    bool enable_adaptive_purging = true;
    bool enable_temperature_optimization = true;
    bool enable_waste_reduction = true;

    // Purge tower settings
    multimat::PurgeTowerConfig purge_tower_config;

    // Validation state
    std::vector<std::string> validation_errors;
    std::vector<std::string> optimization_notes;
    bool is_setup_valid = true;
};

// Material palette UI component
class MaterialPalettePanel {
public:
    MaterialPalettePanel();
    ~MaterialPalettePanel() = default;

    void render(MaterialAssignmentUIState& state,
                const std::vector<config::MaterialProfile>& available_materials,
                std::function<void(int)> on_material_selected,
                std::function<void(int)> on_material_modified);

    void set_available_materials(const std::vector<config::MaterialProfile>& materials);
    void update_material_usage(const std::map<int, double>& usage_mm,
                              const std::map<int, double>& usage_grams);
    void update_material_colors();

private:
    std::vector<config::MaterialProfile> available_materials_;
    std::map<int, ImVec4> material_colors_;
    std::map<int, double> material_usage_cache_;

    void render_material_header();
    void render_material_list(MaterialAssignmentUIState& state,
                             std::function<void(int)> on_material_selected);
    void render_material_properties(MaterialAssignmentUIState& state,
                                   std::function<void(int)> on_material_modified);
    void render_usage_statistics();
    void render_material_actions(MaterialAssignmentUIState& state);

    ImVec4 get_material_color(const config::MaterialProfile& material) const;
    void handle_material_drag_drop(int material_id);
};

// Tool assignment UI component
class ToolAssignmentPanel {
public:
    ToolAssignmentPanel();
    ~ToolAssignmentPanel() = default;

    void render(MaterialAssignmentUIState& state,
                const multimat::MultiMaterialMesh& mesh,
                std::function<void(int, int)> on_tool_assigned,
                std::function<void(int)> on_tool_enabled);

    void update_tool_status(const std::map<int, bool>& tool_ready,
                           const std::map<int, double>& tool_temperatures);
    void update_printer_status(const output::PrinterMMStatus& status);

private:
    std::map<int, bool> tool_status_cache_;
    std::map<int, double> tool_temperature_cache_;

    void render_tool_grid(MaterialAssignmentUIState& state,
                         std::function<void(int, int)> on_tool_assigned);
    void render_tool_details(MaterialAssignmentUIState& state, int tool_index);
    void render_tool_settings(MaterialAssignmentUIState& state);
    void render_tool_status_indicators();
    void handle_tool_drag_drop(int tool_index);

    std::string get_tool_status_text(int tool_index) const;
    ImVec4 get_tool_status_color(int tool_index) const;
};

// Usage estimation panel
class UsageEstimationPanel {
public:
    UsageEstimationPanel();
    ~UsageEstimationPanel() = default;

    void render(MaterialAssignmentUIState& state,
                const multimat::MultiMaterialMesh& mesh);

    void update_estimations(const std::map<int, double>& material_usage_mm,
                           const std::map<int, double>& material_usage_grams,
                           const std::map<int, double>& material_costs,
                           double estimated_time);

    void update_optimization_notes(const std::vector<std::string>& notes);

private:
    std::map<int, double> material_usage_cache_;
    std::map<int, double> material_cost_cache_;
    double estimated_time_cache_ = 0.0;
    std::vector<std::string> optimization_notes_;

    void render_usage_overview(MaterialAssignmentUIState& state);
    void render_material_breakdown(MaterialAssignmentUIState& state);
    void render_cost_analysis(MaterialAssignmentUIState& state);
    void render_efficiency_metrics(MaterialAssignmentUIState& state);
    void render_optimization_summary(MaterialAssignmentUIState& state);

    void render_usage_chart(const std::map<int, double>& usage_data);
    void render_cost_chart(const std::map<int, double>& cost_data);
    void render_efficiency_gauge(double efficiency_percentage);

    std::string format_usage(double value_mm, double value_grams) const;
    std::string format_cost(double cost) const;
    std::string format_time(double minutes) const;
};

// Optimization settings panel
class OptimizationSettingsPanel {
public:
    OptimizationSettingsPanel();
    ~OptimizationSettingsPanel() = default;

    void render(MaterialAssignmentUIState& state,
                std::function<void()> on_settings_changed);

    void update_optimization_preview(const multimat::MaterialSequence& sequence,
                                    const std::vector<multimat::ToolChange>& tool_changes);

private:
    multimat::MaterialSequence current_sequence_;
    std::vector<multimat::ToolChange> current_tool_changes_;

    void render_strategy_selector(MaterialAssignmentUIState& state);
    void render_tool_change_settings(MaterialAssignmentUIState& state);
    void render_purge_tower_settings(MaterialAssignmentUIState& state);
    void render_temperature_settings(MaterialAssignmentUIState& state);
    void render_waste_reduction_settings(MaterialAssignmentUIState& state);
    void render_optimization_preview();

    void render_strategy_description(multimat::ToolChangeOptimizer::OptimizationStrategy strategy);
    void render_purge_tower_preview(const multimat::PurgeTowerConfig& config);

    std::string get_strategy_description(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) const;
    ImVec4 get_strategy_color(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) const;
};

// Main multi-material assignment interface
class MultiMaterialAssignmentPanel {
public:
    MultiMaterialAssignmentPanel();
    ~MultiMaterialAssignmentPanel() = default;

    void render(const multimat::MultiMaterialMesh& mesh,
                const std::vector<config::MaterialProfile>& available_materials,
                const output::PrinterMMConfig& printer_config);

    void set_callbacks(std::function<void(int, int)> on_material_assigned,
                       std::function<void(int, int)> on_tool_assigned,
                       std::function<void()> on_settings_changed);

    void update_mesh_data(const multimat::MultiMaterialMesh& mesh);
    void update_material_usage(const std::map<int, double>& usage_mm,
                              const std::map<int, double>& usage_grams);
    void update_printer_status(const output::PrinterMMStatus& status);
    void update_optimization_results(const multimat::MaterialSequence& sequence,
                                   const std::vector<multimat::ToolChange>& tool_changes);

    // Mode management
    void set_paint_mode(bool enabled);
    void set_gradient_mode(bool enabled);
    void set_assignment_mode(MaterialAssignmentUIState::OperationMode mode);

    // State access
    const MaterialAssignmentUIState& get_ui_state() const { return ui_state_; }
    MaterialAssignmentUIState& get_mutable_ui_state() { return ui_state_; }

    // Validation
    bool validate_setup(std::vector<std::string>& errors) const;
    std::vector<std::string> get_optimization_recommendations() const;

private:
    MaterialAssignmentUIState ui_state_;
    multimat::MultiMaterialMesh current_mesh_;
    std::vector<config::MaterialProfile> available_materials_;
    output::PrinterMMConfig printer_config_;

    // UI components
    std::unique_ptr<MaterialPalettePanel> material_palette_;
    std::unique_ptr<ToolAssignmentPanel> tool_assignment_;
    std::unique_ptr<UsageEstimationPanel> usage_estimation_;
    std::unique_ptr<OptimizationSettingsPanel> optimization_settings_;

    // Callbacks
    std::function<void(int, int)> on_material_assigned_;
    std::function<void(int, int)> on_tool_assigned_;
    std::function<void()> on_settings_changed_;

    // Rendering methods
    void render_main_toolbar();
    void render_mode_panel();
    void render_content_area();
    void render_status_bar();
    void render_validation_warnings();

    // Mode-specific rendering
    void render_paint_mode_controls();
    void render_gradient_mode_controls();
    void render_assignment_mode_controls();

    // Interaction handlers
    void handle_material_selection(int material_id);
    void handle_tool_assignment(int tool_index, int material_id);
    void handle_mode_change(MaterialAssignmentUIState::OperationMode new_mode);

    // Helper methods
    void initialize_ui_components();
    void update_material_colors();
    void validate_current_setup();
    void generate_optimization_notes();

    // 3D interaction (would integrate with existing 3D viewer)
    void handle_3d_selection(int face_index, int object_index);
    void handle_3d_paint_operation(const ImVec2& screen_pos, float radius);
    void render_3d_material_overlay();
};

// Printer connectivity panel for multi-material
class MultiMaterialPrinterPanel {
public:
    MultiMaterialPrinterPanel();
    ~MultiMaterialPrinterPanel() = default;

    void render(const output::MultiMaterialPrinterManager& printer_manager);

    void set_callbacks(std::function<void(const std::string&)> on_printer_selected,
                       std::function<void(const std::string&)> on_printer_connected,
                       std::function<void()> on_refresh_requested);

    void update_printer_list(const std::vector<output::PrinterMMConfig>& printers);
    void update_printer_status(const std::string& printer_name,
                              const output::PrinterMMStatus& status);

private:
    std::vector<output::PrinterMMConfig> available_printers_;
    std::map<std::string, output::PrinterMMStatus> printer_statuses_;
    std::string selected_printer_;

    // Callbacks
    std::function<void(const std::string&)> on_printer_selected_;
    std::function<void(const std::string&)> on_printer_connected_;
    std::function<void()> on_refresh_requested_;

    // Rendering methods
    void render_printer_list();
    void render_printer_details(const std::string& printer_name);
    void render_printer_status(const output::PrinterMMStatus& status);
    void render_printer_actions(const std::string& printer_name);
    void render_ams_status(const output::PrinterMMStatus::AMSStatus& status);
    void render_mmu_status(const output::PrinterMMStatus::MMUStatus& status);

    void render_connection_dialog(const output::PrinterMMConfig& config);
    void render_print_preparation_dialog();

    // Helper methods
    std::string get_printer_status_text(const output::PrinterMMStatus& status) const;
    ImVec4 get_printer_status_color(const output::PrinterMMStatus& status) const;
    bool is_printer_compatible(const output::PrinterMMConfig& config,
                              const multimat::MultiMaterialMesh& mesh) const;
};

// Multi-material visualization helpers
namespace multimat_visualization {
    // Color generation for materials
    ImVec4 generate_material_color(int material_id, const std::string& material_name);
    ImVec4 generate_tool_color(int tool_index);
    ImVec4 get_status_color(bool is_ready, bool is_error);

    // Chart rendering
    void render_pie_chart(const std::map<int, double>& data,
                         const std::map<int, ImVec4>& colors,
                         const ImVec2& size);
    void render_bar_chart(const std::vector<double>& values,
                         const std::vector<ImVec4>& colors,
                         const ImVec2& size);
    void render_line_chart(const std::vector<double>& values,
                          const ImVec4& color,
                          const ImVec2& size);

    // Progress indicators
    void render_circular_progress(float progress, const ImVec4& color, float radius);
    void render_linear_progress(float progress, const ImVec4& color, const ImVec2& size);
    void render_efficiency_meter(double efficiency, const ImVec2& size);

    // Material visualization
    void render_material_swatch(const ImVec4& color, const std::string& label, float size);
    void render_tool_indicator(int tool_index, const ImVec4& color, bool is_active);
    void render_gradient_preview(const ImVec4& start_color, const ImVec4& end_color,
                                float angle, const ImVec2& size);

    // Icon rendering (using Unicode characters or simple shapes)
    void render_warning_icon(const ImVec2& pos);
    void render_error_icon(const ImVec2& pos);
    void render_success_icon(const ImVec2& pos);
    void render_info_icon(const ImVec2& pos);

    // Utility functions
    std::string format_percentage(double value);
    std::string format_currency(double value);
    std::string format_duration(double seconds);
    std::string format_file_size(double bytes);

    // Layout helpers
    ImVec2 calculate_centered_text(const std::string& text, const ImVec2& area);
    void render_centered_text(const std::string& text, const ImVec2& area);
    void render_wrapped_text(const std::string& text, float max_width);
}

// Utility functions for multi-material UI
namespace multimat_ui_utils {
    // Drag and drop helpers
    void register_material_drag_drop(int material_id, const std::string& material_name);
    void register_tool_drag_drop(int tool_index);
    bool handle_material_drop(int& target_material_id);
    bool handle_tool_drop(int& target_tool_index);

    // Validation helpers
    void render_validation_error(const std::string& error);
    void render_validation_success();
    void render_validation_warning(const std::string& warning);

    // Tooltips
    void render_tooltip(const std::string& text);
    void render_material_tooltip(const config::MaterialProfile& material);
    void render_tool_tooltip(int tool_index, const output::PrinterMMConfig::ToolConfig& config);

    // Context menus
    void render_material_context_menu(int material_id, bool can_modify = true);
    void render_tool_context_menu(int tool_index);
    void render_assignment_context_menu(int face_index, int object_index);

    // Dialog management
    bool render_confirmation_dialog(const std::string& title, const std::string& message);
    bool render_input_dialog(const std::string& title, const std::string& label,
                            std::string& buffer, ImGuiInputTextFlags flags = 0);
    bool render_color_picker(const std::string& title, ImVec4& color);

    // Animation helpers
    void update_animations();
    float get_animated_value(const std::string& key, float target_value, float speed = 5.0f);
    ImVec4 get_animated_color(const std::string& key, const ImVec4& target_color, float speed = 5.0f);
}

} // namespace gui
} // namespace turbo_snail