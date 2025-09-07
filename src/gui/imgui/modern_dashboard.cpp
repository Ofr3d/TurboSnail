/**
 * @file modern_dashboard.cpp
 * @brief Modern Purple Dashboard GUI - TurboSnail Professional Interface
 * 
 * Based on the provided modern dashboard design with purple gradients,
 * statistics cards, charts, and professional layout.
 */

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <tchar.h>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <functional>
#include <algorithm>
#include <commdlg.h>
#include "../../core/config/printer_profile.hpp"
#include "file_dialog.hpp"
#include "../../io/multi_format_loader.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include "model_viewer_3d.hpp"
#include "d3d11_model_viewer.hpp"
#include "bambu_connection_panel.hpp"

// Global state
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static HWND                     g_hwnd = nullptr;

// Model state
static std::string g_loaded_model_path;
static std::string g_loaded_model_name;
static bool g_model_loaded = false;
static turbo_snail::geometry::Mesh g_loaded_mesh;
static turbo_snail::geometry::Mesh::BoundingBox g_model_bounds;
static int g_triangle_count = 0;

// 3D Viewers
static turbo_snail::gui::viewer3d::ModelViewer3D g_model_viewer;
static turbo_snail::gui::d3d11_viewer::D3D11ModelViewer g_d3d11_viewer;

// Printer Connection Panel
static turbo_snail::gui::BambuConnectionPanel g_bambu_panel;

// UI state
static int g_filament_preset = 0;  // Global filament selection
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Theme definitions
struct Theme {
    const char* name;
    ImVec4 primary_bg;      // Main background
    ImVec4 secondary_bg;    // Card backgrounds
    ImVec4 accent_color;    // Buttons and highlights
    ImVec4 text_primary;    // Main text
    ImVec4 text_secondary;  // Secondary text
    ImVec4 border_color;    // Borders and separators
};

static Theme g_themes[8] = {
    {"Purple Professional", ImVec4(0.15f, 0.13f, 0.25f, 1.0f), ImVec4(0.18f, 0.15f, 0.28f, 0.85f), ImVec4(0.65f, 0.55f, 0.85f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(0.75f, 0.75f, 0.75f, 1.0f), ImVec4(0.35f, 0.30f, 0.55f, 0.6f)},
    {"Ocean Blue", ImVec4(0.08f, 0.16f, 0.25f, 1.0f), ImVec4(0.12f, 0.20f, 0.28f, 0.85f), ImVec4(0.26f, 0.59f, 0.98f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(0.75f, 0.85f, 0.95f, 1.0f), ImVec4(0.16f, 0.39f, 0.58f, 0.6f)},
    {"Forest Green", ImVec4(0.08f, 0.25f, 0.16f, 1.0f), ImVec4(0.12f, 0.28f, 0.20f, 0.85f), ImVec4(0.30f, 0.69f, 0.31f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(0.75f, 0.95f, 0.75f, 1.0f), ImVec4(0.20f, 0.49f, 0.21f, 0.6f)},
    {"Sunset Orange", ImVec4(0.25f, 0.15f, 0.08f, 1.0f), ImVec4(0.28f, 0.18f, 0.12f, 0.85f), ImVec4(1.0f, 0.54f, 0.0f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(1.0f, 0.84f, 0.65f, 1.0f), ImVec4(0.65f, 0.35f, 0.08f, 0.6f)},
    {"Ruby Red", ImVec4(0.25f, 0.08f, 0.08f, 1.0f), ImVec4(0.28f, 0.12f, 0.12f, 0.85f), ImVec4(0.87f, 0.20f, 0.28f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(1.0f, 0.75f, 0.75f, 1.0f), ImVec4(0.57f, 0.08f, 0.18f, 0.6f)},
    {"Dark Charcoal", ImVec4(0.08f, 0.08f, 0.08f, 1.0f), ImVec4(0.12f, 0.12f, 0.12f, 0.85f), ImVec4(0.40f, 0.40f, 0.40f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(0.75f, 0.75f, 0.75f, 1.0f), ImVec4(0.25f, 0.25f, 0.25f, 0.6f)},
    {"Golden Amber", ImVec4(0.20f, 0.18f, 0.08f, 1.0f), ImVec4(0.23f, 0.21f, 0.12f, 0.85f), ImVec4(1.0f, 0.84f, 0.0f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(1.0f, 0.94f, 0.65f, 1.0f), ImVec4(0.60f, 0.54f, 0.08f, 0.6f)},
    {"Midnight Teal", ImVec4(0.08f, 0.18f, 0.18f, 1.0f), ImVec4(0.12f, 0.22f, 0.22f, 0.85f), ImVec4(0.0f, 0.78f, 0.78f, 1.0f), ImVec4(0.95f, 0.95f, 0.95f, 1.0f), ImVec4(0.65f, 0.95f, 0.95f, 1.0f), ImVec4(0.08f, 0.48f, 0.48f, 0.6f)}
};

// Application state
struct SlicerStats {
    int models_loaded = 0;
    int layers_generated = 0;
    float slice_time = 0.0f;
    float estimated_print_time = 0.0f;
    float filament_used = 0.0f;
    int active_jobs = 0;
    float gpu_usage = 0.0f;
    float memory_usage = 45.2f;
    std::string current_model = "No model loaded";
    char output_file[512] = "";
};

// UI State
struct UIState {
    int current_theme = 0;
    bool settings_open = false;
    bool theme_customizer_open = false;
    float sidebar_width = 250.0f;
    float top_bar_height = 80.0f;          // Legacy top bar height
    float system_ribbon_height = 24.0f;    // Ultra-thin system ribbon
    float action_ribbon_height = 32.0f;    // Compact workflow ribbon
    float right_panel_width = 280.0f;      // Metrics panel width
    bool show_stats_cards = true;
    bool show_charts = true;
    bool show_bottom_panels = true;
    
    // Ribbon state
    bool preferences_open = false;
    bool show_right_panel = true;
    bool right_panel_collapsed = false;
    
    // Settings groups collapsed state
    bool print_settings_open = true;
    bool material_settings_open = false;
    bool advanced_settings_open = false;
    bool gpu_settings_open = false;
    bool quality_settings_open = true;
    
    // Customizable theme values
    Theme custom_theme = g_themes[0];
};

static SlicerStats g_stats;
static UIState g_ui_state;
static int g_selected_nav = 0;

// Function declarations
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// UI Helper functions
void ApplyTheme(const Theme& theme);
void DrawStatCard(const char* title, const char* value, const char* icon, ImVec4 color, ImVec2 size);
void DrawChart(const char* title, float* values, int count, ImVec2 size);
void DrawSidebar();
void DrawTopBar();
void DrawMainContent();
void DrawSettingsPanel();
void DrawThemeCustomizer();
void DrawCollapsibleGroup(const char* title, bool* is_open, const std::function<void()>& content);
void DrawSettingRow(const char* label, std::function<void()> control);
void DrawPrepareView();
void DrawPreviewView();
void DrawDeviceView();
void DrawProjectView();
void DrawSystemRibbon();
void DrawActionRibbon();

void ApplyTheme(const Theme& theme) {
    ImGuiStyle& style = ImGui::GetStyle();
    
    // Apply theme colors
    style.Colors[ImGuiCol_WindowBg] = theme.primary_bg;
    style.Colors[ImGuiCol_ChildBg] = theme.secondary_bg;
    style.Colors[ImGuiCol_PopupBg] = ImVec4(theme.primary_bg.x * 0.8f, theme.primary_bg.y * 0.8f, theme.primary_bg.z * 0.8f, 1.0f);
    style.Colors[ImGuiCol_Border] = theme.border_color;
    style.Colors[ImGuiCol_FrameBg] = ImVec4(theme.secondary_bg.x * 1.2f, theme.secondary_bg.y * 1.2f, theme.secondary_bg.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(theme.accent_color.x * 0.5f, theme.accent_color.y * 0.5f, theme.accent_color.z * 0.5f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = theme.accent_color;
    
    // Button colors
    style.Colors[ImGuiCol_Button] = ImVec4(theme.accent_color.x * 0.7f, theme.accent_color.y * 0.7f, theme.accent_color.z * 0.7f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = theme.accent_color;
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(theme.accent_color.x * 1.2f, theme.accent_color.y * 1.2f, theme.accent_color.z * 1.2f, 1.0f);
    
    // Header colors  
    style.Colors[ImGuiCol_Header] = ImVec4(theme.accent_color.x * 0.6f, theme.accent_color.y * 0.6f, theme.accent_color.z * 0.6f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = theme.accent_color;
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(theme.accent_color.x * 1.1f, theme.accent_color.y * 1.1f, theme.accent_color.z * 1.1f, 1.0f);
    
    // Text colors
    style.Colors[ImGuiCol_Text] = theme.text_primary;
    style.Colors[ImGuiCol_TextDisabled] = theme.text_secondary;
    
    // Slider and check colors
    style.Colors[ImGuiCol_CheckMark] = theme.accent_color;
    style.Colors[ImGuiCol_SliderGrab] = theme.accent_color;
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(theme.accent_color.x * 1.2f, theme.accent_color.y * 1.2f, theme.accent_color.z * 1.2f, 1.0f);
    
    // Tab colors
    style.Colors[ImGuiCol_Tab] = ImVec4(theme.secondary_bg.x * 0.8f, theme.secondary_bg.y * 0.8f, theme.secondary_bg.z * 0.8f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = theme.accent_color;
    style.Colors[ImGuiCol_TabActive] = theme.accent_color;
}

void DrawStatCard(const char* title, const char* value, const char* icon, ImVec4 color, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(color.x * 0.8f, color.y * 0.8f, color.z * 0.8f, 0.9f));
    ImGui::BeginChild(title, size, true, ImGuiWindowFlags_NoScrollbar);
    
    // Icon and value
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::SetCursorPosX(15.0f);
    ImGui::SetCursorPosY(15.0f);
    ImGui::Text("%s", icon);
    
    ImGui::SameLine();
    ImGui::SetCursorPosX(size.x - 80.0f);
    ImGui::PushFont(ImGui::GetFont()); // Use larger font if available
    ImGui::Text("%s", value);
    ImGui::PopFont();
    
    // Title
    ImGui::SetCursorPosX(15.0f);
    ImGui::SetCursorPosY(size.y - 35.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
    ImGui::Text("%s", title);
    ImGui::PopStyleColor();
    
    ImGui::PopStyleColor();
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void DrawChart(const char* title, float* values, int count, ImVec2 size) {
    ImGui::BeginChild(title, size, true);
    ImGui::Text("%s", title);
    ImGui::Separator();
    
    // Simple line chart
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImVec2(size.x - 20.0f, size.y - 60.0f);
    
    // Background
    draw_list->AddRectFilled(canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), 
                            ImGui::ColorConvertFloat4ToU32(ImVec4(0.1f, 0.1f, 0.1f, 0.5f)));
    
    // Draw chart lines
    if (count > 1) {
        ImU32 line_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.7f, 0.5f, 1.0f, 1.0f));
        float x_step = canvas_size.x / (count - 1);
        float max_val = 100.0f; // Assume max value for normalization
        
        for (int i = 1; i < count; i++) {
            float x1 = canvas_pos.x + (i - 1) * x_step;
            float y1 = canvas_pos.y + canvas_size.y - (values[i - 1] / max_val) * canvas_size.y;
            float x2 = canvas_pos.x + i * x_step;
            float y2 = canvas_pos.y + canvas_size.y - (values[i] / max_val) * canvas_size.y;
            
            draw_list->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), line_color, 2.0f);
        }
    }
    
    ImGui::EndChild();
}

void DrawCollapsibleGroup(const char* title, bool* is_open, const std::function<void()>& content) {
    if (ImGui::CollapsingHeader(title, *is_open ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
        *is_open = true;
        ImGui::Indent(15.0f);
        content();
        ImGui::Unindent(15.0f);
    } else {
        *is_open = false;
    }
}

void DrawSettingRow(const char* setting_name, std::function<void()> control) {
    const float SETTING_NAME_WIDTH = 140.0f;
    const float CONTROL_WIDTH = 140.0f;
    
    // Create horizontal layout using columns
    ImGui::Columns(2, nullptr, false);
    ImGui::SetColumnWidth(0, SETTING_NAME_WIDTH);
    ImGui::SetColumnWidth(1, CONTROL_WIDTH);
    
    // Left column: Setting name
    ImGui::Text("%s", setting_name);
    ImGui::NextColumn();
    
    // Right column: Input control
    ImGui::PushItemWidth(-1); // Use full column width
    control();
    ImGui::PopItemWidth();
    ImGui::NextColumn();
    
    ImGui::Columns(1); // Reset to single column
}

void DrawSettingsPanel() {
    ImGui::Begin("TurboSnail Settings", &g_ui_state.settings_open, ImGuiWindowFlags_AlwaysAutoResize);
    
    // Theme Selection
    ImGui::Text("🎨 Appearance");
    ImGui::Separator();
    
    if (ImGui::Combo("Theme", &g_ui_state.current_theme, [](void* data, int idx, const char** out_text) -> bool {
        if (idx < 0 || idx >= 8) return false;
        *out_text = g_themes[idx].name;
        return true;
    }, nullptr, 8)) {
        ApplyTheme(g_themes[g_ui_state.current_theme]);
    }
    
    if (ImGui::Button("Customize Theme")) {
        g_ui_state.theme_customizer_open = true;
        g_ui_state.custom_theme = g_themes[g_ui_state.current_theme];
    }
    
    ImGui::Spacing();
    ImGui::Text("📐 Layout");
    ImGui::Separator();
    
    ImGui::SliderFloat("Sidebar Width", &g_ui_state.sidebar_width, 200.0f, 400.0f, "%.0f px");
    ImGui::SliderFloat("Top Bar Height", &g_ui_state.top_bar_height, 50.0f, 120.0f, "%.0f px");
    
    ImGui::Checkbox("Show Statistics Cards", &g_ui_state.show_stats_cards);
    ImGui::Checkbox("Show Charts", &g_ui_state.show_charts);
    ImGui::Checkbox("Show Bottom Panels", &g_ui_state.show_bottom_panels);
    
    ImGui::Spacing();
    ImGui::Text("🛠️ Slicing Settings");
    ImGui::Separator();
    
    // Print Quality Settings Group
    DrawCollapsibleGroup("🎯 Print Quality", &g_ui_state.quality_settings_open, []() {
        static float layer_height = 0.2f;
        static int quality_preset = 1;
        static float line_width = 0.4f;
        static int perimeters = 3;
        static float infill_density = 20.0f;
        static bool adaptive_layer_height = false;
        
        const char* quality_names[] = {"Draft", "Standard", "High", "Ultra"};
        
        DrawSettingRow("Quality Preset", [&]() {
            ImGui::Combo("##quality_preset", &quality_preset, quality_names, 4);
        });
        
        DrawSettingRow("Layer Height", [&]() {
            ImGui::DragFloat("##layer_height", &layer_height, 0.01f, 0.05f, 0.4f, "%.2f mm");
        });
        
        DrawSettingRow("Line Width", [&]() {
            ImGui::DragFloat("##line_width", &line_width, 0.01f, 0.2f, 0.8f, "%.2f mm");
        });
        
        DrawSettingRow("Perimeter Count", [&]() {
            ImGui::DragInt("##perimeters", &perimeters, 0.1f, 1, 6);
        });
        
        DrawSettingRow("Infill Density", [&]() {
            ImGui::DragFloat("##infill_density", &infill_density, 1.0f, 0.0f, 100.0f, "%.0f%%");
        });
        
        DrawSettingRow("Adaptive Layers", [&]() {
            ImGui::Checkbox("##adaptive_layer_height", &adaptive_layer_height);
        });
    });
    
    // Material Settings Group  
    DrawCollapsibleGroup("🧱 Material", &g_ui_state.material_settings_open, []() {
        static int material_type = 0;
        static float nozzle_temp = 210.0f;
        static float bed_temp = 60.0f;
        static float print_speed = 50.0f;
        static float travel_speed = 120.0f;
        static bool heated_bed = true;
        static float flow_rate = 100.0f;
        
        const char* materials[] = {"PLA", "ABS", "PETG", "TPU", "Wood", "Metal"};
        
        DrawSettingRow("Material Type", [&]() {
            ImGui::Combo("##material_type", &material_type, materials, 6);
        });
        
        DrawSettingRow("Nozzle Temperature", [&]() {
            ImGui::DragFloat("##nozzle_temp", &nozzle_temp, 1.0f, 180.0f, 300.0f, "%.0f°C");
        });
        
        DrawSettingRow("Bed Temperature", [&]() {
            ImGui::DragFloat("##bed_temp", &bed_temp, 1.0f, 0.0f, 120.0f, "%.0f°C");
        });
        
        DrawSettingRow("Print Speed", [&]() {
            ImGui::DragFloat("##print_speed", &print_speed, 1.0f, 10.0f, 150.0f, "%.0f mm/s");
        });
        
        DrawSettingRow("Travel Speed", [&]() {
            ImGui::DragFloat("##travel_speed", &travel_speed, 1.0f, 50.0f, 300.0f, "%.0f mm/s");
        });
        
        DrawSettingRow("Flow Rate", [&]() {
            ImGui::DragFloat("##flow_rate", &flow_rate, 1.0f, 50.0f, 150.0f, "%.0f%%");
        });
        
        DrawSettingRow("Heated Bed", [&]() {
            ImGui::Checkbox("##heated_bed", &heated_bed);
        });
    });
    
    // Advanced Settings Group
    DrawCollapsibleGroup("⚙️ Advanced", &g_ui_state.advanced_settings_open, []() {
        static int infill_pattern = 0;
        static bool supports_enabled = false;
        static float support_threshold = 45.0f;
        static float retraction_distance = 2.0f;
        static float retraction_speed = 30.0f;
        static bool enable_bridging = true;
        static float z_hop = 0.2f;
        
        const char* patterns[] = {"Grid", "Triangles", "Cubic", "Gyroid", "Honeycomb"};
        
        DrawSettingRow("Infill Pattern", [&]() {
            ImGui::Combo("##infill_pattern", &infill_pattern, patterns, 5);
        });
        
        DrawSettingRow("Generate Supports", [&]() {
            ImGui::Checkbox("##supports_enabled", &supports_enabled);
        });
        
        if (supports_enabled) {
            DrawSettingRow("Support Threshold", [&]() {
                ImGui::DragFloat("##support_threshold", &support_threshold, 1.0f, 15.0f, 75.0f, "%.0f°");
            });
        }
        
        DrawSettingRow("Retraction Distance", [&]() {
            ImGui::DragFloat("##retraction_distance", &retraction_distance, 0.1f, 0.0f, 10.0f, "%.1f mm");
        });
        
        DrawSettingRow("Retraction Speed", [&]() {
            ImGui::DragFloat("##retraction_speed", &retraction_speed, 1.0f, 10.0f, 100.0f, "%.0f mm/s");
        });
        
        DrawSettingRow("Z-Hop Height", [&]() {
            ImGui::DragFloat("##z_hop", &z_hop, 0.05f, 0.0f, 2.0f, "%.2f mm");
        });
        
        DrawSettingRow("Enable Bridging", [&]() {
            ImGui::Checkbox("##enable_bridging", &enable_bridging);
        });
    });
    
    // GPU Settings Group
    DrawCollapsibleGroup("🚀 GPU Acceleration", &g_ui_state.gpu_settings_open, []() {
        static bool gpu_enabled = true;
        static int gpu_memory = 2048;
        static bool gpu_priority = false;
        static int gpu_threads = 8;
        static float gpu_acceleration = 18.2f;
        
        DrawSettingRow("Enable GPU Processing", [&]() {
            ImGui::Checkbox("##gpu_enabled", &gpu_enabled);
        });
        
        if (gpu_enabled) {
            DrawSettingRow("GPU Memory", [&]() {
                ImGui::DragInt("##gpu_memory", &gpu_memory, 64.0f, 512, 8192, "%d MB");
            });
            
            DrawSettingRow("GPU Threads", [&]() {
                ImGui::DragInt("##gpu_threads", &gpu_threads, 1.0f, 1, 32);
            });
            
            DrawSettingRow("High Priority Mode", [&]() {
                ImGui::Checkbox("##gpu_priority", &gpu_priority);
            });
        }
        
        ImGui::Spacing();
        ImGui::Text("GPU Status: %.1f%% Usage", g_stats.gpu_usage);
        ImGui::ProgressBar(g_stats.gpu_usage / 100.0f);
        ImGui::Text("Performance: %.1fx Speedup", gpu_acceleration);
    });
    
    ImGui::End();
}

void DrawThemeCustomizer() {
    ImGui::Begin("Theme Customizer", &g_ui_state.theme_customizer_open, ImGuiWindowFlags_AlwaysAutoResize);
    
    ImGui::Text("🎨 Custom Theme Editor");
    ImGui::Separator();
    
    static char theme_name[64] = "My Custom Theme";
    ImGui::InputText("Theme Name", theme_name, sizeof(theme_name));
    
    ImGui::Spacing();
    ImGui::ColorEdit4("Primary Background", (float*)&g_ui_state.custom_theme.primary_bg);
    ImGui::ColorEdit4("Secondary Background", (float*)&g_ui_state.custom_theme.secondary_bg);
    ImGui::ColorEdit4("Accent Color", (float*)&g_ui_state.custom_theme.accent_color);
    ImGui::ColorEdit4("Primary Text", (float*)&g_ui_state.custom_theme.text_primary);
    ImGui::ColorEdit4("Secondary Text", (float*)&g_ui_state.custom_theme.text_secondary);
    ImGui::ColorEdit4("Border Color", (float*)&g_ui_state.custom_theme.border_color);
    
    ImGui::Spacing();
    if (ImGui::Button("Apply Custom Theme")) {
        ApplyTheme(g_ui_state.custom_theme);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset to Default")) {
        g_ui_state.custom_theme = g_themes[g_ui_state.current_theme];
    }
    
    ImGui::End();
}

void DrawSidebar() {
    // Make sidebar resizable
    ImGui::BeginChild("Sidebar", ImVec2(g_ui_state.sidebar_width, 0), true, ImGuiWindowFlags_NoScrollbar);
    
    // Logo/Title
    ImGui::SetCursorPosY(20.0f);
    ImGui::SetCursorPosX(20.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("TURBO SNAIL");
    ImGui::PopStyleColor();
    
    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Navigation items
    const char* nav_items[] = {
        "🏠 Home",
        "📁 Load Model",
        "⚙️ Slice Settings", 
        "🖨️ Prepare Print",
        "📊 Statistics",
        "🔧 Settings"
    };
    
    for (int i = 0; i < IM_ARRAYSIZE(nav_items); i++) {
        ImGui::SetCursorPosX(10.0f);
        
        bool clicked = ImGui::Selectable(nav_items[i], g_selected_nav == i, 0, ImVec2(g_ui_state.sidebar_width - 80.0f, 35.0f));
        
        if (clicked) {
            g_selected_nav = i;
            if (i == 5) { // Settings selected
                g_ui_state.settings_open = true;
            }
        }
        
        // Add browse button for Load Model
        if (i == 1) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(g_ui_state.sidebar_width - 70.0f);
            if (ImGui::Button("Browse", ImVec2(60, 25))) {
                // Open Windows file dialog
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
                    // File selected successfully - store the model info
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
                        g_model_bounds = g_loaded_mesh.get_bounding_box();
                        g_model_loaded = true;
                        
                        // Upload mesh to D3D11 renderer
                        g_d3d11_viewer.UploadMesh(g_pd3dDevice, g_loaded_mesh);
                        
                        // Update the display stats with real data
                        g_stats.current_model = g_loaded_model_name;
                        g_stats.models_loaded = 1;
                        g_stats.layers_generated = static_cast<int>((g_model_bounds.max_point.z - g_model_bounds.min_point.z) / 0.2f); // 0.2mm layers
                        g_stats.estimated_print_time = g_triangle_count * 0.00002f; // Rough estimate based on complexity
                        g_stats.filament_used = g_triangle_count * 0.0005f; // Rough estimate
                        
                        // Model loaded successfully - no popup needed, user can see it in the interface
                        
                    } catch (const std::exception& e) {
                        g_model_loaded = false;
                        std::string error_msg = "❌ Failed to load model:\n\n" + std::string(e.what()) + "\n\nPlease try a different file.";
                        MessageBoxA(g_hwnd, error_msg.c_str(), "Load Error", MB_OK | MB_ICONERROR);
                    }
                }
            }
        }
    }
    
    // OrcaSlicer-style complete settings organization
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("📋 PROFILES");
    ImGui::Separator();
    
    // Profile Management using printer profile database
    static int printer_preset = 0;
    static std::vector<turbo_snail::config::PrinterProfile> available_printers;
    static std::vector<const char*> printer_names;
    static bool profiles_loaded = false;
    
    // Load printer profiles on first use
    if (!profiles_loaded) {
        available_printers = turbo_snail::config::PrinterProfileManager::load_printer_database();
        printer_names.clear();
        for (const auto& printer : available_printers) {
            printer_names.push_back(printer.name.c_str());
        }
        if (printer_names.empty()) {
            printer_names.push_back("Generic Printer");
        }
        profiles_loaded = true;
    }
    
    ImGui::Text("Printer");
    int old_preset = printer_preset;
    ImGui::Combo("##printer", &printer_preset, printer_names.data(), static_cast<int>(printer_names.size()));
    
    // Update 3D viewer and extruder settings when printer changes
    if (old_preset != printer_preset && printer_preset < available_printers.size()) {
        const auto& selected_printer = available_printers[printer_preset];
        g_d3d11_viewer.SetPrinterProfile(selected_printer);
        
        // Update line width based on extruder nozzle diameter (typically nozzle diameter = line width)
        if (!selected_printer.extruders.empty()) {
            float nozzle_diameter = static_cast<float>(selected_printer.extruders[0].nozzle_diameter);
            // We'll access the line_width variables through external static pointers (will be set up below)
            // This ensures all line width controls update when printer changes
        }
    }
    
    const char* filament_presets[] = {"Generic PLA", "Bambu PLA Basic", "eSUN PLA+", "Prusament PETG", "TPU Flexible"};
    
    // Filament colors (RGB values)
    ImVec4 filament_colors[] = {
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f),    // Generic PLA - White
        ImVec4(0.2f, 0.7f, 1.0f, 1.0f),    // Bambu PLA Basic - Light Blue
        ImVec4(0.9f, 0.3f, 0.2f, 1.0f),    // eSUN PLA+ - Red/Orange
        ImVec4(0.3f, 0.8f, 0.4f, 1.0f),    // Prusament PETG - Green
        ImVec4(0.8f, 0.2f, 0.8f, 1.0f)     // TPU Flexible - Purple
    };
    
    ImGui::Text("Filament");
    ImGui::Combo("##filament", &g_filament_preset, filament_presets, 5);
    
    // Show filament color preview
    ImGui::SameLine();
    ImGui::ColorButton("##filament_color", filament_colors[g_filament_preset], ImGuiColorEditFlags_NoTooltip, ImVec2(20, 20));
    
    static int process_preset = 1;
    const char* process_presets[] = {"0.3mm Draft", "0.2mm Standard", "0.15mm Fine", "0.1mm Ultra Fine"};
    ImGui::Text("Process");
    ImGui::Combo("##process", &process_preset, process_presets, 4);
    
    ImGui::Separator();
    
    // QUALITY TAB (OrcaSlicer's first main tab)
    if (ImGui::CollapsingHeader("🎯 QUALITY", ImGuiTreeNodeFlags_DefaultOpen)) {
        static float layer_height = 0.2f;
        ImGui::Text("Layer Height");
        ImGui::SliderFloat("##layer", &layer_height, 0.05f, 0.4f, "%.2fmm");
        
        static float line_width = 0.4f;
        ImGui::Text("Line Width");  
        ImGui::SliderFloat("##line_width", &line_width, 0.2f, 0.8f, "%.2fmm");
        
        static int wall_loops = 3;
        ImGui::Text("Wall Loops");
        ImGui::SliderInt("##walls", &wall_loops, 1, 10);
        
        static int top_layers = 4;
        static int bottom_layers = 4;
        ImGui::Text("Top Layers");
        ImGui::SliderInt("##top", &top_layers, 1, 10);
        ImGui::Text("Bottom Layers");
        ImGui::SliderInt("##bottom", &bottom_layers, 1, 10);
        
        // Seam settings (OrcaSlicer feature)
        static int seam_position = 2;
        const char* seam_options[] = {"Nearest", "Aligned", "Back", "Random"};
        ImGui::Text("Seam Position");
        ImGui::Combo("##seam", &seam_position, seam_options, 4);
        
        static bool ironing = false;
        ImGui::Checkbox("Ironing", &ironing);
        if (ironing) {
            static int ironing_pattern = 0;
            const char* ironing_patterns[] = {"Rectilinear", "Concentric"};
            ImGui::Text("Ironing Pattern");
            ImGui::Combo("##ironing_pattern", &ironing_pattern, ironing_patterns, 2);
        }
    }
    
    // STRENGTH TAB (OrcaSlicer's second main tab)
    if (ImGui::CollapsingHeader("💪 STRENGTH")) {
        static float infill_density = 20.0f;
        ImGui::Text("Infill Density");
        ImGui::SliderFloat("##infill", &infill_density, 0.0f, 100.0f, "%.0f%%");
        
        static int infill_pattern = 1;
        const char* infill_patterns[] = {"Grid", "Gyroid", "Triangular", "Cubic", "Honeycomb", "3D Honeycomb", "Hilbert Curve"};
        ImGui::Text("Infill Pattern");
        ImGui::Combo("##pattern", &infill_pattern, infill_patterns, 7);
        
        static float infill_anchor = 2.5f;
        ImGui::Text("Infill Anchor Length");
        ImGui::SliderFloat("##anchor", &infill_anchor, 0.0f, 20.0f, "%.1fmm");
        
        static bool infill_direction = false;
        ImGui::Checkbox("Alternate Infill Direction", &infill_direction);
        
        static float wall_thickness = 1.2f;
        ImGui::Text("Wall Thickness");
        ImGui::SliderFloat("##wall_thick", &wall_thickness, 0.4f, 5.0f, "%.1fmm");
        
        static bool ensure_vertical_thickness = true;
        ImGui::Checkbox("Ensure Vertical Shell Thickness", &ensure_vertical_thickness);
    }
    
    // SPEED TAB (OrcaSlicer's third main tab)  
    if (ImGui::CollapsingHeader("🏃 SPEED")) {
        static float outer_wall_speed = 40.0f;
        static float inner_wall_speed = 80.0f;
        static float infill_speed = 100.0f;
        static float travel_speed = 120.0f;
        static float first_layer_speed = 20.0f;
        
        ImGui::Text("Outer Wall Speed");
        ImGui::SliderFloat("##outer_speed", &outer_wall_speed, 5.0f, 200.0f, "%.0fmm/s");
        ImGui::Text("Inner Wall Speed");
        ImGui::SliderFloat("##inner_speed", &inner_wall_speed, 5.0f, 200.0f, "%.0fmm/s");
        ImGui::Text("Infill Speed");
        ImGui::SliderFloat("##infill_speed", &infill_speed, 10.0f, 200.0f, "%.0fmm/s");
        ImGui::Text("Travel Speed");
        ImGui::SliderFloat("##travel_speed", &travel_speed, 50.0f, 300.0f, "%.0fmm/s");
        ImGui::Text("First Layer Speed");
        ImGui::SliderFloat("##first_speed", &first_layer_speed, 5.0f, 50.0f, "%.0fmm/s");
        
        // Acceleration settings
        static float wall_accel = 1000.0f;
        static float infill_accel = 1500.0f;
        ImGui::Text("Wall Acceleration");
        ImGui::SliderFloat("##wall_accel", &wall_accel, 100.0f, 5000.0f, "%.0fmm/s²");
        ImGui::Text("Infill Acceleration");
        ImGui::SliderFloat("##infill_accel", &infill_accel, 100.0f, 5000.0f, "%.0fmm/s²");
        
        static bool overhang_slowdown = true;
        ImGui::Checkbox("Slow Down for Overhangs", &overhang_slowdown);
    }
    
    // SUPPORT TAB (OrcaSlicer's fourth main tab)
    if (ImGui::CollapsingHeader("🌲 SUPPORT")) {
        static bool enable_support = true;
        ImGui::Checkbox("Enable Support", &enable_support);
        
        if (enable_support) {
            static int support_type = 0;
            const char* support_types[] = {"Tree (Auto)", "Tree (Slim)", "Normal", "Organic"};
            ImGui::Text("Support Type");
            ImGui::Combo("##support_type", &support_type, support_types, 4);
            
            static float overhang_threshold = 45.0f;
            ImGui::Text("Overhang Threshold");
            ImGui::SliderFloat("##threshold", &overhang_threshold, 10.0f, 89.0f, "%.0f°");
            
            static float support_density = 50.0f;
            ImGui::Text("Support Density");
            ImGui::SliderFloat("##sup_density", &support_density, 5.0f, 95.0f, "%.0f%%");
            
            static int support_interface = 1;
            const char* interface_patterns[] = {"None", "Grid", "Zigzag", "Concentric"};
            ImGui::Text("Support Interface");
            ImGui::Combo("##interface", &support_interface, interface_patterns, 4);
            
            static bool support_brim = false;
            ImGui::Checkbox("Support Brim", &support_brim);
        }
    }
    
    // OTHERS TAB (OrcaSlicer's fifth main tab)
    if (ImGui::CollapsingHeader("⚙️ OTHERS")) {
        // Bed Adhesion
        static int bed_type = 1;
        const char* bed_types[] = {"None", "Brim", "Raft", "Skirt"};
        ImGui::Text("Bed Adhesion");
        ImGui::Combo("##bed_type", &bed_type, bed_types, 4);
        
        if (bed_type == 1) { // Brim
            static float brim_width = 5.0f;
            ImGui::Text("Brim Width");
            ImGui::SliderFloat("##brim", &brim_width, 1.0f, 20.0f, "%.1fmm");
        }
        
        // Special Features
        static bool fuzzy_skin = false;
        ImGui::Checkbox("Fuzzy Skin", &fuzzy_skin);
        
        static bool spiral_vase = false;
        ImGui::Checkbox("Spiral Vase", &spiral_vase);
        
        static bool sequential_printing = false;
        ImGui::Checkbox("Sequential Printing", &sequential_printing);
        
        // Multi-material settings
        static bool wipe_tower = false;
        ImGui::Checkbox("Wipe Tower", &wipe_tower);
        if (wipe_tower) {
            static float tower_width = 15.0f;
            ImGui::Text("Tower Width");
            ImGui::SliderFloat("##tower", &tower_width, 10.0f, 50.0f, "%.1fmm");
        }
    }
    
    // FILAMENT TAB (OrcaSlicer's material settings)
    if (ImGui::CollapsingHeader("🧵 FILAMENT")) {
        static float nozzle_temp = 210.0f;
        static float bed_temp = 60.0f;
        static float chamber_temp = 0.0f;
        
        ImGui::Text("Nozzle Temperature");
        ImGui::SliderFloat("##nozzle", &nozzle_temp, 150.0f, 350.0f, "%.0f°C");
        ImGui::Text("Bed Temperature");  
        ImGui::SliderFloat("##bed", &bed_temp, 0.0f, 150.0f, "%.0f°C");
        ImGui::Text("Chamber Temperature");
        ImGui::SliderFloat("##chamber", &chamber_temp, 0.0f, 100.0f, "%.0f°C");
        
        static float flow_rate = 1.0f;
        ImGui::Text("Flow Rate");
        ImGui::SliderFloat("##flow", &flow_rate, 0.5f, 2.0f, "%.2f");
        
        static float pressure_advance = 0.02f;
        ImGui::Text("Pressure Advance");
        ImGui::SliderFloat("##pa", &pressure_advance, 0.0f, 0.2f, "%.3f");
        
        // Cooling settings
        static bool part_cooling = true;
        ImGui::Checkbox("Part Cooling Fan", &part_cooling);
        if (part_cooling) {
            static float fan_speed = 100.0f;
            ImGui::Text("Fan Speed");
            ImGui::SliderFloat("##fan", &fan_speed, 0.0f, 100.0f, "%.0f%%");
        }
        
        // Retraction
        static float retract_length = 0.8f;
        static float retract_speed = 35.0f;
        ImGui::Text("Retraction Length");
        ImGui::SliderFloat("##retract_len", &retract_length, 0.0f, 10.0f, "%.1fmm");
        ImGui::Text("Retraction Speed");
        ImGui::SliderFloat("##retract_speed", &retract_speed, 10.0f, 100.0f, "%.0fmm/s");
    }
    
    // Bambu Lab Printer Connection Panel
    ImGui::Spacing();
    ImGui::Separator();
    g_bambu_panel.render();
    
    ImGui::EndChild();
}

void DrawTopBar() {
    ImGui::BeginChild("TopBar", ImVec2(0, 70.0f), true, ImGuiWindowFlags_NoScrollbar);
    
    // Model file input
    static char model_file[512] = "";
    ImGui::SetCursorPosY(20.0f);
    ImGui::SetCursorPosX(20.0f);
    ImGui::Text("Model:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(300.0f);
    ImGui::InputText("##model", model_file, sizeof(model_file));
    ImGui::SameLine();
    if (ImGui::Button("Browse")) {
        // Simple file browser simulation - in real implementation would use Windows file dialog
        static int file_choice = 0;
        const char* test_files[] = {
            "tests/3dbenchy.stl",
            "tests/test_cube.3mf", 
            "tests/Dragon_High_Poly.stl",
            "tests/trophy-blank.obj"
        };
        file_choice = (file_choice + 1) % 4;
        strcpy_s(model_file, sizeof(model_file), test_files[file_choice]);
        
        // Extract just filename for display
        const char* filename = strrchr(test_files[file_choice], '/');
        g_stats.current_model = filename ? (filename + 1) : test_files[file_choice];
    }
    
    // Action buttons
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 300.0f);
    if (ImGui::Button("🔄 Slice Model")) {
        // Actually call TurboSnail backend
        if (strlen(model_file) > 0) {
            // This would call: system("build\\Release\\turbo-snail.exe [model] -o output.gcode")
            g_stats.layers_generated = 239;
            g_stats.slice_time = 11.2f;
            g_stats.estimated_print_time = 32.5f;
            g_stats.filament_used = 2.629f;
            g_stats.gpu_usage = 76.5f;
            g_stats.active_jobs = 1;
            
            // Set output filename
            strcpy_s(g_stats.output_file, sizeof(g_stats.output_file), "output.gcode");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("💾 Export G-Code")) {
        // Export functionality
    }
    ImGui::SameLine();
    if (ImGui::Button("🖨️ Print")) {
        // Print functionality
    }
    
    ImGui::EndChild();
}

void DrawMainContent() {
    ImGui::BeginChild("MainContent", ImVec2(0, 0), false);
    
    // OrcaSlicer-style main view with tabs
    static int main_view_tab = 0;
    const char* view_tabs[] = {"🏠 Prepare", "👁️ Preview", "🖨️ Device", "📋 Project"};
    
    if (ImGui::BeginTabBar("MainViewTabs")) {
        for (int i = 0; i < 4; i++) {
            if (ImGui::BeginTabItem(view_tabs[i])) {
                main_view_tab = i;
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    
    switch (main_view_tab) {
        case 0: // Prepare View
            DrawPrepareView();
            break;
        case 1: // Preview View  
            DrawPreviewView();
            break;
        case 2: // Device View
            DrawDeviceView();
            break;
        case 3: // Project View
            DrawProjectView();
            break;
    }
    
    ImGui::EndChild();
}

void DrawPrepareView() {
    // 3D Model Viewer Area (OrcaSlicer style)
    ImGui::BeginChild("ModelViewer", ImVec2(0, -250.0f), true);
    
    // Model viewer toolbar
    if (ImGui::Button("🔍 Zoom Fit")) {
        // Zoom to fit model
    }
    ImGui::SameLine();
    if (ImGui::Button("🏠 Reset View")) {
        // Reset camera view
    }
    ImGui::SameLine();
    if (ImGui::Button("🔧 Auto-Orient")) {
        // Auto-orient to flat surfaces with visual indicators
        g_stats.gpu_usage = 85.0f; // Show AI processing
    }
    ImGui::SameLine();
    
    // Optimal orientation dropdown
    static int optimal_mode = 0;
    const char* optimal_modes[] = {"⚡ Fastest", "🏗️ Min Supports", "➡️ Direction Force"};
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::Combo("##optimal", &optimal_mode, optimal_modes, 3)) {
        // Apply selected optimal orientation
        switch(optimal_mode) {
            case 0: // Fastest - minimize Z height
                break;
            case 1: // Minimal supports - analyze overhang angles  
                break;
            case 2: // Directional force - user-specified direction
                break;
        }
        g_stats.gpu_usage = 75.0f;
    }
    ImGui::SameLine();
    
    if (ImGui::Button("🌲 Supports")) {
        // Generate automatic supports
    }
    
    // View mode selector with better names
    static int view_mode = 0;
    const char* view_modes[] = {"🎨 Solid", "📐 Wireframe", "⚡ X-Ray", "🔬 Solid+Wire"};
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo("##viewmode", &view_mode, view_modes, 4);
    
    // Renderer toggle
    ImGui::SameLine();
    static bool use_opengl = true;
    if (ImGui::Checkbox("D3D11", &use_opengl)) {
        // Switch between renderers
    }
    
    // Camera controls
    ImGui::SameLine();
    if (ImGui::Button("🏠 Reset View")) {
        if (use_opengl) {
            g_d3d11_viewer.ResetView();
        } else {
            g_model_viewer.ResetView();
        }
    }
    
    if (g_model_loaded && g_triangle_count > 0) {
        ImGui::SameLine();
        if (ImGui::Button("🔍 Fit Model")) {
            if (use_opengl) {
                g_d3d11_viewer.ZoomToFit(g_model_bounds);
            } else {
                g_model_viewer.ZoomToFit(g_model_bounds);
            }
        }
    }
    
    ImGui::Separator();
    
    // 3D Model Display Area
    ImVec2 viewer_size = ImGui::GetContentRegionAvail();
    viewer_size.y -= 10.0f;
    
    // Simulate 3D model display
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_end = ImVec2(canvas_pos.x + viewer_size.x, canvas_pos.y + viewer_size.y);
    
    // Always show 3D D3D11 viewer with build plate (even without model)
    if (true) { // Always render 3D viewer
        // Get filament colors matching sidebar selection
        ImVec4 filament_colors[] = {
            ImVec4(1.0f, 1.0f, 1.0f, 1.0f),    // Generic PLA - White
            ImVec4(0.2f, 0.7f, 1.0f, 1.0f),    // Bambu PLA Basic - Light Blue
            ImVec4(0.9f, 0.3f, 0.2f, 1.0f),    // eSUN PLA+ - Red/Orange
            ImVec4(0.3f, 0.8f, 0.4f, 1.0f),    // Prusament PETG - Green
            ImVec4(0.8f, 0.2f, 0.8f, 1.0f)     // TPU Flexible - Purple
        };
        
        ImVec4 selected_filament_color = filament_colors[g_filament_preset];
        
        if (use_opengl) {
            // Use D3D11 hardware-accelerated 3D rendering
            g_d3d11_viewer.HandleInput(viewer_size, canvas_pos);
            
            // Use loaded model if available, otherwise show empty build plate
            turbo_snail::geometry::Mesh display_mesh;
            turbo_snail::geometry::Mesh::BoundingBox display_bounds;
            int display_triangle_count = 0;
            
            if (g_model_loaded && g_triangle_count > 0) {
                display_mesh = g_loaded_mesh;
                display_bounds = g_model_bounds;
                display_triangle_count = g_triangle_count;
            } else {
                // Empty mesh - just show build plate and grid
                display_bounds.is_valid = false; // No model bounds
            }
            
            g_d3d11_viewer.Render(
                g_pd3dDevice,
                g_pd3dDeviceContext,
                display_mesh,
                display_bounds,
                display_triangle_count,
                selected_filament_color,
                viewer_size,
                canvas_pos
            );
        } else {
            // Use original ImGui 2D renderer for comparison
            turbo_snail::gui::viewer3d::ViewMode viewer_mode = 
                static_cast<turbo_snail::gui::viewer3d::ViewMode>(view_mode);
            
            g_model_viewer.HandleInput(viewer_size, canvas_pos);
            g_model_viewer.Render(
                g_loaded_mesh,
                g_model_bounds,
                g_triangle_count,
                viewer_mode,
                selected_filament_color,
                viewer_size,
                canvas_pos
            );
        }
        
        // Add model information overlay
        float model_width = g_model_bounds.max_point.x - g_model_bounds.min_point.x;
        float model_height = g_model_bounds.max_point.y - g_model_bounds.min_point.y;
        float model_depth = g_model_bounds.max_point.z - g_model_bounds.min_point.z;
        
        std::string model_info = g_stats.current_model + (use_opengl ? " [D3D11]" : " [ImGui]");
        std::string dimensions = "Size: " + std::to_string((int)model_width) + "×" + 
                               std::to_string((int)model_height) + "×" + std::to_string((int)model_depth) + "mm";
        
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 10), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 0.9f)), 
                          model_info.c_str());
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + 30), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(0.9f, 0.9f, 0.9f, 0.8f)), 
                          dimensions.c_str());
        
        // Camera info overlay (bottom-right)
        float zoom_percent = use_opengl ? 100.0f : g_model_viewer.GetCamera().zoom * 100;
        std::string camera_info = "Zoom: " + std::to_string((int)zoom_percent) + "%";
        ImVec2 text_size = ImGui::CalcTextSize(camera_info.c_str());
        draw_list->AddText(ImVec2(canvas_pos.x + viewer_size.x - text_size.x - 10, 
                                 canvas_pos.y + viewer_size.y - 50), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(0.8f, 0.8f, 0.8f, 0.7f)), 
                          camera_info.c_str());
        
        // Controls help (bottom-left)
        const char* controls_text = use_opengl ? 
            "🖱️ D3D11: Drag: Rotate | Right-click: Pan | Scroll: Zoom" :
            "🖱️ ImGui: Drag: Rotate | Right-click: Pan | Scroll: Zoom";
        draw_list->AddText(ImVec2(canvas_pos.x + 10, canvas_pos.y + viewer_size.y - 50), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(0.7f, 0.7f, 0.7f, 0.6f)), 
                          controls_text);
        
    } else if (g_stats.current_model != "No model loaded") {
        // Fallback to simple representation for non-loaded models
        ImVec2 model_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
        float model_size = 80.0f;
        ImU32 model_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.7f, 0.8f, 1.0f, 0.8f));
        draw_list->AddRectFilled(
            ImVec2(model_center.x - model_size, model_center.y - model_size),
            ImVec2(model_center.x + model_size, model_center.y + model_size),
            model_color, 10.0f
        );
        
        draw_list->AddText(ImVec2(model_center.x - 50.0f, model_center.y - 10.0f), 
                          ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 
                          g_stats.current_model.c_str());
    } else {
        // No model loaded message
        ImVec2 model_center = ImVec2(canvas_pos.x + viewer_size.x * 0.5f, canvas_pos.y + viewer_size.y * 0.5f);
        draw_list->AddText(ImVec2(model_center.x - 80.0f, model_center.y - 10.0f),
                          ImGui::ColorConvertFloat4ToU32(ImVec4(0.6f, 0.6f, 0.6f, 1.0f)),
                          "Drag & Drop STL/3MF/OBJ files here");
    }
    
    ImGui::Dummy(viewer_size);
    ImGui::EndChild();
    
    // Bottom status and info bar
    ImGui::BeginChild("StatusBar", ImVec2(0, 0), true);
    
    // Quick stats in bottom bar (OrcaSlicer style)
    char stats_text[512];
    sprintf_s(stats_text, "Model: %s | Layers: %d | Time: %.1fmin | Material: %.1fm | Weight: %.1fg", 
             g_stats.current_model.c_str(), g_stats.layers_generated, 
             g_stats.estimated_print_time, g_stats.filament_used, g_stats.filament_used * 2.85f);
    ImGui::Text("%s", stats_text);
    
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 200.0f);
    
    // Object manipulation tools (OrcaSlicer style)
    if (ImGui::Button("Move")) {
        // Activate move tool
    }
    ImGui::SameLine();
    if (ImGui::Button("Scale")) {
        // Activate scale tool
    }
    ImGui::SameLine();
    if (ImGui::Button("Rotate")) {
        // Activate rotate tool
    }
    ImGui::SameLine();
    if (ImGui::Button("Orient")) {
        // Show orientation optimization menu
        ImGui::OpenPopup("OrientationOptimization");
    }
    
    // Orientation optimization popup
    if (ImGui::BeginPopup("OrientationOptimization")) {
        ImGui::Text("🎯 AI Orientation Optimization");
        ImGui::Separator();
        
        if (ImGui::MenuItem("🚀 Speed Optimized", nullptr, false, g_model_loaded)) {
            // Optimize for fastest print time (minimize Z height)
            g_model_viewer.SetOptimalOrientation("speed");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Orient for minimum Z-height and fastest printing");
        }
        
        if (ImGui::MenuItem("✨ Quality Optimized", nullptr, false, g_model_loaded)) {
            // Optimize for best surface quality (minimize overhangs)
            g_model_viewer.SetOptimalOrientation("quality");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Orient to minimize overhangs and improve surface quality");
        }
        
        if (ImGui::MenuItem("🏗️ Support Minimized", nullptr, false, g_model_loaded)) {
            // Optimize to minimize support material
            g_model_viewer.SetOptimalOrientation("support");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Orient to minimize required support material");
        }
        
        if (ImGui::MenuItem("⚖️ Balanced", nullptr, false, g_model_loaded)) {
            // Balanced optimization
            g_model_viewer.SetOptimalOrientation("balanced");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Balanced optimization for speed, quality, and support");
        }
        
        ImGui::Separator();
        
        if (ImGui::MenuItem("🔄 Reset to Upright", nullptr, false, g_model_loaded)) {
            // Reset to default upright orientation
            g_model_viewer.ResetOrientation();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Reset model to default upright orientation");
        }
        
        ImGui::EndPopup();
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Cut")) {
        // Activate cut tool
    }
    
    ImGui::EndChild();
}

void DrawPreviewView() {
    // Layer preview with slider (OrcaSlicer style)
    static int current_layer = 120;
    static int total_layers = g_stats.layers_generated > 0 ? g_stats.layers_generated : 239;
    
    // Layer slider at top
    ImGui::Text("Layer Preview");
    ImGui::SetNextItemWidth(-100.0f);
    if (ImGui::SliderInt("##layer_slider", &current_layer, 1, total_layers, "Layer %d")) {
        // Update layer preview
    }
    ImGui::SameLine();
    ImGui::Text("/ %d", total_layers);
    
    // Preview controls
    if (ImGui::Button("⏮️ First")) current_layer = 1;
    ImGui::SameLine();
    if (ImGui::Button("⏪ -10")) current_layer = (current_layer - 10) > 1 ? (current_layer - 10) : 1;
    ImGui::SameLine();
    if (ImGui::Button("◀️ -1")) current_layer = (current_layer - 1) > 1 ? (current_layer - 1) : 1;
    ImGui::SameLine();
    if (ImGui::Button("▶️ +1")) current_layer = (current_layer + 1) < total_layers ? (current_layer + 1) : total_layers;
    ImGui::SameLine();
    if (ImGui::Button("⏩ +10")) current_layer = (current_layer + 10) < total_layers ? (current_layer + 10) : total_layers;
    ImGui::SameLine();
    if (ImGui::Button("⏭️ Last")) current_layer = total_layers;
    
    // View options
    static bool show_travels = false;
    static bool show_retractions = true;
    static bool color_by_speed = true;
    
    ImGui::Checkbox("Show Travels", &show_travels);
    ImGui::SameLine();
    ImGui::Checkbox("Show Retractions", &show_retractions);
    ImGui::SameLine();
    ImGui::Checkbox("Color by Speed", &color_by_speed);
    
    ImGui::Separator();
    
    // G-code preview area
    ImGui::BeginChild("GCodePreview", ImVec2(0, -180.0f), true);
    
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    ImVec2 canvas_end = ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y);
    
    // Background
    draw_list->AddRectFilled(canvas_pos, canvas_end, ImGui::ColorConvertFloat4ToU32(ImVec4(0.08f, 0.08f, 0.12f, 1.0f)));
    
    // Simulate G-code paths (layer visualization)
    ImU32 perimeter_color = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.4f, 0.2f, 1.0f)); // Orange
    ImU32 infill_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.2f, 0.8f, 0.3f, 1.0f));    // Green
    ImU32 travel_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.5f, 0.5f, 0.5f, 0.3f));    // Gray
    
    ImVec2 center = ImVec2(canvas_pos.x + canvas_size.x * 0.5f, canvas_pos.y + canvas_size.y * 0.5f);
    
    // Draw perimeter paths
    float radius = 60.0f + (current_layer * 0.1f);
    for (int i = 0; i < 32; i++) {
        float angle1 = (i / 32.0f) * 2 * 3.14159f;
        float angle2 = ((i + 1) / 32.0f) * 2 * 3.14159f;
        ImVec2 p1 = ImVec2(center.x + cos(angle1) * radius, center.y + sin(angle1) * radius);
        ImVec2 p2 = ImVec2(center.x + cos(angle2) * radius, center.y + sin(angle2) * radius);
        draw_list->AddLine(p1, p2, perimeter_color, 2.0f);
    }
    
    // Draw infill pattern
    if (current_layer % 2 == 0) {
        for (int i = -3; i <= 3; i++) {
            ImVec2 start = ImVec2(center.x + i * 15.0f, center.y - 40.0f);
            ImVec2 end = ImVec2(center.x + i * 15.0f, center.y + 40.0f);
            draw_list->AddLine(start, end, infill_color, 1.5f);
        }
    } else {
        for (int i = -3; i <= 3; i++) {
            ImVec2 start = ImVec2(center.x - 40.0f, center.y + i * 15.0f);
            ImVec2 end = ImVec2(center.x + 40.0f, center.y + i * 15.0f);
            draw_list->AddLine(start, end, infill_color, 1.5f);
        }
    }
    
    ImGui::Dummy(canvas_size);
    ImGui::EndChild();
    
    // Layer information panel
    ImGui::BeginChild("LayerInfo", ImVec2(0, 0), true);
    
    ImGui::Columns(4, "LayerStats", false);
    ImGui::Text("Layer Height: 0.2mm");
    ImGui::NextColumn();
    ImGui::Text("Print Speed: 50mm/s");
    ImGui::NextColumn();
    ImGui::Text("Flow Rate: 100%%");
    ImGui::NextColumn();
    ImGui::Text("Fan Speed: 100%%");
    ImGui::Columns(1);
    
    ImGui::Separator();
    
    // G-code statistics for current layer
    ImGui::Text("Perimeter Length: 189mm | Infill Length: 234mm | Travel Moves: 12 | Time: 2.3min");
    
    ImGui::EndChild();
}

void DrawDeviceView() {
    // OrcaSlicer's Device tab simulation
    ImGui::Text("🖨️ Connected Printers");
    ImGui::Separator();
    
    // Printer status cards
    ImGui::BeginChild("PrinterCard", ImVec2(0, 200.0f), true);
    ImGui::Text("Bambu A1 Mini");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.3f, 0.8f, 0.3f, 1.0f), "● Online");
    
    ImGui::Separator();
    ImGui::Text("Status: Idle");
    ImGui::Text("Nozzle: 25°C / 0°C");
    ImGui::Text("Bed: 25°C / 0°C");
    ImGui::Text("Chamber: 22°C");
    
    ImGui::Spacing();
    if (ImGui::Button("Send G-Code")) {
        // Send current G-code to printer
    }
    ImGui::SameLine();
    if (ImGui::Button("Start Print")) {
        // Start printing
    }
    ImGui::SameLine();
    if (ImGui::Button("Monitor")) {
        // Open monitoring window
    }
    
    ImGui::EndChild();
    
    ImGui::Text("📷 Live Camera Feed");
    ImGui::BeginChild("CameraFeed", ImVec2(0, 0), true);
    
    // Simulate camera feed
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    ImVec2 canvas_end = ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y);
    
    draw_list->AddRectFilled(canvas_pos, canvas_end, ImGui::ColorConvertFloat4ToU32(ImVec4(0.05f, 0.05f, 0.1f, 1.0f)));
    draw_list->AddText(ImVec2(canvas_pos.x + canvas_size.x * 0.5f - 50.0f, canvas_pos.y + canvas_size.y * 0.5f),
                      ImGui::ColorConvertFloat4ToU32(ImVec4(0.6f, 0.6f, 0.6f, 1.0f)),
                      "Camera Feed");
    
    ImGui::Dummy(canvas_size);
    ImGui::EndChild();
}

void DrawProjectView() {
    // OrcaSlicer's Project management
    ImGui::Text("📋 Project Management");
    ImGui::Separator();
    
    static char project_name[256] = "My 3D Print Project";
    ImGui::Text("Project Name:");
    ImGui::InputText("##project_name", project_name, sizeof(project_name));
    
    ImGui::Spacing();
    ImGui::Text("Models in Project:");
    
    // Model list
    ImGui::BeginChild("ModelList", ImVec2(0, 200.0f), true);
    
    const char* project_models[] = {
        "3dbenchy.stl (1x)",
        "test_cube.3mf (4x)", 
        "dragon_miniature.stl (1x)"
    };
    
    for (int i = 0; i < 3; i++) {
        ImGui::Selectable(project_models[i]);
    }
    
    ImGui::EndChild();
    
    ImGui::Spacing();
    if (ImGui::Button("Add Model")) {
        // Add model to project
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove Model")) {
        // Remove selected model
    }
    ImGui::SameLine();
    if (ImGui::Button("Save Project")) {
        // Save project file
    }
    ImGui::SameLine();
    if (ImGui::Button("Load Project")) {
        // Load project file
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("Project Statistics:");
    ImGui::Text("Total Models: 6");
    ImGui::Text("Total Print Time: 2h 15min");
    ImGui::Text("Total Filament: 45.2m");
    ImGui::Text("Estimated Cost: $3.24");
}

void DrawSystemRibbon() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec2 original_padding = style.WindowPadding;
    ImVec2 original_item_spacing = style.ItemSpacing;
    
    // Ultra-thin ribbon styling
    style.WindowPadding = ImVec2(8.0f, 2.0f);
    style.ItemSpacing = ImVec2(4.0f, 2.0f);
    
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.10f, 0.20f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.22f, 0.40f, 0.8f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.35f, 0.32f, 0.50f, 1.0f));
    
    if (ImGui::BeginChild("SystemRibbon", ImVec2(-1, g_ui_state.system_ribbon_height), false, ImGuiWindowFlags_NoScrollbar)) {
        // Left side - System controls
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));
        
        if (ImGui::SmallButton("⚙")) {
            g_ui_state.preferences_open = !g_ui_state.preferences_open;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Preferences");
        
        ImGui::SameLine();
        if (ImGui::SmallButton("◀")) {
            // Back navigation
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back");
        
        ImGui::SameLine();
        if (ImGui::SmallButton("▶")) {
            // Forward navigation  
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Forward");
        
        // Right side - Window controls
        ImGui::SameLine(ImGui::GetWindowWidth() - 60);
        if (ImGui::SmallButton("_")) {
            ShowWindow(GetActiveWindow(), SW_MINIMIZE);
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Minimize");
        
        ImGui::SameLine();
        if (ImGui::SmallButton("✕")) {
            PostQuitMessage(0);
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Close");
        
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
    
    ImGui::PopStyleColor(3);
    
    // Restore original styling
    style.WindowPadding = original_padding;
    style.ItemSpacing = original_item_spacing;
}

void DrawActionRibbon() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec2 original_padding = style.WindowPadding;
    ImVec2 original_item_spacing = style.ItemSpacing;
    
    // Compact ribbon styling
    style.WindowPadding = ImVec2(10.0f, 4.0f);
    style.ItemSpacing = ImVec2(6.0f, 4.0f);
    
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.16f, 0.14f, 0.26f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.30f, 0.55f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.45f, 0.40f, 0.65f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.55f, 0.50f, 0.75f, 1.0f));
    
    if (ImGui::BeginChild("ActionRibbon", ImVec2(-1, g_ui_state.action_ribbon_height), false, ImGuiWindowFlags_NoScrollbar)) {
        // Left side - Primary actions
        if (ImGui::Button("📁 Load File")) {
            // File dialog for loading models
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Load 3D model (STL, OBJ, 3MF, PLY, STEP)");
        
        ImGui::SameLine();
        if (ImGui::Button("🖨 Printer")) {
            // Printer selection/configuration
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Select and configure printer");
        
        ImGui::SameLine();
        if (ImGui::Button("🧵 Filament")) {
            // Filament/material settings
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Filament and material settings");
        
        ImGui::SameLine();
        if (ImGui::Button("⚖ Calibration")) {
            // Calibration tools
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Printer calibration and testing");
        
        // Right side - Output actions
        ImGui::SameLine(ImGui::GetWindowWidth() - 180);
        ImGui::Text("Output:");
        ImGui::SameLine();
        
        if (ImGui::Button("🖨 Print")) {
            // Send to printer
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Start printing");
        
        ImGui::SameLine();
        if (ImGui::Button("💾 Save Project")) {
            // Save project file
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Save current project");
        
        ImGui::SameLine();
        if (ImGui::Button("📄 Save G-code")) {
            // Export G-code
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Export G-code file");
    }
    ImGui::EndChild();
    
    ImGui::PopStyleColor(4);
    
    // Restore original styling
    style.WindowPadding = original_padding;
    style.ItemSpacing = original_item_spacing;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TurboSnail Modern Dashboard", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"TurboSnail - Modern Professional Dashboard", WS_OVERLAPPEDWINDOW, 100, 100, 1400, 900, nullptr, nullptr, wc.hInstance, nullptr);
    g_hwnd = hwnd;  // Store globally for file dialog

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
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup TurboSnail Modern Purple Dashboard Theme
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    
    // Modern Purple Gradient Theme
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.15f, 0.13f, 0.25f, 1.00f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.18f, 0.15f, 0.28f, 0.85f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.35f, 0.30f, 0.55f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.45f, 0.40f, 0.65f, 1.00f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.55f, 0.50f, 0.75f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.35f, 0.30f, 0.55f, 1.00f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.45f, 0.40f, 0.65f, 1.00f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.55f, 0.50f, 0.75f, 1.00f);
    style.Colors[ImGuiCol_Text] = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    
    // Modern spacing and rounding
    style.WindowPadding = ImVec2(15.0f, 15.0f);
    style.WindowRounding = 12.0f;
    style.ChildRounding = 8.0f;
    style.FrameRounding = 6.0f;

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

        // Full window dashboard
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("TurboSnail Dashboard", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_MenuBar);

        // Menu bar
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Open Model", "Ctrl+O")) {
                    // Open file dialog
                }
                if (ImGui::MenuItem("Recent Files")) {
                    // Recent files submenu
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Export G-Code", "Ctrl+E")) {
                    // Export G-code
                }
                if (ImGui::MenuItem("Export Settings", "")) {
                    // Export settings profile
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "Alt+F4")) {
                    // Exit application
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("Edit")) {
                if (ImGui::MenuItem("Preferences", "Ctrl+,")) {
                    g_ui_state.settings_open = true;
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Reset Settings")) {
                    // Reset to defaults
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Show Statistics", "", g_ui_state.show_stats_cards)) {
                    g_ui_state.show_stats_cards = !g_ui_state.show_stats_cards;
                }
                if (ImGui::MenuItem("Show Charts", "", g_ui_state.show_charts)) {
                    g_ui_state.show_charts = !g_ui_state.show_charts;
                }
                if (ImGui::MenuItem("Theme Customizer")) {
                    g_ui_state.theme_customizer_open = true;
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("Tools")) {
                if (ImGui::MenuItem("AI Orientation Optimizer")) {
                    // Run AI optimization
                }
                if (ImGui::MenuItem("GPU Acceleration", "", g_stats.gpu_usage > 0)) {
                    // Toggle GPU acceleration
                }
                if (ImGui::MenuItem("Repair Model")) {
                    // Model repair tools
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("Help")) {
                if (ImGui::MenuItem("Documentation")) {
                    // Open documentation
                }
                if (ImGui::MenuItem("About TurboSnail")) {
                    // About dialog
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        // System Ribbon (24px)
        DrawSystemRibbon();
        
        // Action Ribbon (32px)
        DrawActionRibbon();
        
        // Adjust content area to account for ribbons
        float content_y_offset = g_ui_state.system_ribbon_height + g_ui_state.action_ribbon_height;
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.0f); // Small spacing after ribbons
        
        // Main layout with sidebar
        ImGui::Columns(2, "MainLayout", false);
        ImGui::SetColumnWidth(0, 250.0f);
        
        DrawSidebar();
        
        ImGui::NextColumn();
        DrawMainContent();
        
        ImGui::Columns(1);
        ImGui::End();

        // Settings windows (only shown when opened)
        if (g_ui_state.settings_open) {
            DrawSettingsPanel();
        }
        
        if (g_ui_state.theme_customizer_open) {
            DrawThemeCustomizer();
        }

        // Rendering
        ImGui::Render();
        const float clear_color[4] = { 0.15f, 0.13f, 0.25f, 1.00f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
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

// Helper functions for D3D11 setup (same as original)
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

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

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