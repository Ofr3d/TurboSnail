#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <vector>
#include "../../engine/geometry/geometry_types.hpp"
#include "../../engine/config/printer_profile.hpp"

namespace turbo_snail {
namespace gui {
namespace d3d11_viewer {

using namespace DirectX;

// D3D11 Camera system
struct D3D11Camera {
    float rotation_x = 30.0f;    // Camera rotation around X axis
    float rotation_y = 45.0f;    // Camera rotation around Y axis
    float zoom = 0.3f;           // Camera zoom level (lower = zoomed out more)
    float pan_x = 0.0f;          // Pan offset X
    float pan_y = 0.0f;          // Pan offset Y

    // Model positioning
    float model_offset_x = 0.0f;  // Model X offset on printbed
    float model_offset_z = 0.0f;  // Model Z offset on printbed
    bool is_model_dragging = false;  // Model dragging mode

    // Interaction state
    bool is_dragging = false;
    bool is_panning = false;
    ImVec2 last_mouse_pos = {0.0f, 0.0f};
};

// Vertex structure for D3D11
struct D3D11Vertex {
    XMFLOAT3 position;
    XMFLOAT3 normal;
};

// D3D11 render resources
struct D3D11RenderState {
    ID3D11Buffer* vertex_buffer = nullptr;
    ID3D11Buffer* constant_buffer = nullptr;
    ID3D11VertexShader* vertex_shader = nullptr;
    ID3D11PixelShader* pixel_shader = nullptr;
    ID3D11InputLayout* input_layout = nullptr;
    ID3D11RasterizerState* rasterizer_state = nullptr;
    ID3D11DepthStencilState* depth_state = nullptr;
    ID3D11DepthStencilState* transparent_depth_state = nullptr; // For transparent objects (no depth write)
    ID3D11BlendState* blend_state = nullptr;
    
    // Render targets
    ID3D11Texture2D* render_texture = nullptr;
    ID3D11RenderTargetView* render_target_view = nullptr;
    ID3D11Texture2D* depth_texture = nullptr;
    ID3D11DepthStencilView* depth_stencil_view = nullptr;
    ID3D11ShaderResourceView* shader_resource_view = nullptr;
    
    // Build plate resources
    ID3D11Buffer* grid_vertex_buffer = nullptr;
    ID3D11Buffer* buildplate_vertex_buffer = nullptr;
    int grid_line_count = 0;
    int buildplate_triangle_count = 0;
    
    int triangle_count = 0;
    ImVec2 render_size = {0, 0};
};

// Constant buffer structure for shaders
struct D3D11ConstantBuffer {
    XMMATRIX world_matrix;
    XMMATRIX view_matrix;
    XMMATRIX projection_matrix;
    XMFLOAT4 filament_color;
    XMFLOAT4 light_direction;
};


// Professional D3D11 3D Model Viewer
class D3D11ModelViewer {
private:
    D3D11Camera camera;
    D3D11RenderState render_state;
    bool initialized = false;
    geometry::Mesh::BoundingBox current_bounds; // Store current model bounds
    config::PrinterProfile current_printer_profile; // Current printer configuration
    
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    
    // D3D11 setup methods
    bool InitializeD3D11(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context);
    bool CreateShaders();
    bool CreateRenderTarget(int width, int height);
    bool CreateBuildPlate(ID3D11Device* d3d_device);
    void DrawBuildPlate(ID3D11DeviceContext* d3d_context, const D3D11ConstantBuffer& cb);
    void CleanupD3D11();
    
    // Matrix calculations
    XMMATRIX CalculateWorldMatrix();
    XMMATRIX CalculateViewMatrix();
    XMMATRIX CalculateProjectionMatrix(float aspect_ratio);
    
public:
    D3D11ModelViewer();
    ~D3D11ModelViewer();
    
    // Main rendering interface
    void Render(
        ID3D11Device* d3d_device,
        ID3D11DeviceContext* d3d_context,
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
    bool UploadMesh(ID3D11Device* d3d_device, const geometry::Mesh& mesh);
    
    // Get current camera state
    const D3D11Camera& GetCamera() const { return camera; }
    
    // Printer configuration
    void SetPrinterProfile(const config::PrinterProfile& profile);
    const config::PrinterProfile& GetPrinterProfile() const { return current_printer_profile; }
};

} // namespace d3d11_viewer
} // namespace gui
} // namespace turbo_snail