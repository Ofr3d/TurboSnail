/**
 * @file authentic_orcaslicer.cpp
 * @brief Authentic OrcaSlicer Interface Recreation - Visual Design Focus
 * 
 * Captures the real OrcaSlicer look and feel:
 * - Proper color scheme and visual style
 * - Side-by-side tabbed menus  
 * - Modern typography and spacing
 * - Authentic button styling and icons
 */

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <tchar.h>
#include <iostream>
#include <vector>
#include <string>
#include <commdlg.h>
#include "../../io/multi_format_loader.hpp"
#include "../../engine/geometry/geometry_types.hpp"
#include "d3d11_model_viewer.hpp"

// Global state
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;
static HWND                     g_hwnd = nullptr;

// Model state
static std::string g_loaded_model_path;
static std::string g_loaded_model_name;
static bool g_model_loaded = false;
static turbo_snail::geometry::Mesh g_loaded_mesh;
static int g_triangle_count = 0;
static turbo_snail::gui::d3d11_viewer::D3D11ModelViewer g_d3d11_viewer;

// AUTHENTIC ORCASLICER COLOR SCHEME
namespace OrcaColors {
    // Main background colors - darker, more professional
    static const ImVec4 APP_BG = ImVec4(0.094f, 0.094f, 0.094f, 1.0f);        // #181818 - Very dark grey
    static const ImVec4 PANEL_BG = ImVec4(0.118f, 0.118f, 0.118f, 1.0f);      // #1E1E1E - Dark panel
    static const ImVec4 TAB_BG = ImVec4(0.141f, 0.141f, 0.141f, 1.0f);        // #242424 - Tab background
    static const ImVec4 HOVER_BG = ImVec4(0.176f, 0.176f, 0.176f, 1.0f);      // #2D2D2D - Hover state
    
    // OrcaSlicer signature orange/amber accents
    static const ImVec4 ACCENT_ORANGE = ImVec4(1.0f, 0.451f, 0.0f, 1.0f);     // #FF7300 - Primary orange
    static const ImVec4 ACCENT_HOVER = ImVec4(1.0f, 0.549f, 0.2f, 1.0f);      // #FF8C33 - Hover orange
    static const ImVec4 ACCENT_ACTIVE = ImVec4(0.9f, 0.4f, 0.0f, 1.0f);       // #E66600 - Active orange
    
    // Modern blue for secondary actions
    static const ImVec4 BLUE_ACCENT = ImVec4(0.2f, 0.6f, 1.0f, 1.0f);         // #3399FF - Modern blue
    static const ImVec4 BLUE_HOVER = ImVec4(0.3f, 0.65f, 1.0f, 1.0f);         // #4DA6FF
    
    // Text colors - high contrast
    static const ImVec4 TEXT_PRIMARY = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);     // #F2F2F2 - Primary text
    static const ImVec4 TEXT_SECONDARY = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);      // #B3B3B3 - Secondary text
    static const ImVec4 TEXT_MUTED = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);          // #808080 - Muted text
    
    // Border and separator colors
    static const ImVec4 BORDER = ImVec4(0.3f, 0.3f, 0.3f, 0.5f);              // #4D4D4D - Borders
    static const ImVec4 SEPARATOR = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);        // #404040 - Separators
}

// UI State with authentic OrcaSlicer tabs
struct AuthenticOrcaState {
    // Main tabs (side-by-side tabbed interface)
    int active_main_tab = 0; // 0=Prepare, 1=Preview, 2=Device, 3=Monitor
    
    // Settings tabs within Prepare (side-by-side sub-tabs)
    int active_settings_tab = 0; // 0=Quality, 1=Strength, 2=Support, 3=Speed, 4=Others
    
    // Panel states
    bool left_panel_expanded = true;
    bool object_list_expanded = true;
    
    // Model manipulation state
    bool show_supports = false;
    bool show_infill = true;
    bool show_travel = false;
};

static AuthenticOrcaState g_ui;

// Function prototypes
void SetupAuthenticOrcaStyle();
void DrawOrcaMainTabs();
void DrawOrcaPrepareTab();
void DrawOrcaPreviewTab();
void DrawOrcaSettingsTabs();
void DrawOrcaQualitySettings();
void DrawOrcaStrengthSettings();
void DrawOrcaSupportSettings();
void DrawOrca3DViewport();
void DrawOrcaObjectList();
void LoadModelFile();

// Setup Authentic OrcaSlicer styling
void SetupAuthenticOrcaStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    
    // Window and background colors
    style.Colors[ImGuiCol_WindowBg] = OrcaColors::APP_BG;
    style.Colors[ImGuiCol_ChildBg] = OrcaColors::PANEL_BG;
    style.Colors[ImGuiCol_PopupBg] = OrcaColors::PANEL_BG;
    style.Colors[ImGuiCol_Border] = OrcaColors::BORDER;
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    
    // Frame colors (inputs, sliders)
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    
    // Tab colors - OrcaSlicer signature look
    style.Colors[ImGuiCol_Tab] = OrcaColors::TAB_BG;
    style.Colors[ImGuiCol_TabHovered] = OrcaColors::HOVER_BG;
    style.Colors[ImGuiCol_TabActive] = OrcaColors::ACCENT_ORANGE;
    style.Colors[ImGuiCol_TabUnfocused] = OrcaColors::TAB_BG;
    style.Colors[ImGuiCol_TabUnfocusedActive] = OrcaColors::ACCENT_HOVER;
    
    // Button colors - Orange accent system
    style.Colors[ImGuiCol_Button] = OrcaColors::ACCENT_ORANGE;
    style.Colors[ImGuiCol_ButtonHovered] = OrcaColors::ACCENT_HOVER;
    style.Colors[ImGuiCol_ButtonActive] = OrcaColors::ACCENT_ACTIVE;
    
    // Headers and selections
    style.Colors[ImGuiCol_Header] = OrcaColors::TAB_BG;
    style.Colors[ImGuiCol_HeaderHovered] = OrcaColors::HOVER_BG;
    style.Colors[ImGuiCol_HeaderActive] = OrcaColors::ACCENT_ORANGE;
    
    // Slider and scroll elements
    style.Colors[ImGuiCol_SliderGrab] = OrcaColors::ACCENT_ORANGE;
    style.Colors[ImGuiCol_SliderGrabActive] = OrcaColors::ACCENT_ACTIVE;
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    
    // Check mark and other UI elements
    style.Colors[ImGuiCol_CheckMark] = OrcaColors::ACCENT_ORANGE;
    style.Colors[ImGuiCol_ResizeGrip] = OrcaColors::ACCENT_ORANGE;
    style.Colors[ImGuiCol_ResizeGripHovered] = OrcaColors::ACCENT_HOVER;
    style.Colors[ImGuiCol_ResizeGripActive] = OrcaColors::ACCENT_ACTIVE;
    
    // Text colors
    style.Colors[ImGuiCol_Text] = OrcaColors::TEXT_PRIMARY;
    style.Colors[ImGuiCol_TextDisabled] = OrcaColors::TEXT_MUTED;
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(OrcaColors::ACCENT_ORANGE.x, OrcaColors::ACCENT_ORANGE.y, OrcaColors::ACCENT_ORANGE.z, 0.3f);
    
    // Modern spacing and rounding - OrcaSlicer style
    style.WindowRounding = 8.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.TabRounding = 8.0f;
    
    // Padding and spacing - professional feel
    style.WindowPadding = ImVec2(12.0f, 12.0f);
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.IndentSpacing = 20.0f;
    style.ScrollbarSize = 16.0f;
    style.GrabMinSize = 12.0f;
    
    // Border sizes
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.TabBorderSize = 0.0f;
}

// Main tab bar - OrcaSlicer signature horizontal tabs
void DrawOrcaMainTabs() {
    const char* tab_names[] = { "Prepare", "Preview", "Device", "Monitor" };
    const char* tab_icons[] = { "🔧", "👁", "🖨", "📊" };
    
    ImGui::PushStyleVar(ImGuiStyleVar_TabRounding, 8.0f);
    if (ImGui::BeginTabBar("##MainTabs", ImGuiTabBarFlags_None)) {
        for (int i = 0; i < 4; i++) {
            bool selected = (g_ui.active_main_tab == i);
            
            // Custom tab styling for authenticity
            if (selected) {
                ImGui::PushStyleColor(ImGuiCol_Tab, OrcaColors::ACCENT_ORANGE);
                ImGui::PushStyleColor(ImGuiCol_TabActive, OrcaColors::ACCENT_ORANGE);
            }
            
            char label[64];
            sprintf(label, "%s %s", tab_icons[i], tab_names[i]);
            
            if (ImGui::BeginTabItem(label)) {
                if (!selected) g_ui.active_main_tab = i;
                
                // Tab content
                switch (i) {
                    case 0: DrawOrcaPrepareTab(); break;
                    case 1: DrawOrcaPreviewTab(); break;
                    case 2: ImGui::Text("Device configuration and connectivity"); break;
                    case 3: ImGui::Text("Print monitoring and status"); break;
                }
                
                ImGui::EndTabItem();
            }
            
            if (selected) {
                ImGui::PopStyleColor(2);
            }
        }
        ImGui::EndTabBar();
    }
    ImGui::PopStyleVar();
}

// Prepare tab - main slicing interface
void DrawOrcaPrepareTab() {
    // Left settings panel with side-by-side tabs
    ImGui::BeginChild("SettingsPanel", ImVec2(350, 0), true);
    DrawOrcaSettingsTabs();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Center 3D viewport
    ImGui::BeginChild("3DViewport", ImVec2(0, -150), true);
    DrawOrca3DViewport();
    ImGui::EndChild();
    
    // Bottom object list
    ImGui::BeginChild("ObjectList", ImVec2(0, 0), true);
    DrawOrcaObjectList();
    ImGui::EndChild();
}

// Preview tab - G-code preview
void DrawOrcaPreviewTab() {
    ImGui::Text("G-code layer preview");
    ImGui::Separator();
    
    // Layer slider
    static int current_layer = 0;
    static int max_layers = 250;
    ImGui::Text("Layer: %d / %d", current_layer, max_layers);
    ImGui::SliderInt("##layer", &current_layer, 0, max_layers);
    
    ImGui::Spacing();
    
    // Speed controls
    static float playback_speed = 1.0f;
    ImGui::Text("Playback Speed:");
    ImGui::SliderFloat("##speed", &playback_speed, 0.1f, 5.0f, "%.1fx");
    
    // View options
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("View Options:");
    
    ImGui::Checkbox("Show travels", &g_ui.show_travel);
    ImGui::SameLine();
    ImGui::Checkbox("Show supports", &g_ui.show_supports);
    ImGui::SameLine();
    ImGui::Checkbox("Show infill", &g_ui.show_infill);
}

// Side-by-side settings tabs (OrcaSlicer signature feature)
void DrawOrcaSettingsTabs() {
    const char* settings_tabs[] = { "Quality", "Strength", "Support", "Speed", "Others" };
    const char* tab_icons[] = { "💎", "💪", "🏗", "⚡", "⚙" };
    
    // Printer and filament selection at top
    ImGui::Text("Printer:");
    ImGui::SetNextItemWidth(-1);
    static int printer_idx = 0;
    const char* printers[] = { "Bambu Lab X1C", "Bambu Lab A1 mini", "Prusa MK4", "Voron 2.4" };
    ImGui::Combo("##printer", &printer_idx, printers, IM_ARRAYSIZE(printers));
    
    ImGui::Text("Filament:");
    ImGui::SetNextItemWidth(-1);
    static int filament_idx = 0;
    const char* filaments[] = { "Bambu PLA Basic", "Bambu PETG-CF", "eSUN PLA+", "Prusament PLA" };
    ImGui::Combo("##filament", &filament_idx, filaments, IM_ARRAYSIZE(filaments));
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Side-by-side tabs (OrcaSlicer's distinctive UI pattern)
    if (ImGui::BeginTabBar("##SettingsTabs", ImGuiTabBarFlags_None)) {
        for (int i = 0; i < 5; i++) {
            char label[64];
            sprintf(label, "%s %s", tab_icons[i], settings_tabs[i]);
            
            if (ImGui::BeginTabItem(label)) {
                g_ui.active_settings_tab = i;
                
                switch (i) {
                    case 0: DrawOrcaQualitySettings(); break;
                    case 1: DrawOrcaStrengthSettings(); break;
                    case 2: DrawOrcaSupportSettings(); break;
                    case 3: ImGui::Text("Speed settings coming soon"); break;
                    case 4: ImGui::Text("Other settings coming soon"); break;
                }
                
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
}

// Quality settings - OrcaSlicer style
void DrawOrcaQualitySettings() {
    ImGui::Text("Layer Height");
    static float layer_height = 0.20f;
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##layer_height", &layer_height, 0.05f, 0.35f, "%.2f mm");
    
    ImGui::Spacing();
    
    ImGui::Text("Line Width");
    static float line_width = 0.40f;
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##line_width", &line_width, 0.2f, 0.8f, "%.2f mm");
    
    ImGui::Spacing();
    
    ImGui::Text("Wall Loops");
    static int wall_loops = 2;
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderInt("##wall_loops", &wall_loops, 1, 10);
    
    ImGui::Spacing();
    
    ImGui::Text("Top/Bottom Layers");
    static int top_layers = 4;
    static int bottom_layers = 3;
    ImGui::Text("Top:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderInt("##top", &top_layers, 1, 10);
    ImGui::SameLine();
    ImGui::Text("Bottom:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderInt("##bottom", &bottom_layers, 1, 10);
}

// Strength settings
void DrawOrcaStrengthSettings() {
    ImGui::Text("Sparse Infill");
    static float infill_density = 15.0f;
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##infill", &infill_density, 0.0f, 100.0f, "%.0f%%");
    
    ImGui::Spacing();
    
    ImGui::Text("Infill Pattern");
    static int infill_pattern = 0;
    const char* patterns[] = { "Grid", "Honeycomb", "Triangle", "Gyroid", "Cubic" };
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##pattern", &infill_pattern, patterns, IM_ARRAYSIZE(patterns));
    
    ImGui::Spacing();
    
    ImGui::Text("Wall Generator");
    static int wall_generator = 0;
    const char* generators[] = { "Classic", "Arachne" };
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##wall_gen", &wall_generator, generators, IM_ARRAYSIZE(generators));
}

// Support settings
void DrawOrcaSupportSettings() {
    static bool enable_support = false;
    ImGui::Checkbox("Enable support", &enable_support);
    
    if (enable_support) {
        ImGui::Spacing();
        
        ImGui::Text("Support Type");
        static int support_type = 0;
        const char* types[] = { "Tree(auto)", "Normal(auto)", "Tree(manual)", "Normal(manual)" };
        ImGui::SetNextItemWidth(-1);
        ImGui::Combo("##support_type", &support_type, types, IM_ARRAYSIZE(types));
        
        ImGui::Spacing();
        
        ImGui::Text("Support Threshold Angle");
        static float threshold_angle = 50.0f;
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##threshold", &threshold_angle, 10.0f, 80.0f, "%.0f°");
        
        ImGui::Spacing();
        
        ImGui::Text("Support Density");
        static float support_density = 25.0f;
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##support_density", &support_density, 10.0f, 100.0f, "%.0f%%");
    }
}

// 3D Viewport with OrcaSlicer styling
void DrawOrca3DViewport() {
    // Top toolbar with OrcaSlicer-style buttons
    if (ImGui::Button("📁 Add", ImVec2(60, 32))) {
        LoadModelFile();
    }
    ImGui::SameLine();
    if (ImGui::Button("🗑 Delete", ImVec2(70, 32))) {
        // Delete selected objects
    }
    ImGui::SameLine();
    if (ImGui::Button("📋 Clone", ImVec2(70, 32))) {
        // Clone selected objects
    }
    
    ImGui::SameLine(0, 20); // Add some space
    
    // Right side buttons
    ImGui::PushStyleColor(ImGuiCol_Button, OrcaColors::BLUE_ACCENT);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, OrcaColors::BLUE_HOVER);
    if (ImGui::Button("🔄 Slice", ImVec2(80, 32))) {
        // Perform slicing
    }
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, OrcaColors::ACCENT_ORANGE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, OrcaColors::ACCENT_HOVER);
    if (ImGui::Button("📤 Print", ImVec2(80, 32))) {
        // Send to printer
    }
    ImGui::PopStyleColor(2);
    
    ImGui::Separator();
    
    // 3D render area
    ImVec2 viewport_pos = ImGui::GetCursorScreenPos();
    ImVec2 viewport_size = ImGui::GetContentRegionAvail();
    
    if (g_model_loaded && viewport_size.x > 0 && viewport_size.y > 0) {
        auto bounds = g_loaded_mesh.get_bounding_box();
        g_d3d11_viewer.Render(g_pd3dDevice, g_pd3dDeviceContext, g_loaded_mesh, bounds, 
                             g_triangle_count, ImVec4(1.0f, 0.6f, 0.2f, 1.0f), // Orange tint for OrcaSlicer
                             viewport_size, viewport_pos);
    } else {
        // Center the placeholder text
        ImGui::SetCursorPosX((viewport_size.x - 200) * 0.5f);
        ImGui::SetCursorPosY((viewport_size.y - 20) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, OrcaColors::TEXT_MUTED);
        ImGui::Text("Drag and drop 3D files here");
        ImGui::PopStyleColor();
    }
}

// Object list panel - OrcaSlicer style
void DrawOrcaObjectList() {
    ImGui::Text("Objects");
    ImGui::Separator();
    
    if (g_model_loaded) {
        // Object tree with OrcaSlicer-style icons
        if (ImGui::TreeNodeEx("📦 3D Models", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Selectable(g_loaded_model_name.c_str(), true)) {
                // Select this object
            }
            ImGui::SameLine();
            ImGui::Text("(%d triangles)", g_triangle_count);
            
            ImGui::TreePop();
        }
        
        ImGui::Spacing();
        
        // Transform controls
        ImGui::Text("Transform");
        ImGui::Separator();
        
        static float pos[3] = {0, 0, 0};
        ImGui::Text("Position:");
        ImGui::PushItemWidth(60);
        ImGui::InputFloat("X##pos", &pos[0], 0, 0, "%.1f");
        ImGui::SameLine();
        ImGui::InputFloat("Y##pos", &pos[1], 0, 0, "%.1f");
        ImGui::SameLine();
        ImGui::InputFloat("Z##pos", &pos[2], 0, 0, "%.1f");
        ImGui::PopItemWidth();
        
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, OrcaColors::TEXT_MUTED);
        ImGui::Text("No objects loaded");
        ImGui::PopStyleColor();
    }
}

// Load model file dialog
void LoadModelFile() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};
    
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "3D Models\0*.stl;*.obj;*.3mf;*.ply\0STL Files\0*.stl\0OBJ Files\0*.obj\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = "Select 3D Model File";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    
    if (GetOpenFileNameA(&ofn) == TRUE) {
        g_loaded_model_path = std::string(szFile);
        
        // Extract filename from full path
        size_t pos = g_loaded_model_path.find_last_of("\\/");
        if (pos != std::string::npos) {
            g_loaded_model_name = g_loaded_model_path.substr(pos + 1);
        } else {
            g_loaded_model_name = g_loaded_model_path;
        }
        
        // Load the actual mesh geometry
        try {
            g_loaded_mesh = turbo_snail::io::load_mesh_simple(g_loaded_model_path);
            g_triangle_count = static_cast<int>(g_loaded_mesh.triangles.size());
            g_model_loaded = true;
            
        } catch (const std::exception& e) {
            g_model_loaded = false;
            std::string error_msg = "Failed to load model:\n\n" + std::string(e.what());
            MessageBoxA(g_hwnd, error_msg.c_str(), "Load Error", MB_OK | MB_ICONERROR);
        }
    }
}

// Forward declarations for Win32
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Helper functions for DirectX 11
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();

// Main Windows application entry point
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TurboSnail - Authentic OrcaSlicer Interface", nullptr };
    RegisterClassExW(&wc);
    g_hwnd = CreateWindowW(wc.lpszClassName, L"TurboSnail - Authentic OrcaSlicer Interface", WS_OVERLAPPEDWINDOW, 100, 100, 1600, 900, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(g_hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup Authentic OrcaSlicer style
    SetupAuthenticOrcaStyle();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Main loop
    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Handle window resize
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Create main window (fullscreen)
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        
        if (ImGui::Begin("TurboSnail - Authentic OrcaSlicer Interface", nullptr, 
                        ImGuiWindowFlags_NoDecoration | 
                        ImGuiWindowFlags_NoResize | 
                        ImGuiWindowFlags_NoMove | 
                        ImGuiWindowFlags_NoBringToFrontOnFocus)) {
            
            // Main tabbed interface
            DrawOrcaMainTabs();
        }
        ImGui::End();
        ImGui::PopStyleVar(3);

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { OrcaColors::APP_BG.x, OrcaColors::APP_BG.y, OrcaColors::APP_BG.z, OrcaColors::APP_BG.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        HRESULT hr = g_pSwapChain->Present(1, 0);
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(g_hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Win32 message handler
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// DirectX 11 helper functions
bool CreateDeviceD3D(HWND hWnd) {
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
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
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