/**
 * @file turbo_snail_working.cpp
 * @brief Working TurboSnail application with functional 3D rendering
 *
 * This version combines the working D3D11 renderer with model loading functionality
 */

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <tchar.h>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <commdlg.h>
#include <fstream>
#include <sstream>

// Forward declarations
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// 3D Model data structures
struct Triangle {
    float v1[3], v2[3], v3[3];
    float n1[3], n2[3], n3[3];
};

struct Model3D {
    std::vector<Triangle> triangles;
    float bounds_min[3];
    float bounds_max[3];
    float volume;
    int triangle_count;

    Model3D() : volume(0.0f), triangle_count(0) {
        bounds_min[0] = bounds_min[1] = bounds_min[2] = FLT_MAX;
        bounds_max[0] = bounds_max[1] = bounds_max[2] = -FLT_MAX;
    }
};

// Global variables
static HWND g_hwnd = nullptr;
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static Model3D* g_current_model = nullptr;
static bool g_model_loaded = false;

// D3D11 resources for 3D rendering
static ID3D11Buffer* g_vertexBuffer = nullptr;
static ID3D11Buffer* g_indexBuffer = nullptr;
static ID3D11VertexShader* g_vertexShader = nullptr;
static ID3D11PixelShader* g_pixelShader = nullptr;
static ID3D11InputLayout* g_inputLayout = nullptr;
static ID3D11Buffer* g_constantBuffer = nullptr;
static ID3D11RasterizerState* g_rasterizerState = nullptr;
static ID3D11DepthStencilView* g_depthStencilView = nullptr;
static ID3D11Texture2D* g_depthStencilBuffer = nullptr;

struct Vertex {
    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT3 normal;
    DirectX::XMFLOAT4 color;
};

struct ConstantBuffer {
    DirectX::XMMATRIX world;
    DirectX::XMMATRIX view;
    DirectX::XMMATRIX projection;
    DirectX::XMFLOAT3 lightDir;
    float padding;
};

// Function declarations
bool InitDeviceD3D(HWND hWnd);
void CreateRenderTarget();
void CleanupRenderTarget();
void CleanupDeviceD3D();
bool LoadSTLModel(const std::string& filename);
void CreateD3D11Resources();
void Render3DModel();
void Render();

// Vertex shader
const char* vsSource = R"(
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
};

PS_INPUT main(VS_INPUT input)
{
    PS_INPUT output;
    output.pos = mul(float4(input.pos, 1.0f), world);
    output.pos = mul(output.pos, view);
    output.pos = mul(output.pos, projection);
    output.normal = mul(input.normal, (float3x3)world);
    output.color = input.color;
    return output;
}
)";

// Pixel shader
const char* psSource = R"(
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
};

float4 main(PS_INPUT input) : SV_TARGET
{
    float3 normal = normalize(input.normal);
    float3 light = normalize(-light_dir);
    float diffuse = max(dot(normal, light), 0.2f);
    return float4(input.color.rgb * diffuse, input.color.a);
}
)";

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}

bool InitDeviceD3D(HWND hWnd) {
    // Setup swap chain
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    CreateD3D11Resources();
    return true;
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CreateD3D11Resources() {
    // Create shaders
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    HRESULT hr = D3DCompile(vsSource, strlen(vsSource), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &errorBlob);
    if (FAILED(hr)) {
        std::cout << "Failed to compile vertex shader" << std::endl;
        return;
    }

    hr = D3DCompile(psSource, strlen(psSource), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &errorBlob);
    if (FAILED(hr)) {
        std::cout << "Failed to compile pixel shader" << std::endl;
        return;
    }

    g_pd3dDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_vertexShader);
    g_pd3dDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_pixelShader);

    // Create input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };
    g_pd3dDevice->CreateInputLayout(layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_inputLayout);

    vsBlob->Release();
    psBlob->Release();

    // Create constant buffer
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.ByteWidth = sizeof(ConstantBuffer);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    g_pd3dDevice->CreateBuffer(&cbDesc, nullptr, &g_constantBuffer);

    // Create rasterizer state
    D3D11_RASTERIZER_DESC rsDesc = {};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.FrontCounterClockwise = TRUE;
    g_pd3dDevice->CreateRasterizerState(&rsDesc, &g_rasterizerState);

    // Create depth buffer
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = 800;
    depthDesc.Height = 600;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D32_FLOAT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    g_pd3dDevice->CreateTexture2D(&depthDesc, nullptr, &g_depthStencilBuffer);
    g_pd3dDevice->CreateDepthStencilView(g_depthStencilBuffer, nullptr, &g_depthStencilView);
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

bool LoadSTLModel(const std::string& filename) {
    std::cout << "Attempting to load STL file: " << filename << std::endl;
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cout << "Failed to open file: " << filename << std::endl;
        return false;
    }

    // Read STL header
    char header[80];
    file.read(header, 80);

    // Read triangle count
    uint32_t num_triangles;
    file.read(reinterpret_cast<char*>(&num_triangles), sizeof(num_triangles));

    std::cout << "Loading STL with " << num_triangles << " triangles" << std::endl;

    Model3D* model = new Model3D();
    model->triangles.reserve(num_triangles);

    for (uint32_t i = 0; i < num_triangles; i++) {
        Triangle tri;

        // Read normal (unused, we calculate our own)
        float normal[3];
        file.read(reinterpret_cast<char*>(normal), sizeof(normal));

        // Read vertices
        file.read(reinterpret_cast<char*>(tri.v1), sizeof(tri.v1));
        file.read(reinterpret_cast<char*>(tri.v2), sizeof(tri.v2));
        file.read(reinterpret_cast<char*>(tri.v3), sizeof(tri.v3));

        // Update bounds
        for (int j = 0; j < 3; j++) {
            model->bounds_min[j] = std::min(model->bounds_min[j], std::min({tri.v1[j], tri.v2[j], tri.v3[j]}));
            model->bounds_max[j] = std::max(model->bounds_max[j], std::max({tri.v1[j], tri.v2[j], tri.v3[j]}));
        }

        model->triangles.push_back(tri);

        // Skip attribute byte count
        uint16_t attr;
        file.read(reinterpret_cast<char*>(&attr), sizeof(attr));
    }

    model->triangle_count = num_triangles;

    // Calculate volume
    float dx = model->bounds_max[0] - model->bounds_min[0];
    float dy = model->bounds_max[1] - model->bounds_min[1];
    float dz = model->bounds_max[2] - model->bounds_min[2];
    model->volume = dx * dy * dz;

    if (g_current_model) {
        delete g_current_model;
    }
    g_current_model = model;
    g_model_loaded = true;

    std::cout << "Model loaded successfully!" << std::endl;
    std::cout << "Triangles: " << model->triangle_count << std::endl;
    std::cout << "Bounds: [" << model->bounds_min[0] << ", " << model->bounds_min[1] << ", " << model->bounds_min[2] << "] to ["
              << model->bounds_max[0] << ", " << model->bounds_max[1] << ", " << model->bounds_max[2] << "]" << std::endl;
    std::cout << "Volume: " << model->volume << std::endl;

    return true;
}

void Render3DModel() {
    // Always render print bed grid
    static float gridRotation = 0.0f;
    gridRotation += 0.005f;

    // Create wireframe grid vertices for print bed (200x200mm)
    std::vector<Vertex> gridVertices;
    std::vector<UINT> gridIndices;

    const float bedSize = 100.0f; // 100mm = 10cm half-size
    const int gridLines = 21;     // Grid lines every 10mm
    const float gridStep = 10.0f; // 10mm grid spacing

    // Grid color (blue)
    DirectX::XMFLOAT4 gridColor(0.2f, 0.5f, 1.0f, 1.0f);

    // Generate grid lines
    for (int i = 0; i < gridLines; i++) {
        float pos = -bedSize + i * gridStep;

        // X-axis lines
        gridVertices.push_back({{-bedSize, pos, 0}, {0, 0, 1}, gridColor});
        gridVertices.push_back({{bedSize, pos, 0}, {0, 0, 1}, gridColor});

        // Y-axis lines
        gridVertices.push_back({{pos, -bedSize, 0}, {0, 0, 1}, gridColor});
        gridVertices.push_back({{pos, bedSize, 0}, {0, 0, 1}, gridColor});

        // Add indices for line segments
        UINT baseIndex = gridVertices.size() - 4;
        gridIndices.push_back(baseIndex);
        gridIndices.push_back(baseIndex + 1);
        gridIndices.push_back(baseIndex + 2);
        gridIndices.push_back(baseIndex + 3);
    }

    // Create grid vertex buffer
    ID3D11Buffer* gridVertexBuffer = nullptr;
    D3D11_BUFFER_DESC gridVbDesc = {};
    gridVbDesc.Usage = D3D11_USAGE_DEFAULT;
    gridVbDesc.ByteWidth = gridVertices.size() * sizeof(Vertex);
    gridVbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA gridVbData = {};
    gridVbData.pSysMem = gridVertices.data();
    g_pd3dDevice->CreateBuffer(&gridVbDesc, &gridVbData, &gridVertexBuffer);

    // Create grid index buffer
    ID3D11Buffer* gridIndexBuffer = nullptr;
    D3D11_BUFFER_DESC gridIbDesc = {};
    gridIbDesc.Usage = D3D11_USAGE_DEFAULT;
    gridIbDesc.ByteWidth = gridIndices.size() * sizeof(UINT);
    gridIbDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA gridIbData = {};
    gridIbData.pSysMem = gridIndices.data();
    g_pd3dDevice->CreateBuffer(&gridIbDesc, &gridIbData, &gridIndexBuffer);

    // Render grid with wireframe rasterizer
    D3D11_RASTERIZER_DESC wireframeDesc = {};
    wireframeDesc.FillMode = D3D11_FILL_WIREFRAME;
    wireframeDesc.CullMode = D3D11_CULL_NONE;
    wireframeDesc.FrontCounterClockwise = TRUE;
    ID3D11RasterizerState* wireframeState = nullptr;
    g_pd3dDevice->CreateRasterizerState(&wireframeDesc, &wireframeState);

    // Set up pipeline for grid
    g_pd3dDeviceContext->IASetInputLayout(g_inputLayout);
    g_pd3dDeviceContext->VSSetShader(g_vertexShader, nullptr, 0);
    g_pd3dDeviceContext->PSSetShader(g_pixelShader, nullptr, 0);
    g_pd3dDeviceContext->RSSetState(wireframeState);

    // Set grid buffers
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    g_pd3dDeviceContext->IASetVertexBuffers(0, 1, &gridVertexBuffer, &stride, &offset);
    g_pd3dDeviceContext->IASetIndexBuffer(gridIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    g_pd3dDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

    // Update constant buffer for grid
    ConstantBuffer cb = {};
    cb.world = DirectX::XMMatrixRotationY(gridRotation) * DirectX::XMMatrixTranslation(0, 0, -1);
    cb.view = DirectX::XMMatrixLookAtLH(DirectX::XMVectorSet(150, 100, -200, 1), DirectX::XMVectorSet(0, 0, 0, 1), DirectX::XMVectorSet(0, 0, 1, 1));
    cb.projection = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, 1000.0f / 700.0f, 1.0f, 1000.0f);
    cb.lightDir = DirectX::XMFLOAT3(0.5f, -0.5f, -0.5f);

    D3D11_MAPPED_SUBRESOURCE mapped;
    g_pd3dDeviceContext->Map(g_constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, &cb, sizeof(cb));
    g_pd3dDeviceContext->Unmap(g_constantBuffer, 0);
    g_pd3dDeviceContext->VSSetConstantBuffers(0, 1, &g_constantBuffer);

    // Draw grid
    g_pd3dDeviceContext->DrawIndexed(gridIndices.size(), 0, 0);

    // Clean up grid resources
    gridVertexBuffer->Release();
    gridIndexBuffer->Release();
    wireframeState->Release();

    // Restore solid rasterizer for model
    g_pd3dDeviceContext->RSSetState(g_rasterizerState);

    // Render 3D model if loaded
    if (!g_model_loaded || !g_current_model) {
        // Show a simple default model on the print bed
        static float rotation = 0.0f;
        rotation += 0.02f;

        // Create a small red cube as default model
        Vertex vertices[] = {
            // Front face
            { {-10, -10,  0}, { 0,  0,  1}, {1, 0, 0, 1} },
            { { 10, -10,  0}, { 0,  0,  1}, {1, 0, 0, 1} },
            { { 10,  10,  0}, { 0,  0,  1}, {1, 0, 0, 1} },
            { {-10,  10,  0}, { 0,  0,  1}, {1, 0, 0, 1} },
            // Back face
            { {-10, -10,  20}, { 0,  0, -1}, {1, 0, 0, 1} },
            { {-10,  10,  20}, { 0,  0, -1}, {1, 0, 0, 1} },
            { { 10,  10,  20}, { 0,  0, -1}, {1, 0, 0, 1} },
            { { 10, -10,  20}, { 0,  0, -1}, {1, 0, 0, 1} }
        };

        UINT indices[] = {
            0, 1, 2, 0, 2, 3,    // front
            4, 5, 6, 4, 6, 7,    // back
            0, 4, 7, 0, 7, 1,    // bottom
            2, 3, 5, 2, 5, 6,    // top
            0, 3, 5, 0, 5, 4,    // left
            1, 7, 6, 1, 6, 2     // right
        };

        // Create vertex buffer
        if (g_vertexBuffer) g_vertexBuffer->Release();
        D3D11_BUFFER_DESC vbDesc = {};
        vbDesc.Usage = D3D11_USAGE_DEFAULT;
        vbDesc.ByteWidth = sizeof(vertices);
        vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA vbData = {};
        vbData.pSysMem = vertices;
        g_pd3dDevice->CreateBuffer(&vbDesc, &vbData, &g_vertexBuffer);

        // Create index buffer
        if (g_indexBuffer) g_indexBuffer->Release();
        D3D11_BUFFER_DESC ibDesc = {};
        ibDesc.Usage = D3D11_USAGE_DEFAULT;
        ibDesc.ByteWidth = sizeof(indices);
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA ibData = {};
        ibData.pSysMem = indices;
        g_pd3dDevice->CreateBuffer(&ibDesc, &ibData, &g_indexBuffer);

        // Set up pipeline
        g_pd3dDeviceContext->IASetInputLayout(g_inputLayout);
        g_pd3dDeviceContext->VSSetShader(g_vertexShader, nullptr, 0);
        g_pd3dDeviceContext->PSSetShader(g_pixelShader, nullptr, 0);
        g_pd3dDeviceContext->RSSetState(g_rasterizerState);

        // Set buffers
        UINT stride = sizeof(Vertex);
        UINT offset = 0;
        g_pd3dDeviceContext->IASetVertexBuffers(0, 1, &g_vertexBuffer, &stride, &offset);
        g_pd3dDeviceContext->IASetIndexBuffer(g_indexBuffer, DXGI_FORMAT_R32_UINT, 0);
        g_pd3dDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // Update constant buffer
        cb.world = DirectX::XMMatrixRotationY(rotation) * DirectX::XMMatrixTranslation(0, 0, 10);
        cb.view = DirectX::XMMatrixLookAtLH(DirectX::XMVectorSet(150, 100, -200, 1), DirectX::XMVectorSet(0, 0, 10, 1), DirectX::XMVectorSet(0, 0, 1, 1));
        cb.projection = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, 1000.0f / 700.0f, 1.0f, 1000.0f);
        cb.lightDir = DirectX::XMFLOAT3(0.5f, -0.5f, -0.5f);

        g_pd3dDeviceContext->Map(g_constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
        memcpy(mapped.pData, &cb, sizeof(cb));
        g_pd3dDeviceContext->Unmap(g_constantBuffer, 0);
        g_pd3dDeviceContext->VSSetConstantBuffers(0, 1, &g_constantBuffer);

        // Draw default cube
        g_pd3dDeviceContext->DrawIndexed(36, 0, 0);
        return;
    }

    // Create vertex and index buffers from model
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    for (const auto& tri : g_current_model->triangles) {
        Vertex v1, v2, v3;

        // Set positions
        v1.pos = DirectX::XMFLOAT3(tri.v1[0], tri.v1[1], tri.v1[2]);
        v2.pos = DirectX::XMFLOAT3(tri.v2[0], tri.v2[1], tri.v2[2]);
        v3.pos = DirectX::XMFLOAT3(tri.v3[0], tri.v3[1], tri.v3[2]);

        // Calculate normal
        DirectX::XMVECTOR e1 = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&v2.pos), DirectX::XMLoadFloat3(&v1.pos));
        DirectX::XMVECTOR e2 = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&v3.pos), DirectX::XMLoadFloat3(&v1.pos));
        DirectX::XMVECTOR normal = DirectX::XMVector3Cross(e1, e2);
        normal = DirectX::XMVector3Normalize(normal);
        DirectX::XMStoreFloat3(&v1.normal, normal);
        DirectX::XMStoreFloat3(&v2.normal, normal);
        DirectX::XMStoreFloat3(&v3.normal, normal);

        // Set color (red filament)
        v1.color = v2.color = v3.color = DirectX::XMFLOAT4(0.8f, 0.2f, 0.2f, 1.0f);

        vertices.push_back(v1);
        vertices.push_back(v2);
        vertices.push_back(v3);

        uint32_t base_index = indices.size();
        indices.push_back(base_index);
        indices.push_back(base_index + 1);
        indices.push_back(base_index + 2);
    }

    // Create vertex buffer
    if (g_vertexBuffer) g_vertexBuffer->Release();
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.ByteWidth = vertices.size() * sizeof(Vertex);
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vbData = {};
    vbData.pSysMem = vertices.data();
    g_pd3dDevice->CreateBuffer(&vbDesc, &vbData, &g_vertexBuffer);

    // Create index buffer
    if (g_indexBuffer) g_indexBuffer->Release();
    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.ByteWidth = indices.size() * sizeof(uint32_t);
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = indices.data();
    g_pd3dDevice->CreateBuffer(&ibDesc, &ibData, &g_indexBuffer);

    // Set up pipeline
    g_pd3dDeviceContext->IASetInputLayout(g_inputLayout);
    g_pd3dDeviceContext->VSSetShader(g_vertexShader, nullptr, 0);
    g_pd3dDeviceContext->PSSetShader(g_pixelShader, nullptr, 0);
    g_pd3dDeviceContext->RSSetState(g_rasterizerState);

    // Set buffers
    stride = sizeof(Vertex);
    offset = 0;
    g_pd3dDeviceContext->IASetVertexBuffers(0, 1, &g_vertexBuffer, &stride, &offset);
    g_pd3dDeviceContext->IASetIndexBuffer(g_indexBuffer, DXGI_FORMAT_R32_UINT, 0);
    g_pd3dDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Update constant buffer
    cb = {};
    static float rotation = 0.0f;
    rotation += 0.01f;

    cb.world = DirectX::XMMatrixRotationY(rotation) * DirectX::XMMatrixRotationX(rotation * 0.7f);
    cb.view = DirectX::XMMatrixLookAtLH(DirectX::XMVectorSet(0, 0, -200, 1), DirectX::XMVectorSet(0, 0, 0, 1), DirectX::XMVectorSet(0, 1, 0, 1));
    cb.projection = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, 1280.0f / 800.0f, 0.1f, 1000.0f);
    cb.lightDir = DirectX::XMFLOAT3(0.5f, -0.5f, -0.5f);

    // Reuse mapped variable from earlier
    g_pd3dDeviceContext->Map(g_constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, &cb, sizeof(cb));
    g_pd3dDeviceContext->Unmap(g_constantBuffer, 0);
    g_pd3dDeviceContext->VSSetConstantBuffers(0, 1, &g_constantBuffer);

    // Draw
    g_pd3dDeviceContext->DrawIndexed(indices.size(), 0, 0);
}

void Render() {
    // Clear buffers
    float clearColor[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
    g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clearColor);
    g_pd3dDeviceContext->ClearDepthStencilView(g_depthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // Set render targets
    g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, g_depthStencilView);

    // Set viewport for FULL WINDOW 3D rendering
    D3D11_VIEWPORT viewport3D = { 0.0f, 0.0f, 1280.0f, 800.0f, 0.0f, 1.0f };
    g_pd3dDeviceContext->RSSetViewports(1, &viewport3D);

    // Render 3D model to the ENTIRE window
    Render3DModel();

    // Now render ImGui on TOP
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // Side panel only (no 3D viewport area)
    ImGui::SetNextWindowPos(ImVec2(1000, 0));
    ImGui::BeginChild("SidePanel", ImVec2(280, 800), true);

    if (ImGui::Button("Load STL File")) {
        OPENFILENAME ofn;
        wchar_t szFile[260] = { 0 };
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = g_hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = L"STL Files\0*.stl\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFileTitle = NULL;
        ofn.nMaxFileTitle = 0;
        ofn.lpstrInitialDir = NULL;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

        if (GetOpenFileName(&ofn) == TRUE) {
            std::wstring ws(ofn.lpstrFile);
            std::string filename(ws.begin(), ws.end());
            LoadSTLModel(filename);
        }
    }

    if (g_model_loaded && g_current_model) {
        ImGui::Text("Model Information:");
        ImGui::Text("Triangles: %d", g_current_model->triangle_count);
        ImGui::Text("Volume: %.2f", g_current_model->volume);
        ImGui::Text("Min X: %.2f", g_current_model->bounds_min[0]);
        ImGui::Text("Max X: %.2f", g_current_model->bounds_max[0]);
        ImGui::Text("Min Y: %.2f", g_current_model->bounds_min[1]);
        ImGui::Text("Max Y: %.2f", g_current_model->bounds_max[1]);
        ImGui::Text("Min Z: %.2f", g_current_model->bounds_min[2]);
        ImGui::Text("Max Z: %.2f", g_current_model->bounds_max[2]);
    }

    ImGui::EndChild();

    // Render ImGui overlay
    ImGui::Render();
    g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    g_pSwapChain->Present(1, 0);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Debug console
    AllocConsole();
    freopen("CONOUT$", "w", stdout);
    std::cout << "Starting TurboSnail 3D Viewer..." << std::endl;

    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("TurboSnail"), NULL };
    RegisterClassEx(&wc);

    // Create window
    g_hwnd = CreateWindow(wc.lpszClassName, _T("TurboSnail 3D Viewer"), WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, NULL, NULL, wc.hInstance, NULL);
    if (!g_hwnd) {
        std::cout << "Failed to create window: " << GetLastError() << std::endl;
        return 1;
    }

    // Initialize D3D
    if (!InitDeviceD3D(g_hwnd)) {
        CleanupDeviceD3D();
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Show window
    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);

    std::cout << "Application started successfully!" << std::endl;
    std::cout << "Click 'Load STL File' to load a 3D model" << std::endl;

    // Main loop
    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        Render();
    }

    // Cleanup
    if (g_current_model) {
        delete g_current_model;
        g_current_model = nullptr;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(g_hwnd);
    UnregisterClass(wc.lpszClassName, wc.hInstance);

    return 0;
}