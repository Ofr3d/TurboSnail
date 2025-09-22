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
    
    // Proper perspective projection with depth
    double perspective_distance = 500.0;  // Perspective distance
    double depth_factor = perspective_distance / (perspective_distance + z_final);

    // Apply perspective scaling
    double persp_x = x_final * depth_factor;
    double persp_y = y_final * depth_factor;

    // Simple orthographic projection (more reliable for 3D visualization)
    double screen_x = persp_x;
    double screen_y = persp_y - z_final * 0.5f;  // Account for height

    return ImVec2(
        screen_center.x + (float)(screen_x * scale * camera.zoom) + camera.pan_offset.x,
        screen_center.y + (float)(screen_y * scale * camera.zoom) + camera.pan_offset.y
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
    dot_product = (dot_product < 0.0f) ? 0.0f : dot_product;
    
    // Combine ambient and diffuse lighting
    return lighting.ambient_intensity + dot_product * lighting.diffuse_intensity;
}

// Professional build plate rendering with enhanced features
void RenderBuildPlate(
    ImDrawList* draw_list,
    const BuildPlate& plate,
    const Camera3D& camera,
    ImVec2 canvas_pos,
    ImVec2 viewer_size,
    float scale
) {
    ImVec2 screen_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
    float half_size_x = plate.size.x * 0.5f;
    float half_size_y = plate.size.y * 0.5f;
    
    // Draw build plate base with thickness
    if (plate.plate_thickness > 0.1f) {
        ImU32 plate_base_color = ImGui::ColorConvertFloat4ToU32(plate.plate_color);
        
        // Draw plate corners to create 3D effect
        ImVec2 corners[4] = {
            ProjectPoint3DToScreen(-half_size_x, -half_size_y, -plate.plate_thickness, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(half_size_x, -half_size_y, -plate.plate_thickness, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(half_size_x, half_size_y, -plate.plate_thickness, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(-half_size_x, half_size_y, -plate.plate_thickness, camera, 0, 0, 0, scale * 2.0f, screen_center)
        };
        
        // Draw plate outline
        for (int i = 0; i < 4; i++) {
            draw_list->AddLine(corners[i], corners[(i + 1) % 4], plate_base_color, 2.0f);
        }
    }
    
    // Heated bed visualization
    if (plate.show_heated_bed && plate.bed_temperature > 0.0f) {
        float heat_intensity = (plate.bed_temperature / 100.0f < 1.0f) ? plate.bed_temperature / 100.0f : 1.0f;
        ImVec4 heated_color = plate.heated_bed_color;
        heated_color.w *= heat_intensity;
        
        ImU32 heat_color = ImGui::ColorConvertFloat4ToU32(heated_color);
        
        // Draw heated bed as filled rectangle with gradient
        ImVec2 bed_corners[4] = {
            ProjectPoint3DToScreen(-half_size_x, -half_size_y, 0.1f, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(half_size_x, -half_size_y, 0.1f, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(half_size_x, half_size_y, 0.1f, camera, 0, 0, 0, scale * 2.0f, screen_center),
            ProjectPoint3DToScreen(-half_size_x, half_size_y, 0.1f, camera, 0, 0, 0, scale * 2.0f, screen_center)
        };
        
        // Draw heated bed glow effect
        draw_list->AddConvexPolyFilled(bed_corners, 4, heat_color);
        
        // Add temperature indicator
        ImVec2 temp_pos = ProjectPoint3DToScreen(half_size_x * 0.8f, half_size_y * 0.8f, 1.0f, camera, 0, 0, 0, scale * 2.0f, screen_center);
        char temp_text[32];
        snprintf(temp_text, sizeof(temp_text), "%.0f°C", plate.bed_temperature);
        draw_list->AddText(temp_pos, IM_COL32(255, 200, 150, 200), temp_text);
    }
    
    if (plate.show_grid) {
        ImU32 grid_color = ImGui::ColorConvertFloat4ToU32(plate.grid_color);
        ImU32 major_grid_color = ImGui::ColorConvertFloat4ToU32(plate.major_grid_color);
        
        // Minor grid lines (fine spacing)
        for (float x = -half_size_x; x <= half_size_x; x += plate.grid_spacing) {
            bool is_major = (std::fmod(std::abs(x), plate.major_grid_spacing) < 0.1f);
            ImU32 line_color = is_major ? major_grid_color : grid_color;
            float line_width = is_major ? 1.5f : 1.0f;
            
            ImVec2 p1 = ProjectPoint3DToScreen(x, -half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            ImVec2 p2 = ProjectPoint3DToScreen(x, half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            draw_list->AddLine(p1, p2, line_color, line_width);
        }
        
        for (float y = -half_size_y; y <= half_size_y; y += plate.grid_spacing) {
            bool is_major = (std::fmod(std::abs(y), plate.major_grid_spacing) < 0.1f);
            ImU32 line_color = is_major ? major_grid_color : grid_color;
            float line_width = is_major ? 1.5f : 1.0f;
            
            ImVec2 p1 = ProjectPoint3DToScreen(-half_size_x, y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            ImVec2 p2 = ProjectPoint3DToScreen(half_size_x, y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
            draw_list->AddLine(p1, p2, line_color, line_width);
        }
    }
    
    // Professional dimensions display
    if (plate.show_dimensions) {
        ImU32 dim_color = ImGui::ColorConvertFloat4ToU32(plate.dimension_color);
        
        // X dimension
        ImVec2 x_start = ProjectPoint3DToScreen(-half_size_x, -half_size_y - 20.0f, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        ImVec2 x_end = ProjectPoint3DToScreen(half_size_x, -half_size_y - 20.0f, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(x_start, x_end, dim_color, 1.5f);
        
        // X dimension arrows
        ImVec2 x_arrow1[3] = {x_start, {x_start.x + 8, x_start.y - 4}, {x_start.x + 8, x_start.y + 4}};
        ImVec2 x_arrow2[3] = {x_end, {x_end.x - 8, x_end.y - 4}, {x_end.x - 8, x_end.y + 4}};
        draw_list->AddTriangleFilled(x_arrow1[0], x_arrow1[1], x_arrow1[2], dim_color);
        draw_list->AddTriangleFilled(x_arrow2[0], x_arrow2[1], x_arrow2[2], dim_color);
        
        // X dimension text
        ImVec2 x_text_pos = {(x_start.x + x_end.x) * 0.5f - 15, x_start.y - 20};
        char x_text[32];
        snprintf(x_text, sizeof(x_text), "%.0fmm", plate.size.x);
        draw_list->AddText(x_text_pos, dim_color, x_text);
        
        // Y dimension
        ImVec2 y_start = ProjectPoint3DToScreen(-half_size_x - 20.0f, -half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        ImVec2 y_end = ProjectPoint3DToScreen(-half_size_x - 20.0f, half_size_y, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(y_start, y_end, dim_color, 1.5f);
        
        // Y dimension arrows
        ImVec2 y_arrow1[3] = {y_start, {y_start.x - 4, y_start.y + 8}, {y_start.x + 4, y_start.y + 8}};
        ImVec2 y_arrow2[3] = {y_end, {y_end.x - 4, y_end.y - 8}, {y_end.x + 4, y_end.y - 8}};
        draw_list->AddTriangleFilled(y_arrow1[0], y_arrow1[1], y_arrow1[2], dim_color);
        draw_list->AddTriangleFilled(y_arrow2[0], y_arrow2[1], y_arrow2[2], dim_color);
        
        // Y dimension text
        ImVec2 y_text_pos = {y_start.x - 40, (y_start.y + y_end.y) * 0.5f - 8};
        char y_text[32];
        snprintf(y_text, sizeof(y_text), "%.0fmm", plate.size.y);
        draw_list->AddText(y_text_pos, dim_color, y_text);
    }
    
    // Enhanced coordinate axes with labels
    if (plate.show_axes) {
        float axis_length = 30.0f;
        ImVec2 origin = ProjectPoint3DToScreen(0, 0, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        
        // X-axis (Red) with arrow
        ImVec2 x_end = ProjectPoint3DToScreen(axis_length, 0, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, x_end, IM_COL32(255, 100, 100, 220), 2.5f);
        // X-axis arrow
        ImVec2 x_dir = {x_end.x - origin.x, x_end.y - origin.y};
        float x_len = sqrt(x_dir.x * x_dir.x + x_dir.y * x_dir.y);
        if (x_len > 1.0f) {
            x_dir.x /= x_len; x_dir.y /= x_len;
            ImVec2 x_arrow[3] = {x_end, {x_end.x - x_dir.x * 6 - x_dir.y * 3, x_end.y - x_dir.y * 6 + x_dir.x * 3}, {x_end.x - x_dir.x * 6 + x_dir.y * 3, x_end.y - x_dir.y * 6 - x_dir.x * 3}};
            draw_list->AddTriangleFilled(x_arrow[0], x_arrow[1], x_arrow[2], IM_COL32(255, 100, 100, 220));
        }
        draw_list->AddText({x_end.x + 5, x_end.y - 8}, IM_COL32(255, 150, 150, 200), "X");
        
        // Y-axis (Green) with arrow
        ImVec2 y_end = ProjectPoint3DToScreen(0, axis_length, 0, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, y_end, IM_COL32(100, 255, 100, 220), 2.5f);
        ImVec2 y_dir = {y_end.x - origin.x, y_end.y - origin.y};
        float y_len = sqrt(y_dir.x * y_dir.x + y_dir.y * y_dir.y);
        if (y_len > 1.0f) {
            y_dir.x /= y_len; y_dir.y /= y_len;
            ImVec2 y_arrow[3] = {y_end, {y_end.x - y_dir.x * 6 - y_dir.y * 3, y_end.y - y_dir.y * 6 + y_dir.x * 3}, {y_end.x - y_dir.x * 6 + y_dir.y * 3, y_end.y - y_dir.y * 6 - y_dir.x * 3}};
            draw_list->AddTriangleFilled(y_arrow[0], y_arrow[1], y_arrow[2], IM_COL32(100, 255, 100, 220));
        }
        draw_list->AddText({y_end.x + 5, y_end.y - 8}, IM_COL32(150, 255, 150, 200), "Y");
        
        // Z-axis (Blue) with arrow
        ImVec2 z_end = ProjectPoint3DToScreen(0, 0, axis_length, camera, 0, 0, 0, scale * 2.0f, screen_center);
        draw_list->AddLine(origin, z_end, IM_COL32(100, 100, 255, 220), 2.5f);
        ImVec2 z_dir = {z_end.x - origin.x, z_end.y - origin.y};
        float z_len = sqrt(z_dir.x * z_dir.x + z_dir.y * z_dir.y);
        if (z_len > 1.0f) {
            z_dir.x /= z_len; z_dir.y /= z_len;
            ImVec2 z_arrow[3] = {z_end, {z_end.x - z_dir.x * 6 - z_dir.y * 3, z_end.y - z_dir.y * 6 + z_dir.x * 3}, {z_end.x - z_dir.x * 6 + z_dir.y * 3, z_end.y - z_dir.y * 6 - z_dir.x * 3}};
            draw_list->AddTriangleFilled(z_arrow[0], z_arrow[1], z_arrow[2], IM_COL32(100, 100, 255, 220));
        }
        draw_list->AddText({z_end.x + 5, z_end.y - 8}, IM_COL32(150, 150, 255, 200), "Z");
        
        // Origin marker
        draw_list->AddCircleFilled(origin, 3.0f, IM_COL32(255, 255, 255, 180), 8);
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
        // Mouse wheel zoom (or model scaling if model is selected)
        if (io.MouseWheel != 0.0f) {
            if (model_selection_enabled && model_is_selected && io.KeyCtrl) {
                // Scale model when Ctrl+Wheel with selected model
                float scale_factor = 1.0f + io.MouseWheel * 0.05f;
                ScaleModel(scale_factor);
            } else {
                // Regular camera zoom
                camera.zoom *= (1.0f + io.MouseWheel * 0.1f);
                camera.zoom = (camera.zoom < 0.1f) ? 0.1f : ((camera.zoom > 5.0f) ? 5.0f : camera.zoom);  // Clamp zoom
            }
        }
        
        // Mouse drag behavior depends on model selection state
        if (io.MouseClicked[0]) {  // Left mouse button
            if (model_selection_enabled && io.KeyShift) {
                // Enable model selection mode with Shift+Click
                model_is_selected = true;
                camera.last_mouse_pos = mouse_pos;
            } else if (model_is_selected && model_selection_enabled) {
                // Model positioning mode
                camera.last_mouse_pos = mouse_pos;
            } else {
                // Camera rotation mode
                camera.is_dragging = true;
                camera.last_mouse_pos = mouse_pos;
            }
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
    
    // Handle dragging (camera rotation or model positioning)
    if (io.MouseDown[0] && mouse_in_viewer) {
        ImVec2 delta = ImVec2(mouse_pos.x - camera.last_mouse_pos.x, mouse_pos.y - camera.last_mouse_pos.y);
        
        if (model_is_selected && model_selection_enabled && !camera.is_dragging) {
            // Model positioning mode - convert screen delta to world coordinates
            float sensitivity = 0.5f / camera.zoom;  // Adjust with zoom level
            MoveModel(delta.x * sensitivity, -delta.y * sensitivity);  // Invert Y for intuitive movement
            camera.last_mouse_pos = mouse_pos;
        } else if (camera.is_dragging) {
            // Camera rotation mode
            camera.rotation_y += delta.x * 0.5f;  // Horizontal movement = Y rotation
            camera.rotation_x += delta.y * 0.5f;  // Vertical movement = X rotation
            
            // Clamp X rotation to prevent flipping
            camera.rotation_x = (camera.rotation_x < -90.0f) ? -90.0f : ((camera.rotation_x > 90.0f) ? 90.0f : camera.rotation_x);
            camera.last_mouse_pos = mouse_pos;
        }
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
    float max_dimension = (model_width > model_height) ? 
                         ((model_width > model_depth) ? model_width : model_depth) : 
                         ((model_height > model_depth) ? model_height : model_depth);
    
    if (max_dimension > 0.1f) {
        camera.zoom = 200.0f / max_dimension;  // Adjust this factor as needed
        camera.zoom = (camera.zoom < 0.1f) ? 0.1f : ((camera.zoom > 5.0f) ? 5.0f : camera.zoom);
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
    float max_dimension = (model_width > model_height) ? model_width : model_height;
    float min_viewer = (viewer_size.x < viewer_size.y) ? viewer_size.x : viewer_size.y;
    float base_scale = (min_viewer * 0.3f) / ((max_dimension > 0.1f) ? max_dimension : 0.1f);
    
    // Model centering with transformation support
    float model_center_x = (bounds.min_point.x + bounds.max_point.x) * 0.5f + model_position.x;
    float model_center_y = (bounds.min_point.y + bounds.max_point.y) * 0.5f + model_position.y;
    float model_center_z = (bounds.min_point.z + bounds.max_point.z) * 0.5f;
    
    // Apply model scaling to base scale
    float final_scale = base_scale * model_scale;
    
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
    
    // Render model shadows on build plate if enabled
    if (build_plate.show_shadows && triangle_count > 0) {
        ImU32 shadow_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, build_plate.shadow_opacity));
        
        // Project model triangles onto build plate (Z = 0) as shadows
        for (int i = 0; i < ((triangle_count < 1000) ? triangle_count : 1000); i += 10) { // Sample shadows for performance
            const auto& triangle = mesh.triangles[i];
            
            // Project vertices onto build plate with directional lighting offset
            float shadow_offset_x = lighting.light_direction_x * 10.0f;
            float shadow_offset_y = lighting.light_direction_y * 10.0f;
            
            ImVec2 s1 = ProjectPoint3DToScreen(
                triangle.vertices[0].x + shadow_offset_x, 
                triangle.vertices[0].y + shadow_offset_y, 
                0.05f, // Slightly above build plate
                camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);
            ImVec2 s2 = ProjectPoint3DToScreen(
                triangle.vertices[1].x + shadow_offset_x, 
                triangle.vertices[1].y + shadow_offset_y, 
                0.05f,
                camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);
            ImVec2 s3 = ProjectPoint3DToScreen(
                triangle.vertices[2].x + shadow_offset_x, 
                triangle.vertices[2].y + shadow_offset_y, 
                0.05f,
                camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);
            
            // Draw shadow triangle with very low opacity
            draw_list->AddTriangleFilled(s1, s2, s3, shadow_color);
        }
    }
    
    // Triangle depth sorting for proper 3D rendering (UNLIMITED triangles!)
    struct TriangleDepth {
        int index;
        float depth;
        const geometry::Triangle* triangle;
        float lighting;
    };
    
    // DISABLED LOD optimization - render ALL triangles for complete solid surfaces
    // The LOD optimization was skipping most triangles on large models, causing gaps
    int render_triangle_count = triangle_count;
    int triangle_step = 1;  // Render EVERY triangle, no skipping

    /* Original problematic LOD optimization - DISABLED
    if (performance.enable_lod && triangle_count > performance.max_triangles_full) {
        if (triangle_count > performance.max_triangles_med) {
            // Very high poly model - render every Nth triangle (more aggressive)
            triangle_step = std::max(10, triangle_count / performance.max_triangles_full);
            render_triangle_count = triangle_count / triangle_step;
        } else {
            // High poly model - render every 3rd triangle (more aggressive)
            triangle_step = 3;
            render_triangle_count = triangle_count / 3;
        }
    }
    */
    
    std::vector<TriangleDepth> sorted_triangles;
    sorted_triangles.reserve(render_triangle_count);  // Optimized triangle count
    
    // Calculate depth and lighting for triangles with LOD optimization
    for (int i = 0; i < triangle_count; i += triangle_step) {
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

        // Calculate final Z coordinate for depth sorting
        double cos_ry = cos(ry), sin_ry = sin(ry);
        double cos_rx = cos(rx), sin_rx = sin(rx);

        // Y-axis rotation
        double x_rot = cx * cos_ry - cz * sin_ry;
        double y_temp = cy;
        double z_rot = cx * sin_ry + cz * cos_ry;

        // X-axis rotation
        double z_final = y_temp * sin(rx) + z_rot * cos(rx);
        float depth = (float)z_final;
        
        // TEMPORARY FIX: Disable backface culling to show all triangles as solid surfaces
        // The current backface culling logic is incorrectly discarding triangles
        bool should_render = true;  // Render all triangles regardless of orientation

        /* Original problematic backface culling code - DISABLED
        // Implement proper backface culling for solid surface appearance
        bool should_render = false;

        // Calculate triangle normal in view space for proper culling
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

        // Calculate normal using cross product
        geometry::Point3D normal = {
            v1.y * v2.z - v1.z * v2.y,
            v1.z * v2.x - v1.x * v2.z,
            v1.x * v2.y - v1.y * v2.x
        };

        // Normalize the normal vector
        float normal_length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (normal_length > 0.001f) {
            normal.x /= normal_length;
            normal.y /= normal_length;
            normal.z /= normal_length;
        }

        // Calculate actual view direction from camera to triangle centroid
        float cam_x = camera.rotation_y * (3.14159f / 180.0f);
        float cam_y = camera.rotation_x * (3.14159f / 180.0f);

        // Camera position in world space (simplified)
        float cam_pos_x = camera.zoom * sin(cam_x) * cos(cam_y);
        float cam_pos_y = camera.zoom * sin(cam_y);
        float cam_pos_z = camera.zoom * cos(cam_x) * cos(cam_y);

        // View direction from camera to triangle centroid
        float view_dir_x = centroid_x - cam_pos_x;
        float view_dir_y = centroid_y - cam_pos_y;
        float view_dir_z = centroid_z - cam_pos_z;

        // Normalize view direction
        float view_length = sqrt(view_dir_x * view_dir_x + view_dir_y * view_dir_y + view_dir_z * view_dir_z);
        if (view_length > 0.001f) {
            view_dir_x /= view_length;
            view_dir_y /= view_length;
            view_dir_z /= view_length;
        }

        // Dot product to determine if triangle faces the camera
        float dot_product = normal.x * view_dir_x + normal.y * view_dir_y + normal.z * view_dir_z;

        // Only render front-facing triangles (dot product > 0)
        // Also render triangles that are edge-on to avoid gaps
        should_render = (dot_product > -0.1f);  // Small tolerance to avoid gaps
        */
        
        if (should_render) {
            // Calculate dynamic lighting based on triangle normal for 3D detail visibility
            // Simple directional lighting from top-right
            float light_dir_x = 0.7f;
            float light_dir_y = 0.7f;
            float light_dir_z = 0.1f;

            // Calculate lighting based on triangle normal
            float dot_product = triangle.normal.x * light_dir_x +
                               triangle.normal.y * light_dir_y +
                               triangle.normal.z * light_dir_z;

            // Clamp and enhance contrast for better detail visibility
            float lighting_factor = std::max(0.25f, std::min(0.85f, dot_product * 0.8f + 0.35f));

            sorted_triangles.push_back({i, depth, &triangle, lighting_factor});
        }
    }
    
    // Sort triangles by depth (back to front)
    std::sort(sorted_triangles.begin(), sorted_triangles.end(), 
        [](const TriangleDepth& a, const TriangleDepth& b) {
            return a.depth > b.depth;
        });
    
    // Solid surface colors - better contrast for 3D detail visibility
    ImVec4 base_fill = ImVec4(
        filament_color.x * 0.8f,  // Slightly darker base
        filament_color.y * 0.8f,
        filament_color.z * 0.8f,
        0.95f  // Solid opacity
    );

    ImVec4 base_line = ImVec4(
        filament_color.x * 0.5f,  // Darker lines for contrast
        filament_color.y * 0.5f,
        filament_color.z * 0.5f,
        0.8f
    );
    
    // Save original draw list flags to prevent flickering
    ImDrawListFlags original_flags = draw_list->Flags;

    // Render sorted triangles with enhanced visuals
    for (const auto& tri_depth : sorted_triangles) {
        const auto& triangle = *tri_depth.triangle;
        float light = tri_depth.lighting;

        // Project 3D vertices to 2D with camera and model transformations
        ImVec2 p1 = ProjectPoint3DToScreen(
            triangle.vertices[0].x, triangle.vertices[0].y, triangle.vertices[0].z,
            camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);
        ImVec2 p2 = ProjectPoint3DToScreen(
            triangle.vertices[1].x, triangle.vertices[1].y, triangle.vertices[1].z,
            camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);
        ImVec2 p3 = ProjectPoint3DToScreen(
            triangle.vertices[2].x, triangle.vertices[2].y, triangle.vertices[2].z,
            camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center);

        // Render ONLY solid filled triangles - NO EDGES
        if (view_mode == SOLID) {
            // Pure solid color with dynamic lighting
            ImU32 solid_fill = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_fill.x * light,
                base_fill.y * light,
                base_fill.z * light,
                base_fill.w));

            // Render solid filled triangle without any edge rendering
            draw_list->AddTriangleFilled(p1, p2, p3, solid_fill);
        }
        else if (view_mode == WIREFRAME || view_mode == XRAY) {
            // Only render edges in wireframe mode
            ImU32 edge_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_line.x * light * 0.8f,
                base_line.y * light * 0.8f,
                base_line.z * light * 0.8f,
                0.9f));

            draw_list->AddLine(p1, p2, edge_color, 1.0f);
            draw_list->AddLine(p2, p3, edge_color, 1.0f);
            draw_list->AddLine(p3, p1, edge_color, 1.0f);
        }
        else if (view_mode == SOLID_WIREFRAME) {
            // Solid with subtle edges
            ImU32 solid_fill = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_fill.x * light,
                base_fill.y * light,
                base_fill.z * light,
                base_fill.w));

            draw_list->AddTriangleFilled(p1, p2, p3, solid_fill);

            ImU32 edge_color = ImGui::ColorConvertFloat4ToU32(ImVec4(
                base_line.x * light * 0.6f,
                base_line.y * light * 0.6f,
                base_line.z * light * 0.6f,
                0.4f));

            draw_list->AddLine(p1, p2, edge_color, 0.5f);
            draw_list->AddLine(p2, p3, edge_color, 0.5f);
            draw_list->AddLine(p3, p1, edge_color, 0.5f);
        }
    }
    
    // Restore original draw list flags to prevent flickering
    draw_list->Flags = original_flags;

    // Render model selection outline if model is selected
    if (model_is_selected && model_selection_enabled && triangle_count > 0) {
        // Draw bounding box outline for selected model
        ImU32 selection_color = IM_COL32(255, 165, 0, 200);  // Orange selection color
        
        // Calculate transformed bounding box corners
        float min_x = bounds.min_point.x + model_position.x;
        float max_x = bounds.max_point.x + model_position.x;
        float min_y = bounds.min_point.y + model_position.y;
        float max_y = bounds.max_point.y + model_position.y;
        float min_z = bounds.min_point.z;
        float max_z = bounds.max_point.z;
        
        // Draw wireframe bounding box
        ImVec2 bbox_corners[8] = {
            ProjectPoint3DToScreen(min_x, min_y, min_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(max_x, min_y, min_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(max_x, max_y, min_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(min_x, max_y, min_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(min_x, min_y, max_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(max_x, min_y, max_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(max_x, max_y, max_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center),
            ProjectPoint3DToScreen(min_x, max_y, max_z, camera, model_center_x, model_center_y, model_center_z, final_scale, screen_center)
        };
        
        // Bottom face
        for (int i = 0; i < 4; i++) {
            draw_list->AddLine(bbox_corners[i], bbox_corners[(i + 1) % 4], selection_color, 2.0f);
        }
        
        // Top face
        for (int i = 4; i < 8; i++) {
            draw_list->AddLine(bbox_corners[i], bbox_corners[4 + ((i - 4 + 1) % 4)], selection_color, 2.0f);
        }
        
        // Vertical edges
        for (int i = 0; i < 4; i++) {
            draw_list->AddLine(bbox_corners[i], bbox_corners[i + 4], selection_color, 2.0f);
        }
        
        // Selection info overlay
        ImVec2 info_pos = ImVec2(canvas_pos.x + 10, canvas_pos.y + viewer_size.y - 60);
        char selection_info[128];
        snprintf(selection_info, sizeof(selection_info), 
            "🎯 Model Selected\nPosition: (%.1fmm, %.1fmm)\nScale: %.2fx", 
            model_position.x, model_position.y, model_scale);
        draw_list->AddText(info_pos, IM_COL32(255, 165, 0, 220), selection_info);
    }
    
    // UI overlay for camera and performance information (debug info with F1)
    if (ImGui::IsKeyDown(ImGuiKey_F1)) {
        ImVec2 text_pos = ImVec2(canvas_pos.x + 10, canvas_pos.y + 10);
        char info_text[512];
        int rendered_triangles = sorted_triangles.size();
        float performance_ratio = triangle_count > 0 ? (float)rendered_triangles / triangle_count * 100.0f : 100.0f;
        
        snprintf(info_text, sizeof(info_text), 
            "🎥 Camera: Rot(%.1f°, %.1f°) Zoom(%.2fx)\n"
            "🔺 Triangles: %d total, %d rendered (%.1f%%)\n"
            "💡 Lighting: %.2f ambient, %.2f diffuse\n"
            "🎯 Selection: %s\n"
            "⚡ Performance: LOD %s, Backface %s\n"
            "🏗️ Build Plate: %.0fx%.0fmm, Grid %s", 
            camera.rotation_x, camera.rotation_y, camera.zoom,
            triangle_count, rendered_triangles, performance_ratio,
            lighting.ambient_intensity, lighting.diffuse_intensity,
            model_selection_enabled ? (model_is_selected ? "SELECTED" : "ENABLED") : "DISABLED",
            performance.enable_lod ? "ON" : "OFF",
            performance.enable_backface_culling ? "ON" : "OFF",
            build_plate.size.x, build_plate.size.y,
            build_plate.show_grid ? "ON" : "OFF");
        draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 180), info_text);
    }
    
    // Performance indicator in bottom right
    if (triangle_count > performance.max_triangles_full) {
        ImVec2 perf_pos = ImVec2(canvas_pos.x + viewer_size.x - 100, canvas_pos.y + viewer_size.y - 25);
        char perf_text[64];
        snprintf(perf_text, sizeof(perf_text), "⚡ LOD: %d/%d", (int)sorted_triangles.size(), triangle_count);
        ImU32 perf_color = triangle_count > performance.max_triangles_med ? IM_COL32(255, 165, 0, 180) : IM_COL32(255, 255, 0, 180);
        draw_list->AddText(perf_pos, perf_color, perf_text);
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

void ModelViewer3D::CenterModelOnBuildPlate() {
    // Reset model to center of build plate
    model_position = {0.0f, 0.0f};
}

void ModelViewer3D::AutoPositionModel(const geometry::Mesh::BoundingBox& bounds) {
    // Auto-position model to fit optimally on build plate
    float model_width = bounds.max_point.x - bounds.min_point.x;
    float model_height = bounds.max_point.y - bounds.min_point.y;
    
    // Center the model if it fits
    if (model_width <= build_plate.size.x * 0.9f && model_height <= build_plate.size.y * 0.9f) {
        CenterModelOnBuildPlate();
        
        // Auto-scale if model is too large
        float max_scale_x = (build_plate.size.x * 0.8f) / model_width;
        float max_scale_y = (build_plate.size.y * 0.8f) / model_height;
        float optimal_scale = (max_scale_x < max_scale_y) ? 
                              ((max_scale_x < 1.0f) ? max_scale_x : 1.0f) : 
                              ((max_scale_y < 1.0f) ? max_scale_y : 1.0f);
        
        if (optimal_scale < 1.0f) {
            SetModelScale(optimal_scale);
        }
    } else {
        // Model too large - position in top-left corner and scale down
        model_position = {-build_plate.size.x * 0.25f, -build_plate.size.y * 0.25f};
        
        float scale_x = (build_plate.size.x * 0.6f) / model_width;
        float scale_y = (build_plate.size.y * 0.6f) / model_height;
        SetModelScale((scale_x < scale_y) ? scale_x : scale_y);
    }
}

} // namespace viewer3d
} // namespace gui
} // namespace turbo_snail