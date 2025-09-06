#pragma once

#include <imgui.h>
#include "../../core/geometry/geometry_types.hpp"

// 3D Model Viewer Component
namespace turbo_snail {
namespace gui {
namespace viewer3d {

// View modes
enum ViewMode {
    SOLID = 0,
    WIREFRAME = 1,
    XRAY = 2
};

// 3D projection and rendering
void RenderModel3D(
    const geometry::Mesh& mesh,
    const geometry::Mesh::BoundingBox& bounds,
    int triangle_count,
    ViewMode view_mode,
    ImVec4 filament_color,
    ImVec2 viewer_size,
    ImVec2 canvas_pos
);

// Isometric projection function
ImVec2 ProjectPoint3DToScreen(
    double x, double y, double z,
    float model_center_x, float model_center_y, float model_center_z,
    float scale,
    ImVec2 screen_center
);

// Get view mode names for UI
const char** GetViewModeNames();
int GetViewModeCount();

} // namespace viewer3d
} // namespace gui
} // namespace turbo_snail