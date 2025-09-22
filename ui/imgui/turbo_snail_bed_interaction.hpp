/**
 * @file turbo_snail_bed_interaction.hpp
 * @brief TurboSnail-style 3D bed interaction system
 *
 * Implements complete bed interaction functionality including model manipulation,
 * multi-select, tool actions, and viewport controls matching TurboSnail specification.
 */

#pragma once

#include <imgui.h>
#include <vector>
#include <memory>
#include <functional>
#include "../d3d11_model_viewer.hpp"
#include "../../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

/**
 * @brief Model instance data for bed interaction
 */
struct ModelInstance {
    std::string id;
    std::string name;
    std::string file_path;

    // Transform data
    geometry::Vector3 position;
    geometry::Vector3 rotation;    // Euler angles in degrees
    geometry::Vector3 scale;

    // Visual properties
    ImVec4 color;
    bool selected;
    bool visible;

    // Geometry data
    geometry::Mesh mesh;
    geometry::Mesh::BoundingBox bounds;

    // For multi-selection grouping
    std::string group_id;

    ModelInstance() : position({0, 0, 0}), rotation({0, 0, 0}), scale({1, 1, 1}),
                     selected(false), visible(true), color(1, 1, 1, 1) {}
};

/**
 * @brief Bed viewport configuration
 */
struct BedViewportConfig {
    // Bed dimensions
    float bed_width = 200.0f;
    float bed_height = 200.0f;
    float bed_max_z = 250.0f;

    // Visual settings
    ImVec4 grid_color = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    ImVec4 bed_color = ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    ImVec4 selection_color = ImVec4(0.2f, 0.6f, 1.0f, 1.0f);
    float grid_size = 10.0f;

    // Interaction settings
    float rotation_speed = 0.5f;
    float zoom_speed = 0.1f;
    float pan_speed = 1.0f;
    float snap_to_grid = 1.0f;
    bool snap_enabled = true;

    // Camera settings
    float camera_distance = 400.0f;
    float camera_azimuth = 45.0f;
    float camera_elevation = 30.0f;
    geometry::Vector3 camera_target = {0, 0, 0};

    // View mode
    enum class ViewMode {
        TOP,
        BOTTOM,
        FRONT,
        BACK,
        LEFT,
        RIGHT,
        ISOMETRIC,
        FREE
    } view_mode = ViewMode::TOP;
};

/**
 * @brief Mouse interaction state
 */
struct MouseInteractionState {
    enum class Mode {
        NONE,
        DRAG_MODEL,
        ROTATE_VIEW,
        PAN_VIEW,
        ZOOM_VIEW,
        SELECT_MULTI,
        MEASURE
    } mode = Mode::NONE;

    // Mouse state
    ImVec2 last_mouse_pos;
    bool left_mouse_down = false;
    bool right_mouse_down = false;
    bool middle_mouse_down = false;
    bool ctrl_modifier = false;
    bool shift_modifier = false;
    bool alt_modifier = false;

    // Interaction data
    ModelInstance* selected_model = nullptr;
    geometry::Vector3 drag_start_pos;
    geometry::Vector3 drag_offset;
    float start_rotation_azimuth = 0.0f;
    float start_rotation_elevation = 0.0f;

    // Multi-selection
    ImVec2 selection_start;
    ImVec2 selection_end;
    bool is_selection_active = false;
};

/**
 * @brief Tool action types
 */
enum class ToolAction {
    SELECT,
    MOVE,
    ROTATE,
    SCALE,
    LAY_ON_FACE,
    CUT,
    MIRROR,
    DUPLICATE,
    DELETE,
    PAINT_SUPPORTS,
    PAINT_SEAM,
    PAINT_FUZZY_SKIN,
    MEASURE,
    AUTO_ARRANGE,
    GROUP,
    UNGROUP
};

/**
 * @brief Main bed interaction system
 */
class BedInteractionSystem {
public:
    BedInteractionSystem();
    ~BedInteractionSystem();

    // Main rendering interface
    void render_viewport();
    void render_tool_actions();
    void render_view_controls();
    void render_model_list();

    // Model management
    bool add_model(const std::string& file_path, const std::string& name = "");
    bool remove_model(const std::string& model_id);
    void clear_models();

    // Model selection
    void select_model(const std::string& model_id, bool clear_others = false);
    void select_models(const std::vector<std::string>& model_ids);
    void deselect_all();
    std::vector<std::string> get_selected_models() const;

    // Transform operations
    void move_selected_models(const geometry::Vector3& delta);
    void rotate_selected_models(const geometry::Vector3& delta_degrees);
    void scale_selected_models(const geometry::Vector3& factors);
    void lay_selected_models_on_face();

    // Tool actions
    void set_current_tool(ToolAction tool);
    ToolAction get_current_tool() const { return current_tool_; }

    // Cut operations
    void cut_selected_models(float z_height, bool keep_upper = true, bool keep_lower = true);
    void mirror_selected_models(const geometry::Vector3& axis);

    // Arrangement
    void auto_arrange_models();
    void center_models_on_bed();

    // Group operations
    void group_selected_models(const std::string& group_id);
    void ungroup_models(const std::string& group_id);

    // View controls
    void set_view_mode(BedViewportConfig::ViewMode mode);
    void reset_camera();
    void frame_selected_models();

    // Configuration
    void set_bed_size(float width, float height, float max_z);
    const BedViewportConfig& get_config() const { return config_; }
    BedViewportConfig& get_config() { return config_; }

    // Event callbacks
    void set_on_models_changed(std::function<void()> callback) {
        on_models_changed_ = callback;
    }

    void set_on_selection_changed(std::function<void()> callback) {
        on_selection_changed_ = callback;
    }

    // Model access
    const std::vector<std::unique_ptr<ModelInstance>>& get_models() const { return models_; }
    ModelInstance* find_model(const std::string& model_id);

    // Snapping utilities
    geometry::Vector3 snap_to_grid(const geometry::Vector3& position) const;
    void set_snap_enabled(bool enabled) { config_.snap_enabled = enabled; }
    void set_snap_size(float size) { config_.snap_to_grid = size; }

private:
    // Core components
    BedViewportConfig config_;
    MouseInteractionState mouse_state_;
    std::vector<std::unique_ptr<ModelInstance>> models_;
    ToolAction current_tool_ = ToolAction::SELECT;

    // Rendering state
    bool viewport_focused_ = false;
    ImVec2 viewport_size_;
    ImVec2 viewport_pos_;

    // Event callbacks
    std::function<void()> on_models_changed_;
    std::function<void()> on_selection_changed_;

    // Rendering methods
    void render_bed_grid();
    void render_bed_axes();
    void render_models();
    void render_selection_box();
    void render_model(const ModelInstance& model);
    void render_model_bounding_box(const ModelInstance& model);
    void render_model_origin(const ModelInstance& model);

    // Interaction handling
    void handle_mouse_input();
    void handle_tool_mouse_click(const ImVec2& mouse_pos);
    void handle_keyboard_input();
    void process_model_drag();
    void process_view_rotation();
    void process_view_pan();
    void process_view_zoom();
    void process_multi_selection();

    // Geometry utilities
    geometry::Vector3 screen_to_world(const ImVec2& screen_pos) const;
    ImVec2 world_to_screen(const geometry::Vector3& world_pos) const;
    bool is_point_in_viewport(const ImVec2& point) const;
    ModelInstance* pick_model_at_screen(const ImVec2& screen_pos);

    // Transform utilities
    geometry::Matrix4 create_model_matrix(const ModelInstance& model) const;
    geometry::Vector3 transform_point(const geometry::Vector3& point, const geometry::Matrix4& matrix) const;

    // Tool action implementations
    void duplicate_selected_models();
    void delete_selected_models();
    void auto_arrange_internal();

    // Validation and constraints
    void constrain_models_to_bed();
    bool is_model_on_bed(const ModelInstance& model) const;
    geometry::Vector3 get_model_bottom_center(const ModelInstance& model) const;
};

/**
 * @brief Tool action button widget
 */
class ToolButtonWidget {
public:
    static bool render_tool_button(const char* label, ToolAction tool, ToolAction current_tool,
                                  const char* tooltip = nullptr);
    static void render_tool_separator();
};

/**
 * @brief View control widget
 */
class ViewControlWidget {
public:
    static void render_view_controls(BedInteractionSystem& system);
    static void render_camera_controls(BedInteractionSystem& system);
    static void render_snap_controls(BedInteractionSystem& system);
};

/**
 * @brief Model list widget
 */
class ModelListWidget {
public:
    static void render_model_list(BedInteractionSystem& system);
    static void render_model_item(BedInteractionSystem& system, ModelInstance& model);
    static void render_model_context_menu(BedInteractionSystem& system, ModelInstance& model);
};

/**
 * @brief Transform gizmo widget
 */
class TransformGizmoWidget {
public:
    static void render_transform_gizmo(BedInteractionSystem& system, ModelInstance& model);
    static bool render_position_gizmo(ModelInstance& model);
    static bool render_rotation_gizmo(ModelInstance& model);
    static bool render_scale_gizmo(ModelInstance& model);
};

/**
 * @bed Statistics and information widget
 */
class BedInfoWidget {
public:
    static void render_bed_info(const BedInteractionSystem& system);
    static void render_selection_info(const BedInteractionSystem& system);
    static void render_bed_stats(const BedInteractionSystem& system);
};

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail