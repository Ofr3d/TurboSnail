#define NOMINMAX  // Prevent Windows.h from defining min/max macros
#include "d3d11_model_viewer.hpp"
#include <iostream>
#include <algorithm>
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

namespace turbo_snail {
namespace gui {
namespace d3d11_viewer {

// HLSL Vertex Shader source - handles 3D transformation
const char* vertex_shader_hlsl = R"(
cbuffer ConstantBuffer : register(b0)
{
    matrix World;
    matrix View;
    matrix Projection;
    float4 FilamentColor;
    float4 LightDirection;
};

struct VS_INPUT
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
};

struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float3 WorldPos : POSITION;
    float3 Normal : NORMAL;
    float Lighting : TEXCOORD0;
};

PS_INPUT main(VS_INPUT input)
{
    PS_INPUT output = (PS_INPUT)0;
    
    // Transform vertex position to world space
    float4 worldPos = mul(float4(input.Position, 1.0f), World);
    output.WorldPos = worldPos.xyz;
    
    // Transform to view space then projection space
    float4 viewPos = mul(worldPos, View);
    output.Position = mul(viewPos, Projection);
    
    // Transform normal to world space
    output.Normal = normalize(mul(input.Normal, (float3x3)World));
    
    // Uniform lighting with mild shading for 3D model inspection
    float3 lightDir = normalize(LightDirection.xyz);
    float directional = max(dot(output.Normal, lightDir), 0.0f);
    
    // High ambient lighting ensures full model visibility
    float ambient = 0.85f;
    
    // Very subtle directional component for mild depth perception
    output.Lighting = ambient + directional * 0.15f;
    
    return output;
}
)";

// HLSL Pixel Shader source - handles pixel coloring with lighting
const char* pixel_shader_hlsl = R"(
cbuffer ConstantBuffer : register(b0)
{
    matrix World;
    matrix View;
    matrix Projection;
    float4 FilamentColor;
    float4 LightDirection;
};

struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float3 WorldPos : POSITION;
    float3 Normal : NORMAL;
    float Lighting : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_Target
{
    // Apply lighting to filament color
    float3 litColor = FilamentColor.rgb * input.Lighting;
    return float4(litColor, FilamentColor.a);
}
)";

D3D11ModelViewer::D3D11ModelViewer() {
    // Constructor - resources initialized in InitializeD3D11
}

D3D11ModelViewer::~D3D11ModelViewer() {
    CleanupD3D11();
}

bool D3D11ModelViewer::InitializeD3D11(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context) {
    if (initialized && device == d3d_device) return true;
    
    device = d3d_device;
    context = d3d_context;
    
    if (!CreateShaders()) {
        std::cerr << "Failed to create D3D11 shaders" << std::endl;
        return false;
    }
    
    // Create constant buffer
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(D3D11ConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = 0;
    
    HRESULT hr = device->CreateBuffer(&bd, nullptr, &render_state.constant_buffer);
    if (FAILED(hr)) {
        std::cerr << "Failed to create constant buffer" << std::endl;
        return false;
    }
    
    // Create rasterizer state with MSAA
    D3D11_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.AntialiasedLineEnable = true;
    rasterDesc.CullMode = D3D11_CULL_BACK;
    rasterDesc.DepthBias = 0;
    rasterDesc.DepthBiasClamp = 0.0f;
    rasterDesc.DepthClipEnable = true;
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.FrontCounterClockwise = false;
    rasterDesc.MultisampleEnable = true;
    rasterDesc.ScissorEnable = false;
    rasterDesc.SlopeScaledDepthBias = 0.0f;
    
    hr = device->CreateRasterizerState(&rasterDesc, &render_state.rasterizer_state);
    if (FAILED(hr)) {
        std::cerr << "Failed to create rasterizer state" << std::endl;
        return false;
    }
    
    // Create depth stencil state
    D3D11_DEPTH_STENCIL_DESC depthStencilDesc = {};
    depthStencilDesc.DepthEnable = true;
    depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS;
    depthStencilDesc.StencilEnable = false;
    
    hr = device->CreateDepthStencilState(&depthStencilDesc, &render_state.depth_state);
    if (FAILED(hr)) {
        std::cerr << "Failed to create depth stencil state" << std::endl;
        return false;
    }
    
    // Create transparent depth stencil state (depth test but no depth write)
    D3D11_DEPTH_STENCIL_DESC transparentDepthStencilDesc = {};
    transparentDepthStencilDesc.DepthEnable = true;
    transparentDepthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO; // Don't write to depth buffer
    transparentDepthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS;
    transparentDepthStencilDesc.StencilEnable = false;
    
    hr = device->CreateDepthStencilState(&transparentDepthStencilDesc, &render_state.transparent_depth_state);
    if (FAILED(hr)) {
        std::cerr << "Failed to create transparent depth stencil state" << std::endl;
        return false;
    }
    
    // Create blend state for proper alpha blending
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable = false;
    blendDesc.IndependentBlendEnable = false;
    blendDesc.RenderTarget[0].BlendEnable = true;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    
    hr = device->CreateBlendState(&blendDesc, &render_state.blend_state);
    if (FAILED(hr)) {
        std::cerr << "Failed to create blend state" << std::endl;
        return false;
    }
    
    // Create build plate and grid
    if (!CreateBuildPlate(device)) {
        std::cerr << "Failed to create build plate" << std::endl;
        return false;
    }
    
    initialized = true;
    return true;
}

bool D3D11ModelViewer::CreateShaders() {
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;
    HRESULT hr;
    
    // Compile vertex shader
    hr = D3DCompile(vertex_shader_hlsl, strlen(vertex_shader_hlsl), 
                    "VertexShader", nullptr, nullptr, "main", "vs_4_0", 
                    0, 0, &vsBlob, &errorBlob);
    
    if (FAILED(hr)) {
        if (errorBlob) {
            std::cerr << "Vertex shader compilation error: " << (char*)errorBlob->GetBufferPointer() << std::endl;
            errorBlob->Release();
        }
        return false;
    }
    
    // Create vertex shader
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), 
                                   nullptr, &render_state.vertex_shader);
    if (FAILED(hr)) {
        vsBlob->Release();
        return false;
    }
    
    // Define input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    UINT numElements = ARRAYSIZE(layout);
    
    // Create input layout
    hr = device->CreateInputLayout(layout, numElements, vsBlob->GetBufferPointer(), 
                                  vsBlob->GetBufferSize(), &render_state.input_layout);
    vsBlob->Release();
    if (FAILED(hr)) return false;
    
    // Compile pixel shader
    hr = D3DCompile(pixel_shader_hlsl, strlen(pixel_shader_hlsl), 
                    "PixelShader", nullptr, nullptr, "main", "ps_4_0", 
                    0, 0, &psBlob, &errorBlob);
    
    if (FAILED(hr)) {
        if (errorBlob) {
            std::cerr << "Pixel shader compilation error: " << (char*)errorBlob->GetBufferPointer() << std::endl;
            errorBlob->Release();
        }
        return false;
    }
    
    // Create pixel shader
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), 
                                  nullptr, &render_state.pixel_shader);
    psBlob->Release();
    if (FAILED(hr)) return false;
    
    return true;
}

bool D3D11ModelViewer::CreateRenderTarget(int width, int height) {
    // Clean up existing render targets
    if (render_state.render_target_view) render_state.render_target_view->Release();
    if (render_state.render_texture) render_state.render_texture->Release();
    if (render_state.depth_stencil_view) render_state.depth_stencil_view->Release();
    if (render_state.depth_texture) render_state.depth_texture->Release();
    if (render_state.shader_resource_view) render_state.shader_resource_view->Release();
    
    // Create render texture
    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    textureDesc.CPUAccessFlags = 0;
    
    HRESULT hr = device->CreateTexture2D(&textureDesc, nullptr, &render_state.render_texture);
    if (FAILED(hr)) return false;
    
    // Create render target view
    hr = device->CreateRenderTargetView(render_state.render_texture, nullptr, &render_state.render_target_view);
    if (FAILED(hr)) return false;
    
    // Create shader resource view for ImGui
    hr = device->CreateShaderResourceView(render_state.render_texture, nullptr, &render_state.shader_resource_view);
    if (FAILED(hr)) return false;
    
    // Create depth texture
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    depthDesc.CPUAccessFlags = 0;
    
    hr = device->CreateTexture2D(&depthDesc, nullptr, &render_state.depth_texture);
    if (FAILED(hr)) return false;
    
    // Create depth stencil view
    hr = device->CreateDepthStencilView(render_state.depth_texture, nullptr, &render_state.depth_stencil_view);
    if (FAILED(hr)) return false;
    
    render_state.render_size = ImVec2(static_cast<float>(width), static_cast<float>(height));
    return true;
}

void D3D11ModelViewer::HandleInput(ImVec2 viewer_size, ImVec2 canvas_pos) {
    ImGuiIO& io = ImGui::GetIO();
    
    // Check if mouse is in viewer area
    bool mouse_in_viewer = (io.MousePos.x >= canvas_pos.x && io.MousePos.x <= canvas_pos.x + viewer_size.x &&
                           io.MousePos.y >= canvas_pos.y && io.MousePos.y <= canvas_pos.y + viewer_size.y);
    
    if (!mouse_in_viewer) return;
    
    // Mouse wheel zoom
    if (io.MouseWheel != 0.0f) {
        camera.zoom *= (1.0f + io.MouseWheel * 0.1f);
        camera.zoom = std::max(0.05f, std::min(camera.zoom, 5.0f));  // Better zoom range
    }
    
    // Mouse drag for rotation
    if (io.MouseClicked[0]) {
        camera.is_dragging = true;
        camera.last_mouse_pos = io.MousePos;
    }
    
    if (io.MouseReleased[0]) {
        camera.is_dragging = false;
    }
    
    if (camera.is_dragging && io.MouseDown[0]) {
        ImVec2 delta = ImVec2(io.MousePos.x - camera.last_mouse_pos.x, 
                             io.MousePos.y - camera.last_mouse_pos.y);
        
        camera.rotation_y += delta.x * 0.5f;
        camera.rotation_x += delta.y * 0.5f;
        
        // Clamp X rotation to prevent flipping
        camera.rotation_x = std::max(-89.0f, std::min(camera.rotation_x, 89.0f));
        
        camera.last_mouse_pos = io.MousePos;
    }
    
    // Right-click drag for panning
    if (io.MouseClicked[1]) {
        camera.is_panning = true;
        camera.last_mouse_pos = io.MousePos;
    }
    
    if (io.MouseReleased[1]) {
        camera.is_panning = false;
    }
    
    if (camera.is_panning && io.MouseDown[1]) {
        ImVec2 delta = ImVec2(io.MousePos.x - camera.last_mouse_pos.x,
                             io.MousePos.y - camera.last_mouse_pos.y);

        camera.pan_x += delta.x * 0.001f * camera.zoom;
        camera.pan_y -= delta.y * 0.001f * camera.zoom; // Invert Y for intuitive panning

        camera.last_mouse_pos = io.MousePos;
    }

    // Middle-click drag for model positioning
    if (io.MouseClicked[2]) {
        camera.is_model_dragging = true;
        camera.last_mouse_pos = io.MousePos;
    }

    if (io.MouseReleased[2]) {
        camera.is_model_dragging = false;
    }

    if (camera.is_model_dragging && io.MouseDown[2]) {
        ImVec2 delta = ImVec2(io.MousePos.x - camera.last_mouse_pos.x,
                             io.MousePos.y - camera.last_mouse_pos.y);

        // Convert screen delta to world coordinates
        float sensitivity = 0.1f * camera.zoom;
        camera.model_offset_x += delta.x * sensitivity;
        camera.model_offset_z += delta.y * sensitivity;

        // Keep model within reasonable bounds
        camera.model_offset_x = std::max(-100.0f, std::min(100.0f, camera.model_offset_x));
        camera.model_offset_z = std::max(-100.0f, std::min(100.0f, camera.model_offset_z));

        camera.last_mouse_pos = io.MousePos;
    }
}

void D3D11ModelViewer::ResetView() {
    camera.rotation_x = 30.0f;
    camera.rotation_y = 45.0f;
    camera.zoom = 0.3f;  // Better initial zoom to see full model
    camera.pan_x = 0.0f;
    camera.pan_y = 0.0f;
    camera.model_offset_x = 0.0f;
    camera.model_offset_z = 0.0f;
    camera.is_dragging = false;
    camera.is_panning = false;
    camera.is_model_dragging = false;
}

void D3D11ModelViewer::ZoomToFit(const geometry::Mesh::BoundingBox& bounds) {
    // Calculate model dimensions
    float width = bounds.max_point.x - bounds.min_point.x;
    float height = bounds.max_point.y - bounds.min_point.y;
    float depth = bounds.max_point.z - bounds.min_point.z;
    
    float max_dimension = std::max(width, std::max(height, depth));
    camera.zoom = 1.0f / max_dimension; // Better fit with proper margin
}

XMMATRIX D3D11ModelViewer::CalculateWorldMatrix() {
    // Position model on top of the build plate, centered
    // Build plate is at Y=-1, so position model so its bottom sits on the build plate

    if (current_bounds.is_valid) {
        // Calculate offset to place model bottom at build plate level (Y=-1)
        float model_bottom = static_cast<float>(current_bounds.min_point.y);
        float y_offset = -1.0f - model_bottom; // Build plate at Y=-1

        // Center model in X and Z
        float x_center = static_cast<float>((current_bounds.min_point.x + current_bounds.max_point.x) * 0.5);
        float z_center = static_cast<float>((current_bounds.min_point.z + current_bounds.max_point.z) * 0.5);

        // Apply user-controlled model offsets for positioning on printbed
        x_center += camera.model_offset_x;
        z_center += camera.model_offset_z;

        return XMMatrixTranslation(-x_center, y_offset, -z_center);
    }

    // Fallback if no bounds available - still apply model offsets
    return XMMatrixTranslation(camera.model_offset_x, -1.0f, camera.model_offset_z);
}

XMMATRIX D3D11ModelViewer::CalculateViewMatrix() {
    // Calculate camera position based on rotation and zoom
    float rad_x = XMConvertToRadians(camera.rotation_x);
    float rad_y = XMConvertToRadians(camera.rotation_y);
    
    float distance = 12.0f / camera.zoom;  // Further increased base distance for better initial view
    
    XMFLOAT3 eye = {
        distance * cosf(rad_x) * sinf(rad_y) + camera.pan_x,
        distance * sinf(rad_x) + camera.pan_y,
        distance * cosf(rad_x) * cosf(rad_y)
    };
    
    XMFLOAT3 at = {camera.pan_x, camera.pan_y, -0.5f}; // Look at midpoint between grid (Y=0) and build plate (Y=-1)
    XMFLOAT3 up = {0.0f, 1.0f, 0.0f};
    
    return XMMatrixLookAtLH(XMLoadFloat3(&eye), XMLoadFloat3(&at), XMLoadFloat3(&up));
}

XMMATRIX D3D11ModelViewer::CalculateProjectionMatrix(float aspect_ratio) {
    return XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspect_ratio, 0.1f, 1000.0f); // Extended far plane for zooming out
}

bool D3D11ModelViewer::UploadMesh(ID3D11Device* d3d_device, const geometry::Mesh& mesh) {
    // Clean up existing vertex buffer
    if (render_state.vertex_buffer) {
        render_state.vertex_buffer->Release();
        render_state.vertex_buffer = nullptr;
    }
    
    if (mesh.triangles.empty()) return false;
    
    // Convert mesh triangles to D3D11 vertices
    std::vector<D3D11Vertex> vertices;
    vertices.reserve(mesh.triangles.size() * 3);
    
    for (const auto& triangle : mesh.triangles) {
        // Calculate normal (assuming counter-clockwise winding)
        XMFLOAT3 v0 = {static_cast<float>(triangle.vertices[0].x), static_cast<float>(triangle.vertices[0].y), static_cast<float>(triangle.vertices[0].z)};
        XMFLOAT3 v1 = {static_cast<float>(triangle.vertices[1].x), static_cast<float>(triangle.vertices[1].y), static_cast<float>(triangle.vertices[1].z)};
        XMFLOAT3 v2 = {static_cast<float>(triangle.vertices[2].x), static_cast<float>(triangle.vertices[2].y), static_cast<float>(triangle.vertices[2].z)};
        
        XMVECTOR vec0 = XMLoadFloat3(&v0);
        XMVECTOR vec1 = XMLoadFloat3(&v1);
        XMVECTOR vec2 = XMLoadFloat3(&v2);
        
        XMVECTOR edge1 = XMVectorSubtract(vec1, vec0);
        XMVECTOR edge2 = XMVectorSubtract(vec2, vec0);
        XMVECTOR normal = XMVector3Normalize(XMVector3Cross(edge1, edge2));
        
        XMFLOAT3 normalFloat;
        XMStoreFloat3(&normalFloat, normal);
        
        // Add vertices with calculated normal
        vertices.push_back({v0, normalFloat});
        vertices.push_back({v1, normalFloat});
        vertices.push_back({v2, normalFloat});
    }
    
    // Create vertex buffer
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = static_cast<UINT>(sizeof(D3D11Vertex) * vertices.size());
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;
    
    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices.data();
    
    HRESULT hr = d3d_device->CreateBuffer(&bd, &initData, &render_state.vertex_buffer);
    if (FAILED(hr)) {
        std::cerr << "Failed to create vertex buffer" << std::endl;
        return false;
    }
    
    render_state.triangle_count = static_cast<int>(mesh.triangles.size());
    return true;
}

void D3D11ModelViewer::Render(
    ID3D11Device* d3d_device,
    ID3D11DeviceContext* d3d_context,
    const geometry::Mesh& mesh,
    const geometry::Mesh::BoundingBox& bounds,
    int triangle_count,
    ImVec4 filament_color,
    ImVec2 viewer_size,
    ImVec2 canvas_pos
) {
    // Store current bounds for positioning calculations
    current_bounds = bounds;
    
    // Initialize D3D11 if not already done
    if (!InitializeD3D11(d3d_device, d3d_context)) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(canvas_pos, 
                                ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y), 
                                IM_COL32(100, 50, 50, 255));
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10), 
                          IM_COL32(255, 255, 255, 255), 
                          "D3D11 initialization failed");
        return;
    }
    
    // Upload mesh if not already uploaded or if triangle count changed
    if (!render_state.vertex_buffer || render_state.triangle_count != triangle_count) {
        if (!UploadMesh(d3d_device, mesh)) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            draw_list->AddRectFilled(canvas_pos, 
                                    ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y), 
                                    IM_COL32(100, 100, 50, 255));
            draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10), 
                              IM_COL32(255, 255, 255, 255), 
                              "Mesh upload failed");
            return;
        }
    }
    
    // Create or resize render target if needed
    int width = static_cast<int>(viewer_size.x);
    int height = static_cast<int>(viewer_size.y);
    
    if (!render_state.render_target_view || 
        render_state.render_size.x != viewer_size.x || 
        render_state.render_size.y != viewer_size.y) {
        if (!CreateRenderTarget(width, height)) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            draw_list->AddRectFilled(canvas_pos, 
                                    ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y), 
                                    IM_COL32(50, 100, 100, 255));
            draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10), 
                              IM_COL32(255, 255, 255, 255), 
                              "Render target creation failed");
            return;
        }
    }
    
    // Set up render state
    ID3D11RenderTargetView* rtv = render_state.render_target_view;
    ID3D11DepthStencilView* dsv = render_state.depth_stencil_view;
    d3d_context->OMSetRenderTargets(1, &rtv, dsv);
    
    // Set viewport
    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(width);
    viewport.Height = static_cast<float>(height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    d3d_context->RSSetViewports(1, &viewport);
    
    // Clear render target and depth buffer
    float clearColor[4] = {0.85f, 0.85f, 0.9f, 1.0f}; // Light gray background like CAD software
    d3d_context->ClearRenderTargetView(rtv, clearColor);
    d3d_context->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
    
    // Set shaders and input layout
    d3d_context->VSSetShader(render_state.vertex_shader, nullptr, 0);
    d3d_context->PSSetShader(render_state.pixel_shader, nullptr, 0);
    d3d_context->IASetInputLayout(render_state.input_layout);
    d3d_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    
    // Set render state
    d3d_context->RSSetState(render_state.rasterizer_state);
    d3d_context->OMSetDepthStencilState(render_state.depth_state, 1);
    float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    d3d_context->OMSetBlendState(render_state.blend_state, blendFactor, 0xffffffff);
    
    // Set vertex buffer
    UINT stride = sizeof(D3D11Vertex);
    UINT offset = 0;
    d3d_context->IASetVertexBuffers(0, 1, &render_state.vertex_buffer, &stride, &offset);
    
    // Update constant buffer
    D3D11ConstantBuffer cb = {};
    cb.world_matrix = XMMatrixTranspose(CalculateWorldMatrix());
    cb.view_matrix = XMMatrixTranspose(CalculateViewMatrix());
    cb.projection_matrix = XMMatrixTranspose(CalculateProjectionMatrix(viewer_size.x / viewer_size.y));
    cb.filament_color = XMFLOAT4(filament_color.x, filament_color.y, filament_color.z, filament_color.w);
    cb.light_direction = XMFLOAT4(0.5f, 0.8f, -0.6f, 0.0f); // Light from top-front-right (better for 3D visualization)
    
    d3d_context->UpdateSubresource(render_state.constant_buffer, 0, nullptr, &cb, 0, 0);
    d3d_context->VSSetConstantBuffers(0, 1, &render_state.constant_buffer);
    d3d_context->PSSetConstantBuffers(0, 1, &render_state.constant_buffer);
    
    // Draw build plate and grid first (back-to-front rendering)
    DrawBuildPlate(d3d_context, cb);
    
    // Draw model triangles on top (ensure correct topology and vertex buffer)
    if (render_state.vertex_buffer && triangle_count > 0) {
        d3d_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        UINT stride = sizeof(D3D11Vertex);
        UINT offset = 0;
        d3d_context->IASetVertexBuffers(0, 1, &render_state.vertex_buffer, &stride, &offset);
        d3d_context->Draw(triangle_count * 3, 0);
    }
    
    // Display rendered texture in ImGui
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddImage(reinterpret_cast<ImTextureID>(render_state.shader_resource_view),
                       canvas_pos,
                       ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y));

    // Draw model dragging indicator
    if (camera.is_model_dragging) {
        const char* drag_text = "MOVING MODEL";
        ImVec2 text_size = ImGui::CalcTextSize(drag_text);
        ImVec2 text_pos = ImVec2(canvas_pos.x + 10.0f, canvas_pos.y + 90.0f);

        // Draw semi-transparent background
        draw_list->AddRectFilled(ImVec2(text_pos.x - 5.0f, text_pos.y - 2.0f),
                                ImVec2(text_pos.x + text_size.x + 5.0f, text_pos.y + text_size.y + 2.0f),
                                IM_COL32(255, 165, 0, 180)); // Orange background

        // Draw text
        draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 255), drag_text);
    }
}

bool D3D11ModelViewer::CreateBuildPlate(ID3D11Device* d3d_device) {
    // Create grid lines using current printer profile
    std::vector<D3D11Vertex> gridVertices;
    float gridWidth = static_cast<float>(current_printer_profile.build_platform.width);
    float gridDepth = static_cast<float>(current_printer_profile.build_platform.depth);
    float gridSpacing = 10.0f; // Default 10mm grid spacing
    int gridLinesX = static_cast<int>(gridWidth / gridSpacing) + 1;
    int gridLinesZ = static_cast<int>(gridDepth / gridSpacing) + 1;
    
    // Horizontal grid lines (along Z axis)
    for (int i = 0; i < gridLinesZ; i++) {
        float z = -gridDepth/2 + i * gridSpacing;
        gridVertices.push_back({{-gridWidth/2, 0.0f, z}, {0.0f, 1.0f, 0.0f}});
        gridVertices.push_back({{gridWidth/2, 0.0f, z}, {0.0f, 1.0f, 0.0f}});
    }
    
    // Vertical grid lines (along X axis)
    for (int i = 0; i < gridLinesX; i++) {
        float x = -gridWidth/2 + i * gridSpacing;
        gridVertices.push_back({{x, 0.0f, -gridDepth/2}, {0.0f, 1.0f, 0.0f}});
        gridVertices.push_back({{x, 0.0f, gridDepth/2}, {0.0f, 1.0f, 0.0f}});
    }
    
    render_state.grid_line_count = static_cast<int>(gridVertices.size());
    
    // Create grid vertex buffer
    D3D11_BUFFER_DESC gridBd = {};
    gridBd.Usage = D3D11_USAGE_DEFAULT;
    gridBd.ByteWidth = static_cast<UINT>(sizeof(D3D11Vertex) * gridVertices.size());
    gridBd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    gridBd.CPUAccessFlags = 0;
    
    D3D11_SUBRESOURCE_DATA gridInitData = {};
    gridInitData.pSysMem = gridVertices.data();
    
    HRESULT hr = d3d_device->CreateBuffer(&gridBd, &gridInitData, &render_state.grid_vertex_buffer);
    if (FAILED(hr)) {
        std::cerr << "Failed to create grid vertex buffer" << std::endl;
        return false;
    }
    
    // Create build plate (semi-transparent rectangle, positioned lower to avoid Z-fighting)
    std::vector<D3D11Vertex> plateVertices;
    float plateWidth = gridWidth; // Match build plate to grid size
    float plateDepth = gridDepth;
    plateVertices.push_back({{-plateWidth/2, -1.0f, -plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    plateVertices.push_back({{plateWidth/2, -1.0f, -plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    plateVertices.push_back({{-plateWidth/2, -1.0f, plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    
    plateVertices.push_back({{plateWidth/2, -1.0f, -plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    plateVertices.push_back({{plateWidth/2, -1.0f, plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    plateVertices.push_back({{-plateWidth/2, -1.0f, plateDepth/2}, {0.0f, 1.0f, 0.0f}});
    
    render_state.buildplate_triangle_count = 2;
    
    // Create build plate vertex buffer
    D3D11_BUFFER_DESC plateBd = {};
    plateBd.Usage = D3D11_USAGE_DEFAULT;
    plateBd.ByteWidth = static_cast<UINT>(sizeof(D3D11Vertex) * plateVertices.size());
    plateBd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    plateBd.CPUAccessFlags = 0;
    
    D3D11_SUBRESOURCE_DATA plateInitData = {};
    plateInitData.pSysMem = plateVertices.data();
    
    hr = d3d_device->CreateBuffer(&plateBd, &plateInitData, &render_state.buildplate_vertex_buffer);
    if (FAILED(hr)) {
        std::cerr << "Failed to create build plate vertex buffer" << std::endl;
        return false;
    }
    
    return true;
}

void D3D11ModelViewer::DrawBuildPlate(ID3D11DeviceContext* d3d_context, const D3D11ConstantBuffer& cb) {
    if (!render_state.grid_vertex_buffer || !render_state.buildplate_vertex_buffer) return;
    
    UINT stride = sizeof(D3D11Vertex);
    UINT offset = 0;
    
    // Draw build plate (semi-transparent) - ensure triangles are set
    d3d_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D11ConstantBuffer plateCb = cb;
    plateCb.filament_color = XMFLOAT4(0.3f, 0.3f, 0.4f, 0.2f); // Semi-transparent dark blue
    
    // Use transparent depth state (no depth write) for build plate
    d3d_context->OMSetDepthStencilState(render_state.transparent_depth_state, 1);
    
    d3d_context->UpdateSubresource(render_state.constant_buffer, 0, nullptr, &plateCb, 0, 0);
    d3d_context->IASetVertexBuffers(0, 1, &render_state.buildplate_vertex_buffer, &stride, &offset);
    d3d_context->Draw(6, 0);
    
    // Restore normal depth state for other objects
    d3d_context->OMSetDepthStencilState(render_state.depth_state, 1);
    
    // Draw grid lines - switch to line topology
    d3d_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    D3D11ConstantBuffer gridCb = cb;
    gridCb.filament_color = XMFLOAT4(0.6f, 0.6f, 0.6f, 1.0f); // Gray grid lines
    
    d3d_context->UpdateSubresource(render_state.constant_buffer, 0, nullptr, &gridCb, 0, 0);
    d3d_context->IASetVertexBuffers(0, 1, &render_state.grid_vertex_buffer, &stride, &offset);
    d3d_context->Draw(render_state.grid_line_count, 0);
    
    // Reset to triangles for model rendering
    d3d_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void D3D11ModelViewer::CleanupD3D11() {
    if (render_state.vertex_buffer) { render_state.vertex_buffer->Release(); render_state.vertex_buffer = nullptr; }
    if (render_state.constant_buffer) { render_state.constant_buffer->Release(); render_state.constant_buffer = nullptr; }
    if (render_state.vertex_shader) { render_state.vertex_shader->Release(); render_state.vertex_shader = nullptr; }
    if (render_state.pixel_shader) { render_state.pixel_shader->Release(); render_state.pixel_shader = nullptr; }
    if (render_state.input_layout) { render_state.input_layout->Release(); render_state.input_layout = nullptr; }
    if (render_state.rasterizer_state) { render_state.rasterizer_state->Release(); render_state.rasterizer_state = nullptr; }
    if (render_state.depth_state) { render_state.depth_state->Release(); render_state.depth_state = nullptr; }
    if (render_state.transparent_depth_state) { render_state.transparent_depth_state->Release(); render_state.transparent_depth_state = nullptr; }
    if (render_state.blend_state) { render_state.blend_state->Release(); render_state.blend_state = nullptr; }
    if (render_state.render_target_view) { render_state.render_target_view->Release(); render_state.render_target_view = nullptr; }
    if (render_state.render_texture) { render_state.render_texture->Release(); render_state.render_texture = nullptr; }
    if (render_state.depth_stencil_view) { render_state.depth_stencil_view->Release(); render_state.depth_stencil_view = nullptr; }
    if (render_state.depth_texture) { render_state.depth_texture->Release(); render_state.depth_texture = nullptr; }
    if (render_state.shader_resource_view) { render_state.shader_resource_view->Release(); render_state.shader_resource_view = nullptr; }
    if (render_state.grid_vertex_buffer) { render_state.grid_vertex_buffer->Release(); render_state.grid_vertex_buffer = nullptr; }
    if (render_state.buildplate_vertex_buffer) { render_state.buildplate_vertex_buffer->Release(); render_state.buildplate_vertex_buffer = nullptr; }
}

// Printer configuration functions
void D3D11ModelViewer::SetPrinterProfile(const config::PrinterProfile& profile) {
    current_printer_profile = profile;
    // Recreate build plate with new printer profile dimensions
    if (device) {
        CreateBuildPlate(device);
    }
}


} // namespace d3d11_viewer
} // namespace gui
} // namespace turbo_snail