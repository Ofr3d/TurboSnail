// Minimal D3D11 3D Renderer for TurboSnail
// Simple, clean, working implementation

#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <vector>

namespace turbo_snail {
namespace gui {

struct SimpleVertex {
    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT3 normal;
    DirectX::XMFLOAT4 color;
};

class MinimalRenderer3D {
private:
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;

    // D3D11 Resources
    ID3D11Buffer* vertex_buffer = nullptr;
    ID3D11Buffer* index_buffer = nullptr;
    ID3D11Buffer* constant_buffer = nullptr;
    ID3D11VertexShader* vertex_shader = nullptr;
    ID3D11PixelShader* pixel_shader = nullptr;
    ID3D11InputLayout* input_layout = nullptr;
    ID3D11RasterizerState* rasterizer_state = nullptr;
    ID3D11DepthStencilState* depth_state = nullptr;
    ID3D11DepthStencilView* depth_view = nullptr;
    ID3D11Texture2D* depth_texture = nullptr;

    // Camera
    float camera_distance = 5.0f;
    float camera_rotation_x = 0.3f;
    float camera_rotation_y = 0.5f;

    // Test geometry
    bool has_mesh = false;
    UINT vertex_count = 0;
    UINT index_count = 0;

    // Shaders
    const char* vertex_shader_source = R"(
        cbuffer ConstantBuffer : register(b0)
        {
            matrix world;
            matrix view;
            matrix projection;
            float3 light_dir;
            float padding;
        }

        struct VS_INPUT
        {
            float3 pos : POSITION;
            float3 normal : NORMAL;
            float4 color : COLOR;
        };

        struct PS_INPUT
        {
            float4 pos : SV_POSITION;
            float3 normal : NORMAL;
            float4 color : COLOR;
            float3 world_pos : TEXCOORD0;
        };

        PS_INPUT main(VS_INPUT input)
        {
            PS_INPUT output;
            output.pos = mul(float4(input.pos, 1.0f), world);
            output.pos = mul(output.pos, view);
            output.pos = mul(output.pos, projection);
            output.normal = mul(input.normal, (float3x3)world);
            output.color = input.color;
            output.world_pos = mul(float4(input.pos, 1.0f), world).xyz;
            return output;
        }
    )";

    const char* pixel_shader_source = R"(
        cbuffer ConstantBuffer : register(b0)
        {
            matrix world;
            matrix view;
            matrix projection;
            float3 light_dir;
            float padding;
        }

        struct PS_INPUT
        {
            float4 pos : SV_POSITION;
            float3 normal : NORMAL;
            float4 color : COLOR;
            float3 world_pos : TEXCOORD0;
        };

        float4 main(PS_INPUT input) : SV_TARGET
        {
            float3 normal = normalize(input.normal);
            float3 light = normalize(-light_dir);
            float diffuse = max(dot(normal, light), 0.1f);
            return float4(input.color.rgb * diffuse, input.color.a);
        }
    )";

public:
    MinimalRenderer3D();
    ~MinimalRenderer3D();

    bool Initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context);
    void Cleanup();

    // Create test cube
    void CreateTestCube();

    // Main render function
    void Render(ImVec2 viewport_size);

    // Camera controls
    void HandleMouseInput(ImVec2 viewport_size, ImVec2 mouse_pos);
    void ResetCamera();
};

} // namespace gui
} // namespace turbo_snail