/**
 * @file layer_renderer.cpp
 * @brief Implementation of layer-by-layer visualization renderer
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "layer_renderer.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <DirectXColors.h>

using namespace DirectX;

namespace turbo_snail {
namespace ui {
namespace simulation {

// Vertex shader source
static const char* VERTEX_SHADER_SOURCE = R"(
cbuffer ConstantBuffer : register(b0)
{
    matrix World;
    matrix View;
    matrix Projection;
    float4 LightDirection;
    float4 AmbientColor;
    float4 Time;
}

struct VS_INPUT
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
    float Temperature : TEXCOORD1;
    float Speed : TEXCOORD2;
    float Quality : TEXCOORD3;
    float LayerHeight : TEXCOORD4;
};

struct VS_OUTPUT
{
    float4 Position : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
    float Temperature : TEXCOORD1;
    float Speed : TEXCOORD2;
    float Quality : TEXCOORD3;
    float LayerHeight : TEXCOORD4;
    float3 WorldPos : TEXCOORD5;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    output.Position = mul(float4(input.Position, 1.0f), World);
    output.Position = mul(output.Position, View);
    output.Position = mul(output.Position, Projection);

    output.Normal = normalize(mul(input.Normal, (float3x3)World));
    output.Color = input.Color;
    output.UV = input.UV;
    output.Temperature = input.Temperature;
    output.Speed = input.Speed;
    output.Quality = input.Quality;
    output.LayerHeight = input.LayerHeight;
    output.WorldPos = mul(float4(input.Position, 1.0f), World).xyz;

    return output;
}
)";

// Pixel shader source
static const char* PIXEL_SHADER_SOURCE = R"(
cbuffer ConstantBuffer : register(b0)
{
    matrix World;
    matrix View;
    matrix Projection;
    float4 LightDirection;
    float4 AmbientColor;
    float4 Time;
}

struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
    float Temperature : TEXCOORD1;
    float Speed : TEXCOORD2;
    float Quality : TEXCOORD3;
    float LayerHeight : TEXCOORD4;
    float3 WorldPos : TEXCOORD5;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    // Basic lighting
    float3 normal = normalize(input.Normal);
    float3 lightDir = normalize(LightDirection.xyz);
    float diff = max(dot(normal, lightDir), 0.0);

    float3 ambient = AmbientColor.rgb * input.Color.rgb;
    float3 diffuse = diff * input.Color.rgb;

    float3 finalColor = ambient + diffuse * 0.8;

    // Apply temperature coloring
    float tempFactor = (input.Temperature - 180.0) / (250.0 - 180.0);
    tempFactor = saturate(tempFactor);

    float3 coldColor = float3(0.0, 0.0, 1.0);
    float3 hotColor = float3(1.0, 0.0, 0.0);
    float3 tempColor = lerp(coldColor, hotColor, tempFactor);

    finalColor = lerp(finalColor, tempColor, 0.3);

    // Apply quality coloring
    float qualityAlpha = 1.0 - input.Quality;
    float3 qualityColor = float3(1.0, 0.0, 0.0) * qualityAlpha;
    finalColor = lerp(finalColor, finalColor + qualityColor, 0.5);

    return float4(finalColor, input.Color.a);
}
)";

LayerRenderer::LayerRenderer() {
    camera_ = LayerCamera{};
    settings_ = RenderSettings{};
    current_head_ = PrintHeadVisualization{};
    animation_time_ = 0.0f;
    animation_enabled_ = true;
    buildup_height_ = 0.0f;
    frame_time_ = 0.0f;
    fps_index_ = 0;
    frame_count_ = 0;
    debug_mode_ = false;
    show_stats_ = false;
}

LayerRenderer::~LayerRenderer() {
    ReleaseD3D11Resources();
}

bool LayerRenderer::Initialize(ID3D11Device* device, ID3D11DeviceContext* context) {
    device_ = device;
    context_ = context;

    if (!InitializeShaders()) {
        return false;
    }

    if (!CreateRenderTargets(800, 600)) {
        return false;
    }

    // Create constant buffer
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.ByteWidth = sizeof(XMMATRIX) * 4 + sizeof(XMVECTOR) * 3 + sizeof(float);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &constant_buffer_))) {
        return false;
    }

    // Create print head geometry
    if (!CreatePrintHeadGeometry()) {
        return false;
    }

    return true;
}

bool LayerRenderer::InitializeShaders() {
    // Compile vertex shader
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    if (FAILED(D3DCompile(VERTEX_SHADER_SOURCE, strlen(VERTEX_SHADER_SOURCE), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &errorBlob))) {
        if (errorBlob) {
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        return false;
    }

    if (FAILED(device_->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &vertex_shader_))) {
        vsBlob->Release();
        return false;
    }

    // Compile pixel shader
    ID3DBlob* psBlob = nullptr;

    if (FAILED(D3DCompile(PIXEL_SHADER_SOURCE, strlen(PIXEL_SHADER_SOURCE), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &errorBlob))) {
        if (errorBlob) {
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        vsBlob->Release();
        return false;
    }

    if (FAILED(device_->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &pixel_shader_))) {
        psBlob->Release();
        vsBlob->Release();
        return false;
    }

    // Create input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32_FLOAT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 2, DXGI_FORMAT_R32_FLOAT, 0, 52, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 3, DXGI_FORMAT_R32_FLOAT, 0, 56, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 4, DXGI_FORMAT_R32_FLOAT, 0, 60, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };

    if (FAILED(device_->CreateInputLayout(layout, 8, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &input_layout_))) {
        psBlob->Release();
        vsBlob->Release();
        return false;
    }

    psBlob->Release();
    vsBlob->Release();

    // Create rasterizer state
    D3D11_RASTERIZER_DESC rsDesc = {};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.FrontCounterClockwise = FALSE;
    rsDesc.DepthClipEnable = TRUE;

    if (FAILED(device_->CreateRasterizerState(&rsDesc, &rasterizer_state_))) {
        return false;
    }

    // Create depth stencil state
    D3D11_DEPTH_STENCIL_DESC dsDesc = {};
    dsDesc.DepthEnable = TRUE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

    if (FAILED(device_->CreateDepthStencilState(&dsDesc, &depth_state_))) {
        return false;
    }

    // Create blend state
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    if (FAILED(device_->CreateBlendState(&blendDesc, &blend_state_))) {
        return false;
    }

    return true;
}

bool LayerRenderer::CreateRenderTargets(int width, int height) {
    // Create render texture
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = width;
    texDesc.Height = height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    if (FAILED(device_->CreateTexture2D(&texDesc, nullptr, &render_texture_))) {
        return false;
    }

    if (FAILED(device_->CreateRenderTargetView(render_texture_, nullptr, &render_target_view_))) {
        return false;
    }

    if (FAILED(device_->CreateShaderResourceView(render_texture_, nullptr, &shader_resource_view_))) {
        return false;
    }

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

    if (FAILED(device_->CreateTexture2D(&depthDesc, nullptr, &depth_texture_))) {
        return false;
    }

    if (FAILED(device_->CreateDepthStencilView(depth_texture_, nullptr, &depth_stencil_view_))) {
        return false;
    }

    return true;
}

void LayerRenderer::Render(ID3D11Device* device, ID3D11DeviceContext* context,
                          const ::turbo_snail::simulation::PrintSimulationCore& simulation_core,
                          const RenderSettings& settings,
                          ImVec2 viewport_size) {
    auto start_time = std::chrono::high_resolution_clock::now();

    device_ = device;
    context_ = context;
    settings_ = settings;

    // Update animation
    if (animation_enabled_) {
        float dt = 1.0f / 60.0f; // Assume 60 FPS
        UpdateAnimation(dt);
    }

    // Set render targets
    context->OMSetRenderTargets(1, &render_target_view_, depth_stencil_view_);

    // Clear render target
    float clearColor[4] = {0.1f, 0.1f, 0.1f, 1.0f};
    context->ClearRenderTargetView(render_target_view_, clearColor);
    context->ClearDepthStencilView(depth_stencil_view_, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // Set viewport
    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = viewport_size.x;
    viewport.Height = viewport_size.y;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context->RSSetViewports(1, &viewport);

    // Set pipeline state
    context->IASetInputLayout(input_layout_);
    context->VSSetShader(vertex_shader_, nullptr, 0);
    context->PSSetShader(pixel_shader_, nullptr, 0);
    context->RSSetState(rasterizer_state_);
    context->OMSetDepthStencilState(depth_state_, 0);
    context->OMSetBlendState(blend_state_, nullptr, 0xFFFFFFFF);

    // Update constant buffer
    XMMATRIX world = CalculateWorldMatrix();
    XMMATRIX view = CalculateViewMatrix();
    XMMATRIX projection = CalculateProjectionMatrix(viewport_size.x / viewport_size.y);

    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (SUCCEEDED(context->Map(constant_buffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource))) {
        float* cbData = (float*)mappedResource.pData;
        memcpy(cbData, &world, sizeof(XMMATRIX));
        memcpy(cbData + 16, &view, sizeof(XMMATRIX));
        memcpy(cbData + 32, &projection, sizeof(XMMATRIX));

        // Light direction and other constants
        XMVECTOR lightDir = XMVectorSet(0.5f, -1.0f, 0.5f, 0.0f);
        XMVECTOR ambientColor = XMVectorSet(0.2f, 0.2f, 0.2f, 1.0f);
        XMVECTOR time = XMVectorSet(animation_time_, 0.0f, 0.0f, 0.0f);

        memcpy(cbData + 48, &lightDir, sizeof(XMVECTOR));
        memcpy(cbData + 52, &ambientColor, sizeof(XMVECTOR));
        memcpy(cbData + 56, &time, sizeof(XMVECTOR));

        context->Unmap(constant_buffer_, 0);
    }

    context->VSSetConstantBuffers(0, 1, &constant_buffer_);
    context->PSSetConstantBuffers(0, 1, &constant_buffer_);

    // Render scene
    if (settings.show_build_plate) {
        RenderBuildPlate(context);
    }

    if (settings.show_grid) {
        RenderGrid(context);
    }

    if (settings.show_axes) {
        RenderAxes(context);
    }

    // Render layers
    RenderLayers(context);

    // Render print head
    if (settings.show_print_head) {
        UpdatePrintHead(simulation_core.get_print_head_state());
        RenderPrintHead(context, settings);
    }

    // Render trajectory
    if (settings.show_trajectory) {
        RenderTrajectory(context);
    }

    // Render quality overlay
    if (settings.show_quality_overlay) {
        RenderQualityOverlay(context);
    }

    // Calculate frame time
    auto end_time = std::chrono::high_resolution_clock::now();
    frame_time_ = std::chrono::duration<float, std::milli>(end_time - start_time).count();
    UpdatePerformanceStats(frame_time_);
}

void LayerRenderer::RenderSingleLayer(ID3D11DeviceContext* context, size_t layer_index, const RenderSettings& settings) {
    if (layer_index >= layer_batches_.size()) {
        return;
    }

    auto& batch = layer_batches_[layer_index];
    if (!batch.vertex_buffer || batch.vertex_count == 0) {
        return;
    }

    // Set layer visibility
    batch.is_visible = true;
    batch.opacity = settings.layer_opacity;

    // Render this layer
    RenderLayers(context);

    // Hide other layers
    for (auto& other_batch : layer_batches_) {
        if (other_batch.layer_index != layer_index) {
            other_batch.is_visible = false;
        }
    }
}

void LayerRenderer::RenderLayerRange(ID3D11DeviceContext* context, size_t start_layer, size_t end_layer, const RenderSettings& settings) {
    visible_start_layer_ = start_layer;
    visible_end_layer_ = end_layer;

    // Update layer visibility
    for (auto& batch : layer_batches_) {
        batch.is_visible = IsLayerInRange(batch.layer_index);
        if (batch.is_visible) {
            batch.opacity = settings.layer_opacity;
        }
    }

    RenderLayers(context);
}

void LayerRenderer::HandleInput(ImVec2 viewport_size, ImVec2 canvas_pos) {
    HandleMouseInput(viewport_size, canvas_pos);
    HandleKeyboardInput();
}

void LayerRenderer::HandleMouseInput(ImVec2 viewport_size, ImVec2 canvas_pos) {
    ImGuiIO& io = ImGui::GetIO();

    if (ImGui::IsMouseHoveringRect(canvas_pos, ImVec2(canvas_pos.x + viewport_size.x, canvas_pos.y + viewport_size.y))) {
        ImVec2 mouse_pos = ImGui::GetMousePos();
        ImVec2 delta = ImVec2(mouse_pos.x - camera_.last_mouse_pos.x, mouse_pos.y - camera_.last_mouse_pos.y);

        // Left mouse button - rotate
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            if (!camera_.is_rotating) {
                camera_.is_rotating = true;
                camera_.last_mouse_pos = mouse_pos;
            } else {
                camera_.rotation_y += delta.x * 0.5f;
                camera_.rotation_x += delta.y * 0.5f;
                camera_.rotation_x = std::clamp(camera_.rotation_x, -89.0f, 89.0f);
                camera_.last_mouse_pos = mouse_pos;
            }
        } else {
            camera_.is_rotating = false;
        }

        // Right mouse button - pan
        if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
            if (!camera_.is_panning) {
                camera_.is_panning = true;
                camera_.last_mouse_pos = mouse_pos;
            } else {
                camera_.pan_x += delta.x * 0.5f;
                camera_.pan_y -= delta.y * 0.5f;
                camera_.last_mouse_pos = mouse_pos;
            }
        } else {
            camera_.is_panning = false;
        }

        // Mouse wheel - zoom
        float wheel = io.MouseWheel;
        if (wheel != 0.0f) {
            camera_.zoom *= (1.0f - wheel * 0.1f);
            camera_.zoom = std::clamp(camera_.zoom, 10.0f, 1000.0f);
        }

        // Layer selection on click
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            HandleLayerSelection(mouse_pos);
        }
    } else {
        camera_.is_rotating = false;
        camera_.is_panning = false;
    }
}

void LayerRenderer::HandleKeyboardInput() {
    ImGuiIO& io = ImGui::GetIO();

    // Camera controls
    if (io.KeysDown[ImGuiKey_R]) {
        ResetCamera();
    }

    // Animation controls
    if (io.KeysDown[ImGuiKey_Space]) {
        animation_enabled_ = !animation_enabled_;
    }

    // Layer controls
    if (io.KeysDown[ImGuiKey_UpArrow]) {
        camera_.height_offset += 1.0f;
    }
    if (io.KeysDown[ImGuiKey_DownArrow]) {
        camera_.height_offset -= 1.0f;
    }
}

void LayerRenderer::HandleLayerSelection(ImVec2 mouse_pos) {
    // Convert mouse position to world coordinates
    XMFLOAT3 worldPos = ScreenToWorld(mouse_pos);

    // Find the closest layer to the clicked position
    float minDistance = FLT_MAX;
    size_t selectedLayer = 0;

    for (size_t i = 0; i < layer_batches_.size(); ++i) {
        if (!layer_batches_[i].is_visible) continue;

        // Simple distance check (could be improved with ray casting)
        float distance = fabs(worldPos.z - layer_batches_[i].layer_index * 0.2f); // Assume 0.2mm layer height
        if (distance < minDistance) {
            minDistance = distance;
            selectedLayer = i;
        }
    }

    if (layer_selected_callback_) {
        layer_selected_callback_(selectedLayer);
    }
}

void LayerRenderer::ResetCamera() {
    camera_.rotation_x = 30.0f;
    camera_.rotation_y = 45.0f;
    camera_.zoom = 200.0f;
    camera_.pan_x = 0.0f;
    camera_.pan_y = 0.0f;
    camera_.height_offset = 0.0f;
}

void LayerRenderer::FocusOnLayer(size_t layer_index) {
    if (layer_index < layer_batches_.size()) {
        camera_.height_offset = layer_index * 0.2f; // Assume 0.2mm layer height
        camera_.zoom = 100.0f;
    }
}

void LayerRenderer::ZoomToExtents() {
    if (layer_batches_.empty()) {
        return;
    }

    // Calculate bounding box of all layers
    float minX = FLT_MAX, maxX = -FLT_MAX;
    float minY = FLT_MAX, maxY = -FLT_MAX;
    float minZ = FLT_MAX, maxZ = -FLT_MAX;

    for (const auto& batch : layer_batches_) {
        if (!batch.vertex_buffer) continue;

        // This would need actual vertex data analysis
        // For now, use build volume
        minX = std::min(minX, 0.0f);
        maxX = std::max(maxX, build_volume_.x);
        minY = std::min(minY, 0.0f);
        maxY = std::max(maxY, build_volume_.y);
        minZ = std::min(minZ, 0.0f);
        maxZ = std::max(maxZ, build_volume_.z);
    }

    // Calculate zoom to fit
    float width = maxX - minX;
    float height = maxY - minY;
    float depth = maxZ - minZ;
    float maxDimension = std::max(std::max(width, height), depth);

    camera_.zoom = maxDimension * 1.5f;
    camera_.pan_x = (minX + maxX) / 2.0f;
    camera_.pan_y = (minY + maxY) / 2.0f;
    camera_.height_offset = (minZ + maxZ) / 2.0f;
}

void LayerRenderer::UpdateLayerData(const ::turbo_snail::simulation::LayerSimulation& layer_data) {
    if (layer_data.layer_index >= layer_batches_.size()) {
        layer_batches_.resize(layer_data.layer_index + 1);
    }

    auto& batch = layer_batches_[layer_data.layer_index];
    batch.layer_index = layer_data.layer_index;
    batch.needs_update = true;

    CreateLayerVertexBuffer(batch, layer_data);
    CalculateLayerQuality(batch, layer_data);
}

void LayerRenderer::UpdateAllLayers(const std::vector<::turbo_snail::simulation::LayerSimulation>& layers) {
    layer_batches_.resize(layers.size());
    total_layers_ = layers.size();

    for (const auto& layer : layers) {
        UpdateLayerData(layer);
    }

    visible_start_layer_ = 0;
    visible_end_layer_ = layers.size() - 1;
}

void LayerRenderer::ClearLayerData() {
    CleanupLayerBuffers();
    layer_batches_.clear();
    total_layers_ = 0;
}

void LayerRenderer::SetVisibleLayerRange(size_t start, size_t end) {
    visible_start_layer_ = std::clamp(start, size_t(0), total_layers_ - 1);
    visible_end_layer_ = std::clamp(end, visible_start_layer_, total_layers_ - 1);
}

bool LayerRenderer::CreateLayerVertexBuffer(LayerRenderBatch& batch,
                                           const ::turbo_snail::simulation::LayerSimulation& layer) {
    if (!device_) return false;

    // Release existing buffer
    if (batch.vertex_buffer) {
        batch.vertex_buffer->Release();
        batch.vertex_buffer = nullptr;
    }

    // Create vertices from layer data
    std::vector<LayerVertex> vertices;
    vertices.reserve(layer.path_points.size() * 6); // 6 vertices per segment (box)

    for (size_t i = 0; i < layer.path_points.size() - 1; ++i) {
        const auto& p1 = layer.path_points[i];
        const auto& p2 = layer.path_points[i + 1];

        // Create a box for each segment
        XMFLOAT3 pos1(p1.x, p1.y, p1.z);
        XMFLOAT3 pos2(p2.x, p2.y, p2.z);

        // Simple box vertices (could be improved with proper extrusion geometry)
        float halfWidth = settings_.path_width / 2.0f;
        float height = layer.layer_height;

        // Calculate perpendicular direction
        XMFLOAT3 dir = XMFLOAT3(pos2.x - pos1.x, pos2.y - pos1.y, 0.0f);
        float length = sqrt(dir.x * dir.x + dir.y * dir.y);
        if (length > 0.0f) {
            dir.x /= length;
            dir.y /= length;
        }

        XMFLOAT3 perp(-dir.y, dir.x, 0.0f);

        // Create box vertices
        XMFLOAT3 corners[8] = {
            XMFLOAT3(pos1.x + perp.x * halfWidth, pos1.y + perp.y * halfWidth, pos1.z),
            XMFLOAT3(pos1.x - perp.x * halfWidth, pos1.y - perp.y * halfWidth, pos1.z),
            XMFLOAT3(pos1.x - perp.x * halfWidth, pos1.y - perp.y * halfWidth, pos1.z + height),
            XMFLOAT3(pos1.x + perp.x * halfWidth, pos1.y + perp.y * halfWidth, pos1.z + height),
            XMFLOAT3(pos2.x + perp.x * halfWidth, pos2.y + perp.y * halfWidth, pos2.z),
            XMFLOAT3(pos2.x - perp.x * halfWidth, pos2.y - perp.y * halfWidth, pos2.z),
            XMFLOAT3(pos2.x - perp.x * halfWidth, pos2.y - perp.y * halfWidth, pos2.z + height),
            XMFLOAT3(pos2.x + perp.x * halfWidth, pos2.y + perp.y * halfWidth, pos2.z + height)
        };

        // Add vertices for the segment
        for (int j = 0; j < 8; ++j) {
            LayerVertex vertex;
            vertex.position = corners[j];
            vertex.normal = XMFLOAT3(0.0f, 0.0f, 1.0f);
            vertex.color = XMFLOAT4(settings_.path_color.f[0], settings_.path_color.f[1],
                                   settings_.path_color.f[2], settings_.layer_opacity);
            vertex.uv = XMFLOAT2(0.0f, 0.0f);
            vertex.temperature = layer.avg_temperature;
            vertex.speed = 50.0f; // Default speed
            vertex.quality = layer.quality_score;
            vertex.layer_height = layer.layer_height;
            vertices.push_back(vertex);
        }
    }

    // Create vertex buffer
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.ByteWidth = sizeof(LayerVertex) * vertices.size();
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices.data();

    if (FAILED(device_->CreateBuffer(&vbDesc, &initData, &batch.vertex_buffer))) {
        return false;
    }

    batch.vertex_count = vertices.size();
    batch.needs_update = false;

    return true;
}

void LayerRenderer::CalculateLayerQuality(LayerRenderBatch& batch,
                                        const ::turbo_snail::simulation::LayerSimulation& layer) {
    batch.min_temp = layer.min_temperature;
    batch.max_temp = layer.max_temperature;
    batch.avg_temp = layer.avg_temperature;
    batch.quality_score = layer.quality_score;

    // Update vertex colors based on quality
    if (batch.vertex_buffer) {
        // This would require mapping the buffer and updating colors
        // For now, we'll update the batch color
        UpdateLayerColors(batch, settings_);
    }
}

void LayerRenderer::UpdateLayerColors(LayerRenderBatch& batch, const RenderSettings& settings) {
    switch (settings.mode) {
        case RenderMode::HEATMAP:
            batch.color = CalculateTemperatureColor(batch.avg_temp);
            break;
        case RenderMode::SPEED_MAP:
            batch.color = CalculateSpeedColor(50.0f); // Default speed
            break;
        case RenderMode::SOLID:
        default:
            batch.color = settings.layer_color;
            break;
    }
}

void LayerRenderer::RenderLayers(ID3D11DeviceContext* context) {
    for (auto& batch : layer_batches_) {
        if (!batch.is_visible || !batch.vertex_buffer || batch.vertex_count == 0) {
            continue;
        }

        // Set vertex buffer
        UINT stride = sizeof(LayerVertex);
        UINT offset = 0;
        context->IASetVertexBuffers(0, 1, &batch.vertex_buffer, &stride, &offset);

        // Draw layer
        context->Draw(batch.vertex_count, 0);
    }
}

void LayerRenderer::RenderBuildPlate(ID3D11DeviceContext* context) {
    if (!build_plate_buffer_) {
        // Create build plate geometry
        std::vector<XMFLOAT3> vertices = {
            XMFLOAT3(0, 0, 0),
            XMFLOAT3(build_volume_.x, 0, 0),
            XMFLOAT3(build_volume_.x, build_volume_.y, 0),
            XMFLOAT3(0, build_volume_.y, 0),
            XMFLOAT3(0, 0, -1),
            XMFLOAT3(build_volume_.x, 0, -1),
            XMFLOAT3(build_volume_.x, build_volume_.y, -1),
            XMFLOAT3(0, build_volume_.y, -1)
        };

        std::vector<uint16_t> indices = {
            0, 1, 2, 0, 2, 3, // Top
            4, 5, 6, 4, 6, 7, // Bottom
            0, 1, 5, 0, 5, 4, // Front
            1, 2, 6, 1, 6, 5, // Right
            2, 3, 7, 2, 7, 6, // Back
            3, 0, 4, 3, 4, 7  // Left
        };

        // Create vertex buffer
        D3D11_BUFFER_DESC vbDesc = {};
        vbDesc.Usage = D3D11_USAGE_DEFAULT;
        vbDesc.ByteWidth = sizeof(XMFLOAT3) * vertices.size();
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = vertices.data();

        device_->CreateBuffer(&vbDesc, &initData, &build_plate_buffer_);

        // Create index buffer
        D3D11_BUFFER_DESC ibDesc = {};
        ibDesc.Usage = D3D11_USAGE_DEFAULT;
        ibDesc.ByteWidth = sizeof(uint16_t) * indices.size();
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

        initData.pSysMem = indices.data();
        device_->CreateBuffer(&ibDesc, &initData, nullptr);
    }

    // Draw build plate
    if (build_plate_buffer_) {
        UINT stride = sizeof(XMFLOAT3);
        UINT offset = 0;
        context->IASetVertexBuffers(0, 1, &build_plate_buffer_, &stride, &offset);
        context->Draw(8, 0);
    }
}

void LayerRenderer::RenderGrid(ID3D11DeviceContext* context) {
    if (!grid_buffer_) {
        // Create grid geometry
        std::vector<XMFLOAT3> vertices;
        float gridSize = 10.0f;
        int gridCount = 20;

        for (int i = 0; i <= gridCount; ++i) {
            float pos = i * gridSize;
            vertices.push_back(XMFLOAT3(pos, 0, 0.01f));
            vertices.push_back(XMFLOAT3(pos, build_volume_.y, 0.01f));
            vertices.push_back(XMFLOAT3(0, pos, 0.01f));
            vertices.push_back(XMFLOAT3(build_volume_.x, pos, 0.01f));
        }

        // Create vertex buffer
        D3D11_BUFFER_DESC vbDesc = {};
        vbDesc.Usage = D3D11_USAGE_DEFAULT;
        vbDesc.ByteWidth = sizeof(XMFLOAT3) * vertices.size();
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = vertices.data();

        device_->CreateBuffer(&vbDesc, &initData, &grid_buffer_);
    }

    // Draw grid
    if (grid_buffer_) {
        UINT stride = sizeof(XMFLOAT3);
        UINT offset = 0;
        context->IASetVertexBuffers(0, 1, &grid_buffer_, &stride, &offset);
        context->Draw(84, 0); // 21 lines * 4 vertices per line
    }
}

void LayerRenderer::RenderAxes(ID3D11DeviceContext* context) {
    if (!axes_buffer_) {
        // Create axes geometry
        std::vector<XMFLOAT3> vertices = {
            XMFLOAT3(0, 0, 0), XMFLOAT3(50, 0, 0), // X axis (red)
            XMFLOAT3(0, 0, 0), XMFLOAT3(0, 50, 0), // Y axis (green)
            XMFLOAT3(0, 0, 0), XMFLOAT3(0, 0, 50)  // Z axis (blue)
        };

        // Create vertex buffer
        D3D11_BUFFER_DESC vbDesc = {};
        vbDesc.Usage = D3D11_USAGE_DEFAULT;
        vbDesc.ByteWidth = sizeof(XMFLOAT3) * vertices.size();
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = vertices.data();

        device_->CreateBuffer(&vbDesc, &initData, &axes_buffer_);
    }

    // Draw axes
    if (axes_buffer_) {
        UINT stride = sizeof(XMFLOAT3);
        UINT offset = 0;
        context->IASetVertexBuffers(0, 1, &axes_buffer_, &stride, &offset);
        context->Draw(6, 0);
    }
}

void LayerRenderer::RenderPrintHead(ID3D11DeviceContext* context, const RenderSettings& settings) {
    if (!head_vertex_buffer_) {
        return;
    }

    // Update print head position and color
    XMVECTORF32 headColor = settings.head_color;
    if (current_head_.is_extruding) {
        headColor = XMVECTORF32{1.0f, 0.5f, 0.0f, 1.0f}; // Orange when extruding
    }

    // Update vertex buffer with current position
    // This would require mapping the buffer and updating positions
    // For now, just draw the existing geometry

    UINT stride = sizeof(LayerVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &head_vertex_buffer_, &stride, &offset);
    context->Draw(24, 0); // 24 vertices for a box
}

void LayerRenderer::RenderTrajectory(ID3D11DeviceContext* context) {
    if (head_trajectory_.empty() || !trajectory_buffer_) {
        return;
    }

    // Create trajectory geometry
    std::vector<XMFLOAT3> vertices;
    for (const auto& point : head_trajectory_) {
        vertices.push_back(point.position);
    }

    // Update trajectory buffer
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (SUCCEEDED(context->Map(trajectory_buffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource))) {
        memcpy(mappedResource.pData, vertices.data(), sizeof(XMFLOAT3) * vertices.size());
        context->Unmap(trajectory_buffer_, 0);
    }

    // Draw trajectory
    UINT stride = sizeof(XMFLOAT3);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &trajectory_buffer_, &stride, &offset);
    context->Draw(vertices.size(), 0);
}

void LayerRenderer::RenderQualityOverlay(ID3D11DeviceContext* context) {
    // Render quality indicators as colored overlays on layers
    for (auto& batch : layer_batches_) {
        if (!batch.is_visible || batch.quality_score < 0.8f) {
            continue;
        }

        // This would render quality indicators as transparent overlays
        // Implementation would depend on specific quality visualization requirements
    }
}

void LayerRenderer::UpdatePrintHead(const ::turbo_snail::simulation::PrintHeadState& head_state) {
    current_head_.position = XMFLOAT3(
        static_cast<float>(head_state.position.x),
        static_cast<float>(head_state.position.y),
        static_cast<float>(head_state.position.z)
    );
    current_head_.temperature = static_cast<float>(head_state.temperature);
    current_head_.is_extruding = head_state.is_extruding;
    current_head_.timestamp = std::chrono::steady_clock::now();

    // Add to trajectory
    head_trajectory_.push_back(current_head_);

    // Limit trajectory length
    size_t max_points = static_cast<size_t>(settings_.trajectory_length);
    if (head_trajectory_.size() > max_points) {
        head_trajectory_.erase(head_trajectory_.begin());
    }
}

bool LayerRenderer::CreatePrintHeadGeometry() {
    if (!device_) return false;

    // Create simple box geometry for print head
    std::vector<LayerVertex> vertices;
    float size = settings_.head_size;

    // Box vertices
    XMFLOAT3 corners[8] = {
        XMFLOAT3(-size/2, -size/2, 0),
        XMFLOAT3(size/2, -size/2, 0),
        XMFLOAT3(size/2, size/2, 0),
        XMFLOAT3(-size/2, size/2, 0),
        XMFLOAT3(-size/2, -size/2, size),
        XMFLOAT3(size/2, -size/2, size),
        XMFLOAT3(size/2, size/2, size),
        XMFLOAT3(-size/2, size/2, size)
    };

    for (int i = 0; i < 8; ++i) {
        LayerVertex vertex;
        vertex.position = corners[i];
        vertex.normal = XMFLOAT3(0.0f, 0.0f, 1.0f);
        vertex.color = XMFLOAT4(settings_.head_color.f[0], settings_.head_color.f[1],
                               settings_.head_color.f[2], 1.0f);
        vertex.uv = XMFLOAT2(0.0f, 0.0f);
        vertex.temperature = 200.0f;
        vertex.speed = 0.0f;
        vertex.quality = 1.0f;
        vertex.layer_height = 0.0f;
        vertices.push_back(vertex);
    }

    // Create vertex buffer
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DYNAMIC;
    vbDesc.ByteWidth = sizeof(LayerVertex) * vertices.size();
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices.data();

    if (FAILED(device_->CreateBuffer(&vbDesc, &initData, &head_vertex_buffer_))) {
        return false;
    }

    // Create trajectory buffer
    D3D11_BUFFER_DESC trajDesc = {};
    trajDesc.Usage = D3D11_USAGE_DYNAMIC;
    trajDesc.ByteWidth = sizeof(XMFLOAT3) * 1000; // Max 1000 trajectory points
    trajDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    trajDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(device_->CreateBuffer(&trajDesc, nullptr, &trajectory_buffer_))) {
        return false;
    }

    return true;
}

void LayerRenderer::UpdateAnimation(float dt) {
    animation_time_ += dt * settings_.animation_speed;

    if (settings_.show_layer_buildup) {
        UpdateLayerBuildup(dt);
    }
}

void LayerRenderer::UpdateLayerBuildup(float dt) {
    buildup_height_ += dt * settings_.buildup_speed * 0.2f; // 0.2mm per second at speed 1.0

    // Reset buildup when it exceeds total height
    float totalHeight = total_layers_ * 0.2f;
    if (buildup_height_ > totalHeight) {
        buildup_height_ = 0.0f;
    }
}

XMMATRIX LayerRenderer::CalculateViewMatrix() const {
    XMVECTOR eye = XMVectorSet(camera_.pan_x, camera_.pan_y, camera_.height_offset + camera_.zoom, 1.0f);
    XMVECTOR at = XMVectorSet(camera_.pan_x, camera_.pan_y, camera_.height_offset, 1.0f);
    XMVECTOR up = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);

    // Apply rotations
    XMMATRIX rotationX = XMMatrixRotationX(XMConvertToRadians(camera_.rotation_x));
    XMMATRIX rotationY = XMMatrixRotationY(XMConvertToRadians(camera_.rotation_y));
    XMMATRIX rotation = rotationX * rotationY;

    eye = XMVector3Transform(eye - at, rotation) + at;

    return XMMatrixLookAtLH(eye, at, up);
}

XMMATRIX LayerRenderer::CalculateProjectionMatrix(float aspect_ratio) const {
    return XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspect_ratio, 0.1f, 1000.0f);
}

XMMATRIX LayerRenderer::CalculateWorldMatrix() const {
    return XMMatrixIdentity();
}

ImVec2 LayerRenderer::WorldToScreen(const XMFLOAT3& world_pos) const {
    // This would require the full MVP matrix transformation
    // For now, return a simple approximation
    return ImVec2(world_pos.x, world_pos.y);
}

XMFLOAT3 LayerRenderer::ScreenToWorld(const ImVec2& screen_pos) const {
    // This would require inverse MVP matrix transformation
    // For now, return a simple approximation
    return XMFLOAT3(screen_pos.x, screen_pos.y, 0.0f);
}

bool LayerRenderer::IsPointVisible(const XMFLOAT3& point) const {
    // Simple frustum culling check
    return point.x >= 0 && point.x <= build_volume_.x &&
           point.y >= 0 && point.y <= build_volume_.y &&
           point.z >= 0 && point.z <= build_volume_.z;
}

void LayerRenderer::SetRenderMode(RenderMode mode) {
    settings_.mode = mode;
}

void LayerRenderer::SetHeatmapRange(float min_temp, float max_temp) {
    settings_.heat_min_temp = min_temp;
    settings_.heat_max_temp = max_temp;
}

void LayerRenderer::EnableQualityOverlay(bool enable) {
    settings_.show_quality_overlay = enable;
}

void LayerRenderer::SetLayerOpacity(float opacity) {
    settings_.layer_opacity = std::clamp(opacity, 0.0f, 1.0f);
}

void LayerRenderer::SetAnimationSpeed(float speed) {
    settings_.animation_speed = std::max(0.1f, speed);
}

void LayerRenderer::EnableAnimation(bool enable) {
    animation_enabled_ = enable;
}

void LayerRenderer::SetBuildupAnimation(bool enable, float speed) {
    settings_.show_layer_buildup = enable;
    settings_.buildup_speed = speed;
}

void LayerRenderer::ShowPrintHeadTrajectory(bool show, float length) {
    settings_.show_trajectory = show;
    settings_.trajectory_length = length;
}

void LayerRenderer::EnableGPUAcceleration(bool enable) {
    // GPU acceleration would be implemented here
}

void LayerRenderer::SetMaxVisibleLayers(size_t max_layers) {
    // This would implement layer culling based on distance
}

void LayerRenderer::EnableLayerStreaming(bool enable) {
    // Layer streaming would be implemented here
}

void LayerRenderer::SetPrinterProfile(const config::PrinterProfile& profile) {
    printer_profile_ = profile;
    build_volume_ = XMFLOAT3(
        static_cast<float>(profile.build_volume_x),
        static_cast<float>(profile.build_volume_y),
        static_cast<float>(profile.build_volume_z)
    );
}

void LayerRenderer::SetBuildVolume(float x, float y, float z) {
    build_volume_ = XMFLOAT3(x, y, z);
}

void LayerRenderer::EnableDebugMode(bool enable) {
    debug_mode_ = enable;
}

void LayerRenderer::ShowRenderStatistics(bool show) {
    show_stats_ = show;
}

void LayerRenderer::ExportCurrentView(const std::string& filename) {
    // Export functionality would be implemented here
}

void LayerRenderer::SetLayerSelectedCallback(std::function<void(size_t)> callback) {
    layer_selected_callback_ = callback;
}

void LayerRenderer::SetPointHoveredCallback(std::function<void(const XMFLOAT3&, size_t)> callback) {
    point_hovered_callback_ = callback;
}

size_t LayerRenderer::GetVisibleLayerCount() const {
    size_t count = 0;
    for (const auto& batch : layer_batches_) {
        if (batch.is_visible) {
            count++;
        }
    }
    return count;
}

float LayerRenderer::GetAverageFPS() const {
    float sum = 0.0f;
    for (float fps : fps_history_) {
        sum += fps;
    }
    return sum / 60.0f;
}

// Helper methods
XMVECTORF32 LayerRenderer::InterpolateColor(const XMVECTORF32& color1, const XMVECTORF32& color2, float t) const {
    return XMVECTORF32{
        color1.f[0] + (color2.f[0] - color1.f[0]) * t,
        color1.f[1] + (color2.f[1] - color1.f[1]) * t,
        color1.f[2] + (color2.f[2] - color1.f[2]) * t,
        color1.f[3] + (color2.f[3] - color1.f[3]) * t
    };
}

XMFLOAT4 LayerRenderer::CalculateTemperatureColor(float temperature) const {
    float t = (temperature - settings_.heat_min_temp) / (settings_.heat_max_temp - settings_.heat_min_temp);
    t = std::clamp(t, 0.0f, 1.0f);

    XMVECTORF32 color = InterpolateColor(settings_.heat_cold_color, settings_.heat_hot_color, t);
    return XMFLOAT4(color.f[0], color.f[1], color.f[2], color.f[3]);
}

XMFLOAT4 LayerRenderer::CalculateSpeedColor(float speed) const {
    // Simple speed visualization: blue = slow, red = fast
    float t = std::clamp(speed / 100.0f, 0.0f, 1.0f);
    XMVECTORF32 color = InterpolateColor(XMVECTORF32{0.0f, 0.0f, 1.0f, 1.0f}, XMVECTORF32{1.0f, 0.0f, 0.0f, 1.0f}, t);
    return XMFLOAT4(color.f[0], color.f[1], color.f[2], color.f[3]);
}

XMFLOAT4 LayerRenderer::CalculateQualityColor(float quality) const {
    // Quality visualization: green = good, red = poor
    XMVECTORF32 color = InterpolateColor(settings_.quality_bad_color, settings_.quality_good_color, quality);
    return XMFLOAT4(color.f[0], color.f[1], color.f[2], color.f[3]);
}

float LayerRenderer::CalculateLayerVisibility(size_t layer_index) const {
    if (!IsLayerInRange(layer_index)) {
        return 0.0f;
    }

    // Simple distance-based visibility falloff
    float centerLayer = (visible_start_layer_ + visible_end_layer_) / 2.0f;
    float distance = std::abs(static_cast<float>(layer_index) - centerLayer);
    float maxDistance = (visible_end_layer_ - visible_start_layer_) / 2.0f;

    return std::max(0.0f, 1.0f - (distance / maxDistance) * 0.5f);
}

bool LayerRenderer::IsLayerInRange(size_t layer_index) const {
    return layer_index >= visible_start_layer_ && layer_index <= visible_end_layer_;
}

void LayerRenderer::CullInvisibleLayers() {
    // Mark layers outside visible range as invisible
    for (auto& batch : layer_batches_) {
        batch.is_visible = IsLayerInRange(batch.layer_index);
    }
}

void LayerRenderer::OptimizeVertexBuffers() {
    // This would implement vertex buffer optimization techniques
}

void LayerRenderer::UpdatePerformanceStats(float frame_time) {
    // Update FPS history
    float current_fps = 1000.0f / frame_time;
    fps_history_[fps_index_] = current_fps;
    fps_index_ = (fps_index_ + 1) % 60;

    frame_count_++;
}

void LayerRenderer::ReleaseD3D11Resources() {
    CleanupLayerBuffers();
    CleanupPrintHeadResources();

    // Release shader resources
    if (vertex_shader_) vertex_shader_->Release();
    if (pixel_shader_) pixel_shader_->Release();
    if (input_layout_) input_layout_->Release();
    if (constant_buffer_) constant_buffer_->Release();
    if (rasterizer_state_) rasterizer_state_->Release();
    if (depth_state_) depth_state_->Release();
    if (blend_state_) blend_state_->Release();

    // Release render targets
    if (render_texture_) render_texture_->Release();
    if (render_target_view_) render_target_view_->Release();
    if (depth_texture_) depth_texture_->Release();
    if (depth_stencil_view_) depth_stencil_view_->Release();
    if (shader_resource_view_) shader_resource_view_->Release();

    // Release geometry buffers
    if (build_plate_buffer_) build_plate_buffer_->Release();
    if (grid_buffer_) grid_buffer_->Release();
    if (axes_buffer_) axes_buffer_->Release();
}

void LayerRenderer::CleanupLayerBuffers() {
    for (auto& batch : layer_batches_) {
        if (batch.vertex_buffer) {
            batch.vertex_buffer->Release();
            batch.vertex_buffer = nullptr;
        }
        if (batch.index_buffer) {
            batch.index_buffer->Release();
            batch.index_buffer = nullptr;
        }
    }
}

void LayerRenderer::CleanupPrintHeadResources() {
    if (head_vertex_buffer_) {
        head_vertex_buffer_->Release();
        head_vertex_buffer_ = nullptr;
    }
    if (trajectory_buffer_) {
        trajectory_buffer_->Release();
        trajectory_buffer_ = nullptr;
    }
}

} // namespace simulation
} // namespace ui
} // namespace turbo_snail