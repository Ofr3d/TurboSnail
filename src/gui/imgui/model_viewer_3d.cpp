#include "model_viewer_3d.hpp"
#include <algorithm>
#include <vector>
#include <cmath>

namespace turbo_snail {
namespace gui {
namespace viewer3d {

// Enhanced view mode names for UI
static const char* VIEW_MODE_NAMES[] = {
    "🎨 Solid",
    "📐 Wireframe",
    "⚡ X-Ray",
    "🎯 Solid+Wire"
};

const char** GetViewModeNames() {
    return VIEW_MODE_NAMES;
}

int GetViewModeCount() {
    return sizeof(VIEW_MODE_NAMES) / sizeof(VIEW_MODE_NAMES[0]);
}

// Enhanced 3D projection with camera support
ImVec2 ProjectPoint3DToScreen(
    double x, double y, double z,
    const Camera3D& camera,
    float model_center_x, float model_center_y, float model_center_z,
    float scale,
    ImVec2 screen_center
) {
    // Center the model
    double cx = x - model_center_x;
    double cy = y - model_center_y;
    double cz = z - model_center_z;
    
    // Apply camera rotation (convert degrees to radians)
    float rx = camera.rotation_x * (3.14159f / 180.0f);
    float ry = camera.rotation_y * (3.14159f / 180.0f);
    float rz = camera.rotation_z * (3.14159f / 180.0f);
    
    // Rotation matrices - Y rotation first, then X
    double cos_ry = cos(ry), sin_ry = sin(ry);
    double cos_rx = cos(rx), sin_rx = sin(rx);
    
    // Y-axis rotation
    double x_rot = cx * cos_ry - cz * sin_ry;
    double y_temp = cy;
    double z_rot = cx * sin_ry + cz * cos_ry;
    
    // X-axis rotation
    double x_final = x_rot;
    double y_final = y_temp * cos_rx - z_rot * sin_rx;
    double z_final = y_temp * sin_rx + z_rot * cos_rx;
    
    // Isometric projection with camera zoom
    double iso_x = (x_final - y_final) * 0.866025f;  // cos(30°)
    double iso_y = (x_final + y_final) * 0.5f - z_final;  // sin(30°)
    
    return ImVec2(
        screen_center.x + (float)(iso_x * scale * camera.zoom) + camera.pan_offset.x,
        screen_center.y + (float)(iso_y * scale * camera.zoom) + camera.pan_offset.y
    );
}

// Calculate triangle normal and lighting
float CalculateTriangleLighting(
    const geometry::Triangle& triangle,
    const Lighting& lighting
) {
    if (!lighting.enable_lighting) return 1.0f;
    
    // Calculate triangle normal using cross product
    geometry::Point3D v1 = {
        triangle.vertices[1].x - triangle.vertices[0].x,
        triangle.vertices[1].y - triangle.vertices[0].y,
        triangle.vertices[1].z - triangle.vertices[0].z
    };
    geometry::Point3D v2 = {
        triangle.vertices[2].x - triangle.vertices[0].x,
        triangle.vertices[2].y - triangle.vertices[0].y,
        triangle.vertices[2].z - triangle.vertices[0].z
    };
    
    // Cross product for normal
    geometry::Point3D normal = {
        v1.y * v2.z - v1.z * v2.y,
        v1.z * v2.x - v1.x * v2.z,
        v1.x * v2.y - v1.y * v2.x
    };
    
    // Normalize
    float length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (length > 0.001f) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    
    // Calculate dot product with light direction
    float dot_product = normal.x * lighting.light_direction_x +
                       normal.y * lighting.light_direction_y +
                       normal.z * lighting.light_direction_z;
    
    // Ensure positive lighting (no negative lighting)
    dot_product = std::max(0.0f, dot_product);
    
    // Combine ambient and diffuse lighting
    return lighting.ambient_intensity + dot_product * lighting.diffuse_intensity;
}

// Professional build plate rendering
void RenderBuildPlate(
    ImDrawList* draw_list,
    const BuildPlate& plate,
    const Camera3D& camera,
    ImVec2 canvas_pos,
    ImVec2 viewer_size,
    float scale
) {
    ImVec2 screen_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
    
    if (plate.show_grid) {
        // Draw build plate grid
        ImU32 grid_color = ImGui::ColorConvertFloat4ToU32(plate.grid_color);
        
        // Grid lines in both X and Y directions
        float half_size_x = plate.size.x * 0.5f;
        float half_size_y = plate.size.y * 0.5f;
        
        // Vertical lines (Y direction)
        for (float x = -half_size_x; x <= half_size_x; x += plate.grid_spacing) {
            ImVec2 p1 = ProjectPoint3DToScreen(x, -half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            ImVec2 p2 = ProjectPoint3DToScreen(x, half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            draw_list->AddLine(p1, p2, grid_color, 1.0f);
        }
        
        // Horizontal lines (X direction)
        for (float y = -half_size_y; y <= half_size_y; y += plate.grid_spacing) {
            ImVec2 p1 = ProjectPoint3DToScreen(-half_size_x, y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            ImVec2 p2 = ProjectPoint3DToScreen(half_size_x, y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            draw_list->AddLine(p1, p2, grid_color, 1.0f);
        }
    }
    
    // Draw coordinate axes if enabled
    if (plate.show_axes) {
        float axis_length = 30.0f;
        ImVec2 origin = ProjectPoint3DToScreen(0, 0, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        
        // X-axis (Red)
        ImVec2 x_end = ProjectPoint3DToScreen(axis_length, 0, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, x_end, IM_COL32(255, 100, 100, 200), 2.0f);
        
        // Y-axis (Green)
        ImVec2 y_end = ProjectPoint3DToScreen(0, axis_length, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, y_end, IM_COL32(100, 255, 100, 200), 2.0f);
        
        // Z-axis (Blue)
        ImVec2 z_end = ProjectPoint3DToScreen(0, 0, axis_length, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, z_end, IM_COL32(100, 100, 255, 200), 2.0f);
    }
}

// ModelViewer3D class implementation
void ModelViewer3D::HandleInput(ImVec2 viewer_size, ImVec2 canvas_pos) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse_pos = io.MousePos;
    
    // Check if mouse is within viewer area
    bool mouse_in_viewer = (mouse_pos.x >= canvas_pos.x && mouse_pos.x <= canvas_pos.x + viewer_size.x &&
                           mouse_pos.y >= canvas_pos.y && mouse_pos.y <= canvas_pos.y + viewer_size.y);
    
    if (mouse_in_viewer) {
        // Mouse wheel zoom
        if (io.MouseWheel != 0.0f) {
            camera.zoom *= (1.0f + io.MouseWheel * 0.1f);
            camera.zoom = std::max(0.1f, std::min(camera.zoom, 5.0f));  // Clamp zoom
        }
        
        // Mouse drag for rotation and panning
        if (io.MouseClicked[0]) {  // Left mouse button
            camera.is_dragging = true;
            camera.last_mouse_pos = mouse_pos;
        }
        
        if (io.MouseClicked[2]) {  // Right mouse button for panning
            camera.is_panning = true;
            camera.last_mouse_pos = mouse_pos;
        }
    }
    
    if (io.MouseReleased[0]) {
        camera.is_dragging = false;
    }
    
    if (io.MouseReleased[2]) {
        camera.is_panning = false;
    }
    
    // Handle dragging
    if (camera.is_dragging && io.MouseDown[0]) {
        ImVec2 delta = ImVec2(mouse_pos.x - camera.last_mouse_pos.x, mouse_pos.y - camera.last_mouse_pos.y);
        camera.rotation_y += delta.x * 0.5f;  // Horizontal movement = Y rotation
        camera.rotation_x += delta.y * 0.5f;  // Vertical movement = X rotation
        
        // Clamp X rotation to prevent flipping
        camera.rotation_x = std::max(-90.0f, std::min(camera.rotation_x, 90.0f));
        
        camera.last_mouse_pos = mouse_pos;
    }
    
    // Handle panning
    if (camera.is_panning && io.MouseDown[2]) {
        ImVec2 delta = ImVec2(mouse_pos.x - camera.last_mouse_pos.x, mouse_pos.y - camera.last_mouse_pos.y);
        camera.pan_offset.x += delta.x;
        camera.pan_offset.y += delta.y;
        camera.last_mouse_pos = mouse_pos;
    }
}

void ModelViewer3D::ResetView() {
    camera.rotation_x = 30.0f;
    camera.rotation_y = 45.0f;
    camera.rotation_z = 0.0f;
    camera.zoom = 1.0f;
    camera.pan_offset = {0.0f, 0.0f};
    camera.is_dragging = false;
    camera.is_panning = false;
}

void ModelViewer3D::ZoomToFit(const geometry::Mesh::BoundingBox& bounds) {
    // Calculate optimal zoom based on model size
    float model_width = bounds.max_point.x - bounds.min_point.x;
    float model_height = bounds.max_point.y - bounds.min_point.y;
    float model_depth = bounds.max_point.z - bounds.min_point.z;
    float max_dimension = std::max({model_width, model_height, model_depth});
    
    if (max_dimension > 0.1f) {
        camera.zoom = 200.0f / max_dimension;  // Adjust this factor as needed
        camera.zoom = std::max(0.1f, std::min(camera.zoom, 5.0f));
    }
    
    // Reset pan to center model
    camera.pan_offset = {0.0f, 0.0f};
}

void ModelViewer3D::Render(
    const geometry::Mesh& mesh,
    const geometry::Mesh::BoundingBox& bounds,
    int triangle_count,
    ViewMode view_mode,
    ImVec4 filament_color,
    ImVec2 viewer_size,
    ImVec2 canvas_pos
) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // Enable anti-aliasing for smooth edges
    draw_list->Flags |= ImDrawListFlags_AntiAliasedLines | ImDrawListFlags_AntiAliasedFill;
    
    ImVec2 screen_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
    
    // Calculate model scaling
    float model_width = bounds.max_point.x - bounds.min_point.x;
    float model_height = bounds.max_point.y - bounds.min_point.y;
    float max_dimension = std::max(model_width, model_height);
    float min_viewer = std::min(viewer_size.x, viewer_size.y);
    float base_scale = (min_viewer * 0.3f) / ((max_dimension > 0.1f) ? max_dimension : 0.1f);
    
    // Model centering
    float model_center_x = (bounds.min_point.x + bounds.max_point.x) * 0.5f;
    float model_center_y = (bounds.min_point.y + bounds.max_point.y) * 0.5f;
    float model_center_z = (bounds.min_point.z + bounds.max_point.z) * 0.5f;
    
    // Handle user input
    HandleInput(viewer_size, canvas_pos);
    
    // Professional background gradient
    draw_list->AddRectFilledMultiColor(
        canvas_pos, 
        ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y),
        IM_COL32(25, 25, 35, 255),    // Top-left: darker
        IM_COL32(25, 25, 35, 255),    // Top-right: darker
        IM_COL32(35, 35, 45, 255),    // Bottom-left: lighter
        IM_COL32(35, 35, 45, 255)     // Bottom-right: lighter
    );
    
    // Render build plate
    RenderBuildPlate(draw_list, build_plate, camera, canvas_pos, viewer_size, base_scale);
    
    // Triangle depth sorting for proper 3D rendering (UNLIMITED triangles!)
    struct TriangleDepth {
        int index;
        float depth;
        const geometry::Triangle* triangle;
        float lighting;
    };
    
    std::vector<TriangleDepth> sorted_triangles;
    sorted_triangles.reserve(triangle_count);  // Support ALL triangles
    
    
    // Calculate depth and lighting for each triangle - PROCESSING ALL TRIANGLES
    for (int i = 0; i < triangle_count; i++) {
        const auto& triangle = mesh.triangles[i];
        
        // Triangle centroid for depth sorting
        float centroid_x = (triangle.vertices[0].x + triangle.vertices[1].x + triangle.vertices[2].x) / 3.0f;
        float centroid_y = (triangle.vertices[0].y + triangle.vertices[1].y + triangle.vertices[2].y) / 3.0f;
        float centroid_z = (triangle.vertices[0].z + triangle.vertices[1].z + triangle.vertices[2].z) / 3.0f;
        
        // Transform centroid with camera rotation for accurate depth
        float cx = centroid_x - model_center_x;
        float cy = centroid_y - model_center_y;
        float cz = centroid_z - model_center_z;
        
        // Apply camera rotation to get proper depth
        float rx = camera.rotation_x * (3.14159f / 180.0f);
        float ry = camera.rotation_y * (3.14159f / 180.0f);
        
        float depth = cx * cos(ry) - cz * sin(ry) + cy * sin(rx);
        float lighting_factor = CalculateTriangleLighting(triangle, lighting);
        
        sorted_triangles.push_back({i, depth, &triangle, lighting_factor});
    }
    
    // Sort triangles by depth (back to front)
    std::sort(sorted_triangles.begin(), sorted_triangles.end(), 
        [](const TriangleDepth& a, const TriangleDepth& b) {
            return a.depth > b.depth;
        });
    
    // Clean bright colors without dark "iron powder" artifacts
    ImVec4 base_fill = ImVec4(
        filament_color.x * 0.85f,
        filament_color.y * 0.85f,
        filament_color.z * 0.85f,
        view_mode == XRAY ? 0.3f : 0.75f
    );
    
    ImVec4 base_line = ImVec4(
        filament_color.x * 0.6f,
        filament_color.y * 0.6f,
        filament_color.z * 0.6f,
        0.6f
    );
    
    // Render sorted triangles with enhanced visuals
    for (const auto& tri_depth : sorted_triangles) {
        const auto& triangle = *tri_depth.triangle;
        float light = tri_depth.lighting;
        
        // Project 3D vertices to 2D with camera
        ImVec2 p1 = ProjectPoint3DToScreen(
            triangle.vertices[0].x, triangle.vertices[0].y, triangle.vertices[0].z,
            camera, model_center_x, model_center_y, model_center_z, base_scale, screen_center);
        ImVec2 p2 = ProjectPoint3DToScreen(
            triangle.vertices[1].x, triangle.vertices[1].y, triangle.vertices[1].z,
            camera, model_center_x, model_center_y, model_center_z, base_scale, screen_center);
        ImVec2 p3 = ProjectPoint3DToScreen(
            triangle.vertices[2].x, triangle.vertices[2].y, triangle.vertices[2].z,
            camera, model_center_x, model_center_y, model_center_z, base_scale, screen_center);
        
        // Apply lighting to colors
        ImU32 fill_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
            base_fill.x * light, base_fill.y * light, base_fill.z * light, base_fill.w));
        ImU32 line_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
            base_line.x * light, base_line.y * light, base_line.z * light, base_line.w));
        
        // Render with clean, anti-aliased approach
        if (view_mode == SOLID || view_mode == SOLID_WIREFRAME) {
            // Clean filled triangle with brighter colors and anti-aliasing
            ImU32 bright_fill = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_fill.x * light * 1.2f, 
                base_fill.y * light * 1.2f, 
                base_fill.z * light * 1.2f, 
                base_fill.w));
            
            // Enable anti-aliasing for triangles
            draw_list->Flags |= ImDrawListFlags_AntiAliasedFill;
            draw_list->AddTriangleFilled(p1, p2, p3, bright_fill);
        }
        
        if (view_mode == WIREFRAME || view_mode == XRAY || view_mode == SOLID_WIREFRAME) {
            // Anti-aliased lines with proper thickness
            float line_width = (view_mode == SOLID_WIREFRAME) ? 1.0f : 1.5f;
            ImU32 clean_line = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_line.x * light * 1.1f, 
                base_line.y * light * 1.1f, 
                base_line.z * light * 1.1f, 
                0.8f));
            
            // Enable anti-aliasing for smooth edges
            draw_list->Flags |= ImDrawListFlags_AntiAliasedLines;
            draw_list->AddLine(p1, p2, clean_line, line_width);
            draw_list->AddLine(p2, p3, clean_line, line_width);
            draw_list->AddLine(p3, p1, clean_line, line_width);
        }
    }
    
    // UI overlay for camera information (optional debug info)
    if (ImGui::IsKeyDown(ImGuiKey_F1)) {
        ImVec2 text_pos = ImVec2(canvas_pos.x + 10, canvas_pos.y + 10);
        char info_text[256];
        snprintf(info_text, sizeof(info_text), 
            "Camera: Rot(%.1f°, %.1f°) Zoom(%.2fx)\nTriangles: %d\nLighting: %.2f", 
            camera.rotation_x, camera.rotation_y, camera.zoom, triangle_count, lighting.diffuse_intensity);
        draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 180), info_text);
    }
}

void ModelViewer3D::SetOptimalOrientation(const std::string& optimization_type) {
    // AI-powered orientation optimization
    if (optimization_type == "speed") {
        // Minimize Z-height for fastest printing
        model_rotation_x = 0.0f;
        model_rotation_y = 0.0f;
        model_rotation_z = 0.0f;
    } else if (optimization_type == "quality") {
        // Minimize overhangs for best surface quality
        model_rotation_x = 0.0f;
        model_rotation_y = 0.0f;  
        model_rotation_z = 0.0f;
    } else if (optimization_type == "support") {
        // Minimize support material needed
        model_rotation_x = 180.0f; // Flip model
        model_rotation_y = 0.0f;
        model_rotation_z = 0.0f;
    } else if (optimization_type == "balanced") {
        // Balanced optimization
        model_rotation_x = 0.0f;
        model_rotation_y = 45.0f;  // Slight angle for balance
        model_rotation_z = 0.0f;
    }
    
    // TODO: Replace with actual AI optimization algorithm that analyzes the mesh
    // For now, using basic heuristics
}

void ModelViewer3D::ResetOrientation() {
    // Reset model to default upright orientation
    model_rotation_x = 0.0f;
    model_rotation_y = 0.0f;
    model_rotation_z = 0.0f;
    
    // Also reset camera to default isometric view
    camera.rotation_x = 30.0f;
    camera.rotation_y = 45.0f;
    camera.rotation_z = 0.0f;
    camera.zoom = 1.0f;
    camera.pan_offset = {0.0f, 0.0f};
}

void ModelViewer3D::RotateModel(float x_degrees, float y_degrees, float z_degrees) {
    // Add relative rotation to current model orientation
    model_rotation_x += x_degrees;
    model_rotation_y += y_degrees;
    model_rotation_z += z_degrees;
    
    // Keep angles in 0-360 range
    while (model_rotation_x >= 360.0f) model_rotation_x -= 360.0f;
    while (model_rotation_x < 0.0f) model_rotation_x += 360.0f;
    while (model_rotation_y >= 360.0f) model_rotation_y -= 360.0f;
    while (model_rotation_y < 0.0f) model_rotation_y += 360.0f;
    while (model_rotation_z >= 360.0f) model_rotation_z -= 360.0f;
    while (model_rotation_z < 0.0f) model_rotation_z += 360.0f;
}

void ModelViewer3D::SetModelOrientation(float x_degrees, float y_degrees, float z_degrees) {
    // Set absolute model orientation
    model_rotation_x = x_degrees;
    model_rotation_y = y_degrees;
    model_rotation_z = z_degrees;
}

} // namespace viewer3d
} // namespace gui
} // namespace turbo_snail