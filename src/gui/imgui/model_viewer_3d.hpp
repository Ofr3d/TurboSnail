#pragma once

#include <imgui.h>
#include "../../core/geometry/geometry_types.hpp"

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
    bool show_grid = true;
    bool show_axes = true;
    float grid_spacing = 10.0f;  // mm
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

// Professional model viewer with OrcaSlicer-style features
class ModelViewer3D {
private:
    Camera3D camera;
    BuildPlate build_plate;
    Lighting lighting;
    
    // Model transformation state
    float model_rotation_x = 0.0f;
    float model_rotation_y = 0.0f;
    float model_rotation_z = 0.0f;
    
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
    
    // AI Orientation Optimization
    void SetOptimalOrientation(const std::string& optimization_type);
    void ResetOrientation();
    
    // Manual rotation controls
    void RotateModel(float x_degrees, float y_degrees, float z_degrees);
    void SetModelOrientation(float x_degrees, float y_degrees, float z_degrees);
    
    // Get current camera state for UI feedback
    const Camera3D& GetCamera() const { return camera; }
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