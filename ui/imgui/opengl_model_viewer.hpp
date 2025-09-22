#pragma once

#include <GL/gl3w.h>
#include <imgui.h>
#include <vector>
#include "../../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {
namespace opengl_viewer {

// OpenGL 3D Model Viewer - Hardware Accelerated Rendering
// Replaces ImGui 2D primitive approach with proper GPU triangle rendering

struct OpenGLCamera {
    float rotation_x = 30.0f;    // Camera rotation around X axis
    float rotation_y = 45.0f;    // Camera rotation around Y axis
    float zoom = 1.0f;           // Camera zoom level
    float pan_x = 0.0f;          // Pan offset X
    float pan_y = 0.0f;          // Pan offset Y
    
    // Interaction state
    bool is_dragging = false;
    bool is_panning = false;
    ImVec2 last_mouse_pos = {0.0f, 0.0f};
};

struct OpenGLRenderState {
    GLuint VAO = 0;              // Vertex Array Object
    GLuint VBO = 0;              // Vertex Buffer Object
    GLuint shader_program = 0;   // Compiled shader program
    GLuint framebuffer = 0;      // Render target framebuffer
    GLuint color_texture = 0;    // Color attachment texture
    GLuint depth_buffer = 0;     // Depth attachment renderbuffer
    
    int triangle_count = 0;      // Number of triangles in GPU buffer
    ImVec2 render_size = {0, 0}; // Framebuffer size
};

// Professional OpenGL 3D Model Viewer
class OpenGLModelViewer {
private:
    OpenGLCamera camera;
    OpenGLRenderState render_state;
    bool initialized = false;
    
    // OpenGL setup methods
    bool InitializeOpenGL();
    GLuint LoadShaders();
    bool CreateFramebuffer(int width, int height);
    void CleanupOpenGL();
    
    // Matrix calculations
    void CalculateModelMatrix(float* matrix);
    void CalculateViewMatrix(float* matrix);
    void CalculateProjectionMatrix(float* matrix, float aspect_ratio);
    
public:
    OpenGLModelViewer();
    ~OpenGLModelViewer();
    
    // Main rendering interface
    void Render(
        const geometry::Mesh& mesh,
        const geometry::Mesh::BoundingBox& bounds,
        int triangle_count,
        ImVec4 filament_color,
        ImVec2 viewer_size,
        ImVec2 canvas_pos
    );
    
    // Camera controls
    void HandleInput(ImVec2 viewer_size, ImVec2 canvas_pos);
    void ResetView();
    void ZoomToFit(const geometry::Mesh::BoundingBox& bounds);
    
    // Upload mesh to GPU
    bool UploadMesh(const geometry::Mesh& mesh);
    
    // Get current camera state
    const OpenGLCamera& GetCamera() const { return camera; }
};

// Utility functions
void MultiplyMatrix4x4(const float* a, const float* b, float* result);
void CreateIdentityMatrix(float* matrix);
void CreateTranslationMatrix(float x, float y, float z, float* matrix);
void CreateRotationMatrixX(float angle, float* matrix);
void CreateRotationMatrixY(float angle, float* matrix);
void CreatePerspectiveMatrix(float fov, float aspect, float near_plane, float far_plane, float* matrix);

} // namespace opengl_viewer
} // namespace gui
} // namespace turbo_snail