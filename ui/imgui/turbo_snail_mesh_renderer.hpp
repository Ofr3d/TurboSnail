/**
 * @file turbo_snail_mesh_renderer.hpp
 * @brief Real 3D mesh rendering for TurboSnail bed interaction system
 *
 * Integrates DirectX11 rendering with the TurboSnail bed interaction system
 * to provide professional-quality 3D model visualization with lighting,
 * materials, and proper depth sorting.
 */

#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <memory>
#include <unordered_map>
#include <string>
#include "../../engine/geometry/geometry_types.hpp"
#include "d3d11_model_viewer.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

using namespace DirectX;

// Enhanced mesh vertex structure with more data
struct TurboSnailMeshVertex {
    XMFLOAT3 position;
    XMFLOAT3 normal;
    XMFLOAT2 texcoord;  // For future texturing
    XMFLOAT3 tangent;   // For normal mapping
};

// Material properties for realistic rendering
struct TurboSnailMaterial {
    XMFLOAT4 base_color = {1.0f, 1.0f, 1.0f, 1.0f};
    XMFLOAT4 emissive_color = {0.0f, 0.0f, 0.0f, 1.0f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    float opacity = 1.0f;

    // Filament-specific properties
    std::string filament_type = "PLA";
    float extrusion_temp = 200.0f;
    float flow_rate = 1.0f;
};

// Per-instance mesh data for GPU instancing
struct TurboSnailMeshInstance {
    XMMATRIX world_matrix;
    XMMATRIX normal_matrix;
    XMFLOAT4 color_tint;
    uint32_t model_id;
    uint32_t lod_level;
    float opacity;
    float highlight_factor;
};

// Enhanced D3D11 renderer for TurboSnail meshes
class TurboSnailMeshRenderer {
private:
    // Core D3D11 resources
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;

    // Shaders for different rendering modes
    ID3D11VertexShader* mesh_vertex_shader = nullptr;
    ID3D11PixelShader* mesh_pixel_shader = nullptr;
    ID3D11VertexShader* wireframe_vertex_shader = nullptr;
    ID3D11PixelShader* wireframe_pixel_shader = nullptr;
    ID3D11VertexShader* xray_vertex_shader = nullptr;
    ID3D11PixelShader* xray_pixel_shader = nullptr;

    // Rendering states
    ID3D11InputLayout* mesh_input_layout = nullptr;
    ID3D11RasterizerState* solid_rasterizer = nullptr;
    ID3D11RasterizerState* wireframe_rasterizer = nullptr;
    ID3D11DepthStencilState* depth_state = nullptr;
    ID3D11BlendState* alpha_blend_state = nullptr;
    ID3D11BlendState* additive_blend_state = nullptr;

    // Constant buffers
    ID3D11Buffer* frame_constant_buffer = nullptr;
    ID3D11Buffer* mesh_constant_buffer = nullptr;
    ID3D11Buffer* instance_constant_buffer = nullptr;

    // Mesh data storage
    struct MeshData {
        ID3D11Buffer* vertex_buffer = nullptr;
        ID3D11Buffer* index_buffer = nullptr;
        uint32_t vertex_count = 0;
        uint32_t index_count = 0;
        XMFLOAT3 center = {0, 0, 0};
        float radius = 1.0f;
        bool is_transparent = false;
    };

    std::unordered_map<std::string, MeshData> mesh_data;
    std::unordered_map<uint32_t, TurboSnailMaterial> materials;

    // Lighting and rendering parameters
    struct FrameConstants {
        XMMATRIX view_matrix;
        XMMATRIX projection_matrix;
        XMFLOAT4 camera_position;
        XMFLOAT4 light_direction = {0.5f, 0.5f, 0.5f, 0.0f};
        XMFLOAT4 light_color = {1.0f, 1.0f, 1.0f, 1.0f};
        XMFLOAT4 ambient_color = {0.2f, 0.2f, 0.2f, 1.0f};
        float time = 0.0f;
        float debug_mode = 0.0f;
        float padding[2];
    } frame_constants;

    struct MeshConstants {
        XMMATRIX world_matrix;
        XMMATRIX normal_matrix;
        XMFLOAT4 base_color;
        XMFLOAT4 emissive_color;
        float metallic = 0.0f;
        float roughness = 0.5f;
        float opacity = 1.0f;
        float highlight_factor = 0.0f;
        uint32_t render_mode = 0; // 0=solid, 1=wireframe, 2=xray
    } mesh_constants;

    // Performance tracking
    uint64_t frame_count = 0;
    double total_render_time = 0.0;

public:
    enum class RenderMode {
        SOLID,
        WIREFRAME,
        XRAY,
        TRANSPARENT,
        HIGHLIGHTED
    };

    enum class ViewMode {
        PERSPECTIVE,
        ORTHOGRAPHIC,
        TOP_DOWN,
        ISOMETRIC
    };

    TurboSnailMeshRenderer();
    ~TurboSnailMeshRenderer();

    // Initialization and setup
    bool Initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context);
    void Shutdown();

    // Mesh management
    bool UploadMesh(const std::string& mesh_id, const geometry::Mesh& mesh);
    bool RemoveMesh(const std::string& mesh_id);
    void ClearAllMeshes();

    // Material management
    void SetMaterial(uint32_t material_id, const TurboSnailMaterial& material);
    const TurboSnailMaterial& GetMaterial(uint32_t material_id) const;

    // Rendering interface
    void BeginFrame(const FrameConstants& constants);
    void RenderMesh(const std::string& mesh_id, const TurboSnailMeshInstance& instance);
    void RenderMeshWireframe(const std::string& mesh_id, const TurboSnailMeshInstance& instance);
    void RenderMeshXRay(const std::string& mesh_id, const TurboSnailMeshInstance& instance);
    void EndFrame();

    // Batch rendering for multiple instances
    void RenderMeshBatch(const std::string& mesh_id, const std::vector<TurboSnailMeshInstance>& instances);

    // Scene rendering
    void RenderScene(
        const ImVec2& viewport_size,
        const ImVec2& viewport_pos,
        float camera_distance,
        float camera_azimuth,
        float camera_elevation,
        const XMFLOAT3& camera_target,
        ViewMode view_mode = ViewMode::PERSPECTIVE
    );

    // Utility functions
    XMMatrix CalculateViewMatrix(
        float distance,
        float azimuth,
        float elevation,
        const XMFLOAT3& target
    );

    XMMatrix CalculateProjectionMatrix(
        float aspect_ratio,
        float fov = 45.0f,
        float near_plane = 0.1f,
        float far_plane = 1000.0f
    );

    XMMATRIX CalculateOrthographicProjection(
        float width,
        float height,
        float near_plane = 0.1f,
        float far_plane = 1000.0f
    );

    // Performance and debugging
    void ResetPerformanceStats();
    double GetAverageFrameTime() const;
    uint64_t GetFrameCount() const;

    // View controls
    void SetRenderMode(RenderMode mode);
    void SetViewMode(ViewMode mode);
    void SetLighting(const XMFLOAT4& direction, const XMFLOAT4& color);

    // Validation
    bool IsInitialized() const { return device != nullptr && context != nullptr; }
    bool HasMesh(const std::string& mesh_id) const;

private:
    // Shader compilation and creation
    bool CreateShaders();
    bool CreateInputLayouts();
    bool CreateRenderStates();
    bool CreateConstantBuffers();

    // HLSL shader sources
    const char* GetMeshVertexShaderHLSL();
    const char* GetMeshPixelShaderHLSL();
    const char* GetWireframeVertexShaderHLSL();
    const char* GetWireframePixelShaderHLSL();
    const char* GetXRayVertexShaderHLSL();
    const char* GetXRayPixelShaderHLSL();

    // Internal helpers
    void UpdateFrameConstants();
    void UpdateMeshConstants(const TurboSnailMeshInstance& instance);
    void SetupMeshPipeline(RenderMode mode);
    void RestorePipelineState();

    // Error handling
    void HandleError(const std::string& message, HRESULT hr = S_OK);
};

// Convenience functions for creating TurboSnailMeshInstance
inline TurboSnailMeshInstance CreateMeshInstance(
    const XMMATRIX& world_matrix,
    const XMFLOAT4& color_tint = {1.0f, 1.0f, 1.0f, 1.0f},
    uint32_t model_id = 0,
    float opacity = 1.0f,
    float highlight_factor = 0.0f
) {
    TurboSnailMeshInstance instance;
    instance.world_matrix = world_matrix;
    instance.normal_matrix = XMMatrixTranspose(XMMatrixInverse(nullptr, world_matrix));
    instance.color_tint = color_tint;
    instance.model_id = model_id;
    instance.lod_level = 0;
    instance.opacity = opacity;
    instance.highlight_factor = highlight_factor;
    return instance;
}

// Filament color presets
inline XMFLOAT4 GetFilamentColor(const std::string& filament_type) {
    if (filament_type == "PLA") return {0.65f, 0.55f, 0.85f, 1.0f};  // Purple
    if (filament_type == "ABS") return {0.85f, 0.65f, 0.45f, 1.0f};  // Orange
    if (filament_type == "PETG") return {0.45f, 0.85f, 0.65f, 1.0f};  // Green
    if (filament_type == "TPU") return {0.85f, 0.45f, 0.65f, 1.0f};  // Pink
    return {0.65f, 0.65f, 0.65f, 1.0f};  // Gray default
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail