/**
 * @file simple_3d_viewer.cpp
 * @brief Simple 3D model viewer test application using the D3D11 model viewer
 *
 * This is a minimal test application to verify the 3D rendering functionality
 * works correctly with the professional D3D11 model viewer.
 */

#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <tchar.h>
#include "ui/imgui/d3d11_model_viewer.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "input/multi_format_loader.hpp"
#include <iostream>
#include <string>

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateImGuiContext(HWND hwnd);
void RenderGUI();
void CleanupImGui();
void CreateRenderTarget();
void CleanupRenderTarget();

// Global variables
HWND g_hWnd = nullptr;
ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

// Our 3D model viewer
turbo_snail::gui::d3d11_viewer::D3D11ModelViewer g_modelViewer;

// Test mesh data
turbo_snail::geometry::Mesh g_testMesh;
bool g_haveMesh = false;

// Model loader
turbo_snail::io::MultiFormatLoader g_modelLoader;

// Function to load a real model
bool loadRealModel(const std::string& filename) {
    try {
        std::cout << "Loading model: " << filename << std::endl;

        auto loaded_model = g_modelLoader.load_model(filename);

        if (loaded_model.is_valid()) {
            g_testMesh = loaded_model.mesh;
            g_haveMesh = true;

            std::cout << "Model loaded successfully!" << std::endl;
            std::cout << "Triangles: " << loaded_model.stats.triangles_loaded << std::endl;
            std::cout << "Vertices: " << loaded_model.stats.vertices_loaded << std::endl;
            std::cout << "File size: " << loaded_model.stats.file_size_mb << " MB" << std::endl;
            std::cout << "Loading time: " << loaded_model.stats.loading_time << " seconds" << std::endl;

            return true;
        } else {
            std::cout << "Failed to load model:" << std::endl;
            for (const auto& error : loaded_model.stats.errors) {
                std::cout << "  Error: " << error << std::endl;
            }
            return false;
        }
    } catch (const std::exception& e) {
        std::cout << "Exception loading model: " << e.what() << std::endl;
        return false;
    }
}

// Function to create test cube (fallback)
void createTestCube() {
    g_testMesh.vertices = {
        // Front face
        {-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
        {-1.0f, -1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f}, {-1.0f,  1.0f,  1.0f},
        // Back face
        {-1.0f, -1.0f, -1.0f}, {-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f},
        {-1.0f, -1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
        // Top face
        {-1.0f,  1.0f, -1.0f}, {-1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
        {-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f, -1.0f},
        // Bottom face
        {-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f,  1.0f},
        {-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f,  1.0f}, {-1.0f, -1.0f,  1.0f},
        // Right face
        { 1.0f, -1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f,  1.0f},
        { 1.0f, -1.0f, -1.0f}, { 1.0f,  1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
        // Left face
        {-1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f,  1.0f}, {-1.0f,  1.0f,  1.0f},
        {-1.0f, -1.0f, -1.0f}, {-1.0f,  1.0f,  1.0f}, {-1.0f,  1.0f, -1.0f}
    };

    g_testMesh.triangles = {
        {g_testMesh.vertices[0], g_testMesh.vertices[1], g_testMesh.vertices[2]},
        {g_testMesh.vertices[3], g_testMesh.vertices[4], g_testMesh.vertices[5]}, // Front
        {g_testMesh.vertices[6], g_testMesh.vertices[7], g_testMesh.vertices[8]},
        {g_testMesh.vertices[9], g_testMesh.vertices[10], g_testMesh.vertices[11]}, // Back
        {g_testMesh.vertices[12], g_testMesh.vertices[13], g_testMesh.vertices[14]},
        {g_testMesh.vertices[15], g_testMesh.vertices[16], g_testMesh.vertices[17]}, // Top
        {g_testMesh.vertices[18], g_testMesh.vertices[19], g_testMesh.vertices[20]},
        {g_testMesh.vertices[21], g_testMesh.vertices[22], g_testMesh.vertices[23]}, // Bottom
        {g_testMesh.vertices[24], g_testMesh.vertices[25], g_testMesh.vertices[26]},
        {g_testMesh.vertices[27], g_testMesh.vertices[28], g_testMesh.vertices[29]}, // Right
        {g_testMesh.vertices[30], g_testMesh.vertices[31], g_testMesh.vertices[32]},
        {g_testMesh.vertices[33], g_testMesh.vertices[34], g_testMesh.vertices[35]}  // Left
    };

    g_testMesh.calculate_normals();
    g_testMesh.calculate_bounding_box();
    g_haveMesh = true;
}

// ImGui Win32 backend
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("TurboSnail3DViewer"), NULL };
    RegisterClassEx(&wc);

    // Create window
    g_hWnd = CreateWindow(wc.lpszClassName, _T("TurboSnail 3D Viewer Test"), WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, NULL, NULL, wc.hInstance, NULL);
    if (!g_hWnd) {
        return 1;
    }

    // Initialize D3D11
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = g_hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };

    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK) {
        CleanupImGui();
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    CreateRenderTarget();
    CreateImGuiContext(g_hWnd);

    // Try to load an even more challenging 3D model - 404010 Fan (industrial model)
    std::string model_path = "tests/404010 Fan.stl";

    // Try relative paths
    if (!loadRealModel(model_path)) {
        // Try alternative paths
        std::vector<std::string> alternative_paths = {
            "../tests/404010 Fan.stl",
            "../../tests/404010 Fan.stl",
            "tests/404010 Fan.stl",
            "404010 Fan.stl"
        };

        bool loaded = false;
        for (const auto& path : alternative_paths) {
            if (loadRealModel(path)) {
                loaded = true;
                break;
            }
        }

        // Fallback to 3DBenchy if Fan fails
        if (!loaded) {
            std::cout << "Could not load Fan, trying 3DBenchy..." << std::endl;
            std::vector<std::string> benchy_paths = {
                "tests/3dbenchy.stl",
                "../tests/3dbenchy.stl",
                "../../tests/3dbenchy.stl"
            };

            for (const auto& path : benchy_paths) {
                if (loadRealModel(path)) {
                    loaded = true;
                    break;
                }
            }
        }

        if (!loaded) {
            std::cout << "Could not load any model, falling back to test cube" << std::endl;
            createTestCube();
        }
    }

    // Upload mesh to GPU
    if (g_haveMesh) {
        g_modelViewer.UploadMesh(g_pd3dDevice, g_testMesh);
    }

    // Show window
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // Main loop
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        // Start frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render our GUI
        RenderGUI();

        // Rendering
        ImGui::Render();
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, (float*)&ImVec4(0.1f, 0.1f, 0.1f, 1.0f));
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        g_pSwapChain->Present(1, 0);
    }

    // Cleanup
    CleanupImGui();
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); }
    UnregisterClass(wc.lpszClassName, wc.hInstance);

    return 0;
}

void CreateImGuiContext(HWND hwnd) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
}

void CleanupImGui() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

void RenderGUI() {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("3D Viewer Test", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

    // Left panel for controls
    ImGui::BeginChild("Controls", ImVec2(300, 0), true);
    ImGui::Text("TurboSnail 3D Viewer Test");
    ImGui::Separator();

    if (g_haveMesh) {
        ImGui::Text("Test Cube Loaded");
        ImGui::Text("Triangles: %d", (int)g_testMesh.triangles.size());

        auto bounds = g_testMesh.get_bounding_box();
        auto size = bounds.size();
        ImGui::Text("Bounds: %.1f x %.1f x %.1f",
                   size.x, size.y, size.z);
    } else {
        ImGui::Text("No mesh loaded");
    }

    ImGui::Separator();
    if (ImGui::Button("Reset View")) {
        g_modelViewer.ResetView();
    }

    ImGui::EndChild();

    ImGui::SameLine();

    // Right panel for 3D view
    ImGui::BeginChild("3D View", ImVec2(0, 0), false);

    // Get the canvas position and size
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();

    // Render 3D model viewer
    if (g_haveMesh && canvas_size.x > 0 && canvas_size.y > 0) {
        // Handle input for the 3D viewer
        g_modelViewer.HandleInput(canvas_size, canvas_pos);

        // Render the 3D model
        auto bounds = g_testMesh.get_bounding_box();
        g_modelViewer.Render(
            g_pd3dDevice,
            g_pd3dDeviceContext,
            g_testMesh,
            bounds,
            g_testMesh.triangles.size(),
            ImVec4(0.2f, 0.6f, 1.0f, 1.0f), // Blue color
            canvas_size,
            canvas_pos
        );
    } else {
        ImGui::Text("3D View - No mesh to display");
        ImGui::Text("Canvas size: %.0f x %.0f", canvas_size.x, canvas_size.y);
    }

    ImGui::EndChild();
    ImGui::End();
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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