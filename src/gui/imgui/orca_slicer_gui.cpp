/**
 * @file orca_slicer_gui.cpp
 * @brief OrcaSlicer 1:1 Interface Implementation using Dear ImGui
 * 
 * Pixel-perfect recreation of OrcaSlicer interface using Dear ImGui with:
 * - Dark theme (backgrounds: dark gray/black, text: light gray/white)
 * - Blue "Slice Plate" button and Green "Print Plate" button
 * - Professional styled sliders with blue thumbs
 * - Proper collapsible panels (Quality/Strength expanded, others collapsed)
 * - Exact layout (75-80% left workspace, 20-25% right sidebar)
 */

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <tchar.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include "../../io/multi_format_loader.hpp"

// Global state
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Application state
struct OrcaSlicerState {
    // Tab selection
    int active_tab = 2; // Preview tab (0-indexed: Home=0, Prepare=1, Preview=2, etc.)
    
    // Settings
    float layer_height = 0.20f;      // 0.20 mm
    float sparse_infill = 20.0f;     // 20%
    int infill_pattern = 0;          // Grid (index 0)
    
    // UI state
    bool quality_expanded = true;
    bool strength_expanded = true;
    bool speed_expanded = false;
    bool support_expanded = false;
    bool advanced_expanded = false;
    
    // Loaded models
    std::vector<turbo_snail::io::LoadedModel> loaded_models;
    bool loading_in_progress = false;
    std::string loading_status;
    
    // Window state
    bool show_demo_window = false;
};

static OrcaSlicerState g_app_state;

// Forward declarations
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Modern UI function declarations - Custom rendering for professional look
void DrawShadow(ImVec2 pos, ImVec2 size, float radius = 10.0f, float strength = 0.3f);
void DrawGradientRect(ImVec2 pos, ImVec2 size, ImU32 color_top, ImU32 color_bottom, float rounding = 0.0f);
bool ProfessionalButton(const char* label, ImVec2 size, ImVec4 color);
void BeginProfessionalPanel(const char* id, ImVec2 size = ImVec2(0, 0));
void EndProfessionalPanel();

// OrcaSlicer styling functions
void ApplyOrcaSlicerTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    
    // OrcaSlicer Dark Theme Colors (based on description)
    // Modern Rich Backgrounds
    colors[ImGuiCol_WindowBg]           = ImVec4(0.08f, 0.09f, 0.12f, 1.00f); // Much darker, richer background
    colors[ImGuiCol_ChildBg]            = ImVec4(0.12f, 0.13f, 0.16f, 1.00f); // Card-like panels
    colors[ImGuiCol_PopupBg]            = ImVec4(0.16f, 0.17f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBg]            = ImVec4(0.25f, 0.26f, 0.29f, 1.00f); // Frame backgrounds
    colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.30f, 0.31f, 0.34f, 1.00f);
    colors[ImGuiCol_FrameBgActive]      = ImVec4(0.35f, 0.36f, 0.39f, 1.00f);
    
    // Text: light gray/white
    colors[ImGuiCol_Text]               = ImVec4(0.98f, 0.98f, 0.99f, 1.00f); // Brighter white text
    colors[ImGuiCol_TextDisabled]       = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
    
    // Borders
    colors[ImGuiCol_Border]             = ImVec4(0.35f, 0.36f, 0.39f, 1.00f);
    colors[ImGuiCol_BorderShadow]       = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    
    // Headers (for collapsible sections)
    colors[ImGuiCol_Header]             = ImVec4(0.20f, 0.21f, 0.24f, 1.00f);
    colors[ImGuiCol_HeaderHovered]      = ImVec4(0.25f, 0.26f, 0.29f, 1.00f);
    colors[ImGuiCol_HeaderActive]       = ImVec4(0.30f, 0.31f, 0.34f, 1.00f);
    
    // Blue accent (for sliders - OrcaSlicer blue)
    colors[ImGuiCol_SliderGrab]         = ImVec4(0.24f, 0.52f, 0.88f, 1.00f); // Blue slider thumb
    colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.06f, 0.53f, 0.98f, 1.00f); // Active blue
    
    // Scrollbars
    colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.16f, 0.17f, 0.20f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]      = ImVec4(0.30f, 0.31f, 0.34f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.36f, 0.39f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.40f, 0.41f, 0.44f, 1.00f);
    
    // Checkboxes and other controls
    colors[ImGuiCol_CheckMark]          = ImVec4(0.24f, 0.52f, 0.88f, 1.00f); // Blue checkmarks
    
    // Tabs
    colors[ImGuiCol_Tab]                = ImVec4(0.18f, 0.19f, 0.22f, 1.00f);
    colors[ImGuiCol_TabHovered]         = ImVec4(0.25f, 0.26f, 0.29f, 1.00f);
    colors[ImGuiCol_TabActive]          = ImVec4(0.30f, 0.31f, 0.34f, 1.00f);
    colors[ImGuiCol_TabUnfocused]       = ImVec4(0.16f, 0.17f, 0.20f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.22f, 0.23f, 0.26f, 1.00f);
    
    // Much More Rounded - Modern 2025 Style
    style.WindowRounding    = 15.0f;  // Very rounded windows
    style.ChildRounding     = 12.0f;  // Rounded cards
    style.FrameRounding     = 10.0f;  // Rounded inputs
    style.PopupRounding     = 12.0f;  // Rounded popups
    style.ScrollbarRounding = 15.0f;  // Very rounded scrollbars
    style.GrabRounding      = 8.0f;   // Rounded sliders
    style.TabRounding       = 8.0f;   // Rounded tabs
    
    // Much More Generous Modern Spacing
    style.WindowPadding     = ImVec2(20.0f, 20.0f);  // Very generous padding
    style.FramePadding      = ImVec2(14.0f, 10.0f);  // Comfortable inputs
    style.ItemSpacing       = ImVec2(12.0f, 10.0f);  // Breathing room
    style.ItemInnerSpacing  = ImVec2(10.0f, 8.0f);   // Inner spacing
    style.IndentSpacing     = 28.0f;                 // Clear hierarchy
    
    // Borders
    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.TabBorderSize     = 1.0f;
}

// === PROFESSIONAL CUSTOM RENDERING FUNCTIONS ===

// Draw drop shadow behind elements for depth
void DrawShadow(ImVec2 pos, ImVec2 size, float radius, float strength) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // Create multiple shadow layers for soft effect
    for (int i = 0; i < 6; i++) {
        float offset = (i + 1) * 2.0f;
        float alpha = strength * (1.0f - (float)i / 6.0f) * 0.15f;
        ImU32 shadow_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, alpha));
        
        ImVec2 shadow_pos = ImVec2(pos.x + offset, pos.y + offset);
        draw_list->AddRectFilled(shadow_pos, ImVec2(shadow_pos.x + size.x, shadow_pos.y + size.y), 
                                shadow_color, radius + offset);
    }
}

// Draw gradient backgrounds for modern depth
void DrawGradientRect(ImVec2 pos, ImVec2 size, ImU32 color_top, ImU32 color_bottom, float rounding) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    if (rounding > 0.0f) {
        // For rounded rectangles, we need to use multiple segments
        draw_list->AddRectFilledMultiColor(
            pos, ImVec2(pos.x + size.x, pos.y + size.y),
            color_top, color_top, color_bottom, color_bottom
        );
        // Add border for definition
        draw_list->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(0.4f, 0.4f, 0.45f, 0.6f)), rounding);
    } else {
        draw_list->AddRectFilledMultiColor(
            pos, ImVec2(pos.x + size.x, pos.y + size.y),
            color_top, color_top, color_bottom, color_bottom
        );
    }
}

// Professional button with shadows and gradients
bool ProfessionalButton(const char* label, ImVec2 size, ImVec4 base_color) {
    ImVec2 pos = ImGui::GetCursorScreenPos();
    
    // Draw shadow first (behind button)
    DrawShadow(pos, size, 10.0f, 0.4f);
    
    // Create gradient colors
    ImU32 color_top = ImGui::ColorConvertFloat4ToU32(ImVec4(
        (base_color.x * 1.2f > 1.0f) ? 1.0f : base_color.x * 1.2f,
        (base_color.y * 1.2f > 1.0f) ? 1.0f : base_color.y * 1.2f,
        (base_color.z * 1.2f > 1.0f) ? 1.0f : base_color.z * 1.2f,
        base_color.w
    ));
    ImU32 color_bottom = ImGui::ColorConvertFloat4ToU32(ImVec4(
        base_color.x * 0.8f,
        base_color.y * 0.8f,
        base_color.z * 0.8f,
        base_color.w
    ));
    
    // Draw gradient background
    DrawGradientRect(pos, size, color_top, color_bottom, 10.0f);
    
    // Use invisible button for interaction
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0)); // Transparent
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0, 0, 0, 0));
    
    bool result = ImGui::Button(label, size);
    
    ImGui::PopStyleColor(3);
    return result;
}

// Professional panel with shadow and gradient
void BeginProfessionalPanel(const char* id, ImVec2 size) {
    ImVec2 pos = ImGui::GetCursorScreenPos();
    if (size.x == 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y == 0) size.y = ImGui::GetContentRegionAvail().y;
    
    // Draw shadow behind panel
    DrawShadow(pos, size, 12.0f, 0.3f);
    
    // Draw gradient background
    ImU32 color_top = ImGui::ColorConvertFloat4ToU32(ImVec4(0.16f, 0.17f, 0.20f, 0.95f));
    ImU32 color_bottom = ImGui::ColorConvertFloat4ToU32(ImVec4(0.12f, 0.13f, 0.16f, 0.95f));
    DrawGradientRect(pos, size, color_top, color_bottom, 12.0f);
    
    // Begin child with transparent background
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0)); // Transparent - we drew our own
    ImGui::BeginChild(id, size, false);
}

void EndProfessionalPanel() {
    ImGui::EndChild();
    ImGui::PopStyleColor(1);
}

// Custom button with exact OrcaSlicer colors
bool OrcaButton(const char* label, ImVec2 size, ImVec4 color) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color.x * 1.1f, color.y * 1.1f, color.z * 1.1f, color.w));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color.x * 0.9f, color.y * 0.9f, color.z * 0.9f, color.w));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f)); // White text
    
    bool result = ImGui::Button(label, size);
    
    ImGui::PopStyleColor(4);
    return result;
}

void RenderMainInterface() {
    // Get window size for layout calculations
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 window_size = io.DisplaySize;
    
    // Create main window covering entire screen
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(window_size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    
    if (ImGui::Begin("OrcaSlicer - MakoSlicer Edition", nullptr, 
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | 
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | 
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_MenuBar)) {
        
        // Menu Bar (File, Edit, View, Help)
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                ImGui::MenuItem("New Project", "Ctrl+N");
                ImGui::MenuItem("Import 3MF/STL...", "Ctrl+O");
                ImGui::Separator();
                ImGui::MenuItem("Save Project", "Ctrl+S");
                ImGui::MenuItem("Save Project as...", "Ctrl+Alt+S");
                ImGui::Separator();
                ImGui::MenuItem("Import Config...");
                ImGui::MenuItem("Export Config...");
                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "Ctrl+Q")) {
                    PostQuitMessage(0);
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Edit")) {
                ImGui::MenuItem("Undo", "Ctrl+Z");
                ImGui::MenuItem("Redo", "Ctrl+Y");
                ImGui::Separator();
                ImGui::MenuItem("Copy", "Ctrl+C");
                ImGui::MenuItem("Paste", "Ctrl+V");
                ImGui::MenuItem("Delete", "Del");
                ImGui::Separator();
                ImGui::MenuItem("Select All", "Ctrl+A");
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                ImGui::MenuItem("Zoom to Bed", "Z");
                ImGui::MenuItem("Zoom to Objects", "A");
                ImGui::MenuItem("Zoom to Selection", "Shift+Z");
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help")) {
                ImGui::MenuItem("Keyboard Shortcuts", "Ctrl+F1");
                ImGui::MenuItem("Report an Issue");
                ImGui::Separator();
                if (ImGui::MenuItem("About OrcaSlicer")) {
                    // Show about dialog
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        
        // Tab Bar (Home, Prepare, Preview, Device, Process, Project, Calibration, Auxiliary)
        if (ImGui::BeginTabBar("MainTabs", ImGuiTabBarFlags_None)) {
            const char* tab_names[] = {"Home", "Prepare", "Preview", "Device", "Process", "Project", "Calibration", "Auxiliary"};
            
            for (int i = 0; i < 8; i++) {
                if (ImGui::BeginTabItem(tab_names[i])) {
                    g_app_state.active_tab = i;
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }
        
        // Main content area - Two column layout
        ImVec2 content_size = ImGui::GetContentRegionAvail();
        float sidebar_width = content_size.x * 0.25f; // 25% for right sidebar
        float workspace_width = content_size.x * 0.75f; // 75% for left workspace
        
        // Left workspace (75-80% width)
        ImGui::BeginChild("WorkspaceArea", ImVec2(workspace_width, content_size.y), true);
        {
            // Top action buttons
            ImGui::Spacing();
            ImGui::Indent(10.0f);
            
            // Blue "Slice Plate" button
            if (ProfessionalButton("🔄 Slice Plate", ImVec2(140, 45), ImVec4(0.24f, 0.52f, 0.88f, 1.0f))) {
                // Slice action
            }
            
            ImGui::SameLine();
            
            // Small view control button (24x24)
            if (ImGui::Button("⚙", ImVec2(24, 24))) {
                // View options
            }
            
            ImGui::Unindent(10.0f);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            
            // 3D Viewport area
            ImVec2 viewport_size = ImGui::GetContentRegionAvail();
            ImGui::BeginChild("3DViewport", viewport_size, false);
            {
                // Empty state with helper text (centered)
                ImVec2 text_size = ImGui::CalcTextSize("3D Scene");
                ImVec2 center = ImVec2(viewport_size.x * 0.5f, viewport_size.y * 0.3f);
                
                ImGui::SetCursorPos(ImVec2(center.x - text_size.x * 0.5f, center.y));
                ImGui::Text("3D Scene");
                
                text_size = ImGui::CalcTextSize("Drop 3D models here");
                ImGui::SetCursorPos(ImVec2(center.x - text_size.x * 0.5f, center.y + 25));
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Drop 3D models here");
                
                text_size = ImGui::CalcTextSize("Supported formats: STL, OBJ, 3MF, AMF, PLY");
                ImGui::SetCursorPos(ImVec2(center.x - text_size.x * 0.5f, center.y + 50));
                ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Supported formats: STL, OBJ, 3MF, AMF, PLY");
            }
            ImGui::EndChild();
        }
        ImGui::EndChild();
        
        ImGui::SameLine();
        
        // Professional Right Sidebar with Shadow and Gradient
        BeginProfessionalPanel("SidebarArea", ImVec2(sidebar_width, content_size.y));
        {
            // Green "Print Plate" button at top of sidebar
            ImGui::Spacing();
            if (ProfessionalButton("🖨️ Print Plate", ImVec2(-1, 45), ImVec4(0.30f, 0.69f, 0.31f, 1.0f))) {
                // Print action
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            
            // Objects section
            ImGui::Text("Objects");
            ImGui::Spacing();
            
            // Objects list (empty)
            ImGui::BeginChild("ObjectsList", ImVec2(-1, 120), true);
            {
                if (g_app_state.loaded_models.empty()) {
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No objects loaded");
                } else {
                    for (const auto& model : g_app_state.loaded_models) {
                        ImGui::Text("%s", model.filename.c_str());
                    }
                }
            }
            ImGui::EndChild();
            
            ImGui::Spacing();
            
            // Presets section
            ImGui::Text("Presets");
            ImGui::Spacing();
            
            // Preset dropdown
            const char* presets[] = {"0.20mm Quality", "0.15mm Fine", "0.30mm Draft", "0.10mm Ultra Fine"};
            static int current_preset = 0;
            if (ImGui::Combo("##PresetCombo", &current_preset, presets, IM_ARRAYSIZE(presets))) {
                // Update settings based on preset
            }
            
            ImGui::Spacing();
            
            // Quality section (expanded)
            if (ImGui::CollapsingHeader("Quality", g_app_state.quality_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
                g_app_state.quality_expanded = true;
                
                ImGui::Text("Layer height: %.2f mm", g_app_state.layer_height);
                if (ImGui::SliderFloat("##LayerHeight", &g_app_state.layer_height, 0.05f, 0.4f, "")) {
                    // Layer height changed
                }
                ImGui::Spacing();
            } else {
                g_app_state.quality_expanded = false;
            }
            
            // Strength section (expanded)
            if (ImGui::CollapsingHeader("Strength", g_app_state.strength_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
                g_app_state.strength_expanded = true;
                
                ImGui::Text("Sparse infill: %.0f%%", g_app_state.sparse_infill);
                if (ImGui::SliderFloat("##SparseInfill", &g_app_state.sparse_infill, 0.0f, 100.0f, "")) {
                    // Infill density changed
                }
                ImGui::Spacing();
                
                ImGui::Text("Pattern:");
                const char* patterns[] = {"Grid", "Gyroid", "Lines", "Triangles", "Stars", "Cubic", "Honeycomb"};
                if (ImGui::Combo("##InfillPattern", &g_app_state.infill_pattern, patterns, IM_ARRAYSIZE(patterns))) {
                    // Pattern changed
                }
                ImGui::Spacing();
            } else {
                g_app_state.strength_expanded = false;
            }
            
            // Speed section (collapsed)
            if (ImGui::CollapsingHeader("Speed", g_app_state.speed_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
                g_app_state.speed_expanded = true;
                ImGui::Text("Speed settings would go here");
                ImGui::Spacing();
            } else {
                g_app_state.speed_expanded = false;
            }
            
            // Support section (collapsed)  
            if (ImGui::CollapsingHeader("Support", g_app_state.support_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
                g_app_state.support_expanded = true;
                ImGui::Text("Support settings would go here");
                ImGui::Spacing();
            } else {
                g_app_state.support_expanded = false;
            }
            
            // Advanced section (collapsed)
            if (ImGui::CollapsingHeader("Advanced", g_app_state.advanced_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
                g_app_state.advanced_expanded = true;
                ImGui::Text("Advanced settings would go here");
                ImGui::Spacing();
            } else {
                g_app_state.advanced_expanded = false;
            }
        }
        EndProfessionalPanel();
    }
    ImGui::End();
    
    ImGui::PopStyleVar(3);
}

// Main function
int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
{
    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"OrcaSlicer", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"OrcaSlicer - MakoSlicer Edition", WS_OVERLAPPEDWINDOW, 100, 100, 1400, 950, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking

    // Apply OrcaSlicer theme
    ApplyOrcaSlicerTheme();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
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

        // Handle window being minimized or screen locked
        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
            Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        // Handle window resize (we don't resize the buffers here because we might have multiple ones)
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

        // Render main interface
        RenderMainInterface();

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.13f, 0.14f, 0.17f, 1.00f }; // OrcaSlicer dark background
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        HRESULT hr = g_pSwapChain->Present(1, 0);   // Present with vsync
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Helper functions for D3D11 setup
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
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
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

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0 // From Windows SDK 8.1+ headers
#endif

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_DPICHANGED:
        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DpiEnableScaleViewports) {
            const RECT* suggested_rect = (RECT*)lParam;
            SetWindowPos(hWnd, nullptr, suggested_rect->left, suggested_rect->top, suggested_rect->right - suggested_rect->left, suggested_rect->bottom - suggested_rect->top, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}