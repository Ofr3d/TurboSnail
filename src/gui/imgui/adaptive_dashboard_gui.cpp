/**
 * @file adaptive_dashboard_gui.cpp
 * @brief Adaptive Dashboard GUI with Customizable Themes and Scalable Panels
 */

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <tchar.h>
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <ctime>

#include "integrated_dashboard_backend.hpp"
#include "file_dialog.hpp"

#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif
#ifdef ERROR
#undef ERROR
#endif

// Forward declarations
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();

// DirectX Data
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Color Theme System
enum class ColorTheme {
    PURPLE_MODERN = 0,
    BLUE_PROFESSIONAL = 1,
    GREEN_MATRIX = 2,
    ORANGE_SUNSET = 3,
    RED_GAMING = 4,
    DARK_MINIMAL = 5
};

struct ThemeColors {
    ImVec4 background_start;
    ImVec4 background_end;
    ImVec4 card_bg;
    ImVec4 sidebar_bg;
    ImVec4 text_primary;
    ImVec4 text_secondary;
    ImVec4 accent_primary;
    ImVec4 accent_secondary;
    ImVec4 success_color;
    ImVec4 warning_color;
    ImVec4 error_color;
    std::string name;
};

// Define available themes
static std::map<ColorTheme, ThemeColors> available_themes = {
    {ColorTheme::PURPLE_MODERN, {
        ImVec4(0.29f, 0.18f, 0.59f, 1.0f), // background_start (purple)
        ImVec4(0.15f, 0.10f, 0.30f, 1.0f), // background_end (dark purple)
        ImVec4(0.25f, 0.20f, 0.50f, 0.9f), // card_bg
        ImVec4(0.12f, 0.08f, 0.25f, 1.0f), // sidebar_bg
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f),    // text_primary (white)
        ImVec4(0.8f, 0.8f, 0.9f, 1.0f),    // text_secondary (light gray)
        ImVec4(0.24f, 0.52f, 0.88f, 1.0f), // accent_primary (blue)
        ImVec4(0.30f, 0.69f, 0.31f, 1.0f), // accent_secondary (green)
        ImVec4(0.30f, 0.69f, 0.31f, 1.0f), // success_color
        ImVec4(1.0f, 0.84f, 0.0f, 1.0f),   // warning_color
        ImVec4(0.94f, 0.33f, 0.31f, 1.0f), // error_color
        "Purple Modern"
    }},
    {ColorTheme::BLUE_PROFESSIONAL, {
        ImVec4(0.15f, 0.25f, 0.45f, 1.0f), // Navy blue
        ImVec4(0.08f, 0.12f, 0.22f, 1.0f), // Dark navy
        ImVec4(0.20f, 0.30f, 0.50f, 0.9f), // Card blue
        ImVec4(0.10f, 0.15f, 0.25f, 1.0f), // Sidebar blue
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f),    // White text
        ImVec4(0.8f, 0.85f, 0.9f, 1.0f),   // Light blue text
        ImVec4(0.20f, 0.60f, 1.0f, 1.0f),  // Bright blue accent
        ImVec4(0.0f, 0.8f, 0.8f, 1.0f),    // Cyan accent
        ImVec4(0.0f, 0.8f, 0.4f, 1.0f),    // Green success
        ImVec4(1.0f, 0.7f, 0.0f, 1.0f),    // Orange warning
        ImVec4(1.0f, 0.3f, 0.3f, 1.0f),    // Red error
        "Blue Professional"
    }},
    {ColorTheme::GREEN_MATRIX, {
        ImVec4(0.05f, 0.15f, 0.05f, 1.0f), // Dark green
        ImVec4(0.02f, 0.08f, 0.02f, 1.0f), // Very dark green
        ImVec4(0.10f, 0.25f, 0.10f, 0.9f), // Card green
        ImVec4(0.03f, 0.12f, 0.03f, 1.0f), // Sidebar green
        ImVec4(0.0f, 1.0f, 0.0f, 1.0f),    // Bright green text
        ImVec4(0.4f, 0.8f, 0.4f, 1.0f),    // Light green text
        ImVec4(0.0f, 1.0f, 0.5f, 1.0f),    // Neon green accent
        ImVec4(0.0f, 0.8f, 1.0f, 1.0f),    // Cyan accent
        ImVec4(0.0f, 1.0f, 0.0f, 1.0f),    // Green success
        ImVec4(1.0f, 1.0f, 0.0f, 1.0f),    // Yellow warning
        ImVec4(1.0f, 0.2f, 0.2f, 1.0f),    // Red error
        "Green Matrix"
    }},
    {ColorTheme::ORANGE_SUNSET, {
        ImVec4(0.40f, 0.20f, 0.10f, 1.0f), // Orange
        ImVec4(0.20f, 0.10f, 0.05f, 1.0f), // Dark orange
        ImVec4(0.50f, 0.25f, 0.15f, 0.9f), // Card orange
        ImVec4(0.25f, 0.12f, 0.08f, 1.0f), // Sidebar orange
        ImVec4(1.0f, 0.9f, 0.8f, 1.0f),    // Warm white text
        ImVec4(0.9f, 0.7f, 0.5f, 1.0f),    // Warm gray text
        ImVec4(1.0f, 0.6f, 0.0f, 1.0f),    // Bright orange accent
        ImVec4(1.0f, 0.8f, 0.2f, 1.0f),    // Yellow accent
        ImVec4(0.6f, 0.8f, 0.2f, 1.0f),    // Green success
        ImVec4(1.0f, 0.9f, 0.0f, 1.0f),    // Yellow warning
        ImVec4(1.0f, 0.4f, 0.2f, 1.0f),    // Red error
        "Orange Sunset"
    }},
    {ColorTheme::RED_GAMING, {
        ImVec4(0.30f, 0.05f, 0.10f, 1.0f), // Dark red
        ImVec4(0.15f, 0.02f, 0.05f, 1.0f), // Very dark red
        ImVec4(0.40f, 0.10f, 0.15f, 0.9f), // Card red
        ImVec4(0.20f, 0.05f, 0.08f, 1.0f), // Sidebar red
        ImVec4(1.0f, 0.9f, 0.9f, 1.0f),    // Off-white text
        ImVec4(0.9f, 0.7f, 0.7f, 1.0f),    // Light red text
        ImVec4(1.0f, 0.2f, 0.4f, 1.0f),    // Bright red accent
        ImVec4(1.0f, 0.5f, 0.0f, 1.0f),    // Orange accent
        ImVec4(0.4f, 1.0f, 0.4f, 1.0f),    // Green success
        ImVec4(1.0f, 0.8f, 0.0f, 1.0f),    // Yellow warning
        ImVec4(1.0f, 0.0f, 0.3f, 1.0f),    // Bright red error
        "Red Gaming"
    }},
    {ColorTheme::DARK_MINIMAL, {
        ImVec4(0.12f, 0.12f, 0.12f, 1.0f), // Dark gray
        ImVec4(0.06f, 0.06f, 0.06f, 1.0f), // Very dark gray
        ImVec4(0.18f, 0.18f, 0.18f, 0.9f), // Card gray
        ImVec4(0.08f, 0.08f, 0.08f, 1.0f), // Sidebar gray
        ImVec4(0.95f, 0.95f, 0.95f, 1.0f), // Light gray text
        ImVec4(0.7f, 0.7f, 0.7f, 1.0f),    // Medium gray text
        ImVec4(0.4f, 0.7f, 1.0f, 1.0f),    // Blue accent
        ImVec4(0.8f, 0.8f, 0.8f, 1.0f),    // Light gray accent
        ImVec4(0.4f, 0.8f, 0.4f, 1.0f),    // Green success
        ImVec4(1.0f, 0.8f, 0.0f, 1.0f),    // Yellow warning
        ImVec4(1.0f, 0.4f, 0.4f, 1.0f),    // Red error
        "Dark Minimal"
    }}
};

// Panel Layout System
struct PanelLayout {
    float statistics_panel_height = 120.0f;
    float sidebar_width = 220.0f;
    bool sidebar_expanded = true;
    float left_main_width_ratio = 0.65f;  // 65% left, 35% right
    float system_overview_height = 400.0f;
    float model_info_height = 200.0f;
    float performance_height = 200.0f;
    float queue_height = 200.0f;
    float status_height = 200.0f;
    
    // Minimum sizes to prevent panels from becoming unusable
    const float MIN_PANEL_HEIGHT = 80.0f;
    const float MIN_PANEL_WIDTH = 150.0f;
    const float MIN_SIDEBAR_WIDTH = 60.0f;
    const float MAX_SIDEBAR_WIDTH = 400.0f;
};

// TurboSnail Dashboard State
struct TurboSnailDashboard {
    // Theme and layout
    ColorTheme current_theme = ColorTheme::PURPLE_MODERN;
    PanelLayout layout;
    bool show_theme_selector = false;
    
    // Navigation state
    int selected_nav_item = 0;
    
    // Statistics
    int models_loaded = 47;
    int prints_completed = 1234;
    double total_print_time = 5678.5; // hours
    double filament_used = 15678.2; // meters
    int active_jobs = 3;
    
    // Current model info
    std::string current_model = "3D_Benchy.stl";
    int triangles = 225706;
    double model_volume = 15.8; // cm³
    std::string dimensions = "60.0 x 31.0 x 48.0 mm";
    
    // Slicing stats
    double last_slice_time = 10.22; // seconds
    int layers_generated = 239;
    int gcode_lines = 267847;
    std::string estimated_time = "30 min";
    
    // System status
    bool gpu_acceleration = true;
    std::string slicer_version = "TurboSnail v1.0.0";
    double cpu_usage = 15.2; // percent
    double memory_usage = 68.4; // percent
};

static TurboSnailDashboard dashboard_state;

void ApplyTheme(ColorTheme theme) {
    ImGuiStyle& style = ImGui::GetStyle();
    const ThemeColors& colors = available_themes[theme];
    
    // Apply color scheme
    style.Colors[ImGuiCol_WindowBg] = colors.background_end;
    style.Colors[ImGuiCol_ChildBg] = colors.card_bg;
    style.Colors[ImGuiCol_PopupBg] = colors.sidebar_bg;
    style.Colors[ImGuiCol_Border] = ImVec4(colors.accent_primary.x, colors.accent_primary.y, colors.accent_primary.z, 0.5f);
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(colors.card_bg.x, colors.card_bg.y, colors.card_bg.z, 0.8f);
    style.Colors[ImGuiCol_FrameBgHovered] = colors.accent_primary;
    style.Colors[ImGuiCol_FrameBgActive] = colors.accent_primary;
    style.Colors[ImGuiCol_TitleBg] = colors.sidebar_bg;
    style.Colors[ImGuiCol_TitleBgActive] = colors.accent_primary;
    style.Colors[ImGuiCol_TitleBgCollapsed] = colors.sidebar_bg;
    style.Colors[ImGuiCol_MenuBarBg] = colors.sidebar_bg;
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.1f, 0.1f, 0.1f, 0.3f);
    style.Colors[ImGuiCol_ScrollbarGrab] = colors.accent_primary;
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(colors.accent_primary.x * 1.2f, colors.accent_primary.y * 1.2f, colors.accent_primary.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_CheckMark] = colors.success_color;
    style.Colors[ImGuiCol_SliderGrab] = colors.accent_primary;
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_Button] = colors.accent_primary;
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(colors.accent_primary.x * 1.2f, colors.accent_primary.y * 1.2f, colors.accent_primary.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_Header] = colors.accent_primary;
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(colors.accent_primary.x * 1.2f, colors.accent_primary.y * 1.2f, colors.accent_primary.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_Separator] = ImVec4(colors.accent_primary.x, colors.accent_primary.y, colors.accent_primary.z, 0.5f);
    style.Colors[ImGuiCol_SeparatorHovered] = colors.accent_primary;
    style.Colors[ImGuiCol_SeparatorActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_ResizeGrip] = colors.accent_primary;
    style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(colors.accent_primary.x * 1.2f, colors.accent_primary.y * 1.2f, colors.accent_primary.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(colors.accent_primary.x * 1.4f, colors.accent_primary.y * 1.4f, colors.accent_primary.z * 1.4f, 1.0f);
    style.Colors[ImGuiCol_Tab] = colors.sidebar_bg;
    style.Colors[ImGuiCol_TabHovered] = colors.accent_primary;
    style.Colors[ImGuiCol_TabActive] = colors.accent_primary;
    style.Colors[ImGuiCol_TabUnfocused] = colors.sidebar_bg;
    style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(colors.accent_primary.x * 0.7f, colors.accent_primary.y * 0.7f, colors.accent_primary.z * 0.7f, 1.0f);
    style.Colors[ImGuiCol_Text] = colors.text_primary;
    style.Colors[ImGuiCol_TextDisabled] = colors.text_secondary;
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(colors.accent_primary.x, colors.accent_primary.y, colors.accent_primary.z, 0.3f);
    
    // Styling
    style.WindowRounding = 10.0f;
    style.ChildRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 8.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.TabRounding = 6.0f;
    style.WindowPadding = ImVec2(15, 15);
    style.FramePadding = ImVec2(10, 6);
    style.ItemSpacing = ImVec2(12, 8);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.IndentSpacing = 25.0f;
    style.ScrollbarSize = 16.0f;
    style.GrabMinSize = 12.0f;
    
    dashboard_state.current_theme = theme;
}

void DrawThemeSelector() {
    if (!dashboard_state.show_theme_selector) return;
    
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("🎨 Theme Selector", &dashboard_state.show_theme_selector)) {
        ImGui::Text("Choose your preferred color scheme:");
        ImGui::Separator();
        
        for (const auto& theme_pair : available_themes) {
            ColorTheme theme = theme_pair.first;
            const ThemeColors& colors = theme_pair.second;
            
            bool selected = (dashboard_state.current_theme == theme);
            
            // Theme preview rectangle
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
            
            // Draw gradient preview
            draw_list->AddRectFilledMultiColor(
                cursor_pos,
                ImVec2(cursor_pos.x + 30, cursor_pos.y + 20),
                ImGui::ColorConvertFloat4ToU32(colors.background_start),
                ImGui::ColorConvertFloat4ToU32(colors.background_start),
                ImGui::ColorConvertFloat4ToU32(colors.background_end),
                ImGui::ColorConvertFloat4ToU32(colors.background_end)
            );
            
            // Draw accent color squares
            draw_list->AddRectFilled(
                ImVec2(cursor_pos.x + 35, cursor_pos.y + 2),
                ImVec2(cursor_pos.x + 45, cursor_pos.y + 12),
                ImGui::ColorConvertFloat4ToU32(colors.accent_primary)
            );
            draw_list->AddRectFilled(
                ImVec2(cursor_pos.x + 35, cursor_pos.y + 14),
                ImVec2(cursor_pos.x + 45, cursor_pos.y + 22),
                ImGui::ColorConvertFloat4ToU32(colors.accent_secondary)
            );
            
            ImGui::Dummy(ImVec2(50, 20));
            ImGui::SameLine();
            
            if (ImGui::Selectable(colors.name.c_str(), selected)) {
                ApplyTheme(theme);
            }
            
            if (selected) {
                ImGui::SameLine();
                ImGui::Text("✓");
            }
        }
        
        ImGui::Separator();
        if (ImGui::Button("Close")) {
            dashboard_state.show_theme_selector = false;
        }
    }
    ImGui::End();
}

void DrawStatisticCard(const char* title, const char* value, const char* icon, ImVec4 accent_color, float width = 180.0f) {
    ImGui::BeginChild(title, ImVec2(width, dashboard_state.layout.statistics_panel_height - 40), true);
    
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    // Card background with gradient
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    
    draw_list->AddRectFilledMultiColor(
        canvas_pos,
        ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
        ImGui::ColorConvertFloat4ToU32(ImVec4(accent_color.x, accent_color.y, accent_color.z, 0.15f)),
        ImGui::ColorConvertFloat4ToU32(ImVec4(accent_color.x, accent_color.y, accent_color.z, 0.25f)),
        ImGui::ColorConvertFloat4ToU32(ImVec4(accent_color.x, accent_color.y, accent_color.z, 0.25f)),
        ImGui::ColorConvertFloat4ToU32(ImVec4(accent_color.x, accent_color.y, accent_color.z, 0.15f))
    );
    
    // Icon
    ImGui::SetCursorPosX(15);
    ImGui::SetCursorPosY(15);
    ImGui::PushStyleColor(ImGuiCol_Text, accent_color);
    ImGui::Text("%s", icon);
    ImGui::PopStyleColor();
    
    // Value
    ImGui::SameLine();
    ImGui::SetCursorPosX(50);
    ImGui::PushStyleColor(ImGuiCol_Text, colors.text_primary);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::Text("%s", value);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    
    // Title
    ImGui::SetCursorPosX(15);
    ImGui::PushStyleColor(ImGuiCol_Text, colors.text_secondary);
    ImGui::Text("%s", title);
    ImGui::PopStyleColor();
    
    ImGui::EndChild();
}

void DrawResizableStatisticsPanel() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    ImGui::BeginChild("StatisticsPanel", ImVec2(0, dashboard_state.layout.statistics_panel_height), true, ImGuiWindowFlags_NoScrollbar);
    
    // Panel resize handle at bottom
    ImGui::SetCursorPosY(dashboard_state.layout.statistics_panel_height - 20);
    ImGui::Button("═══ Statistics Panel ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.statistics_panel_height += delta;
        dashboard_state.layout.statistics_panel_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                                 std::min(300.0f, dashboard_state.layout.statistics_panel_height));
    }
    
    // Reset cursor for content
    ImGui::SetCursorPosY(10);
    
    // Statistics cards
    float card_width = (ImGui::GetWindowWidth() - 80) / 5.0f;
    DrawStatisticCard("Models Loaded", std::to_string(dashboard_state.models_loaded).c_str(), "🛒", colors.accent_primary, card_width);
    ImGui::SameLine();
    DrawStatisticCard("Prints Complete", std::to_string(dashboard_state.prints_completed).c_str(), "✅", colors.success_color, card_width);
    ImGui::SameLine();
    DrawStatisticCard("Print Time", (std::to_string((int)dashboard_state.total_print_time) + " hrs").c_str(), "⏱️", colors.warning_color, card_width);
    ImGui::SameLine();
    DrawStatisticCard("Filament Used", (std::to_string((int)dashboard_state.filament_used) + " m").c_str(), "🧵", colors.accent_secondary, card_width);
    ImGui::SameLine();
    DrawStatisticCard("Active Jobs", std::to_string(dashboard_state.active_jobs).c_str(), "🔄", colors.success_color, card_width);
    
    ImGui::EndChild();
}

void DrawTopNavigationBar() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    ImGui::BeginChild("TopNav", ImVec2(0, 60), true);
    
    // Gradient background for top bar
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    
    draw_list->AddRectFilledMultiColor(
        ImVec2(canvas_pos.x, canvas_pos.y - 15),
        ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y - 15),
        ImGui::ColorConvertFloat4ToU32(colors.background_start),
        ImGui::ColorConvertFloat4ToU32(colors.background_start),
        ImGui::ColorConvertFloat4ToU32(colors.background_end),
        ImGui::ColorConvertFloat4ToU32(colors.background_end)
    );
    
    // Logo
    ImGui::SetCursorPosY(15);
    ImGui::PushStyleColor(ImGuiCol_Text, colors.text_primary);
    ImGui::Text("🚀 TURBOSNAIL");
    ImGui::PopStyleColor();
    
    // Theme selector button
    ImGui::SameLine();
    ImGui::SetCursorPosX(200);
    if (ImGui::Button("🎨 Theme")) {
        dashboard_state.show_theme_selector = true;
    }
    
    // Core action buttons
    ImGui::SameLine();
    ImGui::SetCursorPosX(300);
    
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    ImGui::PushStyleColor(ImGuiCol_Button, colors.success_color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(colors.success_color.x * 1.2f, colors.success_color.y * 1.2f, colors.success_color.z * 1.2f, 1.0f));
    if (ImGui::Button("📁 Load Model")) {
        // Open native file dialog for model loading
        if (turbo_snail::gui::g_dashboard_backend) {
            auto result = turbo_snail::gui::FileDialog::open_3d_model();
            if (result.success && result.has_files()) {
                std::string selected_file = result.get_first_file();
                bool success = turbo_snail::gui::g_dashboard_backend->load_model(selected_file);
                if (success) {
                    utils::Logger::instance().info("Successfully loaded model: " + selected_file);
                } else {
                    utils::Logger::instance().error("Failed to load model: " + selected_file);
                }
            }
        }
    }
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, colors.accent_primary);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(colors.accent_primary.x * 1.2f, colors.accent_primary.y * 1.2f, colors.accent_primary.z * 1.2f, 1.0f));
    bool can_slice = turbo_snail::gui::g_dashboard_backend && turbo_snail::gui::g_dashboard_backend->current_model;
    if (!can_slice) {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    }
    if (ImGui::Button("🔧 Slice Model") && can_slice) {
        // Open save dialog for G-code output, then start slicing
        auto& backend = *turbo_snail::gui::g_dashboard_backend;
        std::string model_name = backend.current_model_path.substr(
            backend.current_model_path.find_last_of("/\\") + 1);
        
        // Remove extension and add .gcode
        size_t last_dot = model_name.find_last_of('.');
        if (last_dot != std::string::npos) {
            model_name = model_name.substr(0, last_dot);
        }
        model_name += ".gcode";
        
        auto result = turbo_snail::gui::FileDialog::save_gcode(model_name);
        if (result.success && result.has_files()) {
            std::string output_path = result.get_first_file();
            backend.slice_current_model(output_path);
            utils::Logger::instance().info("Started slicing to: " + output_path);
        }
    }
    if (!can_slice) {
        ImGui::PopStyleVar();
    }
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, colors.warning_color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(colors.warning_color.x * 1.2f, colors.warning_color.y * 1.2f, colors.warning_color.z * 1.2f, 1.0f));
    bool has_active_jobs = turbo_snail::gui::g_dashboard_backend && !turbo_snail::gui::g_dashboard_backend->get_active_jobs().empty();
    if (!has_active_jobs) {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    }
    if (ImGui::Button("⏹️ Stop") && has_active_jobs) {
        // Cancel all active jobs
        turbo_snail::gui::dashboard_api::emergency_stop_all_jobs();
    }
    if (!has_active_jobs) {
        ImGui::PopStyleVar();
    }
    ImGui::PopStyleColor(2);
    
    // Search bar
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() * 0.6f);
    ImGui::SetNextItemWidth(200);
    static char search_buffer[256] = "";
    ImGui::InputTextWithHint("##search", "🔍 Search models, presets...", search_buffer, sizeof(search_buffer));
    
    // User controls
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 200);
    ImGui::PushStyleColor(ImGuiCol_Text, colors.warning_color);
    ImGui::Text("🛒");
    ImGui::PopStyleColor();
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, colors.success_color);
    ImGui::Text("💰");
    ImGui::PopStyleColor();
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, colors.accent_primary);
    ImGui::Text("✏️");
    ImGui::PopStyleColor();
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, colors.text_primary);
    ImGui::Text("👤 User");
    ImGui::PopStyleColor();
    
    // Sidebar toggle
    ImGui::SameLine();
    if (ImGui::Button("☰")) {
        dashboard_state.layout.sidebar_expanded = !dashboard_state.layout.sidebar_expanded;
    }
    
    ImGui::EndChild();
}

void DrawResizableSidebar() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    float sidebar_width = dashboard_state.layout.sidebar_expanded ? dashboard_state.layout.sidebar_width : 60.0f;
    
    ImGui::BeginChild("Sidebar", ImVec2(sidebar_width, 0), true);
    
    // Sidebar width resize handle (only when expanded)
    if (dashboard_state.layout.sidebar_expanded) {
        ImGui::SetCursorPosX(sidebar_width - 10);
        ImGui::SetCursorPosY(100);
        ImGui::Button("║", ImVec2(8, 200));
        if (ImGui::IsItemActive()) {
            float delta = ImGui::GetIO().MouseDelta.x;
            dashboard_state.layout.sidebar_width += delta;
            dashboard_state.layout.sidebar_width = std::max(dashboard_state.layout.MIN_SIDEBAR_WIDTH, 
                                                           std::min(dashboard_state.layout.MAX_SIDEBAR_WIDTH, dashboard_state.layout.sidebar_width));
        }
        ImGui::SetCursorPosY(10);
    }
    
    // User profile section
    if (dashboard_state.layout.sidebar_expanded) {
        ImGui::Dummy(ImVec2(0, 10));
        ImGui::SetCursorPosX(15);
        ImGui::PushStyleColor(ImGuiCol_Text, colors.text_primary);
        ImGui::Text("👤 MakoUser");
        ImGui::PopStyleColor();
        ImGui::SetCursorPosX(15);
        ImGui::PushStyleColor(ImGuiCol_Text, colors.text_secondary);
        ImGui::Text("   Advanced");
        ImGui::PopStyleColor();
        ImGui::Separator();
    }
    
    // Navigation items
    const char* nav_items[] = {
        "🏠 Home",
        "📁 Files", 
        "⚙️ Slice Settings",
        "🎨 Materials",
        "🖨️ Printers",
        "📊 Analytics",
        "🔧 Settings"
    };
    
    for (int i = 0; i < 7; i++) {
        bool selected = (dashboard_state.selected_nav_item == i);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, colors.accent_primary);
        }
        
        std::string label = dashboard_state.layout.sidebar_expanded ? nav_items[i] : std::string(1, nav_items[i][0]);
        float button_width = dashboard_state.layout.sidebar_expanded ? sidebar_width - 20 : 40;
        if (ImGui::Button(label.c_str(), ImVec2(button_width, 35))) {
            dashboard_state.selected_nav_item = i;
        }
        
        if (selected) {
            ImGui::PopStyleColor();
        }
    }
    
    // Recent Files section (when Files is selected and sidebar expanded)
    if (dashboard_state.selected_nav_item == 1 && dashboard_state.layout.sidebar_expanded && 
        turbo_snail::gui::g_dashboard_backend) {
        
        ImGui::Separator();
        ImGui::Text("📂 Recent Files");
        
        auto& recent_files = turbo_snail::gui::g_dashboard_backend->recent_files.recent_files;
        
        if (recent_files.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, colors.text_secondary);
            ImGui::Text("   No recent files");
            ImGui::PopStyleColor();
        } else {
            // Show up to 5 most recent files
            int shown = 0;
            for (const auto& file_path : recent_files) {
                if (shown >= 5) break;
                
                std::string filename = file_path.substr(file_path.find_last_of("/\\") + 1);
                std::string truncated = filename.length() > 25 ? 
                    filename.substr(0, 22) + "..." : filename;
                
                std::string button_label = "📄 " + truncated;
                if (ImGui::Button(button_label.c_str(), ImVec2(sidebar_width - 30, 25))) {
                    // Load the selected recent file
                    bool success = turbo_snail::gui::g_dashboard_backend->load_model(file_path);
                    if (success) {
                        utils::Logger::instance().info("Loaded recent file: " + file_path);
                    } else {
                        utils::Logger::instance().error("Failed to load recent file: " + file_path);
                    }
                }
                
                // Tooltip with full path
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", file_path.c_str());
                }
                
                shown++;
            }
            
            // Clear recent files button
            if (ImGui::Button("🗑️ Clear Recent", ImVec2(sidebar_width - 30, 25))) {
                turbo_snail::gui::g_dashboard_backend->recent_files.clear_recent_files();
            }
        }
    }
    
    // Search at bottom if expanded
    if (dashboard_state.layout.sidebar_expanded) {
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 50);
        ImGui::SetNextItemWidth(sidebar_width - 30);
        static char sidebar_search[128] = "";
        ImGui::InputTextWithHint("##sidebarsearch", "🔍 Search", sidebar_search, sizeof(sidebar_search));
    }
    
    ImGui::EndChild();
}

void DrawSliceSettingsPanel() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    if (!turbo_snail::gui::g_dashboard_backend) {
        ImGui::Text("Backend not initialized");
        return;
    }
    
    auto& config_manager = turbo_snail::gui::g_dashboard_backend->config_manager;
    
    ImGui::Text("⚙️ Slice Settings");
    ImGui::Separator();
    
    // Quality Preset Selection
    ImGui::Text("🎯 Quality Preset");
    if (ImGui::BeginCombo("##quality_preset", 
                          config_manager.active_preset ? config_manager.active_preset->name.c_str() : "None")) {
        
        for (auto& preset : config_manager.quality_presets) {
            bool is_selected = (config_manager.active_preset == &preset);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                config_manager.active_preset = &preset;
                utils::Logger::instance().info("Selected quality preset: " + preset.name);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    
    // Material Selection  
    ImGui::Spacing();
    ImGui::Text("🧪 Material");
    if (ImGui::BeginCombo("##material", 
                          config_manager.active_material ? config_manager.active_material->name.c_str() : "None")) {
        
        for (auto& material : config_manager.material_profiles) {
            bool is_selected = (config_manager.active_material == &material);
            if (ImGui::Selectable(material.name.c_str(), is_selected)) {
                config_manager.active_material = &material;
                utils::Logger::instance().info("Selected material: " + material.name);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    
    // Printer Selection
    ImGui::Spacing();
    ImGui::Text("🖨️ Printer");
    if (ImGui::BeginCombo("##printer", 
                          config_manager.active_printer ? config_manager.active_printer->name.c_str() : "None")) {
        
        for (auto& printer : config_manager.printer_profiles) {
            bool is_selected = (config_manager.active_printer == &printer);
            if (ImGui::Selectable(printer.name.c_str(), is_selected)) {
                config_manager.active_printer = &printer;
                utils::Logger::instance().info("Selected printer: " + printer.name);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    
    ImGui::Separator();
    
    // Active settings display (if preset is selected)
    if (config_manager.active_preset) {
        ImGui::Text("📋 Current Settings");
        
        auto& preset = *config_manager.active_preset;
        ImGui::Text("Layer Height: %.2f mm", preset.layer_height);
        ImGui::Text("Print Speed: %.0f mm/s", preset.print_speed);  
        ImGui::Text("Infill Density: %.0f%%", preset.infill_density * 100.0f);
        
        if (config_manager.active_material) {
            auto& material = *config_manager.active_material;
            ImGui::Text("Nozzle Temp: %d°C", material.nozzle_temperature);
            ImGui::Text("Bed Temp: %d°C", material.bed_temperature);
        }
        
        if (config_manager.active_printer) {
            auto& printer = *config_manager.active_printer;
            ImGui::Text("Build Volume: %.0f x %.0f x %.0f mm", 
                       printer.build_volume_x, printer.build_volume_y, printer.build_volume_z);
        }
    }
    
    ImGui::Separator();
    
    // Action buttons
    if (ImGui::Button("💾 Save Configuration")) {
        config_manager.save_all_configurations();
        utils::Logger::instance().info("Configuration saved");
    }
    
    ImGui::SameLine();
    if (ImGui::Button("🔄 Reset to Defaults")) {
        config_manager.reset_to_defaults();
        utils::Logger::instance().info("Configuration reset to defaults");
    }
    
    ImGui::Spacing();
    if (ImGui::Button("➕ Create Custom Preset")) {
        // For now, just create with current settings + timestamp
        std::string preset_name = "Custom " + std::to_string(time(nullptr) % 10000);
        config_manager.create_custom_preset(preset_name);
        utils::Logger::instance().info("Created custom preset: " + preset_name);
    }
}

void DrawAnalyticsPanel() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    if (!turbo_snail::gui::g_dashboard_backend) {
        ImGui::Text("Backend not initialized");
        return;
    }
    
    auto stats = turbo_snail::gui::g_dashboard_backend->get_statistics();
    
    ImGui::Text("📊 Analytics & Statistics");
    ImGui::Separator();
    
    // Performance metrics
    ImGui::Text("🚀 Performance Metrics");
    ImGui::Columns(2, "stats", false);
    
    ImGui::Text("Total Models Processed");
    ImGui::NextColumn();
    ImGui::Text("%d", stats.total_models_loaded);
    ImGui::NextColumn();
    
    ImGui::Text("Successful Slices");
    ImGui::NextColumn();
    ImGui::Text("%d", stats.total_slices_completed);
    ImGui::NextColumn();
    
    ImGui::Text("Success Rate");
    ImGui::NextColumn();
    ImGui::Text("%.1f%%", stats.success_rate);
    ImGui::NextColumn();
    
    ImGui::Text("Total Slicing Time");
    ImGui::NextColumn();
    ImGui::Text("%.1f seconds", stats.total_slicing_time);
    ImGui::NextColumn();
    
    ImGui::Text("Average Slice Time");
    ImGui::NextColumn();
    ImGui::Text("%.1f seconds", stats.average_slice_time);
    ImGui::NextColumn();
    
    ImGui::Text("Fastest Slice");
    ImGui::NextColumn();
    ImGui::Text("%.1f seconds", stats.fastest_slice_time < 1000000.0 ? stats.fastest_slice_time : 0.0);
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    
    ImGui::Separator();
    
    // Production metrics
    ImGui::Text("🏭 Production Metrics");
    ImGui::Columns(2, "production", false);
    
    ImGui::Text("Total Layers Generated");
    ImGui::NextColumn();
    ImGui::Text("%d", stats.total_layers_generated);
    ImGui::NextColumn();
    
    ImGui::Text("Total G-code Lines");
    ImGui::NextColumn();
    ImGui::Text("%d", stats.total_gcode_lines);
    ImGui::NextColumn();
    
    ImGui::Text("Est. Print Time");
    ImGui::NextColumn();
    ImGui::Text("%.1f hours", stats.total_print_time_estimated);
    ImGui::NextColumn();
    
    ImGui::Text("Est. Filament Used");
    ImGui::NextColumn();
    ImGui::Text("%.1f meters", stats.total_filament_estimated / 1000.0);
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    
    ImGui::Separator();
    
    // System information
    auto& metrics = turbo_snail::gui::g_dashboard_backend->system_metrics;
    ImGui::Text("💻 System Status");
    
    ImGui::Text("CPU Usage: %.1f%%", metrics.cpu_usage);
    ImGui::ProgressBar(static_cast<float>(metrics.cpu_usage / 100.0), ImVec2(-1, 0));
    
    ImGui::Text("Memory Usage: %.1f MB", metrics.memory_usage);
    ImGui::ProgressBar(static_cast<float>(metrics.memory_usage / 1024.0), ImVec2(-1, 0)); // Assume 1GB scale
    
    if (metrics.gpu_available) {
        ImGui::Text("GPU Usage: %.1f%%", metrics.gpu_usage);
        ImGui::ProgressBar(static_cast<float>(metrics.gpu_usage / 100.0), ImVec2(-1, 0));
    } else {
        ImGui::Text("GPU: Not Available");
    }
    
    ImGui::Separator();
    
    // Export and reset options
    if (ImGui::Button("📤 Export Statistics")) {
        std::string filename = "turbosnail_stats_" + std::to_string(time(nullptr)) + ".txt";
        turbo_snail::gui::g_dashboard_backend->export_statistics(filename);
        utils::Logger::instance().info("Statistics exported to: " + filename);
    }
    
    ImGui::SameLine();
    if (ImGui::Button("🗑️ Reset Statistics")) {
        turbo_snail::gui::g_dashboard_backend->reset_statistics();
        utils::Logger::instance().info("Statistics reset");
    }
}

void DrawResizableMainDashboard() {
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    // Show different content based on selected navigation item
    if (dashboard_state.selected_nav_item == 2) { // Slice Settings
        DrawSliceSettingsPanel();
        return;
    }
    
    if (dashboard_state.selected_nav_item == 5) { // Analytics
        DrawAnalyticsPanel();
        return;
    }
    
    // Main content area - split into left and right with resizable divider (default dashboard view)
    float window_width = ImGui::GetWindowWidth();
    float left_width = window_width * dashboard_state.layout.left_main_width_ratio;
    float right_width = window_width * (1.0f - dashboard_state.layout.left_main_width_ratio) - 10;
    
    // Left column
    ImGui::BeginChild("LeftColumn", ImVec2(left_width, 0), false);
    
    // System overview panel (resizable)
    ImGui::BeginChild("SystemOverview", ImVec2(0, dashboard_state.layout.system_overview_height), true);
    ImGui::Text("🖥️ System Overview");
    ImGui::Separator();
    
    // Chart area with mock visualization
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    
    // Draw chart background
    draw_list->AddRectFilled(
        canvas_pos,
        ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y - 50),
        ImGui::ColorConvertFloat4ToU32(colors.card_bg)
    );
    
    // Mock chart bars
    for (int i = 0; i < 10; i++) {
        float height = 50 + (i % 3) * 40 + (i % 5) * 20;
        float bar_width = 30;
        float bar_x = canvas_pos.x + 40 + i * 45;
        float bar_y = canvas_pos.y + canvas_size.y - 100 - height;
        
        ImVec4 bar_color = (i % 2 == 0) ? colors.accent_primary : colors.success_color;
        draw_list->AddRectFilled(
            ImVec2(bar_x, bar_y),
            ImVec2(bar_x + bar_width, canvas_pos.y + canvas_size.y - 100),
            ImGui::ColorConvertFloat4ToU32(bar_color)
        );
    }
    
    // Resize handle for system overview
    ImGui::SetCursorPosY(dashboard_state.layout.system_overview_height - 20);
    ImGui::Button("═══ System Overview ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.system_overview_height += delta;
        dashboard_state.layout.system_overview_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                                std::min(600.0f, dashboard_state.layout.system_overview_height));
    }
    
    ImGui::EndChild();
    
    ImGui::Dummy(ImVec2(0, 5));
    
    // Model info panel (resizable)
    ImGui::BeginChild("ModelInfo", ImVec2(0, dashboard_state.layout.model_info_height), true);
    ImGui::Text("📄 Current Model: %s", dashboard_state.current_model.c_str());
    ImGui::Separator();
    ImGui::Text("🔺 Triangles: %d", dashboard_state.triangles);
    ImGui::Text("📐 Dimensions: %s", dashboard_state.dimensions.c_str());
    ImGui::Text("📦 Volume: %.1f cm³", dashboard_state.model_volume);
    ImGui::Text("⚡ Last Slice: %.2f seconds", dashboard_state.last_slice_time);
    ImGui::Text("📊 Layers: %d", dashboard_state.layers_generated);
    ImGui::Text("📝 G-code Lines: %d", dashboard_state.gcode_lines);
    ImGui::Text("⏱️ Est. Print Time: %s", dashboard_state.estimated_time.c_str());
    
    // Resize handle
    ImGui::SetCursorPosY(dashboard_state.layout.model_info_height - 20);
    ImGui::Button("═══ Model Information ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.model_info_height += delta;
        dashboard_state.layout.model_info_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                           std::min(400.0f, dashboard_state.layout.model_info_height));
    }
    
    ImGui::EndChild();
    
    ImGui::EndChild();
    
    // Vertical resizer between left and right columns
    ImGui::SameLine();
    ImGui::Button("║", ImVec2(8, -1));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.x;
        dashboard_state.layout.left_main_width_ratio += delta / window_width;
        dashboard_state.layout.left_main_width_ratio = std::max(0.3f, std::min(0.8f, dashboard_state.layout.left_main_width_ratio));
    }
    
    // Right column
    ImGui::SameLine();
    ImGui::BeginChild("RightColumn", ImVec2(right_width, 0), false);
    
    // Performance metrics panel (resizable)
    ImGui::BeginChild("PerformanceMetrics", ImVec2(0, dashboard_state.layout.performance_height), true);
    ImGui::Text("📈 Performance (24h)");
    ImGui::Separator();
    ImGui::Text("🚀 Slice Speed: %.1fx", 1.8f);
    ImGui::ProgressBar(0.85f, ImVec2(-1, 0), "85%");
    ImGui::Text("📊 Success Rate: 94%%");
    ImGui::ProgressBar(0.94f, ImVec2(-1, 0), "94%");
    ImGui::Text("💾 Memory Usage: %.1f%%", dashboard_state.memory_usage);
    ImGui::ProgressBar(dashboard_state.memory_usage / 100.0f, ImVec2(-1, 0));
    ImGui::Text("🔥 CPU Usage: %.1f%%", dashboard_state.cpu_usage);
    ImGui::ProgressBar(dashboard_state.cpu_usage / 100.0f, ImVec2(-1, 0));
    
    // Resize handle
    ImGui::SetCursorPosY(dashboard_state.layout.performance_height - 20);
    ImGui::Button("═══ Performance ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.performance_height += delta;
        dashboard_state.layout.performance_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                            std::min(400.0f, dashboard_state.layout.performance_height));
    }
    
    ImGui::EndChild();
    
    ImGui::Dummy(ImVec2(0, 5));
    
    // Print queue panel (resizable) - now shows real slicing jobs
    ImGui::BeginChild("PrintQueue", ImVec2(0, dashboard_state.layout.queue_height), true);
    ImGui::Text("📋 Slicing Queue");
    ImGui::Separator();
    
    if (turbo_snail::gui::g_dashboard_backend) {
        auto active_jobs = turbo_snail::gui::g_dashboard_backend->get_active_jobs();
        auto completed_jobs = turbo_snail::gui::g_dashboard_backend->get_completed_jobs();
        
        // Show active jobs with progress
        for (const auto& job : active_jobs) {
            ImGui::Text("🔄 %s", job->model_path.substr(job->model_path.find_last_of("/\\") + 1).c_str());
            ImGui::SameLine(); ImGui::Text("(%.0f%%)", job->progress * 100.0f);
            ImGui::ProgressBar(job->progress, ImVec2(-1, 0), job->status_message.c_str());
        }
        
        // Show recent completed jobs
        int shown_completed = 0;
        for (auto it = completed_jobs.rbegin(); it != completed_jobs.rend() && shown_completed < 3; ++it, ++shown_completed) {
            const auto& job = *it;
            const char* status_icon = (job->status == turbo_snail::gui::SlicingJob::Status::COMPLETED) ? "✅" : "❌";
            ImGui::Text("%s %s", status_icon, job->model_path.substr(job->model_path.find_last_of("/\\") + 1).c_str());
            if (job->status == turbo_snail::gui::SlicingJob::Status::COMPLETED) {
                ImGui::SameLine(); 
                ImGui::Text("(%.1fs, %d layers)", job->slice_time, job->layers_generated);
            }
        }
        
        if (active_jobs.empty() && completed_jobs.empty()) {
            ImGui::Text("No slicing jobs");
            ImGui::Text("Load a model and click 'Slice Model' to start");
        }
    } else {
        ImGui::Text("Backend not initialized");
    }
    
    // Resize handle
    ImGui::SetCursorPosY(dashboard_state.layout.queue_height - 20);
    ImGui::Button("═══ Print Queue ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.queue_height += delta;
        dashboard_state.layout.queue_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                      std::min(400.0f, dashboard_state.layout.queue_height));
    }
    
    ImGui::EndChild();
    
    ImGui::Dummy(ImVec2(0, 5));
    
    // System status panel (resizable)
    ImGui::BeginChild("SystemStatus", ImVec2(0, dashboard_state.layout.status_height), true);
    ImGui::Text("🖥️ System Status");
    ImGui::Separator();
    ImGui::Text("🚀 %s", dashboard_state.slicer_version.c_str());
    ImGui::Text("⚡ GPU Accel: %s", dashboard_state.gpu_acceleration ? "✅ Enabled" : "❌ Disabled");
    ImGui::Text("🔧 Libraries: All OK");
    ImGui::Text("💾 Free Space: 847 GB");
    ImGui::Text("🌐 Status: Online");
    ImGui::Text("🔄 Last Update: 2 min ago");
    
    // Resize handle
    ImGui::SetCursorPosY(dashboard_state.layout.status_height - 20);
    ImGui::Button("═══ System Status ═══", ImVec2(-1, 0));
    if (ImGui::IsItemActive()) {
        float delta = ImGui::GetIO().MouseDelta.y;
        dashboard_state.layout.status_height += delta;
        dashboard_state.layout.status_height = std::max(dashboard_state.layout.MIN_PANEL_HEIGHT, 
                                                       std::min(400.0f, dashboard_state.layout.status_height));
    }
    
    ImGui::EndChild();
    
    ImGui::EndChild();
}

void UpdateDashboardFromBackend() {
    if (!turbo_snail::gui::g_dashboard_backend) return;
    
    auto& backend = *turbo_snail::gui::g_dashboard_backend;
    
    // Update system metrics
    auto& metrics = backend.system_metrics;
    dashboard_state.cpu_usage = static_cast<float>(metrics.cpu_usage);
    dashboard_state.memory_usage = static_cast<float>(metrics.memory_usage);
    dashboard_state.gpu_usage = static_cast<float>(metrics.gpu_usage);
    dashboard_state.gpu_memory_usage = static_cast<float>(metrics.gpu_memory_usage);
    
    // Update active jobs information
    auto active_jobs = backend.get_active_jobs();
    auto completed_jobs = backend.get_completed_jobs();
    
    dashboard_state.active_jobs = static_cast<int>(active_jobs.size());
    dashboard_state.completed_jobs = static_cast<int>(completed_jobs.size());
    
    // Update current model information
    if (backend.current_model) {
        dashboard_state.current_model = backend.current_model_path.substr(
            backend.current_model_path.find_last_of("/\\") + 1);
        dashboard_state.triangles = static_cast<int>(backend.current_model->mesh.triangles.size());
        
        auto bbox = backend.current_model->mesh.get_bounding_box();
        char dims[256];
        sprintf_s(dims, "%.1f x %.1f x %.1f mm", 
                 bbox.max_point.x - bbox.min_point.x, 
                 bbox.max_point.y - bbox.min_point.y, 
                 bbox.max_point.z - bbox.min_point.z);
        dashboard_state.dimensions = dims;
        
        float volume = (bbox.max_point.x - bbox.min_point.x) * (bbox.max_point.y - bbox.min_point.y) * (bbox.max_point.z - bbox.min_point.z) / 1000.0f;
        dashboard_state.model_volume = volume;
    } else {
        dashboard_state.current_model = "No model loaded";
        dashboard_state.triangles = 0;
        dashboard_state.dimensions = "0.0 x 0.0 x 0.0 mm";
        dashboard_state.model_volume = 0.0f;
    }
    
    // Update from most recent completed job
    if (!completed_jobs.empty()) {
        auto& latest_job = completed_jobs.back();
        dashboard_state.last_slice_time = static_cast<float>(latest_job->slice_time);
        dashboard_state.layers_generated = latest_job->layers_generated;
        dashboard_state.gcode_lines = latest_job->gcode_lines;
        
        char time_str[64];
        double hours = latest_job->estimated_print_time;
        int h = static_cast<int>(hours);
        int m = static_cast<int>((hours - h) * 60);
        sprintf_s(time_str, "%dh %dm", h, m);
        dashboard_state.estimated_time = time_str;
    }
    
    // Update statistics
    auto stats = backend.get_statistics();
    dashboard_state.total_models = stats.total_models_loaded;
    dashboard_state.success_rate = static_cast<float>(stats.success_rate);
    
    // Update current job progress for active jobs
    if (!active_jobs.empty()) {
        dashboard_state.current_progress = active_jobs[0]->progress;
        dashboard_state.slicing_status = active_jobs[0]->status_message;
        dashboard_state.is_slicing = true;
    } else {
        dashboard_state.is_slicing = false;
        dashboard_state.current_progress = 0.0f;
        dashboard_state.slicing_status = "Ready for slicing";
    }
}

void RenderAdaptiveDashboard() {
    // Update dashboard data from backend
    UpdateDashboardFromBackend();
    
    const ThemeColors& colors = available_themes[dashboard_state.current_theme];
    
    // Set up the main window
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("TurboSnail Adaptive Dashboard", nullptr, 
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);
    
    // Draw gradient background
    ImDrawList* bg_draw_list = ImGui::GetBackgroundDrawList();
    ImVec2 viewport_size = ImGui::GetIO().DisplaySize;
    bg_draw_list->AddRectFilledMultiColor(
        ImVec2(0, 0),
        viewport_size,
        ImGui::ColorConvertFloat4ToU32(colors.background_start),
        ImGui::ColorConvertFloat4ToU32(colors.background_start),
        ImGui::ColorConvertFloat4ToU32(colors.background_end),
        ImGui::ColorConvertFloat4ToU32(colors.background_end)
    );
    
    // Top navigation
    DrawTopNavigationBar();
    
    // Statistics panel (resizable)
    DrawResizableStatisticsPanel();
    
    // Main content area with resizable sidebar
    float sidebar_width = dashboard_state.layout.sidebar_expanded ? dashboard_state.layout.sidebar_width : 60.0f;
    
    ImGui::BeginChild("MainContent", ImVec2(0, 0), false);
    
    // Sidebar
    ImGui::BeginChild("SidebarContainer", ImVec2(sidebar_width, 0), false);
    DrawResizableSidebar();
    ImGui::EndChild();
    
    // Main dashboard area
    ImGui::SameLine();
    ImGui::BeginChild("DashboardContent", ImVec2(0, 0), false);
    DrawResizableMainDashboard();
    ImGui::EndChild();
    
    ImGui::EndChild();
    
    ImGui::End();
    
    // Theme selector window
    DrawThemeSelector();
}

// Main application entry point
int main(int, char**)
{
    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TurboSnail Adaptive Dashboard", nullptr };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"TurboSnail - Adaptive Dashboard", WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Initialize TurboSnail backend
    turbo_snail::gui::g_dashboard_backend = std::make_unique<turbo_snail::gui::DashboardBackend>();
    if (!turbo_snail::gui::g_dashboard_backend->initialize()) {
        std::cerr << "Failed to initialize TurboSnail backend!" << std::endl;
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Apply initial theme
    ApplyTheme(ColorTheme::PURPLE_MODERN);

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Main loop
    bool done = false;
    while (!done)
    {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Handle window being minimized or screen locked
        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        // Handle window resize
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render our adaptive dashboard
        RenderAdaptiveDashboard();

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.15f, 0.10f, 0.30f, 1.00f };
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

    // Shutdown TurboSnail backend
    if (turbo_snail::gui::g_dashboard_backend) {
        turbo_snail::gui::g_dashboard_backend->shutdown();
        turbo_snail::gui::g_dashboard_backend.reset();
    }

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// DirectX helper functions (same implementation as before)
bool CreateDeviceD3D(HWND hWnd)
{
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

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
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
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}