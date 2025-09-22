/**
 * @file user_workflow.cpp
 * @brief Implementation of User Workflow Management System
 */

#include "user_workflow.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <imgui.h>
#include <Windows.h>  // For file operations and dialogs

namespace turbo_snail {
namespace gui {
namespace workflow {

namespace fs = std::filesystem;

// ═══════════════════════════════════════════════════════════════════════════
// Recent Files Manager Implementation
// ═══════════════════════════════════════════════════════════════════════════

RecentFilesManager::RecentFilesManager(size_t max_files) : max_files_(max_files) {
    recent_files_.reserve(max_files_);
}

void RecentFilesManager::add_file(const std::string& file_path) {
    // Remove if already exists
    auto it = std::find_if(recent_files_.begin(), recent_files_.end(),
        [&file_path](const RecentFileEntry& entry) {
            return entry.file_path == file_path;
        });
    
    if (it != recent_files_.end()) {
        recent_files_.erase(it);
    }
    
    // Create new entry
    RecentFileEntry entry;
    entry.file_path = file_path;
    entry.display_name = fs::path(file_path).filename().string();
    entry.last_accessed = std::chrono::system_clock::now();
    entry.file_type = get_file_type(file_path);
    
    // Get file size if file exists
    if (fs::exists(file_path)) {
        entry.file_size = fs::file_size(file_path);
        entry.exists = true;
    } else {
        entry.exists = false;
    }
    
    // Add to front
    recent_files_.insert(recent_files_.begin(), entry);
    
    // Limit size
    if (recent_files_.size() > max_files_) {
        recent_files_.resize(max_files_);
    }
}

void RecentFilesManager::remove_file(const std::string& file_path) {
    recent_files_.erase(
        std::remove_if(recent_files_.begin(), recent_files_.end(),
            [&file_path](const RecentFileEntry& entry) {
                return entry.file_path == file_path;
            }),
        recent_files_.end());
}

void RecentFilesManager::clear_all() {
    recent_files_.clear();
}

std::vector<RecentFileEntry> RecentFilesManager::get_by_type(const std::string& type) const {
    std::vector<RecentFileEntry> filtered;
    std::copy_if(recent_files_.begin(), recent_files_.end(), std::back_inserter(filtered),
        [&type](const RecentFileEntry& entry) {
            return entry.file_type == type;
        });
    return filtered;
}

void RecentFilesManager::render_recent_files_menu() {
    if (ImGui::BeginMenu("Recent Files")) {
        if (recent_files_.empty()) {
            ImGui::TextDisabled("No recent files");
        } else {
            for (size_t i = 0; i < std::min(recent_files_.size(), size_t(10)); ++i) {
                const auto& entry = recent_files_[i];
                
                // Create menu item with file name
                std::string menu_text = std::to_string(i + 1) + ". " + entry.display_name;
                if (!entry.exists) {
                    menu_text += " (Missing)";
                }
                
                bool enabled = entry.exists;
                if (enabled && ImGui::MenuItem(menu_text.c_str())) {
                    if (on_file_selected_) {
                        on_file_selected_(entry.file_path);
                    }
                }
                
                if (!enabled) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
                    ImGui::MenuItem(menu_text.c_str(), nullptr, false, false);
                    ImGui::PopStyleColor();
                }
                
                // Show tooltip with full path
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s\\nType: %s\\nSize: %.1f KB", 
                        entry.file_path.c_str(),
                        entry.file_type.c_str(),
                        entry.file_size / 1024.0);
                }
            }
            
            ImGui::Separator();
            if (ImGui::MenuItem("Clear Recent Files")) {
                clear_all();
            }
        }
        ImGui::EndMenu();
    }
}

void RecentFilesManager::render_recent_files_sidebar() {
    if (ImGui::CollapsingHeader("📁 Recent Files", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (recent_files_.empty()) {
            ImGui::TextDisabled("  No recent files");
            ImGui::Text("  Load a model to see it here");
        } else {
            for (size_t i = 0; i < std::min(recent_files_.size(), size_t(5)); ++i) {
                const auto& entry = recent_files_[i];
                
                ImGui::PushID(i);
                
                // File type icon
                std::string icon = "📄";
                if (entry.file_type == "STL") icon = "🔺";
                else if (entry.file_type == "OBJ") icon = "📦";
                else if (entry.file_type == "3MF") icon = "📋";
                
                // Create clickable file entry
                std::string button_text = icon + " " + entry.display_name;
                if (entry.exists && ImGui::Button(button_text.c_str(), ImVec2(-1.0f, 0.0f))) {
                    if (on_file_selected_) {
                        on_file_selected_(entry.file_path);
                    }
                }
                
                if (!entry.exists) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.5f, 0.2f, 0.2f, 0.3f));
                    ImGui::Button(button_text.c_str(), ImVec2(-1.0f, 0.0f));
                    ImGui::PopStyleColor();
                }
                
                // Context menu for file operations
                if (ImGui::BeginPopupContextItem()) {
                    if (ImGui::MenuItem("Remove from recent")) {
                        remove_file(entry.file_path);
                    }
                    if (ImGui::MenuItem("Show in Explorer") && entry.exists) {
                        std::string command = "explorer /select,\"" + entry.file_path + "\"";
                        system(command.c_str());
                    }
                    ImGui::EndPopup();
                }
                
                // Show tooltip
                if (ImGui::IsItemHovered()) {
                    auto time_t = std::chrono::system_clock::to_time_t(entry.last_accessed);
                    ImGui::SetTooltip("Path: %s\\nLast opened: %s\\nSize: %.1f KB",
                        entry.file_path.c_str(),
                        std::ctime(&time_t),
                        entry.file_size / 1024.0);
                }
                
                ImGui::PopID();
            }
        }
    }
}

bool RecentFilesManager::render_quick_access_buttons() {
    bool file_selected = false;
    
    if (!recent_files_.empty()) {
        ImGui::Text("Quick Access:");
        ImGui::SameLine();
        
        // Show up to 3 most recent files as buttons
        for (size_t i = 0; i < std::min(recent_files_.size(), size_t(3)); ++i) {
            const auto& entry = recent_files_[i];
            if (!entry.exists) continue;
            
            ImGui::SameLine();
            if (ImGui::SmallButton(entry.display_name.c_str())) {
                if (on_file_selected_) {
                    on_file_selected_(entry.file_path);
                    file_selected = true;
                }
            }
            
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", entry.file_path.c_str());
            }
        }
    }
    
    return file_selected;
}

void RecentFilesManager::validate_files() {
    for (auto& entry : recent_files_) {
        entry.exists = fs::exists(entry.file_path);
    }
}

std::string RecentFilesManager::get_file_type(const std::string& path) const {
    std::string ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::toupper);
    
    if (ext == ".STL") return "STL";
    if (ext == ".OBJ") return "OBJ";
    if (ext == ".3MF") return "3MF";
    if (ext == ".PLY") return "PLY";
    if (ext == ".STEP" || ext == ".STP") return "STEP";
    
    return "UNKNOWN";
}

// ═══════════════════════════════════════════════════════════════════════════
// Preset Manager Implementation
// ═══════════════════════════════════════════════════════════════════════════

PresetManager::PresetManager() {
    create_default_presets();
}

void PresetManager::add_preset(const PrintPreset& preset) {
    // Check if preset with same name exists
    auto it = std::find_if(presets_.begin(), presets_.end(),
        [&preset](const PrintPreset& p) { return p.name == preset.name; });
    
    if (it != presets_.end()) {
        *it = preset;  // Update existing
    } else {
        presets_.push_back(preset);  // Add new
    }
    
    sort_presets();
}

void PresetManager::remove_preset(const std::string& name) {
    presets_.erase(
        std::remove_if(presets_.begin(), presets_.end(),
            [&name](const PrintPreset& p) {
                return p.name == name && !p.is_built_in;  // Don't remove built-ins
            }),
        presets_.end());
}

PrintPreset* PresetManager::get_preset(const std::string& name) {
    auto it = std::find_if(presets_.begin(), presets_.end(),
        [&name](const PrintPreset& p) { return p.name == name; });
    return (it != presets_.end()) ? &(*it) : nullptr;
}

std::vector<PrintPreset> PresetManager::get_presets_by_category(const std::string& category) const {
    std::vector<PrintPreset> filtered;
    std::copy_if(presets_.begin(), presets_.end(), std::back_inserter(filtered),
        [&category](const PrintPreset& p) { return p.category == category; });
    return filtered;
}

std::vector<PrintPreset> PresetManager::get_favorites() const {
    std::vector<PrintPreset> favorites;
    std::copy_if(presets_.begin(), presets_.end(), std::back_inserter(favorites),
        [](const PrintPreset& p) { return p.is_favorite; });
    return favorites;
}

void PresetManager::render_preset_selector() {
    static int selected_preset = 0;
    
    if (ImGui::BeginCombo("Print Preset", selected_preset < presets_.size() ? presets_[selected_preset].name.c_str() : "Select...")) {
        
        // Group by category
        std::map<std::string, std::vector<int>> categorized;
        for (int i = 0; i < presets_.size(); ++i) {
            categorized[presets_[i].category].push_back(i);
        }
        
        for (const auto& [category, indices] : categorized) {
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.4f, 1.0f), "%s", category.c_str());
            ImGui::Separator();
            
            for (int idx : indices) {
                const auto& preset = presets_[idx];
                bool is_selected = (selected_preset == idx);
                
                std::string label = preset.name;
                if (preset.is_favorite) label = "⭐ " + label;
                if (preset.is_built_in) label += " (Built-in)";
                
                if (ImGui::Selectable(label.c_str(), is_selected)) {
                    selected_preset = idx;
                    if (on_preset_selected_) {
                        on_preset_selected_(preset);
                    }
                }
                
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("Layer Height: %.2fmm\\nInfill: %.0f%%\\nSpeed: %.0fmm/s\\n%s",
                        preset.layer_height, preset.infill_density, preset.print_speed,
                        preset.description.c_str());
                }
            }
            ImGui::Spacing();
        }
        
        ImGui::EndCombo();
    }
}

bool PresetManager::render_quick_presets() {
    bool preset_changed = false;
    
    ImGui::Text("Quick Presets:");
    
    // Most commonly used presets as buttons
    std::vector<std::string> quick_presets = {"Draft", "Normal", "Fine", "Speed"};
    
    for (const auto& preset_name : quick_presets) {
        ImGui::SameLine();
        if (ImGui::SmallButton(preset_name.c_str())) {
            auto* preset = get_preset(preset_name);
            if (preset && on_preset_selected_) {
                on_preset_selected_(*preset);
                preset_changed = true;
            }
        }
        
        // Show preset details in tooltip
        auto* preset = get_preset(preset_name);
        if (preset && ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Layer: %.2fmm | Infill: %.0f%% | Speed: %.0fmm/s",
                preset->layer_height, preset->infill_density, preset->print_speed);
        }
    }
    
    return preset_changed;
}

void PresetManager::create_default_presets() {
    // Draft preset - fast, low quality
    PrintPreset draft;
    draft.name = "Draft";
    draft.description = "Fast printing with 0.3mm layers";
    draft.category = "Speed";
    draft.layer_height = 0.3f;
    draft.perimeter_count = 2;
    draft.infill_density = 10.0f;
    draft.print_speed = 80.0f;
    draft.is_built_in = true;
    presets_.push_back(draft);
    
    // Normal preset - balanced quality/speed
    PrintPreset normal;
    normal.name = "Normal";
    normal.description = "Balanced quality and speed with 0.2mm layers";
    normal.category = "Quality";
    normal.layer_height = 0.2f;
    normal.perimeter_count = 3;
    normal.infill_density = 20.0f;
    normal.print_speed = 50.0f;
    normal.is_built_in = true;
    presets_.push_back(normal);
    
    // Fine preset - high quality, slow
    PrintPreset fine;
    fine.name = "Fine";
    fine.description = "High quality printing with 0.1mm layers";
    fine.category = "Quality";
    fine.layer_height = 0.1f;
    fine.perimeter_count = 4;
    fine.infill_density = 25.0f;
    fine.print_speed = 30.0f;
    fine.is_built_in = true;
    presets_.push_back(fine);
    
    // Speed preset - maximum speed
    PrintPreset speed;
    speed.name = "Speed";
    speed.description = "Maximum speed with 0.4mm layers";
    speed.category = "Speed";
    speed.layer_height = 0.4f;
    speed.perimeter_count = 2;
    speed.infill_density = 15.0f;
    speed.print_speed = 100.0f;
    speed.is_built_in = true;
    presets_.push_back(speed);
}

void PresetManager::sort_presets() {
    std::sort(presets_.begin(), presets_.end(),
        [](const PrintPreset& a, const PrintPreset& b) {
            if (a.is_favorite != b.is_favorite) return a.is_favorite > b.is_favorite;
            if (a.category != b.category) return a.category < b.category;
            return a.name < b.name;
        });
}

// ═══════════════════════════════════════════════════════════════════════════
// Keyboard Shortcuts Implementation
// ═══════════════════════════════════════════════════════════════════════════

KeyboardShortcutManager::KeyboardShortcutManager() {
    setup_default_shortcuts();
}

void KeyboardShortcutManager::register_shortcut(const KeyboardShortcut& shortcut) {
    shortcuts_[shortcut.action] = shortcut;
}

void KeyboardShortcutManager::process_input() {
    for (const auto& [action, shortcut] : shortcuts_) {
        if (check_shortcut_match(shortcut) && shortcut.callback) {
            shortcut.callback();
        }
    }
}

bool KeyboardShortcutManager::check_shortcut_match(const KeyboardShortcut& shortcut) const {
    ImGuiIO& io = ImGui::GetIO();
    
    // Check modifier keys
    if (shortcut.ctrl && !io.KeyCtrl) return false;
    if (shortcut.shift && !io.KeyShift) return false;
    if (shortcut.alt && !io.KeyAlt) return false;
    
    // Check main key
    return ImGui::IsKeyPressed((ImGuiKey)shortcut.key);
}

void KeyboardShortcutManager::setup_default_shortcuts() {
    // File operations
    register_shortcut({ShortcutAction::FILE_OPEN, ImGuiKey_O, true, false, false, "Open File", nullptr});
    register_shortcut({ShortcutAction::FILE_SAVE, ImGuiKey_S, true, false, false, "Save Project", nullptr});
    register_shortcut({ShortcutAction::FILE_EXPORT_GCODE, ImGuiKey_E, true, false, false, "Export G-Code", nullptr});
    
    // View operations
    register_shortcut({ShortcutAction::VIEW_ZOOM_FIT, ImGuiKey_F, false, false, false, "Zoom to Fit", nullptr});
    register_shortcut({ShortcutAction::VIEW_ZOOM_IN, ImGuiKey_Equal, true, false, false, "Zoom In", nullptr});
    register_shortcut({ShortcutAction::VIEW_ZOOM_OUT, ImGuiKey_Minus, true, false, false, "Zoom Out", nullptr});
    
    // Slicing operations
    register_shortcut({ShortcutAction::SLICE_MODEL, ImGuiKey_F5, false, false, false, "Slice Model", nullptr});
    register_shortcut({ShortcutAction::QUICK_SLICE_DRAFT, ImGuiKey_F6, false, false, false, "Quick Slice (Draft)", nullptr});
    register_shortcut({ShortcutAction::QUICK_SLICE_QUALITY, ImGuiKey_F7, false, false, false, "Quick Slice (Quality)", nullptr});
}

std::string KeyboardShortcutManager::get_shortcut_text(ShortcutAction action) const {
    auto it = shortcuts_.find(action);
    if (it != shortcuts_.end()) {
        return format_shortcut_text(it->second);
    }
    return "";
}

std::string KeyboardShortcutManager::format_shortcut_text(const KeyboardShortcut& shortcut) const {
    std::string text;
    if (shortcut.ctrl) text += "Ctrl+";
    if (shortcut.shift) text += "Shift+";
    if (shortcut.alt) text += "Alt+";
    
    // Convert ImGuiKey to string (simplified)
    switch (shortcut.key) {
        case ImGuiKey_O: text += "O"; break;
        case ImGuiKey_S: text += "S"; break;
        case ImGuiKey_E: text += "E"; break;
        case ImGuiKey_F: text += "F"; break;
        case ImGuiKey_F5: text += "F5"; break;
        case ImGuiKey_F6: text += "F6"; break;
        case ImGuiKey_F7: text += "F7"; break;
        case ImGuiKey_Equal: text += "+"; break;
        case ImGuiKey_Minus: text += "-"; break;
        default: text += "?"; break;
    }
    
    return text;
}

// ═══════════════════════════════════════════════════════════════════════════
// Main Workflow Manager Implementation
// ═══════════════════════════════════════════════════════════════════════════

WorkflowManager::WorkflowManager() 
    : recent_files_(std::make_unique<RecentFilesManager>())
    , preset_manager_(std::make_unique<PresetManager>())
    , preferences_(std::make_unique<UserPreferencesManager>())
    , shortcuts_(std::make_unique<KeyboardShortcutManager>())
    , help_system_(std::make_unique<HelpSystem>())
    , onboarding_(std::make_unique<OnboardingManager>()) {
}

WorkflowManager::~WorkflowManager() {
    shutdown();
}

void WorkflowManager::initialize(const std::string& config_directory) {
    config_directory_ = config_directory;
    
    // Create config directory if it doesn't exist
    fs::create_directories(config_directory);
    
    // Load all configurations
    load_all_config();
    
    // Setup event connections
    setup_event_connections();
}

void WorkflowManager::shutdown() {
    if (!config_directory_.empty()) {
        save_all_config();
    }
}

void WorkflowManager::render_workflow_enhancements() {
    // Render recent files in appropriate UI locations
    recent_files_->render_recent_files_sidebar();
    
    // Render quick preset buttons
    preset_manager_->render_quick_presets();
    
    // Show context help
    help_system_->render_context_help();
    
    // Show onboarding if active
    if (onboarding_->is_onboarding_active()) {
        onboarding_->render_onboarding_overlay();
    }
    
    // Render dialog windows
    if (show_preferences_dialog_) {
        preferences_->render_preferences_dialog();
    }
    
    if (show_help_window_) {
        help_system_->render_help_window();
    }
    
    if (show_preset_manager_) {
        preset_manager_->render_preset_manager();
    }
}

void WorkflowManager::process_input() {
    shortcuts_->process_input();
}

void WorkflowManager::setup_event_connections() {
    // Connect recent files to model loading
    recent_files_->set_file_selected_callback([this](const std::string& path) {
        if (on_model_load_) {
            on_model_load_(path);
        }
    });
    
    // Connect preset selection to settings changes
    preset_manager_->set_preset_selected_callback([this](const PrintPreset& preset) {
        if (on_settings_changed_) {
            on_settings_changed_();
        }
    });
    
    // Connect preferences changes
    preferences_->set_preferences_changed_callback([this]() {
        if (on_settings_changed_) {
            on_settings_changed_();
        }
    });
}

void WorkflowManager::set_model_load_callback(std::function<void(const std::string&)> callback) {
    on_model_load_ = callback;
}

void WorkflowManager::set_settings_changed_callback(std::function<void()> callback) {
    on_settings_changed_ = callback;
}

void WorkflowManager::save_all_config() {
    // TODO: Implement JSON serialization for all configuration data
    // This would save recent files, presets, preferences to JSON files
}

void WorkflowManager::load_all_config() {
    // TODO: Implement JSON deserialization for all configuration data
    // This would load recent files, presets, preferences from JSON files
}

// Placeholder implementations for remaining classes
UserPreferencesManager::UserPreferencesManager() {}
void UserPreferencesManager::render_preferences_dialog() {}
void UserPreferencesManager::save_preferences(const std::string&) {}
void UserPreferencesManager::load_preferences(const std::string&) {}

HelpSystem::HelpSystem() {}
void HelpSystem::render_help_window() {}
void HelpSystem::render_context_help() {}
void HelpSystem::add_help_topic(const HelpTopic&) {}
std::vector<HelpTopic> HelpSystem::search_help(const std::string&) const { return {}; }

OnboardingManager::OnboardingManager() {}
void OnboardingManager::render_onboarding_overlay() {}
void OnboardingManager::start_onboarding() {}
void OnboardingManager::complete_step(OnboardingStep) {}
void OnboardingManager::skip_onboarding() {}
float OnboardingManager::get_progress() const { return 0.0f; }
bool OnboardingManager::is_step_completed(OnboardingStep) const { return false; }

void PresetManager::render_preset_manager() {}
void PresetManager::export_preset(const std::string&, const std::string&) {}
bool PresetManager::import_preset(const std::string&) { return false; }
void PresetManager::save_presets(const std::string&) {}
void PresetManager::load_presets(const std::string&) {}

void KeyboardShortcutManager::render_shortcuts_help() {}
void KeyboardShortcutManager::render_shortcuts_customization() {}

} // namespace workflow
} // namespace gui
} // namespace turbo_snail