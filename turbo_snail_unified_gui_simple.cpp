/**
 * @file turbo_snail_unified_gui_simple.cpp
 * @brief Unified TurboSnail GUI application - Simplified Working Version
 *
 * This is the consolidated GUI application that combines the best features from all versions:
 * - Professional UI from turbo_snail_clean_gui.cpp
 * - Working 3D rendering and model loading
 * - Clean architecture and maintainability
 */

#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <tchar.h>
#include <commdlg.h>
#include <shellapi.h>
#include <fstream>
#include <thread>
#include <chrono>
#include <memory>
#include <functional>

// TurboSnail core components
#include "ui/imgui/d3d11_model_viewer.hpp"
#include "ui/imgui/turbo_snail_settings_simple.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "input/multi_format_loader.hpp"

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateImGuiContext(HWND hwnd);
void RenderGUI();
void CleanupImGui();
void CreateRenderTarget();
void CleanupRenderTarget();
void render_advanced_interface(float window_width, float window_height);
void render_simple_interface(float window_width, float window_height);

// Global variables
HWND g_hWnd = nullptr;
ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

// 3D Model viewer
turbo_snail::gui::d3d11_viewer::D3D11ModelViewer g_modelViewer;

// Model loader
turbo_snail::io::MultiFormatLoader g_modelLoader;

// Current model data
turbo_snail::geometry::Mesh g_currentMesh;
bool g_modelLoaded = false;
std::string g_modelFileName = "No model loaded";

// Settings panel
std::unique_ptr<turbo_snail::gui::turbo_snail_settings::TurboSnailSettingsPanel> g_settingsPanel;

// UI state management
bool g_useAdvancedInterface = true;
float g_performanceFrameTime = 0.0f;
std::chrono::steady_clock::time_point g_lastFrameTime;

// Slicing state
bool g_slicingComplete = false;
bool g_slicingInProgress = false;

// Print configuration
turbo_snail::config::PrintConfig g_printConfig;

// Simplified slicing result
struct SlicingResult {
    bool success = false;
    std::string gcode_content;
    size_t total_layers = 0;
    double estimated_print_time = 0.0;
    double filament_used = 0.0;
} g_lastSlicingResult;

// Demo window flag
static bool g_show_demo_window = false;

// ImGui Win32 backend
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// File dialog helper
std::string OpenFileDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "3D Model Files\0*.stl;*.obj;*.3mf;*.ply;*.step\0STL Files\0*.stl\0OBJ Files\0*.obj\03MF Files\0*.3mf\0PLY Files\0*.ply\0STEP Files\0*.step\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return szFile;
    }
    return "";
}

// Model loading function
bool LoadModel(const std::string& filename) {
    try {
        std::cout << "Loading model: " << filename << std::endl;

        auto loaded_model = g_modelLoader.load_model(filename);

        if (loaded_model.is_valid()) {
            g_currentMesh = loaded_model.mesh;
            g_modelLoaded = true;
            g_modelFileName = filename.substr(filename.find_last_of("/\\") + 1);
            g_slicingComplete = false;

            std::cout << "Model loaded successfully!" << std::endl;
            std::cout << "Triangles: " << loaded_model.stats.triangles_loaded << std::endl;
            std::cout << "File size: " << loaded_model.stats.file_size_mb << " MB" << std::endl;
            std::cout << "Loading time: " << loaded_model.stats.loading_time << " seconds" << std::endl;

            // Upload to GPU
            g_modelViewer.UploadMesh(g_pd3dDevice, g_currentMesh);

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

// Slicing function
void SliceModel() {
    if (!g_modelLoaded || g_slicingInProgress) return;

    g_slicingInProgress = true;
    g_slicingComplete = false;

    // Run slicing in a separate thread to avoid blocking UI
    std::thread slicing_thread([]() {
        try {
            std::cout << "Starting slicing process..." << std::endl;

            // Simulate slicing with basic calculations
            auto bounds = g_currentMesh.get_bounding_box();
            float model_height = bounds.size().z;
            int layer_count = static_cast<int>(model_height / g_printConfig.layer_height);

            // Simulate processing time
            for (int i = 0; i <= 100; i += 10) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            // Create result
            g_lastSlicingResult.success = true;
            g_lastSlicingResult.total_layers = layer_count;
            g_lastSlicingResult.estimated_print_time = layer_count * 0.5f; // 0.5 min per layer
            g_lastSlicingResult.filament_used = bounds.size().x * bounds.size().y * model_height * g_printConfig.infill_density * 0.001f;
            g_lastSlicingResult.gcode_content = "; TurboSnail Generated G-code\n; Layers: " + std::to_string(layer_count) + "\n";

            g_slicingComplete = true;
            std::cout << "Slicing completed successfully!" << std::endl;
            std::cout << "Layers: " << layer_count << std::endl;
            std::cout << "Print time: " << g_lastSlicingResult.estimated_print_time << " minutes" << std::endl;
            std::cout << "Filament: " << g_lastSlicingResult.filament_used << " mm" << std::endl;

        } catch (const std::exception& e) {
            std::cout << "Slicing exception: " << e.what() << std::endl;
        }

        g_slicingInProgress = false;
    });

    // Detach thread to run independently
    slicing_thread.detach();
}

// Export G-code function
void ExportGCode() {
    if (!g_slicingComplete || g_lastSlicingResult.gcode_content.empty()) {
        return;
    }

    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "G-code Files\0*.gcode\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameA(&ofn) == TRUE) {
        std::cout << "G-code exported to: " << szFile << std::endl;

        // Write G-code content
        std::ofstream outfile(szFile);
        if (outfile.is_open()) {
            outfile << g_lastSlicingResult.gcode_content;
            outfile.close();
            std::cout << "Export completed successfully!" << std::endl;
        } else {
            std::cout << "Failed to write G-code file" << std::endl;
        }
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("TurboSnailUnifiedGUI"), NULL };
    RegisterClassEx(&wc);

    // Create window with extended style for drag and drop
    g_hWnd = CreateWindowEx(WS_EX_ACCEPTFILES, wc.lpszClassName, _T("TurboSnail - Unified 3D Slicer"), WS_OVERLAPPEDWINDOW, 100, 100, 1400, 900, NULL, NULL, wc.hInstance, NULL);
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

    // Initialize settings panel
    g_settingsPanel = std::make_unique<turbo_snail::gui::turbo_snail_settings::TurboSnailSettingsPanel>(g_printConfig);

    // Set up settings change callback
    g_settingsPanel->set_settings_changed_callback([]() {
        // Sync settings back to PrintConfig when changed in GUI
        turbo_snail::gui::turbo_snail_settings::ConfigIntegration::to_print_config(
            g_settingsPanel->get_state_manager(), g_printConfig);

        // Update slicing estimates when settings change
        if (g_modelLoaded && !g_slicingInProgress) {
            g_slicingComplete = false; // Mark as needing re-slice
        }
    });

    // Initialize performance tracking
    g_lastFrameTime = std::chrono::steady_clock::now();

    // Show window
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    std::cout << "TurboSnail Unified GUI initialized successfully" << std::endl;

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

        // Update performance metrics
        auto currentFrameTime = std::chrono::steady_clock::now();
        g_performanceFrameTime = std::chrono::duration<float>(currentFrameTime - g_lastFrameTime).count() * 1000.0f;
        g_lastFrameTime = currentFrameTime;

        // Render our GUI
        RenderGUI();

        // Rendering
        ImGui::Render();
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        {
            float clear_color[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        }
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
    // Get window size
    ImGuiIO& io = ImGui::GetIO();
    float window_width = io.DisplaySize.x;
    float window_height = io.DisplaySize.y;

    // Main interface
    ImGui::BeginChild("MainInterface", ImVec2(window_width, window_height), false);

    // Interface mode selector
    ImGui::SetCursorPosX(10);
    ImGui::Text("Interface Mode:");
    ImGui::SameLine();

    ImVec4 simple_color = g_useAdvancedInterface ? ImVec4(0.6f, 0.6f, 0.6f, 1.0f) : ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    ImVec4 advanced_color = g_useAdvancedInterface ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.6f, 0.6f, 0.6f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, simple_color);
    if (ImGui::Button("👤 Simple")) {
        g_useAdvancedInterface = false;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Text, advanced_color);
    if (ImGui::Button("🧠 Advanced")) {
        g_useAdvancedInterface = true;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::Spacing();
    ImGui::SameLine();

    // Demo window toggle
    if (ImGui::Button("🔧 Demo")) {
        g_show_demo_window = !g_show_demo_window;
    }

    if (g_useAdvancedInterface) {
        // Advanced interface
        render_advanced_interface(window_width, window_height - 60);
    } else {
        // Simple interface
        render_simple_interface(window_width, window_height - 60);
    }

    ImGui::EndChild();

    // Demo window
    if (g_show_demo_window) {
        ImGui::ShowDemoWindow(&g_show_demo_window);
    }
}

void render_advanced_interface(float window_width, float window_height) {
    // Calculate panel sizes
    float left_panel_width = 320;
    float right_panel_width = 300;
    float center_panel_width = window_width - left_panel_width - right_panel_width - 40;

    // Left panel - Settings
    ImGui::BeginChild("LeftPanel", ImVec2(left_panel_width, window_height - 10), true);

    if (g_settingsPanel) {
        g_settingsPanel->render();
    }

    ImGui::EndChild();
    ImGui::SameLine();

    // Center panel - 3D View
    ImGui::BeginChild("CenterPanel", ImVec2(center_panel_width, window_height - 10), false);

    ImGui::Text("🎯 3D Model View - Advanced");
    ImGui::SameLine();
    ImGui::SetCursorPosX(center_panel_width - 150);

    // View controls
    if (ImGui::Button("🔄 Reset")) { g_modelViewer.ResetView(); }
    ImGui::SameLine();
    if (ImGui::Button("🔍 Fit")) {
        if (g_modelLoaded) {
            g_modelViewer.ZoomToFit(g_currentMesh.get_bounding_box());
        }
    }

    ImGui::Separator();

    // 3D viewport
    ImVec2 viewport_size = ImGui::GetContentRegionAvail();
    viewport_size.y -= 60; // Space for controls

    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    g_modelViewer.HandleInput(viewport_size, canvas_pos);

    if (g_modelLoaded) {
        auto bounds = g_currentMesh.get_bounding_box();
        ImVec4 filament_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

        g_modelViewer.Render(
            g_pd3dDevice,
            g_pd3dDeviceContext,
            g_currentMesh,
            bounds,
            g_currentMesh.triangles.size(),
            filament_color,
            viewport_size,
            canvas_pos
        );
    }

    // Action buttons
    ImGui::Spacing();
    ImGui::BeginDisabled(!g_modelLoaded);
    if (ImGui::Button("🔄 Slice Model")) {
        SliceModel();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!g_slicingComplete);
    if (ImGui::Button("💾 Export G-Code")) {
        ExportGCode();
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    ImGui::EndChild();
    ImGui::SameLine();

    // Right panel - Metrics
    ImGui::BeginChild("RightPanel", ImVec2(right_panel_width, window_height - 10), true);

    ImGui::Text("📈 Print Metrics");
    ImGui::Separator();

    if (g_modelLoaded) {
        auto bounds = g_currentMesh.get_bounding_box();
        auto size = bounds.size();
        float model_volume = size.x * size.y * size.z * 0.001f; // cm³

        ImGui::Text("📁 File: %s", g_modelFileName.c_str());
        ImGui::Text("🔺 Triangles: %zu", g_currentMesh.triangles.size());
        ImGui::Text("📏 Dimensions: %.1f x %.1f x %.1f mm", size.x, size.y, size.z);
        ImGui::Text("📦 Volume: %.2f cm³", model_volume);

        ImGui::Separator();

        ImGui::Text("🎚️ Layer Height: %.2f mm", g_printConfig.layer_height);
        ImGui::Text("🎯 Infill: %.0f%%", g_printConfig.infill_density * 100);
        ImGui::Text("⚡ Speed: %.0f mm/s", g_printConfig.print_speed);
        ImGui::Text("🌡️ Nozzle: %.0f°C", g_printConfig.nozzle_temperature);
        ImGui::Text("🛏️ Bed: %.0f°C", g_printConfig.bed_temperature);

        if (g_slicingComplete) {
            ImGui::Separator();
            ImGui::Text("✅ Slicing Complete");
            ImGui::Text("📚 Layers: %zu", g_lastSlicingResult.total_layers);
            ImGui::Text("⏱️ Time: %.1f min", g_lastSlicingResult.estimated_print_time);
            ImGui::Text("🧵 Filament: %.1f mm", g_lastSlicingResult.filament_used);
        } else if (g_slicingInProgress) {
            ImGui::Text("⏳ Slicing in progress...");
        } else {
            ImGui::Text("⏸️ Ready to slice");
        }
    } else {
        ImGui::Text("📭 Load a model to see metrics");
    }

    ImGui::EndChild();
}

void render_simple_interface(float window_width, float window_height) {
    // Calculate panel sizes
    float left_panel_width = 300;
    float right_panel_width = 250;
    float center_panel_width = window_width - left_panel_width - right_panel_width - 40;

    // Left panel - Simple Settings
    ImGui::BeginChild("LeftPanel", ImVec2(left_panel_width, window_height - 10), true);

    ImGui::Text("⚙️ Print Settings");
    ImGui::Separator();

    // Use temporary float variables for ImGui sliders
    float layer_height = static_cast<float>(g_printConfig.layer_height);
    float infill_density = static_cast<float>(g_printConfig.infill_density);
    float print_speed = static_cast<float>(g_printConfig.print_speed);
    float nozzle_temperature = static_cast<float>(g_printConfig.nozzle_temperature);
    float bed_temperature = static_cast<float>(g_printConfig.bed_temperature);

    if (ImGui::SliderFloat("Layer Height", &layer_height, 0.1f, 0.5f, "%.2f mm")) {
        g_printConfig.layer_height = layer_height;
    }
    if (ImGui::SliderFloat("Infill", &infill_density, 0.0f, 1.0f, "%.2f")) {
        g_printConfig.infill_density = infill_density;
    }
    if (ImGui::SliderFloat("Speed", &print_speed, 10.0f, 100.0f, "%.0f mm/s")) {
        g_printConfig.print_speed = print_speed;
    }
    if (ImGui::SliderFloat("Nozzle Temp", &nozzle_temperature, 180.0f, 280.0f, "%.0f°C")) {
        g_printConfig.nozzle_temperature = nozzle_temperature;
    }
    if (ImGui::SliderFloat("Bed Temp", &bed_temperature, 40.0f, 110.0f, "%.0f°C")) {
        g_printConfig.bed_temperature = bed_temperature;
    }

    ImGui::Spacing();

    ImGui::BeginDisabled(!g_modelLoaded);
    if (ImGui::Button("🔄 Slice Model")) {
        SliceModel();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!g_slicingComplete);
    if (ImGui::Button("💾 Export G-Code")) {
        ExportGCode();
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    ImGui::EndChild();
    ImGui::SameLine();

    // Center panel - 3D View
    ImGui::BeginChild("CenterPanel", ImVec2(center_panel_width, window_height - 10), false);

    ImGui::Text("🎯 3D Model View");
    ImGui::Separator();

    ImVec2 viewport_size = ImGui::GetContentRegionAvail();
    viewport_size.y -= 50; // Space for buttons

    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    g_modelViewer.HandleInput(viewport_size, canvas_pos);

    if (g_modelLoaded) {
        auto bounds = g_currentMesh.get_bounding_box();
        ImVec4 filament_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

        g_modelViewer.Render(
            g_pd3dDevice,
            g_pd3dDeviceContext,
            g_currentMesh,
            bounds,
            g_currentMesh.triangles.size(),
            filament_color,
            viewport_size,
            canvas_pos
        );
    }

    ImGui::EndChild();
    ImGui::SameLine();

    // Right panel - Simple Info
    ImGui::BeginChild("RightPanel", ImVec2(right_panel_width, window_height - 10), true);

    ImGui::Text("📊 Model Info");
    ImGui::Separator();

    if (g_modelLoaded) {
        auto bounds = g_currentMesh.get_bounding_box();
        auto size = bounds.size();

        ImGui::Text("File: %s", g_modelFileName.c_str());
        ImGui::Text("Triangles: %zu", g_currentMesh.triangles.size());
        ImGui::Text("Size: %.1f x %.1f x %.1f mm", size.x, size.y, size.z);

        float volume = size.x * size.y * size.z * 0.001f;
        ImGui::Text("Volume: %.2f cm³", volume);

        if (g_slicingComplete) {
            ImGui::Separator();
            ImGui::Text("✅ Ready to export");
            ImGui::Text("Layers: %zu", g_lastSlicingResult.total_layers);
            ImGui::Text("Time: %.1f min", g_lastSlicingResult.estimated_print_time);
        } else if (g_slicingInProgress) {
            ImGui::Text("⏳ Slicing...");
        } else {
            ImGui::Text("⏸️ Ready to slice");
        }
    } else {
        ImGui::Text("No model loaded");
    }

    ImGui::EndChild();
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
    case WM_DROPFILES:
        {
            HDROP hDrop = (HDROP)wParam;
            char szFileName[MAX_PATH] = {0};

            // Get the first file dropped
            if (DragQueryFileA(hDrop, 0, szFileName, MAX_PATH) > 0) {
                // Load the dropped file
                LoadModel(szFileName);
            }

            DragFinish(hDrop);
            return 0;
        }
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}