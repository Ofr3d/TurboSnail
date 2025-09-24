/**
 * @file top_ribbon_system.cpp
 * @brief Implementation of top ribbon system
 */

#include "top_ribbon_system.hpp"
#include <algorithm>
#include <numeric>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <shlobj.h>
#include <fmt/format.h>

#pragma comment(lib, "pdh.lib")

namespace turbo_snail {
namespace gui {
namespace ribbon {

// ═══════════════════════════════════════════════════════════════════════════
// TopRibbonSystem Implementation
// ═══════════════════════════════════════════════════════════════════════════

TopRibbonSystem::TopRibbonSystem() {
    RibbonStyles::apply_ribbon_style();
    collect_system_info();
    setup_default_quick_actions();
    setup_default_view_controls();
}

TopRibbonSystem::~TopRibbonSystem() {
    // Cleanup if needed
}

void TopRibbonSystem::render(HWND hwnd, float window_width) {
    // Update system info if needed
    auto now = std::chrono::steady_clock::now();
    if (now - last_update_ > update_interval_) {
        update_system_info();
        last_update_ = now;
    }

    // Main ribbon container
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 2.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 2.0f));

    // System info bar (top)
    if (show_system_info_) {
        render_system_info_bar();
    }

    // Main ribbon toolbar
    ImGui::BeginChild("RibbonToolbar", ImVec2(window_width, compact_mode_ ? 40.0f : 60.0f), false);

    // File operations
    render_file_operations();
    ImGui::SameLine();

    // Quick actions
    render_quick_actions();
    ImGui::SameLine();

    // View controls
    render_view_controls();
    ImGui::SameLine();

    // Performance monitor
    if (show_performance_monitor_) {
        render_performance_monitor();
    }

    ImGui::EndChild();

    // Status bar (bottom)
    render_status_bar();

    // Notifications
    if (show_notifications_ && !notifications_.empty()) {
        render_notifications();
    }

    ImGui::PopStyleVar(2);
}

void TopRibbonSystem::update_system_info() {
    update_memory_usage();
    update_cpu_usage();
    update_uptime();
    cleanup_expired_notifications();
}

void TopRibbonSystem::update_performance_metrics(float fps, float frame_time) {
    system_info_.fps = fps;
    system_info_.frame_time = frame_time;
}

void TopRibbonSystem::set_model_status(bool loaded, int triangles, int vertices) {
    system_info_.is_model_loaded = loaded;
    system_info_.triangle_count = triangles;
    system_info_.vertex_count = vertices;
    system_info_.current_status = loaded ? "Model loaded" : "No model";
}

void TopRibbonSystem::set_slicing_status(bool is_slicing, bool is_complete) {
    system_info_.is_slicing = is_slicing;
    system_info_.is_slicing_complete = is_complete;

    if (is_slicing) {
        system_info_.current_status = "Slicing...";
    } else if (is_complete) {
        system_info_.current_status = "Slicing complete";
    } else if (system_info_.is_model_loaded) {
        system_info_.current_status = "Ready to slice";
    } else {
        system_info_.current_status = "Ready";
    }
}

void TopRibbonSystem::set_connection_status(bool connected) {
    system_info_.is_connected_to_printer = connected;
}

void TopRibbonSystem::add_quick_action(const QuickAction& action) {
    // Remove existing action with same ID
    auto it = std::remove_if(quick_actions_.begin(), quick_actions_.end(),
                           [&action](const QuickAction& a) { return a.id == action.id; });
    quick_actions_.erase(it, quick_actions_.end());

    quick_actions_.push_back(action);
}

void TopRibbonSystem::remove_quick_action(const std::string& id) {
    auto it = std::remove_if(quick_actions_.begin(), quick_actions_.end(),
                           [&id](const QuickAction& a) { return a.id == id; });
    quick_actions_.erase(it, quick_actions_.end());
}

void TopRibbonSystem::enable_quick_action(const std::string& id, bool enabled) {
    for (auto& action : quick_actions_) {
        if (action.id == id) {
            action.enabled = enabled;
            break;
        }
    }
}

void TopRibbonSystem::highlight_quick_action(const std::string& id, bool highlighted) {
    for (auto& action : quick_actions_) {
        if (action.id == id) {
            action.highlighted = highlighted;
            break;
        }
    }
}

void TopRibbonSystem::add_view_control(const ViewControl& control) {
    // Remove existing control with same ID
    auto it = std::remove_if(view_controls_.begin(), view_controls_.end(),
                           [&control](const ViewControl& c) { return c.id == control.id; });
    view_controls_.erase(it, view_controls_.end());

    view_controls_.push_back(control);
}

QuickAction* TopRibbonSystem::get_quick_action(const std::string& id) {
    auto it = std::find_if(quick_actions_.begin(), quick_actions_.end(),
                          [&id](const QuickAction& action) { return action.id == id; });
    return it != quick_actions_.end() ? &(*it) : nullptr;
}

ViewControl* TopRibbonSystem::get_view_control(const std::string& id) {
    auto it = std::find_if(view_controls_.begin(), view_controls_.end(),
                          [&id](const ViewControl& control) { return control.id == id; });
    return it != view_controls_.end() ? &(*it) : nullptr;
}

void TopRibbonSystem::set_view_control_active(const std::string& id, bool active) {
    for (auto& control : view_controls_) {
        if (control.id == id) {
            control.is_active = active;
            break;
        }
    }
}

void TopRibbonSystem::toggle_view_control(const std::string& id) {
    for (auto& control : view_controls_) {
        if (control.id == id) {
            control.is_active = !control.is_active;
            if (control.on_toggle) {
                control.on_toggle();
            }
            break;
        }
    }
}

void TopRibbonSystem::add_notification(const std::string& message, SystemNotification::Type type) {
    SystemNotification notification;
    notification.message = message;
    notification.type = type;
    notification.timestamp = std::chrono::system_clock::now();
    notifications_.push_back(notification);
}

void TopRibbonSystem::add_persistent_notification(const std::string& message, SystemNotification::Type type) {
    SystemNotification notification;
    notification.message = message;
    notification.type = type;
    notification.timestamp = std::chrono::system_clock::now();
    notification.is_persistent = true;
    notifications_.push_back(notification);
}

void TopRibbonSystem::clear_notifications() {
    notifications_.clear();
}

void TopRibbonSystem::remove_notification(size_t index) {
    if (index < notifications_.size()) {
        notifications_.erase(notifications_.begin() + index);
    }
}

void TopRibbonSystem::set_file_callbacks(std::function<void()> on_new,
                                       std::function<void()> on_open,
                                       std::function<void()> on_save,
                                       std::function<void()> on_save_as,
                                       std::function<void()> on_export) {
    on_new_ = on_new;
    on_open_ = on_open;
    on_save_ = on_save;
    on_save_as_ = on_save_as;
    on_export_ = on_export;
}

void TopRibbonSystem::set_view_callbacks(std::function<void()> on_reset_view,
                                       std::function<void()> on_zoom_fit,
                                       std::function<void()> on_zoom_in,
                                       std::function<void()> on_zoom_out,
                                       std::function<void()> on_toggle_wireframe,
                                       std::function<void()> on_toggle_axes) {
    on_reset_view_ = on_reset_view;
    on_zoom_fit_ = on_zoom_fit;
    on_zoom_in_ = on_zoom_in;
    on_zoom_out_ = on_zoom_out;
    on_toggle_wireframe_ = on_toggle_wireframe;
    on_toggle_axes_ = on_toggle_axes;
}

void TopRibbonSystem::render_system_info_bar() {
    ImVec2 ribbon_size = ImGui::GetContentRegionAvail();
    ImGui::BeginChild("SystemInfoBar", ImVec2(ribbon_size.x, 25), true);

    // Left side: System info
    ImGui::Text("🖥️ CPU: %.0f%% | 💾 RAM: %.0f%% | 🎮 GPU: %.0f%% | ⚡ FPS: %.1f",
                system_info_.cpu_usage, system_info_.memory_usage, system_info_.gpu_usage, system_info_.fps);

    // Right side: Status
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - 200);
    ImGui::Text("📊 %d triangles | %s", system_info_.triangle_count, system_info_.current_status.c_str());

    ImGui::EndChild();
}

void TopRibbonSystem::render_file_operations() {
    ImGui::BeginGroup();

    // File menu button
    if (ImGui::Button("📁 File")) {
        ImGui::OpenPopup("FileMenu");
    }

    if (ImGui::BeginPopup("FileMenu")) {
        if (ImGui::MenuItem("🆕 New", "Ctrl+N")) {
            if (on_new_) on_new_();
        }
        if (ImGui::MenuItem("📂 Open...", "Ctrl+O")) {
            if (on_open_) on_open_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("💾 Save", "Ctrl+S")) {
            if (on_save_) on_save_();
        }
        if (ImGui::MenuItem("💾 Save As...", "Ctrl+Shift+S")) {
            if (on_save_as_) on_save_as_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("📤 Export G-Code...", "Ctrl+E")) {
            if (on_export_) on_export_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("⚙️ Settings")) {
            if (on_settings_) on_settings_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("❌ Exit", "Alt+F4")) {
            PostMessage(GetActiveWindow(), WM_CLOSE, 0, 0);
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();

    // Edit menu button
    if (ImGui::Button("✏️ Edit")) {
        ImGui::OpenPopup("EditMenu");
    }

    if (ImGui::BeginPopup("EditMenu")) {
        if (ImGui::MenuItem("↶ Undo", "Ctrl+Z")) {}
        if (ImGui::MenuItem("↷ Redo", "Ctrl+Y")) {}
        ImGui::Separator();
        if (ImGui::MenuItem("📋 Copy", "Ctrl+C")) {}
        if (ImGui::MenuItem("📋 Paste", "Ctrl+V")) {}
        ImGui::Separator();
        if (ImGui::MenuItem("🗑️ Delete", "Del")) {}
        ImGui::EndPopup();
    }

    ImGui::SameLine();

    // View menu button
    if (ImGui::Button("👁️ View")) {
        ImGui::OpenPopup("ViewMenu");
    }

    if (ImGui::BeginPopup("ViewMenu")) {
        if (ImGui::MenuItem("🔄 Reset View", "R")) {
            if (on_reset_view_) on_reset_view_();
        }
        if (ImGui::MenuItem("🔍 Zoom Fit", "F")) {
            if (on_zoom_fit_) on_zoom_fit_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("➕ Zoom In", "+")) {
            if (on_zoom_in_) on_zoom_in_();
        }
        if (ImGui::MenuItem("➖ Zoom Out", "-")) {
            if (on_zoom_out_) on_zoom_out_();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("🔲 Wireframe", "W")) {
            if (on_toggle_wireframe_) on_toggle_wireframe_();
        }
        if (ImGui::MenuItem("📐 Axes", "A")) {
            if (on_toggle_axes_) on_toggle_axes_();
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();

    // Help menu button
    if (ImGui::Button("❓ Help")) {
        ImGui::OpenPopup("HelpMenu");
    }

    if (ImGui::BeginPopup("HelpMenu")) {
        if (ImGui::MenuItem("📚 Documentation", "F1")) {
            if (on_help_) on_help_();
        }
        if (ImGui::MenuItem("🔍 Check for Updates")) {}
        ImGui::Separator();
        if (ImGui::MenuItem("ℹ️ About")) {
            if (on_about_) on_about_();
        }
        ImGui::EndPopup();
    }

    ImGui::EndGroup();
}

void TopRibbonSystem::render_quick_actions() {
    ImGui::BeginGroup();

    for (const auto& action : quick_actions_) {
        ImGui::PushStyleColor(ImGuiCol_Button, RibbonStyles::get_action_color(action.enabled, action.highlighted));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));

        ImGui::BeginDisabled(!action.enabled);

        if (ImGui::Button(action.icon.c_str())) {
            if (action.on_click) {
                action.on_click();
            }
        }

        if (ImGui::IsItemHovered() && !action.tooltip.empty()) {
            ImGui::SetTooltip("%s", action.tooltip.c_str());
        }

        ImGui::EndDisabled();
        ImGui::PopStyleColor(3);

        ImGui::SameLine();
    }

    ImGui::EndGroup();
}

void TopRibbonSystem::render_view_controls() {
    ImGui::BeginGroup();

    for (const auto& control : view_controls_) {
        ImGui::PushStyleColor(ImGuiCol_Button, RibbonStyles::get_view_control_color(control.is_active));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));

        if (ImGui::Button(control.icon.c_str())) {
            toggle_view_control(control.id);
        }

        if (ImGui::IsItemHovered() && !control.label.empty()) {
            ImGui::SetTooltip("%s", control.label.c_str());
        }

        ImGui::PopStyleColor(3);

        ImGui::SameLine();
    }

    ImGui::EndGroup();
}

void TopRibbonSystem::render_performance_monitor() {
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - 200);

    ImGui::BeginGroup();

    // FPS indicator
    ImVec4 fps_color = system_info_.fps >= 55.0f ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) :
                      system_info_.fps >= 30.0f ? ImVec4(0.8f, 0.8f, 0.2f, 1.0f) :
                      ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, fps_color);
    ImGui::Text("⚡ %.1f FPS", system_info_.fps);
    ImGui::PopStyleColor();

    ImGui::SameLine();

    // Memory indicator
    ImVec4 mem_color = system_info_.memory_usage < 70.0f ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) :
                      system_info_.memory_usage < 90.0f ? ImVec4(0.8f, 0.8f, 0.2f, 1.0f) :
                      ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, mem_color);
    ImGui::Text("💾 %.0f%%", system_info_.memory_usage);
    ImGui::PopStyleColor();

    ImGui::EndGroup();
}

void TopRibbonSystem::render_notifications() {
    ImVec2 notification_size = ImVec2(400, 30);
    float y_offset = 80.0f;

    for (size_t i = 0; i < notifications_.size(); ++i) {
        const auto& notification = notifications_[i];

        ImVec2 pos = ImVec2(ImGui::GetIO().DisplaySize.x - notification_size.x - 10, y_offset + i * 40);

        ImGui::SetNextWindowPos(pos);
        ImGui::SetNextWindowSize(notification_size);

        std::string window_name = "Notification_" + std::to_string(i);

        if (ImGui::Begin(window_name.c_str(), nullptr,
                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {

            ImVec4 bg_color = get_notification_color(notification.type);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, bg_color);

            ImGui::Text("%s %s", get_notification_icon(notification.type).c_str(), notification.message.c_str());

            if (!notification.is_persistent) {
                ImGui::SameLine();
                if (ImGui::SmallButton("×")) {
                    remove_notification(i);
                    i--; // Adjust index after removal
                }
            }

            ImGui::PopStyleColor();
        }
        ImGui::End();
    }
}

void TopRibbonSystem::render_status_bar() {
    ImVec2 ribbon_size = ImGui::GetContentRegionAvail();
    ImGui::BeginChild("StatusBar", ImVec2(ribbon_size.x, 20), true);

    // Left side: Status
    ImGui::Text("%s", system_info_.current_status.c_str());

    // Right side: Connection status
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - 150);

    ImVec4 connection_color = system_info_.is_connected_to_printer ?
                            ImVec4(0.2f, 0.8f, 0.2f, 1.0f) :
                            ImVec4(0.8f, 0.2f, 0.2f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, connection_color);
    ImGui::Text("%s Printer: %s",
                system_info_.is_connected_to_printer ? "🖨️" : "❌",
                system_info_.is_connected_to_printer ? "Connected" : "Disconnected");
    ImGui::PopStyleColor();

    ImGui::EndChild();
}

void TopRibbonSystem::collect_system_info() {
    // Get CPU info
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);

    char cpuBrand[0x40];
    memset(cpuBrand, 0, sizeof(cpuBrand));

    // Try to get CPU brand string
    int cpuInfo[4] = {-1};
    __cpuid(cpuInfo, 0x80000000);
    unsigned int nExIds = cpuInfo[0];

    char cpuBrandString[0x40] = {0};
    if (nExIds >= 0x80000004) {
        __cpuid(cpuInfo, 0x80000002);
        memcpy(cpuBrandString, cpuInfo, sizeof(cpuInfo));
        __cpuid(cpuInfo, 0x80000003);
        memcpy(cpuBrandString + 16, cpuInfo, sizeof(cpuInfo));
        __cpuid(cpuInfo, 0x80000004);
        memcpy(cpuBrandString + 32, cpuInfo, sizeof(cpuInfo));
    }

    system_info_.cpu_name = cpuBrandString;

    // Get memory info
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    system_info_.total_memory_mb = memInfo.ullTotalPhys / (1024 * 1024);
    system_info_.available_memory_mb = memInfo.ullAvailPhys / (1024 * 1024);

    // Get GPU info (simplified)
    system_info_.gpu_name = "DirectX 11 Compatible GPU";
}

void TopRibbonSystem::update_memory_usage() {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    system_info_.available_memory_mb = memInfo.ullAvailPhys / (1024 * 1024);
    system_info_.memory_usage = 100.0f - (static_cast<float>(memInfo.ullAvailPhys) / memInfo.ullTotalPhys * 100.0f);
}

void TopRibbonSystem::update_cpu_usage() {
    // Simple CPU usage estimation
    static FILETIME prevIdleTime = {0};
    static FILETIME prevKernelTime = {0};
    static FILETIME prevUserTime = {0};

    FILETIME idleTime, kernelTime, userTime;
    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        ULARGE_INTEGER idle, kernel, user;
        idle.LowPart = idleTime.dwLowDateTime;
        idle.HighPart = idleTime.dwHighDateTime;
        kernel.LowPart = kernelTime.dwLowDateTime;
        kernel.HighPart = kernelTime.dwHighDateTime;
        user.LowPart = userTime.dwLowDateTime;
        user.HighPart = userTime.dwHighDateTime;

        ULARGE_INTEGER prevIdle, prevKernel, prevUser;
        prevIdle.LowPart = prevIdleTime.dwLowDateTime;
        prevIdle.HighPart = prevIdleTime.dwHighDateTime;
        prevKernel.LowPart = prevKernelTime.dwLowDateTime;
        prevKernel.HighPart = prevKernelTime.dwHighDateTime;
        prevUser.LowPart = prevUserTime.dwLowDateTime;
        prevUser.HighPart = prevUserTime.dwHighDateTime;

        ULONGLONG idleDiff = idle.QuadPart - prevIdle.QuadPart;
        ULONGLONG kernelDiff = kernel.QuadPart - prevKernel.QuadPart;
        ULONGLONG userDiff = user.QuadPart - prevUser.QuadPart;
        ULONGLONG totalDiff = kernelDiff + userDiff;

        if (totalDiff > 0) {
            system_info_.cpu_usage = (1.0f - static_cast<float>(idleDiff) / totalDiff) * 100.0f;
        }

        prevIdleTime = idleTime;
        prevKernelTime = kernelTime;
        prevUserTime = userTime;
    }
}

void TopRibbonSystem::update_uptime() {
    system_info_.uptime_seconds++;
}

void TopRibbonSystem::cleanup_expired_notifications() {
    auto now = std::chrono::system_clock::now();

    notifications_.erase(
        std::remove_if(notifications_.begin(), notifications_.end(),
                       [now](const SystemNotification& n) {
                           if (n.is_persistent) return false;
                           auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - n.timestamp);
                           return duration.count() > n.duration_seconds;
                       }),
        notifications_.end()
    );
}

std::string TopRibbonSystem::format_memory_size(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unit = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit < 3) {
        size /= 1024.0;
        unit++;
    }

    return fmt::format("{:.1f} {}", size, units[unit]);
}

std::string TopRibbonSystem::format_uptime(int seconds) {
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;

    if (hours > 0) {
        return fmt::format("{}h {}m {}s", hours, minutes, secs);
    } else if (minutes > 0) {
        return fmt::format("{}m {}s", minutes, secs);
    } else {
        return fmt::format("{}s", secs);
    }
}

ImVec4 TopRibbonSystem::get_notification_color(SystemNotification::Type type) {
    switch (type) {
        case SystemNotification::Type::INFO:
            return ImVec4(0.2f, 0.6f, 0.8f, 0.9f);
        case SystemNotification::Type::WARNING:
            return ImVec4(0.8f, 0.6f, 0.2f, 0.9f);
        case SystemNotification::Type::ERROR:
            return ImVec4(0.8f, 0.2f, 0.2f, 0.9f);
        case SystemNotification::Type::SUCCESS:
            return ImVec4(0.2f, 0.8f, 0.2f, 0.9f);
        default:
            return ImVec4(0.5f, 0.5f, 0.5f, 0.9f);
    }
}

std::string TopRibbonSystem::get_notification_icon(SystemNotification::Type type) {
    switch (type) {
        case SystemNotification::Type::INFO:
            return "ℹ️";
        case SystemNotification::Type::WARNING:
            return "⚠️";
        case SystemNotification::Type::ERROR:
            return "❌";
        case SystemNotification::Type::SUCCESS:
            return "✅";
        default:
            return "📢";
    }
}

void TopRibbonSystem::setup_default_quick_actions() {
    // Slice action
    QuickAction slice_action;
    slice_action.id = "slice";
    slice_action.label = "Slice";
    slice_action.icon = "🔄";
    slice_action.tooltip = "Slice the current model";
    slice_action.enabled = false; // Will be enabled when model is loaded
    slice_action.on_click = []() {
        // This will be set by the main application
    };
    add_quick_action(slice_action);

    // Export action
    QuickAction export_action;
    export_action.id = "export";
    export_action.label = "Export";
    export_action.icon = "📤";
    export_action.tooltip = "Export G-Code";
    export_action.enabled = false; // Will be enabled when slicing is complete
    export_action.on_click = []() {
        // This will be set by the main application
    };
    add_quick_action(export_action);

    // Settings action
    QuickAction settings_action;
    settings_action.id = "settings";
    settings_action.label = "Settings";
    settings_action.icon = "⚙️";
    settings_action.tooltip = "Open settings";
    settings_action.enabled = true;
    settings_action.on_click = [this]() {
        if (on_settings_) on_settings_();
    };
    add_quick_action(settings_action);
}

void TopRibbonSystem::setup_default_view_controls() {
    // Reset view
    ViewControl reset_view;
    reset_view.id = "reset_view";
    reset_view.label = "Reset View";
    reset_view.icon = "🔄";
    reset_view.is_active = false;
    reset_view.on_toggle = [this]() {
        if (on_reset_view_) on_reset_view_();
    };
    add_view_control(reset_view);

    // Wireframe
    ViewControl wireframe;
    wireframe.id = "wireframe";
    wireframe.label = "Wireframe";
    wireframe.icon = "🔲";
    wireframe.is_active = false;
    wireframe.on_toggle = [this]() {
        if (on_toggle_wireframe_) on_toggle_wireframe_();
    };
    add_view_control(wireframe);

    // Axes
    ViewControl axes;
    axes.id = "axes";
    axes.label = "Show Axes";
    axes.icon = "📐";
    axes.is_active = true;
    axes.on_toggle = [this]() {
        if (on_toggle_axes_) on_toggle_axes_();
    };
    add_view_control(axes);
}

// ═══════════════════════════════════════════════════════════════════════════
// RibbonStyles Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool RibbonStyles::styles_initialized_ = false;

void RibbonStyles::apply_ribbon_style() {
    if (!styles_initialized_) {
        initialize_styles();
        styles_initialized_ = true;
    }

    ImGuiStyle& style = ImGui::GetStyle();

    // Ribbon-specific colors
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
}

void RibbonStyles::apply_button_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.FramePadding = ImVec2(8.0f, 6.0f);
    style.FrameRounding = 4.0f;
    style.FrameBorderSize = 1.0f;
}

void RibbonStyles::apply_notification_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(8.0f, 6.0f);
    style.WindowRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
}

ImVec4 RibbonStyles::get_status_color(const std::string& status) {
    if (status.find("Error") != std::string::npos || status.find("Failed") != std::string::npos) {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    } else if (status.find("Warning") != std::string::npos) {
        return ImVec4(0.8f, 0.6f, 0.2f, 1.0f);
    } else if (status.find("Complete") != std::string::npos || status.find("Success") != std::string::npos) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else {
        return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    }
}

ImVec4 RibbonStyles::get_action_color(bool enabled, bool highlighted) {
    if (!enabled) {
        return ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    } else if (highlighted) {
        return ImVec4(0.4f, 0.6f, 0.8f, 1.0f);
    } else {
        return ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    }
}

ImVec4 RibbonStyles::get_view_control_color(bool active) {
    if (active) {
        return ImVec4(0.3f, 0.6f, 0.3f, 1.0f);
    } else {
        return ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    }
}

void RibbonStyles::initialize_styles() {
    // Initialize custom styles here
}

} // namespace ribbon
} // namespace gui
} // namespace turbo_snail