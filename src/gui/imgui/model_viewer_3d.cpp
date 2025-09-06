#include "model_viewer_3d.hpp"
#include <algorithm>
#include <vector>

namespace turbo_snail {
namespace gui {
namespace viewer3d {

// View mode names for UI
static const char* VIEW_MODE_NAMES[] = {
    "🎨 Solid",
    "📐 Wireframe", 
    "⚡ X-Ray"
};

const char** GetViewModeNames() {
    return VIEW_MODE_NAMES;
}

int GetViewModeCount() {
    return sizeof(VIEW_MODE_NAMES) / sizeof(VIEW_MODE_NAMES[0]);
}

ImVec2 ProjectPoint3DToScreen(
    double x, double y, double z,
    float model_center_x, float model_center_y, float model_center_z,
    float scale,
    ImVec2 screen_center
) {
    // Center the model
    double cx = x - model_center_x;
    double cy = y - model_center_y;
    double cz = z - model_center_z;
    
    // Isometric projection matrix (standard 30-degree angles)
    double iso_x = (cx - cy) * 0.866025f;  // cos(30°) = √3/2
    double iso_y = (cx + cy) * 0.5f - cz;  // sin(30°) = 1/2
    
    return ImVec2(
        screen_center.x + (float)(iso_x * scale),
        screen_center.y + (float)(iso_y * scale)
    );
}

void RenderModel3D(
    const geometry::Mesh& mesh,
    const geometry::Mesh::BoundingBox& bounds,
    int triangle_count,
    ViewMode view_mode,
    ImVec4 filament_color,
    ImVec2 viewer_size,
    ImVec2 canvas_pos
) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 model_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
    
    // Calculate model scaling
    float model_width = bounds.max_point.x - bounds.min_point.x;
    float model_height = bounds.max_point.y - bounds.min_point.y;
    float max_dimension = (model_width > model_height) ? model_width : model_height;
    float min_viewer = (viewer_size.x < viewer_size.y) ? viewer_size.x : viewer_size.y;
    float scale = (min_viewer * 0.6f) / ((max_dimension > 0.1f) ? max_dimension : 0.1f);
    
    // Model centering
    float model_center_x = (bounds.min_point.x + bounds.max_point.x) * 0.5f;
    float model_center_y = (bounds.min_point.y + bounds.max_point.y) * 0.5f;
    float model_center_z = (bounds.min_point.z + bounds.max_point.z) * 0.5f;
    
    // Colors based on filament selection
    ImU32 wireframe_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
        filament_color.x * 0.8f, 
        filament_color.y * 0.8f, 
        filament_color.z * 0.8f, 
        0.9f));
    ImU32 solid_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
        filament_color.x * 0.7f,
        filament_color.y * 0.7f,
        filament_color.z * 0.7f,
        0.6f));
    
    // Triangle depth sorting for proper 3D rendering
    struct TriangleDepth {
        int index;
        float depth;
        const geometry::Triangle* triangle;
    };
    
    std::vector<TriangleDepth> sorted_triangles;
    int triangles_to_draw = (triangle_count < 1000) ? triangle_count : 1000;
    sorted_triangles.reserve(triangles_to_draw);
    
    // Calculate depth for each triangle
    for (int i = 0; i < triangles_to_draw; i++) {
        const auto& triangle = mesh.triangles[i];
        
        // Triangle centroid for depth sorting
        float centroid_x = (triangle.vertices[0].x + triangle.vertices[1].x + triangle.vertices[2].x) / 3.0f;
        float centroid_y = (triangle.vertices[0].y + triangle.vertices[1].y + triangle.vertices[2].y) / 3.0f;
        float centroid_z = (triangle.vertices[0].z + triangle.vertices[1].z + triangle.vertices[2].z) / 3.0f;
        
        // Depth using isometric viewing direction
        float depth = centroid_x * 0.577f + centroid_y * 0.577f + centroid_z * 0.577f;
        
        sorted_triangles.push_back({i, depth, &triangle});
    }
    
    // Sort triangles by depth (back to front)
    std::sort(sorted_triangles.begin(), sorted_triangles.end(), 
        [](const TriangleDepth& a, const TriangleDepth& b) {
            return a.depth > b.depth;
        });
    
    // Render sorted triangles
    for (const auto& tri_depth : sorted_triangles) {
        const auto& triangle = *tri_depth.triangle;
        
        // Project 3D vertices to 2D
        ImVec2 p1 = ProjectPoint3DToScreen(
            triangle.vertices[0].x, triangle.vertices[0].y, triangle.vertices[0].z,
            model_center_x, model_center_y, model_center_z, scale, model_center);
        ImVec2 p2 = ProjectPoint3DToScreen(
            triangle.vertices[1].x, triangle.vertices[1].y, triangle.vertices[1].z,
            model_center_x, model_center_y, model_center_z, scale, model_center);
        ImVec2 p3 = ProjectPoint3DToScreen(
            triangle.vertices[2].x, triangle.vertices[2].y, triangle.vertices[2].z,
            model_center_x, model_center_y, model_center_z, scale, model_center);
        
        // Render based on view mode
        if (view_mode == SOLID) {
            draw_list->AddTriangleFilled(p1, p2, p3, solid_color);
        }
        
        if (view_mode == WIREFRAME || view_mode == XRAY) {
            draw_list->AddLine(p1, p2, wireframe_color, 1.0f);
            draw_list->AddLine(p2, p3, wireframe_color, 1.0f);
            draw_list->AddLine(p3, p1, wireframe_color, 1.0f);
        }
    }
}

} // namespace viewer3d
} // namespace gui
} // namespace turbo_snail