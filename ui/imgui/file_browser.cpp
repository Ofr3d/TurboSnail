/**
 * @file file_browser.cpp
 * @brief Implementation of comprehensive file browser
 */

#include "file_browser.hpp"
#include <imgui_internal.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <Windows.h>
#include <nlohmann/json.hpp>
#include <fmt/format.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace file_browser {

// ═══════════════════════════════════════════════════════════════════════════
// FileBrowser Implementation
// ═══════════════════════════════════════════════════════════════════════════

FileBrowser::FileBrowser() : initialized_(false) {
    // Initialize with default state
    state_.current_directory = std::filesystem::current_path().string();
    state_.show_preview = true;
    state_.show_details = false;
    state_.sort_by = "name";
}

FileBrowser::~FileBrowser() {
    if (initialized_) {
        SaveSettings();
        SaveRecentFiles();
    }
}

bool FileBrowser::Initialize() {
    if (initialized_) return true;

    // Load settings and recent files
    LoadSettings();
    LoadRecentFiles();
    load_favorites();

    // Set up default directory
    if (state_.current_directory.empty() || !std::filesystem::exists(state_.current_directory)) {
        state_.current_directory = std::filesystem::current_path().string();
    }

    initialized_ = true;
    refresh_directory();

    return true;
}

void FileBrowser::Render() {
    if (!initialized_) {
        Initialize();
    }

    // Auto-refresh if enabled
    if (config_.auto_refresh) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_refresh_).count();
        if (elapsed > config_.refresh_interval_ms || needs_refresh_) {
            refresh_directory();
            last_refresh_ = now;
            needs_refresh_ = false;
        }
    }

    // Main browser layout
    RenderNavigationControls();
    ImGui::SameLine();
    RenderFilterControls();

    // File list area
    if (ImGui::BeginChild("FileList", ImVec2(0, -100), true)) {
        RenderFileList();
    }
    ImGui::EndChild();

    // Preview and details area
    if (state_.show_preview && !state_.selected_file.empty()) {
        ImGui::SameLine();
        RenderPreviewPanel();
    }

    // Status bar
    if (ImGui::BeginChild("StatusBar", ImVec2(0, 25), false)) {
        ImGui::Text("📁 %s | %zu items", state_.current_directory.c_str(), directory_entries_.size());
    }
    ImGui::EndChild();
}

void FileBrowser::RenderFileList() {
    if (directory_entries_.empty()) {
        ImGui::Text("📭 No files found");
        return;
    }

    // Header row for details view
    if (state_.show_details) {
        ImGui::Columns(4, "FileColumns");
        ImGui::Separator();
        ImGui::Text("Name"); ImGui::NextColumn();
        ImGui::Text("Size"); ImGui::NextColumn();
        ImGui::Text("Date"); ImGui::NextColumn();
        ImGui::Text("Type"); ImGui::NextColumn();
        ImGui::Separator();
    }

    // Render file entries
    int index = 0;
    for (const auto& entry : directory_entries_) {
        if (!matches_filter(entry)) continue;

        render_file_entry(entry, index++);
    }

    if (state_.show_details) {
        ImGui::Columns(1);
        ImGui::Separator();
    }
}

void FileBrowser::RenderPreviewPanel() {
    ImGui::BeginChild("PreviewPanel", ImVec2(300, 0), true);

    if (!state_.selected_file.empty()) {
        std::filesystem::path selected_path(state_.selected_file);
        if (std::filesystem::exists(selected_path)) {
            // Generate or get cached preview
            auto it = preview_cache_.find(state_.selected_file);
            if (it == preview_cache_.end()) {
                it = preview_cache_.emplace(state_.selected_file, GeneratePreview(state_.selected_file)).first;
            }

            const FilePreview& preview = it->second;

            // File information
            ImGui::Text("📄 %s", preview.filename.c_str());
            ImGui::Text("📁 %s", preview.path.c_str());
            ImGui::Separator();

            // Basic info
            ImGui::Text("Size: %s", format_file_size(preview.file_size).c_str());
            ImGui::Text("Modified: %s", format_date_time(preview.modified_time).c_str());
            ImGui::Text("Type: %s", GetFileTypeDescription(preview.type).c_str());

            if (preview.type != FileType::UNKNOWN && preview.type != FileType::GCODE) {
                ImGui::Separator();
                ImGui::Text("🔺 Triangles: %d", preview.triangle_count);
                ImGui::Text("📐 Vertices: %d", preview.vertex_count);
                ImGui::Text("📦 Volume: %.2f cm³", preview.volume_cm3);

                if (preview.bounding_box_max.x > 0) {
                    ImGui::Text("📏 Size: %.1f × %.1f × %.1f mm",
                               preview.bounding_box_max.x - preview.bounding_box_min.x,
                               preview.bounding_box_max.y - preview.bounding_box_min.y,
                               preview.bounding_box_max.z - preview.bounding_box_min.z);
                }
            }

            // Validation status
            if (!preview.is_valid) {
                ImGui::Separator();
                ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "❌ %s", preview.validation_message.c_str());
            }

            // Metadata
            if (!preview.metadata.empty()) {
                ImGui::Separator();
                ImGui::Text("📋 Metadata:");
                for (const auto& [key, value] : preview.metadata) {
                    ImGui::Text("   %s: %s", key.c_str(), value.c_str());
                }
            }
        }
    } else {
        ImGui::Text("📭 No file selected");
    }

    ImGui::EndChild();
}

void FileBrowser::RenderNavigationControls() {
    ImGui::BeginGroup();

    // Navigation buttons
    if (ImGui::Button("🏠")) {
        NavigateHome();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Home");

    ImGui::SameLine();
    if (ImGui::Button("⬅️") && state_.history_index > 0) {
        NavigateBack();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back");

    ImGui::SameLine();
    if (ImGui::Button("➡️") && state_.history_index < static_cast<int>(state_.navigation_history.size()) - 1) {
        NavigateForward();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Forward");

    ImGui::SameLine();
    if (ImGui::Button("⬆️")) {
        NavigateUp();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Up");

    ImGui::SameLine();
    ImGui::Spacing();

    // Current directory breadcrumb
    render_breadcrumb_navigation();

    ImGui::EndGroup();
}

void FileBrowser::RenderFilterControls() {
    ImGui::BeginGroup();

    // Search filter
    ImGui::PushItemWidth(200);
    if (ImGui::InputText("🔍 Search", &state_.search_filter)) {
        needs_refresh_ = true;
    }
    ImGui::PopItemWidth();

    ImGui::SameLine();

    // View options
    if (ImGui::Button("👁️")) {
        state_.show_details = !state_.show_details;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(state_.show_details ? "Simple View" : "Detailed View");

    ImGui::SameLine();
    if (ImGui::Button("🖼️")) {
        state_.show_preview = !state_.show_preview;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(state_.show_preview ? "Hide Preview" : "Show Preview");

    ImGui::EndGroup();
}

void FileBrowser::RenderRecentFiles() {
    if (ImGui::BeginMenu("Recent Files")) {
        for (const auto& recent : recent_files_) {
            if (ImGui::MenuItem(recent.display_name.c_str())) {
                if (on_file_opened_) {
                    on_file_opened_(recent.path);
                }
            }
        }

        if (recent_files_.empty()) {
            ImGui::TextDisabled("No recent files");
        }

        ImGui::Separator();
        if (ImGui::MenuItem("Clear Recent Files")) {
            ClearRecentFiles();
        }

        ImGui::EndMenu();
    }
}

void FileBrowser::RenderFavorites() {
    if (ImGui::BeginMenu("Favorites")) {
        for (const auto& [path, name] : favorites_) {
            if (ImGui::MenuItem(name.c_str())) {
                NavigateTo(path);
            }
        }

        if (favorites_.empty()) {
            ImGui::TextDisabled("No favorites");
        }

        ImGui::EndMenu();
    }
}

bool FileBrowser::OpenFile(const std::string& path) {
    if (!std::filesystem::exists(path)) {
        return false;
    }

    // Add to recent files
    AddRecentFile(path);

    // Call callback
    if (on_file_opened_) {
        on_file_opened_(path);
    }

    return true;
}

bool FileBrowser::SaveFile(const std::string& path, const std::string& content) {
    try {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        file.write(content.data(), content.size());
        file.close();

        // Refresh directory
        needs_refresh_ = true;

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::string FileBrowser::ShowOpenDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    // Build filter string
    std::string filter = "Supported Files\0*.stl;*.obj;*.3mf;*.ply;*.step;*.gcode\0";
    filter += "STL Files\0*.stl\0OBJ Files\0*.obj\03MF Files\0*.3mf\0";
    filter += "PLY Files\0*.ply\0STEP Files\0*.step\0G-code Files\0*.gcode\0";
    filter += "All Files\0*.*\0";

    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(szFile);
    }

    return "";
}

std::string FileBrowser::ShowSaveDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    ofn.lpstrFilter = "G-code Files\0*.gcode\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameA(&ofn) == TRUE) {
        // Ensure .gcode extension
        std::string result = szFile;
        if (result.size() < 6 || result.substr(result.size() - 6) != ".gcode") {
            result += ".gcode";
        }
        return result;
    }

    return "";
}

std::vector<std::string> FileBrowser::ShowOpenMultipleDialog() {
    // This is a simplified version - in a real implementation,
    // you would use a more sophisticated dialog that supports multiple selection
    std::vector<std::string> result;
    std::string file = ShowOpenDialog();
    if (!file.empty()) {
        result.push_back(file);
    }
    return result;
}

void FileBrowser::NavigateTo(const std::string& path) {
    if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
        add_to_history(state_.current_directory);
        state_.current_directory = path;
        state_.selected_file.clear();
        state_.selected_files.clear();
        needs_refresh_ = true;

        if (on_directory_changed_) {
            on_directory_changed_(path);
        }
    }
}

void FileBrowser::NavigateUp() {
    std::filesystem::path current(state_.current_directory);
    if (current.has_parent_path()) {
        NavigateTo(current.parent_path().string());
    }
}

void FileBrowser::NavigateBack() {
    if (state_.history_index > 0) {
        state_.history_index--;
        state_.current_directory = state_.navigation_history[state_.history_index];
        needs_refresh_ = true;
    }
}

void FileBrowser::NavigateForward() {
    if (state_.history_index < static_cast<int>(state_.navigation_history.size()) - 1) {
        state_.history_index++;
        state_.current_directory = state_.navigation_history[state_.history_index];
        needs_refresh_ = true;
    }
}

void FileBrowser::NavigateHome() {
    NavigateTo(std::filesystem::current_path().string());
}

void FileBrowser::SelectFile(const std::string& path) {
    state_.selected_file = path;
    state_.selected_files = {path};

    if (on_file_selected_) {
        on_file_selected_(path);
    }
}

void FileBrowser::SelectMultiple(const std::vector<std::string>& paths) {
    state_.selected_files = paths;
    if (!paths.empty()) {
        state_.selected_file = paths[0];
    }
}

void FileBrowser::ClearSelection() {
    state_.selected_file.clear();
    state_.selected_files.clear();
}

void FileBrowser::AddRecentFile(const std::string& path) {
    if (path.empty()) return;

    // Remove existing entry if present
    auto it = std::remove_if(recent_files_.begin(), recent_files_.end(),
                             [&path](const RecentFile& rf) { return rf.path == path; });
    recent_files_.erase(it, recent_files_.end());

    // Create new recent file entry
    RecentFile recent;
    recent.path = path;
    recent.display_name = std::filesystem::path(path).filename().string();
    recent.type = DetectFileType(path);
    recent.last_accessed = std::chrono::system_clock::now();
    recent.access_count = 1;

    // Add to beginning
    recent_files_.insert(recent_files_.begin(), recent);

    // Trim to max size
    while (recent_files_.size() > static_cast<size_t>(config_.max_recent_files)) {
        recent_files_.pop_back();
    }

    SaveRecentFiles();
}

void FileBrowser::RemoveRecentFile(const std::string& path) {
    recent_files_.erase(
        std::remove_if(recent_files_.begin(), recent_files_.end(),
                      [&path](const RecentFile& rf) { return rf.path == path; }),
        recent_files_.end());

    SaveRecentFiles();
}

void FileBrowser::ClearRecentFiles() {
    recent_files_.clear();
    SaveRecentFiles();
}

void FileBrowser::AddFavorite(const std::string& path, const std::string& name) {
    if (name.empty()) {
        favorites_.emplace_back(path, std::filesystem::path(path).filename().string());
    } else {
        favorites_.emplace_back(path, name);
    }
    save_favorites();
}

void FileBrowser::RemoveFavorite(const std::string& path) {
    favorites_.erase(
        std::remove_if(favorites_.begin(), favorites_.end(),
                      [&path](const auto& pair) { return pair.first == path; }),
        favorites_.end());

    save_favorites();
}

FileType FileBrowser::DetectFileType(const std::string& path) const {
    std::filesystem::path file_path(path);
    std::string extension = file_path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    if (extension == ".stl") return FileType::STL;
    if (extension == ".obj") return FileType::OBJ;
    if (extension == ".3mf") return FileType::THREE_MF;
    if (extension == ".ply") return FileType::PLY;
    if (extension == ".step" || extension == ".stp") return FileType::STEP;
    if (extension == ".gcode" || extension == ".gco") return FileType::GCODE;
    if (extension == ".tsproj") return FileType::PROJECT;

    return FileType::UNKNOWN;
}

std::string FileBrowser::GetFileExtension(FileType type) const {
    switch (type) {
        case FileType::STL: return ".stl";
        case FileType::OBJ: return ".obj";
        case FileType::THREE_MF: return ".3mf";
        case FileType::PLY: return ".ply";
        case FileType::STEP: return ".step";
        case FileType::GCODE: return ".gcode";
        case FileType::PROJECT: return ".tsproj";
        default: return "";
    }
}

std::string FileBrowser::GetFileTypeDescription(FileType type) const {
    switch (type) {
        case FileType::STL: return "STL Model";
        case FileType::OBJ: return "OBJ Model";
        case FileType::THREE_MF: return "3MF Model";
        case FileType::PLY: return "PLY Model";
        case FileType::STEP: return "STEP Model";
        case FileType::GCODE: return "G-code";
        case FileType::PROJECT: return "TurboSnail Project";
        default: return "Unknown";
    }
}

std::vector<std::string> FileBrowser::GetSupportedExtensions() const {
    return {
        ".stl", ".obj", ".3mf", ".ply", ".step", ".stp", ".gcode", ".gco", ".tsproj"
    };
}

FilePreview FileBrowser::GeneratePreview(const std::string& path) {
    FilePreview preview;

    try {
        std::filesystem::path file_path(path);
        preview.filename = file_path.filename().string();
        preview.path = path;
        preview.type = DetectFileType(path);
        preview.file_size = std::filesystem::file_size(path);
        preview.modified_time = std::filesystem::last_write_time(path);

        // Generate type-specific preview
        switch (preview.type) {
            case FileType::STL:
                preview = generate_stl_preview(path);
                break;
            case FileType::OBJ:
                preview = generate_obj_preview(path);
                break;
            case FileType::THREE_MF:
                preview = generate_3mf_preview(path);
                break;
            case FileType::PLY:
                preview = generate_ply_preview(path);
                break;
            case FileType::STEP:
                preview = generate_step_preview(path);
                break;
            default:
                break;
        }

        preview.is_valid = true;
    } catch (const std::exception& e) {
        preview.is_valid = false;
        preview.validation_message = e.what();
    }

    return preview;
}

bool FileBrowser::GenerateThumbnail(const std::string& path, std::vector<unsigned char>& thumbnail_data) {
    // Placeholder implementation
    // In a real implementation, this would generate actual thumbnail images
    return false;
}

std::vector<std::string> FileBrowser::GetFilteredFiles() const {
    std::vector<std::string> result;

    for (const auto& entry : directory_entries_) {
        if (matches_filter(entry)) {
            result.push_back(entry.path().string());
        }
    }

    return result;
}

bool FileBrowser::LoadSettings() {
    try {
        std::filesystem::path settings_path = std::filesystem::path(getenv("APPDATA")) / "TurboSnail" / "file_browser_settings.json";

        if (!std::filesystem::exists(settings_path)) {
            return false;
        }

        std::ifstream file(settings_path);
        json j;
        file >> j;

        // Load configuration
        if (j.contains("config")) {
            const auto& config_json = j["config"];
            config_.max_recent_files = config_json.value("max_recent_files", 20);
            config_.max_history_entries = config_json.value("max_history_entries", 50);
            config_.remember_navigation = config_json.value("remember_navigation", true);
            config_.auto_refresh = config_json.value("auto_refresh", true);
            config_.default_directory = config_json.value("default_directory", "");
        }

        // Load state
        if (j.contains("state") && config_.remember_navigation) {
            const auto& state_json = j["state"];
            state_.current_directory = state_json.value("current_directory", "");
            state_.show_hidden_files = state_json.value("show_hidden_files", false);
            state_.show_preview = state_json.value("show_preview", true);
            state_.show_details = state_json.value("show_details", false);
            state_.sort_by = state_json.value("sort_by", "name");
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileBrowser::SaveSettings() {
    try {
        std::filesystem::path settings_dir = std::filesystem::path(getenv("APPDATA")) / "TurboSnail";
        std::filesystem::create_directories(settings_dir);

        std::filesystem::path settings_path = settings_dir / "file_browser_settings.json";

        json j;

        // Save configuration
        j["config"] = {
            {"max_recent_files", config_.max_recent_files},
            {"max_history_entries", config_.max_history_entries},
            {"remember_navigation", config_.remember_navigation},
            {"auto_refresh", config_.auto_refresh},
            {"default_directory", config_.default_directory}
        };

        // Save state
        j["state"] = {
            {"current_directory", state_.current_directory},
            {"show_hidden_files", state_.show_hidden_files},
            {"show_preview", state_.show_preview},
            {"show_details", state_.show_details},
            {"sort_by", state_.sort_by}
        };

        std::ofstream file(settings_path);
        file << j.dump(2);

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void FileBrowser::LoadRecentFiles() {
    try {
        std::filesystem::path recent_path = std::filesystem::path(getenv("APPDATA")) / "TurboSnail" / "recent_files.json";

        if (!std::filesystem::exists(recent_path)) {
            return;
        }

        std::ifstream file(recent_path);
        json j;
        file >> j;

        recent_files_.clear();
        for (const auto& item : j) {
            RecentFile recent;
            recent.path = item.value("path", "");
            recent.display_name = item.value("display_name", "");
            recent.access_count = item.value("access_count", 1);

            // Parse timestamp
            if (item.contains("last_accessed")) {
                auto timestamp = std::chrono::system_clock::from_time_t(item["last_accessed"]);
                recent.last_accessed = timestamp;
            } else {
                recent.last_accessed = std::chrono::system_clock::now();
            }

            if (!recent.path.empty()) {
                recent_files_.push_back(recent);
            }
        }
    } catch (const std::exception&) {
        recent_files_.clear();
    }
}

void FileBrowser::SaveRecentFiles() {
    try {
        std::filesystem::path recent_dir = std::filesystem::path(getenv("APPDATA")) / "TurboSnail";
        std::filesystem::create_directories(recent_dir);

        std::filesystem::path recent_path = recent_dir / "recent_files.json";

        json j = json::array();

        for (const auto& recent : recent_files_) {
            json item;
            item["path"] = recent.path;
            item["display_name"] = recent.display_name;
            item["access_count"] = recent.access_count;
            item["last_accessed"] = std::chrono::system_clock::to_time_t(recent.last_accessed);
            j.push_back(item);
        }

        std::ofstream file(recent_path);
        file << j.dump(2);
    } catch (const std::exception&) {
        // Ignore save errors
    }
}

// Private helper methods
void FileBrowser::refresh_directory() {
    directory_entries_.clear();

    try {
        for (const auto& entry : std::filesystem::directory_iterator(state_.current_directory)) {
            if (is_file_supported(entry)) {
                directory_entries_.push_back(entry);
            }
        }
    } catch (const std::exception&) {
        // Ignore directory access errors
    }

    sort_directory_entries();
}

void FileBrowser::sort_directory_entries() {
    std::sort(directory_entries_.begin(), directory_entries_.end(),
              [this](const std::filesystem::directory_entry& a, const std::filesystem::directory_entry& b) {
                  if (a.is_directory() != b.is_directory()) {
                      return a.is_directory(); // Directories first
                  }

                  if (state_.sort_by == "name") {
                      return state_.sort_ascending ? a.path().filename() < b.path().filename()
                                                 : a.path().filename() > b.path().filename();
                  } else if (state_.sort_by == "size") {
                      size_t size_a = a.is_directory() ? 0 : a.file_size();
                      size_t size_b = b.is_directory() ? 0 : b.file_size();
                      return state_.sort_ascending ? size_a < size_b : size_a > size_b;
                  } else if (state_.sort_by == "date") {
                      auto time_a = std::filesystem::last_write_time(a);
                      auto time_b = std::filesystem::last_write_time(b);
                      return state_.sort_ascending ? time_a < time_b : time_a > time_b;
                  } else if (state_.sort_by == "type") {
                      std::string ext_a = a.path().extension().string();
                      std::string ext_b = b.path().extension().string();
                      return state_.sort_ascending ? ext_a < ext_b : ext_a > ext_b;
                  }

                  return a.path().filename() < b.path().filename();
              });
}

void FileBrowser::update_current_directory() {
    refresh_directory();
}

void FileBrowser::render_file_entry(const std::filesystem::directory_entry& entry, int index) {
    std::string path = entry.path().string();
    std::string filename = entry.path().filename().string();
    bool is_selected = path == state_.selected_file;

    // File icon and name
    if (entry.is_directory()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.6f, 1.0f));
        ImGui::Text("📁 %s", filename.c_str());
        ImGui::PopStyleColor();
    } else {
        FileType type = DetectFileType(path);
        ImVec4 color = get_file_type_color(type);
        ImGui::PushStyleColor(ImGuiCol_Text, color);

        if (state_.show_details) {
            ImGui::Text("%s", filename.c_str());
            ImGui::NextColumn();
            ImGui::Text("%s", format_file_size(entry.file_size()).c_str());
            ImGui::NextColumn();
            ImGui::Text("%s", format_date_time(entry.last_write_time()).c_str());
            ImGui::NextColumn();
            ImGui::Text("%s", GetFileTypeDescription(type).c_str());
            ImGui::NextColumn();
        } else {
            ImGui::Text("%s %s",
                       type == FileType::STL ? "🔺" :
                       type == FileType::OBJ ? "📦" :
                       type == FileType::THREE_MF ? "📦" :
                       type == FileType::PLY ? "🔺" :
                       type == FileType::STEP ? "📐" :
                       type == FileType::GCODE ? "📝" : "📄",
                       filename.c_str());
        }

        ImGui::PopStyleColor();
    }

    // Handle selection and double-click
    if (ImGui::IsItemClicked()) {
        if (entry.is_directory()) {
            NavigateTo(path);
        } else {
            SelectFile(path);
        }
    }

    if (ImGui::IsItemDoubleClicked() && !entry.is_directory()) {
        OpenFile(path);
    }

    // Context menu
    if (ImGui::BeginPopupContextItem()) {
        render_context_menu(entry);
        ImGui::EndPopup();
    }
}

void FileBrowser::render_context_menu(const std::filesystem::directory_entry& entry) {
    std::string path = entry.path().string();

    if (ImGui::MenuItem("Open")) {
        if (entry.is_directory()) {
            NavigateTo(path);
        } else {
            OpenFile(path);
        }
    }

    if (ImGui::MenuItem("Add to Favorites")) {
        AddFavorite(path);
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Show in Explorer")) {
        std::string command = "explorer.exe /select,\"" + path + "\"";
        WinExec(command.c_str(), SW_NORMAL);
    }
}

void FileBrowser::render_breadcrumb_navigation() {
    std::filesystem::path current_path(state_.current_directory);
    std::vector<std::string> components;

    // Split path into components
    for (const auto& component : current_path) {
        components.push_back(component.string());
    }

    // Render breadcrumb
    std::string accumulated_path;
    for (size_t i = 0; i < components.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine();
            ImGui::TextDisabled("/");
            ImGui::SameLine();
        }

        accumulated_path += (i == 0 ? "" : "\\") + components[i];

        if (ImGui::SmallButton(components[i].c_str())) {
            NavigateTo(accumulated_path);
        }
    }
}

void FileBrowser::render_file_details(const std::string& path) {
    // This would show detailed file information in a tooltip or separate panel
    // Implementation depends on specific requirements
}

bool FileBrowser::is_file_supported(const std::filesystem::directory_entry& entry) const {
    if (entry.is_directory()) {
        return true;
    }

    FileType type = DetectFileType(entry.path().string());
    return state_.file_type_filter.count(type) > 0;
}

bool FileBrowser::matches_filter(const std::filesystem::directory_entry& entry) const {
    // Hidden files filter
    if (!state_.show_hidden_files) {
        std::string filename = entry.path().filename().string();
        if (!filename.empty() && filename[0] == '.') {
            return false;
        }
    }

    // Search filter
    if (!state_.search_filter.empty()) {
        std::string filename = entry.path().filename().string();
        std::string search_lower = state_.search_filter;
        std::string filename_lower = filename;
        std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);
        std::transform(filename_lower.begin(), filename_lower.end(), filename_lower.begin(), ::tolower);

        if (filename_lower.find(search_lower) == std::string::npos) {
            return false;
        }
    }

    return is_file_supported(entry);
}

std::string FileBrowser::format_file_size(size_t size) const {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unit = 0;
    double dsize = static_cast<double>(size);

    while (dsize >= 1024.0 && unit < 3) {
        dsize /= 1024.0;
        unit++;
    }

    return fmt::format("{:.1f} {}", dsize, units[unit]);
}

std::string FileBrowser::format_date_time(const std::chrono::system_clock::time_point& time) const {
    std::time_t time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::localtime(&time_t);

    char buffer[100];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tm);

    return std::string(buffer);
}

ImVec4 FileBrowser::get_file_type_color(FileType type) const {
    switch (type) {
        case FileType::STL: return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
        case FileType::OBJ: return ImVec4(0.2f, 0.6f, 0.8f, 1.0f);
        case FileType::THREE_MF: return ImVec4(0.8f, 0.2f, 0.8f, 1.0f);
        case FileType::PLY: return ImVec4(0.8f, 0.6f, 0.2f, 1.0f);
        case FileType::STEP: return ImVec4(0.6f, 0.2f, 0.8f, 1.0f);
        case FileType::GCODE: return ImVec4(0.8f, 0.8f, 0.2f, 1.0f);
        case FileType::PROJECT: return ImVec4(0.2f, 0.8f, 0.8f, 1.0f);
        default: return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    }
}

void FileBrowser::load_favorites() {
    try {
        std::filesystem::path favorites_path = std::filesystem::path(getenv("APPDATA")) / "TurboSnail" / "favorites.json";

        if (!std::filesystem::exists(favorites_path)) {
            return;
        }

        std::ifstream file(favorites_path);
        json j;
        file >> j;

        favorites_.clear();
        for (const auto& item : j) {
            std::string path = item.value("path", "");
            std::string name = item.value("name", "");
            if (!path.empty()) {
                favorites_.emplace_back(path, name.empty() ? std::filesystem::path(path).filename().string() : name);
            }
        }
    } catch (const std::exception&) {
        favorites_.clear();
    }
}

void FileBrowser::save_favorites() {
    try {
        std::filesystem::path favorites_dir = std::filesystem::path(getenv("APPDATA")) / "TurboSnail";
        std::filesystem::create_directories(favorites_dir);

        std::filesystem::path favorites_path = favorites_dir / "favorites.json";

        json j = json::array();

        for (const auto& [path, name] : favorites_) {
            json item;
            item["path"] = path;
            item["name"] = name;
            j.push_back(item);
        }

        std::ofstream file(favorites_path);
        file << j.dump(2);
    } catch (const std::exception&) {
        // Ignore save errors
    }
}

void FileBrowser::add_to_history(const std::string& path) {
    // Remove forward occurrences
    auto it = std::find(state_.navigation_history.begin() + state_.history_index + 1,
                       state_.navigation_history.end(), path);
    if (it != state_.navigation_history.end()) {
        state_.navigation_history.erase(it);
    }

    state_.navigation_history.push_back(path);
    state_.history_index = static_cast<int>(state_.navigation_history.size()) - 1;

    // Trim history
    while (state_.navigation_history.size() > static_cast<size_t>(config_.max_history_entries)) {
        state_.navigation_history.erase(state_.navigation_history.begin());
        state_.history_index--;
    }
}

// Preview generation methods (simplified implementations)
FilePreview FileBrowser::generate_stl_preview(const std::string& path) {
    FilePreview preview;
    // In a real implementation, this would parse STL files and extract geometry info
    preview.triangle_count = 1000; // Placeholder
    preview.vertex_count = 500;   // Placeholder
    preview.volume_cm3 = 10.5f;    // Placeholder
    return preview;
}

FilePreview FileBrowser::generate_obj_preview(const std::string& path) {
    FilePreview preview;
    // In a real implementation, this would parse OBJ files and extract geometry info
    preview.triangle_count = 2000; // Placeholder
    preview.vertex_count = 1000;  // Placeholder
    preview.volume_cm3 = 15.2f;    // Placeholder
    return preview;
}

FilePreview FileBrowser::generate_3mf_preview(const std::string& path) {
    FilePreview preview;
    // In a real implementation, this would parse 3MF files and extract geometry info
    preview.triangle_count = 1500; // Placeholder
    preview.vertex_count = 750;   // Placeholder
    preview.volume_cm3 = 12.8f;    // Placeholder
    return preview;
}

FilePreview FileBrowser::generate_ply_preview(const std::string& path) {
    FilePreview preview;
    // In a real implementation, this would parse PLY files and extract geometry info
    preview.triangle_count = 800;  // Placeholder
    preview.vertex_count = 400;   // Placeholder
    preview.volume_cm3 = 8.3f;     // Placeholder
    return preview;
}

FilePreview FileBrowser::generate_step_preview(const std::string& path) {
    FilePreview preview;
    // In a real implementation, this would parse STEP files and extract geometry info
    preview.triangle_count = 5000; // Placeholder
    preview.vertex_count = 2500;  // Placeholder
    preview.volume_cm3 = 25.7f;    // Placeholder
    return preview;
}

// Additional class implementations would go here...
// (FileBrowserPanel, RecentFilesMenu, FileDropZone, etc.)

} // namespace file_browser
} // namespace gui
} // namespace turbo_snail