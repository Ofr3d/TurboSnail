/**
 * @file test_right_metrics_panel.cpp
 * @brief Simple test application for RightMetricsPanel integration
 *
 * This test creates a minimal window to test the RightMetricsPanel functionality
 * and verify it integrates correctly with the existing TurboSnail components.
 */

#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <memory>
#include <chrono>

#include "ui/imgui/right_metrics_panel.hpp"
#include "ui/imgui/top_ribbon_system.hpp"
#include "ui/imgui/theme_manager.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "config/gcode/print_config.hpp"
#include "utils/logging.hpp"

// Test mesh data structure
struct TestMesh {
    std::vector<glm::vec3> vertices;
    std::vector<glm::uvec3> triangles;
    std::vector<glm::vec3> normals;

    TestMesh() {
        // Create a simple test cube
        vertices = {
            glm::vec3(-1, -1, -1), glm::vec3(1, -1, -1), glm::vec3(1, 1, -1), glm::vec3(-1, 1, -1),
            glm::vec3(-1, -1, 1), glm::vec3(1, -1, 1), glm::vec3(1, 1, 1), glm::vec3(-1, 1, 1)
        };

        triangles = {
            glm::uvec3(0, 1, 2), glm::uvec3(0, 2, 3), // Bottom
            glm::uvec3(4, 7, 6), glm::uvec3(4, 6, 5), // Top
            glm::uvec3(0, 4, 5), glm::uvec3(0, 5, 1), // Front
            glm::uvec3(2, 6, 7), glm::uvec3(2, 7, 3), // Back
            glm::uvec3(0, 3, 7), glm::uvec3(0, 7, 4), // Left
            glm::uvec3(1, 5, 6), glm::uvec3(1, 6, 2)  // Right
        };

        normals = {
            glm::vec3(0, 0, -1), glm::vec3(0, 0, -1), glm::vec3(0, 0, -1), glm::vec3(0, 0, -1),
            glm::vec3(0, 0, 1), glm::vec3(0, 0, 1), glm::vec3(0, 0, 1), glm::vec3(0, 0, 1)
        };
    }

    // Convert to TurboSnail mesh format
    turbo_snail::geometry::Mesh to_turbo_snail_mesh() const {
        turbo_snail::geometry::Mesh mesh;

        // Copy vertices
        for (const auto& v : vertices) {
            turbo_snail::geometry::Vertex vertex;
            vertex.position = v;
            mesh.vertices.push_back(vertex);
        }

        // Copy triangles
        for (const auto& t : triangles) {
            turbo_snail::geometry::Triangle triangle;
            triangle.indices[0] = t.x;
            triangle.indices[1] = t.y;
            triangle.indices[2] = t.z;
            mesh.triangles.push_back(triangle);
        }

        return mesh;
    }
};

class TestApplication {
private:
    HWND hwnd_;
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;
    IDXGISwapChain* swap_chain_;
    ID3D11RenderTargetView* render_target_view_;

    std::unique_ptr<turbo_snail::gui::metrics::RightMetricsPanel> metrics_panel_;
    std::unique_ptr<turbo_snail::gui::ribbon::TopRibbonSystem> ribbon_system_;

    TestMesh test_mesh_;
    turbo_snail::config::PrintConfig test_config_;

    bool show_test_window_ = true;

public:
    TestApplication() : hwnd_(nullptr), device_(nullptr), context_(nullptr),
                        swap_chain_(nullptr), render_target_view_(nullptr) {

        // Setup test configuration
        test_config_.layer_height = 0.2f;
        test_config_.print_speed = 60.0f;
        test_config_.infill_density = 0.2f;
        test_config_.nozzle_temperature = 200.0f;
        test_config_.bed_temperature = 60.0f;
        test_config_.perimeter_count = 2;
        test_config_.enable_support = false;
    }

    ~TestApplication() {
        shutdown();
    }

    bool initialize() {
        // Create window
        if (!create_window()) {
            return false;
        }

        // Initialize D3D11
        if (!initialize_d3d11()) {
            return false;
        }

        // Initialize ImGui
        if (!initialize_imgui()) {
            return false;
        }

        // Initialize components
        metrics_panel_ = std::make_unique<turbo_snail::gui::metrics::RightMetricsPanel>();
        ribbon_system_ = std::make_unique<turbo_snail::gui::ribbon::TopRibbonSystem>();

        // Setup callbacks
        metrics_panel_->set_on_settings_requested([]() {
            OutputDebugStringA("Settings requested from metrics panel\n");
        });

        metrics_panel_->set_on_export_requested([]() {
            OutputDebugStringA("Export requested from metrics panel\n");
        });

        // Calculate initial metrics
        auto turbo_mesh = test_mesh_.to_turbo_snail_mesh();
        metrics_panel_->calculate_metrics(turbo_mesh, test_config_);

        return true;
    }

    void run() {
        MSG msg = {0};
        bool running = true;

        while (running) {
            // Handle messages
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    running = false;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            if (!running) break;

            // Render frame
            render_frame();
        }
    }

    void shutdown() {
        // Shutdown ImGui
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        // Release D3D11 resources
        if (render_target_view_) {
            render_target_view_->Release();
            render_target_view_ = nullptr;
        }
        if (swap_chain_) {
            swap_chain_->Release();
            swap_chain_ = nullptr;
        }
        if (context_) {
            context_->Release();
            context_ = nullptr;
        }
        if (device_) {
            device_->Release();
            device_ = nullptr;
        }

        // Destroy window
        if (hwnd_) {
            DestroyWindow(hwnd_);
            hwnd_ = nullptr;
        }
    }

private:
    bool create_window() {
        WNDCLASSEX wc = {0};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = window_proc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"TurboSnailTestWindow";

        if (!RegisterClassEx(&wc)) {
            return false;
        }

        hwnd_ = CreateWindowEx(
            0, L"TurboSnailTestWindow", L"TurboSnail RightMetricsPanel Test",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
            nullptr, nullptr, GetModuleHandle(nullptr), this
        );

        if (!hwnd_) {
            return false;
        }

        ShowWindow(hwnd_, SW_SHOW);
        UpdateWindow(hwnd_);

        return true;
    }

    bool initialize_d3d11() {
        DXGI_SWAP_CHAIN_DESC sd = {0};
        sd.BufferCount = 2;
        sd.BufferDesc.Width = 1200;
        sd.BufferDesc.Height = 800;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd_;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;

        D3D_FEATURE_LEVEL feature_levels[] = { D3D_FEATURE_LEVEL_11_0 };
        UINT num_feature_levels = 1;

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            feature_levels, num_feature_levels, D3D11_SDK_VERSION,
            &sd, &swap_chain_, &device_, nullptr, &context_
        );

        if (FAILED(hr)) {
            return false;
        }

        // Create render target view
        ID3D11Texture2D* back_buffer = nullptr;
        hr = swap_chain_->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
        if (FAILED(hr)) {
            return false;
        }

        hr = device_->CreateRenderTargetView(back_buffer, nullptr, &render_target_view_);
        back_buffer->Release();
        if (FAILED(hr)) {
            return false;
        }

        context_->OMSetRenderTargets(1, &render_target_view_, nullptr);

        // Setup viewport
        D3D11_VIEWPORT viewport = {0};
        viewport.Width = 1200.0f;
        viewport.Height = 800.0f;
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        context_->RSSetViewports(1, &viewport);

        return true;
    }

    bool initialize_imgui() {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(hwnd_);
        ImGui_ImplDX11_Init(device_, context_);

        return true;
    }

    void render_frame() {
        // Clear render target
        float clear_color[4] = {0.1f, 0.1f, 0.1f, 1.0f};
        context_->ClearRenderTargetView(render_target_view_, clear_color);

        // Start ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render test UI
        render_test_ui();

        // End ImGui frame
        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        swap_chain_->Present(1, 0);
    }

    void render_test_ui() {
        // Main window
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(1200, 800));
        ImGui::Begin("TurboSnail RightMetricsPanel Test", nullptr,
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

        // Test controls
        if (ImGui::Button("Toggle Test Window")) {
            show_test_window_ = !show_test_window_;
        }

        ImGui::SameLine();
        if (ImGui::Button("Refresh Metrics")) {
            auto turbo_mesh = test_mesh_.to_turbo_snail_mesh();
            metrics_panel_->calculate_metrics(turbo_mesh, test_config_);
        }

        // Render ribbon system
        if (ribbon_system_) {
            ribbon_system_->render(hwnd_, 1200.0f);
        }

        ImGui::Spacing();

        // Main content area with metrics panel
        if (show_test_window_) {
            ImGui::BeginChild("MainContent", ImVec2(880, 600), true);
            ImGui::Text("3D Viewport Area (Test)");
            ImGui::Text("This area would contain the 3D model viewer in the full application.");

            ImGui::Spacing();
            ImGui::Text("Test Configuration:");
            ImGui::Text("Layer Height: %.2f mm", test_config_.layer_height);
            ImGui::Text("Print Speed: %.0f mm/s", test_config_.print_speed);
            ImGui::Text("Infill Density: %.0f%%", test_config_.infill_density * 100.0f);
            ImGui::Text("Nozzle Temp: %.0f°C", test_config_.nozzle_temperature);

            ImGui::EndChild();
        }

        ImGui::SameLine();

        // Render metrics panel
        if (metrics_panel_) {
            auto turbo_mesh = test_mesh_.to_turbo_snail_mesh();
            metrics_panel_->render(turbo_mesh, test_config_, false, false);
        }

        ImGui::End();
    }

    static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
            return true;
        }

        switch (msg) {
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            case WM_SIZE:
                return 0;
        }

        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
};

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    try {
        TestApplication app;

        if (!app.initialize()) {
            MessageBoxA(nullptr, "Failed to initialize test application", "Error", MB_ICONERROR);
            return 1;
        }

        app.run();
        return 0;

    } catch (const std::exception& e) {
        MessageBoxA(nullptr, e.what(), "Test Application Error", MB_ICONERROR);
        return 1;
    }
}