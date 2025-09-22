// Ultra-simple direct D3D11 test - no ImGui complications
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <iostream>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

// Global variables
HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapChain = nullptr;
ID3D11RenderTargetView* g_renderTargetView = nullptr;
ID3D11DepthStencilView* g_depthStencilView = nullptr;
ID3D11Buffer* g_vertexBuffer = nullptr;
ID3D11Buffer* g_indexBuffer = nullptr;
ID3D11VertexShader* g_vertexShader = nullptr;
ID3D11PixelShader* g_pixelShader = nullptr;
ID3D11InputLayout* g_inputLayout = nullptr;
ID3D11Buffer* g_constantBuffer = nullptr;
ID3D11RasterizerState* g_rasterizerState = nullptr;

struct Vertex {
    XMFLOAT3 pos;
    XMFLOAT3 normal;
    XMFLOAT4 color;
};

struct ConstantBuffer {
    XMMATRIX world;
    XMMATRIX view;
    XMMATRIX projection;
    XMFLOAT3 lightDir;
    float padding;
};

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

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        }
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

bool InitD3D() {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 800;
    sd.BufferDesc.Height = 600;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = g_hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &g_swapChain, &g_device, &featureLevel, &g_context);
    if (FAILED(hr)) {
        std::cout << "Failed to create D3D device: " << hr << std::endl;
        std::cout << "Trying WARP driver..." << std::endl;
        // Try WARP software renderer
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &g_swapChain, &g_device, &featureLevel, &g_context);
        if (FAILED(hr)) {
            std::cout << "Failed to create WARP device: " << hr << std::endl;
            return false;
        }
        std::cout << "Using WARP software renderer" << std::endl;
    } else {
        std::cout << "D3D device created successfully with hardware" << std::endl;
    }

    // Create render target view
    ID3D11Texture2D* backBuffer;
    g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    g_device->CreateRenderTargetView(backBuffer, nullptr, &g_renderTargetView);
    backBuffer->Release();

    // Create depth buffer
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = 800;
    depthDesc.Height = 600;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D32_FLOAT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    g_device->CreateTexture2D(&depthDesc, nullptr, &backBuffer);
    g_device->CreateDepthStencilView(backBuffer, nullptr, &g_depthStencilView);
    backBuffer->Release();

    // Create shaders
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    hr = D3DCompile(vsSource, strlen(vsSource), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &errorBlob);
    if (FAILED(hr)) {
        std::cout << "Failed to compile vertex shader" << std::endl;
        return false;
    }

    hr = D3DCompile(psSource, strlen(psSource), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &errorBlob);
    if (FAILED(hr)) {
        std::cout << "Failed to compile pixel shader" << std::endl;
        return false;
    }

    g_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_vertexShader);
    g_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_pixelShader);

    // Create input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };
    g_device->CreateInputLayout(layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_inputLayout);

    vsBlob->Release();
    psBlob->Release();

    // Create cube vertices
    Vertex vertices[] = {
        // Front face (red)
        { {-1, -1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { { 1, -1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { { 1,  1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        { {-1,  1,  1}, { 0,  0,  1}, {1, 0, 0, 1} },
        // Back face (green)
        { {-1, -1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { {-1,  1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { { 1,  1, -1}, { 0,  0, -1}, {0, 1, 0, 1} },
        { { 1, -1, -1}, { 0,  0, -1}, {0, 1, 0, 1} }
    };

    UINT indices[] = {
        0, 1, 2, 0, 2, 3,    // front
        4, 5, 6, 4, 6, 7,    // back
        0, 4, 7, 0, 7, 1,    // bottom
        2, 3, 5, 2, 5, 6,    // top
        0, 3, 5, 0, 5, 4,    // left
        1, 7, 6, 1, 6, 2     // right
    };

    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.ByteWidth = sizeof(vertices);
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vbData = {};
    vbData.pSysMem = vertices;
    g_device->CreateBuffer(&vbDesc, &vbData, &g_vertexBuffer);

    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.ByteWidth = sizeof(indices);
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = indices;
    g_device->CreateBuffer(&ibDesc, &ibData, &g_indexBuffer);

    // Create constant buffer
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.ByteWidth = sizeof(ConstantBuffer);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    g_device->CreateBuffer(&cbDesc, nullptr, &g_constantBuffer);

    // Create rasterizer state
    D3D11_RASTERIZER_DESC rsDesc = {};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.FrontCounterClockwise = TRUE;
    g_device->CreateRasterizerState(&rsDesc, &g_rasterizerState);

    return true;
}

void Render() {
    // Clear buffers with a more visible color
    float clearColor[4] = { 0.2f, 0.3f, 0.8f, 1.0f }; // Bright blue background
    g_context->ClearRenderTargetView(g_renderTargetView, clearColor);
    g_context->ClearDepthStencilView(g_depthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

    static int frameCount = 0;
    if (frameCount++ % 60 == 0) {
        std::cout << "Rendering frame " << frameCount << std::endl;
    }

    // Set viewport
    D3D11_VIEWPORT viewport = {};
    viewport.Width = 800;
    viewport.Height = 600;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    g_context->RSSetViewports(1, &viewport);

    // Set render targets
    g_context->OMSetRenderTargets(1, &g_renderTargetView, g_depthStencilView);

    // Set pipeline state
    g_context->IASetInputLayout(g_inputLayout);
    g_context->VSSetShader(g_vertexShader, nullptr, 0);
    g_context->PSSetShader(g_pixelShader, nullptr, 0);
    g_context->RSSetState(g_rasterizerState);

    // Set vertex and index buffers
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    g_context->IASetVertexBuffers(0, 1, &g_vertexBuffer, &stride, &offset);
    g_context->IASetIndexBuffer(g_indexBuffer, DXGI_FORMAT_R32_UINT, 0);
    g_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Update constant buffer
    ConstantBuffer cb = {};
    static float rotation = 0.0f;
    rotation += 0.01f;

    cb.world = XMMatrixRotationY(rotation) * XMMatrixRotationX(rotation * 0.7f);
    cb.view = XMMatrixLookAtLH(XMVectorSet(0, 0, -5, 1), XMVectorSet(0, 0, 0, 1), XMVectorSet(0, 1, 0, 1));
    cb.projection = XMMatrixPerspectiveFovLH(XM_PIDIV4, 800.0f / 600.0f, 0.1f, 100.0f);
    cb.lightDir = XMFLOAT3(0.5f, -0.5f, -0.5f);

    D3D11_MAPPED_SUBRESOURCE mapped;
    g_context->Map(g_constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, &cb, sizeof(cb));
    g_context->Unmap(g_constantBuffer, 0);
    g_context->VSSetConstantBuffers(0, 1, &g_constantBuffer);

    // Draw
    g_context->DrawIndexed(36, 0, 0);

    // Present
    g_swapChain->Present(1, 0);
}

void Cleanup() {
    if (g_rasterizerState) g_rasterizerState->Release();
    if (g_constantBuffer) g_constantBuffer->Release();
    if (g_inputLayout) g_inputLayout->Release();
    if (g_pixelShader) g_pixelShader->Release();
    if (g_vertexShader) g_vertexShader->Release();
    if (g_indexBuffer) g_indexBuffer->Release();
    if (g_vertexBuffer) g_vertexBuffer->Release();
    if (g_depthStencilView) g_depthStencilView->Release();
    if (g_renderTargetView) g_renderTargetView->Release();
    if (g_swapChain) g_swapChain->Release();
    if (g_context) g_context->Release();
    if (g_device) g_device->Release();
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Debug output
    AllocConsole();
    freopen("CONOUT$", "w", stdout);
    std::cout << "Starting Direct3D Test..." << std::endl;

    // Register window class
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"Direct3DTest";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    // Create window
    g_hwnd = CreateWindow(wc.lpszClassName, L"Direct 3D Test - Colorful Rotating Cube", WS_OVERLAPPEDWINDOW, 100, 100, 800, 600, nullptr, nullptr, hInstance, nullptr);
    if (!g_hwnd) {
        std::cout << "Failed to create window: " << GetLastError() << std::endl;
        return 1;
    }
    std::cout << "Window created successfully" << std::endl;

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    // Initialize D3D
    std::cout << "Initializing D3D..." << std::endl;
    if (!InitD3D()) {
        MessageBox(g_hwnd, L"Failed to initialize Direct3D", L"Error", MB_OK);
        return 1;
    }
    std::cout << "D3D initialized successfully" << std::endl;

    // Main loop
    MSG msg = {};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            Render();
        }
    }

    Cleanup();
    return 0;
}