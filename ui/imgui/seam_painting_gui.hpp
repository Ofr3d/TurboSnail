#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "../../engine/multimat/seam_painting.hpp"
#include "../../engine/multimat/multi_material_mesh.hpp"
#include "../../engine/config/material_profile.hpp"

namespace turbo_snail {
namespace gui {

// Seam painting UI state
struct SeamPaintingUIState {
    bool is_painting_mode = false;
    bool is_erasing_mode = false;
    multimat::SeamStrategy current_strategy = multimat::SeamStrategy::GEOMETRY_AWARE;
    multimat::SeamBrush current_brush;

    // UI state
    bool show_settings_panel = true;
    bool show_constraints_panel = true;
    bool show_quality_panel = true;
    bool show_preview_panel = true;
    bool show_strategy_comparison = false;

    // Brush settings
    float brush_radius = 5.0f;
    float brush_strength = 0.8f;
    float brush_falloff = 2.0f;
    bool is_additive_brush = true;
    multimat::SeamBrush::Shape brush_shape = multimat::SeamBrush::Shape::CIRCULAR;

    // Visualization settings
    bool show_candidate_positions = true;
    bool show_constraint_regions = true;
    bool show_quality_heatmap = true;
    bool show_seam_indicators = true;
    float quality_threshold = 0.3f;

    // Strategy comparison
    std::vector<multimat::SeamStrategy> compare_strategies;
    std::map<multimat::SeamStrategy, std::vector<multimat::SeamPlacement>> strategy_results;

    // Current operation
    ImVec2 last_mouse_pos;
    bool is_mouse_pressed = false;
    multimat::SeamPlacement* selected_seam = nullptr;
    std::vector<multimat::SeamConstraint> user_constraints;

    // Quality metrics
    double average_quality = 0.0;
    int total_seams = 0;
    int high_quality_seams = 0;
    std::vector<std::string> quality_report;

    // Preview settings
    bool real_time_preview = true;
    float preview_resolution = 1.0f;
    bool show_wireframe_overlay = false;
    bool show_material_boundaries = true;
};

// Seam painting tools panel
class SeamPaintingToolsPanel {
public:
    SeamPaintingToolsPanel();
    ~SeamPaintingToolsPanel() = default;

    void render(SeamPaintingUIState& state,
                std::function<void(const ImVec2&, const multimat::SeamBrush&)> on_paint,
                std::function<void(const ImVec2&, const multimat::SeamBrush&)> on_erase);

    void update_brush_preview(const multimat::SeamBrush& brush);
    void set_active_tool(const std::string& tool_name);

private:
    std::string active_tool_;
    std::map<std::string, ImVec4> tool_colors_;

    void render_tool_buttons(SeamPaintingUIState& state);
    void render_brush_settings(SeamPaintingUIState& state);
    void render_brush_preview(const multimat::SeamBrush& brush);
    void render_tool_tips();

    ImVec4 get_tool_color(const std::string& tool_name) const;
};

// Seam strategy selection panel
class SeamStrategyPanel {
public:
    SeamStrategyPanel();
    ~SeamStrategyPanel() = default;

    void render(SeamPaintingUIState& state,
                std::function<void(multimat::SeamStrategy)> on_strategy_changed,
                std::function<void()> on_strategy_applied);

    void update_strategy_preview(multimat::SeamStrategy strategy,
                                const std::vector<multimat::SeamPlacement>& placements);

    void add_comparison_strategy(multimat::SeamStrategy strategy);
    void remove_comparison_strategy(multimat::SeamStrategy strategy);

private:
    std::vector<multimat::SeamStrategy> available_strategies_;
    std::map<multimat::SeamStrategy, std::string> strategy_descriptions_;
    std::map<multimat::SeamStrategy, ImVec4> strategy_colors_;

    void render_strategy_grid(SeamPaintingUIState& state,
                             std::function<void(multimat::SeamStrategy)> on_strategy_changed);
    void render_strategy_details(multimat::SeamStrategy strategy);
    void render_strategy_comparison(SeamPaintingUIState& state);
    void render_strategy_preview(const std::vector<multimat::SeamPlacement>& placements);

    std::string get_strategy_description(multimat::SeamStrategy strategy) const;
    ImVec4 get_strategy_color(multimat::SeamStrategy strategy) const;
};

// Seam constraints management panel
class SeamConstraintsPanel {
public:
    SeamConstraintsPanel();
    ~SeamConstraintsPanel() = default;

    void render(SeamPaintingUIState& state,
                std::function<void(const multimat::SeamConstraint&)> on_constraint_added,
                std::function<void(const std::string&)> on_constraint_removed);

    void update_constraint_visualization(const std::vector<multimat::SeamConstraint>& constraints);
    void set_constraint_editing_mode(bool enabled);

private:
    bool is_editing_mode_ = false;
    multimat::SeamConstraint current_edit_constraint_;
    std::vector<multimat::SeamConstraint> constraint_presets_;

    void render_constraint_list(SeamPaintingUIState& state,
                               std::function<void(const std::string&)> on_constraint_removed);
    void render_constraint_editor(SeamPaintingUIState& state,
                                  std::function<void(const multimat::SeamConstraint&)> on_constraint_added);
    void render_constraint_presets();
    void render_constraint_visualization();

    void render_constraint_item(const multimat::SeamConstraint& constraint,
                               std::function<void(const std::string&)> on_remove);
    void render_constraint_preview(const multimat::SeamConstraint& constraint);

    multimat::SeamConstraint create_constraint_from_preset(const std::string& preset_name);
};

// Seam quality analysis panel
class SeamQualityPanel {
public:
    SeamQualityPanel();
    ~SeamQualityPanel() = default;

    void render(SeamPaintingUIState& state,
                const std::vector<multimat::SeamPlacement>& seams);

    void update_quality_metrics(const std::vector<multimat::SeamPlacement>& seams,
                                const multimat::MultiMaterialMesh& mesh);
    void update_quality_report(const std::vector<std::string>& report);

    void set_quality_threshold(double threshold);
    void enable_quality_heatmap(bool enabled);

private:
    double quality_threshold_ = 0.3;
    bool show_heatmap_ = true;
    std::vector<std::string> quality_report_;
    std::map<double, ImVec4> quality_colors_;

    void render_quality_overview(SeamPaintingUIState& state);
    void render_quality_metrics(SeamPaintingUIState& state);
    void render_quality_heatmap(const std::vector<multimat::SeamPlacement>& seams);
    void render_quality_report();
    void render_quality_histogram(const std::vector<multimat::SeamPlacement>& seams);

    void render_quality_gauge(double quality, const std::string& label);
    void render_quality_distribution(const std::vector<double>& quality_scores);

    ImVec4 get_quality_color(double quality) const;
    std::string get_quality_rating(double quality) const;
};

// Seam preview and visualization panel
class SeamPreviewPanel {
public:
    SeamPreviewPanel();
    ~SeamPreviewPanel() = default;

    void render(SeamPaintingUIState& state,
                const multimat::MultiMaterialMesh& mesh,
                const std::vector<multimat::SeamPlacement>& seams);

    void update_preview_data(const multimat::MultiMaterialMesh& mesh,
                            const std::vector<multimat::SeamPlacement>& seams);
    void set_preview_mode(const std::string& mode);

    void set_view_transform(float zoom, float rotation_x, float rotation_y);
    void set_highlight_mode(bool highlight_constraints, bool highlight_candidates);

private:
    struct PreviewSettings {
        float zoom = 1.0f;
        float rotation_x = 0.0f;
        float rotation_y = 0.0f;
        bool highlight_constraints = true;
        bool highlight_candidates = true;
        bool show_wireframe = false;
        bool show_material_boundaries = true;
        std::string preview_mode = "3D";
    } preview_settings_;

    void render_preview_controls(SeamPaintingUIState& state);
    void render_3d_preview(const multimat::MultiMaterialMesh& mesh,
                          const std::vector<multimat::SeamPlacement>& seams);
    void render_2d_preview(const multimat::MultiMaterialMesh& mesh,
                          const std::vector<multimat::SeamPlacement>& seams);
    void render_layer_preview(const std::vector<multimat::SeamPlacement>& seams);

    void render_seam_overlay(const std::vector<multimat::SeamPlacement>& seams);
    void render_constraint_overlay(const std::vector<multimat::SeamConstraint>& constraints);
    void render_candidate_overlay(const std::vector<geometry::Point3D>& candidates);

    void render_view_controls();
    void render_preview_settings();
    void render_zoom_controls();

    void handle_preview_interaction();
    ImVec2 world_to_screen(const geometry::Point3D& world_pos);
    geometry::Point3D screen_to_world(const ImVec2& screen_pos);
};

// Main seam painting interface
class SeamPaintingInterface {
public:
    SeamPaintingInterface();
    ~SeamPaintingInterface() = default;

    void render(const multimat::MultiMaterialMesh& mesh,
                const std::vector<config::MaterialProfile>& materials);

    void set_callbacks(std::function<void(const std::vector<multimat::SeamPlacement>&)> on_seams_updated,
                       std::function<void(const multimat::SeamConstraint&)> on_constraint_added,
                       std::function<void()> on_settings_changed);

    void update_mesh_data(const multimat::MultiMaterialMesh& mesh);
    void update_seam_data(const std::vector<multimat::SeamPlacement>& seams);
    void update_constraint_data(const std::vector<multimat::SeamConstraint>& constraints);

    // Mode management
    void set_painting_mode(bool enabled);
    void set_strategy(multimat::SeamStrategy strategy);
    void set_brush_config(const multimat::SeamBrush& brush);

    // State access
    const SeamPaintingUIState& get_ui_state() const { return ui_state_; }
    SeamPaintingUIState& get_mutable_ui_state() { return ui_state_; }

    // Data access
    const std::vector<multimat::SeamPlacement>& get_current_seams() const { return current_seams_; }
    const std::vector<multimat::SeamConstraint>& get_current_constraints() const { return current_constraints_; }

    // Export/Import
    bool export_seam_data(const std::string& filepath) const;
    bool import_seam_data(const std::string& filepath);

private:
    SeamPaintingUIState ui_state_;
    multimat::MultiMaterialMesh current_mesh_;
    std::vector<multimat::SeamPlacement> current_seams_;
    std::vector<multimat::SeamConstraint> current_constraints_;
    std::vector<config::MaterialProfile> available_materials_;

    // UI components
    std::unique_ptr<SeamPaintingToolsPanel> tools_panel_;
    std::unique_ptr<SeamStrategyPanel> strategy_panel_;
    std::unique_ptr<SeamConstraintsPanel> constraints_panel_;
    std::unique_ptr<SeamQualityPanel> quality_panel_;
    std::unique_ptr<SeamPreviewPanel> preview_panel_;

    // Seam painting engine
    std::unique_ptr<multimat::SeamPaintingEngine> seam_engine_;

    // Callbacks
    std::function<void(const std::vector<multimat::SeamPlacement>&)> on_seams_updated_;
    std::function<void(const multimat::SeamConstraint&)> on_constraint_added_;
    std::function<void()> on_settings_changed_;

    // Rendering methods
    void render_main_toolbar();
    void render_mode_panel();
    void render_content_area();
    void render_status_bar();

    // Mode-specific rendering
    void render_painting_mode();
    void render_analysis_mode();
    void render_constraint_mode();

    // Interaction handlers
    void handle_mouse_interaction();
    void handle_keyboard_shortcuts();
    void handle_seam_selection(const ImVec2& mouse_pos);
    void handle_brush_operation(const ImVec2& mouse_pos);

    // Data synchronization
    void sync_ui_with_engine();
    void sync_engine_with_ui();
    void update_quality_analysis();

    // Helper methods
    void initialize_ui_components();
    void setup_default_strategies();
    void setup_default_constraints();
    void update_preview_settings();

    // 3D interaction helpers
    geometry::Point3D get_3d_position_from_mouse(const ImVec2& mouse_pos);
    bool is_mouse_over_mesh(const ImVec2& mouse_pos);
    void render_3d_cursor(const geometry::Point3D& position);
};

// Seam painting wizard for guided workflow
class SeamPaintingWizard {
public:
    SeamPaintingWizard();
    ~SeamPaintingWizard() = default;

    void render_wizard();
    void start_wizard();
    void next_step();
    void previous_step();
    void cancel_wizard();

    bool is_wizard_active() const;
    int get_current_step() const;
    int get_total_steps() const;

private:
    enum class WizardStep {
        INTRODUCTION,
        STRATEGY_SELECTION,
        BRUSH_CONFIGURATION,
        CONSTRAINT_SETUP,
        PREVIEW_AND_APPLY,
        COMPLETION
    };

    WizardStep current_step_ = WizardStep::INTRODUCTION;
    bool is_active_ = false;

    void render_introduction_step();
    void render_strategy_selection_step();
    void render_brush_configuration_step();
    void render_constraint_setup_step();
    void render_preview_and_apply_step();
    void render_completion_step();

    void render_step_navigation();
    void render_step_progress();
    void render_step_help();

    std::string get_step_title(WizardStep step) const;
    std::string get_step_description(WizardStep step) const;
};

// Seam painting utilities and helpers
namespace seam_painting_utils {
    // Color generation for visualization
    ImVec4 get_strategy_color(multimat::SeamStrategy strategy);
    ImVec4 get_constraint_color(const multimat::SeamConstraint& constraint);
    ImVec4 get_quality_color(double quality_score);

    // Measurement formatting
    std::string format_distance(double distance_mm);
    std::string format_quality_score(double score);
    std::string format_brush_size(double radius_mm);

    // Icon rendering
    void render_paint_icon(const ImVec2& pos, const ImVec4& color);
    void render_erase_icon(const ImVec2& pos, const ImVec4& color);
    void render_constraint_icon(const ImVec2& pos, const ImVec4& color);
    void render_quality_icon(const ImVec2& pos, double quality);

    // Tooltips and help
    void render_strategy_tooltip(multimat::SeamStrategy strategy);
    void render_constraint_tooltip(const multimat::SeamConstraint& constraint);
    void render_quality_tooltip(double quality_score);

    // Validation and feedback
    void render_validation_message(const std::string& message, bool is_error);
    void render_progress_indicator(double progress, const std::string& message);
    void render_success_message(const std::string& message);

    // Layout helpers
    void render_section_header(const std::string& title);
    void render_collapsible_section(const std::string& title, bool& is_open, std::function<void()> content);
    void render_help_button(const std::string& help_text);

    // Interactive controls
    bool render_color_picker(const std::string& label, ImVec4& color);
    bool render_slider_with_preview(const std::string& label, float& value, float min, float max, const std::string& unit);
    bool render_strategy_dropdown(const std::string& label, multimat::SeamStrategy& selected_strategy);
}

} // namespace gui
} // namespace turbo_snail