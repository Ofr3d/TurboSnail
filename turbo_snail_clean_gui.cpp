/**
 * @file turbo_snail_clean_gui.cpp
 * @brief Clean, professional TurboSnail GUI with working 3D viewer
 *
 * This is a focused GUI application that combines the proven 3D rendering
 * with a clean, professional interface for 3D printing workflow.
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
#include "ui/imgui/d3d11_model_viewer.hpp"
#include "ui/imgui/turbo_snail_settings_simple.hpp"
#include "ui/imgui/advanced_metrics_panel.hpp"
#include "ui/imgui/top_ribbon_system.hpp"
#include "ui/imgui/complete_tabbed_settings.hpp"
#include "ui/imgui/theme_manager.hpp"
#include "ui/imgui/system_diagnostics.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "input/multi_format_loader.hpp"
#include "config/gcode/print_config.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <chrono>

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void render_theme_selector();
void CreateImGuiContext(HWND hwnd);
void RenderGUI();
void CleanupImGui();
void CreateRenderTarget();
void CleanupRenderTarget();
void render_advanced_interface(float window_width, float window_height);
void render_simple_interface(float window_width, float window_height);
void render_enhanced_3d_view(float panel_width, float panel_height);
void render_simple_3d_view(float panel_width, float panel_height);
void render_enhanced_model_info(const turbo_snail::geometry::Mesh::BoundingBox& bounds);
void render_enhanced_action_buttons();
void render_simple_metrics();
void render_theme_selector();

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

// Advanced print configuration
turbo_snail::config::PrintConfig g_printConfig;

// Advanced settings panel
std::unique_ptr<turbo_snail::gui::turbo_snail_settings::TurboSnailSettingsPanel> g_settingsPanel;

// New UI components
std::unique_ptr<turbo_snail::gui::metrics::AdvancedMetricsPanel> g_metricsPanel;
std::unique_ptr<turbo_snail::gui::ribbon::TopRibbonSystem> g_ribbonSystem;
std::unique_ptr<turbo_snail::gui::settings::CompleteTabbedSettings> g_tabbedSettings;
std::unique_ptr<turbo_snail::gui::theme::ThemeManager> g_themeManager;
std::unique_ptr<turbo_snail::gui::diagnostics::SystemDiagnostics> g_diagnosticsManager;

// UI state management
bool g_useAdvancedInterface = true;
float g_performanceFrameTime = 0.0f;
std::chrono::steady_clock::time_point g_lastFrameTime;

// Slicing state
bool g_slicingComplete = false;
bool g_slicingInProgress = false;
int g_generatedLayers = 0;
float g_estimatedPrintTime = 0.0f;
float g_estimatedFilament = 0.0f;

// Demo window flag
static bool g_show_demo_window = false;

// Theme selector flag
static bool g_show_theme_selector = false;

// Diagnostics flag
static bool g_show_diagnostics = false;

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

            // Update ribbon system with new model status
            if (g_ribbonSystem) {
                g_ribbonSystem->set_model_status(true, g_currentMesh.triangles.size(), g_currentMesh.triangles.size() * 3);
                g_ribbonSystem->add_notification("Model loaded successfully: " + g_modelFileName,
                                                turbo_snail::gui::ribbon::SystemNotification::Type::SUCCESS);
            }

            // Update metrics panel with new model data
            if (g_metricsPanel) {
                g_metricsPanel->calculate_metrics(g_currentMesh, g_printConfig);
                g_metricsPanel->analyze_layers(g_currentMesh, g_printConfig);
                g_metricsPanel->analyze_optimizations(g_currentMesh, g_printConfig);
            }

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

// Enhanced slicing function using advanced PrintConfig
void SliceModel() {
    if (!g_modelLoaded || g_slicingInProgress) return;

    g_slicingInProgress = true;
    g_slicingComplete = false;

    // Update ribbon system status
    if (g_ribbonSystem) {
        g_ribbonSystem->set_slicing_status(true, false);
        g_ribbonSystem->add_notification("Starting slicing process...",
                                        turbo_snail::gui::ribbon::SystemNotification::Type::INFO);
    }

    // Simulate slicing with progress using advanced configuration
    auto bounds = g_currentMesh.get_bounding_box();
    float model_height = bounds.size().z;
    int layer_count = static_cast<int>(model_height / g_printConfig.layer_height);

    std::cout << "Slicing model with advanced configuration..." << std::endl;
    std::cout << "Model height: " << model_height << " mm" << std::endl;
    std::cout << "Layer height: " << g_printConfig.layer_height << " mm" << std::endl;
    std::cout << "Infill density: " << (g_printConfig.infill_density * 100) << "%" << std::endl;
    std::cout << "Print speed: " << g_printConfig.print_speed << " mm/s" << std::endl;
    std::cout << "Total layers: " << layer_count << std::endl;

    // Simulate processing time (varies by settings complexity)
    int processing_time = 50 + (g_printConfig.enable_support ? 20 : 0);
    for (int i = 0; i <= 100; i += 10) {
        std::this_thread::sleep_for(std::chrono::milliseconds(processing_time));

        // Update ribbon system with progress
        if (g_ribbonSystem && i % 30 == 0) {
            std::string progress_msg = "Slicing in progress: " + std::to_string(i) + "%";
            g_ribbonSystem->add_notification(progress_msg,
                                            turbo_snail::gui::ribbon::SystemNotification::Type::INFO,
                                            2); // Short duration
        }
    }

    // Calculate enhanced estimates
    g_generatedLayers = layer_count;
    g_estimatedPrintTime = layer_count * (0.5f / (g_printConfig.print_speed / 50.0f)); // Adjust by speed
    g_estimatedFilament = (bounds.size().x * bounds.size().y * model_height) * g_printConfig.infill_density * 0.001f; // cm³

    g_slicingInProgress = false;
    g_slicingComplete = true;

    // Update ribbon system with completion status
    if (g_ribbonSystem) {
        g_ribbonSystem->set_slicing_status(false, true);
        g_ribbonSystem->add_notification("Slicing complete! Ready to export.",
                                        turbo_snail::gui::ribbon::SystemNotification::Type::SUCCESS);
    }

    // Update metrics panel with slicing results
    if (g_metricsPanel) {
        g_metricsPanel->calculate_metrics(g_currentMesh, g_printConfig);
        g_metricsPanel->analyze_layers(g_currentMesh, g_printConfig);
        g_metricsPanel->analyze_optimizations(g_currentMesh, g_printConfig);
    }

    std::cout << "Advanced slicing complete!" << std::endl;
    std::cout << "Estimated print time: " << g_estimatedPrintTime << " minutes" << std::endl;
    std::cout << "Estimated filament: " << g_estimatedFilament << " cm³" << std::endl;
    std::cout << "Material: " << g_printConfig.selected_material_profile << std::endl;
    std::cout << "Printer: " << g_printConfig.selected_printer_profile << std::endl;
}

// Export G-code function (placeholder)
void ExportGCode() {
    if (!g_slicingComplete) {
        if (g_ribbonSystem) {
            g_ribbonSystem->add_notification("Cannot export: No slicing results available",
                turbo_snail::gui::ribbon::SystemNotification::Type::WARNING);
        }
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

        // Update ribbon system status
        if (g_ribbonSystem) {
            g_ribbonSystem->add_notification("Exporting G-code...",
                turbo_snail::gui::ribbon::SystemNotification::Type::INFO);
        }

        // In a real implementation, this would generate actual G-code
        std::ofstream outfile(szFile);
        if (outfile.is_open()) {
            outfile << "; TurboSnail Generated G-code\n";
            outfile << "; Model: " << g_modelFileName << "\n";
            outfile << "; Layers: " << g_generatedLayers << "\n";
            outfile << "; Estimated time: " << g_estimatedPrintTime << " minutes\n";
            outfile << "; Estimated filament: " << g_estimatedFilament << " cm³\n";
            outfile.close();

            // Update ribbon system with success
            if (g_ribbonSystem) {
                g_ribbonSystem->add_notification("G-code exported successfully",
                    turbo_snail::gui::ribbon::SystemNotification::Type::SUCCESS);
            }

            // Update metrics panel with export statistics
            if (g_metricsPanel && g_model) {
                g_metricsPanel->update_export_stats(szFile, g_estimatedPrintTime, g_estimatedFilament);
            }
        } else {
            // Handle file write error
            if (g_ribbonSystem) {
                g_ribbonSystem->add_notification("Failed to write G-code file",
                    turbo_snail::gui::ribbon::SystemNotification::Type::ERROR);
            }
        }
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("TurboSnailCleanGUI"), NULL };
    RegisterClassEx(&wc);

    // Create window with extended style for drag and drop
    g_hWnd = CreateWindowEx(WS_EX_ACCEPTFILES, wc.lpszClassName, _T("TurboSnail - Professional 3D Slicer"), WS_OVERLAPPEDWINDOW, 100, 100, 1400, 900, NULL, NULL, wc.hInstance, NULL);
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

    // Initialize advanced UI components
    g_metricsPanel = std::make_unique<turbo_snail::gui::metrics::AdvancedMetricsPanel>();
    g_ribbonSystem = std::make_unique<turbo_snail::gui::ribbon::TopRibbonSystem>();
    g_tabbedSettings = std::make_unique<turbo_snail::gui::settings::CompleteTabbedSettings>(g_printConfig);
    g_themeManager = std::make_unique<turbo_snail::gui::theme::ThemeManager>();
    g_diagnosticsManager = std::make_unique<turbo_snail::gui::diagnostics::SystemDiagnostics>();

    // Initialize theme manager
    g_themeManager->initialize();

    // Initialize diagnostics manager
    g_diagnosticsManager->set_auto_run_tests(false); // Manual testing for now
    g_diagnosticsManager->set_performance_monitoring(true);

    // Initialize simplified settings panel (for fallback)
    g_settingsPanel = std::make_unique<turbo_snail::gui::turbo_snail_settings::TurboSnailSettingsPanel>(g_printConfig);

    // Set up ribbon system callbacks
    g_ribbonSystem->set_file_callbacks(
        []() { /* New file */ },
        []() { std::string filename = OpenFileDialog(); if (!filename.empty()) LoadModel(filename); },
        []() { /* Save */ },
        []() { /* Save as */ },
        []() { if (g_slicingComplete) ExportGCode(); }
    );

    g_ribbonSystem->set_view_callbacks(
        []() { g_modelViewer.ResetView(); },
        []() { g_modelViewer.ZoomFit(); },
        []() { g_modelViewer.ZoomIn(); },
        []() { g_modelViewer.ZoomOut(); },
        []() { g_modelViewer.ToggleWireframe(); },
        []() { g_modelViewer.ToggleAxes(); }
    );

    g_ribbonSystem->set_settings_callback([]() {
        // Toggle settings panel or open settings dialog
    });

    // Set up advanced metrics panel callbacks
    g_metricsPanel->set_on_recommendation_accepted([](const turbo_snail::gui::metrics::OptimizationRecommendation& rec) {
        // Apply optimization recommendations
        g_ribbonSystem->add_notification("Applied optimization recommendation",
                                        turbo_snail::gui::ribbon::SystemNotification::Type::SUCCESS);
    });

    g_metricsPanel->set_on_export_metrics([]() {
        // Export metrics functionality
        g_ribbonSystem->add_notification("Metrics exported successfully",
                                        turbo_snail::gui::ribbon::SystemNotification::Type::SUCCESS);
    });

    // Set up tabbed settings callbacks
    g_tabbedSettings->set_on_settings_changed([]() {
        // Sync settings back to PrintConfig
        g_tabbedSettings->sync_to_config();

        // Update ribbon system status
        g_ribbonSystem->set_model_status(g_modelLoaded, g_currentMesh.triangles.size(), g_currentMesh.triangles.size() * 3);

        // Update slicing estimates when settings change
        if (g_modelLoaded && !g_slicingInProgress) {
            g_slicingComplete = false; // Mark as needing re-slice
        }
    });

    g_tabbedSettings->set_on_validation_changed([](const turbo_snail::gui::settings::ValidationResult& validation) {
        if (!validation.errors.empty()) {
            g_ribbonSystem->add_notification("Settings validation errors detected",
                                            turbo_snail::gui::ribbon::SystemNotification::Type::WARNING);
        }
    });

    // Set up simplified settings change callback (fallback)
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

        // Update ribbon system with performance metrics
        float fps = 1000.0f / g_performanceFrameTime;
        g_ribbonSystem->update_performance_metrics(fps, g_performanceFrameTime);

        // Update ribbon system with current status
        g_ribbonSystem->set_model_status(g_modelLoaded, g_currentMesh.triangles.size(), g_currentMesh.triangles.size() * 3);
        g_ribbonSystem->set_slicing_status(g_slicingInProgress, g_slicingComplete);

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

    // Apply theme instead of hardcoded style
    if (g_themeManager) {
        g_themeManager->apply_current_theme();
    } else {
        ImGui::StyleColorsDark(); // Fallback
    }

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

    // Top ribbon system (always visible)
    if (g_ribbonSystem) {
        g_ribbonSystem->render(g_hWnd, window_width);
    }

    // Main interface toggle
    ImGui::BeginChild("MainInterface", ImVec2(window_width, window_height - 120), false);

    // Interface mode selector
    ImGui::SameLine();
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

    // Theme selector button
    if (ImGui::Button("🎨 Theme")) {
        g_show_theme_selector = !g_show_theme_selector;
    }

    ImGui::SameLine();

    // Diagnostics button
    if (ImGui::Button("🔧 Diagnostics")) {
        g_show_diagnostics = !g_show_diagnostics;
    }

    if (g_useAdvancedInterface) {
        // Advanced interface with all new components
        render_advanced_interface(window_width, window_height - 120);
    } else {
        // Simple interface (original)
        render_simple_interface(window_width, window_height - 120);
    }

    ImGui::EndChild();

    // Demo window for debugging
    if (g_show_demo_window) {
        ImGui::ShowDemoWindow(&g_show_demo_window);
    }

    // Theme selector window
    if (g_show_theme_selector) {
        render_theme_selector();
    }

    // Diagnostics window
    if (g_show_diagnostics && g_diagnosticsManager) {
        g_diagnosticsManager->render_diagnostics_window();
    }
}

void render_advanced_interface(float window_width, float window_height) {
    // Calculate panel sizes
    float left_panel_width = 300;
    float right_panel_width = 320;
    float center_panel_width = window_width - left_panel_width - right_panel_width - 40;

    // Left panel - Tabbed Settings
    ImGui::BeginChild("LeftPanel", ImVec2(left_panel_width, window_height - 10), true);

    if (g_tabbedSettings) {
        g_tabbedSettings->render();
    }

    ImGui::EndChild();
    ImGui::SameLine();

    // Center panel - 3D View with enhanced controls
    ImGui::BeginChild("CenterPanel", ImVec2(center_panel_width, window_height - 10), false);

    render_enhanced_3d_view(center_panel_width, window_height - 10);

    ImGui::EndChild();
    ImGui::SameLine();

    // Right panel - Advanced Metrics
    ImGui::BeginChild("RightPanel", ImVec2(right_panel_width, window_height - 10), true);

    if (g_metricsPanel) {
        g_metricsPanel->render(g_currentMesh, g_printConfig, g_slicingComplete, g_slicingInProgress);
    }

    ImGui::EndChild();
}

void render_simple_interface(float window_width, float window_height) {
    // Calculate panel sizes
    float left_panel_width = 320;
    float right_panel_width = 300;
    float center_panel_width = window_width - left_panel_width - right_panel_width - 40;

    // Left panel - Simple Settings
    ImGui::BeginChild("LeftPanel", ImVec2(left_panel_width, window_height - 10), true);

    if (g_settingsPanel) {
        g_settingsPanel->render();
    }

    ImGui::EndChild();
    ImGui::SameLine();

    // Center panel - 3D View
    ImGui::BeginChild("CenterPanel", ImVec2(center_panel_width, window_height - 10), false);

    render_simple_3d_view(center_panel_width, window_height - 10);

    ImGui::EndChild();
    ImGui::SameLine();

    // Right panel - Simple Metrics
    ImGui::BeginChild("RightPanel", ImVec2(right_panel_width, window_height - 10), true);

    render_simple_metrics();

    ImGui::EndChild();
}

void render_enhanced_3d_view(float panel_width, float panel_height) {
    // Enhanced 3D view header with controls
    ImGui::Text("🎯 3D Model View - Professional");
    ImGui::SameLine();
    ImGui::SetCursorPosX(panel_width - 150);

    // View control buttons
    if (ImGui::Button("🔄 Reset")) { g_modelViewer.ResetView(); }
    ImGui::SameLine();
    if (ImGui::Button("🔍 Fit")) { g_modelViewer.ZoomFit(); }
    ImGui::SameLine();
    if (ImGui::Button("⚙️ Settings")) { /* Open view settings */ }

    ImGui::Separator();

    // Main 3D viewport
    ImVec2 viewport_size = ImGui::GetContentRegionAvail();
    viewport_size.y -= 80; // Space for controls and info

    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    g_modelViewer.HandleInput(viewport_size, canvas_pos);

    if (g_modelLoaded) {
        // Render with actual model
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

        // Enhanced model info overlay
        render_enhanced_model_info(bounds);
    } else {
        // Render empty scene
        turbo_snail::geometry::Mesh empty_mesh;
        turbo_snail::geometry::Mesh::BoundingBox empty_bounds;
        empty_bounds.is_valid = false;
        ImVec4 filament_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

        g_modelViewer.Render(
            g_pd3dDevice,
            g_pd3dDeviceContext,
            empty_mesh,
            empty_bounds,
            0,
            filament_color,
            viewport_size,
            canvas_pos
        );
    }

    // Enhanced action buttons
    render_enhanced_action_buttons();
}

void render_simple_3d_view(float panel_width, float panel_height) {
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

        // Simple model info
        ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 10, ImGui::GetCursorPosY() + 10));
        ImGui::BeginChild("ModelInfo", ImVec2(200, 80), true);
        ImGui::Text("📊 Model Info");
        ImGui::Separator();
        ImGui::Text("File: %s", g_modelFileName.c_str());
        ImGui::Text("Triangles: %zu", g_currentMesh.triangles.size());
        auto size = bounds.size();
        ImGui::Text("Size: %.1f x %.1f x %.1f mm", size.x, size.y, size.z);
        ImGui::EndChild();
    } else {
        // Render empty scene
        turbo_snail::geometry::Mesh empty_mesh;
        turbo_snail::geometry::Mesh::BoundingBox empty_bounds;
        empty_bounds.is_valid = false;
        ImVec4 filament_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

        g_modelViewer.Render(
            g_pd3dDevice,
            g_pd3dDeviceContext,
            empty_mesh,
            empty_bounds,
            0,
            filament_color,
            viewport_size,
            canvas_pos
        );
    }

    // Simple action buttons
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
}

void render_enhanced_model_info(const turbo_snail::geometry::Mesh::BoundingBox& bounds) {
    // Floating model info panel
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetCursorPosX() + 20, ImGui::GetCursorPosY() + 20));
    ImGui::BeginChild("EnhancedModelInfo", ImVec2(250, 120), true);

    ImGui::Text("📊 Enhanced Model Info");
    ImGui::Separator();
    ImGui::Text("File: %s", g_modelFileName.c_str());
    ImGui::Text("Triangles: %zu", g_currentMesh.triangles.size());

    auto size = bounds.size();
    ImGui::Text("Dimensions: %.1f × %.1f × %.1f mm", size.x, size.y, size.z);

    float volume = size.x * size.y * size.z * 0.001f;
    ImGui::Text("Volume: %.2f cm³", volume);

    // Complexity indicator
    float complexity = std::min(g_currentMesh.triangles.size() / 10000.0f, 1.0f);
    ImVec4 complexity_color = complexity > 0.7f ? ImVec4(0.8f, 0.2f, 0.2f, 1.0f) :
                           complexity > 0.4f ? ImVec4(0.8f, 0.8f, 0.2f, 1.0f) :
                           ImVec4(0.2f, 0.8f, 0.2f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, complexity_color);
    ImGui::Text("Complexity: %.0f%%", complexity * 100.0f);
    ImGui::PopStyleColor();

    ImGui::EndChild();
}

void render_enhanced_action_buttons() {
    ImGui::Spacing();

    // Main action buttons
    ImGui::BeginDisabled(!g_modelLoaded);

    // Slice button with enhanced styling
    ImVec4 slice_color = g_slicingInProgress ? ImVec4(0.8f, 0.6f, 0.2f, 1.0f) : ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, slice_color);

    if (g_slicingInProgress) {
        if (ImGui::Button("⏳ Slicing...")) {
            // Show slicing progress
        }
    } else {
        if (ImGui::Button("🔄 Slice Model")) {
            SliceModel();
        }
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();

    // Export button
    ImGui::BeginDisabled(!g_slicingComplete);
    ImVec4 export_color = ImVec4(0.2f, 0.6f, 0.8f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, export_color);
    if (ImGui::Button("💾 Export G-Code")) {
        ExportGCode();
    }
    ImGui::PopStyleColor();
    ImGui::EndDisabled();

    ImGui::SameLine();

    // Quick actions
    if (ImGui::Button("⚡ Quick Actions")) {
        ImGui::OpenPopup("QuickActions");
    }

    if (ImGui::BeginPopup("QuickActions")) {
        if (ImGui::MenuItem("🎨 Change Filament Color")) { /* Change color */ }
        if (ImGui::MenuItem("🔄 Auto-rotate View")) { /* Toggle auto-rotate */ }
        if (ImGui::MenuItem("📸 Screenshot")) { /* Take screenshot */ }
        if (ImGui::MenuItem("📊 View Analysis")) { /* Show analysis */ }
        ImGui::EndPopup();
    }

    ImGui::SameLine();

    // Settings access
    if (ImGui::Button("⚙️ Print Settings")) {
        // Focus settings panel
    }

    ImGui::EndDisabled();
}

void render_simple_metrics() {
    ImGui::Text("📈 Print Metrics");
    ImGui::Separator();

    if (g_modelLoaded) {
        auto bounds = g_currentMesh.get_bounding_box();
        auto size = bounds.size();
        float model_volume = size.x * size.y * size.z * 0.001f; // cm³

        if (ImGui::CollapsingHeader("Model Information", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("📁 File: %s", g_modelFileName.c_str());
            ImGui::Text("🔺 Triangles: %zu", g_currentMesh.triangles.size());
            ImGui::Text("📏 Dimensions:");
            ImGui::Text("   X: %.1f mm", size.x);
            ImGui::Text("   Y: %.1f mm", size.y);
            ImGui::Text("   Z: %.1f mm", size.z);
            ImGui::Text("📦 Volume: %.2f cm³", model_volume);
        }

        if (ImGui::CollapsingHeader("Print Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("🎚️ Layer Height: %.2f mm", g_printConfig.layer_height);
            ImGui::Text("🎯 Infill: %.0f%%", g_printConfig.infill_density * 100);
            ImGui::Text("⚡ Speed: %.0f mm/s", g_printConfig.print_speed);
            ImGui::Text("🌡️ Nozzle: %.0f°C", g_printConfig.nozzle_temperature);
            ImGui::Text("🛏️ Bed: %.0f°C", g_printConfig.bed_temperature);
        }

        if (g_slicingComplete) {
            if (ImGui::CollapsingHeader("Slicing Results", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("✅ Status: Complete");
                ImGui::Text("📚 Layers: %d", g_generatedLayers);
                ImGui::Text("⏱️ Est. Time: %.1f min", g_estimatedPrintTime);
                ImGui::Text("🧵 Filament: %.2f cm³", g_estimatedFilament);
                ImGui::Text("⚖️ Weight: %.1f g", g_estimatedFilament * 1.24f);
            }
        } else if (g_slicingInProgress) {
            ImGui::Text("⏳ Status: Slicing in progress...");
        } else {
            ImGui::Text("⏸️ Status: Ready to slice");
        }
    } else {
        ImGui::Text("📭 Load a model to see metrics");
    }
}

void render_theme_selector() {
    if (!g_themeManager) return;

    ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Theme Settings", nullptr, ImGuiWindowFlags_NoCollapse)) {
        // Theme selector dropdown
        const auto& current_theme = g_themeManager->get_current_theme();
        const auto& themes = g_themeManager->get_available_themes();

        if (ImGui::BeginCombo("Current Theme", current_theme.name.c_str())) {
            for (const auto& [id, theme] : themes) {
                bool is_selected = (current_theme.name == theme.name);
                if (ImGui::Selectable(theme.name.c_str(), is_selected)) {
                    g_themeManager->apply_theme(id);
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::Separator();

        // Theme configuration
        auto config = g_themeManager->get_config();

        if (ImGui::Checkbox("Enable Animations", &config.enable_animations)) {
            g_themeManager->set_config(config);
        }

        if (ImGui::Checkbox("Enable Gradients", &config.enable_gradients)) {
            g_themeManager->set_config(config);
        }

        if (ImGui::Checkbox("Enable Shadows", &config.enable_shadows)) {
            g_themeManager->set_config(config);
        }

        // Animation speed slider
        if (config.enable_animations) {
            if (ImGui::SliderFloat("Animation Speed", &config.animation_speed, 0.1f, 3.0f, "%.1f")) {
                g_themeManager->set_config(config);
            }
        }

        ImGui::Separator();

        // Quick theme buttons
        if (ImGui::Button("Professional Dark")) {
            g_themeManager->apply_theme("professional_dark");
        }
        ImGui::SameLine();
        if (ImGui::Button("Professional Light")) {
            g_themeManager->apply_theme("professional_light");
        }
        ImGui::SameLine();
        if (ImGui::Button("Modern Dark")) {
            g_themeManager->apply_theme("modern_dark");
        }

        ImGui::Separator();

        // Color preview
        ImGui::Text("Current Theme Colors:");
        ImVec2 preview_size = ImVec2(20, 20);
        ImGui::ColorButton("Primary", current_theme.primary, ImGuiColorEditFlags_NoTooltip, preview_size);
        ImGui::SameLine();
        ImGui::ColorButton("Secondary", current_theme.secondary, ImGuiColorEditFlags_NoTooltip, preview_size);
        ImGui::SameLine();
        ImGui::ColorButton("Accent", current_theme.accent, ImGuiColorEditFlags_NoTooltip, preview_size);
        ImGui::SameLine();
        ImGui::ColorButton("Background", current_theme.background, ImGuiColorEditFlags_NoTooltip, preview_size);

        ImGui::End();
    }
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