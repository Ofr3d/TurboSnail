/**
 * @file model_viewer.cpp
 * @brief Implementation of 3D model viewer component
 */

#include "model_viewer.hpp"
#include <imgui.h>
#include <iostream>

// Include existing D3D11 model viewer
#include "ui/imgui/d3d11_model_viewer.hpp"
#include "utils/logging.hpp"

namespace turbo_snail {

ModelViewer::ModelViewer()
    : initialized_(false), wireframe_mode_(false), show_build_plate_(true),
      show_grid_(true), is_dragging_(false), is_panning_(false), is_model_dragging_(false),
      has_model_bounds_(false), device_(nullptr), context_(nullptr) {

    // Initialize last mouse position
    last_mouse_pos_ = ImVec2(0, 0);
}

ModelViewer::~ModelViewer() {
    // Cleanup is handled by the unique_ptr
}

bool ModelViewer::initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context) {
    try {
        auto& logger = utils::Logger::instance();
        logger.info("🔧 Initializing ModelViewer...");

        // Store D3D11 devices
        device_ = d3d_device;
        context_ = d3d_context;

        // Create internal D3D11 model viewer
        d3d_viewer_ = std::make_unique<gui::d3d11_viewer::D3D11ModelViewer>();

        if (!d3d_viewer_->InitializeD3D11(d3d_device, d3d_context)) {
            logger.error("Failed to initialize D3D11 model viewer");
            return false;
        }

        initialized_ = true;
        logger.info("✅ ModelViewer initialized successfully");
        return true;

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 ModelViewer initialization failed: " + std::string(e.what()));
        return false;
    }
}

void ModelViewer::render(const geometry::Mesh& mesh, ImVec2 viewer_size, ImVec2 canvas_pos, ImVec4 filament_color) {
    if (!initialized_ || !d3d_viewer_) {
        // Render error message
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(canvas_pos, ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y),
                                IM_COL32(100, 50, 50, 255));
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10),
                          IM_COL32(255, 255, 255, 255),
                          "ModelViewer not initialized");
        return;
    }

    try {
        // Handle mouse input
        handle_input(viewer_size, canvas_pos);

        // Create bounding box if we don't have one
        gui::d3d11_viewer::geometry::Mesh::BoundingBox bounds;
        if (has_model_bounds_) {
            bounds.min_point = model_min_bounds_;
            bounds.max_point = model_max_bounds_;
            bounds.is_valid = true;
        } else if (!mesh.triangles.empty()) {
            // Calculate bounds from mesh
            auto mesh_bbox = mesh.get_bounding_box();
            bounds.min_point = mesh_bbox.min_point;
            bounds.max_point = mesh_bbox.max_point;
            bounds.is_valid = true;
            has_model_bounds_ = true;
            model_min_bounds_ = bounds.min_point;
            model_max_bounds_ = bounds.max_point;
        } else {
            bounds.is_valid = false;
        }

        // Set wireframe mode (this would need to be implemented in the D3D11 viewer)
        // For now, we'll just pass the parameters through

        // Render using the D3D11 viewer
        d3d_viewer_->Render(
            device_,  // Use stored device
            context_, // Use stored context
            mesh,
            bounds,
            static_cast<int>(mesh.triangles.size()),
            filament_color,
            viewer_size,
            canvas_pos
        );

        // Draw overlay controls
        render_overlay_controls(canvas_pos, viewer_size);

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 ModelViewer render failed: " + std::string(e.what()));

        // Render error message
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(canvas_pos, ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y),
                                IM_COL32(100, 50, 50, 255));
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10),
                          IM_COL32(255, 255, 255, 255),
                          ("Render error: " + std::string(e.what())).c_str());
    }
}

void ModelViewer::handle_input(ImVec2 viewer_size, ImVec2 canvas_pos) {
    ImGuiIO& io = ImGui::GetIO();

    // Check if mouse is in viewer area
    bool mouse_in_viewer = (io.MousePos.x >= canvas_pos.x && io.MousePos.x <= canvas_pos.x + viewer_size.x &&
                           io.MousePos.y >= canvas_pos.y && io.MousePos.y <= canvas_pos.y + viewer_size.y);

    if (!mouse_in_viewer) return;

    // Update camera state from internal D3D11 viewer
    if (d3d_viewer_) {
        camera_state_.rotation_x = d3d_viewer_->camera.rotation_x;
        camera_state_.rotation_y = d3d_viewer_->camera.rotation_y;
        camera_state_.zoom = d3d_viewer_->camera.zoom;
        camera_state_.pan_x = d3d_viewer_->camera.pan_x;
        camera_state_.pan_y = d3d_viewer_->camera.pan_y;
        camera_state_.model_offset_x = d3d_viewer_->camera.model_offset_x;
        camera_state_.model_offset_z = d3d_viewer_->camera.model_offset_z;
    }

    // Let the D3D11 viewer handle input
    if (d3d_viewer_) {
        d3d_viewer_->HandleInput(viewer_size, canvas_pos);
    }
}

void ModelViewer::reset_view() {
    if (d3d_viewer_) {
        d3d_viewer_->ResetView();
        // Update camera state after reset
        camera_state_.rotation_x = d3d_viewer_->camera.rotation_x;
        camera_state_.rotation_y = d3d_viewer_->camera.rotation_y;
        camera_state_.zoom = d3d_viewer_->camera.zoom;
        camera_state_.pan_x = d3d_viewer_->camera.pan_x;
        camera_state_.pan_y = d3d_viewer_->camera.pan_y;
        camera_state_.model_offset_x = d3d_viewer_->camera.model_offset_x;
        camera_state_.model_offset_z = d3d_viewer_->camera.model_offset_z;
    }
}

void ModelViewer::zoom_to_fit(const geometry::Point3D& min_bounds, const geometry::Point3D& max_bounds) {
    model_min_bounds_ = min_bounds;
    model_max_bounds_ = max_bounds;
    has_model_bounds_ = true;

    if (d3d_viewer_) {
        gui::d3d11_viewer::geometry::Mesh::BoundingBox bounds;
        bounds.min_point = min_bounds;
        bounds.max_point = max_bounds;
        bounds.is_valid = true;
        d3d_viewer_->ZoomToFit(bounds);
    }
}

void ModelViewer::toggle_wireframe() {
    wireframe_mode_ = !wireframe_mode_;
    // This would need to be implemented in the D3D11 viewer
    auto& logger = utils::Logger::instance();
    logger.info("🔲 Wireframe mode: " + std::string(wireframe_mode_ ? "ON" : "OFF"));
}

void ModelViewer::toggle_build_plate() {
    show_build_plate_ = !show_build_plate_;
    auto& logger = utils::Logger::instance();
    logger.info("🏗️ Build plate: " + std::string(show_build_plate_ ? "ON" : "OFF"));
}

void ModelViewer::toggle_grid() {
    show_grid_ = !show_grid_;
    auto& logger = utils::Logger::instance();
    logger.info("📐 Grid: " + std::string(show_grid_ ? "ON" : "OFF"));
}

void ModelViewer::render_overlay_controls(ImVec2 canvas_pos, ImVec2 viewer_size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Draw camera controls hint
    ImVec2 hint_pos = ImVec2(canvas_pos.x + 10, canvas_pos.y + 10);
    const char* controls_text = "🖱️ Left: Rotate | Right: Pan | Wheel: Zoom | Middle: Move Model";
    ImVec2 text_size = ImGui::CalcTextSize(controls_text);

    // Draw semi-transparent background for text
    draw_list->AddRectFilled(ImVec2(hint_pos.x - 5, hint_pos.y - 2),
                            ImVec2(hint_pos.x + text_size.x + 5, hint_pos.y + text_size.y + 2),
                            IM_COL32(0, 0, 0, 180));

    // Draw control hints
    draw_list->AddText(hint_pos, IM_COL32(255, 255, 255, 200), controls_text);

    // Draw camera state info
    ImVec2 info_pos = ImVec2(canvas_pos.x + 10, canvas_pos.y + 35);
    std::string info_text = "📷 Zoom: " + std::to_string(camera_state_.zoom).substr(0, 4) +
                           " | Rot: " + std::to_string(camera_state_.rotation_x).substr(0, 3) + "°," +
                           std::to_string(camera_state_.rotation_y).substr(0, 3) + "°";

    // Draw semi-transparent background for info
    ImVec2 info_text_size = ImGui::CalcTextSize(info_text.c_str());
    draw_list->AddRectFilled(ImVec2(info_pos.x - 5, info_pos.y - 2),
                            ImVec2(info_pos.x + info_text_size.x + 5, info_pos.y + info_text_size.y + 2),
                            IM_COL32(0, 0, 0, 180));

    // Draw camera info
    draw_list->AddText(info_pos, IM_COL32(255, 255, 100, 200), info_text.c_str());

    // Draw mode indicators
    ImVec2 mode_pos = ImVec2(canvas_pos.x + viewer_size.x - 200, canvas_pos.y + 10);
    std::string mode_text = "";
    if (wireframe_mode_) mode_text += "🔲Wireframe ";
    if (show_build_plate_) mode_text += "🏗️Plate ";
    if (show_grid_) mode_text += "📐Grid ";

    if (!mode_text.empty()) {
        ImVec2 mode_text_size = ImGui::CalcTextSize(mode_text.c_str());
        draw_list->AddRectFilled(ImVec2(mode_pos.x - 5, mode_pos.y - 2),
                                ImVec2(mode_pos.x + mode_text_size.x + 5, mode_pos.y + mode_text_size.y + 2),
                                IM_COL32(0, 0, 0, 180));
        draw_list->AddText(mode_pos, IM_COL32(100, 255, 100, 200), mode_text.c_str());
    }

    // Draw reset button area
    ImVec2 reset_pos = ImVec2(canvas_pos.x + viewer_size.x - 100, canvas_pos.y + viewer_size.y - 30);
    draw_list->AddRectFilled(reset_pos, ImVec2(reset_pos.x + 90, reset_pos.y + 20),
                            IM_COL32(50, 50, 100, 200));
    draw_list->AddText(ImVec2(reset_pos.x + 10, reset_pos.y + 2), IM_COL32(255, 255, 255, 255), "🔄 Reset View");

    // Check if reset button is clicked
    if (ImGui::IsMouseClicked(0) && ImGui::IsMouseHoveringRect(reset_pos, ImVec2(reset_pos.x + 90, reset_pos.y + 20))) {
        reset_view();
    }
}

std::unique_ptr<ModelViewer> create_model_viewer() {
    return std::make_unique<ModelViewer>();
}

} // namespace turbo_snail