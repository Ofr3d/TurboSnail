/**
 * @file enhanced_sidebar.cpp
 * @brief Implementation of Enhanced Sidebar with User Workflow Optimizations
 */

#include "enhanced_sidebar.hpp"
#include <imgui.h>
#include <filesystem>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <commdlg.h>
#include <shellapi.h>

namespace turbo_snail {
namespace gui {

namespace fs = std::filesystem;

// ═══════════════════════════════════════════════════════════════════════════
// Enhanced Sidebar Implementation
// ═══════════════════════════════════════════════════════════════════════════

EnhancedSidebar::EnhancedSidebar() {
    // Initialize state with sensible defaults
    state_.width = 280.0f;
    state_.show_recent_files = true;
    state_.show_quick_presets = true;
    state_.show_progress = true;
    state_.show_help_hints = true;
}

EnhancedSidebar::~EnhancedSidebar() = default;

void EnhancedSidebar::render(std::unique_ptr<MinimalSettingsManager>& settings_manager,
                           HWND hwnd,
                           std::function<void(const std::string&)> on_model_loaded) {
    
    // Main sidebar window with resizing capability
    ImGui::BeginChild("EnhancedSidebar", ImVec2(state_.width, 0), true, 
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    
    // Handle window resizing
    if (ImGui::GetIO().MousePos.x > ImGui::GetWindowPos().x + state_.width - 5 &&
        ImGui::GetIO().MousePos.x < ImGui::GetWindowPos().x + state_.width + 5) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            float new_width = ImGui::GetIO().MousePos.x - ImGui::GetWindowPos().x;
            state_.width = std::clamp(new_width, state_.min_width, state_.max_width);
        }
    }
    
    // Render sidebar sections
    render_header();
    render_file_loading_section(hwnd, on_model_loaded);
    
    if (state_.show_recent_files) {
        render_recent_files_section();
    }
    
    if (state_.show_quick_presets) {
        render_quick_presets_section();
    }
    
    if (current_model_.is_loaded && state_.show_project_info) {
        render_model_info_section();
    }
    
    if (current_progress_.is_active && state_.show_progress) {
        render_progress_section();
    }
    
    render_settings_section(settings_manager);
    render_action_buttons();
    
    if (state_.show_help_hints) {
        render_help_hints();
    }
    
    // Handle drag & drop
    handle_file_drag_drop();
    if (state_.is_dragging_files) {
        render_drag_drop_overlay();
    }
    
    ImGui::EndChild();
}

void EnhancedSidebar::render_header() {
    // Clean, professional header
    ImGui::SetCursorPosY(10.0f);
    ImGui::SetCursorPosX(15.0f);
    
    // Logo/title with gradient effect
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("TURBO SNAIL");
    ImGui::PopStyleColor();
    
    ImGui::SetCursorPosX(15.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::Text("Professional 3D Slicer");
    ImGui::PopStyleColor();
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

void EnhancedSidebar::render_file_loading_section(HWND hwnd, 
                                                 std::function<void(const std::string&)> on_model_loaded) {
    
    // Main load button with improved styling
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.6f, 0.9f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.4f, 0.7f, 1.0f));
    
    if (ImGui::Button("📁 Load 3D Model", ImVec2(state_.width - 30.0f, 35.0f))) {
        // Open Windows file dialog with improved filters
        OPENFILENAMEA ofn;
        char szFile[260] = {0};
        
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = "All 3D Models\0*.stl;*.obj;*.3mf;*.ply;*.step;*.stp\0"
                         "STL Files (*.stl)\0*.stl\0"
                         "OBJ Files (*.obj)\0*.obj\0"
                         "3MF Files (*.3mf)\0*.3mf\0"
                         "PLY Files (*.ply)\0*.ply\0"
                         "STEP Files (*.step;*.stp)\0*.step;*.stp\0"
                         "All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFileTitle = NULL;
        ofn.nMaxFileTitle = 0;
        ofn.lpstrInitialDir = NULL;
        ofn.lpstrTitle = "Select 3D Model File - TurboSnail";
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER | OFN_HIDEREADONLY;
        
        if (GetOpenFileNameA(&ofn) == TRUE) {
            std::string file_path(szFile);
            on_file_loaded(file_path);
            if (on_model_loaded) {
                on_model_loaded(file_path);
            }
        }
    }
    
    ImGui::PopStyleColor(3);
    
    // Show keyboard shortcut hint
    ContextHelp::show_tooltip("Load a 3D model file for slicing", "Ctrl+O");
    
    // Quick access buttons if recent files exist
    if (workflow_manager_) {
        bool file_loaded = workflow_manager_->get_recent_files().render_quick_access_buttons();
        if (file_loaded && on_model_loaded) {
            // File was selected from quick access - update model info
            // This would be called via the workflow manager callback
        }
    }
    
    ImGui::Spacing();
}

void EnhancedSidebar::render_recent_files_section() {
    if (workflow_manager_) {
        workflow_manager_->get_recent_files().render_recent_files_sidebar();
    } else {
        // Fallback if workflow manager not available
        if (ImGui::CollapsingHeader("📁 Recent Files", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::TextDisabled("  No recent files");
            ImGui::Text("  Load a model to see it here");
        }
    }
    ImGui::Spacing();
}

void EnhancedSidebar::render_quick_presets_section() {
    if (ImGui::CollapsingHeader("⚡ Quick Presets", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (workflow_manager_) {
            workflow_manager_->get_presets().render_quick_presets();
        } else {
            // Fallback preset buttons
            ImGui::Text("Print Quality:");
            if (ImGui::SmallButton("Draft")) {
                // Apply draft preset
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Normal")) {
                // Apply normal preset
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Fine")) {
                // Apply fine preset
            }
        }
        
        ImGui::Spacing();
        
        // Preset management button
        if (ImGui::SmallButton("⚙️ Manage Presets")) {
            // Show preset manager dialog
        }
        ContextHelp::show_tooltip("Create, edit, and organize print presets");
    }
    ImGui::Spacing();
}

void EnhancedSidebar::render_model_info_section() {
    if (ImGui::CollapsingHeader("📊 Model Information", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("📁 %s", current_model_.file_name.c_str());
        ImGui::Text("📐 Type: %s", current_model_.file_type.c_str());
        ImGui::Text("🔺 Triangles: %s", 
                   current_model_.triangle_count > 0 ? 
                   std::to_string(current_model_.triangle_count).c_str() : "Unknown");
        ImGui::Text("💾 Size: %.1f MB", current_model_.file_size_mb);
        
        // Model actions
        ImGui::Spacing();
        if (ImGui::SmallButton("🔍 Zoom to Fit")) {
            // Zoom to fit model in viewer
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("📐 Center")) {
            // Center model on build plate
        }
        
        ContextHelp::show_tooltip("Model manipulation tools");
    }
    ImGui::Spacing();
}

void EnhancedSidebar::render_progress_section() {
    if (!current_progress_.is_active) return;
    
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.6f, 0.3f, 0.8f));
    if (ImGui::CollapsingHeader("⏳ Progress", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PopStyleColor();
        
        // Operation name
        ImGui::Text("🔄 %s", current_progress_.operation_name.c_str());
        
        // Progress bar
        char progress_text[64];
        sprintf_s(progress_text, "%.1f%%", current_progress_.progress * 100.0f);
        ImGui::ProgressBar(current_progress_.progress, ImVec2(-1.0f, 0.0f), progress_text);
        
        // Status text
        if (!current_progress_.status_text.empty()) {
            ImGui::Text("📝 %s", current_progress_.status_text.c_str());
        }
        
        // Time estimation
        if (current_progress_.estimated_time_remaining.count() > 0) {
            ImGui::Text("⏱️ %s remaining", 
                       format_time_remaining(current_progress_.estimated_time_remaining).c_str());
        }
        
        // Cancel button if supported
        if (current_progress_.show_cancel_button) {
            if (ImGui::Button("❌ Cancel", ImVec2(-1.0f, 0.0f))) {
                cancel_operation();
            }
        }
    } else {
        ImGui::PopStyleColor();
    }
    ImGui::Spacing();
}

void EnhancedSidebar::render_settings_section(std::unique_ptr<MinimalSettingsManager>& settings_manager) {
    if (ImGui::CollapsingHeader("⚙️ Print Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (settings_manager) {
            // Show compact version of settings with search
            settings_manager->render_settings_panel();
        } else {
            ImGui::TextDisabled("Settings not available");
        }
    }
    ImGui::Spacing();
}

void EnhancedSidebar::render_action_buttons() {
    ImGui::Separator();
    ImGui::Spacing();
    
    // Primary action button - Slice
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.7f, 0.3f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.8f, 0.4f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.6f, 0.2f, 1.0f));
    
    bool can_slice = current_model_.is_loaded && !current_progress_.is_active;
    
    if (!can_slice) {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    }
    
    if (ImGui::Button("🔄 Slice Model", ImVec2(-1.0f, 40.0f)) && can_slice) {
        if (on_slice_) {
            on_slice_();
        }
    }
    
    if (!can_slice) {
        ImGui::PopStyleVar();
    }
    
    ImGui::PopStyleColor(3);
    
    ContextHelp::show_tooltip("Generate G-code from the loaded 3D model", "F5");
    
    ImGui::Spacing();
    
    // Secondary actions
    float button_width = (state_.width - 45.0f) / 2.0f;
    
    if (ImGui::Button("💾 Export", ImVec2(button_width, 0.0f))) {
        if (on_export_) {
            on_export_();
        }
    }
    ContextHelp::show_tooltip("Export G-code to file", "Ctrl+E");
    
    ImGui::SameLine();
    if (ImGui::Button("❓ Help", ImVec2(button_width, 0.0f))) {
        if (on_help_) {
            on_help_("main_workflow");
        }
    }
    ContextHelp::show_tooltip("Show help and documentation", "F1");
    
    ImGui::Spacing();
}

void EnhancedSidebar::render_help_hints() {
    ImGui::Separator();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    
    ImGui::Text("💡 Quick Tips:");
    ImGui::Text("• Drag & drop 3D files anywhere");
    ImGui::Text("• Use Ctrl+O to open files");
    ImGui::Text("• F5 to slice current model");
    ImGui::Text("• Right-click for context menus");
    
    ImGui::PopStyleColor();
}

void EnhancedSidebar::render_drag_drop_overlay() {
    // Render drag & drop visual feedback
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 window_pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();
    
    // Semi-transparent overlay
    draw_list->AddRectFilled(window_pos, 
                           ImVec2(window_pos.x + window_size.x, window_pos.y + window_size.y),
                           IM_COL32(0, 100, 200, 100));
    
    // Drop zone indication
    ImVec2 text_size = ImGui::CalcTextSize("📁 Drop 3D files here");
    ImVec2 text_pos = ImVec2(window_pos.x + (window_size.x - text_size.x) * 0.5f,
                           window_pos.y + (window_size.y - text_size.y) * 0.5f);
    
    draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 255), "📁 Drop 3D files here");
}

void EnhancedSidebar::handle_file_drag_drop() {
    // Check for drag & drop operations
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILES")) {
            // Handle dropped files
            std::vector<std::string> files;
            // TODO: Parse payload data for file paths
            process_dropped_files(files);
        }
        ImGui::EndDragDropTarget();
    }
    
    // Visual feedback for drag operations
    if (DragDropHandler::is_dragging()) {
        state_.is_dragging_files = true;
        state_.drag_drop_preview = "Ready to drop files...";
    } else {
        state_.is_dragging_files = false;
    }
}

void EnhancedSidebar::on_file_loaded(const std::string& file_path) {
    update_model_info(file_path);
    
    // Add to recent files
    if (workflow_manager_) {
        workflow_manager_->get_recent_files().add_file(file_path);
    }
}

void EnhancedSidebar::start_operation(const std::string& name, bool can_cancel) {
    current_progress_.operation_name = name;
    current_progress_.progress = 0.0f;
    current_progress_.status_text = "Initializing...";
    current_progress_.is_active = true;
    current_progress_.show_cancel_button = can_cancel;
    current_progress_.start_time = std::chrono::steady_clock::now();
}

void EnhancedSidebar::update_progress(float progress, const std::string& status) {
    current_progress_.progress = std::clamp(progress, 0.0f, 1.0f);
    if (!status.empty()) {
        current_progress_.status_text = status;
    }
    
    // Estimate time remaining
    if (progress > 0.0f) {
        auto elapsed = std::chrono::steady_clock::now() - current_progress_.start_time;
        auto total_estimated = std::chrono::duration_cast<std::chrono::seconds>(elapsed) / progress;
        current_progress_.estimated_time_remaining = total_estimated - 
            std::chrono::duration_cast<std::chrono::seconds>(elapsed);
    }
}

void EnhancedSidebar::complete_operation(const std::string& result_message) {
    current_progress_.is_active = false;
    current_progress_.progress = 1.0f;
    current_progress_.status_text = result_message.empty() ? "Completed" : result_message;
    
    // TODO: Show completion notification
}

void EnhancedSidebar::update_model_info(const std::string& file_path) {
    current_model_.file_path = file_path;
    current_model_.file_name = fs::path(file_path).filename().string();
    current_model_.file_type = fs::path(file_path).extension().string();
    current_model_.is_loaded = true;
    
    // Get file size
    if (fs::exists(file_path)) {
        current_model_.file_size_mb = fs::file_size(file_path) / (1024.0f * 1024.0f);
    }
    
    // TODO: Get triangle count from loaded model
    current_model_.triangle_count = 0;
}

std::string EnhancedSidebar::format_file_size(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unit_index = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unit_index < 3) {
        size /= 1024.0;
        unit_index++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << size << " " << units[unit_index];
    return oss.str();
}

std::string EnhancedSidebar::format_time_remaining(std::chrono::seconds seconds) {
    int total_seconds = seconds.count();
    int minutes = total_seconds / 60;
    int remaining_seconds = total_seconds % 60;
    
    if (minutes > 0) {
        return std::to_string(minutes) + "m " + std::to_string(remaining_seconds) + "s";
    } else {
        return std::to_string(remaining_seconds) + "s";
    }
}

bool EnhancedSidebar::is_valid_model_file(const std::string& file_path) {
    std::string ext = fs::path(file_path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    return ext == ".stl" || ext == ".obj" || ext == ".3mf" || 
           ext == ".ply" || ext == ".step" || ext == ".stp";
}

void EnhancedSidebar::process_dropped_files(const std::vector<std::string>& files) {
    for (const auto& file : files) {
        if (is_valid_model_file(file)) {
            on_file_loaded(file);
            // Load first valid file found
            break;
        }
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Context Help Implementation
// ═══════════════════════════════════════════════════════════════════════════

std::string ContextHelp::current_context_;
bool ContextHelp::show_help_overlay_ = false;

void ContextHelp::show_tooltip(const char* text, const char* shortcut) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("%s", text);
        if (shortcut) {
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Shortcut: %s", shortcut);
        }
        ImGui::EndTooltip();
    }
}

void ContextHelp::show_help_marker(const char* desc) {
    ImGui::TextDisabled("(?)");
    show_tooltip(desc);
}

// ═══════════════════════════════════════════════════════════════════════════
// Drag Drop Handler Stubs (Platform-specific implementation needed)
// ═══════════════════════════════════════════════════════════════════════════

bool DragDropHandler::drag_drop_enabled_ = false;
std::vector<std::string> DragDropHandler::dropped_files_;

void DragDropHandler::enable_drag_drop(HWND hwnd) {
    // TODO: Implement Windows drag & drop registration
    drag_drop_enabled_ = true;
}

void DragDropHandler::disable_drag_drop(HWND hwnd) {
    drag_drop_enabled_ = false;
}

bool DragDropHandler::is_dragging() {
    // TODO: Implement drag state detection
    return false;
}

std::vector<std::string> DragDropHandler::get_dropped_files() {
    auto files = dropped_files_;
    dropped_files_.clear();
    return files;
}

} // namespace gui
} // namespace turbo_snail