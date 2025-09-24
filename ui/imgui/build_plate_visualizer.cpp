/**
 * @file build_plate_visualizer.cpp
 * @brief Implementation of build plate visualization
 */

#include "build_plate_visualizer.hpp"
#include <DirectXColors.h>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include "../../engine/geometry/geometry_types.hpp"

using namespace DirectX;

namespace turbo_snail {
namespace gui {
namespace build_plate {

// ═══════════════════════════════════════════════════════════════════════════
// BuildPlateVisualizer Implementation
// ═══════════════════════════════════════════════════════════════════════════

BuildPlateVisualizer::BuildPlateVisualizer()
    : model_viewer_(std::make_unique<d3d11_viewer::D3D11ModelViewer>()),
      has_model_(false), is_dragging_(false) {

    // Initialize with default build volume
    build_volume_ = BuildPlatePresets::GetBuildVolume(BuildPlateSize::Ender3);

    // Initialize model position
    ResetModelPosition();

    // Initialize view parameters
    ResetView();
}

BuildPlateVisualizer::~BuildPlateVisualizer() {
    // Cleanup D3D11 resources
    if (plate_vertex_buffer_) plate_vertex_buffer_->Release();
    if (plate_index_buffer_) plate_index_buffer_->Release();
    if (grid_vertex_buffer_) grid_vertex_buffer_->Release();
    if (axes_vertex_buffer_) axes_vertex_buffer_->Release();

    if (plate_vertex_shader_) plate_vertex_shader_->Release();
    if (plate_pixel_shader_) plate_pixel_shader_->Release();
    if (plate_input_layout_) plate_input_layout_->Release();
    if (constant_buffer_) constant_buffer_->Release();
}

bool BuildPlateVisualizer::InitializeD3D11(ID3D11Device* device, ID3D11DeviceContext* context) {
    device_ = device;
    context_ = context;

    // Initialize model viewer
    if (!model_viewer_->InitializeD3D11(device, context)) {
        return false;
    }

    // Create geometry and shaders
    if (!CreatePlateGeometry()) return false;
    if (!CreateGridGeometry()) return false;
    if (!CreateAxesGeometry()) return false;
    if (!CreateShaders()) return false;
    if (!CreateConstantBuffer()) return false;

    return true;
}

bool BuildPlateVisualizer::Initialize() {
    // Additional initialization if needed
    return true;
}

void BuildPlateVisualizer::Render(ID3D11Device* device, ID3D11DeviceContext* context,
                                 const ImVec2& viewport_size, const ImVec2& viewport_pos) {
    if (!device || !context) return;

    // Update matrices
    UpdateMatrices(viewport_size);

    // Render build plate components
    RenderBuildPlate();
    RenderGrid();
    RenderAxes();
    RenderSafeZones();
    RenderHeightMarkers();

    // Render model if available
    if (has_model_ && !current_mesh_.triangles.empty()) {
        // Get bounds for model viewer
        auto bounds = current_mesh_.get_bounding_box();

        // Render model with current position
        model_viewer_->Render(device, context, current_mesh_, bounds,
                             static_cast<int>(current_mesh_.triangles.size()),
                             ImVec4(0.8f, 0.8f, 0.8f, 1.0f),
                             viewport_size, viewport_pos);
    }
}

void BuildPlateVisualizer::RenderBuildPlate() {
    // Simple rendering using ImGui for now
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();

    // Draw build plate rectangle
    ImVec2 plate_min = canvas_pos + ImVec2(canvas_size.x * 0.1f, canvas_size.y * 0.1f);
    ImVec2 plate_max = canvas_pos + ImVec2(canvas_size.x * 0.9f, canvas_size.y * 0.9f);

    // Draw plate background
    draw_list->AddRectFilled(plate_min, plate_max,
                            ImGui::ColorConvertFloat4ToU32(plate_appearance_.plate_color));

    // Draw plate border
    draw_list->AddRect(plate_min, plate_max,
                      ImGui::ColorConvertFloat4ToU32(plate_appearance_.plate_border),
                      0.0f, 0, plate_appearance_.border_width);

    // Draw center marker
    ImVec2 center = (plate_min + plate_max) * 0.5f;
    draw_list->AddCircle(center, 3.0f,
                        ImGui::ColorConvertFloat4ToU32(plate_appearance_.origin_color));

    ImGui::Dummy(canvas_size);
}

void BuildPlateVisualizer::RenderGrid() {
    if (!grid_settings_.show_grid) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();

    ImVec2 plate_min = canvas_pos + ImVec2(canvas_size.x * 0.1f, canvas_size.y * 0.1f);
    ImVec2 plate_max = canvas_pos + ImVec2(canvas_size.x * 0.9f, canvas_size.y * 0.9f);

    // Calculate grid spacing in screen coordinates
    float grid_spacing_x = (plate_max.x - plate_min.x) / grid_settings_.grid_divisions;
    float grid_spacing_y = (plate_max.y - plate_min.y) / grid_settings_.grid_divisions;

    // Draw vertical grid lines
    for (int i = 0; i <= grid_settings_.grid_divisions; i++) {
        float x = plate_min.x + i * grid_spacing_x;
        draw_list->AddLine(ImVec2(x, plate_min.y), ImVec2(x, plate_max.y),
                          ImGui::ColorConvertFloat4ToU32(grid_settings_.grid_color));
    }

    // Draw horizontal grid lines
    for (int i = 0; i <= grid_settings_.grid_divisions; i++) {
        float y = plate_min.y + i * grid_spacing_y;
        draw_list->AddLine(ImVec2(plate_min.x, y), ImVec2(plate_max.x, y),
                          ImGui::ColorConvertFloat4ToU32(grid_settings_.grid_color));
    }
}

void BuildPlateVisualizer::RenderAxes() {
    if (!grid_settings_.show_axes) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();

    ImVec2 plate_min = canvas_pos + ImVec2(canvas_size.x * 0.1f, canvas_size.y * 0.1f);
    ImVec2 center = (plate_min + (plate_min + ImVec2(canvas_size.x * 0.8f, canvas_size.y * 0.8f))) * 0.5f;

    float axis_length = 50.0f;

    // X-axis (red)
    draw_list->AddLine(center, center + ImVec2(axis_length, 0),
                      ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.2f, 0.2f, 1.0f)));
    draw_list->AddText(center + ImVec2(axis_length + 5, -10), IM_COL32_WHITE, "X");

    // Y-axis (green)
    draw_list->AddLine(center, center + ImVec2(0, axis_length),
                      ImGui::ColorConvertFloat4ToU32(ImVec4(0.2f, 1.0f, 0.2f, 1.0f)));
    draw_list->AddText(center + ImVec2(5, axis_length + 5), IM_COL32_WHITE, "Y");

    // Origin
    draw_list->AddCircle(center, 4.0f, ImGui::ColorConvertFloat4ToU32(grid_settings_.origin_color));
}

void BuildPlateVisualizer::RenderModel(const geometry::Mesh& mesh, const ModelPosition& position) {
    // Model rendering is handled by the model viewer in the main Render method
    // This method can be used for additional model-specific rendering
}

void BuildPlateVisualizer::RenderSafeZones() {
    if (!plate_appearance_.show_safe_zones) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();

    ImVec2 plate_min = canvas_pos + ImVec2(canvas_size.x * 0.1f, canvas_size.y * 0.1f);
    ImVec2 plate_max = canvas_pos + ImVec2(canvas_size.x * 0.9f, canvas_size.y * 0.9f);

    // Safe zone (inner 80% of build area)
    ImVec2 safe_min = plate_min + (plate_max - plate_min) * 0.1f;
    ImVec2 safe_max = plate_min + (plate_max - plate_min) * 0.9f;

    draw_list->AddRect(safe_min, safe_max,
                      ImGui::ColorConvertFloat4ToU32(plate_appearance_.safe_zone_color),
                      0.0f, 0, 1.0f);

    // Warning zone (inner 95% of build area)
    ImVec2 warning_min = plate_min + (plate_max - plate_min) * 0.025f;
    ImVec2 warning_max = plate_min + (plate_max - plate_min) * 0.975f;

    draw_list->AddRect(warning_min, warning_max,
                      ImGui::ColorConvertFloat4ToU32(plate_appearance_.warning_zone_color),
                      0.0f, 0, 1.0f);
}

void BuildPlateVisualizer::RenderHeightMarkers() {
    if (!plate_appearance_.show_height_markers) return;

    // Display height information in text form
    ImGui::Text("📏 Build Volume: %.0f × %.0f × %.0f mm (%s)",
                build_volume_.width, build_volume_.depth, build_volume_.height,
                build_volume_.name.c_str());
}

void BuildPlateVisualizer::SetModel(const geometry::Mesh& mesh) {
    current_mesh_ = mesh;
    has_model_ = !mesh.triangles.empty();

    if (has_model_) {
        CenterModel();
        AutoOrientModel();
        ValidateModelPlacement(mesh, model_position_);
    }
}

void BuildPlateVisualizer::CenterModel() {
    if (!has_model_) return;

    auto bounds = current_mesh_.get_bounding_box();
    if (!bounds.is_valid) return;

    auto center = bounds.center();
    model_position_.position.x = -center.x;
    model_position_.position.y = -center.y;
    model_position_.position.z = 0.0f; // Place on build plate
}

void BuildPlateVisualizer::AutoOrientModel() {
    if (!has_model_) return;

    // Simple auto-orientation: ensure model is upright
    // This could be enhanced with more sophisticated orientation analysis
    model_position_.rotation.x = 0.0f;
    model_position_.rotation.y = 0.0f;
    model_position_.rotation.z = 0.0f;
}

bool BuildPlateVisualizer::ValidateModelPlacement(const geometry::Mesh& mesh, const ModelPosition& position) {
    if (!has_model_) return false;

    // Check if model is within build volume
    bool within_bounds = CheckModelBounds(mesh, position);
    bool on_plate = position.position.z >= 0.0f; // On or above build plate

    model_position_.is_within_bounds = within_bounds;
    model_position_.is_on_plate = on_plate;

    // Generate warnings
    std::vector<std::string> warnings;

    if (!within_bounds) {
        warnings.push_back("Model exceeds build volume boundaries");
    }

    if (!on_plate) {
        warnings.push_back("Model is below build plate");
    }

    // Check printability
    std::string printability_warning = CheckPrintability(mesh, position);
    if (!printability_warning.empty()) {
        warnings.push_back(printability_warning);
    }

    // Combine warnings
    model_position_.warnings.clear();
    for (const auto& warning : warnings) {
        if (!model_position_.warnings.empty()) {
            model_position_.warnings += "\n";
        }
        model_position_.warnings += warning;
    }

    return within_bounds && on_plate;
}

void BuildPlateVisualizer::SetBuildVolume(const BuildVolume& volume) {
    build_volume_ = volume;
    ValidateModelPlacement(current_mesh_, model_position_);
}

void BuildPlateVisualizer::SetBuildPlateSize(BuildPlateSize size) {
    build_volume_ = BuildPlatePresets::GetBuildVolume(size);
    ValidateModelPlacement(current_mesh_, model_position_);
}

void BuildPlateVisualizer::SetModelPosition(const ModelPosition& position) {
    model_position_ = position;
    ValidateModelPlacement(current_mesh_, model_position_);
}

void BuildPlateVisualizer::ResetModelPosition() {
    model_position_ = ModelPosition();
    if (has_model_) {
        CenterModel();
        AutoOrientModel();
        ValidateModelPlacement(current_mesh_, model_position_);
    }
}

void BuildPlateVisualizer::ResetView() {
    view_distance_ = 300.0f;
    view_azimuth_ = 45.0f;
    view_elevation_ = 30.0f;
    view_target_[0] = build_volume_.width / 2.0f;
    view_target_[1] = build_volume_.depth / 2.0f;
    view_target_[2] = build_volume_.height / 2.0f;
}

void BuildPlateVisualizer::HandleMouseInput(const ImVec2& mouse_pos, bool is_dragging, float wheel_delta) {
    if (!is_dragging_ && is_dragging) {
        // Start dragging
        last_mouse_pos_ = mouse_pos;
    } else if (is_dragging_ && !is_dragging) {
        // Stop dragging
    } else if (is_dragging_ && is_dragging) {
        // Continue dragging
        ImVec2 delta = ImVec2(mouse_pos.x - last_mouse_pos_.x, mouse_pos.y - last_mouse_pos_.y);

        // Update view angles based on mouse movement
        view_azimuth_ += delta.x * 0.5f;
        view_elevation_ += delta.y * 0.5f;

        // Clamp elevation
        view_elevation_ = std::max(-89.0f, std::min(89.0f, view_elevation_));

        last_mouse_pos_ = mouse_pos;
    }

    // Handle zoom
    if (wheel_delta != 0.0f) {
        view_distance_ *= (1.0f - wheel_delta * 0.1f);
        view_distance_ = std::max(50.0f, std::min(1000.0f, view_distance_));
    }

    is_dragging_ = is_dragging;
}

bool BuildPlateVisualizer::IsPointOverBuildPlate(const ImVec2& screen_pos, const ImVec2& viewport_pos, const ImVec2& viewport_size) const {
    ImVec2 plate_min = viewport_pos + ImVec2(viewport_size.x * 0.1f, viewport_size.y * 0.1f);
    ImVec2 plate_max = viewport_pos + ImVec2(viewport_size.x * 0.9f, viewport_size.y * 0.9f);

    return screen_pos.x >= plate_min.x && screen_pos.x <= plate_max.x &&
           screen_pos.y >= plate_min.y && screen_pos.y <= plate_max.y;
}

std::vector<std::string> BuildPlateVisualizer::GetModelWarnings() const {
    std::vector<std::string> warnings;

    if (!model_position_.warnings.empty()) {
        std::istringstream iss(model_position_.warnings);
        std::string line;
        while (std::getline(iss, line)) {
            if (!line.empty()) {
                warnings.push_back(line);
            }
        }
    }

    return warnings;
}

// Private implementation methods
bool BuildPlateVisualizer::CreatePlateGeometry() {
    // Implementation would create vertex and index buffers for build plate
    // For now, return true (using ImGui rendering)
    return true;
}

bool BuildPlateVisualizer::CreateGridGeometry() {
    // Implementation would create vertex buffer for grid lines
    // For now, return true (using ImGui rendering)
    return true;
}

bool BuildPlateVisualizer::CreateAxesGeometry() {
    // Implementation would create vertex buffer for axes
    // For now, return true (using ImGui rendering)
    return true;
}

bool BuildPlateVisualizer::CreateShaders() {
    // Implementation would create shaders for D3D11 rendering
    // For now, return true (using ImGui rendering)
    return true;
}

bool BuildPlateVisualizer::CreateConstantBuffer() {
    // Implementation would create constant buffer for shader parameters
    // For now, return true (using ImGui rendering)
    return true;
}

void BuildPlateVisualizer::UpdateMatrices(const ImVec2& viewport_size) {
    // Update model, view, and projection matrices
    model_matrix_ = CalculateModelMatrix(model_position_);
    view_matrix_ = CalculateViewMatrix();
    projection_matrix_ = CalculateProjectionMatrix(viewport_size);
}

DirectX::XMMATRIX BuildPlateVisualizer::CalculateModelMatrix(const ModelPosition& position) const {
    // Create transformation matrix from position, rotation, and scale
    XMVECTOR pos = XMVectorSet(position.position.x, position.position.y, position.position.z, 1.0f);
    XMVECTOR rot = XMVectorSet(position.rotation.x, position.rotation.y, position.rotation.z, 0.0f);
    XMVECTOR scale = XMVectorSet(position.scale.x, position.scale.y, position.scale.z, 1.0f);

    return XMMatrixScalingFromVector(scale) *
           XMMatrixRotationRollPitchYawFromVector(rot) *
           XMMatrixTranslationFromVector(pos);
}

DirectX::XMMATRIX BuildPlateVisualizer::CalculateViewMatrix() const {
    // Calculate view matrix based on spherical coordinates
    float azimuth_rad = XMConvertToRadians(view_azimuth_);
    float elevation_rad = XMConvertToRadians(view_elevation_);

    float x = view_target_[0] + view_distance_ * cos(elevation_rad) * sin(azimuth_rad);
    float y = view_target_[1] + view_distance_ * cos(elevation_rad) * cos(azimuth_rad);
    float z = view_target_[2] + view_distance_ * sin(elevation_rad);

    XMVECTOR eye = XMVectorSet(x, y, z, 1.0f);
    XMVECTOR at = XMVectorSet(view_target_[0], view_target_[1], view_target_[2], 1.0f);
    XMVECTOR up = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);

    return XMMatrixLookAtLH(eye, at, up);
}

DirectX::XMMATRIX BuildPlateVisualizer::CalculateProjectionMatrix(const ImVec2& viewport_size) const {
    // Perspective projection matrix
    float aspect = viewport_size.x / viewport_size.y;
    float fov = XMConvertToRadians(45.0f);
    float near_z = 1.0f;
    float far_z = 2000.0f;

    return XMMatrixPerspectiveFovLH(fov, aspect, near_z, far_z);
}

std::vector<std::string> BuildPlateVisualizer::ValidateModelGeometry(const geometry::Mesh& mesh) {
    std::vector<std::string> warnings;

    if (mesh.triangles.empty()) {
        warnings.push_back("Model has no triangles");
    }

    if (mesh.vertices.empty()) {
        warnings.push_back("Model has no vertices");
    }

    // Check for degenerate triangles
    int degenerate_count = 0;
    for (const auto& triangle : mesh.triangles) {
        if (triangle.v0 == triangle.v1 || triangle.v1 == triangle.v2 || triangle.v2 == triangle.v0) {
            degenerate_count++;
        }
    }

    if (degenerate_count > 0) {
        warnings.push_back(std::to_string(degenerate_count) + " degenerate triangles found");
    }

    return warnings;
}

bool BuildPlateVisualizer::CheckModelBounds(const geometry::Mesh& mesh, const ModelPosition& position) {
    auto bounds = mesh.get_bounding_box();
    if (!bounds.is_valid) return false;

    // Transform bounds by model position and check against build volume
    float model_width = bounds.size().x * position.scale.x;
    float model_depth = bounds.size().y * position.scale.y;
    float model_height = bounds.size().z * position.scale.z;

    float model_min_x = position.position.x - bounds.size().x * 0.5f * position.scale.x;
    float model_max_x = position.position.x + bounds.size().x * 0.5f * position.scale.x;
    float model_min_y = position.position.y - bounds.size().y * 0.5f * position.scale.y;
    float model_max_y = position.position.y + bounds.size().y * 0.5f * position.scale.y;
    float model_max_z = position.position.z + bounds.size().z * position.scale.z;

    return (model_min_x >= 0.0f && model_max_x <= build_volume_.width &&
            model_min_y >= 0.0f && model_max_y <= build_volume_.depth &&
            model_max_z <= build_volume_.height);
}

std::string BuildPlateVisualizer::CheckPrintability(const geometry::Mesh& mesh, const ModelPosition& position) {
    auto bounds = mesh.get_bounding_box();
    if (!bounds.is_valid) return "Invalid model bounds";

    // Check if model is too thin
    float min_dimension = std::min(std::min(bounds.size().x, bounds.size().y), bounds.size().z);
    if (min_dimension < 0.4f) {
        return "Model may be too thin for reliable printing";
    }

    // Check if model is too large
    float max_dimension = std::max(std::max(bounds.size().x, bounds.size().y), bounds.size().z);
    if (max_dimension > std::max(std::max(build_volume_.width, build_volume_.depth), build_volume_.height) * 0.9f) {
        return "Model may be too large for reliable printing";
    }

    return "";
}

// ═══════════════════════════════════════════════════════════════════════════
// BuildPlatePresets Implementation
// ═══════════════════════════════════════════════════════════════════════════

std::vector<BuildVolume> BuildPlatePresets::GetStandardBuildVolumes() {
    return {
        {220.0f, 220.0f, 250.0f, BuildPlateSize::Ender3, "Ender 3"},
        {250.0f, 210.0f, 220.0f, BuildPlateSize::PrusaMK4, "Prusa MK4"},
        {220.0f, 220.0f, 250.0f, BuildPlateSize::BambuA1, "Bambu Lab A1"},
        {256.0f, 256.0f, 256.0f, BuildPlateSize::BambuX1C, "Bambu Lab X1C"},
        {250.0f, 250.0f, 250.0f, BuildPlateSize::Voron2_4, "Voron 2.4"},
        {330.0f, 240.0f, 300.0f, BuildPlateSize::UltimakerS5, "Ultimaker S5"},
        {255.0f, 255.0f, 340.0f, BuildPlateSize::CR30, "Creality CR-30"}
    };
}

BuildVolume BuildPlatePresets::GetBuildVolume(BuildPlateSize size) {
    auto volumes = GetStandardBuildVolumes();
    for (const auto& volume : volumes) {
        if (volume.type == size) {
            return volume;
        }
    }

    // Default to Ender 3 if not found
    return volumes[0];
}

std::string BuildPlatePresets::GetBuildVolumeName(BuildPlateSize size) {
    auto volume = GetBuildVolume(size);
    return volume.name;
}

// ═══════════════════════════════════════════════════════════════════════════
// PlatePositionEditor Implementation
// ═══════════════════════════════════════════════════════════════════════════

PlatePositionEditor::PlatePositionEditor() : has_mesh_(false), show_advanced_(false) {}

void PlatePositionEditor::Render(BuildPlateVisualizer& visualizer) {
    if (!has_mesh_) {
        ImGui::Text("📭 No model loaded");
        return;
    }

    ImGui::Text("📐 Model Position");
    ImGui::Separator();

    RenderBasicControls();

    if (ImGui::CollapsingHeader("Advanced Controls")) {
        RenderAdvancedControls();
    }

    // Show placement warnings
    auto warnings = visualizer.GetModelWarnings();
    if (!warnings.empty()) {
        ImGui::Separator();
        RenderPlacementWarnings(warnings);
    }

    // Action buttons
    ImGui::Separator();
    if (ImGui::Button("🎯 Center Model")) {
        visualizer.CenterModel();
        if (on_position_changed_) {
            on_position_changed_(visualizer.GetModelPosition());
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("🔄 Auto Orient")) {
        visualizer.AutoOrientModel();
        if (on_position_changed_) {
            on_position_changed_(visualizer.GetModelPosition());
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("↩️ Reset")) {
        visualizer.ResetModelPosition();
        if (on_position_changed_) {
            on_position_changed_(visualizer.GetModelPosition());
        }
    }
}

void PlatePositionEditor::RenderBasicControls() {
    auto position = visualizer_.GetModelPosition();
    bool changed = false;

    // Position controls
    ImGui::Text("Position (mm):");
    ImGui::PushItemWidth(60);
    changed |= ImGui::DragFloat("X##pos", &position.position.x, 1.0f, 0.0f, 1000.0f, "%.1f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Y##pos", &position.position.y, 1.0f, 0.0f, 1000.0f, "%.1f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Z##pos", &position.position.z, 0.1f, 0.0f, 500.0f, "%.1f");
    ImGui::PopItemWidth();

    // Rotation controls
    ImGui::Text("Rotation (degrees):");
    ImGui::PushItemWidth(60);
    changed |= ImGui::DragFloat("X##rot", &position.rotation.x, 1.0f, -180.0f, 180.0f, "%.1f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Y##rot", &position.rotation.y, 1.0f, -180.0f, 180.0f, "%.1f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Z##rot", &position.rotation.z, 1.0f, -180.0f, 180.0f, "%.1f");
    ImGui::PopItemWidth();

    // Scale controls
    ImGui::Text("Scale:");
    ImGui::PushItemWidth(60);
    changed |= ImGui::DragFloat("X##scale", &position.scale.x, 0.1f, 0.1f, 10.0f, "%.2f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Y##scale", &position.scale.y, 0.1f, 0.1f, 10.0f, "%.2f");
    ImGui::SameLine();
    changed |= ImGui::DragFloat("Z##scale", &position.scale.z, 0.1f, 0.1f, 10.0f, "%.2f");
    ImGui::PopItemWidth();

    if (changed && on_position_changed_) {
        on_position_changed_(position);
    }
}

void PlatePositionEditor::RenderAdvancedControls() {
    ImGui::Text("Advanced Controls");
    ImGui::Checkbox("Lock proportions", &editing_position_.lock_proportions);
    ImGui::Checkbox("Snap to grid", &editing_position_.snap_to_grid);

    if (editing_position_.snap_to_grid) {
        ImGui::SameLine();
        ImGui::PushItemWidth(60);
        ImGui::DragFloat("Grid size", &editing_position_.grid_size, 1.0f, 0.1f, 100.0f, "%.1f");
        ImGui::PopItemWidth();
    }
}

void PlatePositionEditor::RenderPlacementWarnings(const std::vector<std::string>& warnings) {
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "⚠️ Placement Warnings:");

    for (const auto& warning : warnings) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "• %s", warning.c_str());
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// BuildPlateSettingsPanel Implementation
// ═══════════════════════════════════════════════════════════════════════════

BuildPlateSettingsPanel::BuildPlateSettingsPanel() : selected_preset_(0) {}

void BuildPlateSettingsPanel::Render(BuildPlateVisualizer& visualizer) {
    ImGui::Text("⚙️ Build Plate Settings");
    ImGui::Separator();

    RenderPlateSelection(visualizer);
    ImGui::Spacing();

    if (ImGui::CollapsingHeader("Grid Settings")) {
        RenderGridControls();
    }

    if (ImGui::CollapsingHeader("Appearance")) {
        RenderAppearanceControls();
    }

    if (ImGui::CollapsingHeader("View Controls")) {
        RenderViewControls(visualizer);
    }
}

void BuildPlateSettingsPanel::RenderPlateSelection(BuildPlateVisualizer& visualizer) {
    ImGui::Text("Build Plate:");

    auto presets = BuildPlatePresets::GetStandardBuildVolumes();
    std::vector<const char*> preset_names;
    for (const auto& preset : presets) {
        preset_names.push_back(preset.name.c_str());
    }

    if (ImGui::Combo("##plate_preset", &selected_preset_, preset_names.data(), static_cast<int>(preset_names.size()))) {
        visualizer.SetBuildPlateSize(presets[selected_preset_].type);
        if (on_settings_changed_) {
            on_settings_changed_();
        }
    }

    // Display current build volume info
    auto volume = visualizer.GetBuildVolume();
    ImGui::Text("Size: %.0f × %.0f × %.0f mm", volume.width, volume.depth, volume.height);
}

void BuildPlateSettingsPanel::RenderGridControls() {
    bool changed = false;

    changed |= ImGui::Checkbox("Show grid", &grid_settings_.show_grid);
    changed |= ImGui::Checkbox("Show axes", &grid_settings_.show_axes);

    if (grid_settings_.show_grid) {
        changed |= ImGui::DragFloat("Grid spacing", &grid_settings_.grid_spacing, 1.0f, 1.0f, 100.0f, "%.1f");
        changed |= ImGui::SliderInt("Grid divisions", &grid_settings_.grid_divisions, 5, 50);
    }

    if (changed && on_settings_changed_) {
        on_settings_changed_();
    }
}

void BuildPlateSettingsPanel::RenderAppearanceControls() {
    bool changed = false;

    changed |= ImGui::Checkbox("Show safe zones", &plate_appearance_.show_safe_zones);
    changed |= ImGui::Checkbox("Show height markers", &plate_appearance_.show_height_markers);

    changed |= ImGui::ColorEdit3("Plate color", (float*)&plate_appearance_.plate_color);
    changed |= ImGui::ColorEdit3("Grid color", (float*)&grid_settings_.grid_color);

    if (changed && on_settings_changed_) {
        on_settings_changed_();
    }
}

void BuildPlateSettingsPanel::RenderViewControls(BuildPlateVisualizer& visualizer) {
    if (ImGui::Button("🔄 Reset View")) {
        visualizer.ResetView();
    }

    ImGui::SameLine();
    if (ImGui::Button("🏠 Top View")) {
        visualizer.SetViewAngles(0.0f, 90.0f);
    }

    ImGui::SameLine();
    if (ImGui::Button("👁️ Front View")) {
        visualizer.SetViewAngles(0.0f, 0.0f);
    }
}

} // namespace build_plate
} // namespace gui
} // namespace turbo_snail