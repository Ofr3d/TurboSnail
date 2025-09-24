/**
 * @file professional_ui_integration.cpp
 * @brief Implementation of professional UI integration
 */

#include "professional_ui_integration.hpp"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <fmt/format.h>
#include <Windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>

#pragma comment(lib, "pdh.lib")

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace professional {

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalUIIntegration Implementation
// ═══════════════════════════════════════════════════════════════════════════

ProfessionalUIIntegration::ProfessionalUIIntegration() {
    // Initialize UI components
    metrics_panel_ = std::make_unique<metrics::AdvancedMetricsPanel>();
    ribbon_system_ = std::make_unique<ribbon::TopRibbonSystem>();
    tabbed_settings_ = std::make_unique<settings::CompleteTabbedSettings>(state_.print_config);
    model_viewer_ = std::make_unique<viewer3d::ModelViewer3D>();
    theme_manager_ = std::make_unique<ThemeManager>();

    // Setup default callbacks
    setup_default_callbacks();
}

ProfessionalUIIntegration::~ProfessionalUIIntegration() {
    shutdown();
}

void ProfessionalUIIntegration::initialize(HWND hwnd) {
    if (state_.is_initialized) {
        return;
    }

    hwnd_ = hwnd;

    // Initialize components
    ribbon_system_->render(hwnd, 1400.0f); // Default width
    theme_manager_->initialize();

    // Apply default theme
    theme_manager_->apply_theme(0); // Default theme

    // Initialize layout
    calculate_layout(1400.0f, 900.0f); // Default size

    state_.is_initialized = true;
    update_status_message("TurboSnail Professional UI initialized");
}

void ProfessionalUIIntegration::shutdown() {
    if (!state_.is_initialized) {
        return;
    }

    // Save UI state
    save_ui_state();

    // Cleanup components
    metrics_panel_.reset();
    ribbon_system_.reset();
    tabbed_settings_.reset();
    model_viewer_.reset();
    theme_manager_.reset();

    state_.is_initialized = false;
}

void ProfessionalUIIntegration::render(HWND hwnd, float window_width, float window_height) {
    if (!state_.is_initialized) {
        initialize(hwnd);
    }

    // Update frame timing
    auto now = std::chrono::steady_clock::now();
    if (state_.last_frame_time.time_since_epoch().count() > 0) {
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(now - state_.last_frame_time);
        state_.frame_time = duration.count() / 1000.0f; // Convert to milliseconds
        state_.fps = 1000000.0f / duration.count();
    }
    state_.last_frame_time = now;

    // Update performance metrics
    update_performance_metrics(state_.fps, state_.frame_time);

    // Calculate layout
    calculate_layout(window_width, window_height);

    // Apply theme and styling
    ProfessionalUIUtils::apply_professional_styling();

    // Main rendering
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    // Render main container
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(window_width, window_height));

    if (ImGui::Begin("TurboSnail Professional", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus)) {

        // Top ribbon
        if (state_.layout.top_ribbon_visible) {
            render_top_ribbon();
        }

        // Main workspace area
        render_main_workspace();

        // Status bar
        if (state_.layout.status_bar_visible) {
            render_status_bar();
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(2);

    // Handle input events
    handle_keyboard_input();
    handle_mouse_input();
    handle_drag_drop();

    // Performance optimization
    update_performance_optimization();
}

void ProfessionalUIIntegration::calculate_layout(float window_width, float window_height) {
    // Cache layout calculations
    if (layout_cache_.is_valid &&
        layout_cache_.workspace_size.x == window_width &&
        layout_cache_.workspace_size.y == window_height) {
        return;
    }

    // Top ribbon
    float ribbon_height = state_.layout.top_ribbon_visible ? state_.layout.top_ribbon_height : 0.0f;
    float status_height = state_.layout.status_bar_visible ? state_.layout.bottom_status_height : 0.0f;

    // Sidebar
    if (state_.layout.sidebar_visible) {
        layout_cache_.sidebar_pos = ImVec2(0.0f, ribbon_height);
        layout_cache_.sidebar_size = ImVec2(state_.layout.sidebar_width, window_height - ribbon_height - status_height);
    }

    // Right panel
    if (state_.layout.right_panel_visible) {
        layout_cache_.right_panel_pos = ImVec2(window_width - state_.layout.right_panel_width, ribbon_height);
        layout_cache_.right_panel_size = ImVec2(state_.layout.right_panel_width, window_height - ribbon_height - status_height);
    }

    // Main workspace
    float workspace_x = state_.layout.sidebar_visible ? state_.layout.sidebar_width : 0.0f;
    float workspace_width = window_width - workspace_x - (state_.layout.right_panel_visible ? state_.layout.right_panel_width : 0.0f);

    layout_cache_.workspace_pos = ImVec2(workspace_x, ribbon_height);
    layout_cache_.workspace_size = ImVec2(workspace_width, window_height - ribbon_height - status_height);

    // Status bar
    layout_cache_.status_bar_pos = ImVec2(0.0f, window_height - status_height);
    layout_cache_.status_bar_size = ImVec2(window_width, status_height);

    layout_cache_.is_valid = true;
}

void ProfessionalUIIntegration::render_main_workspace() {
    // Model viewer (center)
    if (state_.layout.sidebar_visible) {
        ImGui::SetNextWindowPos(layout_cache_.sidebar_pos);
        ImGui::SetNextWindowSize(layout_cache_.sidebar_size);
        render_sidebar();
    }

    // Main workspace
    ImGui::SetNextWindowPos(layout_cache_.workspace_pos);
    ImGui::SetNextWindowSize(layout_cache_.workspace_size);

    if (ImGui::BeginChild("MainWorkspace", layout_cache_.workspace_size, false,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        render_model_viewer();
    }
    ImGui::EndChild();

    // Right panel
    if (state_.layout.right_panel_visible) {
        ImGui::SetNextWindowPos(layout_cache_.right_panel_pos);
        ImGui::SetNextWindowSize(layout_cache_.right_panel_size);
        render_right_panel();
    }
}

void ProfessionalUIIntegration::render_sidebar() {
    if (ImGui::BeginChild("Sidebar", layout_cache_.sidebar_size, true)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

        // Logo and title
        ImGui::SetWindowFontScale(1.2f);
        ImGui::Text("🐌 TurboSnail");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();
        ImGui::Spacing();

        // Navigation
        if (ImGui::Button("📁 Open Model")) {
            // Open file dialog
        }
        if (ImGui::Button("🔧 Settings")) {
            state_.layout.right_panel_visible = !state_.layout.right_panel_visible;
        }
        if (ImGui::Button("🎨 Themes")) {
            // Open theme selector
        }
        if (ImGui::Button("📊 Analytics")) {
            // Open analytics panel
        }

        ImGui::Separator();
        ImGui::Spacing();

        // Model info
        if (state_.is_model_loaded) {
            ImGui::Text("Model Info:");
            ImGui::Text("Name: %s", state_.model_name.c_str());
            ImGui::Text("Triangles: %d", state_.triangle_count);
            ImGui::Text("Vertices: %d", state_.vertex_count);

            auto bounds = state_.model_bounds;
            auto size = bounds.size();
            ImGui::Text("Size: %.1f x %.1f x %.1f mm", size.x, size.y, size.z);
        }

        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
}

void ProfessionalUIIntegration::render_right_panel() {
    if (ImGui::BeginChild("RightPanel", layout_cache_.right_panel_size, true)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

        // Tab bar for different panels
        if (ImGui::BeginTabBar("RightPanelTabs")) {
            if (ImGui::BeginTabItem("Settings")) {
                render_settings_panel();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Metrics")) {
                render_metrics_panel();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Tools")) {
                render_tool_palette();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
}

void ProfessionalUIIntegration::render_model_viewer() {
    if (state_.is_model_loaded) {
        model_viewer_->Render(
            state_.current_mesh,
            state_.model_bounds,
            state_.triangle_count,
            viewer3d::ViewMode::SOLID,
            ImVec4(0.8f, 0.2f, 0.2f, 1.0f), // Red filament color
            layout_cache_.workspace_size,
            layout_cache_.workspace_pos
        );
    } else {
        // Show welcome screen
        ImGui::SetCursorPos(ImVec2(layout_cache_.workspace_size.x / 2 - 100, layout_cache_.workspace_size.y / 2 - 50));
        ImGui::Text("🐌 Welcome to TurboSnail");
        ImGui::SetCursorPos(ImVec2(layout_cache_.workspace_size.x / 2 - 150, layout_cache_.workspace_size.y / 2));
        ImGui::Text("Drop a 3D model file here or click Open Model");
    }
}

void ProfessionalUIIntegration::render_top_ribbon() {
    ribbon_system_->render(hwnd_, ImGui::GetWindowWidth());
}

void ProfessionalUIIntegration::render_status_bar() {
    ImGui::SetNextWindowPos(layout_cache_.status_bar_pos);
    ImGui::SetNextWindowSize(layout_cache_.status_bar_size);

    if (ImGui::BeginChild("StatusBar", layout_cache_.status_bar_size, false)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 2.0f));

        // Status message
        ImGui::Text("%s", state_.current_status.c_str());

        // Progress bar
        if (state_.status_progress >= 0.0f) {
            ImGui::SameLine();
            ImGui::ProgressBar(state_.status_progress, ImVec2(200.0f, 16.0f));
        }

        // Performance info
        ImGui::SameLine();
        ImGui::Text("FPS: %.1f | Frame: %.2fms", state_.fps, state_.frame_time);

        // Memory info
        MEMORYSTATUSEX mem_info;
        mem_info.dwLength = sizeof(MEMORYSTATUSEX);
        if (GlobalMemoryStatusEx(&mem_info)) {
            ImGui::SameLine();
            float memory_usage = (mem_info.ullTotalPhys - mem_info.ullAvailPhys) / static_cast<float>(mem_info.ullTotalPhys) * 100.0f;
            ImGui::Text("Memory: %.1f%%", memory_usage);
        }

        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
}

void ProfessionalUIIntegration::render_settings_panel() {
    tabbed_settings_->render();
}

void ProfessionalUIIntegration::render_metrics_panel() {
    metrics_panel_->render(
        state_.current_mesh,
        state_.print_config,
        state_.is_slicing_complete,
        state_.is_slicing
    );
}

void ProfessionalUIIntegration::render_tool_palette() {
    ImGui::Text("🛠️ Tool Palette");
    ImGui::Separator();

    // Quick actions
    if (ImGui::Button("🔄 Auto-orient")) {
        // Auto-orient model
    }
    if (ImGui::Button("📏 Measure")) {
        // Measurement tool
    }
    if (ImGui::Button("✂️ Cut")) {
        // Cut tool
    }
    if (ImGui::Button("🔄 Mirror")) {
        // Mirror tool
    }
    if (ImGui::Button("📐 Scale")) {
        // Scale tool
    }
}

void ProfessionalUIIntegration::render_file_browser() {
    ImGui::Text("📁 Recent Files");
    ImGui::Separator();

    // Recent files list would go here
    ImGui::Text("No recent files");
}

bool ProfessionalUIIntegration::load_model(const std::string& filepath) {
    // This would integrate with the actual file loading system
    state_.model_path = filepath;
    state_.model_name = filepath.substr(filepath.find_last_of("\\/") + 1);
    state_.is_model_loaded = true;

    update_status_message("Model loaded: " + state_.model_name);

    if (on_model_loaded_) {
        on_model_loaded_(filepath);
    }

    return true;
}

bool ProfessionalUIIntegration::unload_model() {
    state_.is_model_loaded = false;
    state_.current_mesh = geometry::Mesh();
    state_.model_path.clear();
    state_.model_name.clear();
    state_.triangle_count = 0;
    state_.vertex_count = 0;

    update_status_message("Model unloaded");
    return true;
}

void ProfessionalUIIntegration::start_slicing() {
    state_.is_slicing = true;
    state_.is_slicing_complete = false;
    update_status_message("Slicing in progress...", 0.0f);

    if (on_slicing_started_) {
        on_slicing_started_();
    }
}

void ProfessionalUIIntegration::stop_slicing() {
    state_.is_slicing = false;
    state_.is_slicing_complete = false;
    update_status_message("Slicing stopped");
}

void ProfessionalUIIntegration::on_slicing_complete() {
    state_.is_slicing = false;
    state_.is_slicing_complete = true;
    update_status_message("Slicing complete", 1.0f);

    // Update metrics
    metrics_panel_->calculate_metrics(state_.current_mesh, state_.print_config);
    metrics_panel_->analyze_layers(state_.current_mesh, state_.print_config);
    metrics_panel_->analyze_optimizations(state_.current_mesh, state_.print_config);

    if (on_slicing_complete_) {
        on_slicing_complete_();
    }
}

void ProfessionalUIIntegration::on_slicing_progress(float progress) {
    state_.status_progress = progress;
    update_status_message(fmt::format("Slicing: {:.1f}%", progress * 100.0f), progress);
}

void ProfessionalUIIntegration::update_performance_metrics(float fps, float frame_time) {
    state_.fps = fps;
    state_.frame_time = frame_time;

    // Update ribbon system
    ribbon_system_->update_performance_metrics(fps, frame_time);
    ribbon_system_->set_model_status(state_.is_model_loaded, state_.triangle_count, state_.vertex_count);
    ribbon_system_->set_slicing_status(state_.is_slicing, state_.is_slicing_complete);
}

void ProfessionalUIIntegration::update_status_message(const std::string& message, float progress) {
    state_.current_status = message;
    state_.status_progress = progress;
}

void ProfessionalUIIntegration::setup_default_callbacks() {
    // Settings changed callback
    tabbed_settings_->set_on_settings_changed([this]() {
        if (on_settings_changed_) {
            on_settings_changed_();
        }
    });

    // Validation callback
    tabbed_settings_->set_on_validation_changed([this](const settings::ValidationResult& result) {
        if (!result.errors.empty()) {
            ribbon_system_->add_notification("Settings validation failed", ribbon::SystemNotification::Type::ERROR);
        }
    });
}

void ProfessionalUIIntegration::update_performance_optimization() {
    // Update layout cache validation
    auto window_size = ImGui::GetWindowSize();
    if (layout_cache_.workspace_size.x != window_size.x || layout_cache_.workspace_size.y != window_size.y) {
        layout_cache_.is_valid = false;
    }

    // Manage memory usage
    manage_memory_usage();

    // Optimize rendering based on triangle count
    if (state_.triangle_count > 100000) {
        // Enable performance optimizations
    }
}

void ProfessionalUIIntegration::manage_memory_usage() {
    // Clean up unused resources
    // This would integrate with a memory management system
}

void ProfessionalUIIntegration::handle_keyboard_input() {
    // Handle keyboard shortcuts
    if (ImGui::IsKeyPressed(ImGuiKey_O) && ImGui::IsKeyDown(ImGuiKey_ModCtrl)) {
        // Ctrl+O - Open file
    }
    if (ImGui::IsKeyPressed(ImGuiKey_S) && ImGui::IsKeyDown(ImGuiKey_ModCtrl)) {
        // Ctrl+S - Save
    }
}

void ProfessionalUIIntegration::handle_mouse_input() {
    // Handle mouse interactions
}

void ProfessionalUIIntegration::handle_drag_drop() {
    // Handle drag and drop operations
}

void ProfessionalUIIntegration::save_ui_state() {
    // Save UI state to configuration file
}

void ProfessionalUIIntegration::set_layout_mode(UILayout::Mode mode) {
    state_.layout.current_mode = mode;

    switch (mode) {
        case UILayout::Mode::DEFAULT:
            state_.layout.sidebar_visible = true;
            state_.layout.right_panel_visible = true;
            state_.layout.top_ribbon_visible = true;
            state_.layout.status_bar_visible = true;
            break;
        case UILayout::Mode::COMPACT:
            state_.layout.sidebar_visible = false;
            state_.layout.right_panel_visible = false;
            break;
        case UILayout::Mode::FULLSCREEN:
            state_.layout.sidebar_visible = false;
            state_.layout.right_panel_visible = false;
            state_.layout.top_ribbon_visible = false;
            state_.layout.status_bar_visible = false;
            break;
        case UILayout::Mode::FOCUS:
            // Focus mode logic
            break;
    }

    layout_cache_.is_valid = false;
}

void ProfessionalUIIntegration::toggle_sidebar() {
    state_.layout.sidebar_visible = !state_.layout.sidebar_visible;
    layout_cache_.is_valid = false;
}

void ProfessionalUIIntegration::toggle_right_panel() {
    state_.layout.right_panel_visible = !state_.layout.right_panel_visible;
    layout_cache_.is_valid = false;
}

void ProfessionalUIIntegration::toggle_top_ribbon() {
    state_.layout.top_ribbon_visible = !state_.layout.top_ribbon_visible;
    layout_cache_.is_valid = false;
}

void ProfessionalUIIntegration::toggle_status_bar() {
    state_.layout.status_bar_visible = !state_.layout.status_bar_visible;
    layout_cache_.is_valid = false;
}

void ProfessionalUIIntegration::set_theme(int theme_index) {
    state_.current_theme = theme_index;
    if (theme_manager_) {
        theme_manager_->apply_theme(theme_index);
    }

    if (on_theme_changed_) {
        on_theme_changed_(theme_index);
    }
}

void ProfessionalUIIntegration::set_dark_mode(bool enabled) {
    state_.dark_mode = enabled;
    // Update theme
}

void ProfessionalUIIntegration::set_ui_scale(float scale) {
    state_.ui_scale = scale;
    // Update UI scale
}

void ProfessionalUIIntegration::set_on_model_loaded(std::function<void(const std::string&)> callback) {
    on_model_loaded_ = callback;
}

void ProfessionalUIIntegration::set_on_slicing_started(std::function<void()> callback) {
    on_slicing_started_ = callback;
}

void ProfessionalUIIntegration::set_on_slicing_complete(std::function<void()> callback) {
    on_slicing_complete_ = callback;
}

void ProfessionalUIIntegration::set_on_settings_changed(std::function<void()> callback) {
    on_settings_changed_ = callback;
}

void ProfessionalUIIntegration::set_on_theme_changed(std::function<void(int)> callback) {
    on_theme_changed_ = callback;
}

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalUIFactory Implementation
// ═══════════════════════════════════════════════════════════════════════════

std::unique_ptr<ProfessionalUIIntegration> ProfessionalUIFactory::create_ui() {
    return std::make_unique<ProfessionalUIIntegration>();
}

void ProfessionalUIFactory::configure_default_settings(ProfessionalUIIntegration& ui) {
    // Configure default settings
}

void ProfessionalUIFactory::setup_default_themes(ProfessionalUIIntegration& ui) {
    // Setup default themes
}

void ProfessionalUIFactory::initialize_default_callbacks(ProfessionalUIIntegration& ui) {
    // Initialize default callbacks
}

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalUIUtils Implementation
// ═══════════════════════════════════════════════════════════════════════════

void ProfessionalUIUtils::apply_professional_styling() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Professional color scheme
    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.FramePadding = ImVec2(4.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.TouchExtraPadding = ImVec2(0.0f, 0.0f);
    style.IndentSpacing = 21.0f;
    style.ScrollbarSize = 14.0f;
    style.GrabMinSize = 10.0f;

    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.TabBorderSize = 0.0f;
    style.TabBarBorderSize = 0.0f;

    style.WindowRounding = 4.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.LogSliderDeadzone = 4.0f;
    style.TabRounding = 4.0f;

    // Professional colors
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(0.19f, 0.19f, 0.19f, 0.92f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.19f, 0.19f, 0.19f, 0.29f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.05f, 0.05f, 0.05f, 0.54f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.19f, 0.19f, 0.19f, 0.54f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.22f, 0.23f, 1.00f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.05f, 0.05f, 0.54f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.90f, 0.90f, 0.90f, 0.50f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.30f);
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.41f, 0.39f, 0.80f, 0.60f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.31f, 0.31f, 0.31f, 0.14f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.46f, 0.47f, 0.48f, 0.40f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.41f, 0.39f, 0.80f, 0.60f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.31f, 0.31f, 0.31f, 0.31f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.46f, 0.47f, 0.48f, 0.40f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.41f, 0.39f, 0.80f, 0.60f);
    style.Colors[ImGuiCol_Separator] = ImVec4(0.26f, 0.26f, 0.26f, 0.95f);
    style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.41f, 0.39f, 0.80f, 0.78f);
    style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.41f, 0.39f, 0.80f, 1.00f);
    style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.26f, 0.59f, 0.98f, 0.20f);
    style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.10f, 0.10f, 0.10f, 0.52f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.22f, 0.23f, 1.00f);
    style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.07f, 0.10f, 0.15f, 0.97f);
    style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.14f, 0.26f, 0.42f, 1.00f);
    style.Colors[ImGuiCol_PlotLines] = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
    style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
    style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
    style.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
    style.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);
    style.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);
    style.Colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    style.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
    style.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
    style.Colors[ImGuiCol_NavHighlight] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
    style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
}

ImVec2 ProfessionalUIUtils::calculate_panel_size(const ImVec2& window_size, float width_ratio) {
    return ImVec2(window_size.x * width_ratio, window_size.y);
}

ImVec2 ProfessionalUIUtils::calculate_panel_position(const ImVec2& window_size, const ImVec2& panel_size, bool is_right) {
    if (is_right) {
        return ImVec2(window_size.x - panel_size.x, 0.0f);
    }
    return ImVec2(0.0f, 0.0f);
}

bool ProfessionalUIUtils::should_optimize_rendering(int triangle_count) {
    return triangle_count > 100000;
}

int ProfessionalUIUtils::calculate_lod_level(int triangle_count, float distance) {
    if (triangle_count < 10000) return 0;
    if (triangle_count < 50000) return 1;
    if (triangle_count < 100000) return 2;
    return 3;
}

float ProfessionalUIUtils::calculate_optimal_refresh_rate(float current_fps) {
    if (current_fps < 30.0f) return 30.0f;
    if (current_fps < 60.0f) return 60.0f;
    return 144.0f;
}

std::string ProfessionalUIUtils::format_file_size(size_t bytes) {
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024 * 1024) return std::to_string(bytes / 1024) + " KB";
    if (bytes < 1024 * 1024 * 1024) return std::to_string(bytes / (1024 * 1024)) + " MB";
    return std::to_string(bytes / (1024 * 1024 * 1024)) + " GB";
}

std::string ProfessionalUIUtils::format_duration(std::chrono::milliseconds duration) {
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration);
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);

    if (hours.count() > 0) {
        return std::to_string(hours.count()) + "h " + std::to_string(minutes.count() % 60) + "m";
    }
    if (minutes.count() > 0) {
        return std::to_string(minutes.count()) + "m " + std::to_string(seconds.count() % 60) + "s";
    }
    return std::to_string(seconds.count()) + "s";
}

std::string ProfessionalUIUtils::get_status_icon(const std::string& status) {
    if (status.find("Ready") != std::string::npos) return "✅";
    if (status.find("Loading") != std::string::npos) return "⏳";
    if (status.find("Slicing") != std::string::npos) return "🔄";
    if (status.find("Error") != std::string::npos) return "❌";
    if (status.find("Complete") != std::string::npos) return "✅";
    return "ℹ️";
}

bool ProfessionalUIUtils::validate_window_size(float width, float height) {
    return width >= 800.0f && height >= 600.0f;
}

bool ProfessionalUIUtils::validate_model_dimensions(const geometry::Mesh::BoundingBox& bounds) {
    auto size = bounds.size();
    return size.x > 0.0f && size.y > 0.0f && size.z > 0.0f &&
           size.x <= 500.0f && size.y <= 500.0f && size.z <= 500.0f;
}

bool ProfessionalUIUtils::validate_print_config(const config::PrintConfig& config) {
    return config.layer_height > 0.0f && config.layer_height <= 1.0f &&
           config.nozzle_diameter > 0.0f && config.nozzle_diameter <= 2.0f &&
           config.print_speed > 0.0f && config.print_speed <= 200.0f;
}

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalUIManager Implementation
// ═══════════════════════════════════════════════════════════════════════════

ProfessionalUIManager& ProfessionalUIManager::get_instance() {
    static ProfessionalUIManager instance;
    return instance;
}

bool ProfessionalUIManager::initialize(HWND hwnd, const ProfessionalUIConfig& config) {
    if (initialized_) {
        return true;
    }

    config_ = config;
    ui_ = ProfessionalUIFactory::create_ui();

    if (!ui_) {
        return false;
    }

    ui_->initialize(hwnd);
    initialized_ = true;

    return true;
}

void ProfessionalUIManager::shutdown() {
    if (initialized_ && ui_) {
        ui_->shutdown();
        ui_.reset();
        initialized_ = false;
    }
}

void ProfessionalUIManager::set_config(const ProfessionalUIConfig& config) {
    config_ = config;
    // Apply configuration to UI
}

void ProfessionalUIManager::save_config() {
    // Save configuration to file
}

void ProfessionalUIManager::load_config() {
    // Load configuration from file
}

} // namespace professional
} // namespace gui
} // namespace turbo_snail