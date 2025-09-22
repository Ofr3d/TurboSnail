#pragma once

#include <imgui.h>
#include <algorithm>
#include "../../engine/geometry/geometry_types.hpp"

// Enhanced 3D Model Viewer Component - OrcaSlicer Style
namespace turbo_snail {
namespace gui {
namespace viewer3d {

// Enhanced view modes
enum ViewMode {
    SOLID = 0,
    WIREFRAME = 1,
    XRAY = 2,
    SOLID_WIREFRAME = 3  // Combination mode
};

// Camera and interaction state
struct Camera3D {
    float rotation_x = 30.0f;    // Default isometric angle
    float rotation_y = 45.0f;    // Default isometric angle  
    float rotation_z = 0.0f;
    float zoom = 1.0f;
    ImVec2 pan_offset = {0.0f, 0.0f};
    
    // Camera manipulation
    bool is_dragging = false;
    bool is_panning = false;
    ImVec2 last_mouse_pos = {0.0f, 0.0f};
};

// Professional build plate configuration
struct BuildPlate {
    ImVec2 size = {220.0f, 220.0f};  // Default build size (Bambu A1)
    ImVec4 plate_color = {0.15f, 0.15f, 0.2f, 1.0f};
    ImVec4 grid_color = {0.3f, 0.3f, 0.4f, 0.5f};
    ImVec4 major_grid_color = {0.45f, 0.45f, 0.55f, 0.7f};
    ImVec4 dimension_color = {0.8f, 0.8f, 0.9f, 0.8f};
    ImVec4 heated_bed_color = {1.0f, 0.4f, 0.2f, 0.3f};  // Warm orange glow
    bool show_grid = true;
    bool show_axes = true;
    bool show_dimensions = true;
    bool show_heated_bed = false;
    bool show_shadows = true;
    float grid_spacing = 10.0f;  // mm
    float major_grid_spacing = 50.0f;  // mm - for thicker grid lines
    float bed_temperature = 0.0f;  // 0-100°C for heated bed visualization
    float shadow_opacity = 0.15f;
    float plate_thickness = 2.0f;  // mm
};

// Enhanced lighting system
struct Lighting {
    float light_direction_x = 0.577f;  // Normalized diagonal X
    float light_direction_y = 0.577f;  // Normalized diagonal Y  
    float light_direction_z = 0.577f;  // Normalized diagonal Z
    float ambient_intensity = 0.3f;
    float diffuse_intensity = 0.7f;
    bool enable_lighting = true;
};

// Performance settings for large models
struct PerformanceSettings {
    bool enable_lod = true;          // Level of detail optimization
    int max_triangles_full = 20000;  // Full detail triangle limit (reduced)
    int max_triangles_med = 50000;  // Medium detail triangle limit (reduced)
    int triangle_skip_factor = 1;    // Skip factor for large models
    bool enable_frustum_culling = true;  // Cull triangles outside view
    bool enable_backface_culling = true; // Cull back-facing triangles
};

// Professional model viewer with OrcaSlicer-style features
class ModelViewer3D {
private:
    Camera3D camera;
    BuildPlate build_plate;
    Lighting lighting;
    PerformanceSettings performance;
    
    // Model transformation state
    float model_rotation_x = 0.0f;
    float model_rotation_y = 0.0f;
    float model_rotation_z = 0.0f;
    float model_scale = 1.0f;
    ImVec2 model_position = {0.0f, 0.0f};  // X,Y offset on build plate
    bool model_selection_enabled = false;
    bool model_is_selected = false;
    
public:
    // Main rendering function with enhanced features
    void Render(
        const geometry::Mesh& mesh,
        const geometry::Mesh::BoundingBox& bounds,
        int triangle_count,
        ViewMode view_mode,
        ImVec4 filament_color,
        ImVec2 viewer_size,
        ImVec2 canvas_pos
    );
    
    // Interactive camera controls
    void HandleInput(ImVec2 viewer_size, ImVec2 canvas_pos);
    
    // Reset camera to default isometric view
    void ResetView();
    
    // Zoom to fit model
    void ZoomToFit(const geometry::Mesh::BoundingBox& bounds);
    
    // Configure build plate
    void SetBuildPlate(ImVec2 size) { build_plate.size = size; }
    void SetBuildPlateHeated(bool heated, float temperature = 60.0f) { 
        build_plate.show_heated_bed = heated; 
        build_plate.bed_temperature = temperature; 
    }
    void EnableBuildPlateShadows(bool enabled) { build_plate.show_shadows = enabled; }
    void EnableBuildPlateDimensions(bool enabled) { build_plate.show_dimensions = enabled; }
    
    // Get build plate configuration for UI controls
    BuildPlate& GetBuildPlate() { return build_plate; }
    
    // AI Orientation Optimization
    void SetOptimalOrientation(const std::string& optimization_type);
    void ResetOrientation();
    
    // Manual rotation controls
    void RotateModel(float x_degrees, float y_degrees, float z_degrees);
    void SetModelOrientation(float x_degrees, float y_degrees, float z_degrees);
    
    // Model positioning and scaling controls
    void SetModelPosition(float x_mm, float y_mm) { model_position = {x_mm, y_mm}; }
    void MoveModel(float delta_x, float delta_y) { model_position.x += delta_x; model_position.y += delta_y; }
    void SetModelScale(float scale) { 
        model_scale = (scale < 0.1f) ? 0.1f : ((scale > 10.0f) ? 10.0f : scale); 
    }
    void ScaleModel(float scale_factor) { SetModelScale(model_scale * scale_factor); }
    
    // Model selection and interaction
    void EnableModelSelection(bool enabled) { model_selection_enabled = enabled; }
    bool IsModelSelected() const { return model_is_selected; }
    void SelectModel(bool selected) { model_is_selected = selected; }
    
    // Model centering on build plate
    void CenterModelOnBuildPlate();
    void AutoPositionModel(const geometry::Mesh::BoundingBox& bounds);
    
    // Performance controls
    void SetPerformanceMode(bool high_performance) { 
        performance.enable_lod = high_performance;
        performance.enable_frustum_culling = high_performance;
        performance.enable_backface_culling = high_performance;
    }
    void SetTriangleLimits(int full_detail, int med_detail) {
        performance.max_triangles_full = full_detail;
        performance.max_triangles_med = med_detail;
    }
    
    // Get current states for UI feedback
    const Camera3D& GetCamera() const { return camera; }
    const PerformanceSettings& GetPerformanceSettings() const { return performance; }
    float GetModelScale() const { return model_scale; }
    ImVec2 GetModelPosition() const { return model_position; }
};

// Enhanced 3D projection with camera support
ImVec2 ProjectPoint3DToScreen(
    double x, double y, double z,
    const Camera3D& camera,
    float model_center_x, float model_center_y, float model_center_z,
    float scale,
    ImVec2 screen_center
);

// Calculate lighting for triangle based on normal
float CalculateTriangleLighting(
    const geometry::Triangle& triangle,
    const Lighting& lighting
);

// Professional build plate rendering
void RenderBuildPlate(
    ImDrawList* draw_list,
    const BuildPlate& plate,
    const Camera3D& camera,
    ImVec2 canvas_pos,
    ImVec2 viewer_size,
    float scale
);

// Get view mode names for UI (enhanced)
const char** GetViewModeNames();
int GetViewModeCount();

} // namespace viewer3d
} // namespace gui
} // namespace turbo_snail