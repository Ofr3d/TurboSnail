/**
 * @file file_dialog.cpp
 * @brief Implementation of file operations dialog component
 */

#include "file_dialog.hpp"
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <imgui.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <ctime>

#include "utils/logging.hpp"

namespace turbo_snail {

FileDialog::FileDialog()
    : parent_window_(nullptr), max_recent_files_(10), persist_recent_files_(true) {

    initialize_default_filters();
}

FileDialog::~FileDialog() {
    // Save recent files if enabled
    if (persist_recent_files_ && !config_file_.empty()) {
        save_recent_files(config_file_);
    }
}

bool FileDialog::initialize(HWND__* parent_window) {
    parent_window_ = parent_window;

    // Try to load recent files from default location
    config_file_ = "turbo_snail_recent_files.ini";
    load_recent_files(config_file_);

    auto& logger = utils::Logger::instance();
    logger.info("📁 FileDialog initialized with " + std::to_string(recent_files_.size()) + " recent files");

    return true;
}

void FileDialog::initialize_default_filters() {
    // Add default file filters for 3D models
    file_filters_ = {
        {"3D Model Files", "*.stl;*.obj;*.3mf;*.ply;*.step;*.stp"},
        {"STL Files", "*.stl"},
        {"OBJ Files", "*.obj"},
        {"3MF Files", "*.3mf"},
        {"PLY Files", "*.ply"},
        {"STEP Files", "*.step;*.stp"},
        {"All Files", "*.*"}
    };
}

std::string FileDialog::show_open_model_dialog(const std::string& initial_dir) {
    return show_windows_open_dialog(file_filters_, initial_dir);
}

std::string FileDialog::show_save_gcode_dialog(const std::string& default_name,
                                               const std::string& initial_dir) {
    // Create G-code specific filters
    std::vector<FileFilter> gcode_filters = {
        {"G-code Files", "*.gcode"},
        {"G-code Files (alternative)", "*.gco"},
        {"All Files", "*.*"}
    };

    return show_windows_save_dialog(default_name, gcode_filters, initial_dir);
}

void FileDialog::add_file_filter(const FileFilter& filter) {
    file_filters_.push_back(filter);
}

void FileDialog::set_recent_files(const std::vector<RecentFile>& recent_files) {
    recent_files_ = recent_files;

    // Limit to max recent files
    if (recent_files_.size() > max_recent_files_) {
        recent_files_.resize(max_recent_files_);
    }
}

void FileDialog::add_recent_file(const std::string& filename, const std::string& file_type) {
    // Check if file already exists in recent files
    auto it = std::find_if(recent_files_.begin(), recent_files_.end(),
                          [&filename](const RecentFile& rf) {
                              return rf.filename == filename;
                          });

    if (it != recent_files_.end()) {
        // Move to front
        RecentFile file = *it;
        recent_files_.erase(it);
        recent_files_.insert(recent_files_.begin(), file);
    } else {
        // Add new file to front
        RecentFile new_file;
        new_file.filename = filename;
        new_file.display_name = get_display_name(filename);
        new_file.file_type = file_type;
        new_file.file_size = std::filesystem::file_size(filename);
        new_file.last_accessed = get_timestamp();

        recent_files_.insert(recent_files_.begin(), new_file);

        // Limit to max recent files
        if (recent_files_.size() > max_recent_files_) {
            recent_files_.resize(max_recent_files_);
        }
    }

    // Save recent files if enabled
    if (persist_recent_files_ && !config_file_.empty()) {
        save_recent_files(config_file_);
    }
}

bool FileDialog::load_recent_files(const std::string& config_file) {
    try {
        std::ifstream file(config_file);
        if (!file.is_open()) {
            return false; // File doesn't exist yet
        }

        recent_files_.clear();
        std::string line;

        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;

            std::istringstream iss(line);
            std::string filename, file_type, timestamp;

            if (std::getline(iss, filename, '|') &&
                std::getline(iss, file_type, '|') &&
                std::getline(iss, timestamp, '|')) {

                RecentFile rf;
                rf.filename = filename;
                rf.display_name = get_display_name(filename);
                rf.file_type = file_type;
                rf.last_accessed = timestamp;

                // Check if file still exists
                if (std::filesystem::exists(filename)) {
                    rf.file_size = std::filesystem::file_size(filename);
                    recent_files_.push_back(rf);
                }
            }
        }

        file.close();
        return true;

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.warn("⚠️ Failed to load recent files: " + std::string(e.what()));
        return false;
    }
}

bool FileDialog::save_recent_files(const std::string& config_file) {
    try {
        std::ofstream file(config_file);
        if (!file.is_open()) {
            return false;
        }

        file << "# TurboSnail Recent Files\n";
        file << "# Format: filename|file_type|timestamp\n";

        for (const auto& rf : recent_files_) {
            file << rf.filename << "|" << rf.file_type << "|" << rf.last_accessed << "\n";
        }

        file.close();
        return true;

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.warn("⚠️ Failed to save recent files: " + std::string(e.what()));
        return false;
    }
}

bool FileDialog::is_supported_file(const std::string& filename) const {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    static const std::vector<std::string> supported_extensions = {
        ".stl", ".obj", ".3mf", ".ply", ".step", ".stp"
    };

    return std::find(supported_extensions.begin(), supported_extensions.end(), ext) != supported_extensions.end();
}

std::string FileDialog::get_file_type(const std::string& filename) const {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".stl") return "STL";
    if (ext == ".obj") return "OBJ";
    if (ext == ".3mf") return "3MF";
    if (ext == ".ply") return "PLY";
    if (ext == ".step" || ext == ".stp") return "STEP";
    if (ext == ".gcode" || ext == ".gco") return "G-code";

    return "Unknown";
}

std::string FileDialog::get_display_name(const std::string& filename) const {
    return std::filesystem::path(filename).filename().string();
}

std::string FileDialog::get_file_size_string(const std::string& filename) const {
    try {
        size_t size = std::filesystem::file_size(filename);
        return format_file_size(size);
    } catch (...) {
        return "Unknown size";
    }
}

bool FileDialog::render_recent_files_menu() {
    bool file_selected = false;

    if (ImGui::BeginMenu("Recent Files")) {
        if (recent_files_.empty()) {
            ImGui::MenuItem("No recent files", nullptr, false, false);
        } else {
            for (size_t i = 0; i < recent_files_.size(); ++i) {
                const auto& rf = recent_files_[i];
                std::string menu_text = rf.display_name + " (" + rf.file_type + ")";

                if (ImGui::MenuItem(menu_text.c_str())) {
                    if (file_opened_callback_) {
                        file_opened_callback_(rf.filename);
                    }
                    file_selected = true;
                }

                // Add tooltip with full path
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("Path: %s", rf.filename.c_str());
                    ImGui::Text("Size: %s", format_file_size(rf.file_size).c_str());
                    ImGui::Text("Last accessed: %s", rf.last_accessed.c_str());
                    ImGui::EndTooltip();
                }
            }

            ImGui::Separator();
            if (ImGui::MenuItem("Clear Recent Files")) {
                recent_files_.clear();
                if (persist_recent_files_ && !config_file_.empty()) {
                    save_recent_files(config_file_);
                }
            }
        }
        ImGui::EndMenu();
    }

    return file_selected;
}

void FileDialog::render_quick_access_panel(float width, float height) {
    ImGui::BeginChild("QuickAccess", ImVec2(width, height), true);

    ImGui::Text("📂 Quick Access");

    if (recent_files_.empty()) {
        ImGui::Text("No recent files");
        ImGui::Text("Open a file to see it here");
    } else {
        // Show recent files as clickable buttons
        for (size_t i = 0; i < std::min(recent_files_.size(), size_t(5)); ++i) {
            const auto& rf = recent_files_[i];

            std::string button_text = rf.display_name + " (" + rf.file_type + ")";

            if (ImGui::SmallButton(button_text.c_str())) {
                if (file_opened_callback_) {
                    file_opened_callback_(rf.filename);
                }
            }

            // Add tooltip
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("%s", rf.filename.c_str());
                ImGui::Text("Size: %s", format_file_size(rf.file_size).c_str());
                ImGui::EndTooltip();
            }
        }

        if (recent_files_.size() > 5) {
            ImGui::Text("... and %zu more", recent_files_.size() - 5);
        }
    }

    ImGui::Separator();

    // Quick actions
    if (ImGui::SmallButton("📁 Browse Files")) {
        auto filename = show_open_model_dialog();
        if (!filename.empty() && file_opened_callback_) {
            file_opened_callback_(filename);
        }
    }

    ImGui::SameLine();
    if (ImGui::SmallButton("🗑️ Clear Recent")) {
        recent_files_.clear();
        if (persist_recent_files_ && !config_file_.empty()) {
            save_recent_files(config_file_);
        }
    }

    ImGui::EndChild();
}

std::string FileDialog::show_windows_open_dialog(const std::vector<FileFilter>& filters,
                                                   const std::string& initial_dir) {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = parent_window_;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    // Build filter string
    std::string filter_string;
    for (const auto& filter : filters) {
        filter_string += filter.name + '\0' + filter.extensions + '\0';
    }
    filter_string += '\0';

    ofn.lpstrFilter = filter_string.c_str();
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;

    if (!initial_dir.empty()) {
        ofn.lpstrInitialDir = initial_dir.c_str();
    }

    if (GetOpenFileNameA(&ofn) == TRUE) {
        std::string filename(szFile);
        auto& logger = utils::Logger::instance();
        logger.info("📂 File selected: " + filename);

        // Add to recent files
        add_recent_file(filename, get_file_type(filename));

        // Trigger callback
        if (file_opened_callback_) {
            file_opened_callback_(filename);
        }

        return filename;
    }

    return "";
}

std::string FileDialog::show_windows_save_dialog(const std::string& default_name,
                                                 const std::vector<FileFilter>& filters,
                                                 const std::string& initial_dir) {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    // Copy default name if provided
    if (!default_name.empty()) {
        strcpy_s(szFile, default_name.c_str());
    }

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = parent_window_;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    // Build filter string for G-code
    std::string filter_string = "G-code Files\0*.gcode\0All Files\0*.*\0";
    ofn.lpstrFilter = filter_string.c_str();
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_EXPLORER;

    if (!initial_dir.empty()) {
        ofn.lpstrInitialDir = initial_dir.c_str();
    }

    if (GetSaveFileNameA(&ofn) == TRUE) {
        std::string filename(szFile);
        auto& logger = utils::Logger::instance();
        logger.info("💾 File saved: " + filename);

        // Trigger callback
        if (file_saved_callback_) {
            file_saved_callback_(filename);
        }

        return filename;
    }

    return "";
}

FileDialogResult FileDialog::validate_file(const std::string& filename) {
    FileDialogResult result;
    result.filename = filename;

    // Check if file exists
    if (!std::filesystem::exists(filename)) {
        result.success = false;
        result.error_message = "File does not exist: " + filename;
        return result;
    }

    // Check if file is supported
    if (!is_supported_file(filename)) {
        result.success = false;
        result.error_message = "Unsupported file type: " + filename;
        return result;
    }

    // Check if file is readable
    std::ifstream test_file(filename, std::ios::binary);
    if (!test_file.is_open()) {
        result.success = false;
        result.error_message = "Cannot read file: " + filename;
        return result;
    }
    test_file.close();

    result.success = true;
    return result;
}

std::string FileDialog::format_file_size(size_t size) const {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unit_index = 0;
    double size_d = static_cast<double>(size);

    while (size_d >= 1024.0 && unit_index < 3) {
        size_d /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << size_d << " " << units[unit_index];
    return oss.str();
}

std::string FileDialog::get_timestamp() const {
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::unique_ptr<FileDialog> create_file_dialog(HWND__* parent_window) {
    auto dialog = std::make_unique<FileDialog>();
    if (dialog->initialize(parent_window)) {
        return dialog;
    }
    return nullptr;
}

} // namespace turbo_snail