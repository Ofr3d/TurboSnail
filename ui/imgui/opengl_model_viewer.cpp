#define NOMINMAX  // Prevent Windows.h from defining min/max macros
#include "opengl_model_viewer.hpp"
#include <cmath>
#include <cstring>
#include <iostream>
#include <algorithm>

namespace turbo_snail {
namespace gui {
namespace opengl_viewer {

// Vertex shader source - handles 3D transformation
const char* vertex_shader_source = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uLightDir;

out vec3 FragPos;
out vec3 Normal;
out float Lighting;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = normalize(mat3(uModel) * aNormal);
    
    // Simple directional lighting
    Lighting = max(dot(Normal, normalize(uLightDir)), 0.2); // Ambient minimum
    
    gl_Position = uProjection * uView * worldPos;
}
)";

// Fragment shader source - handles pixel coloring
const char* fragment_shader_source = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in float Lighting;

uniform vec3 uFilamentColor;
uniform float uAlpha;

void main() {
    // Apply lighting to filament color
    vec3 color = uFilamentColor * Lighting;
    FragColor = vec4(color, uAlpha);
}
)";

OpenGLModelViewer::OpenGLModelViewer() {
    // Constructor - OpenGL context will be initialized when first used
}

OpenGLModelViewer::~OpenGLModelViewer() {
    CleanupOpenGL();
}

bool OpenGLModelViewer::InitializeOpenGL() {
    if (initialized) return true;
    
    // Initialize GL3W (OpenGL loader)
    if (gl3wInit() != 0) {
        std::cerr << "Failed to initialize OpenGL loader" << std::endl;
        return false;
    }
    
    // Check OpenGL version
    if (!gl3wIsSupported(3, 3)) {
        std::cerr << "OpenGL 3.3 not supported" << std::endl;
        return false;
    }
    
    // Enable depth testing and MSAA
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glDepthFunc(GL_LESS);
    
    // Load and compile shaders
    render_state.shader_program = LoadShaders();
    if (render_state.shader_program == 0) {
        return false;
    }
    
    // Create vertex array and buffer objects
    glGenVertexArrays(1, &render_state.VAO);
    glGenBuffers(1, &render_state.VBO);
    
    glBindVertexArray(render_state.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, render_state.VBO);
    
    // Setup vertex attributes (position + normal)
    // Position attribute (location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Normal attribute (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    initialized = true;
    return true;
}

GLuint OpenGLModelViewer::LoadShaders() {
    // Compile vertex shader
    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_source, NULL);
    glCompileShader(vertex_shader);
    
    // Check vertex shader compilation
    GLint success;
    char info_log[512];
    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex_shader, 512, NULL, info_log);
        std::cerr << "Vertex shader compilation failed: " << info_log << std::endl;
        return 0;
    }
    
    // Compile fragment shader
    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_source, NULL);
    glCompileShader(fragment_shader);
    
    // Check fragment shader compilation
    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment_shader, 512, NULL, info_log);
        std::cerr << "Fragment shader compilation failed: " << info_log << std::endl;
        glDeleteShader(vertex_shader);
        return 0;
    }
    
    // Create and link shader program
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);
    
    // Check linking
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, NULL, info_log);
        std::cerr << "Shader program linking failed: " << info_log << std::endl;
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return 0;
    }
    
    // Clean up individual shaders
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    
    return program;
}

bool OpenGLModelViewer::CreateFramebuffer(int width, int height) {
    // Clean up existing framebuffer
    if (render_state.framebuffer != 0) {
        glDeleteFramebuffers(1, &render_state.framebuffer);
        glDeleteTextures(1, &render_state.color_texture);
        glDeleteRenderbuffers(1, &render_state.depth_buffer);
    }
    
    // Create framebuffer
    glGenFramebuffers(1, &render_state.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, render_state.framebuffer);
    
    // Create color texture
    glGenTextures(1, &render_state.color_texture);
    glBindTexture(GL_TEXTURE_2D, render_state.color_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, render_state.color_texture, 0);
    
    // Create depth renderbuffer
    glGenRenderbuffers(1, &render_state.depth_buffer);
    glBindRenderbuffer(GL_RENDERBUFFER, render_state.depth_buffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, render_state.depth_buffer);
    
    // Check framebuffer completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
        return false;
    }
    
    render_state.render_size = ImVec2(width, height);
    return true;
}

bool OpenGLModelViewer::UploadMesh(const geometry::Mesh& mesh) {
    if (!initialized && !InitializeOpenGL()) {
        return false;
    }
    
    // Prepare vertex data (position + normal per vertex)
    std::vector<float> vertex_data;
    vertex_data.reserve(mesh.triangles.size() * 3 * 6); // 3 vertices × 6 floats per vertex
    
    for (const auto& triangle : mesh.triangles) {
        // Calculate triangle normal
        float ax = triangle.vertices[1].x - triangle.vertices[0].x;
        float ay = triangle.vertices[1].y - triangle.vertices[0].y;
        float az = triangle.vertices[1].z - triangle.vertices[0].z;
        
        float bx = triangle.vertices[2].x - triangle.vertices[0].x;
        float by = triangle.vertices[2].y - triangle.vertices[0].y;
        float bz = triangle.vertices[2].z - triangle.vertices[0].z;
        
        // Cross product for normal
        float nx = ay * bz - az * by;
        float ny = az * bx - ax * bz;
        float nz = ax * by - ay * bx;
        
        // Normalize normal
        float length = std::sqrt(nx*nx + ny*ny + nz*nz);
        if (length > 0.001f) {
            nx /= length;
            ny /= length;
            nz /= length;
        }
        
        // Add all three vertices with their shared normal
        for (int i = 0; i < 3; i++) {
            vertex_data.push_back(triangle.vertices[i].x);  // Position X
            vertex_data.push_back(triangle.vertices[i].y);  // Position Y
            vertex_data.push_back(triangle.vertices[i].z);  // Position Z
            vertex_data.push_back(nx);                      // Normal X
            vertex_data.push_back(ny);                      // Normal Y
            vertex_data.push_back(nz);                      // Normal Z
        }
    }
    
    // Upload to GPU
    glBindVertexArray(render_state.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, render_state.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertex_data.size() * sizeof(float), vertex_data.data(), GL_STATIC_DRAW);
    
    render_state.triangle_count = mesh.triangles.size();
    
    std::cout << "[OpenGLModelViewer] Uploaded " << render_state.triangle_count 
              << " triangles to GPU (" << (vertex_data.size() * sizeof(float) / 1024 / 1024) 
              << " MB)" << std::endl;
    
    return true;
}

void OpenGLModelViewer::HandleInput(ImVec2 viewer_size, ImVec2 canvas_pos) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse_pos = io.MousePos;
    
    // Check if mouse is within viewer area
    bool mouse_in_viewer = (mouse_pos.x >= canvas_pos.x && mouse_pos.x <= canvas_pos.x + viewer_size.x &&
                           mouse_pos.y >= canvas_pos.y && mouse_pos.y <= canvas_pos.y + viewer_size.y);
    
    if (mouse_in_viewer) {
        // Mouse wheel zoom
        if (io.MouseWheel != 0.0f) {
            camera.zoom *= (1.0f + io.MouseWheel * 0.1f);
            camera.zoom = std::max(0.1f, std::min(camera.zoom, 10.0f));
        }
        
        // Mouse drag for rotation
        if (io.MouseClicked[0]) {
            camera.is_dragging = true;
            camera.last_mouse_pos = mouse_pos;
        }
        
        // Right mouse for panning
        if (io.MouseClicked[2]) {
            camera.is_panning = true;
            camera.last_mouse_pos = mouse_pos;
        }
        
        if (camera.is_dragging && io.MouseDown[0]) {
            ImVec2 delta = ImVec2(mouse_pos.x - camera.last_mouse_pos.x, 
                                 mouse_pos.y - camera.last_mouse_pos.y);
            camera.rotation_y += delta.x * 0.5f;
            camera.rotation_x += delta.y * 0.5f;
            camera.last_mouse_pos = mouse_pos;
        }
        
        if (camera.is_panning && io.MouseDown[2]) {
            ImVec2 delta = ImVec2(mouse_pos.x - camera.last_mouse_pos.x,
                                 mouse_pos.y - camera.last_mouse_pos.y);
            camera.pan_x += delta.x * 0.01f;
            camera.pan_y -= delta.y * 0.01f; // Invert Y for natural panning
            camera.last_mouse_pos = mouse_pos;
        }
    }
    
    // Release on mouse up
    if (io.MouseReleased[0]) camera.is_dragging = false;
    if (io.MouseReleased[2]) camera.is_panning = false;
}

void OpenGLModelViewer::ResetView() {
    camera.rotation_x = 30.0f;
    camera.rotation_y = 45.0f;
    camera.zoom = 1.0f;
    camera.pan_x = 0.0f;
    camera.pan_y = 0.0f;
}

void OpenGLModelViewer::ZoomToFit(const geometry::Mesh::BoundingBox& bounds) {
    // Calculate model dimensions
    float width = bounds.max_point.x - bounds.min_point.x;
    float height = bounds.max_point.y - bounds.min_point.y;
    float depth = bounds.max_point.z - bounds.min_point.z;
    
    float max_dimension = std::max(width, std::max(height, depth));
    camera.zoom = 2.0f / max_dimension; // Fit with some margin
}

void OpenGLModelViewer::Render(
    const geometry::Mesh& mesh,
    const geometry::Mesh::BoundingBox& bounds,
    int triangle_count,
    ImVec4 filament_color,
    ImVec2 viewer_size,
    ImVec2 canvas_pos
) {
    if (!initialized && !InitializeOpenGL()) {
        // Fallback to error display
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10),
                          IM_COL32(255, 100, 100, 255),
                          "OpenGL initialization failed");
        return;
    }
    
    // Upload mesh if needed (detect changes by triangle count)
    if (render_state.triangle_count != triangle_count) {
        if (!UploadMesh(mesh)) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10),
                              IM_COL32(255, 100, 100, 255),
                              "Mesh upload failed");
            return;
        }
    }
    
    // Create or resize framebuffer
    int width = (int)viewer_size.x;
    int height = (int)viewer_size.y;
    if (render_state.render_size.x != width || render_state.render_size.y != height) {
        CreateFramebuffer(width, height);
    }
    
    // Bind framebuffer and set viewport
    glBindFramebuffer(GL_FRAMEBUFFER, render_state.framebuffer);
    glViewport(0, 0, width, height);
    
    // Clear with dark background
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Use shader program
    glUseProgram(render_state.shader_program);
    
    // Calculate matrices
    float model_matrix[16], view_matrix[16], projection_matrix[16];
    CalculateModelMatrix(model_matrix);
    CalculateViewMatrix(view_matrix);
    CalculateProjectionMatrix(projection_matrix, (float)width / (float)height);
    
    // Set uniforms
    GLint model_loc = glGetUniformLocation(render_state.shader_program, "uModel");
    GLint view_loc = glGetUniformLocation(render_state.shader_program, "uView");
    GLint proj_loc = glGetUniformLocation(render_state.shader_program, "uProjection");
    GLint light_loc = glGetUniformLocation(render_state.shader_program, "uLightDir");
    GLint color_loc = glGetUniformLocation(render_state.shader_program, "uFilamentColor");
    GLint alpha_loc = glGetUniformLocation(render_state.shader_program, "uAlpha");
    
    glUniformMatrix4fv(model_loc, 1, GL_FALSE, model_matrix);
    glUniformMatrix4fv(view_loc, 1, GL_FALSE, view_matrix);
    glUniformMatrix4fv(proj_loc, 1, GL_FALSE, projection_matrix);
    glUniform3f(light_loc, 0.577f, 0.577f, 0.577f); // Diagonal light direction
    glUniform3f(color_loc, filament_color.x, filament_color.y, filament_color.z);
    glUniform1f(alpha_loc, filament_color.w);
    
    // Render all triangles in single draw call
    glBindVertexArray(render_state.VAO);
    glDrawArrays(GL_TRIANGLES, 0, render_state.triangle_count * 3);
    
    // Return to default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Display rendered texture in ImGui
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddImage((ImTextureID)(intptr_t)render_state.color_texture, 
                       canvas_pos, 
                       ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y),
                       ImVec2(0, 1), ImVec2(1, 0)); // Flip Y coordinate
}

void OpenGLModelViewer::CleanupOpenGL() {
    if (render_state.framebuffer) glDeleteFramebuffers(1, &render_state.framebuffer);
    if (render_state.color_texture) glDeleteTextures(1, &render_state.color_texture);
    if (render_state.depth_buffer) glDeleteRenderbuffers(1, &render_state.depth_buffer);
    if (render_state.VAO) glDeleteVertexArrays(1, &render_state.VAO);
    if (render_state.VBO) glDeleteBuffers(1, &render_state.VBO);
    if (render_state.shader_program) glDeleteProgram(render_state.shader_program);
}

// Matrix utility implementations
void OpenGLModelViewer::CalculateModelMatrix(float* matrix) {
    CreateIdentityMatrix(matrix);
    
    // Center the model based on bounding box would go here
    // For now, just identity matrix
}

void OpenGLModelViewer::CalculateViewMatrix(float* matrix) {
    CreateIdentityMatrix(matrix);
    
    // Apply zoom (scale)
    matrix[0] = camera.zoom;
    matrix[5] = camera.zoom;
    matrix[10] = camera.zoom;
    
    // Apply pan translation
    matrix[12] = camera.pan_x;
    matrix[13] = camera.pan_y;
    matrix[14] = -3.0f; // Move camera back
    
    // TODO: Apply rotation matrices for camera.rotation_x and camera.rotation_y
}

void OpenGLModelViewer::CalculateProjectionMatrix(float* matrix, float aspect_ratio) {
    CreatePerspectiveMatrix(45.0f, aspect_ratio, 0.1f, 100.0f, matrix);
}

// Matrix utility functions
void CreateIdentityMatrix(float* matrix) {
    memset(matrix, 0, 16 * sizeof(float));
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
}

void CreatePerspectiveMatrix(float fov, float aspect, float near_plane, float far_plane, float* matrix) {
    float f = 1.0f / tan(fov * 3.14159f / 360.0f); // Convert to radians and half angle
    
    memset(matrix, 0, 16 * sizeof(float));
    matrix[0] = f / aspect;
    matrix[5] = f;
    matrix[10] = (far_plane + near_plane) / (near_plane - far_plane);
    matrix[11] = -1.0f;
    matrix[14] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
}

void MultiplyMatrix4x4(const float* a, const float* b, float* result) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result[i * 4 + j] = 0;
            for (int k = 0; k < 4; k++) {
                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

} // namespace opengl_viewer
} // namespace gui
} // namespace turbo_snail