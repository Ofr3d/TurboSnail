// Minimal D3D11 3D Renderer Implementation
// Clean, simple, working 3D rendering

#include "minimal_renderer3d.hpp"
#include <d3dcompiler.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace turbo_snail {
namespace gui {

MinimalRenderer3D::MinimalRenderer3D() = default;
MinimalRenderer3D::~MinimalRenderer3D() { Cleanup(); }

bool MinimalRenderer3D::Initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context) {
    device = d3d_device;
    context = d3d_context;

    // Compile shaders
    ID3DBlob* vs_blob = nullptr;
    ID3DBlob* ps_blob = nullptr;
    ID3DBlob* error_blob = nullptr;

    HRESULT hr = D3DCompile(
        vertex_shader_source, strlen(vertex_shader_source),
        nullptr, nullptr, nullptr, "main", "vs_4_0",
        0, 0, &vs_blob, &error_blob
    );

    if (FAILED(hr)) {
        if (error_blob) {
            error_blob->Release();
        }
        return false;
    }

    hr = D3DCompile(
        pixel_shader_source, strlen(pixel_shader_source),
        nullptr, nullptr, nullptr, "main", "ps_4_0",
        0, 0, &ps_blob, &error_blob
    );

    if (FAILED(hr)) {
        if (error_blob) {
            error_blob->Release();
        }
        vs_blob->Release();
        return false;
    }

    // Create shaders
    device->CreateVertexShader(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), nullptr, &vertex_shader);
    device->CreatePixelShader(ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(), nullptr, &pixel_shader);

    // Define input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    device->CreateInputLayout(layout, 3, vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), &input_layout);

    // Create constant buffer
    D3D11_BUFFER_DESC cb_desc = {};
    cb_desc.Usage = D3D11_USAGE_DYNAMIC;
    cb_desc.ByteWidth = sizeof(DirectX::XMMATRIX) * 3 + sizeof(DirectX::XMFLOAT3) + sizeof(float);
    cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device->CreateBuffer(&cb_desc, nullptr, &constant_buffer);

    // Create rasterizer state
    D3D11_RASTERIZER_DESC rs_desc = {};
    rs_desc.FillMode = D3D11_FILL_SOLID;
    rs_desc.CullMode = D3D11_CULL_BACK;
    rs_desc.FrontCounterClockwise = TRUE;
    device->CreateRasterizerState(&rs_desc, &rasterizer_state);

    vs_blob->Release();
    ps_blob->Release();

    // Create test cube
    CreateTestCube();

    return true;
}

void MinimalRenderer3D::CreateTestCube() {
    // Cube vertices with position, normal, and color
    SimpleVertex vertices[] = {
        // Front face (red)
        { {-1, -1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { { 1, -1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { { 1,  1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { {-1,  1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },

        // Back face (green)
        { {-1, -1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { {-1,  1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { { 1,  1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { { 1, -1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },

        // Top face (blue)
        { {-1,  1, -1}, { 0,  1,  0}, {0, 0, 1, 1} },
        { {-1,  1,  1}, { 0,  1,  0}, {0, 0, 1, 1} },
        { { 1,  1,  1}, { 0,  1,  0}, {0, 0, 1, 1} },
        { { 1,  1, -1}, { 0,  1,  0}, {0, 0, 1, 1} },

        // Bottom face (yellow)
        { {-1, -1, -1}, { 0, -1,  0}, {1, 1, 0, 1} },
        { { 1, -1, -1}, { 0, -1,  0}, {1, 1, 0, 1} },
        { { 1, -1,  1}, { 0, -1,  0}, {1, 1, 0, 1} },
        { {-1, -1,  1}, { 0, -1,  0}, {1, 1, 0, 1} },

        // Right face (magenta)
        { { 1, -1, -1}, { 1,  0,  0}, {1, 0, 1, 1} },
        { { 1,  1, -1}, { 1,  0,  0}, {1, 0, 1, 1} },
        { { 1,  1,  1}, { 1,  0,  0}, {1, 0, 1, 1} },
        { { 1, -1,  1}, { 1,  0,  0}, {1, 0, 1, 1} },

        // Left face (cyan)
        { {-1, -1, -1}, {-1,  0,  0}, {0, 1, 1, 1} },
        { {-1, -1,  1}, {-1,  0,  0}, {0, 1, 1, 1} },
        { {-1,  1,  1}, {-1,  0,  0}, {0, 1, 1, 1} },
        { {-1,  1, -1}, {-1,  0,  0}, {0, 1, 1, 1} }
    };

    // Cube indices
    UINT indices[] = {
        0,  1,  2,    0,  2,  3,    // front
        4,  5,  6,    4,  6,  7,    // back
        8,  9,  10,   8,  10, 11,   // top
        12, 13, 14,   12, 14, 15,   // bottom
        16, 17, 18,   16, 18, 19,   // right
        20, 21, 22,   20, 22, 23    // left
    };

    // Create vertex buffer
    D3D11_BUFFER_DESC vb_desc = {};
    vb_desc.Usage = D3D11_USAGE_DEFAULT;
    vb_desc.ByteWidth = sizeof(vertices);
    vb_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vb_data = {};
    vb_data.pSysMem = vertices;
    device->CreateBuffer(&vb_desc, &vb_data, &vertex_buffer);

    // Create index buffer
    D3D11_BUFFER_DESC ib_desc = {};
    ib_desc.Usage = D3D11_USAGE_DEFAULT;
    ib_desc.ByteWidth = sizeof(indices);
    ib_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ib_data = {};
    ib_data.pSysMem = indices;
    device->CreateBuffer(&ib_desc, &ib_data, &index_buffer);

    vertex_count = 24;
    index_count = 36;
    has_mesh = true;
}

void MinimalRenderer3D::Render(ImVec2 viewport_size) {
    if (!has_mesh || !device || !context) return;

    // Create depth buffer if needed
    if (!depth_view || !depth_texture) {
        D3D11_TEXTURE2D_DESC depth_desc = {};
        depth_desc.Width = (UINT)viewport_size.x;
        depth_desc.Height = (UINT)viewport_size.y;
        depth_desc.MipLevels = 1;
        depth_desc.ArraySize = 1;
        depth_desc.Format = DXGI_FORMAT_D32_FLOAT;
        depth_desc.SampleDesc.Count = 1;
        depth_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

        device->CreateTexture2D(&depth_desc, nullptr, &depth_texture);
        device->CreateDepthStencilView(depth_texture, nullptr, &depth_view);

        D3D11_DEPTH_STENCIL_DESC ds_desc = {};
        ds_desc.DepthEnable = TRUE;
        ds_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        ds_desc.DepthFunc = D3D11_COMPARISON_LESS;
        device->CreateDepthStencilState(&ds_desc, &depth_state);
    }

    // Set viewport
    D3D11_VIEWPORT viewport = {};
    viewport.Width = viewport_size.x;
    viewport.Height = viewport_size.y;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context->RSSetViewports(1, &viewport);

    // Set render targets (use ImGui's render target)
    ID3D11RenderTargetView* rtv = nullptr;
    context->OMGetRenderTargets(1, &rtv, nullptr);
    context->OMSetRenderTargets(1, &rtv, depth_view);

    // Clear depth buffer
    context->ClearDepthStencilView(depth_view, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // Set pipeline state
    context->IASetInputLayout(input_layout);
    context->VSSetShader(vertex_shader, nullptr, 0);
    context->PSSetShader(pixel_shader, nullptr, 0);
    context->RSSetState(rasterizer_state);
    context->OMSetDepthStencilState(depth_state, 1);

    // Set vertex and index buffers
    UINT stride = sizeof(SimpleVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &vertex_buffer, &stride, &offset);
    context->IASetIndexBuffer(index_buffer, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Update constant buffer
    struct ConstantBuffer {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
        DirectX::XMFLOAT3 light_dir;
        float padding;
    };

    ConstantBuffer cb = {};

    // World matrix (rotation)
    DirectX::XMMATRIX world = DirectX::XMMatrixIdentity();
    world = DirectX::XMMatrixRotationX(camera_rotation_x);
    world = DirectX::XMMatrixRotationY(camera_rotation_y) * world;

    // View matrix (camera)
    DirectX::XMVECTOR eye = DirectX::XMVectorSet(0, 0, -camera_distance, 1);
    DirectX::XMVECTOR at = DirectX::XMVectorSet(0, 0, 0, 1);
    DirectX::XMVECTOR up = DirectX::XMVectorSet(0, 1, 0, 1);
    cb.view = DirectX::XMMatrixLookAtLH(eye, at, up);

    // Projection matrix
    float aspect = viewport_size.x / viewport_size.y;
    cb.projection = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, aspect, 0.1f, 100.0f);

    // Light direction
    cb.light_dir = DirectX::XMFLOAT3(0.5f, -0.5f, -0.5f);

    // Update constant buffer
    D3D11_MAPPED_SUBRESOURCE mapped;
    context->Map(constant_buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, &cb, sizeof(cb));
    context->Unmap(constant_buffer, 0);
    context->VSSetConstantBuffers(0, 1, &constant_buffer);

    // Draw
    context->DrawIndexed(index_count, 0, 0);

    // Cleanup
    if (rtv) rtv->Release();
}

void MinimalRenderer3D::HandleMouseInput(ImVec2 viewport_size, ImVec2 mouse_pos) {
    static ImVec2 last_pos = mouse_pos;
    static bool is_dragging = false;

    if (ImGui::IsMouseClicked(0)) {
        is_dragging = true;
        last_pos = mouse_pos;
    }
    else if (ImGui::IsMouseReleased(0)) {
        is_dragging = false;
    }

    if (is_dragging && ImGui::IsMouseDown(0)) {
        float dx = mouse_pos.x - last_pos.x;
        float dy = mouse_pos.y - last_pos.y;

        camera_rotation_y += dx * 0.01f;
        camera_rotation_x += dy * 0.01f;

        last_pos = mouse_pos;
    }

    // Zoom with mouse wheel
    float wheel = ImGui::GetIO().MouseWheel;
    if (wheel != 0.0f) {
        camera_distance -= wheel * 0.5f;
        camera_distance = std::max(2.0f, std::min(20.0f, camera_distance));
    }
}

void MinimalRenderer3D::ResetCamera() {
    camera_distance = 5.0f;
    camera_rotation_x = 0.3f;
    camera_rotation_y = 0.5f;
}

void MinimalRenderer3D::Cleanup() {
    if (vertex_buffer) vertex_buffer->Release();
    if (index_buffer) index_buffer->Release();
    if (constant_buffer) constant_buffer->Release();
    if (vertex_shader) vertex_shader->Release();
    if (pixel_shader) pixel_shader->Release();
    if (input_layout) input_layout->Release();
    if (rasterizer_state) rasterizer_state->Release();
    if (depth_state) depth_state->Release();
    if (depth_view) depth_view->Release();
    if (depth_texture) depth_texture->Release();
}

} // namespace gui
} // namespace turbo_snail