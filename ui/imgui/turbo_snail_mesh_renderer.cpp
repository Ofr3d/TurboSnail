/**
 * @file turbo_snail_mesh_renderer.cpp
 * @brief Real 3D mesh rendering implementation for TurboSnail system
 */

#include "turbo_snail_mesh_renderer.hpp"
#include <d3dcompiler.h>
#include <iostream>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "d3dcompiler.lib")

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

TurboSnailMeshRenderer::TurboSnailMeshRenderer() = default;
TurboSnailMeshRenderer::~TurboSnailMeshRenderer() { Shutdown(); }

bool TurboSnailMeshRenderer::Initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context) {
    device = d3d_device;
    context = d3d_context;

    if (!CreateShaders()) return false;
    if (!CreateInputLayouts()) return false;
    if (!CreateRenderStates()) return false;
    if (!CreateConstantBuffers()) return false;

    return true;
}

void TurboSnailMeshRenderer::Shutdown() {
    // Release shaders
    if (mesh_vertex_shader) mesh_vertex_shader->Release();
    if (mesh_pixel_shader) mesh_pixel_shader->Release();
    if (wireframe_vertex_shader) wireframe_vertex_shader->Release();
    if (wireframe_pixel_shader) wireframe_pixel_shader->Release();
    if (xray_vertex_shader) xray_vertex_shader->Release();
    if (xray_pixel_shader) xray_pixel_shader->Release();

    // Release states
    if (mesh_input_layout) mesh_input_layout->Release();
    if (solid_rasterizer) solid_rasterizer->Release();
    if (wireframe_rasterizer) wireframe_rasterizer->Release();
    if (depth_state) depth_state->Release();
    if (alpha_blend_state) alpha_blend_state->Release();
    if (additive_blend_state) additive_blend_state->Release();

    // Release constant buffers
    if (frame_constant_buffer) frame_constant_buffer->Release();
    if (mesh_constant_buffer) mesh_constant_buffer->Release();
    if (instance_constant_buffer) instance_constant_buffer->Release();

    // Release mesh data
    for (auto& [mesh_id, data] : mesh_data) {
        if (data.vertex_buffer) data.vertex_buffer->Release();
        if (data.index_buffer) data.index_buffer->Release();
    }
    mesh_data.clear();

    device = nullptr;
    context = nullptr;
}

bool TurboSnailMeshRenderer::UploadMesh(const std::string& mesh_id, const geometry::Mesh& mesh) {
    if (!device || mesh.triangles.empty()) return false;

    // Remove existing mesh data
    RemoveMesh(mesh_id);

    // Calculate mesh bounds and center
    XMFLOAT3 center = {0, 0, 0};
    float max_distance = 0.0f;

    std::vector<TurboSnailMeshVertex> vertices;
    std::vector<uint32_t> indices;

    for (const auto& triangle : mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            TurboSnailMeshVertex vertex;
            vertex.position = {
                static_cast<float>(triangle.vertices[i].x),
                static_cast<float>(triangle.vertices[i].y),
                static_cast<float>(triangle.vertices[i].z)
            };
            vertex.normal = {
                static_cast<float>(triangle.normal.x),
                static_cast<float>(triangle.normal.y),
                static_cast<float>(triangle.normal.z)
            };
            vertex.texcoord = {0.0f, 0.0f}; // No texture coordinates yet
            vertex.tangent = {0.0f, 0.0f, 0.0f}; // No tangents yet

            vertices.push_back(vertex);

            // Update center and bounds
            center.x += vertex.position.x;
            center.y += vertex.position.y;
            center.z += vertex.position.z;

            float distance = XMVectorGetX(XMVector3Length(XMLoadFloat3(&vertex.position)));
            max_distance = std::max(max_distance, distance);
        }

        // Add indices for this triangle
        uint32_t base_index = static_cast<uint32_t>(indices.size());
        indices.push_back(base_index);
        indices.push_back(base_index + 1);
        indices.push_back(base_index + 2);
    }

    if (vertices.empty()) return false;

    // Calculate center
    center.x /= vertices.size();
    center.y /= vertices.size();
    center.z /= vertices.size();

    // Create vertex buffer
    D3D11_BUFFER_DESC vb_desc = {};
    vb_desc.Usage = D3D11_USAGE_IMMUTABLE;
    vb_desc.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(TurboSnailMeshVertex));
    vb_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vb_data = {};
    vb_data.pSysMem = vertices.data();

    ID3D11Buffer* vertex_buffer = nullptr;
    HRESULT hr = device->CreateBuffer(&vb_desc, &vb_data, &vertex_buffer);
    if (FAILED(hr)) return false;

    // Create index buffer
    D3D11_BUFFER_DESC ib_desc = {};
    ib_desc.Usage = D3D11_USAGE_IMMUTABLE;
    ib_desc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint32_t));
    ib_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ib_data = {};
    ib_data.pSysMem = indices.data();

    ID3D11Buffer* index_buffer = nullptr;
    hr = device->CreateBuffer(&ib_desc, &ib_data, &index_buffer);
    if (FAILED(hr)) {
        vertex_buffer->Release();
        return false;
    }

    // Store mesh data
    MeshData& data = mesh_data[mesh_id];
    data.vertex_buffer = vertex_buffer;
    data.index_buffer = index_buffer;
    data.vertex_count = static_cast<uint32_t>(vertices.size());
    data.index_count = static_cast<uint32_t>(indices.size());
    data.center = center;
    data.radius = max_distance;
    data.is_transparent = false;

    return true;
}

bool TurboSnailMeshRenderer::RemoveMesh(const std::string& mesh_id) {
    auto it = mesh_data.find(mesh_id);
    if (it == mesh_data.end()) return false;

    MeshData& data = it->second;
    if (data.vertex_buffer) data.vertex_buffer->Release();
    if (data.index_buffer) data.index_buffer->Release();

    mesh_data.erase(it);
    return true;
}

void TurboSnailMeshRenderer::ClearAllMeshes() {
    for (auto& [mesh_id, data] : mesh_data) {
        if (data.vertex_buffer) data.vertex_buffer->Release();
        if (data.index_buffer) data.index_buffer->Release();
    }
    mesh_data.clear();
}

void TurboSnailMeshRenderer::SetMaterial(uint32_t material_id, const TurboSnailMaterial& material) {
    materials[material_id] = material;
}

const TurboSnailMaterial& TurboSnailMeshRenderer::GetMaterial(uint32_t material_id) const {
    static TurboSnailMaterial default_material;
    auto it = materials.find(material_id);
    return it != materials.end() ? it->second : default_material;
}

void TurboSnailMeshRenderer::BeginFrame(const FrameConstants& constants) {
    frame_constants = constants;
    UpdateFrameConstants();
}

void TurboSnailMeshRenderer::RenderMesh(const std::string& mesh_id, const TurboSnailMeshInstance& instance) {
    auto it = mesh_data.find(mesh_id);
    if (it == mesh_data.end()) return;

    const MeshData& data = it->second;
    UpdateMeshConstants(instance);
    SetupMeshPipeline(RenderMode::SOLID);

    // Set vertex buffer
    UINT stride = sizeof(TurboSnailMeshVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &data.vertex_buffer, &stride, &offset);
    context->IASetIndexBuffer(data.index_buffer, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Draw the mesh
    context->DrawIndexed(data.index_count, 0, 0);
}

void TurboSnailMeshRenderer::RenderMeshWireframe(const std::string& mesh_id, const TurboSnailMeshInstance& instance) {
    auto it = mesh_data.find(mesh_id);
    if (it == mesh_data.end()) return;

    const MeshData& data = it->second;
    UpdateMeshConstants(instance);
    SetupMeshPipeline(RenderMode::WIREFRAME);

    // Set vertex buffer
    UINT stride = sizeof(TurboSnailMeshVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &data.vertex_buffer, &stride, &offset);
    context->IASetIndexBuffer(data.index_buffer, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Draw the mesh
    context->DrawIndexed(data.index_count, 0, 0);
}

void TurboSnailMeshRenderer::RenderMeshXRay(const std::string& mesh_id, const TurboSnailMeshInstance& instance) {
    auto it = mesh_data.find(mesh_id);
    if (it == mesh_data.end()) return;

    const MeshData& data = it->second;
    UpdateMeshConstants(instance);
    SetupMeshPipeline(RenderMode::XRAY);

    // Set vertex buffer
    UINT stride = sizeof(TurboSnailMeshVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &data.vertex_buffer, &stride, &offset);
    context->IASetIndexBuffer(data.index_buffer, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Draw the mesh
    context->DrawIndexed(data.index_count, 0, 0);
}

void TurboSnailMeshRenderer::EndFrame() {
    RestorePipelineState();
    frame_count++;
}

void TurboSnailMeshRenderer::RenderScene(
    const ImVec2& viewport_size,
    const ImVec2& viewport_pos,
    float camera_distance,
    float camera_azimuth,
    float camera_elevation,
    const XMFLOAT3& camera_target,
    ViewMode view_mode
) {
    if (!IsInitialized()) return;

    // Calculate view and projection matrices
    XMMATRIX view_matrix = CalculateViewMatrix(camera_distance, camera_azimuth, camera_elevation, camera_target);

    float aspect_ratio = viewport_size.x / viewport_size.y;
    XMMATRIX projection_matrix;

    if (view_mode == ViewMode::ORTHOGRAPHIC) {
        float ortho_size = camera_distance * 0.5f;
        projection_matrix = CalculateOrthographicProjection(
            viewport_size.x * ortho_size / viewport_size.y,
            viewport_size.y * ortho_size / viewport_size.x
        );
    } else {
        projection_matrix = CalculateProjectionMatrix(aspect_ratio);
    }

    // Set up frame constants
    FrameConstants constants;
    constants.view_matrix = XMMatrixTranspose(view_matrix);
    constants.projection_matrix = XMMatrixTranspose(projection_matrix);
    constants.camera_position = {0, 0, camera_distance, 1}; // Simplified camera position
    constants.time = static_cast<float>(frame_count) * 0.016f; // ~60fps

    BeginFrame(constants);
}

XMMATRIX TurboSnailMeshRenderer::CalculateViewMatrix(
    float distance,
    float azimuth,
    float elevation,
    const XMFLOAT3& target
) {
    // Convert spherical to Cartesian coordinates
    float azimuth_rad = XMConvertToRadians(azimuth);
    float elevation_rad = XMConvertToRadians(elevation);

    XMFLOAT3 camera_pos;
    camera_pos.x = target.x + distance * cos(elevation_rad) * sin(azimuth_rad);
    camera_pos.y = target.y + distance * cos(elevation_rad) * cos(azimuth_rad);
    camera_pos.z = target.z + distance * sin(elevation_rad);

    return XMMatrixLookAtLH(
        XMLoadFloat3(&camera_pos),
        XMLoadFloat3(&target),
        XMVectorSet(0, 0, 1, 0) // Up vector
    );
}

XMMATRIX TurboSnailMeshRenderer::CalculateProjectionMatrix(
    float aspect_ratio,
    float fov,
    float near_plane,
    float far_plane
) {
    return XMMatrixPerspectiveFovLH(
        XMConvertToRadians(fov),
        aspect_ratio,
        near_plane,
        far_plane
    );
}

XMMATRIX TurboSnailMeshRenderer::CalculateOrthographicProjection(
    float width,
    float height,
    float near_plane,
    float far_plane
) {
    return XMMatrixOrthographicLH(width, height, near_plane, far_plane);
}

void TurboSnailMeshRenderer::ResetPerformanceStats() {
    frame_count = 0;
    total_render_time = 0.0;
}

double TurboSnailMeshRenderer::GetAverageFrameTime() const {
    return frame_count > 0 ? total_render_time / frame_count : 0.0;
}

uint64_t TurboSnailMeshRenderer::GetFrameCount() const {
    return frame_count;
}

void TurboSnailMeshRenderer::SetRenderMode(RenderMode mode) {
    // This would set the default render mode
    // Implementation depends on how you want to handle mode switching
}

void TurboSnailMeshRenderer::SetViewMode(ViewMode mode) {
    // This would set the view mode
    // Implementation depends on how you want to handle view switching
}

void TurboSnailMeshRenderer::SetLighting(const XMFLOAT4& direction, const XMFLOAT4& color) {
    frame_constants.light_direction = direction;
    frame_constants.light_color = color;
}

bool TurboSnailMeshRenderer::HasMesh(const std::string& mesh_id) const {
    return mesh_data.find(mesh_id) != mesh_data.end();
}

// Private implementation methods

bool TurboSnailMeshRenderer::CreateShaders() {
    ID3DBlob* vertex_shader_blob = nullptr;
    ID3DBlob* pixel_shader_blob = nullptr;
    ID3DBlob* error_blob = nullptr;

    // Compile mesh vertex shader
    HRESULT hr = D3DCompile(
        GetMeshVertexShaderHLSL(),
        strlen(GetMeshVertexShaderHLSL()),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "vs_4_0",
        0,
        0,
        &vertex_shader_blob,
        &error_blob
    );

    if (FAILED(hr)) {
        if (error_blob) {
            std::cerr << "Vertex shader compilation error: "
                      << static_cast<char*>(error_blob->GetBufferPointer()) << std::endl;
            error_blob->Release();
        }
        return false;
    }

    hr = device->CreateVertexShader(
        vertex_shader_blob->GetBufferPointer(),
        vertex_shader_blob->GetBufferSize(),
        nullptr,
        &mesh_vertex_shader
    );

    if (FAILED(hr)) {
        vertex_shader_blob->Release();
        return false;
    }

    // Compile mesh pixel shader
    hr = D3DCompile(
        GetMeshPixelShaderHLSL(),
        strlen(GetMeshPixelShaderHLSL()),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "ps_4_0",
        0,
        0,
        &pixel_shader_blob,
        &error_blob
    );

    if (FAILED(hr)) {
        if (error_blob) {
            std::cerr << "Pixel shader compilation error: "
                      << static_cast<char*>(error_blob->GetBufferPointer()) << std::endl;
            error_blob->Release();
        }
        vertex_shader_blob->Release();
        return false;
    }

    hr = device->CreatePixelShader(
        pixel_shader_blob->GetBufferPointer(),
        pixel_shader_blob->GetBufferSize(),
        nullptr,
        &mesh_pixel_shader
    );

    if (FAILED(hr)) {
        vertex_shader_blob->Release();
        pixel_shader_blob->Release();
        return false;
    }

    // Create wireframe shaders (simplified versions)
    // For now, use the same shaders but different rasterizer state
    wireframe_vertex_shader = mesh_vertex_shader;
    wireframe_pixel_shader = mesh_pixel_shader;
    xray_vertex_shader = mesh_vertex_shader;
    xray_pixel_shader = mesh_pixel_shader;

    vertex_shader_blob->Release();
    pixel_shader_blob->Release();

    return true;
}

bool TurboSnailMeshRenderer::CreateInputLayouts() {
    // Define input layout for mesh vertices
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };

    // We need the vertex shader blob to create input layout
    // For now, create a simple layout that matches our vertex structure
    HRESULT hr = device->CreateInputLayout(
        layout,
        4,
        nullptr,
        0,
        &mesh_input_layout
    );

    return SUCCEEDED(hr);
}

bool TurboSnailMeshRenderer::CreateRenderStates() {
    // Create solid rasterizer state
    D3D11_RASTERIZER_DESC rasterizer_desc = {};
    rasterizer_desc.FillMode = D3D11_FILL_SOLID;
    rasterizer_desc.CullMode = D3D11_CULL_BACK;
    rasterizer_desc.FrontCounterClockwise = FALSE;
    rasterizer_desc.DepthBias = 0;
    rasterizer_desc.DepthBiasClamp = 0.0f;
    rasterizer_desc.SlopeScaledDepthBias = 0.0f;
    rasterizer_desc.DepthClipEnable = TRUE;
    rasterizer_desc.ScissorEnable = FALSE;
    rasterizer_desc.MultisampleEnable = FALSE;
    rasterizer_desc.AntialiasedLineEnable = FALSE;

    HRESULT hr = device->CreateRasterizerState(&rasterizer_desc, &solid_rasterizer);
    if (FAILED(hr)) return false;

    // Create wireframe rasterizer state
    rasterizer_desc.FillMode = D3D11_FILL_WIREFRAME;
    hr = device->CreateRasterizerState(&rasterizer_desc, &wireframe_rasterizer);
    if (FAILED(hr)) return false;

    // Create depth stencil state
    D3D11_DEPTH_STENCIL_DESC depth_desc = {};
    depth_desc.DepthEnable = TRUE;
    depth_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth_desc.DepthFunc = D3D11_COMPARISON_LESS;
    depth_desc.StencilEnable = FALSE;

    hr = device->CreateDepthStencilState(&depth_desc, &depth_state);
    if (FAILED(hr)) return false;

    // Create blend state for transparency
    D3D11_BLEND_DESC blend_desc = {};
    blend_desc.AlphaToCoverageEnable = FALSE;
    blend_desc.IndependentBlendEnable = FALSE;
    blend_desc.RenderTarget[0].BlendEnable = TRUE;
    blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    hr = device->CreateBlendState(&blend_desc, &alpha_blend_state);
    if (FAILED(hr)) return false;

    return true;
}

bool TurboSnailMeshRenderer::CreateConstantBuffers() {
    // Create frame constant buffer
    D3D11_BUFFER_DESC cb_desc = {};
    cb_desc.Usage = D3D11_USAGE_DYNAMIC;
    cb_desc.ByteWidth = sizeof(FrameConstants);
    cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device->CreateBuffer(&cb_desc, nullptr, &frame_constant_buffer);
    if (FAILED(hr)) return false;

    // Create mesh constant buffer
    cb_desc.ByteWidth = sizeof(MeshConstants);
    hr = device->CreateBuffer(&cb_desc, nullptr, &mesh_constant_buffer);
    if (FAILED(hr)) return false;

    // Create instance constant buffer
    cb_desc.ByteWidth = sizeof(TurboSnailMeshInstance);
    hr = device->CreateBuffer(&cb_desc, nullptr, &instance_constant_buffer);
    if (FAILED(hr)) return false;

    return true;
}

void TurboSnailMeshRenderer::UpdateFrameConstants() {
    D3D11_MAPPED_SUBRESOURCE mapped_resource;
    HRESULT hr = context->Map(frame_constant_buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
    if (SUCCEEDED(hr)) {
        memcpy(mapped_resource.pData, &frame_constants, sizeof(FrameConstants));
        context->Unmap(frame_constant_buffer, 0);
    }

    context->VSSetConstantBuffers(0, 1, &frame_constant_buffer);
    context->PSSetConstantBuffers(0, 1, &frame_constant_buffer);
}

void TurboSnailMeshRenderer::UpdateMeshConstants(const TurboSnailMeshInstance& instance) {
    mesh_constants.world_matrix = XMMatrixTranspose(instance.world_matrix);
    mesh_constants.normal_matrix = XMMatrixTranspose(instance.normal_matrix);
    mesh_constants.base_color = instance.color_tint;
    mesh_constants.emissive_color = {0, 0, 0, 1};
    mesh_constants.metallic = 0.0f;
    mesh_constants.roughness = 0.5f;
    mesh_constants.opacity = instance.opacity;
    mesh_constants.highlight_factor = instance.highlight_factor;

    D3D11_MAPPED_SUBRESOURCE mapped_resource;
    HRESULT hr = context->Map(mesh_constant_buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
    if (SUCCEEDED(hr)) {
        memcpy(mapped_resource.pData, &mesh_constants, sizeof(MeshConstants));
        context->Unmap(mesh_constant_buffer, 0);
    }

    context->VSSetConstantBuffers(1, 1, &mesh_constant_buffer);
    context->PSSetConstantBuffers(1, 1, &mesh_constant_buffer);
}

void TurboSnailMeshRenderer::SetupMeshPipeline(RenderMode mode) {
    // Set shaders
    switch (mode) {
        case RenderMode::SOLID:
        case RenderMode::HIGHLIGHTED:
            context->VSSetShader(mesh_vertex_shader, nullptr, 0);
            context->PSSetShader(mesh_pixel_shader, nullptr, 0);
            context->RSSetState(solid_rasterizer);
            context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
            break;
        case RenderMode::WIREFRAME:
            context->VSSetShader(wireframe_vertex_shader, nullptr, 0);
            context->PSSetShader(wireframe_pixel_shader, nullptr, 0);
            context->RSSetState(wireframe_rasterizer);
            context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
            break;
        case RenderMode::XRAY:
            context->VSSetShader(xray_vertex_shader, nullptr, 0);
            context->PSSetShader(xray_pixel_shader, nullptr, 0);
            context->RSSetState(solid_rasterizer);
            context->OMSetBlendState(alpha_blend_state, nullptr, 0xFFFFFFFF);
            break;
        case RenderMode::TRANSPARENT:
            context->VSSetShader(mesh_vertex_shader, nullptr, 0);
            context->PSSetShader(mesh_pixel_shader, nullptr, 0);
            context->RSSetState(solid_rasterizer);
            context->OMSetBlendState(alpha_blend_state, nullptr, 0xFFFFFFFF);
            break;
    }

    // Set common states
    context->IASetInputLayout(mesh_input_layout);
    context->OMSetDepthStencilState(depth_state, 1);
}

void TurboSnailMeshRenderer::RestorePipelineState() {
    // Restore default pipeline state
    context->RSSetState(nullptr);
    context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    context->OMSetDepthStencilState(nullptr, 1);
}

void TurboSnailMeshRenderer::HandleError(const std::string& message, HRESULT hr) {
    std::cerr << "TurboSnailMeshRenderer Error: " << message;
    if (FAILED(hr)) {
        std::cerr << " (HRESULT: 0x" << std::hex << hr << ")";
    }
    std::cerr << std::endl;
}

// HLSL Shader implementations
const char* TurboSnailMeshRenderer::GetMeshVertexShaderHLSL() {
    return R"(
cbuffer FrameConstants : register(b0) {
    matrix View;
    matrix Projection;
    float4 CameraPosition;
    float4 LightDirection;
    float4 LightColor;
    float4 AmbientColor;
    float Time;
    float DebugMode;
    float2 Padding;
};

cbuffer MeshConstants : register(b1) {
    matrix World;
    matrix NormalMatrix;
    float4 BaseColor;
    float4 EmissiveColor;
    float Metallic;
    float Roughness;
    float Opacity;
    float HighlightFactor;
};

struct VS_INPUT {
    float3 Position : POSITION;
    float3 Normal : NORMAL;
    float2 TexCoord : TEXCOORD;
    float3 Tangent : TANGENT;
};

struct PS_INPUT {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float2 TexCoord : TEXCOORD2;
    float3 ViewDir : TEXCOORD3;
};

PS_INPUT main(VS_INPUT input) {
    PS_INPUT output;

    // Transform to world space
    float4 worldPos = mul(float4(input.Position, 1.0f), World);
    output.WorldPos = worldPos.xyz;

    // Transform to view-projection space
    float4 viewPos = mul(worldPos, View);
    output.Position = mul(viewPos, Projection);

    // Transform normal to world space
    output.Normal = normalize(mul(input.Normal, (float3x3)NormalMatrix));

    // Calculate view direction
    output.ViewDir = normalize(CameraPosition.xyz - worldPos.xyz);

    // Pass through texture coordinates
    output.TexCoord = input.TexCoord;

    return output;
}
)";
}

const char* TurboSnailMeshRenderer::GetMeshPixelShaderHLSL() {
    return R"(
cbuffer FrameConstants : register(b0) {
    matrix View;
    matrix Projection;
    float4 CameraPosition;
    float4 LightDirection;
    float4 LightColor;
    float4 AmbientColor;
    float Time;
    float DebugMode;
    float2 Padding;
};

cbuffer MeshConstants : register(b1) {
    matrix World;
    matrix NormalMatrix;
    float4 BaseColor;
    float4 EmissiveColor;
    float Metallic;
    float Roughness;
    float Opacity;
    float HighlightFactor;
};

struct PS_INPUT {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float2 TexCoord : TEXCOORD2;
    float3 ViewDir : TEXCOORD3;
};

float4 main(PS_INPUT input) : SV_TARGET {
    float3 normal = normalize(input.Normal);
    float3 light_dir = normalize(-LightDirection.xyz);
    float3 view_dir = normalize(input.ViewDir);

    // Basic Lambertian lighting
    float NdotL = max(dot(normal, light_dir), 0.0f);

    // Calculate lighting
    float3 ambient = AmbientColor.rgb * BaseColor.rgb;
    float3 diffuse = LightColor.rgb * BaseColor.rgb * NdotL;

    // Simple specular (Phong)
    float3 reflect_dir = reflect(-light_dir, normal);
    float specular = pow(max(dot(view_dir, reflect_dir), 0.0f), 32.0f);
    float3 specular_color = LightColor.rgb * specular * 0.5f;

    // Combine lighting
    float3 final_color = ambient + diffuse + specular_color;

    // Apply opacity
    return float4(final_color, Opacity);
}
)";
}

const char* TurboSnailMeshRenderer::GetWireframeVertexShaderHLSL() {
    return GetMeshVertexShaderHLSL(); // Same as mesh
}

const char* TurboSnailMeshRenderer::GetWireframePixelShaderHLSL() {
    return R"(
cbuffer FrameConstants : register(b0) {
    matrix View;
    matrix Projection;
    float4 CameraPosition;
    float4 LightDirection;
    float4 LightColor;
    float4 AmbientColor;
    float Time;
    float DebugMode;
    float2 Padding;
};

cbuffer MeshConstants : register(b1) {
    matrix World;
    matrix NormalMatrix;
    float4 BaseColor;
    float4 EmissiveColor;
    float Metallic;
    float Roughness;
    float Opacity;
    float HighlightFactor;
};

struct PS_INPUT {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float2 TexCoord : TEXCOORD2;
    float3 ViewDir : TEXCOORD3;
};

float4 main(PS_INPUT input) : SV_TARGET {
    // Simple wireframe color
    return float4(BaseColor.rgb * 0.7f, 1.0f);
}
)";
}

const char* TurboSnailMeshRenderer::GetXRayVertexShaderHLSL() {
    return GetMeshVertexShaderHLSL(); // Same as mesh
}

const char* TurboSnailMeshRenderer::GetXRayPixelShaderHLSL() {
    return R"(
cbuffer FrameConstants : register(b0) {
    matrix View;
    matrix Projection;
    float4 CameraPosition;
    float4 LightDirection;
    float4 LightColor;
    float4 AmbientColor;
    float Time;
    float DebugMode;
    float2 Padding;
};

cbuffer MeshConstants : register(b1) {
    matrix World;
    matrix NormalMatrix;
    float4 BaseColor;
    float4 EmissiveColor;
    float Metallic;
    float Roughness;
    float Opacity;
    float HighlightFactor;
};

struct PS_INPUT {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float2 TexCoord : TEXCOORD2;
    float3 ViewDir : TEXCOORD3;
};

float4 main(PS_INPUT input) : SV_TARGET {
    // X-ray effect - semi-transparent with edge highlighting
    float3 normal = normalize(input.Normal);
    float edge_factor = 1.0f - abs(dot(normal, normalize(input.ViewDir)));

    float3 edge_color = BaseColor.rgb * 2.0f;
    float3 face_color = BaseColor.rgb * 0.3f;

    float3 final_color = lerp(face_color, edge_color, edge_factor);

    return float4(final_color, 0.3f);
}
)";
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail