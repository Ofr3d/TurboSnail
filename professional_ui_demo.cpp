/**
 * @file professional_ui_demo.cpp
 * @brief Demo application showcasing the professional TurboSnail UI integration
 *
 * This demonstrates the complete professional UI with all components integrated:
 * - Top Ribbon System with system monitoring
 * - Right Metrics Panel with real-time calculations
 * - Complete Tabbed Settings interface
 * - Enhanced 3D visualization
 * - Professional styling and polish
 */

#include <windows.h>
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>

// TurboSnail includes
#include "ui/imgui/professional_ui_integration.hpp"
#include "ui/imgui/modern_dashboard.hpp"
#include "config/gcode/print_config.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail::gui::professional;

// Forward declarations
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Global state
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

// Professional UI
static std::unique_ptr<ProfessionalUIIntegration> g_professional_ui;

// Demo data
static turbo_snail::config::PrintConfig g_demo_config;
static turbo_snail::geometry::Mesh g_demo_mesh;
static bool g_demo_initialized = false;

// Window state
static HWND g_hwnd = nullptr;
static bool g_running = true;
static int g_window_width = 1400;
static int g_window_height = 900;

// ═══════════════════════════════════════════════════════════════════════════
// Helper Functions
// ═══════════════════════════════════════════════════════════════════════════

bool CreateDeviceD3D(HWND hWnd) {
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

    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK) {
        return false;
    }

    CreateRenderTarget();
    return true;
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

// ═══════════════════════════════════════════════════════════════════════════
// Demo Data Setup
// ═════════════════════════════════════════════════════════════════════════

void setup_demo_data() {
    if (g_demo_initialized) {
        return;
    }

    // Setup demo print configuration
    g_demo_config.layer_height = 0.2f;
    g_demo_config.first_layer_height = 0.3f;
    g_demo_config.line_width = 0.4f;
    g_demo_config.nozzle_diameter = 0.4f;
    g_demo_config.print_speed = 60.0f;
    g_demo_config.travel_speed = 120.0f;
    g_demo_config.infill_density = 0.2f;
    g_demo_config.enable_support = false;

    // Create demo mesh (simple cube)
    std::vector<ImVec3> vertices = {
        ImVec3(-10, -10, -10), ImVec3(10, -10, -10), ImVec3(10, 10, -10), ImVec3(-10, 10, -10), // Bottom
        ImVec3(-10, -10, 10), ImVec3(10, -10, 10), ImVec3(10, 10, 10), ImVec3(-10, 10, 10)     // Top
    };

    std::vector<ImVec3> normals = {
        ImVec3(0, 0, -1), ImVec3(0, 0, -1), ImVec3(0, 0, -1), ImVec3(0, 0, -1), // Bottom
        ImVec3(0, 0, 1), ImVec3(0, 0, 1), ImVec3(0, 0, 1), ImVec3(0, 0, 1),    // Top
        ImVec3(0, -1, 0), ImVec3(0, -1, 0), ImVec3(0, -1, 0), ImVec3(0, -1, 0), // Front
        ImVec3(0, 1, 0), ImVec3(0, 1, 0), ImVec3(0, 1, 0), ImVec3(0, 1, 0),    // Back
        ImVec3(-1, 0, 0), ImVec3(-1, 0, 0), ImVec3(-1, 0, 0), ImVec3(-1, 0, 0), // Left
        ImVec3(1, 0, 0), ImVec3(1, 0, 0), ImVec3(1, 0, 0), ImVec3(1, 0, 0)      // Right
    };

    std::vector<int> indices = {
        0, 1, 2, 0, 2, 3,    // Bottom
        4, 7, 6, 4, 6, 5,    // Top
        0, 4, 5, 0, 5, 1,    // Front
        2, 6, 7, 2, 7, 3,    // Back
        0, 3, 7, 0, 7, 4,    // Left
        1, 5, 6, 1, 6, 2     // Right
    };

    // Set demo mesh data
    g_demo_mesh.vertices = vertices;
    g_demo_mesh.normals = normals;
    g_demo_mesh.indices = indices;

    g_demo_initialized = true;
    std::cout << "Demo data initialized successfully" << std::endl;
}

// ═══════════════════════════════════════════════════════════════════════════
// Main Application Loop
// ═══════════════════════════════════════════════════════════════════════════

void main_loop() {
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    while (msg.message != WM_QUIT && g_running) {
        if (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render professional UI
        if (g_professional_ui) {
            g_professional_ui->render(g_hwnd, static_cast<float>(g_window_width), static_cast<float>(g_window_height));
        }

        // Demo controls window
        if (ImGui::Begin("Demo Controls")) {
            ImGui::Text("TurboSnail Professional UI Demo");
            ImGui::Separator();

            if (ImGui::Button("Load Demo Model")) {
                if (g_professional_ui) {
                    g_professional_ui->load_model("demo_cube.stl");
                }
            }

            if (ImGui::Button("Start Slicing")) {
                if (g_professional_ui) {
                    g_professional_ui->start_slicing();
                }
            }

            if (ImGui::Button("Complete Slicing")) {
                if (g_professional_ui) {
                    g_professional_ui->on_slicing_complete();
                }
            }

            ImGui::Separator();
            ImGui::Text("UI Layout Controls:");

            if (ImGui::Button("Toggle Sidebar")) {
                if (g_professional_ui) {
                    g_professional_ui->toggle_sidebar();
                }
            }

            if (ImGui::Button("Toggle Right Panel")) {
                if (g_professional_ui) {
                    g_professional_ui->toggle_right_panel();
                }
            }

            if (ImGui::Button("Toggle Top Ribbon")) {
                if (g_professional_ui) {
                    g_professional_ui->toggle_top_ribbon();
                }
            }

            ImGui::Separator();
            ImGui::Text("Theme Controls:");

            const char* themes[] = { "Dark", "Light", "Blue", "Green", "Purple" };
            static int current_theme = 0;
            if (ImGui::Combo("Theme", &current_theme, themes, IM_ARRAYSIZE(themes))) {
                if (g_professional_ui) {
                    g_professional_ui->set_theme(current_theme);
                }
            }

            ImGui::End();
        }

        // Rendering
        ImGui::Render();
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, (float*)&ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);

        // Small delay to prevent excessive CPU usage
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Window Procedure
// ═══════════════════════════════════════════════════════════════════════════

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) {
        return true;
    }

    switch (msg) {
        case WM_SIZE:
            if (g_pd3dDevice != nullptr && wParam != SIZE_MINIMIZED) {
                g_window_width = LOWORD(lParam);
                g_window_height = HIWORD(lParam);
                CleanupRenderTarget();
                g_pSwapChain->ResizeBuffers(0, g_window_width, g_window_height, DXGI_FORMAT_UNKNOWN, 0);
                CreateRenderTarget();
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_KEYMENU) {
                return 0;
            }
            break;
        case WM_DESTROY:
            ::PostQuitMessage(0);
            g_running = false;
            return 0;
        case WM_CLOSE:
            g_running = false;
            return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}

// ═══════════════════════════════════════════════════════════════════════════
// Main Function
// ═══════════════════════════════════════════════════════════════════════════

int main() {
    std::cout << "🐌 TurboSnail Professional UI Demo" << std::endl;
    std::cout << "=================================" << std::endl;

    // Initialize demo data
    setup_demo_data();

    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, _T("TurboSnailDemo"), nullptr };
    ::RegisterClassEx(&wc);

    // Create application window
    g_hwnd = ::CreateWindow(wc.lpszClassName, _T("TurboSnail Professional UI Demo"), WS_OVERLAPPEDWINDOW, 100, 100, g_window_width, g_window_height, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(g_hwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(g_hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Initialize professional UI
    try {
        g_professional_ui = std::make_unique<ProfessionalUIIntegration>();
        g_professional_ui->initialize(g_hwnd);

        // Set up demo callbacks
        g_professional_ui->set_on_model_loaded([](const std::string& filepath) {
            std::cout << "Model loaded: " << filepath << std::endl;
        });

        g_professional_ui->set_on_slicing_started([]() {
            std::cout << "Slicing started" << std::endl;
        });

        g_professional_ui->set_on_slicing_complete([]() {
            std::cout << "Slicing completed" << std::endl;
        });

        std::cout << "Professional UI initialized successfully" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize professional UI: " << e.what() << std::endl;
        return 1;
    }

    // Run main loop
    std::cout << "Starting main loop..." << std::endl;
    main_loop();

    // Cleanup
    std::cout << "Shutting down..." << std::endl;

    if (g_professional_ui) {
        g_professional_ui->shutdown();
        g_professional_ui.reset();
    }

    // Cleanup ImGui
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    // Cleanup Direct3D
    CleanupDeviceD3D();
    ::DestroyWindow(g_hwnd);
    ::UnregisterClass(wc.lpszClassName, wc.hInstance);

    std::cout << "Demo completed successfully" << std::endl;
    return 0;
}