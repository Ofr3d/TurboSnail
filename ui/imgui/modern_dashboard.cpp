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
#include "../../engine/config/printer_profile.hpp"
#include "file_dialog.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../engine/geometry/geometry_types.hpp"
#include "model_viewer_3d.hpp"
#include "d3d11_model_viewer.hpp"
#include "bambu_connection_panel.hpp"
#include "minimal_settings.hpp"
#include "../../engine/config/print_config.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/error_handling.hpp"
#include "error_dialog.hpp"
#include "orcaslicer_settings.hpp"

// TurboSnail Integration
#include "turbo_snail_settings_panel.hpp"
#include "turbo_snail_bed_interaction.hpp"
#include "turbo_snail_dashboard_integration.hpp"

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

// OrcaSlicer Settings Panel
static turbo_snail::gui::orca_settings::OrcaSlicerSettingsPanel g_orca_settings;

// Print Configuration and Minimal Settings
static turbo_snail::config::PrintConfig g_print_config;
static std::unique_ptr<turbo_snail::gui::MinimalSettingsManager> g_settings_manager;

// Printer Connection Panel
static turbo_snail::gui::BambuConnectionPanel g_bambu_panel;

// TurboSnail System
static std::unique_ptr<turbo_snail::gui::mako::BedInteractionSystem> g_turbo_snail_bed_system;
static std::unique_ptr<turbo_snail::gui::mako::TurboSnailSettingsPanel> g_turbo_snail_settings_panel;
static bool g_use_turbo_snail_controls = false;        // Toggle between legacy and TurboSnail controls
static bool g_show_turbo_snail_bed_interaction = true; // Show bed interaction system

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

// File management for professional desktop experience
struct RecentFile {
    std::string full_path;
    std::string filename;
    std::string last_modified;
    size_t file_size = 0;
    std::string thumbnail_path; // For future thumbnail support
};

struct FileManagerState {
    std::vector<RecentFile> recent_files;
    std::string last_directory = "";
    bool drag_drop_active = false;
    std::string drag_drop_file = "";
    int max_recent_files = 10;
    
    // File browser enhancements
    bool show_file_preview = true;
    bool show_file_details = true;
    std::vector<std::string> favorite_folders;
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
    float right_panel_width = 320.0f;      // Right Settings panel width (OrcaSlicer style)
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
    
    // Professional desktop UI enhancements
    bool show_tooltips = true;
    bool use_dark_mode = true;
    float ui_scale = 1.0f;
    bool enable_animations = true;
    bool show_status_bar = true;
    std::string status_message = "Ready";
    float status_progress = 0.0f;
    bool is_processing = false;
};

static SlicerStats g_stats;
static UIState g_ui_state;
static FileManagerState g_file_manager;
static int g_selected_nav = 0;

// Function declarations
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// OrcaSlicer Professional Interface Functions
void DrawOrcaLeftSidebar();
void DrawOrcaCentralWorkspace();
void DrawOrcaRightPanel();
void DrawTurboSnailRightPanel();
void DrawPrinterPanel();
void DrawFilamentPanel(); 
void DrawCalibrationPanel();
void DrawSettingsTabBar();
void DrawQualityTab();
void DrawStrengthTab();
void DrawSpeedTab();
void DrawSupportTab();
void DrawAdvancedTab();
void DrawMaterialTab();
void DrawPrintMetrics();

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

// Professional file management functions
void AddRecentFile(const std::string& filepath);
void DrawRecentFilesPanel();
void DrawStatusBar();
void DrawEnhancedFileDialog();
void ShowTooltip(const char* text);
void UpdateStatusMessage(const std::string& message, float progress = -1.0f);
bool HandleDragDrop();
void LoadRecentFiles();
void SaveRecentFiles();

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
    ImGui::BeginChild("Sidebar", ImVec2(g_ui_state.sidebar_width, 0), true);
    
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
        
        bool clicked = ImGui::Selectable(nav_items[i], g_selected_nav == i, 0, ImVec2(g_ui_state.sidebar_width - 20.0f, 35.0f));
        
        if (clicked) {
            g_selected_nav = i;
            
            // Load Model acts as file browser - just like OrcaSlicer
            if (i == 1) {
                // Open Windows file dialog directly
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
                    
                    // Load the actual mesh geometry with comprehensive error handling
                    try {
                        turbo_snail::utils::Logger::instance().info("Loading model: " + g_loaded_model_path);
                        
                        // Load using the multi-format loader for better error reporting
                        turbo_snail::io::MultiFormatLoader loader;
                        turbo_snail::io::LoadingParameters params;
                        params.repair_mesh = true;
                        params.validate_normals = true;
                        params.scale_to_mm = true;
                        
                        auto loaded_model = loader.load_model(g_loaded_model_path, params);
                        
                        if (!loaded_model.is_valid()) {
                            // Report detailed loading error
                            std::string error_details = "Failed to load model";
                            if (!loaded_model.stats.errors.empty()) {
                                error_details = loaded_model.stats.errors.front();
                            }
                            
                            auto error_info = turbo_snail::utils::error_builders::file_loading_error(
                                g_loaded_model_path, error_details);
                            
                            auto recovery = turbo_snail::utils::recovery_strategies::file_loading_fallback(g_loaded_model_path);
                            
                            turbo_snail::utils::ErrorHandler::instance().report_error(error_info, recovery);
                            return;
                        }
                        
                        g_loaded_mesh = loaded_model.mesh;
                        g_triangle_count = static_cast<int>(g_loaded_mesh.triangles.size());
                        g_model_bounds = g_loaded_mesh.get_bounding_box();
                        g_model_loaded = true;
                        
                        // Validate model size and complexity
                        if (g_triangle_count == 0) {
                            turbo_snail::utils::ErrorHandler::instance().report_error(
                                turbo_snail::utils::ErrorCategory::FILE_IO,
                                turbo_snail::utils::ErrorSeverity::ERROR_RECOVERABLE,
                                "Model appears to be empty",
                                "No triangles found in loaded model",
                                "File: " + g_loaded_model_name
                            );
                            g_model_loaded = false;
                            return;
                        }
                        
                        // Warn about very large models
                        if (g_triangle_count > 1000000) {
                            turbo_snail::utils::ErrorHandler::instance().report_error(
                                turbo_snail::utils::ErrorCategory::MEMORY_SYSTEM,
                                turbo_snail::utils::ErrorSeverity::WARNING,
                                "Large model detected (" + std::to_string(g_triangle_count) + " triangles)",
                                "This model may consume significant memory and processing time",
                                "Consider simplifying the model for better performance"
                            );
                        }
                        
                        // Upload mesh to D3D11 renderer with error handling
                        try {
                            g_d3d11_viewer.UploadMesh(g_pd3dDevice, g_loaded_mesh);
                        } catch (const std::exception& e) {
                            auto error_info = turbo_snail::utils::error_builders::gpu_initialization_error(
                                "D3D11 Mesh Upload", e.what());
                            auto recovery = turbo_snail::utils::recovery_strategies::gpu_fallback_to_cpu();
                            turbo_snail::utils::ErrorHandler::instance().report_error(error_info, recovery);
                            // Continue anyway - model is loaded, just rendering may be affected
                        }
                        
                        // Update the display stats with real data
                        g_stats.current_model = g_loaded_model_name;
                        g_stats.models_loaded = 1;
                        g_stats.layers_generated = static_cast<int>((g_model_bounds.max_point.z - g_model_bounds.min_point.z) / 0.2f);
                        g_stats.estimated_print_time = g_triangle_count * 0.00002f;
                        g_stats.filament_used = g_triangle_count * 0.0005f;
                        
                        turbo_snail::utils::Logger::instance().info("Model loaded successfully: " + 
                            std::to_string(g_triangle_count) + " triangles");
                        
                        // Add to recent files for professional desktop experience
                        RecentFile recent_file;
                        recent_file.full_path = g_loaded_model_path;
                        recent_file.filename = g_loaded_model_name;
                        
                        // Get file metadata
                        WIN32_FILE_ATTRIBUTE_DATA fileInfo;
                        if (GetFileAttributesExA(g_loaded_model_path.c_str(), GetFileExInfoStandard, &fileInfo)) {
                            ULARGE_INTEGER size;
                            size.LowPart = fileInfo.nFileSizeLow;
                            size.HighPart = fileInfo.nFileSizeHigh;
                            recent_file.file_size = size.QuadPart;
                            
                            FILETIME localTime;
                            SYSTEMTIME sysTime;
                            FileTimeToLocalFileTime(&fileInfo.ftLastWriteTime, &localTime);
                            FileTimeToSystemTime(&localTime, &sysTime);
                            
                            char timeBuffer[256];
                            sprintf_s(timeBuffer, "%02d/%02d/%04d %02d:%02d", 
                                      sysTime.wMonth, sysTime.wDay, sysTime.wYear, 
                                      sysTime.wHour, sysTime.wMinute);
                            recent_file.last_modified = std::string(timeBuffer);
                        }
                        
                        // Remove existing entry and add to front
                        auto it = std::find_if(g_file_manager.recent_files.begin(), g_file_manager.recent_files.end(),
                            [](const RecentFile& rf) { return rf.full_path == g_loaded_model_path; });
                        if (it != g_file_manager.recent_files.end()) {
                            g_file_manager.recent_files.erase(it);
                        }
                        g_file_manager.recent_files.insert(g_file_manager.recent_files.begin(), recent_file);
                        
                        // Keep only max recent files
                        if (g_file_manager.recent_files.size() > static_cast<size_t>(g_file_manager.max_recent_files)) {
                            g_file_manager.recent_files.resize(g_file_manager.max_recent_files);
                        }
                        
                        // Show success notification
                        turbo_snail::gui::show_quick_info("Model Loaded", 
                            "Successfully loaded " + g_loaded_model_name + " (" + 
                            std::to_string(g_triangle_count) + " triangles)");
                        
                    } catch (const std::exception& e) {
                        g_model_loaded = false;
                        
                        // Use structured error handling instead of simple MessageBox
                        auto error_info = turbo_snail::utils::error_builders::file_loading_error(
                            g_loaded_model_path, e.what());
                        auto recovery = turbo_snail::utils::recovery_strategies::file_loading_fallback(g_loaded_model_path);
                        
                        turbo_snail::utils::ErrorHandler::instance().report_error(error_info, recovery);
                    } catch (...) {
                        g_model_loaded = false;
                        
                        // Handle unknown exceptions
                        turbo_snail::utils::ErrorHandler::instance().report_error(
                            turbo_snail::utils::ErrorCategory::FILE_IO,
                            turbo_snail::utils::ErrorSeverity::ERROR_FATAL,
                            "Unexpected error loading model",
                            "Unknown exception occurred during file loading",
                            "File: " + g_loaded_model_path
                        );
                    }
                }
            } else if (i == 5) { // Settings selected
                g_ui_state.settings_open = true;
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
        try {
            available_printers = turbo_snail::config::PrinterProfileManager::load_printer_database();
            printer_names.clear();
            for (const auto& printer : available_printers) {
                printer_names.push_back(printer.name.c_str());
            }
            if (printer_names.empty()) {
                printer_names.push_back("Generic Printer");
            }
        } catch (const std::exception& e) {
            // Log error but provide fallback
            turbo_snail::utils::Logger::instance().warn(
                "Failed to load printer database: " + std::string(e.what()) + " - using generic printer"
            );
            printer_names.clear();
            printer_names.push_back("Generic Printer");
        } catch (...) {
            // Handle any other exceptions
            turbo_snail::utils::Logger::instance().warn(
                "Unknown error loading printer database - using generic printer"
            );
            printer_names.clear();
            printer_names.push_back("Generic Printer");
        }
        profiles_loaded = true;
    }
    
    ImGui::Text("Printer");
    int old_preset = printer_preset;
    ImGui::Combo("##printer", &printer_preset, printer_names.data(), static_cast<int>(printer_names.size()));
    
    // Update 3D viewer and extruder settings when printer changes (skip on first load)
    if (profiles_loaded && old_preset != printer_preset && printer_preset < available_printers.size()) {
        const auto& selected_printer = available_printers[printer_preset];
        
        // Safely update 3D viewer with error handling
        try {
            g_d3d11_viewer.SetPrinterProfile(selected_printer);
        } catch (const std::exception& e) {
            // Log error but don't crash the application
            turbo_snail::utils::Logger::instance().warn(
                "Failed to set printer profile on 3D viewer: " + std::string(e.what())
            );
        } catch (...) {
            // Handle any other exceptions
            turbo_snail::utils::Logger::instance().warn(
                "Unknown error setting printer profile on 3D viewer"
            );
        }
        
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
    
    // Minimal Text-Based Settings System
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("⚙️ MINIMAL SETTINGS");
    ImGui::Separator();
    if (g_settings_manager) {
        g_settings_manager->render_settings_panel();
    }
    
    // Bambu Lab Printer Connection Panel
    ImGui::Spacing();
    ImGui::Separator();
    
    // RECENT FILES SECTION - Professional desktop experience
    ImGui::Text("📄 RECENT FILES");
    ImGui::Separator();
    
    if (g_file_manager.recent_files.empty()) {
        ImGui::TextDisabled("Recent files will appear here");
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Load a 3D model to see recent files here");
            ImGui::EndTooltip();
        }
    } else {
        // Show up to 5 most recent files
        int display_count = (std::min)(5, static_cast<int>(g_file_manager.recent_files.size()));
        for (int i = 0; i < display_count; ++i) {
            const auto& file = g_file_manager.recent_files[i];
            
            std::string icon = "📄";
            if (file.filename.find(".stl") != std::string::npos) icon = "🔶";
            else if (file.filename.find(".obj") != std::string::npos) icon = "🔷";
            else if (file.filename.find(".3mf") != std::string::npos) icon = "📦";
            
            ImGui::PushID(i);
            if (ImGui::Selectable((icon + " " + file.filename).c_str())) {
                // Load recent file logic would go here
                g_ui_state.status_message = "Loading " + file.filename + "...";
            }
            
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("📁 %s", file.full_path.c_str());
                ImGui::Text("📅 %s", file.last_modified.c_str());
                if (file.file_size > 0) {
                    float size_mb = file.file_size / (1024.0f * 1024.0f);
                    ImGui::Text("📏 %.1f MB", size_mb);
                }
                ImGui::EndTooltip();
            }
            ImGui::PopID();
        }
        
        if (g_file_manager.recent_files.size() > 5) {
            ImGui::TextDisabled("...and %d more", 
                static_cast<int>(g_file_manager.recent_files.size()) - 5);
        }
    }
    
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
        // Actually call TurboSnail backend with OrcaSlicer settings
        if (g_model_loaded && !g_loaded_model_path.empty()) {
            // Get current OrcaSlicer settings
            auto orca_config = g_orca_settings.GetSettings();
            
            // Build command line with all settings
            std::string output_file = "sliced_output.gcode";
            std::string cmd = "build\\Release\\turbo-snail.exe \"" + g_loaded_model_path + "\" -o \"" + output_file + "\"";
            
            // Add OrcaSlicer parameters
            cmd += " -l " + std::to_string(orca_config.layer_height);
            cmd += " --speed " + std::to_string(orca_config.outer_wall_speed);
            cmd += " -i " + std::to_string(orca_config.infill_density / 100.0f);
            cmd += " --nozzle-temp " + std::to_string(orca_config.nozzle_temperature);
            cmd += " --bed-temp " + std::to_string(orca_config.bed_temperature);
            
            if (orca_config.enable_support) {
                cmd += " --support --support-threshold " + std::to_string(orca_config.support_threshold);
            }
            
            cmd += " -v"; // Verbose output
            
            // Execute slicing
            TURBO_LOG_INFO("Slicing with OrcaSlicer settings: {}", cmd);
            
            // Run slicing and update stats
            auto start_time = std::chrono::high_resolution_clock::now();
            int result = system(cmd.c_str());
            auto end_time = std::chrono::high_resolution_clock::now();
            
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
            g_stats.slice_time = duration.count() / 1000.0f;
            
            if (result == 0) {
                // Calculate realistic stats from settings
                g_stats.layers_generated = static_cast<int>(g_model_bounds.max_z / orca_config.layer_height);
                g_stats.estimated_print_time = g_stats.layers_generated * 0.3f; // Minutes
                g_stats.filament_used = g_triangle_count * 0.00001f * orca_config.infill_density; // Rough estimate
                g_stats.gpu_usage = 76.5f;
                g_stats.active_jobs = 1;
                TURBO_LOG_INFO("Slicing completed: {} layers in {:.2f}s", g_stats.layers_generated, g_stats.slice_time);
            } else {
                TURBO_LOG_ERROR("Slicing failed with code: {}", result);
                turbo_snail::gui::ErrorDialog::Show("Slice Error", "Failed to slice the model. Check the log for details.");
            }
        } else {
            turbo_snail::gui::ErrorDialog::Show("No Model", "Please load a 3D model first.");
            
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
    static bool use_opengl = true;  // Force D3D11 renderer for clean solid surfaces
    ImGui::Checkbox("D3D11", &use_opengl);  // Keep enabled but user can disable if needed
    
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
        
        if (true) {  // Force D3D11 renderer for clean solid surfaces without triangle edges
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
            // Launch native Windows file dialog
            OPENFILENAMEA ofn;
            char szFile[260] = {0};
            
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "3D Model Files\0*.stl;*.obj;*.3mf;*.ply;*.step;*.stp\0STL Files\0*.stl\0OBJ Files\0*.obj\0Bambu 3MF\0*.3mf\0PLY Files\0*.ply\0STEP Files\0*.step;*.stp\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            
            if (GetOpenFileNameA(&ofn) == TRUE) {
                std::string selected_file = szFile;
                
                // Load the 3D model
                turbo_snail::io::MultiFormatLoader loader;
                auto result = loader.LoadFile(selected_file);
                
                if (result.success && !result.triangles.empty()) {
                    // Store loaded model data
                    g_loaded_model_path = selected_file;
                    g_loaded_model_name = selected_file.substr(selected_file.find_last_of("/\\") + 1);
                    g_model_loaded = true;
                    g_triangle_count = result.triangles.size();
                    
                    // Update mesh data for 3D viewer
                    g_loaded_mesh.triangles = result.triangles;
                    g_model_bounds = g_loaded_mesh.CalculateBoundingBox();
                    
                    // Initialize 3D viewers with the new model
                    g_model_viewer.SetMesh(g_loaded_mesh);
                    g_d3d11_viewer.SetMesh(g_loaded_mesh.triangles);
                    
                    TURBO_LOG_INFO("Model loaded: {} ({} triangles)", g_loaded_model_name, g_triangle_count);
                } else {
                    TURBO_LOG_ERROR("Failed to load model: {}", selected_file);
                    // Show error dialog
                    turbo_snail::gui::ErrorDialog::Show("Load Error", "Failed to load 3D model file.");
                }
            }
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

// =============================================================================
// PROFESSIONAL ORCASLICER-STYLE INTERFACE IMPLEMENTATION 
// =============================================================================

void DrawOrcaLeftSidebar() {
    ImGui::BeginChild("OrcaLeftSidebar", ImVec2(0, 0), true);
    
    // Object/Scene Controls Header
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("OBJECT CONTROLS");
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Printer Panel (Collapsible)
    DrawPrinterPanel();
    ImGui::Spacing();
    
    // Filament Panel (Collapsible) 
    DrawFilamentPanel();
    ImGui::Spacing();
    
    // Calibration Panel (Collapsible)
    DrawCalibrationPanel();
    ImGui::Spacing();
    
    // Model Tree/List (Future enhancement)
    if (ImGui::CollapsingHeader("Models", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (g_model_loaded) {
            ImGui::Indent();
            ImGui::Text("📦 %s", g_loaded_model_name.c_str());
            ImGui::Text("   Triangles: %d", g_triangle_count);
            ImGui::Text("   Size: %.1fx%.1fx%.1fmm", 
                g_model_bounds.size().x, g_model_bounds.size().y, g_model_bounds.size().z);
            ImGui::Unindent();
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No model loaded");
        }
    }
    
    ImGui::EndChild();
}

void DrawOrcaCentralWorkspace() {
    ImGui::BeginChild("OrcaCentralWorkspace", ImVec2(0, 0), false);
    
    // 3D Scene Toolbar
    if (ImGui::Button("🔍 Fit")) { /* Zoom to fit */ }
    ImGui::SameLine();
    if (ImGui::Button("🏠 Reset")) { /* Reset view */ }
    ImGui::SameLine();
    if (ImGui::Button("🔧 Orient")) { /* Auto-orient */ }
    ImGui::SameLine();

    // TurboSnail Toggle
    if (ImGui::Button(g_use_turbo_snail_controls ? "🎯 Legacy Controls" : "🐙 TurboSnail Controls")) {
        g_use_turbo_snail_controls = !g_use_turbo_snail_controls;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(Current: %s)", g_use_turbo_snail_controls ? "TurboSnail" : "Legacy");
    ImGui::SameLine();

    // View Mode Selector
    static int view_mode = 0;
    const char* view_modes[] = {"🎨 Solid", "📐 Wireframe", "⚡ X-Ray"};
    ImGui::SetNextItemWidth(120.0f);
    ImGui::Combo("##viewmode", &view_mode, view_modes, 3);
    
    ImGui::Separator();
    
    // 3D Viewport Area
    ImGui::BeginChild("3DViewport", ImVec2(0, 0), true);

    // TurboSnail Integration - show advanced bed interaction system
    if (g_use_turbo_snail_controls && g_turbo_snail_bed_system && g_show_turbo_snail_bed_interaction) {
        // Render TurboSnail bed interaction system
        g_turbo_snail_bed_system->render_viewport();
        g_turbo_snail_bed_system->render_tool_actions();
        g_turbo_snail_bed_system->render_model_list();
    }
    else if (g_model_loaded && g_triangle_count > 0) {
        // Show traditional 3D model viewer
        ImVec2 viewer_size = ImGui::GetWindowSize();
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        ImVec4 filament_color = ImVec4(0.65f, 0.55f, 0.85f, 1.0f); // Purple color
        g_d3d11_viewer.Render(g_pd3dDevice, g_pd3dDeviceContext, g_loaded_mesh, g_model_bounds, g_triangle_count, filament_color, viewer_size, canvas_pos);
        
        // Model info overlay
        ImGui::SetCursorPos(ImVec2(10, 10));
        ImGui::BeginChild("InfoOverlay", ImVec2(200, 80), true, ImGuiWindowFlags_NoScrollbar);
        ImGui::Text("Model: %s", g_loaded_model_name.c_str());
        ImGui::Text("Triangles: %d", g_triangle_count);
        ImGui::Text("Dimensions:");
        ImGui::Text("%.1f × %.1f × %.1f mm", 
            g_model_bounds.size().x, g_model_bounds.size().y, g_model_bounds.size().z);
        ImGui::EndChild();
    } else {
        // Build plate visualization
        ImVec2 center = ImVec2(ImGui::GetWindowSize().x * 0.5f, ImGui::GetWindowSize().y * 0.5f);
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        
        // Draw build plate grid
        ImU32 grid_color = ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 0.6f));
        for (int i = 0; i < 20; i++) {
            float x = canvas_pos.x + (i * 20);
            draw_list->AddLine(ImVec2(x, canvas_pos.y), ImVec2(x, canvas_pos.y + 400), grid_color);
        }
        for (int i = 0; i < 20; i++) {
            float y = canvas_pos.y + (i * 20);
            draw_list->AddLine(ImVec2(canvas_pos.x, y), ImVec2(canvas_pos.x + 400, y), grid_color);
        }
        
        // Center text
        ImGui::SetCursorPos(ImVec2(center.x - 60, center.y));
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Load a 3D model to begin");
    }
    
    ImGui::EndChild();
    ImGui::EndChild();
}

void DrawOrcaRightPanel() {
    ImGui::BeginChild("OrcaRightPanel", ImVec2(0, 0), true);

    // Settings/Inspector Header
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("PRINT SETTINGS");
    ImGui::PopStyleColor();
    ImGui::Separator();

    // Tabbed Settings Interface
    DrawSettingsTabBar();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Print Metrics at bottom
    DrawPrintMetrics();

    ImGui::EndChild();
}

void DrawTurboSnailRightPanel() {
    ImGui::BeginChild("TurboSnailRightPanel", ImVec2(0, 0), true);

    // TurboSnail Settings Header
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("🐙 TURBOSNAIL SETTINGS");
    ImGui::PopStyleColor();
    ImGui::Separator();

    // Render TurboSnail settings panel
    if (g_turbo_snail_settings_panel) {
        g_turbo_snail_settings_panel->render();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // TurboSnail-specific metrics
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
    ImGui::Text("MAKOSLICER METRICS");
    ImGui::PopStyleColor();

    if (g_turbo_snail_bed_system) {
        const auto& models = g_turbo_snail_bed_system->get_models();
        auto selected_models = g_turbo_snail_bed_system->get_selected_models();

        ImGui::Text("Models on Bed: %zu", models.size());
        ImGui::Text("Selected: %zu", selected_models.size());
        ImGui::Text("Current Tool: %d", static_cast<int>(g_turbo_snail_bed_system->get_current_tool()));
    }

    ImGui::EndChild();
}

void DrawPrinterPanel() {
    static bool printer_expanded = false;
    
    // Collapsed view by default
    if (ImGui::CollapsingHeader("🖨️ Printer", &printer_expanded)) {
        ImGui::Indent();
        
        // Printer selection
        static int selected_printer = 0;
        const char* printers[] = {"Bambu Lab P1S", "Prusa i3 MK3S", "Ender 3 V2", "Custom Printer"};
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::Combo("Machine", &selected_printer, printers, 4)) {
            // Update printer configuration
        }
        
        // Quick nozzle info
        ImGui::Text("Nozzle: Brass 0.4mm");
        ImGui::Text("Build Volume: 256×256×256mm");
        
        if (ImGui::Button("⚙️ Configure")) {
            // Open detailed printer configuration
        }
        
        ImGui::Unindent();
    }
}

void DrawFilamentPanel() {
    static bool filament_expanded = false;
    
    if (ImGui::CollapsingHeader("🧵 Filament", &filament_expanded)) {
        ImGui::Indent();
        
        // Material selection
        static int selected_material = 0;
        const char* materials[] = {"PLA Generic", "PETG Generic", "ABS Generic", "TPU Generic"};
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::Combo("Material", &selected_material, materials, 4)) {
            // Update material settings
        }
        
        // Quick material info
        ImGui::Text("🌡️ Nozzle: 210°C");
        ImGui::Text("🔥 Bed: 60°C");
        ImGui::Text("🟣 Color: Galaxy Purple");
        
        if (ImGui::Button("⚙️ Configure")) {
            // Open detailed filament configuration
        }
        
        ImGui::Unindent();
    }
}

void DrawCalibrationPanel() {
    static bool calibration_expanded = false;
    
    if (ImGui::CollapsingHeader("⚖️ Calibration", &calibration_expanded)) {
        ImGui::Indent();
        
        ImGui::Text("Progress: 3/9 Complete");
        ImGui::ProgressBar(3.0f/9.0f, ImVec2(-1, 0));
        
        // Calibration status
        ImGui::Text("✅ Temperature");
        ImGui::Text("✅ First Layer");
        ImGui::Text("✅ Flow Rate");
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "⏳ Pressure Advance");
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "⭕ Retraction");
        
        if (ImGui::Button("▶️ Start Next")) {
            // Start next calibration
        }
        
        ImGui::Unindent();
    }
}

void DrawSettingsTabBar() {
    if (ImGui::BeginTabBar("SettingsTabs")) {
        if (ImGui::BeginTabItem("Quality")) {
            DrawQualityTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Strength")) {
            DrawStrengthTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Speed")) {
            DrawSpeedTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Support")) {
            DrawSupportTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Advanced")) {
            DrawAdvancedTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Material")) {
            DrawMaterialTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void DrawQualityTab() {
    ImGui::BeginChild("QualitySettings", ImVec2(0, 200), false);
    
    // Horizontal layout settings (140px + 140px)
    ImGui::Columns(2, "QualityColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Layer Height
    ImGui::Text("Layer Height");
    ImGui::NextColumn();
    static float layer_height = 0.2f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##layer_height", &layer_height, 0.01f, 0.05f, 0.4f, "%.2f mm");
    ImGui::NextColumn();
    
    // Line Width
    ImGui::Text("Line Width");
    ImGui::NextColumn();
    static float line_width = 0.4f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##line_width", &line_width, 0.01f, 0.2f, 0.8f, "%.2f mm");
    ImGui::NextColumn();
    
    // Seam Position
    ImGui::Text("Seam Position");
    ImGui::NextColumn();
    static int seam_pos = 1;
    const char* seam_options[] = {"Nearest", "Aligned", "Back", "Random"};
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo("##seam", &seam_pos, seam_options, 4);
    ImGui::NextColumn();
    
    // Ironing
    ImGui::Text("Ironing");
    ImGui::NextColumn();
    static bool enable_ironing = false;
    ImGui::Checkbox("##ironing", &enable_ironing);
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawStrengthTab() {
    ImGui::BeginChild("StrengthSettings", ImVec2(0, 200), false);
    
    ImGui::Columns(2, "StrengthColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Wall Loops
    ImGui::Text("Wall Loops");
    ImGui::NextColumn();
    static int wall_loops = 3;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragInt("##wall_loops", &wall_loops, 0.1f, 1, 10);
    ImGui::NextColumn();
    
    // Infill Density
    ImGui::Text("Infill Density");
    ImGui::NextColumn();
    static float infill_density = 15.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##infill_density", &infill_density, 1.0f, 0.0f, 100.0f, "%.0f%%");
    ImGui::NextColumn();
    
    // Infill Pattern
    ImGui::Text("Infill Pattern");
    ImGui::NextColumn();
    static int infill_pattern = 2;
    const char* patterns[] = {"Grid", "Honeycomb", "Gyroid", "Cubic", "Tri-hexagon"};
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo("##pattern", &infill_pattern, patterns, 5);
    ImGui::NextColumn();
    
    // Top Layers
    ImGui::Text("Top Layers");
    ImGui::NextColumn();
    static int top_layers = 4;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragInt("##top_layers", &top_layers, 0.1f, 1, 10);
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawSpeedTab() {
    ImGui::BeginChild("SpeedSettings", ImVec2(0, 200), false);
    
    ImGui::Columns(2, "SpeedColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Print Speed
    ImGui::Text("Print Speed");
    ImGui::NextColumn();
    static float print_speed = 50.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##print_speed", &print_speed, 1.0f, 5.0f, 200.0f, "%.0f mm/s");
    ImGui::NextColumn();
    
    // Travel Speed
    ImGui::Text("Travel Speed");
    ImGui::NextColumn();
    static float travel_speed = 150.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##travel_speed", &travel_speed, 5.0f, 50.0f, 300.0f, "%.0f mm/s");
    ImGui::NextColumn();
    
    // First Layer Speed
    ImGui::Text("First Layer Speed");
    ImGui::NextColumn();
    static float first_layer_speed = 30.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##first_speed", &first_layer_speed, 1.0f, 5.0f, 50.0f, "%.0f mm/s");
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawSupportTab() {
    ImGui::BeginChild("SupportSettings", ImVec2(0, 200), false);
    
    ImGui::Columns(2, "SupportColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Generate Support
    ImGui::Text("Generate Support");
    ImGui::NextColumn();
    static bool generate_support = false;
    ImGui::Checkbox("##gen_support", &generate_support);
    ImGui::NextColumn();
    
    // Support Type
    ImGui::Text("Support Type");
    ImGui::NextColumn();
    static int support_type = 1;
    const char* support_types[] = {"Normal", "Tree", "Organic"};
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo("##support_type", &support_type, support_types, 3);
    ImGui::NextColumn();
    
    // Support Density
    ImGui::Text("Support Density");
    ImGui::NextColumn();
    static float support_density = 15.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##support_density", &support_density, 1.0f, 5.0f, 95.0f, "%.0f%%");
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawAdvancedTab() {
    ImGui::BeginChild("AdvancedSettings", ImVec2(0, 200), false);
    
    ImGui::Columns(2, "AdvancedColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Spiral Vase
    ImGui::Text("Spiral Vase");
    ImGui::NextColumn();
    static bool spiral_vase = false;
    ImGui::Checkbox("##spiral", &spiral_vase);
    ImGui::NextColumn();
    
    // Fuzzy Skin
    ImGui::Text("Fuzzy Skin");
    ImGui::NextColumn();
    static bool fuzzy_skin = false;
    ImGui::Checkbox("##fuzzy", &fuzzy_skin);
    ImGui::NextColumn();
    
    // Adaptive Layers
    ImGui::Text("Adaptive Layers");
    ImGui::NextColumn();
    static bool adaptive_layers = false;
    ImGui::Checkbox("##adaptive", &adaptive_layers);
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawMaterialTab() {
    ImGui::BeginChild("MaterialSettings", ImVec2(0, 200), false);
    
    ImGui::Columns(2, "MaterialColumns", false);
    ImGui::SetColumnWidth(0, 140.0f);
    
    // Nozzle Temperature
    ImGui::Text("Nozzle Temp");
    ImGui::NextColumn();
    static float nozzle_temp = 210.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##nozzle_temp", &nozzle_temp, 1.0f, 160.0f, 300.0f, "%.0f°C");
    ImGui::NextColumn();
    
    // Bed Temperature
    ImGui::Text("Bed Temp");
    ImGui::NextColumn();
    static float bed_temp = 60.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##bed_temp", &bed_temp, 1.0f, 0.0f, 120.0f, "%.0f°C");
    ImGui::NextColumn();
    
    // Cooling Fan
    ImGui::Text("Cooling Fan");
    ImGui::NextColumn();
    static float fan_speed = 100.0f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##fan_speed", &fan_speed, 1.0f, 0.0f, 100.0f, "%.0f%%");
    ImGui::NextColumn();
    
    // Retraction
    ImGui::Text("Retraction");
    ImGui::NextColumn();
    static float retraction = 0.8f;
    ImGui::SetNextItemWidth(140.0f);
    ImGui::DragFloat("##retraction", &retraction, 0.1f, 0.0f, 10.0f, "%.1f mm");
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::EndChild();
}

void DrawPrintMetrics() {
    ImGui::BeginChild("PrintMetrics", ImVec2(0, 120), true);
    
    ImGui::Text("PRINT ANALYSIS");
    ImGui::Separator();
    
    // Essential metrics
    ImGui::Text("⏱️ Print Time: 2h 34m");
    ImGui::Text("🧵 Filament: 25.4g (8.7m)");
    ImGui::Text("📐 Layers: 186 × 0.20mm");
    ImGui::Text("💰 Cost: $1.23");
    
    // Quality indicators
    ImGui::Spacing();
    ImGui::Text("🎯 Orientation Score: 8.7/10");
    ImGui::Text("🏗️ Support Required: 15%");
    
    ImGui::EndChild();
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

    // Initialize minimal settings manager
    g_settings_manager = std::make_unique<turbo_snail::gui::MinimalSettingsManager>(g_print_config);

    // Initialize error dialog system
    turbo_snail::gui::initialize_error_dialog_system();

    // Initialize TurboSnail systems
    try {
        auto& logger = turbo_snail::utils::Logger::instance();
        logger.info("🚀 Initializing TurboSnail Systems");

        // Initialize bed interaction system
        g_turbo_snail_bed_system = std::make_unique<turbo_snail::gui::mako::BedInteractionSystem>();
        g_turbo_snail_bed_system->set_bed_size(200.0f, 200.0f, 250.0f); // Standard bed size

        // Initialize settings panel
        g_turbo_snail_settings_panel = std::make_unique<turbo_snail::gui::mako::TurboSnailSettingsPanel>(g_print_config);

        // Set up model change callbacks
        g_turbo_snail_bed_system->set_on_models_changed([]() {
            auto& logger = turbo_snail::utils::Logger::instance();
            logger.debug("Models changed in TurboSnail bed interaction system");
        });

        g_turbo_snail_bed_system->set_on_selection_changed([]() {
            auto& logger = turbo_snail::utils::Logger::instance();
            logger.debug("Selection changed in TurboSnail bed interaction system");
        });

        logger.info("✅ TurboSnail systems initialized successfully");
    }
    catch (const std::exception& e) {
        auto& logger = turbo_snail::utils::Logger::instance();
        logger.error("❌ Failed to initialize TurboSnail systems: " + std::string(e.what()));
    }
    
    // Enable crash reporting
    turbo_snail::utils::ErrorHandler::instance().enable_crash_reporting(true, "turbo_snail_gui_crashes.log");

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
                if (ImGui::MenuItem("Open Model with TurboSnail", "Ctrl+M")) {
                    std::string file_path = turbo_snail::gui::browse_for_file("Supported Files (*.stl;*.obj;*.3mf;*.ply;*.step)\0*.stl;*.obj;*.3mf;*.ply;*.step\0All Files (*.*)\0*.*\0");
                    if (!file_path.empty() && g_turbo_snail_bed_system) {
                        g_turbo_snail_bed_system->add_model(file_path);
                        g_use_turbo_snail_controls = true; // Switch to TurboSnail controls
                    }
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
                ImGui::Separator();
                if (ImGui::MenuItem("Toggle TurboSnail Controls", "Ctrl+M")) {
                    g_use_turbo_snail_controls = !g_use_turbo_snail_controls;
                }
                if (ImGui::MenuItem("Show TurboSnail Bed Interaction", "", g_show_turbo_snail_bed_interaction)) {
                    g_show_turbo_snail_bed_interaction = !g_show_turbo_snail_bed_interaction;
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
        
        // Professional 3-Panel Layout (OrcaSlicer style)
        ImGui::Columns(3, "MainLayout", false);
        ImGui::SetColumnWidth(0, 280.0f);  // Left sidebar - Object/Scene controls
        ImGui::SetColumnWidth(1, ImGui::GetWindowWidth() - 280.0f - g_ui_state.right_panel_width);  // Center - 3D workspace 
        
        // Left Sidebar Panel (280px) - OrcaSlicer Object/Scene controls
        DrawOrcaLeftSidebar();
        
        ImGui::NextColumn();
        // Central Workspace - 3D Scene with build plate
        DrawOrcaCentralWorkspace();
        
        ImGui::NextColumn();
        // Right Settings Panel (320px) - Settings/Inspector with tabs
        if (g_use_turbo_snail_controls && g_turbo_snail_settings_panel) {
            DrawTurboSnailRightPanel();
        } else {
            DrawOrcaRightPanel();
        }
        
        ImGui::Columns(1);
        ImGui::End();

        // Settings windows (only shown when opened)
        if (g_ui_state.settings_open) {
            DrawSettingsPanel();
        }
        
        if (g_ui_state.theme_customizer_open) {
            DrawThemeCustomizer();
        }
        
        // OrcaSlicer Settings Panel - Always show for full functionality
        g_orca_settings.Render();

        // Render error dialogs (this should be last to appear on top)
        turbo_snail::gui::render_error_dialogs();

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
    case WM_KEYDOWN:
        // TurboSnail keyboard shortcuts
        switch (wParam) {
        case 'M': // Ctrl+M to toggle TurboSnail controls
            if (GetKeyState(VK_CONTROL) & 0x8000) {
                g_use_turbo_snail_controls = !g_use_turbo_snail_controls;
                return 0;
            }
            break;
        }
        break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}