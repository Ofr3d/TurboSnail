/**
 * @file turbo_snail_bed_interaction.cpp
 * @brief Implementation of TurboSnail-style 3D bed interaction system
 */

#include "turbo_snail_bed_interaction.hpp"
#include "../../utils/logging.hpp"
#include "../../io/multi_format_loader.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

// ================================================================
// MAIN BED INTERACTION SYSTEM IMPLEMENTATION
// ================================================================

BedInteractionSystem::BedInteractionSystem() {
    auto& logger = utils::Logger::instance();
    logger.debug("BedInteractionSystem initialized");
}

BedInteractionSystem::~BedInteractionSystem() {
}

void BedInteractionSystem::render_viewport() {
    // Begin viewport window
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);

    if (ImGui::Begin("Bed Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        // Get viewport size and position
        viewport_pos_ = ImGui::GetCursorScreenPos();
        viewport_size_ = ImGui::GetContentRegionAvail();
        viewport_focused_ = ImGui::IsWindowFocused();

        // Create child window for the viewport content
        ImGui::BeginChild("BedViewportContent", viewport_size_, false,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        // Render bed and grid
        render_bed_grid();
        render_bed_axes();

        // Render models
        render_models();

        // Render selection box for multi-selection
        if (mouse_state_.is_selection_active) {
            render_selection_box();
        }

        // Handle input
        handle_mouse_input();
        handle_keyboard_input();

        ImGui::EndChild();

        // Render viewport overlay controls
        render_view_controls();
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
}

void BedInteractionSystem::render_tool_actions() {
    // Tool action panel (top-left of bed)
    ImGui::SetNextWindowPos(ImVec2(viewport_pos_.x + 10, viewport_pos_.y + 10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(250, 100), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.8f));

    if (ImGui::Begin("Tool Actions", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));

        // First row: Primary tools
        ToolButtonWidget::render_tool_button("🔍", ToolAction::SELECT, current_tool_, "Select Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("✋", ToolAction::MOVE, current_tool_, "Move Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🔄", ToolAction::ROTATE, current_tool_, "Rotate Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("📏", ToolAction::SCALE, current_tool_, "Scale Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🔽", ToolAction::LAY_ON_FACE, current_tool_, "Lay on Face");

        // Second row: Additional tools
        ToolButtonWidget::render_tool_button("✂️", ToolAction::CUT, current_tool_, "Cut Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🪞", ToolAction::MIRROR, current_tool_, "Mirror Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("📋", ToolAction::DUPLICATE, current_tool_, "Duplicate Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🗑️", ToolAction::DELETE, current_tool_, "Delete Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("📐", ToolAction::MEASURE, current_tool_, "Measure Tool");

        // Third row: Arrangement tools
        ToolButtonWidget::render_tool_button("📦", ToolAction::AUTO_ARRANGE, current_tool_, "Auto Arrange");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🔗", ToolAction::GROUP, current_tool_, "Group Tool");
        ImGui::SameLine();
        ToolButtonWidget::render_tool_button("🔓", ToolAction::UNGROUP, current_tool_, "Ungroup Tool");

        ImGui::PopStyleVar();
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void BedInteractionSystem::render_view_controls() {
    // View controls (top-right of bed)
    float control_width = 150;
    float control_height = 80;
    ImGui::SetNextWindowPos(ImVec2(viewport_pos_.x + viewport_size_.x - control_width - 10, viewport_pos_.y + 10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(control_width, control_height), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.8f));

    if (ImGui::Begin("View Controls", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ViewControlWidget::render_view_controls(*this);
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void BedInteractionSystem::render_model_list() {
    // Model list panel (right side)
    float list_width = 250;
    ImGui::SetNextWindowPos(ImVec2(viewport_pos_.x + viewport_size_.x - list_width - 10, viewport_pos_.y + 100), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(list_width, 300), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.8f));

    if (ImGui::Begin("Models", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ModelListWidget::render_model_list(*this);
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

// ================================================================
// MODEL MANAGEMENT
// ================================================================

bool BedInteractionSystem::add_model(const std::string& file_path, const std::string& name) {
    auto& logger = utils::Logger::instance();
    logger.debug("Adding model: " + file_path);

    try {
        // Load the model
        io::MultiFormatLoader loader;
        io::LoadingParameters params;
        params.repair_mesh = true;
        params.validate_normals = true;
        params.scale_to_mm = true;

        auto loaded_model = loader.load_model(file_path, params);

        if (!loaded_model.is_valid()) {
            logger.error("Failed to load model: " + file_path);
            return false;
        }

        // Create model instance
        auto model = std::make_unique<ModelInstance>();
        model->id = "model_" + std::to_string(models_.size());
        model->name = name.empty() ? std::filesystem::path(file_path).stem().string() : name;
        model->file_path = file_path;
        model->mesh = loaded_model.mesh;
        model->bounds = loaded_model.mesh.get_bounding_box();

        // Position model on bed
        geometry::Vector3 bed_center = {config_.bed_width / 2, config_.bed_height / 2, 0};
        model->position = bed_center;
        model->position.z = model->bounds.min_point.z; // Place on bed

        models_.push_back(std::move(model));

        logger.info("Model added successfully: " + model->name);
        if (on_models_changed_) on_models_changed_();

        return true;

    } catch (const std::exception& e) {
        logger.error("Error adding model: " + std::string(e.what()));
        return false;
    }
}

bool BedInteractionSystem::remove_model(const std::string& model_id) {
    auto it = std::find_if(models_.begin(), models_.end(),
        [&model_id](const auto& model) { return model->id == model_id; });

    if (it != models_.end()) {
        models_.erase(it);
        if (on_models_changed_) on_models_changed_();
        return true;
    }
    return false;
}

void BedInteractionSystem::clear_models() {
    models_.clear();
    if (on_models_changed_) on_models_changed_();
}

// ================================================================
// SELECTION MANAGEMENT
// ================================================================

void BedInteractionSystem::select_model(const std::string& model_id, bool clear_others) {
    if (clear_others) {
        deselect_all();
    }

    auto model = find_model(model_id);
    if (model) {
        model->selected = true;
        if (on_selection_changed_) on_selection_changed_();
    }
}

void BedInteractionSystem::select_models(const std::vector<std::string>& model_ids) {
    deselect_all();
    for (const auto& id : model_ids) {
        select_model(id, false);
    }
}

void BedInteractionSystem::deselect_all() {
    for (auto& model : models_) {
        model->selected = false;
    }
    if (on_selection_changed_) on_selection_changed_();
}

std::vector<std::string> BedInteractionSystem::get_selected_models() const {
    std::vector<std::string> selected;
    for (const auto& model : models_) {
        if (model->selected) {
            selected.push_back(model->id);
        }
    }
    return selected;
}

ModelInstance* BedInteractionSystem::find_model(const std::string& model_id) {
    auto it = std::find_if(models_.begin(), models_.end(),
        [&model_id](const auto& model) { return model->id == model_id; });
    return (it != models_.end()) ? it->get() : nullptr;
}

// ================================================================
// TRANSFORM OPERATIONS
// ================================================================

void BedInteractionSystem::move_selected_models(const geometry::Vector3& delta) {
    for (auto& model : models_) {
        if (model->selected) {
            model->position = model->position + delta;

            // Apply snapping if enabled
            if (config_.snap_enabled) {
                model->position = snap_to_grid(model->position);
            }
        }
    }
    constrain_models_to_bed();
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::rotate_selected_models(const geometry::Vector3& delta_degrees) {
    for (auto& model : models_) {
        if (model->selected) {
            model->rotation = model->rotation + delta_degrees;
        }
    }
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::scale_selected_models(const geometry::Vector3& factors) {
    for (auto& model : models_) {
        if (model->selected) {
            model->scale = geometry::Vector3(
                model->scale.x * factors.x,
                model->scale.y * factors.y,
                model->scale.z * factors.z
            );
        }
    }
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::lay_selected_models_on_face() {
    for (auto& model : models_) {
        if (model->selected) {
            // Find the lowest face and orient it to face down
            // For now, simple implementation - just ensure bottom face is on bed
            model->position.z = model->bounds.min_point.z;
            model->rotation = geometry::Vector3(0, 0, 0); // Reset rotation
        }
    }
    constrain_models_to_bed();
    if (on_models_changed_) on_models_changed_();
}

// ================================================================
// TOOL ACTIONS
// ================================================================

void BedInteractionSystem::set_current_tool(ToolAction tool) {
    current_tool_ = tool;
    mouse_state_.mode = MouseInteractionState::Mode::NONE;
}

void BedInteractionSystem::cut_selected_models(float z_height, bool keep_upper, bool keep_lower) {
    // This would implement cutting models at a specific Z height
    // For now, placeholder implementation
    auto& logger = utils::Logger::instance();
    logger.debug("Cut models at Z=" + std::to_string(z_height) +
                " (upper=" + (keep_upper ? "true" : "false") +
                ", lower=" + (keep_lower ? "true" : "false") + ")");

    // TODO: Implement actual cutting logic using mesh plane intersection
}

void BedInteractionSystem::mirror_selected_models(const geometry::Vector3& axis) {
    for (auto& model : models_) {
        if (model->selected) {
            if (axis.x != 0) model->scale.x *= -1;
            if (axis.y != 0) model->scale.y *= -1;
            if (axis.z != 0) model->scale.z *= -1;
        }
    }
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::auto_arrange_models() {
    auto_arrange_internal();
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::center_models_on_bed() {
    geometry::Vector3 bed_center = {config_.bed_width / 2, config_.bed_height / 2, 0};

    // Calculate center of selected models
    geometry::Vector3 center = {0, 0, 0};
    int count = 0;
    for (const auto& model : models_) {
        if (model->selected) {
            auto model_center = get_model_bottom_center(*model);
            center = center + model_center;
            count++;
        }
    }

    if (count > 0) {
        center = geometry::Vector3(center.x / count, center.y / count, center.z / count);
        geometry::Vector3 offset = bed_center - center;
        move_selected_models(offset);
    }
}

// ================================================================
// VIEW CONTROLS
// ================================================================

void BedInteractionSystem::set_view_mode(BedViewportConfig::ViewMode mode) {
    config_.view_mode = mode;

    // Set camera position based on view mode
    switch (mode) {
        case BedViewportConfig::ViewMode::TOP:
            config_.camera_azimuth = 0;
            config_.camera_elevation = 90;
            break;
        case BedViewportConfig::ViewMode::BOTTOM:
            config_.camera_azimuth = 0;
            config_.camera_elevation = -90;
            break;
        case BedViewportConfig::ViewMode::FRONT:
            config_.camera_azimuth = 0;
            config_.camera_elevation = 0;
            break;
        case BedViewportConfig::ViewMode::ISOMETRIC:
            config_.camera_azimuth = 45;
            config_.camera_elevation = 35.264;
            break;
        default:
            break;
    }
}

void BedInteractionSystem::reset_camera() {
    config_.camera_distance = 400.0f;
    config_.camera_azimuth = 45.0f;
    config_.camera_elevation = 30.0f;
    config_.camera_target = {0, 0, 0};
}

void BedInteractionSystem::frame_selected_models() {
    if (models_.empty()) return;

    // Calculate bounds of selected models
    geometry::Vector3 min_bound = {FLT_MAX, FLT_MAX, FLT_MAX};
    geometry::Vector3 max_bound = {-FLT_MAX, -FLT_MAX, -FLT_MAX};

    int selected_count = 0;
    for (const auto& model : models_) {
        if (model->selected) {
            auto model_matrix = create_model_matrix(*model);
            auto bounds = model->bounds;

            // Transform bounds by model matrix
            // (Simplified - should transform all 8 corners)
            geometry::Vector3 corners[8] = {
                {bounds.min_point.x, bounds.min_point.y, bounds.min_point.z},
                {bounds.max_point.x, bounds.min_point.y, bounds.min_point.z},
                {bounds.min_point.x, bounds.max_point.y, bounds.min_point.z},
                {bounds.max_point.x, bounds.max_point.y, bounds.min_point.z},
                {bounds.min_point.x, bounds.min_point.y, bounds.max_point.z},
                {bounds.max_point.x, bounds.min_point.y, bounds.max_point.z},
                {bounds.min_point.x, bounds.max_point.y, bounds.max_point.z},
                {bounds.max_point.x, bounds.max_point.y, bounds.max_point.z}
            };

            for (const auto& corner : corners) {
                auto transformed = transform_point(corner, model_matrix);
                min_bound.x = std::min(min_bound.x, transformed.x);
                min_bound.y = std::min(min_bound.y, transformed.y);
                min_bound.z = std::min(min_bound.z, transformed.z);
                max_bound.x = std::max(max_bound.x, transformed.x);
                max_bound.y = std::max(max_bound.y, transformed.y);
                max_bound.z = std::max(max_bound.z, transformed.z);
            }
            selected_count++;
        }
    }

    if (selected_count > 0) {
        // Set camera target to center of bounds
        config_.camera_target = geometry::Vector3(
            (min_bound.x + max_bound.x) / 2,
            (min_bound.y + max_bound.y) / 2,
            (min_bound.z + max_bound.z) / 2
        );

        // Adjust camera distance to fit all models
        float bounds_size = std::max({
            max_bound.x - min_bound.x,
            max_bound.y - min_bound.y,
            max_bound.z - min_bound.z
        });
        config_.camera_distance = bounds_size * 1.5f;
    }
}

// ================================================================
// CONFIGURATION
// ================================================================

void BedInteractionSystem::set_bed_size(float width, float height, float max_z) {
    config_.bed_width = width;
    config_.bed_height = height;
    config_.bed_max_z = max_z;
}

// ================================================================
// RENDERING METHODS
// ================================================================

void BedInteractionSystem::render_bed_grid() {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Calculate grid bounds
    float grid_start_x = -config_.bed_width / 2;
    float grid_end_x = config_.bed_width / 2;
    float grid_start_y = -config_.bed_height / 2;
    float grid_end_y = config_.bed_height / 2;

    // Transform to screen coordinates
    auto to_screen = [&](float x, float y) -> ImVec2 {
        return world_to_screen({x, y, 0});
    };

    // Draw bed background
    ImVec2 bed_corners[4] = {
        to_screen(grid_start_x, grid_start_y),
        to_screen(grid_end_x, grid_start_y),
        to_screen(grid_end_x, grid_end_y),
        to_screen(grid_start_x, grid_end_y)
    };
    draw_list->AddConvexPolyFilled(bed_corners, 4, ImGui::ColorConvertFloat4ToU32(config_.bed_color));

    // Draw grid lines
    for (float x = grid_start_x; x <= grid_end_x; x += config_.grid_size) {
        ImVec2 start = to_screen(x, grid_start_y);
        ImVec2 end = to_screen(x, grid_end_y);
        draw_list->AddLine(start, end, ImGui::ColorConvertFloat4ToU32(config_.grid_color), 1.0f);
    }

    for (float y = grid_start_y; y <= grid_end_y; y += config_.grid_size) {
        ImVec2 start = to_screen(grid_start_x, y);
        ImVec2 end = to_screen(grid_end_x, y);
        draw_list->AddLine(start, end, ImGui::ColorConvertFloat4ToU32(config_.grid_color), 1.0f);
    }

    // Draw bed border
    draw_list->AddPolyline(bed_corners, 4, ImGui::ColorConvertFloat4ToU32(ImVec4(0, 0, 0, 1)), 0, 2.0f);
}

void BedInteractionSystem::render_bed_axes() {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Draw XYZ axes at bottom-left of bed
    float axis_size = 20.0f;
    float axis_start_x = -config_.bed_width / 2 + 30;
    float axis_start_y = -config_.bed_height / 2 + 30;

    ImVec2 origin = world_to_screen({axis_start_x, axis_start_y, 0});
    ImVec2 x_end = world_to_screen({axis_start_x + axis_size, axis_start_y, 0});
    ImVec2 y_end = world_to_screen({axis_start_x, axis_start_y + axis_size, 0});

    // X axis (red)
    draw_list->AddLine(origin, x_end, IM_COL32(255, 0, 0, 255), 3.0f);
    draw_list->AddText(x_end, IM_COL32(255, 0, 0, 255), "X");

    // Y axis (green)
    draw_list->AddLine(origin, y_end, IM_COL32(0, 255, 0, 255), 3.0f);
    draw_list->AddText(y_end, IM_COL32(0, 255, 0, 255), "Y");

    // Z axis (blue) - drawn pointing up from origin
    ImVec2 z_end = ImVec2(origin.x, origin.y - axis_size);
    draw_list->AddLine(origin, z_end, IM_COL32(0, 0, 255, 255), 3.0f);
    draw_list->AddText(z_end, IM_COL32(0, 0, 255, 255), "Z");
}

void BedInteractionSystem::render_models() {
    for (const auto& model : models_) {
        if (model->visible) {
            render_model(*model);

            // Render selection box if selected
            if (model->selected) {
                render_model_bounding_box(*model);
            }

            // Render origin point for selected models
            if (model->selected && current_tool_ == ToolAction::MOVE) {
                render_model_origin(*model);
            }
        }
    }
}

void BedInteractionSystem::render_model(const ModelInstance& model) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // For now, render a simple rectangle representing the model's bounding box
    // In a full implementation, this would render the actual mesh
    auto model_matrix = create_model_matrix(model);
    auto bounds = model.bounds;

    // Transform bounding box corners to world space
    geometry::Vector3 corners[8] = {
        {bounds.min_point.x, bounds.min_point.y, bounds.min_point.z},
        {bounds.max_point.x, bounds.min_point.y, bounds.min_point.z},
        {bounds.max_point.x, bounds.max_point.y, bounds.min_point.z},
        {bounds.min_point.x, bounds.max_point.y, bounds.min_point.z},
        {bounds.min_point.x, bounds.min_point.y, bounds.max_point.z},
        {bounds.max_point.x, bounds.min_point.y, bounds.max_point.z},
        {bounds.max_point.x, bounds.max_point.y, bounds.max_point.z},
        {bounds.min_point.x, bounds.max_point.y, bounds.max_point.z}
    };

    // Project to screen space (top-down view for now)
    ImVec2 screen_points[8];
    for (int i = 0; i < 8; ++i) {
        auto world_pos = transform_point(corners[i], model_matrix);
        screen_points[i] = world_to_screen(world_pos);
    }

    // Draw model base (bottom face)
    ImVec2 base_points[4] = {screen_points[0], screen_points[1], screen_points[2], screen_points[3]};
    ImU32 model_color = ImGui::ColorConvertFloat4ToU32(model.color);
    draw_list->AddConvexPolyFilled(base_points, 4, model_color);

    // Draw model outline
    draw_list->AddPolyline(base_points, 4, IM_COL32(0, 0, 0, 255), 0, 1.0f);

    // Draw model name
    ImVec2 center = ImVec2(
        (screen_points[0].x + screen_points[2].x) / 2,
        (screen_points[0].y + screen_points[2].y) / 2
    );
    draw_list->AddText(center, IM_COL32(0, 0, 0, 255), model.name.c_str());
}

void BedInteractionSystem::render_model_bounding_box(const ModelInstance& model) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    auto model_matrix = create_model_matrix(model);
    auto bounds = model.bounds;

    // Transform bounding box corners
    geometry::Vector3 corners[8] = {
        {bounds.min_point.x, bounds.min_point.y, bounds.min_point.z},
        {bounds.max_point.x, bounds.min_point.y, bounds.min_point.z},
        {bounds.max_point.x, bounds.max_point.y, bounds.min_point.z},
        {bounds.min_point.x, bounds.max_point.y, bounds.min_point.z},
        {bounds.min_point.x, bounds.min_point.y, bounds.max_point.z},
        {bounds.max_point.x, bounds.min_point.y, bounds.max_point.z},
        {bounds.max_point.x, bounds.max_point.y, bounds.max_point.z},
        {bounds.min_point.x, bounds.max_point.y, bounds.max_point.z}
    };

    // Project to screen space
    ImVec2 screen_points[8];
    for (int i = 0; i < 8; ++i) {
        auto world_pos = transform_point(corners[i], model_matrix);
        screen_points[i] = world_to_screen(world_pos);
    }

    // Draw selection box
    ImU32 selection_color = ImGui::ColorConvertFloat4ToU32(config_.selection_color);

    // Bottom face
    ImVec2 bottom_face[4] = {screen_points[0], screen_points[1], screen_points[2], screen_points[3]};
    draw_list->AddPolyline(bottom_face, 4, selection_color, 0, 2.0f);

    // Top face
    ImVec2 top_face[4] = {screen_points[4], screen_points[5], screen_points[6], screen_points[7]};
    draw_list->AddPolyline(top_face, 4, selection_color, 0, 2.0f);

    // Vertical edges
    for (int i = 0; i < 4; ++i) {
        draw_list->AddLine(screen_points[i], screen_points[i + 4], selection_color, 2.0f);
    }
}

void BedInteractionSystem::render_model_origin(const ModelInstance& model) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    ImVec2 origin_screen = world_to_screen(model.position);

    // Draw crosshair at origin
    float cross_size = 10.0f;
    draw_list->AddLine(
        ImVec2(origin_screen.x - cross_size, origin_screen.y),
        ImVec2(origin_screen.x + cross_size, origin_screen.y),
        IM_COL32(255, 0, 0, 255), 2.0f
    );
    draw_list->AddLine(
        ImVec2(origin_screen.x, origin_screen.y - cross_size),
        ImVec2(origin_screen.x, origin_screen.y + cross_size),
        IM_COL32(255, 0, 0, 255), 2.0f
    );
}

void BedInteractionSystem::render_selection_box() {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Draw selection rectangle
    ImVec2 min = ImVec2(
        std::min(mouse_state_.selection_start.x, mouse_state_.selection_end.x),
        std::min(mouse_state_.selection_start.y, mouse_state_.selection_end.y)
    );
    ImVec2 max = ImVec2(
        std::max(mouse_state_.selection_start.x, mouse_state_.selection_end.x),
        std::max(mouse_state_.selection_start.y, mouse_state_.selection_end.y)
    );

    draw_list->AddRect(min, max, IM_COL32(100, 150, 255, 100), 0.0f, 0, 2.0f);
}

// ================================================================
// INPUT HANDLING
// ================================================================

void BedInteractionSystem::handle_mouse_input() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse_pos = ImGui::GetMousePos();

    // Update modifier keys
    mouse_state_.ctrl_modifier = io.KeyCtrl;
    mouse_state_.shift_modifier = io.KeyShift;
    mouse_state_.alt_modifier = io.KeyAlt;

    // Handle mouse button events based on current tool
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        mouse_state_.left_mouse_down = true;
        mouse_state_.last_mouse_pos = mouse_pos;

        if (viewport_focused_) {
            handle_tool_mouse_click(mouse_pos);
        }
    } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        mouse_state_.left_mouse_down = false;
        mouse_state_.mode = MouseInteractionState::Mode::NONE;
        mouse_state_.is_selection_active = false;
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        mouse_state_.right_mouse_down = true;
        mouse_state_.last_mouse_pos = mouse_pos;
        mouse_state_.mode = MouseInteractionState::Mode::PAN_VIEW;
    } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
        mouse_state_.right_mouse_down = false;
        mouse_state_.mode = MouseInteractionState::Mode::NONE;
    }

    // Handle mouse wheel for zoom
    if (viewport_focused_ && io.MouseWheel != 0.0f) {
        mouse_state_.mode = MouseInteractionState::Mode::ZOOM_VIEW;
        process_view_zoom();
    }

    // Process active interactions
    switch (mouse_state_.mode) {
        case MouseInteractionState::Mode::DRAG_MODEL:
            process_model_drag();
            break;
        case MouseInteractionState::Mode::ROTATE_VIEW:
            process_view_rotation();
            break;
        case MouseInteractionState::Mode::PAN_VIEW:
            process_view_pan();
            break;
        case MouseInteractionState::Mode::SELECT_MULTI:
            process_multi_selection();
            break;
        default:
            break;
    }

    // Update last mouse position
    mouse_state_.last_mouse_pos = mouse_pos;
}

void BedInteractionSystem::handle_tool_mouse_click(const ImVec2& mouse_pos) {
    switch (current_tool_) {
        case ToolAction::SELECT:
            if (mouse_state_.ctrl_modifier) {
                // Multi-selection mode
                mouse_state_.mode = MouseInteractionState::Mode::SELECT_MULTI;
                mouse_state_.selection_start = mouse_pos;
                mouse_state_.selection_end = mouse_pos;
                mouse_state_.is_selection_active = true;
            } else {
                // Single selection
                ModelInstance* picked_model = pick_model_at_screen(mouse_pos);

                if (picked_model) {
                    if (!picked_model->selected && !mouse_state_.shift_modifier) {
                        deselect_all();
                    }
                    picked_model->selected = !picked_model->selected;
                    mouse_state_.selected_model = picked_model;
                    mouse_state_.drag_start_pos = picked_model->position;
                    mouse_state_.mode = MouseInteractionState::Mode::DRAG_MODEL;
                } else {
                    if (!mouse_state_.shift_modifier) {
                        deselect_all();
                    }
                    mouse_state_.mode = MouseInteractionState::Mode::ROTATE_VIEW;
                }
            }
            break;

        case ToolAction::MOVE:
        case ToolAction::ROTATE:
        case ToolAction::SCALE:
            // Pick model for transformation
            if (!mouse_state_.shift_modifier) {
                deselect_all();
            }
            {
                ModelInstance* picked_model = pick_model_at_screen(mouse_pos);
                if (picked_model) {
                    picked_model->selected = true;
                    mouse_state_.selected_model = picked_model;
                    mouse_state_.drag_start_pos = picked_model->position;
                    mouse_state_.mode = MouseInteractionState::Mode::DRAG_MODEL;
                }
            }
            break;

        case ToolAction::DELETE:
            // Delete model under cursor
            {
                ModelInstance* picked_model = pick_model_at_screen(mouse_pos);
                if (picked_model) {
                    remove_model(picked_model->id);
                }
            }
            break;

        case ToolAction::DUPLICATE:
            // Duplicate model under cursor
            {
                ModelInstance* picked_model = pick_model_at_screen(mouse_pos);
                if (picked_model) {
                    picked_model->selected = true;
                    duplicate_selected_models();
                }
            }
            break;

        case ToolAction::LAY_ON_FACE:
            // Lay model on face
            {
                ModelInstance* picked_model = pick_model_at_screen(mouse_pos);
                if (picked_model) {
                    picked_model->selected = true;
                    lay_selected_models_on_face();
                }
            }
            break;

        case ToolAction::MEASURE:
            // Start measurement
            mouse_state_.mode = MouseInteractionState::Mode::MEASURE;
            break;

        default:
            // Default to view rotation for other tools
            if (!mouse_state_.shift_modifier) {
                deselect_all();
            }
            mouse_state_.mode = MouseInteractionState::Mode::ROTATE_VIEW;
            break;
    }
}

void BedInteractionSystem::handle_keyboard_input() {
    ImGuiIO& io = ImGui::GetIO();

    // Delete selected models
    if (io.KeysDown[ImGuiKey_Delete] && io.KeysDownDuration[ImGuiKey_Delete] == 0.0f) {
        delete_selected_models();
    }

    // Frame selected models
    if (io.KeysDown[ImGuiKey_F] && io.KeysDownDuration[ImGuiKey_F] == 0.0f) {
        frame_selected_models();
    }

    // Auto-arrange
    if (io.KeysDown[ImGuiKey_A] && io.KeyCtrl && io.KeysDownDuration[ImGuiKey_A] == 0.0f) {
        auto_arrange_models();
    }

    // Select all
    if (io.KeysDown[ImGuiKey_A] && io.KeyCtrl && io.KeyShift && io.KeysDownDuration[ImGuiKey_A] == 0.0f) {
        for (auto& model : models_) {
            model->selected = true;
        }
        if (on_selection_changed_) on_selection_changed_();
    }

    // Deselect all
    if (io.KeysDown[ImGuiKey_Escape]) {
        deselect_all();
    }
}

void BedInteractionSystem::process_model_drag() {
    if (!mouse_state_.selected_model) return;

    ImVec2 current_mouse = ImGui::GetMousePos();
    ImVec2 delta = ImVec2(
        current_mouse.x - mouse_state_.last_mouse_pos.x,
        current_mouse.y - mouse_state_.last_mouse_pos.y
    );

    // Convert screen delta to world delta
    float world_delta_x = delta.x * 0.5f; // Scale factor
    float world_delta_y = -delta.y * 0.5f; // Invert Y

    geometry::Vector3 world_delta = {world_delta_x, world_delta_y, 0};

    // Apply movement to selected models
    move_selected_models(world_delta);
}

void BedInteractionSystem::process_view_rotation() {
    if (!mouse_state_.left_mouse_down) return;

    ImVec2 current_mouse = ImGui::GetMousePos();
    ImVec2 delta = ImVec2(
        current_mouse.x - mouse_state_.last_mouse_pos.x,
        current_mouse.y - mouse_state_.last_mouse_pos.y
    );

    config_.camera_azimuth += delta.x * config_.rotation_speed;
    config_.camera_elevation += delta.y * config_.rotation_speed;

    // Clamp elevation
    config_.camera_elevation = std::clamp(config_.camera_elevation, -89.0f, 89.0f);
}

void BedInteractionSystem::process_view_pan() {
    if (!mouse_state_.right_mouse_down) return;

    ImVec2 current_mouse = ImGui::GetMousePos();
    ImVec2 delta = ImVec2(
        current_mouse.x - mouse_state_.last_mouse_pos.x,
        current_mouse.y - mouse_state_.last_mouse_pos.y
    );

    float pan_x = delta.x * config_.pan_speed;
    float pan_y = delta.y * config_.pan_speed;

    config_.camera_target.x -= pan_x;
    config_.camera_target.y += pan_y;
}

void BedInteractionSystem::process_view_zoom() {
    ImGuiIO& io = ImGui::GetIO();
    float zoom_factor = 1.0f + io.MouseWheel * config_.zoom_speed;
    config_.camera_distance /= zoom_factor;
    config_.camera_distance = std::clamp(config_.camera_distance, 50.0f, 1000.0f);
}

void BedInteractionSystem::process_multi_selection() {
    mouse_state_.selection_end = ImGui::GetMousePos();

    // Select models within the selection rectangle
    for (auto& model : models_) {
        ImVec2 model_screen = world_to_screen(model->position);

        bool in_selection = model_screen.x >= std::min(mouse_state_.selection_start.x, mouse_state_.selection_end.x) &&
                           model_screen.x <= std::max(mouse_state_.selection_start.x, mouse_state_.selection_end.x) &&
                           model_screen.y >= std::min(mouse_state_.selection_start.y, mouse_state_.selection_end.y) &&
                           model_screen.y <= std::max(mouse_state_.selection_start.y, mouse_state_.selection_end.y);

        if (in_selection) {
            model->selected = true;
        }
    }
}

// ================================================================
// GEOMETRY UTILITIES
// ================================================================

geometry::Vector3 BedInteractionSystem::screen_to_world(const ImVec2& screen_pos) const {
    // Simplified screen to world conversion for top-down view
    float world_x = (screen_pos.x - viewport_pos_.x - viewport_size_.x / 2) * 0.5f + config_.camera_target.x;
    float world_y = -(screen_pos.y - viewport_pos_.y - viewport_size_.y / 2) * 0.5f + config_.camera_target.y;
    return {world_x, world_y, 0};
}

ImVec2 BedInteractionSystem::world_to_screen(const geometry::Vector3& world_pos) const {
    // Simplified world to screen conversion for top-down view
    float screen_x = (world_pos.x - config_.camera_target.x) * 2.0f + viewport_pos_.x + viewport_size_.x / 2;
    float screen_y = -(world_pos.y - config_.camera_target.y) * 2.0f + viewport_pos_.y + viewport_size_.y / 2;
    return {screen_x, screen_y};
}

bool BedInteractionSystem::is_point_in_viewport(const ImVec2& point) const {
    return point.x >= viewport_pos_.x && point.x <= viewport_pos_.x + viewport_size_.x &&
           point.y >= viewport_pos_.y && point.y <= viewport_pos_.y + viewport_size_.y;
}

ModelInstance* BedInteractionSystem::pick_model_at_screen(const ImVec2& screen_pos) {
    // Simple picking - find model whose position is closest to mouse
    ModelInstance* closest_model = nullptr;
    float closest_distance = FLT_MAX;

    for (auto& model : models_) {
        if (!model->visible) continue;

        ImVec2 model_screen = world_to_screen(model->position);
        float distance = sqrt(pow(screen_pos.x - model_screen.x, 2) + pow(screen_pos.y - model_screen.y, 2));

        if (distance < 30.0f && distance < closest_distance) { // 30 pixel threshold
            closest_distance = distance;
            closest_model = model.get();
        }
    }

    return closest_model;
}

geometry::Matrix4 BedInteractionSystem::create_model_matrix(const ModelInstance& model) const {
    // Create transformation matrix: Translation * Rotation * Scale
    geometry::Matrix4 translation = geometry::Matrix4::translation(
        model.position.x, model.position.y, model.position.z);

    // Convert rotation from degrees to radians
    double rx = model.rotation.x * M_PI / 180.0;
    double ry = model.rotation.y * M_PI / 180.0;
    double rz = model.rotation.z * M_PI / 180.0;

    geometry::Matrix4 rotation_x = geometry::Matrix4::rotation_x(rx);
    geometry::Matrix4 rotation_y = geometry::Matrix4::rotation_y(ry);
    geometry::Matrix4 rotation_z = geometry::Matrix4::rotation_z(rz);

    geometry::Matrix4 scale = geometry::Matrix4::scale(
        model.scale.x, model.scale.y, model.scale.z);

    // Combine transformations: T * Rz * Ry * Rx * S
    return translation * rotation_z * rotation_y * rotation_x * scale;
}

geometry::Vector3 BedInteractionSystem::transform_point(const geometry::Vector3& point, const geometry::Matrix4& matrix) const {
    // Transform point by matrix (assuming homogeneous coordinates)
    double x = point.x * matrix.m[0][0] + point.y * matrix.m[0][1] + point.z * matrix.m[0][2] + matrix.m[0][3];
    double y = point.x * matrix.m[1][0] + point.y * matrix.m[1][1] + point.z * matrix.m[1][2] + matrix.m[1][3];
    double z = point.x * matrix.m[2][0] + point.y * matrix.m[2][1] + point.z * matrix.m[2][2] + matrix.m[2][3];
    double w = point.x * matrix.m[3][0] + point.y * matrix.m[3][1] + point.z * matrix.m[3][2] + matrix.m[3][3];

    if (w != 0) {
        return geometry::Vector3(x / w, y / w, z / w);
    }
    return geometry::Vector3(x, y, z);
}

// ================================================================
// TOOL ACTION IMPLEMENTATIONS
// ================================================================

void BedInteractionSystem::duplicate_selected_models() {
    std::vector<std::unique_ptr<ModelInstance>> duplicates;

    for (const auto& model : models_) {
        if (model->selected) {
            auto duplicate = std::make_unique<ModelInstance>(*model);
            duplicate->id = "model_" + std::to_string(models_.size() + duplicates.size());
            duplicate->name = model->name + " (Copy)";
            duplicate->selected = false;

            // Offset the duplicate
            duplicate->position.x += 10.0f;
            duplicate->position.y += 10.0f;

            duplicates.push_back(std::move(duplicate));
        }
    }

    for (auto& duplicate : duplicates) {
        models_.push_back(std::move(duplicate));
    }

    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::delete_selected_models() {
    models_.erase(
        std::remove_if(models_.begin(), models_.end(),
            [](const auto& model) { return model->selected; }),
        models_.end()
    );

    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::auto_arrange_internal() {
    // Simple auto-arrangement algorithm
    // TODO: Implement a proper packing algorithm
    float x_offset = 0;
    float y_offset = 0;
    float row_height = 0;

    for (auto& model : models_) {
        if (model->selected) {
            // Simple grid layout
            model->position.x = x_offset;
            model->position.y = y_offset;
            model->position.z = model->bounds.min_point.z; // Place on bed

            x_offset += (model->bounds.max_point.x - model->bounds.min_point.x) + 5.0f;
            row_height = std::max(row_height, model->bounds.max_point.y - model->bounds.min_point.y);

            if (x_offset > config_.bed_width - 50) {
                x_offset = 0;
                y_offset += row_height + 5.0f;
                row_height = 0;
            }
        }
    }

    constrain_models_to_bed();
}

void BedInteractionSystem::group_selected_models(const std::string& group_id) {
    auto selected = get_selected_models();
    if (selected.empty()) return;

    // Remove any existing group assignments
    for (const auto& model_id : selected) {
        auto model = find_model(model_id);
        if (model) {
            model->group_id = group_id;
        }
    }

    auto& logger = utils::Logger::instance();
    logger.debug("Grouped " + std::to_string(selected.size()) + " models into group: " + group_id);
    if (on_models_changed_) on_models_changed_();
}

void BedInteractionSystem::ungroup_models(const std::string& group_id) {
    int ungrouped_count = 0;

    for (auto& model : models_) {
        if (model->group_id == group_id) {
            model->group_id.clear();
            ungrouped_count++;
        }
    }

    auto& logger = utils::Logger::instance();
    logger.debug("Ungrouped " + std::to_string(ungrouped_count) + " models from group: " + group_id);
    if (on_models_changed_) on_models_changed_();
}

// ================================================================
// VALIDATION AND CONSTRAINTS
// ================================================================

void BedInteractionSystem::constrain_models_to_bed() {
    for (auto& model : models_) {
        if (model->selected) {
            // Constrain to bed bounds
            float half_width = (model->bounds.max_point.x - model->bounds.min_point.x) / 2;
            float half_height = (model->bounds.max_point.y - model->bounds.min_point.y) / 2;

            model->position.x = std::clamp(model->position.x, half_width, config_.bed_width - half_width);
            model->position.y = std::clamp(model->position.y, half_height, config_.bed_height - half_height);
            model->position.z = model->bounds.min_point.z; // Keep on bed
        }
    }
}

bool BedInteractionSystem::is_model_on_bed(const ModelInstance& model) const {
    return model->position.z <= model.bounds.min_point.z + 0.1f; // Small tolerance
}

geometry::Vector3 BedInteractionSystem::get_model_bottom_center(const ModelInstance& model) const {
    return geometry::Vector3(
        model->position.x,
        model->position.y,
        model->position.z - model->bounds.min_point.z
    );
}

geometry::Vector3 BedInteractionSystem::snap_to_grid(const geometry::Vector3& position) const {
    return geometry::Vector3(
        round(position.x / config_.snap_to_grid) * config_.snap_to_grid,
        round(position.y / config_.snap_to_grid) * config_.snap_to_grid,
        position.z
    );
}

// ================================================================
// WIDGET IMPLEMENTATIONS
// ================================================================

bool ToolButtonWidget::render_tool_button(const char* label, ToolAction tool, ToolAction current_tool,
                                         const char* tooltip) {
    bool is_active = (tool == current_tool);

    ImGui::PushStyleColor(ImGuiCol_Button, is_active ? ImVec4(0.3f, 0.3f, 0.3f, 1.0f) : ImVec4(0.2f, 0.2f, 0.2f, 1.0f));
    bool clicked = ImGui::Button(label, ImVec2(35, 35));
    ImGui::PopStyleColor();

    if (tooltip && ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(tooltip);
        ImGui::EndTooltip();
    }

    return clicked;
}

void ToolButtonWidget::render_tool_separator() {
    ImGui::SameLine();
    ImGui::Text("|");
    ImGui::SameLine();
}

void ViewControlWidget::render_view_controls(BedInteractionSystem& system) {
    auto& config = system.get_config();

    // View mode buttons
    if (ImGui::Button("Top", ImVec2(45, 25))) {
        system.set_view_mode(BedViewportConfig::ViewMode::TOP);
    }
    ImGui::SameLine();
    if (ImGui::Button("Iso", ImVec2(45, 25))) {
        system.set_view_mode(BedViewportConfig::ViewMode::ISOMETRIC);
    }
    ImGui::SameLine();
    if (ImGui::Button("Frame", ImVec2(45, 25))) {
        system.frame_selected_models();
    }

    // Camera distance slider
    ImGui::PushItemWidth(-1);
    ImGui::SliderFloat("Distance", &config.camera_distance, 50.0f, 1000.0f, "%.0f");
    ImGui::PopItemWidth();
}

void ModelListWidget::render_model_list(BedInteractionSystem& system) {
    const auto& models = system.get_models();

    if (models.empty()) {
        ImGui::Text("No models loaded");
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 2));

    for (auto& model : models) {
        render_model_item(system, *model);
    }

    ImGui::PopStyleVar();
}

void ModelListWidget::render_model_item(BedInteractionSystem& system, ModelInstance& model) {
    ImGui::PushID(model.id.c_str());

    // Model item with selection checkbox
    ImVec2 item_size = ImVec2(230, 30);

    if (model.selected) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.2f, 0.3f, 0.5f, 0.3f));
    }

    if (ImGui::BeginChild("ModelItem", item_size, false,
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {

        ImGui::SameLine(5);
        bool selected = model.selected;
        if (ImGui::Checkbox("##select", &selected)) {
            model.selected = selected;
        }

        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(model.name.c_str());

        // Context menu
        if (ImGui::BeginPopupContextItem()) {
            render_model_context_menu(system, model);
            ImGui::EndPopup();
        }
    }
    ImGui::EndChild();

    if (model.selected) {
        ImGui::PopStyleColor();
    }

    ImGui::PopID();
}

void ModelListWidget::render_model_context_menu(BedInteractionSystem& system, ModelInstance& model) {
    if (ImGui::MenuItem("Select", nullptr, model.selected)) {
        system.select_model(model.id, true);
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Delete")) {
        system.remove_model(model.id);
    }

    if (ImGui::MenuItem("Duplicate")) {
        system.select_model(model.id, true);
        system.duplicate_selected_models();
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Move to Bed Center")) {
        geometry::Vector3 bed_center = {system.get_config().bed_width / 2, system.get_config().bed_height / 2, 0};
        model.position = bed_center;
        model.position.z = model.bounds.min_point.z;
    }

    if (ImGui::MenuItem("Lay on Face")) {
        system.select_model(model.id, true);
        system.lay_selected_models_on_face();
    }
}

void BedInfoWidget::render_bed_info(const BedInteractionSystem& system) {
    const auto& config = system.get_config();

    ImGui::Text("Bed Size: %.0f x %.0f mm", config.bed_width, config.bed_height);
    ImGui::Text("Max Height: %.0f mm", config.bed_max_z);
    ImGui::Text("Grid: %.0f mm", config.grid_size);
}

void BedInfoWidget::render_selection_info(const BedInteractionSystem& system) {
    auto selected = system.get_selected_models();
    if (selected.empty()) {
        ImGui::Text("No models selected");
        return;
    }

    ImGui::Text("%zu model%s selected", selected.size(), selected.size() == 1 ? "" : "s");

    for (const auto& model_id : selected) {
        auto model = system.find_model(model_id);
        if (model) {
            ImGui::BulletText("%s", model->name.c_str());
        }
    }
}

void BedInfoWidget::render_bed_stats(const BedInteractionSystem& system) {
    const auto& models = system.get_models();
    const auto& config = system.get_config();

    // Calculate total bed area used
    double used_area = 0;
    int model_count = 0;

    for (const auto& model : models) {
        if (model->visible) {
            auto bounds = model->bounds;
            used_area += (bounds.max_point.x - bounds.min_point.x) * (bounds.max_point.y - bounds.min_point.y);
            model_count++;
        }
    }

    double total_area = config.bed_width * config.bed_height;
    double usage_percent = (used_area / total_area) * 100.0;

    ImGui::Text("Models: %d", model_count);
    ImGui::Text("Bed Usage: %.1f%%", usage_percent);
    ImGui::Text("Used Area: %.0f mm²", used_area);
}

void TransformGizmoWidget::render_transform_gizmo(BedInteractionSystem& system, ModelInstance& model) {
    ImGui::PushID("TransformGizmo");

    // Transform controls
    ImGui::Text("Position:");
    ImGui::PushItemWidth(100);
    if (ImGui::DragFloat("X", &model.position.x, 0.5f)) {
        system.constrain_models_to_bed();
    }
    ImGui::SameLine();
    if (ImGui::DragFloat("Y", &model.position.y, 0.5f)) {
        system.constrain_models_to_bed();
    }
    ImGui::SameLine();
    if (ImGui::DragFloat("Z", &model.position.z, 0.5f)) {
        system.constrain_models_to_bed();
    }
    ImGui::PopItemWidth();

    ImGui::Text("Rotation:");
    ImGui::PushItemWidth(100);
    ImGui::DragFloat("RX", &model.rotation.x, 1.0f, -180.0f, 180.0f);
    ImGui::SameLine();
    ImGui::DragFloat("RY", &model.rotation.y, 1.0f, -180.0f, 180.0f);
    ImGui::SameLine();
    ImGui::DragFloat("RZ", &model.rotation.z, 1.0f, -180.0f, 180.0f);
    ImGui::PopItemWidth();

    ImGui::Text("Scale:");
    ImGui::PushItemWidth(100);
    ImGui::DragFloat("SX", &model.scale.x, 0.1f, 0.1f, 10.0f);
    ImGui::SameLine();
    ImGui::DragFloat("SY", &model.scale.y, 0.1f, 0.1f, 10.0f);
    ImGui::SameLine();
    ImGui::DragFloat("SZ", &model.scale.z, 0.1f, 0.1f, 10.0f);
    ImGui::PopItemWidth();

    ImGui::Separator();

    // Quick actions
    if (ImGui::Button("Reset Position")) {
        const auto& config = system.get_config();
        model.position = geometry::Vector3(config.bed_width / 2, config.bed_height / 2, model.bounds.min_point.z);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Rotation")) {
        model.rotation = geometry::Vector3(0, 0, 0);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Scale")) {
        model.scale = geometry::Vector3(1, 1, 1);
    }

    ImGui::PopID();
}

bool TransformGizmoWidget::render_position_gizmo(ModelInstance& model) {
    ImGui::PushID("PositionGizmo");
    bool changed = false;

    ImGui::Text("Position");
    ImGui::PushItemWidth(150);
    changed |= ImGui::DragFloat("X", &model.position.x, 0.5f);
    changed |= ImGui::DragFloat("Y", &model.position.y, 0.5f);
    changed |= ImGui::DragFloat("Z", &model.position.z, 0.5f);
    ImGui::PopItemWidth();

    ImGui::PopID();
    return changed;
}

bool TransformGizmoWidget::render_rotation_gizmo(ModelInstance& model) {
    ImGui::PushID("RotationGizmo");
    bool changed = false;

    ImGui::Text("Rotation (degrees)");
    ImGui::PushItemWidth(150);
    changed |= ImGui::SliderFloat("X", &model.rotation.x, -180.0f, 180.0f);
    changed |= ImGui::SliderFloat("Y", &model.rotation.y, -180.0f, 180.0f);
    changed |= ImGui::SliderFloat("Z", &model.rotation.z, -180.0f, 180.0f);
    ImGui::PopItemWidth();

    ImGui::PopID();
    return changed;
}

bool TransformGizmoWidget::render_scale_gizmo(ModelInstance& model) {
    ImGui::PushID("ScaleGizmo");
    bool changed = false;

    ImGui::Text("Scale");
    ImGui::PushItemWidth(150);
    changed |= ImGui::DragFloat("X", &model.scale.x, 0.1f, 0.1f, 10.0f);
    changed |= ImGui::DragFloat("Y", &model.scale.y, 0.1f, 0.1f, 10.0f);
    changed |= ImGui::DragFloat("Z", &model.scale.z, 0.1f, 0.1f, 10.0f);
    ImGui::PopItemWidth();

    ImGui::PopID();
    return changed;
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail