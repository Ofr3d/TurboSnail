/**
 * @file file_dialog.cpp
 * @brief Cross-platform file dialog system implementation
 */

#include "file_dialog.hpp"
#include "../../utils/logging.hpp"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <filesystem>
#undef max
#undef min
#undef ERROR
#else
#include <filesystem>
#include <cstdlib>
#endif

#include <algorithm>
#include <sstream>
#include <imgui.h>

namespace turbo_snail {
namespace gui {

// Static method implementations
FileDialogResult FileDialog::open_file_dialog(const FileDialogConfig& config) {
#ifdef _WIN32
    return open_file_dialog_win32(config);
#elif defined(__linux__)
    return open_file_dialog_linux(config);
#elif defined(__APPLE__)
    return open_file_dialog_macos(config);
#else
    utils::Logger::instance().warn("Native file dialog not supported on this platform");
    return FileDialogResult{};
#endif
}

FileDialogResult FileDialog::save_file_dialog(const FileDialogConfig& config) {
#ifdef _WIN32
    return save_file_dialog_win32(config);
#elif defined(__linux__)
    return save_file_dialog_linux(config);
#elif defined(__APPLE__)
    return save_file_dialog_macos(config);
#else
    utils::Logger::instance().warn("Native file dialog not supported on this platform");
    return FileDialogResult{};
#endif
}

FileDialogResult FileDialog::open_directory_dialog(const FileDialogConfig& config) {
#ifdef _WIN32
    return open_directory_dialog_win32(config);
#elif defined(__linux__)
    return open_directory_dialog_linux(config);
#elif defined(__APPLE__)
    return open_directory_dialog_macos(config);
#else
    utils::Logger::instance().warn("Native file dialog not supported on this platform");
    return FileDialogResult{};
#endif
}

#ifdef _WIN32
// Windows implementation
FileDialogResult FileDialog::open_file_dialog_win32(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        OPENFILENAMEA ofn;
        char file_buffer[4096] = {0};
        char filter_buffer[1024] = {0};
        
        // Build filter string
        std::string filter_str = build_filter_string(config.filters);
        if (!filter_str.empty() && filter_str.size() < sizeof(filter_buffer)) {
            strcpy_s(filter_buffer, filter_str.c_str());
        }
        
        // Set initial filename
        if (!config.default_filename.empty()) {
            strcpy_s(file_buffer, config.default_filename.c_str());
        }
        
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFile = file_buffer;
        ofn.nMaxFile = sizeof(file_buffer);
        ofn.lpstrFilter = filter_buffer[0] ? filter_buffer : nullptr;
        ofn.nFilterIndex = 1;
        ofn.lpstrTitle = config.title.c_str();
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;
        
        if (config.allow_multiple_selection) {
            ofn.Flags |= OFN_ALLOWMULTISELECT;
        }
        
        // Set initial directory
        if (!config.initial_directory.empty()) {
            ofn.lpstrInitialDir = config.initial_directory.c_str();
        }
        
        if (GetOpenFileNameA(&ofn)) {
            result.success = true;
            
            if (config.allow_multiple_selection) {
                result.selected_files = parse_multiple_files(std::string(file_buffer));
            } else {
                result.selected_files.push_back(std::string(file_buffer));
            }
            
            utils::Logger::instance().info("File dialog: Selected " + std::to_string(result.selected_files.size()) + " file(s)");
        } else {
            DWORD error = CommDlgExtendedError();
            if (error != 0) {
                utils::Logger::instance().warn("File dialog error: " + std::to_string(error));
            }
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("File dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

FileDialogResult FileDialog::save_file_dialog_win32(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        OPENFILENAMEA ofn;
        char file_buffer[1024] = {0};
        char filter_buffer[1024] = {0};
        
        // Build filter string
        std::string filter_str = build_filter_string(config.filters);
        if (!filter_str.empty() && filter_str.size() < sizeof(filter_buffer)) {
            strcpy_s(filter_buffer, filter_str.c_str());
        }
        
        // Set initial filename
        if (!config.default_filename.empty()) {
            strcpy_s(file_buffer, config.default_filename.c_str());
        }
        
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFile = file_buffer;
        ofn.nMaxFile = sizeof(file_buffer);
        ofn.lpstrFilter = filter_buffer[0] ? filter_buffer : nullptr;
        ofn.nFilterIndex = 1;
        ofn.lpstrTitle = config.title.c_str();
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_EXPLORER;
        
        // Set initial directory
        if (!config.initial_directory.empty()) {
            ofn.lpstrInitialDir = config.initial_directory.c_str();
        }
        
        if (GetSaveFileNameA(&ofn)) {
            result.success = true;
            result.selected_files.push_back(std::string(file_buffer));
            
            utils::Logger::instance().info("Save dialog: Selected " + std::string(file_buffer));
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Save dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

FileDialogResult FileDialog::open_directory_dialog_win32(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        BROWSEINFOA bi;
        char path_buffer[MAX_PATH];
        
        ZeroMemory(&bi, sizeof(bi));
        bi.lpszTitle = config.title.c_str();
        bi.pszDisplayName = path_buffer;
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        
        LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
        if (pidl) {
            if (SHGetPathFromIDListA(pidl, path_buffer)) {
                result.success = true;
                result.selected_directory = std::string(path_buffer);
                
                utils::Logger::instance().info("Directory dialog: Selected " + result.selected_directory);
            }
            CoTaskMemFree(pidl);
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Directory dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

#endif // _WIN32

#ifdef __linux__
// Linux implementation using zenity
FileDialogResult FileDialog::open_file_dialog_linux(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        std::string command = "zenity --file-selection --title=\"" + config.title + "\"";
        
        if (config.allow_multiple_selection) {
            command += " --multiple";
        }
        
        // Add file filters
        for (const auto& filter : config.filters) {
            command += " --file-filter=\"" + filter.name + " | " + filter.pattern + "\"";
        }
        
        if (!config.initial_directory.empty() && directory_exists(config.initial_directory)) {
            command += " --filename=\"" + config.initial_directory + "/\"";
        }
        
        FILE* pipe = popen(command.c_str(), "r");
        if (pipe) {
            char buffer[4096];
            std::string output;
            
            while (fgets(buffer, sizeof(buffer), pipe)) {
                output += buffer;
            }
            
            int exit_code = pclose(pipe);
            if (exit_code == 0 && !output.empty()) {
                result.success = true;
                
                // Remove trailing newline
                if (!output.empty() && output.back() == '\n') {
                    output.pop_back();
                }
                
                if (config.allow_multiple_selection) {
                    // Parse multiple files separated by |
                    std::stringstream ss(output);
                    std::string file;
                    while (std::getline(ss, file, '|')) {
                        if (!file.empty()) {
                            result.selected_files.push_back(file);
                        }
                    }
                } else {
                    result.selected_files.push_back(output);
                }
                
                utils::Logger::instance().info("Linux file dialog: Selected " + std::to_string(result.selected_files.size()) + " file(s)");
            }
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Linux file dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

FileDialogResult FileDialog::save_file_dialog_linux(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        std::string command = "zenity --file-selection --save --title=\"" + config.title + "\"";
        
        if (!config.default_filename.empty()) {
            command += " --filename=\"" + config.default_filename + "\"";
        }
        
        // Add file filters
        for (const auto& filter : config.filters) {
            command += " --file-filter=\"" + filter.name + " | " + filter.pattern + "\"";
        }
        
        FILE* pipe = popen(command.c_str(), "r");
        if (pipe) {
            char buffer[1024];
            std::string output;
            
            if (fgets(buffer, sizeof(buffer), pipe)) {
                output = buffer;
                
                // Remove trailing newline
                if (!output.empty() && output.back() == '\n') {
                    output.pop_back();
                }
                
                result.success = true;
                result.selected_files.push_back(output);
                
                utils::Logger::instance().info("Linux save dialog: Selected " + output);
            }
            
            pclose(pipe);
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Linux save dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

FileDialogResult FileDialog::open_directory_dialog_linux(const FileDialogConfig& config) {
    FileDialogResult result;
    
    try {
        std::string command = "zenity --file-selection --directory --title=\"" + config.title + "\"";
        
        if (!config.initial_directory.empty() && directory_exists(config.initial_directory)) {
            command += " --filename=\"" + config.initial_directory + "/\"";
        }
        
        FILE* pipe = popen(command.c_str(), "r");
        if (pipe) {
            char buffer[1024];
            std::string output;
            
            if (fgets(buffer, sizeof(buffer), pipe)) {
                output = buffer;
                
                // Remove trailing newline
                if (!output.empty() && output.back() == '\n') {
                    output.pop_back();
                }
                
                result.success = true;
                result.selected_directory = output;
                
                utils::Logger::instance().info("Linux directory dialog: Selected " + output);
            }
            
            pclose(pipe);
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Linux directory dialog exception: " + std::string(e.what()));
    }
    
    return result;
}

#endif // __linux__

#ifdef __APPLE__
// macOS implementation (placeholder - would need Objective-C++)
FileDialogResult FileDialog::open_file_dialog_macos(const FileDialogConfig& config) {
    utils::Logger::instance().warn("macOS file dialog not yet implemented");
    return FileDialogResult{};
}

FileDialogResult FileDialog::save_file_dialog_macos(const FileDialogConfig& config) {
    utils::Logger::warn("macOS save dialog not yet implemented");
    return FileDialogResult{};
}

FileDialogResult FileDialog::open_directory_dialog_macos(const FileDialogConfig& config) {
    utils::Logger::warn("macOS directory dialog not yet implemented");
    return FileDialogResult{};
}

#endif // __APPLE__

// Helper method implementations
std::string FileDialog::build_filter_string(const std::vector<FileFilter>& filters) {
    std::string result;
    
    for (const auto& filter : filters) {
        result += filter.name + '\0' + filter.pattern + '\0';
    }
    
    return result;
}

std::vector<std::string> FileDialog::parse_multiple_files(const std::string& file_string) {
    std::vector<std::string> files;
    
    // Windows multiple file format: directory\0file1\0file2\0...\0\0
    size_t pos = 0;
    std::string directory;
    
    // First string is the directory
    size_t null_pos = file_string.find('\0', pos);
    if (null_pos != std::string::npos) {
        directory = file_string.substr(pos, null_pos - pos);
        pos = null_pos + 1;
        
        // Check if there's only one file (no directory separation)
        if (pos >= file_string.length() || file_string[pos] == '\0') {
            // Single file selected
            files.push_back(directory);
        } else {
            // Multiple files selected
            while (pos < file_string.length() && file_string[pos] != '\0') {
                null_pos = file_string.find('\0', pos);
                if (null_pos == std::string::npos) {
                    null_pos = file_string.length();
                }
                
                std::string filename = file_string.substr(pos, null_pos - pos);
                if (!filename.empty()) {
                    files.push_back(directory + "\\" + filename);
                }
                
                pos = null_pos + 1;
            }
        }
    }
    
    return files;
}

std::string FileDialog::get_working_directory() {
    try {
        return std::filesystem::current_path().string();
    } catch (const std::exception&) {
        return "";
    }
}

bool FileDialog::file_exists(const std::string& path) {
    try {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    } catch (const std::exception&) {
        return false;
    }
}

bool FileDialog::directory_exists(const std::string& path) {
    try {
        return std::filesystem::exists(path) && std::filesystem::is_directory(path);
    } catch (const std::exception&) {
        return false;
    }
}

// ImGui file browser implementation
ImGuiFileBrowser::ImGuiFileBrowser(const Config& config) 
    : config_(config), is_open_(false) {
    
    if (config_.current_directory.empty()) {
        current_path_ = FileDialog::get_working_directory();
    } else {
        current_path_ = config_.current_directory;
    }
    
    refresh_directory();
}

bool ImGuiFileBrowser::show() {
    if (!is_open_) return false;
    
    bool result = false;
    
    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(config_.title.c_str(), &is_open_)) {
        
        draw_file_browser();
        
        if (ImGui::Button("OK") && !selected_files_.empty()) {
            result = true;
            is_open_ = false;
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            is_open_ = false;
        }
    }
    ImGui::End();
    
    return result;
}

FileDialogResult ImGuiFileBrowser::get_result() const {
    FileDialogResult result;
    result.success = !selected_files_.empty();
    result.selected_files = selected_files_;
    result.selected_directory = current_path_;
    return result;
}

void ImGuiFileBrowser::open() {
    is_open_ = true;
    refresh_directory();
}

void ImGuiFileBrowser::close() {
    is_open_ = false;
}

void ImGuiFileBrowser::set_directory(const std::string& directory) {
    if (FileDialog::directory_exists(directory)) {
        current_path_ = directory;
        refresh_directory();
    }
}

void ImGuiFileBrowser::refresh_directory() {
    directory_contents_.clear();
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(current_path_)) {
            std::string filename = entry.path().filename().string();
            
            if (entry.is_directory()) {
                directory_contents_.push_back("[DIR] " + filename);
            } else if (entry.is_regular_file() && is_file_allowed(filename)) {
                directory_contents_.push_back(filename);
            }
        }
        
        std::sort(directory_contents_.begin(), directory_contents_.end());
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to refresh directory: " + std::string(e.what()));
    }
}

void ImGuiFileBrowser::draw_file_browser() {
    // Current path display
    ImGui::Text("Path: %s", current_path_.c_str());
    
    ImGui::Separator();
    
    // Navigation buttons
    if (ImGui::Button("..") && current_path_ != get_parent_directory(current_path_)) {
        navigate_up();
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Refresh")) {
        refresh_directory();
    }
    
    // File list
    ImGui::BeginChild("FileList", ImVec2(0, -60), true);
    
    for (const auto& item : directory_contents_) {
        bool is_directory = item.starts_with("[DIR] ");
        std::string display_name = is_directory ? item.substr(6) : item;
        
        if (is_directory) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 1.0f, 1.0f));
            if (ImGui::Selectable((get_file_icon(display_name) + " " + display_name).c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
                if (ImGui::IsMouseDoubleClicked(0)) {
                    navigate_to_directory(current_path_ + "/" + display_name);
                }
            }
            ImGui::PopStyleColor();
        } else {
            bool is_selected = is_file_selected(display_name);
            if (ImGui::Selectable((get_file_icon(display_name) + " " + display_name).c_str(), is_selected)) {
                if (config_.allow_multiple_selection) {
                    toggle_file_selection(display_name);
                } else {
                    select_file(display_name);
                }
            }
        }
    }
    
    ImGui::EndChild();
    
    // Selected files display
    ImGui::Separator();
    if (config_.type == FileDialogType::SAVE_FILE) {
        char filename_buffer[256];
        strncpy_s(filename_buffer, current_filename_.c_str(), sizeof(filename_buffer) - 1);
        if (ImGui::InputText("Filename", filename_buffer, sizeof(filename_buffer))) {
            current_filename_ = filename_buffer;
        }
    } else if (!selected_files_.empty()) {
        ImGui::Text("Selected: %zu file(s)", selected_files_.size());
        for (const auto& file : selected_files_) {
            ImGui::BulletText("%s", file.c_str());
        }
    }
}

bool ImGuiFileBrowser::is_file_allowed(const std::string& filename) const {
    if (config_.allowed_extensions.empty()) return true;
    
    std::string lower_filename = filename;
    std::transform(lower_filename.begin(), lower_filename.end(), lower_filename.begin(), ::tolower);
    
    for (const auto& ext : config_.allowed_extensions) {
        if (lower_filename.ends_with(ext)) {
            return true;
        }
    }
    
    return false;
}

void ImGuiFileBrowser::navigate_to_directory(const std::string& directory) {
    if (FileDialog::directory_exists(directory)) {
        current_path_ = directory;
        refresh_directory();
        selected_files_.clear();
    }
}

void ImGuiFileBrowser::navigate_up() {
    std::string parent = get_parent_directory(current_path_);
    if (parent != current_path_) {
        navigate_to_directory(parent);
    }
}

void ImGuiFileBrowser::select_file(const std::string& filename) {
    selected_files_.clear();
    selected_files_.push_back(current_path_ + "/" + filename);
    current_filename_ = filename;
}

void ImGuiFileBrowser::toggle_file_selection(const std::string& filename) {
    std::string full_path = current_path_ + "/" + filename;
    auto it = std::find(selected_files_.begin(), selected_files_.end(), full_path);
    
    if (it != selected_files_.end()) {
        selected_files_.erase(it);
    } else {
        selected_files_.push_back(full_path);
    }
}

bool ImGuiFileBrowser::is_file_selected(const std::string& filename) const {
    std::string full_path = current_path_ + "/" + filename;
    return std::find(selected_files_.begin(), selected_files_.end(), full_path) != selected_files_.end();
}

std::string ImGuiFileBrowser::get_file_icon(const std::string& filename) const {
    std::string lower = filename;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    if (lower.ends_with(".stl")) return "🔺";
    if (lower.ends_with(".obj")) return "📦";
    if (lower.ends_with(".3mf")) return "📄";
    if (lower.ends_with(".ply")) return "🔸";
    if (lower.ends_with(".step") || lower.ends_with(".stp")) return "⚙️";
    if (lower.ends_with(".gcode") || lower.ends_with(".g")) return "📝";
    
    return "📄";
}

std::string ImGuiFileBrowser::get_parent_directory(const std::string& path) const {
    try {
        std::filesystem::path p(path);
        return p.parent_path().string();
    } catch (const std::exception&) {
        return path;
    }
}

} // namespace gui
} // namespace turbo_snail