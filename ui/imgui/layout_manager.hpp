/**
 * @file layout_manager.hpp
 * @brief Layout manager for dynamic UI component arrangement
 *
 * Provides flexible layout management with resizing, docking, and responsive
 * design capabilities for the professional interface.
 */

#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace gui {
namespace professional {

/**
 * @brief Layout panel types
 */
enum class PanelType {
    MAIN_VIEWPORT,    // Central 3D viewport
    LEFT_SIDEBAR,     // Left sidebar for tools
    RIGHT_PANEL,      // Right panel for metrics/settings
    TOP_RIBBON,       // Top ribbon for system info and actions
    BOTTOM_STATUS,    // Bottom status bar
    FLOATING,         // Floating/dockable panels
    FULLSCREEN        // Fullscreen overlay panels
};

/**
 * @brief Layout anchor positions
 */
enum class AnchorPosition {
    TOP_LEFT,
    TOP_CENTER,
    TOP_RIGHT,
    MIDDLE_LEFT,
    MIDDLE_CENTER,
    MIDDLE_RIGHT,
    BOTTOM_LEFT,
    BOTTOM_CENTER,
    BOTTOM_RIGHT
};

/**
 * @brief Panel size constraints
 */
struct SizeConstraints {
    ImVec2 min_size = ImVec2(100, 100);
    ImVec2 max_size = ImVec2(FLT_MAX, FLT_MAX);
    float aspect_ratio = 0.0f;  // 0 = no constraint
    bool preserve_aspect_ratio = false;
};

/**
 * @brief Layout panel definition
 */
struct LayoutPanel {
    std::string id;
    std::string title;
    PanelType type = PanelType::FLOATING;

    // Position and size
    ImVec2 position = ImVec2(0, 0);
    ImVec2 size = ImVec2(200, 200);

    // Anchoring and docking
    AnchorPosition anchor = AnchorPosition::MIDDLE_CENTER;
    std::string dock_to_panel;  // Panel ID to dock to
    ImVec2 dock_offset = ImVec2(0, 0);

    // Constraints
    SizeConstraints constraints;

    // Visibility and behavior
    bool visible = true;
    bool resizable = true;
    bool movable = true;
    bool dockable = true;
    bool collapsible = true;
    bool always_on_top = false;
    bool auto_resize = false;

    // Rendering and behavior
    std::function<void(LayoutPanel&)> render_callback;
    std::function<void(LayoutPanel&, const ImVec2&)> on_resize_callback;
    std::function<void(LayoutPanel&, const ImVec2&)> on_move_callback;
    std::function<void(LayoutPanel&)> on_visibility_change_callback;

    // Visual styling
    ImGuiWindowFlags window_flags = 0;
    ImVec4 background_color = ImVec4(0, 0, 0, 0);
    float border_rounding = 0.0f;
    float border_thickness = 1.0f;

    // User data
    void* user_data = nullptr;
};

/**
 * @brief Layout configuration
 */
struct LayoutConfig {
    ImVec2 window_size = ImVec2(1400, 900);
    ImVec2 min_window_size = ImVec2(800, 600);
    ImVec2 max_window_size = ImVec2(FLT_MAX, FLT_MAX);

    // Default panel sizes
    float default_sidebar_width = 250.0f;
    float default_right_panel_width = 320.0f;
    float default_top_ribbon_height = 80.0f;
    float default_bottom_status_height = 24.0f;

    // Layout modes
    enum class Mode {
        DEFAULT,        // Standard layout with all panels
        COMPACT,        // Minimized sidebar and panels
        FOCUS,          // Focus on specific panel
        FULLSCREEN,     // Fullscreen 3D view
        CUSTOM          // Custom layout configuration
    };

    Mode current_mode = Mode::DEFAULT;

    // Responsive design
    bool enable_responsive_layout = true;
    float responsive_breakpoint_small = 800.0f;
    float responsive_breakpoint_medium = 1200.0f;

    // Layout presets
    std::map<std::string, std::vector<LayoutPanel>> presets;
};

/**
 * @brief Layout manager for organizing UI panels
 */
class LayoutManager {
public:
    LayoutManager();
    ~LayoutManager();

    // Panel management
    void add_panel(const LayoutPanel& panel);
    void remove_panel(const std::string& panel_id);
    LayoutPanel* get_panel(const std::string& panel_id);
    const std::vector<LayoutPanel>& get_panels() const { return panels_; }

    // Panel visibility
    void show_panel(const std::string& panel_id);
    void hide_panel(const std::string& panel_id);
    void toggle_panel(const std::string& panel_id);
    bool is_panel_visible(const std::string& panel_id) const;

    // Layout modes
    void set_layout_mode(LayoutConfig::Mode mode);
    LayoutConfig::Mode get_layout_mode() const { return config_.current_mode; }
    void save_layout_preset(const std::string& name);
    void load_layout_preset(const std::string& name);

    // Layout configuration
    void set_window_size(const ImVec2& size);
    ImVec2 get_window_size() const { return config_.window_size; }
    void set_min_window_size(const ImVec2& size) { config_.min_window_size = size; }
    void set_max_window_size(const ImVec2& size) { config_.max_window_size = size; }

    // Layout calculations
    void calculate_layout();
    ImVec2 get_available_workspace_size() const;
    ImRect get_panel_bounds(const std::string& panel_id) const;
    ImVec2 get_panel_position(const std::string& panel_id) const;
    ImVec2 get_panel_size(const std::string& panel_id) const;

    // Docking and arrangement
    void dock_panel(const std::string& panel_id, const std::string& target_panel_id,
                   AnchorPosition anchor, const ImVec2& offset = ImVec2(0, 0));
    void undock_panel(const std::string& panel_id);
    bool is_panel_docked(const std::string& panel_id) const;

    // Resizing and constraints
    void resize_panel(const std::string& panel_id, const ImVec2& new_size);
    void move_panel(const std::string& panel_id, const ImVec2& new_position);
    void set_panel_constraints(const std::string& panel_id, const SizeConstraints& constraints);
    void constrain_panel_size(const std::string& panel_id, ImVec2& size) const;

    // Responsive layout
    void update_responsive_layout();
    void set_responsive_breakpoints(float small, float medium);
    LayoutConfig::Mode get_responsive_mode() const;

    // Main rendering
    void begin_frame();
    void render_panels();
    void end_frame();

    // Event handling
    void handle_window_resize(const ImVec2& new_size);
    void handle_panel_interaction(const std::string& panel_id, ImGuiWindowFlags flags);
    void update_panel_state(const std::string& panel_id, bool visible, const ImVec2& position, const ImVec2& size);

    // Layout validation
    bool validate_layout() const;
    std::vector<std::string> get_layout_issues() const;

    // Configuration persistence
    bool save_layout_to_file(const std::string& filepath);
    bool load_layout_from_file(const std::string& filepath);

    // Preset management
    std::vector<std::string> get_available_presets() const;
    void delete_preset(const std::string& name);

    // Layout utilities
    ImVec2 calculate_docked_position(const LayoutPanel& panel) const;
    ImVec2 calculate_docked_size(const LayoutPanel& panel) const;
    ImRect calculate_workspace_rect() const;
    bool panels_overlap(const std::string& panel1_id, const std::string& panel2_id) const;

    // Debug and analysis
    void enable_debug_mode(bool enable) { debug_mode_ = enable; }
    void render_debug_overlay();
    void dump_layout_info() const;

private:
    LayoutConfig config_;
    std::vector<LayoutPanel> panels_;
    std::map<std::string, size_t> panel_index_;

    bool needs_relayout_ = true;
    bool debug_mode_ = false;
    bool layout_calculated_ = false;

    // Layout calculation helpers
    void calculate_default_layout();
    void calculate_compact_layout();
    void calculate_focus_layout(const std::string& focus_panel_id);
    void calculate_fullscreen_layout();

    // Panel arrangement
    void arrange_docked_panels();
    void arrange_floating_panels();
    void apply_constraints_to_all_panels();
    void resolve_panel_overlaps();

    // Validation helpers
    bool validate_panel_position(const LayoutPanel& panel) const;
    bool validate_panel_size(const LayoutPanel& panel) const;
    bool validate_panel_constraints(const LayoutPanel& panel) const;

    // Rendering helpers
    void render_panel(LayoutPanel& panel);
    void render_panel_frame(LayoutPanel& panel);
    void render_panel_content(LayoutPanel& panel);
    void render_resize_handles(LayoutPanel& panel);
    void render_dock_indicators(LayoutPanel& panel);

    // Interaction helpers
    void handle_panel_resize(LayoutPanel& panel);
    void handle_panel_move(LayoutPanel& panel);
    void handle_panel_docking(LayoutPanel& panel);
    void handle_panel_collapse(LayoutPanel& panel);

    // Responsive layout helpers
    LayoutConfig::Mode determine_responsive_mode() const;
    void apply_responsive_preset(LayoutConfig::Mode mode);

    // Utility helpers
    std::string generate_unique_panel_id(const std::string& base_id) const;
    ImVec2 constrain_size_to_constraints(const ImVec2& size, const SizeConstraints& constraints) const;
    bool is_point_in_panel(const ImVec2& point, const LayoutPanel& panel) const;

    // State management
    void save_panel_states();
    void restore_panel_states();
    void reset_layout_to_defaults();
};

/**
 * @brief Layout presets for common configurations
 */
class LayoutPresets {
public:
    static void register_default_presets(LayoutManager& manager);
    static LayoutPanel create_sidebar_panel();
    static LayoutPanel create_right_panel();
    static LayoutPanel create_top_ribbon();
    static LayoutPanel create_bottom_status();
    static LayoutPanel create_main_viewport();
    static LayoutPanel create_floating_metrics();
    static LayoutPanel create_settings_dialog();
};

/**
 * @brief Layout utilities and helpers
 */
class LayoutUtils {
public:
    // Position and size utilities
    static ImVec2 calculate_anchor_position(AnchorPosition anchor, const ImRect& bounds);
    static ImVec2 calculate_centered_size(const ImVec2& content_size, const ImRect& bounds);
    static ImRect inflate_rect(const ImRect& rect, float padding);
    static ImRect deflate_rect(const ImRect& rect, float padding);

    // Grid and alignment utilities
    static ImVec2 snap_to_grid(const ImVec2& position, float grid_size);
    static ImVec2 align_to_pixels(const ImVec2& position);
    static ImVec2 calculate_grid_position(int col, int row, float cell_width, float cell_height,
                                         const ImVec2& offset = ImVec2(0, 0));

    // Layout calculations
    static float calculate_aspect_ratio(const ImVec2& size);
    static ImVec2 maintain_aspect_ratio(const ImVec2& current_size, float target_aspect_ratio);
    static ImVec2 fit_within_bounds(const ImVec2& size, const ImRect& bounds, bool maintain_aspect = false);

    // Animation and transitions
    static ImVec2 lerp_position(const ImVec2& start, const ImVec2& end, float t);
    static ImVec2 lerp_size(const ImVec2& start, const ImVec2& end, float t);
    static float ease_in_out(float t);

    // Responsive utilities
    static LayoutConfig::Mode get_responsive_mode_for_size(const ImVec2& window_size,
                                                           float small_breakpoint, float medium_breakpoint);
    static ImVec2 calculate_responsive_panel_size(const ImVec2& window_size, float width_ratio);

    // Conversion utilities
    static ImVec2 ImVec4_to_size(const ImVec4& vec);
    static ImVec4 size_to_ImVec4(const ImVec2& size);
    static ImRect rect_from_position_size(const ImVec2& pos, const ImVec2& size);
};

/**
 * @brief Global layout manager instance
 */
LayoutManager& get_layout_manager();

} // namespace professional
} // namespace gui
} // namespace turbo_snail