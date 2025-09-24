/**
 * @file preset_management_interface.cpp
 * @brief Implementation of preset management interface for TurboSnail
 */

#include "preset_management_interface.hpp"
#include "../gcode/print_config.hpp"
#include "../../utils/logging.hpp"
#include "../../ui/imgui/file_dialog.hpp"
#include <algorithm>
#include <sstream>
#include <filesystem>
#include <ctime>
#include <cstdlib>
#include <fstream>

namespace turbo_snail {
namespace config {
namespace presets {

// PresetManagementInterface implementation
PresetManagementInterface::PresetManagementInterface()
    : preset_db_(std::make_unique<OrcaSlicerPresetDatabase>()),
      config_manager_(nullptr),
      validator_(nullptr),
      window_size_(ImVec2(800, 600)),
      advanced_features_enabled_(false),
      show_advanced_options_(false),
      show_validation_results_(true),
      show_preset_preview_(true),
      compact_mode_(false),
      current_category_(PresetCategory::QUALITY),
      editing_preset_(false),
      has_unsaved_changes_(false),
      show_create_dialog_(false),
      show_delete_dialog_(false),
      show_export_dialog_(false),
      show_import_dialog_(false),
      last_render_time_(0.0f),
      needs_refresh_(true) {

    // Initialize with default selections
    auto quality_presets = preset_db_->get_quality_presets();
    auto material_presets = preset_db_->get_material_presets();
    auto printer_presets = preset_db_->get_printer_presets();

    if (!quality_presets.empty()) selected_quality_ = quality_presets[0].id;
    if (!material_presets.empty()) selected_material_ = material_presets[0].id;
    if (!printer_presets.empty()) selected_printer_ = printer_presets[0].id;
}

PresetManagementInterface::~PresetManagementInterface() = default;

void PresetManagementInterface::render() {
    render_as_window("Preset Management", nullptr);
}

void PresetManagementInterface::render_as_window(const char* title, bool* p_open) {
    if (!ImGui::Begin(title, p_open, window_size_)) {
        ImGui::End();
        return;
    }

    render_header();
    render_category_tabs();

    ImGui::BeginChild("PresetContent", ImVec2(0, -60), true);

    switch (current_category_) {
        case PresetCategory::QUALITY:
            render_quality_presets();
            break;
        case PresetCategory::MATERIAL:
            render_material_presets();
            break;
        case PresetCategory::PRINTER:
            render_printer_presets();
            break;
        case PresetCategory::USER:
            render_user_presets();
            break;
    }

    ImGui::EndChild();

    render_action_buttons();
    render_validation_panel();

    // Render dialogs
    if (show_create_dialog_) render_create_dialog();
    if (show_delete_dialog_) render_delete_dialog();
    if (show_export_dialog_) render_export_dialog();
    if (show_import_dialog_) render_import_dialog();

    ImGui::End();
}

void PresetManagementInterface::render_as_child() {
    render_header();
    render_category_tabs();

    switch (current_category_) {
        case PresetCategory::QUALITY:
            render_quality_presets();
            break;
        case PresetCategory::MATERIAL:
            render_material_presets();
            break;
        case PresetCategory::PRINTER:
            render_printer_presets();
            break;
        case PresetCategory::USER:
            render_user_presets();
            break;
    }

    render_action_buttons();
}

void PresetManagementInterface::set_config_manager(ConfigManager* manager) {
    config_manager_ = manager;
}

void PresetManagementInterface::set_validation_manager(RealTimeSettingsValidator* validator) {
    validator_ = validator;
}

void PresetManagementInterface::set_window_size(ImVec2 size) {
    window_size_ = size;
}

void PresetManagementInterface::enable_advanced_features(bool enable) {
    advanced_features_enabled_ = enable;
}

void PresetManagementInterface::render_header() {
    ImGui::TextUnformatted("Preset Management");
    ImGui::SameLine();
    ImGui::TextDisabled("(Manage quality, material, and printer presets)");

    if (has_unsaved_changes_) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "*Unsaved changes");
    }

    render_search_filter();

    if (advanced_features_enabled_) {
        ImGui::SameLine();
        if (ImGui::Button("Advanced")) {
            show_advanced_options_ = !show_advanced_options_;
        }
    }

    ImGui::Separator();
    ImGui::Spacing();
}

void PresetManagementInterface::render_category_tabs() {
    if (ImGui::BeginTabBar("PresetCategories")) {
        if (ImGui::BeginTabItem("Quality")) {
            current_category_ = PresetCategory::QUALITY;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Materials")) {
            current_category_ = PresetCategory::MATERIAL;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Printers")) {
            current_category_ = PresetCategory::PRINTER;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("User Presets")) {
            current_category_ = PresetCategory::USER;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Spacing();
}

void PresetManagementInterface::render_quality_presets() {
    auto presets = preset_db_->get_quality_presets();
    std::vector<std::string> preset_names;
    for (const auto& preset : presets) {
        preset_names.push_back(preset.id);
    }

    ImGui::Columns(2, "QualityColumns");
    ImGui::TextUnformatted("Quality Preset");
    ImGui::NextColumn();
    ImGui::TextUnformatted("Description");
    ImGui::NextColumn();
    ImGui::Separator();

    for (const auto& name : preset_names) {
        bool is_selected = (selected_quality_ == name);
        if (ImGui::Selectable(name.c_str(), is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
            selected_quality_ = name;
            validate_current_selection();
        }
        ImGui::NextColumn();

        const auto* preset = preset_db_->get_quality_preset(name);
        if (preset) {
            ImGui::TextWrapped("%s", preset->description.c_str());
        }
        ImGui::NextColumn();
    }

    ImGui::Columns(1);
    render_preset_preview();
}

void PresetManagementInterface::render_material_presets() {
    auto presets = preset_db_->get_material_presets();
    std::vector<std::string> preset_names;
    for (const auto& preset : presets) {
        preset_names.push_back(preset.id);
    }

    ImGui::Columns(3, "MaterialColumns");
    ImGui::TextUnformatted("Material");
    ImGui::NextColumn();
    ImGui::TextUnformatted("Type");
    ImGui::NextColumn();
    ImGui::TextUnformatted("Vendor");
    ImGui::NextColumn();
    ImGui::Separator();

    for (const auto& name : preset_names) {
        bool is_selected = (selected_material_ == name);
        if (ImGui::Selectable(name.c_str(), is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
            selected_material_ = name;
            validate_current_selection();
        }
        ImGui::NextColumn();

        const auto* preset = preset_db_->get_material_preset(name);
        if (preset) {
            ImGui::TextUnformatted(preset->material_type.c_str());
            ImGui::NextColumn();
            ImGui::TextUnformatted(preset->vendor.c_str());
        }
        ImGui::NextColumn();
    }

    ImGui::Columns(1);
    render_preset_preview();
}

void PresetManagementInterface::render_printer_presets() {
    auto presets = preset_db_->get_printer_presets();
    std::vector<std::string> preset_names;
    for (const auto& preset : presets) {
        preset_names.push_back(preset.id);
    }

    ImGui::Columns(3, "PrinterColumns");
    ImGui::TextUnformatted("Printer");
    ImGui::NextColumn();
    ImGui::TextUnformatted("Vendor");
    ImGui::NextColumn();
    ImGui::TextUnformatted("Build Volume");
    ImGui::NextColumn();
    ImGui::Separator();

    for (const auto& name : preset_names) {
        bool is_selected = (selected_printer_ == name);
        if (ImGui::Selectable(name.c_str(), is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
            selected_printer_ = name;
            validate_current_selection();
        }
        ImGui::NextColumn();

        const auto* preset = preset_db_->get_printer_preset(name);
        if (preset) {
            ImGui::TextUnformatted(preset->vendor.c_str());
            ImGui::NextColumn();
            ImGui::Text("%.0fx%.0fx%.0f", preset->bed_size_x, preset->bed_size_y, preset->bed_size_z);
        }
        ImGui::NextColumn();
    }

    ImGui::Columns(1);
    render_preset_preview();
}

void PresetManagementInterface::render_user_presets() {
    ImGui::TextUnformatted("User-defined presets will appear here.");
    ImGui::TextDisabled("(Create custom presets by modifying settings and saving)");
}

void PresetManagementInterface::render_preset_preview() {
    if (!show_preset_preview_) return;

    ImGui::Separator();
    ImGui::TextUnformatted("Preset Preview");

    ImGui::BeginChild("PresetPreview", ImVec2(0, 150), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    switch (current_category_) {
        case PresetCategory::QUALITY: {
            const auto* preset = preset_db_->get_quality_preset(selected_quality_);
            if (preset) {
                ImGui::Text("Name: %s", preset->name.c_str());
                ImGui::Text("Description: %s", preset->description.c_str());
                ImGui::Text("Category: %s", preset->category.c_str());
                ImGui::Text("OrcaSlicer Equivalent: %s", preset->orcaslicer_equivalent.c_str());

                ImGui::Separator();
                ImGui::TextUnformatted("Parameters:");
                for (const auto& [key, value] : preset->parameters) {
                    std::visit([&](const auto& val) {
                        ImGui::Text("  %s: %s", key.c_str(), std::to_string(val).c_str());
                    }, value);
                }
            }
            break;
        }
        case PresetCategory::MATERIAL: {
            const auto* preset = preset_db_->get_material_preset(selected_material_);
            if (preset) {
                ImGui::Text("Name: %s", preset->name.c_str());
                ImGui::Text("Type: %s", preset->material_type.c_str());
                ImGui::Text("Vendor: %s", preset->vendor.c_str());
                ImGui::Text("Color: %s", preset->color.c_str());
                ImGui::Text("Requires Heated Bed: %s", preset->requires_heated_bed ? "Yes" : "No");
                ImGui::Text("Requires Enclosure: %s", preset->requires_enclosure ? "Yes" : "No");
                ImGui::Text("Is Flexible: %s", preset->is_flexible ? "Yes" : "No");

                ImGui::Separator();
                ImGui::TextUnformatted("Parameters:");
                for (const auto& [key, value] : preset->parameters) {
                    std::visit([&](const auto& val) {
                        ImGui::Text("  %s: %s", key.c_str(), std::to_string(val).c_str());
                    }, value);
                }
            }
            break;
        }
        case PresetCategory::PRINTER: {
            const auto* preset = preset_db_->get_printer_preset(selected_printer_);
            if (preset) {
                ImGui::Text("Name: %s", preset->name.c_str());
                ImGui::Text("Vendor: %s", preset->vendor.c_str());
                ImGui::Text("Model: %s", preset->model.c_str());
                ImGui::Text("Build Volume: %.0fx%.0fx%.0f", preset->bed_size_x, preset->bed_size_y, preset->bed_size_z);
                ImGui::Text("Nozzle Diameter: %.1fmm", preset->nozzle_diameter);
                ImGui::Text("Extruders: %d", preset->extruder_count);
                ImGui::Text("Heated Bed: %s", preset->has_heated_bed ? "Yes" : "No");
                ImGui::Text("Enclosure: %s", preset->supports_enclosure ? "Yes" : "No");
            }
            break;
        }
        default:
            break;
    }

    ImGui::EndChild();
}

void PresetManagementInterface::render_validation_panel() {
    if (!show_validation_results_ || !validator_) return;

    ImGui::Separator();

    // Check current selection compatibility
    auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);
    auto warnings = preset_db_->get_validation_errors(combo);

    if (!warnings.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Compatibility Warnings:");
        for (const auto& warning : warnings) {
            ImGui::BulletText("%s", warning.c_str());
        }
    } else {
        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "Preset combination is compatible");
    }

    render_compatibility_indicator();
}

void PresetManagementInterface::render_action_buttons() {
    ImGui::Separator();

    ImGui::BeginGroup();

    if (ImGui::Button("Apply Presets")) {
        apply_preset(selected_quality_, selected_material_, selected_printer_);
    }

    ImGui::SameLine();
    if (ImGui::Button("Create New")) {
        show_create_dialog_ = true;
        dialog_input_buffer_ = "";
    }

    ImGui::SameLine();
    if (ImGui::Button("Edit")) {
        edit_preset(current_category_, get_current_preset_name());
    }

    ImGui::SameLine();
    if (ImGui::Button("Duplicate")) {
        duplicate_preset(current_category_, get_current_preset_name(), get_current_preset_name() + "_copy");
    }

    if (advanced_features_enabled_) {
        ImGui::SameLine();
        if (ImGui::Button("Export")) {
            show_export_dialog_ = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Import")) {
            show_import_dialog_ = true;
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Delete")) {
        show_delete_dialog_ = true;
    }

    ImGui::EndGroup();
}

void PresetManagementInterface::render_search_filter() {
    ImGui::SameLine(ImGui::GetWindowWidth() - 200);
    ImGui::PushItemWidth(150);
    if (ImGui::InputTextWithHint("##Search", "Search presets...", &search_filter_)) {
        needs_refresh_ = true;
    }
    ImGui::PopItemWidth();
}

void PresetManagementInterface::render_create_dialog() {
    if (!ImGui::Begin("Create New Preset", &show_create_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    ImGui::Text("Create new %s preset:", get_category_name(current_category_).c_str());
    ImGui::Spacing();

    ImGui::Text("Preset Name:");
    ImGui::SameLine();
    ImGui::PushItemWidth(200);
    ImGui::InputText("##PresetName", &dialog_input_buffer_);
    ImGui::PopItemWidth();

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Create") && !dialog_input_buffer_.empty()) {
        if (create_preset(current_category_, dialog_input_buffer_)) {
            show_create_dialog_ = false;
            dialog_input_buffer_ = "";
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        show_create_dialog_ = false;
        dialog_input_buffer_ = "";
    }

    ImGui::End();
}

void PresetManagementInterface::render_delete_dialog() {
    if (!ImGui::Begin("Delete Preset", &show_delete_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    std::string preset_name = get_current_preset_name();
    ImGui::Text("Are you sure you want to delete the preset '%s'?", preset_name.c_str());
    ImGui::Text("This action cannot be undone.");
    ImGui::Spacing();

    if (ImGui::Button("Delete")) {
        if (delete_preset(current_category_, preset_name)) {
            show_delete_dialog_ = false;
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        show_delete_dialog_ = false;
    }

    ImGui::End();
}

void PresetManagementInterface::render_export_dialog() {
    if (!ImGui::Begin("Export Preset", &show_export_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    ImGui::Text("Export preset to file:");
    ImGui::Spacing();

    ImGui::Text("File Path:");
    ImGui::SameLine();
    ImGui::PushItemWidth(300);
    ImGui::InputText("##FilePath", &dialog_file_path_);
    ImGui::PopItemWidth();

    ImGui::SameLine();
    if (ImGui::Button("Browse...")) {
        // Configure file dialog for preset export
        turbo_snail::gui::FileDialogConfig config;
        config.type = turbo_snail::gui::FileDialogType::SAVE_FILE;
        config.title = "Export Preset";
        config.default_filename = get_current_preset_name() + ".json";
        config.filters.emplace_back("JSON Files", "*.json");
        config.filters.emplace_back("All Files", "*.*");

        // Show file dialog
        auto result = turbo_snail::gui::FileDialog::save_file_dialog(config);
        if (result.success && !result.selected_files.empty()) {
            dialog_file_path_ = result.get_first_file();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Export") && !dialog_file_path_.empty()) {
        if (export_preset(current_category_, get_current_preset_name(), dialog_file_path_)) {
            show_export_dialog_ = false;
            dialog_file_path_ = "";
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        show_export_dialog_ = false;
        dialog_file_path_ = "";
    }

    ImGui::End();
}

void PresetManagementInterface::render_import_dialog() {
    if (!ImGui::Begin("Import Preset", &show_import_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    ImGui::Text("Import preset from file:");
    ImGui::Spacing();

    ImGui::Text("File Path:");
    ImGui::SameLine();
    ImGui::PushItemWidth(300);
    ImGui::InputText("##ImportFilePath", &dialog_file_path_);
    ImGui::PopItemWidth();

    ImGui::SameLine();
    if (ImGui::Button("Browse...")) {
        // Configure file dialog for preset import
        turbo_snail::gui::FileDialogConfig config;
        config.type = turbo_snail::gui::FileDialogType::OPEN_FILE;
        config.title = "Import Preset";
        config.filters.emplace_back("JSON Files", "*.json");
        config.filters.emplace_back("All Files", "*.*");

        // Show file dialog
        auto result = turbo_snail::gui::FileDialog::open_file_dialog(config);
        if (result.success && !result.selected_files.empty()) {
            dialog_file_path_ = result.get_first_file();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Import") && !dialog_file_path_.empty()) {
        if (import_preset(current_category_, dialog_file_path_)) {
            show_import_dialog_ = false;
            dialog_file_path_ = "";
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        show_import_dialog_ = false;
        dialog_file_path_ = "";
    }

    ImGui::End();
}

void PresetManagementInterface::render_compatibility_indicator() {
    ImGui::SameLine();

    auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);
    bool is_compatible = preset_db_->validate_preset_combination(combo);

    if (is_compatible) {
        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "✓ Compatible");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "✗ Incompatible");
    }
}

// Preset operations
bool PresetManagementInterface::create_preset(PresetCategory category, const std::string& name) {
    utils::Logger::instance().info("Creating preset: " + name + " in category: " + get_category_name(category));

    if (!config_manager_) {
        utils::Logger::instance().error("No config manager available for preset creation");
        return false;
    }

    // Generate a unique ID for the new preset
    std::string preset_id = "custom_" + std::to_string(std::time(nullptr)) + "_" +
                           std::to_string(std::rand() % 1000);

    try {
        switch (category) {
            case PresetCategory::QUALITY: {
                QualityPreset preset;
                preset.id = preset_id;
                preset.name = name;
                preset.description = "Custom quality preset created from current settings";
                preset.category = "custom";
                preset.orcaslicer_equivalent = "";

                // Extract quality-related parameters from current config
                preset.parameters["layer_height"] = config_manager_->get_layer_height();
                preset.parameters["first_layer_height"] = config_manager_->get_first_layer_height();
                preset.parameters["perimeters"] = config_manager_->get_perimeters();
                preset.parameters["top_solid_layers"] = config_manager_->get_top_solid_layers();
                preset.parameters["bottom_solid_layers"] = config_manager_->get_bottom_solid_layers();
                preset.parameters["infill_density"] = config_manager_->get_infill_density();
                preset.parameters["print_speed"] = config_manager_->get_print_speed();
                preset.parameters["travel_speed"] = config_manager_->get_travel_speed();
                preset.parameters["first_layer_speed"] = config_manager_->get_first_layer_speed();
                preset.parameters["outer_wall_speed"] = config_manager_->get_outer_wall_speed();
                preset.parameters["inner_wall_speed"] = config_manager_->get_inner_wall_speed();

                return preset_db_->add_quality_preset(preset);
            }

            case PresetCategory::MATERIAL: {
                MaterialPreset preset;
                preset.id = preset_id;
                preset.name = name;
                preset.description = "Custom material preset created from current settings";
                preset.material_type = "Custom";
                preset.vendor = "User";
                preset.color = "Custom";
                preset.requires_heated_bed = config_manager_->get_bed_temperature() > 0;
                preset.requires_enclosure = false;
                preset.is_flexible = false;
                preset.orcaslicer_equivalent = "";

                // Extract material-related parameters from current config
                preset.parameters["nozzle_temperature"] = config_manager_->get_nozzle_temperature();
                preset.parameters["bed_temperature"] = config_manager_->get_bed_temperature();
                preset.parameters["filament_diameter"] = config_manager_->get_filament_diameter();
                preset.parameters["flow_rate"] = config_manager_->get_flow_rate();
                preset.parameters["retraction_distance"] = config_manager_->get_retraction_distance();
                preset.parameters["retraction_speed"] = config_manager_->get_retraction_speed();

                return preset_db_->add_material_preset(preset);
            }

            case PresetCategory::PRINTER: {
                PrinterPreset preset;
                preset.id = preset_id;
                preset.name = name;
                preset.description = "Custom printer preset created from current settings";
                preset.vendor = "Custom";
                preset.model = "Custom";
                preset.nozzle_diameter = config_manager_->get_nozzle_diameter();
                preset.extruder_count = config_manager_->get_extruder_count();
                preset.has_heated_bed = config_manager_->get_bed_temperature() > 0;
                preset.supports_high_temp = false;
                preset.supports_enclosure = false;
                preset.has_direct_drive = false;
                preset.supports_multi_material = config_manager_->get_extruder_count() > 1;
                preset.orcaslicer_equivalent = "";

                // Extract printer-related parameters from current config
                preset.parameters["bed_size_x"] = config_manager_->get_bed_size_x();
                preset.parameters["bed_size_y"] = config_manager_->get_bed_size_y();
                preset.parameters["bed_size_z"] = config_manager_->get_bed_size_z();
                preset.parameters["nozzle_diameter"] = config_manager_->get_nozzle_diameter();
                preset.parameters["extruder_count"] = static_cast<double>(config_manager_->get_extruder_count());

                return preset_db_->add_printer_preset(preset);
            }

            case PresetCategory::USER:
                utils::Logger::instance().error("User presets cannot be created directly");
                return false;
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error creating preset: " + std::string(e.what()));
        return false;
    }

    return true;
}

bool PresetManagementInterface::edit_preset(PresetCategory category, const std::string& name) {
    utils::Logger::instance().info("Editing preset: " + name + " in category: " + get_category_name(category));
    editing_preset_ = true;
    editing_category_ = category;
    editing_name_ = name;
    return true;
}

bool PresetManagementInterface::delete_preset(PresetCategory category, const std::string& name) {
    utils::Logger::instance().info("Deleting preset: " + name + " in category: " + get_category_name(category));

    // Find the preset ID by name
    std::string preset_id;
    bool is_builtin = false;

    switch (category) {
        case PresetCategory::QUALITY: {
            for (const auto& preset : preset_db_->get_quality_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    // Check if it's a built-in preset (custom presets start with "custom_")
                    is_builtin = !preset_id.starts_with("custom_");
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Quality preset '" + name + "' not found");
                return false;
            }
            if (is_builtin) {
                utils::Logger::instance().error("Cannot delete built-in preset '" + name + "'");
                return false;
            }
            return preset_db_->remove_quality_preset(preset_id);
        }

        case PresetCategory::MATERIAL: {
            for (const auto& preset : preset_db_->get_material_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    is_builtin = !preset_id.starts_with("custom_");
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Material preset '" + name + "' not found");
                return false;
            }
            if (is_builtin) {
                utils::Logger::instance().error("Cannot delete built-in preset '" + name + "'");
                return false;
            }
            return preset_db_->remove_material_preset(preset_id);
        }

        case PresetCategory::PRINTER: {
            for (const auto& preset : preset_db_->get_printer_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    is_builtin = !preset_id.starts_with("custom_");
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Printer preset '" + name + "' not found");
                return false;
            }
            if (is_builtin) {
                utils::Logger::instance().error("Cannot delete built-in preset '" + name + "'");
                return false;
            }
            return preset_db_->remove_printer_preset(preset_id);
        }

        case PresetCategory::USER:
            utils::Logger::instance().error("User presets cannot be deleted");
            return false;
    }

    return false;
}

bool PresetManagementInterface::duplicate_preset(PresetCategory category, const std::string& name, const std::string& new_name) {
    utils::Logger::instance().info("Duplicating preset: " + name + " as " + new_name);

    // Find the preset ID by name
    std::string preset_id;
    std::string new_preset_id = "custom_" + std::to_string(std::time(nullptr)) + "_" +
                               std::to_string(std::rand() % 1000);

    switch (category) {
        case PresetCategory::QUALITY: {
            for (const auto& preset : preset_db_->get_quality_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Quality preset '" + name + "' not found");
                return false;
            }
            auto duplicated = preset_db_->duplicate_quality_preset(preset_id, new_preset_id, new_name);
            return !duplicated.id.empty();
        }

        case PresetCategory::MATERIAL: {
            for (const auto& preset : preset_db_->get_material_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Material preset '" + name + "' not found");
                return false;
            }
            auto duplicated = preset_db_->duplicate_material_preset(preset_id, new_preset_id, new_name);
            return !duplicated.id.empty();
        }

        case PresetCategory::PRINTER: {
            for (const auto& preset : preset_db_->get_printer_presets()) {
                if (preset.name == name) {
                    preset_id = preset.id;
                    break;
                }
            }
            if (preset_id.empty()) {
                utils::Logger::instance().error("Printer preset '" + name + "' not found");
                return false;
            }
            auto duplicated = preset_db_->duplicate_printer_preset(preset_id, new_preset_id, new_name);
            return !duplicated.id.empty();
        }

        case PresetCategory::USER:
            utils::Logger::instance().error("User presets cannot be duplicated");
            return false;
    }

    return false;
}

bool PresetManagementInterface::export_preset(PresetCategory category, const std::string& name, const std::string& filepath) {
    utils::Logger::instance().info("Exporting preset: " + name + " to " + filepath);

    try {
        std::string json_content;
        bool found = false;

        switch (category) {
            case PresetCategory::QUALITY: {
                for (const auto& preset : preset_db_->get_quality_presets()) {
                    if (preset.name == name) {
                        json_content = preset_utils::preset_to_json(preset);
                        found = true;
                        break;
                    }
                }
                break;
            }

            case PresetCategory::MATERIAL: {
                for (const auto& preset : preset_db_->get_material_presets()) {
                    if (preset.name == name) {
                        json_content = preset_utils::preset_to_json(preset);
                        found = true;
                        break;
                    }
                }
                break;
            }

            case PresetCategory::PRINTER: {
                for (const auto& preset : preset_db_->get_printer_presets()) {
                    if (preset.name == name) {
                        json_content = preset_utils::preset_to_json(preset);
                        found = true;
                        break;
                    }
                }
                break;
            }

            case PresetCategory::USER:
                utils::Logger::instance().error("User presets cannot be exported");
                return false;
        }

        if (!found) {
            utils::Logger::instance().error("Preset '" + name + "' not found in category " + get_category_name(category));
            return false;
        }

        if (json_content.empty()) {
            utils::Logger::instance().error("Failed to convert preset to JSON");
            return false;
        }

        // Write JSON to file
        std::ofstream file(filepath);
        if (!file.is_open()) {
            utils::Logger::instance().error("Failed to open file for writing: " + filepath);
            return false;
        }

        file << json_content;
        file.close();

        utils::Logger::instance().info("Successfully exported preset '" + name + "' to " + filepath);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error exporting preset: " + std::string(e.what()));
        return false;
    }
}

bool PresetManagementInterface::import_preset(PresetCategory category, const std::string& filepath) {
    utils::Logger::instance().info("Importing preset from: " + filepath);

    try {
        // Read JSON from file
        std::ifstream file(filepath);
        if (!file.is_open()) {
            utils::Logger::instance().error("Failed to open file for reading: " + filepath);
            return false;
        }

        std::string json_content((std::istreambuf_iterator<char>(file)),
                                std::istreambuf_iterator<char>());
        file.close();

        if (json_content.empty()) {
            utils::Logger::instance().error("File is empty: " + filepath);
            return false;
        }

        // Generate a unique ID for the imported preset
        std::string preset_id = "imported_" + std::to_string(std::time(nullptr)) + "_" +
                               std::to_string(std::rand() % 1000);

        switch (category) {
            case PresetCategory::QUALITY: {
                QualityPreset preset;
                if (!preset_utils::json_to_quality_preset(json_content, preset)) {
                    utils::Logger::instance().error("Failed to parse JSON as quality preset");
                    return false;
                }

                // Update ID and mark as imported
                preset.id = preset_id;
                preset.orcaslicer_equivalent = ""; // Imported presets don't have OrcaSlicer equivalents

                return preset_db_->add_quality_preset(preset);
            }

            case PresetCategory::MATERIAL: {
                MaterialPreset preset;
                if (!preset_utils::json_to_material_preset(json_content, preset)) {
                    utils::Logger::instance().error("Failed to parse JSON as material preset");
                    return false;
                }

                // Update ID and mark as imported
                preset.id = preset_id;
                preset.orcaslicer_equivalent = ""; // Imported presets don't have OrcaSlicer equivalents

                return preset_db_->add_material_preset(preset);
            }

            case PresetCategory::PRINTER: {
                PrinterPreset preset;
                if (!preset_utils::json_to_printer_preset(json_content, preset)) {
                    utils::Logger::instance().error("Failed to parse JSON as printer preset");
                    return false;
                }

                // Update ID and mark as imported
                preset.id = preset_id;
                preset.orcaslicer_equivalent = ""; // Imported presets don't have OrcaSlicer equivalents

                return preset_db_->add_printer_preset(preset);
            }

            case PresetCategory::USER:
                utils::Logger::instance().error("User presets cannot be imported");
                return false;
        }

        return false;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error importing preset: " + std::string(e.what()));
        return false;
    }
}

bool PresetManagementInterface::apply_preset(const std::string& quality_id, const std::string& material_id, const std::string& printer_id) {
    if (!config_manager_) {
        utils::Logger::instance().error("No config manager set");
        return false;
    }

    utils::Logger::instance().info("Applying preset combination: Quality=" + quality_id +
                                   ", Material=" + material_id + ", Printer=" + printer_id);

    auto combo = preset_db_->combine_presets(quality_id, material_id, printer_id);

    if (!preset_db_->validate_preset_combination(combo)) {
        auto errors = preset_db_->get_validation_errors(combo);
        for (const auto& error : errors) {
            utils::Logger::instance().warn("Compatibility warning: " + error);
        }
    }

    // Apply presets to config
    PresetIntegration::apply_quality_preset(*preset_db_->get_quality_preset(quality_id),
                                             config_manager_->get_print_config());
    PresetIntegration::apply_material_preset(*preset_db_->get_material_preset(material_id),
                                              config_manager_->get_print_config());
    PresetIntegration::apply_printer_preset(*preset_db_->get_printer_preset(printer_id),
                                             config_manager_->get_print_config());

    // Notify callback
    if (preset_change_callback_) {
        preset_change_callback_(PresetCategory::QUALITY, quality_id);
        preset_change_callback_(PresetCategory::MATERIAL, material_id);
        preset_change_callback_(PresetCategory::PRINTER, printer_id);
    }

    return true;
}

bool PresetManagementInterface::apply_quality_preset(const std::string& preset_id) {
    if (!config_manager_) return false;

    const auto* preset = preset_db_->get_quality_preset(preset_id);
    if (!preset) return false;

    PresetIntegration::apply_quality_preset(*preset, config_manager_->get_print_config());

    if (preset_change_callback_) {
        preset_change_callback_(PresetCategory::QUALITY, preset_id);
    }

    return true;
}

bool PresetManagementInterface::apply_material_preset(const std::string& preset_id) {
    if (!config_manager_) return false;

    const auto* preset = preset_db_->get_material_preset(preset_id);
    if (!preset) return false;

    PresetIntegration::apply_material_preset(*preset, config_manager_->get_print_config());

    if (preset_change_callback_) {
        preset_change_callback_(PresetCategory::MATERIAL, preset_id);
    }

    return true;
}

bool PresetManagementInterface::apply_printer_preset(const std::string& preset_id) {
    if (!config_manager_) return false;

    const auto* preset = preset_db_->get_printer_preset(preset_id);
    if (!preset) return false;

    PresetIntegration::apply_printer_preset(*preset, config_manager_->get_print_config());

    if (preset_change_callback_) {
        preset_change_callback_(PresetCategory::PRINTER, preset_id);
    }

    return true;
}

// State queries
bool PresetManagementInterface::has_unsaved_changes() const {
    return has_unsaved_changes_;
}

bool PresetManagementInterface::is_preset_compatible(const std::string& quality_id, const std::string& material_id, const std::string& printer_id) const {
    auto combo = preset_db_->combine_presets(quality_id, material_id, printer_id);
    return preset_db_->validate_preset_combination(combo);
}

std::vector<std::string> PresetManagementInterface::get_compatible_materials(const std::string& printer_id) const {
    std::vector<std::string> compatible;
    const auto* printer = preset_db_->get_printer_preset(printer_id);
    if (!printer) return compatible;

    auto materials = preset_db_->get_material_presets();
    for (const auto& material : materials) {
        // Check compatibility
        if (material.requires_heated_bed && !printer->has_heated_bed) continue;
        if (material.requires_enclosure && !printer->supports_enclosure) continue;

        compatible.push_back(material.id);
    }

    return compatible;
}

std::vector<std::string> PresetManagementInterface::get_compatible_qualities(const std::string& material_id) const {
    // For now, return all qualities as most are compatible with any material
    std::vector<std::string> qualities;
    auto quality_presets = preset_db_->get_quality_presets();
    for (const auto& quality : quality_presets) {
        qualities.push_back(quality.id);
    }
    return qualities;
}

// Callbacks
void PresetManagementInterface::set_preset_change_callback(PresetChangeCallback callback) {
    preset_change_callback_ = callback;
}

void PresetManagementInterface::set_validation_callback(ValidationCallback callback) {
    validation_callback_ = callback;
}

// Private utility methods
std::vector<std::string> PresetManagementInterface::get_filtered_presets(PresetCategory category) const {
    std::vector<std::string> filtered;

    // This would implement search filtering based on search_filter_
    // For now, return all presets
    switch (category) {
        case PresetCategory::QUALITY: {
            auto presets = preset_db_->get_quality_presets();
            for (const auto& preset : presets) {
                filtered.push_back(preset.id);
            }
            break;
        }
        case PresetCategory::MATERIAL: {
            auto presets = preset_db_->get_material_presets();
            for (const auto& preset : presets) {
                filtered.push_back(preset.id);
            }
            break;
        }
        case PresetCategory::PRINTER: {
            auto presets = preset_db_->get_printer_presets();
            for (const auto& preset : presets) {
                filtered.push_back(preset.id);
            }
            break;
        }
        default:
            break;
    }

    // Apply search filter if set
    if (!search_filter_.empty()) {
        std::string lower_filter = search_filter_;
        std::transform(lower_filter.begin(), lower_filter.end(), lower_filter.begin(), ::tolower);

        filtered.erase(std::remove_if(filtered.begin(), filtered.end(),
            [&](const std::string& preset_name) {
                std::string lower_name = preset_name;
                std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);
                return lower_name.find(lower_filter) == std::string::npos;
            }), filtered.end());
    }

    return filtered;
}

std::string PresetManagementInterface::get_preset_description(PresetCategory category, const std::string& preset_name) const {
    switch (category) {
        case PresetCategory::QUALITY: {
            const auto* preset = preset_db_->get_quality_preset(preset_name);
            return preset ? preset->description : "";
        }
        case PresetCategory::MATERIAL: {
            const auto* preset = preset_db_->get_material_preset(preset_name);
            return preset ? preset->name : "";
        }
        case PresetCategory::PRINTER: {
            const auto* preset = preset_db_->get_printer_preset(preset_name);
            return preset ? preset->name : "";
        }
        default:
            return "";
    }
}

ImVec4 PresetManagementInterface::get_preset_color(PresetCategory category) const {
    switch (category) {
        case PresetCategory::QUALITY: return ImVec4(0.3f, 0.6f, 1.0f, 1.0f);  // Blue
        case PresetCategory::MATERIAL: return ImVec4(1.0f, 0.6f, 0.3f, 1.0f); // Orange
        case PresetCategory::PRINTER: return ImVec4(0.3f, 1.0f, 0.6f, 1.0f); // Green
        case PresetCategory::USER: return ImVec4(1.0f, 0.3f, 1.0f, 1.0f);     // Purple
        default: return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

bool PresetManagementInterface::is_preset_modified(PresetCategory category, const std::string& preset_name) const {
    // For now, check if it's a custom preset (imported or created by user)
    // Custom presets are considered "modified" in the sense that they're not built-in

    switch (category) {
        case PresetCategory::QUALITY: {
            for (const auto& preset : preset_db_->get_quality_presets()) {
                if (preset.name == preset_name) {
                    // Consider modified if it's a custom preset (starts with "custom_" or "imported_")
                    return preset.id.starts_with("custom_") || preset.id.starts_with("imported_");
                }
            }
            break;
        }

        case PresetCategory::MATERIAL: {
            for (const auto& preset : preset_db_->get_material_presets()) {
                if (preset.name == preset_name) {
                    return preset.id.starts_with("custom_") || preset.id.starts_with("imported_");
                }
            }
            break;
        }

        case PresetCategory::PRINTER: {
            for (const auto& preset : preset_db_->get_printer_presets()) {
                if (preset.name == preset_name) {
                    return preset.id.starts_with("custom_") || preset.id.starts_with("imported_");
                }
            }
            break;
        }

        case PresetCategory::USER:
            return true; // User presets are always considered modified
    }

    return false;
}

void PresetManagementInterface::validate_current_selection() {
    if (validation_callback_) {
        auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);
        auto warnings = preset_db_->get_validation_errors(combo);
        validation_callback_(warnings);
    }
}

std::vector<std::string> PresetManagementInterface::get_validation_warnings() const {
    auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);
    return preset_db_->get_validation_errors(combo);
}

std::string PresetManagementInterface::get_current_preset_name() const {
    switch (current_category_) {
        case PresetCategory::QUALITY: return selected_quality_;
        case PresetCategory::MATERIAL: return selected_material_;
        case PresetCategory::PRINTER: return selected_printer_;
        default: return "";
    }
}

std::string PresetManagementInterface::get_category_name(PresetCategory category) const {
    switch (category) {
        case PresetCategory::QUALITY: return "Quality";
        case PresetCategory::MATERIAL: return "Material";
        case PresetCategory::PRINTER: return "Printer";
        case PresetCategory::USER: return "User";
        default: return "Unknown";
    }
}

// QuickPresetSelector implementation
QuickPresetSelector::QuickPresetSelector()
    : preset_db_(nullptr),
      config_manager_(nullptr),
      compact_mode_(false),
      show_labels_(true),
      enable_tooltips_(true),
      selected_quality_("standard"),
      selected_material_("pla_generic"),
      selected_printer_("bambu_x1c") {
}

QuickPresetSelector::~QuickPresetSelector() = default;

void QuickPresetSelector::render() {
    if (!preset_db_) return;

    if (compact_mode_) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
    }

    render_quality_selector();
    ImGui::SameLine();
    render_material_selector();
    ImGui::SameLine();
    render_printer_selector();
    ImGui::SameLine();
    render_apply_button();

    if (compact_mode_) {
        ImGui::PopStyleVar();
    }

    render_compatibility_status();
}

void QuickPresetSelector::set_preset_database(OrcaSlicerPresetDatabase* db) {
    preset_db_ = db;
}

void QuickPresetSelector::set_config_manager(ConfigManager* manager) {
    config_manager_ = manager;
}

std::string QuickPresetSelector::get_selected_quality() const {
    return selected_quality_;
}

std::string QuickPresetSelector::get_selected_material() const {
    return selected_material_;
}

std::string QuickPresetSelector::get_selected_printer() const {
    return selected_printer_;
}

void QuickPresetSelector::set_compact_mode(bool compact) {
    compact_mode_ = compact;
}

void QuickPresetSelector::show_labels(bool show) {
    show_labels_ = show;
}

void QuickPresetSelector::enable_tooltips(bool enable) {
    enable_tooltips_ = enable;
}

void QuickPresetSelector::render_quality_selector() {
    if (show_labels_) {
        ImGui::TextUnformatted("Quality:");
        ImGui::SameLine();
    }

    auto presets = preset_db_->get_quality_presets();
    if (ImGui::BeginCombo("##Quality", get_quality_label(selected_quality_).c_str())) {
        for (const auto& preset : presets) {
            bool is_selected = (selected_quality_ == preset.id);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                selected_quality_ = preset.id;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void QuickPresetSelector::render_material_selector() {
    if (show_labels_) {
        ImGui::TextUnformatted("Material:");
        ImGui::SameLine();
    }

    auto presets = preset_db_->get_material_presets();
    if (ImGui::BeginCombo("##Material", get_material_label(selected_material_).c_str())) {
        for (const auto& preset : presets) {
            bool is_selected = (selected_material_ == preset.id);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                selected_material_ = preset.id;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void QuickPresetSelector::render_printer_selector() {
    if (show_labels_) {
        ImGui::TextUnformatted("Printer:");
        ImGui::SameLine();
    }

    auto presets = preset_db_->get_printer_presets();
    if (ImGui::BeginCombo("##Printer", get_printer_label(selected_printer_).c_str())) {
        for (const auto& preset : presets) {
            bool is_selected = (selected_printer_ == preset.id);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                selected_printer_ = preset.id;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void QuickPresetSelector::render_apply_button() {
    if (ImGui::Button("Apply")) {
        if (config_manager_) {
            // Apply all presets
            auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);

            PresetIntegration::apply_quality_preset(*preset_db_->get_quality_preset(selected_quality_),
                                                     config_manager_->get_print_config());
            PresetIntegration::apply_material_preset(*preset_db_->get_material_preset(selected_material_),
                                                      config_manager_->get_print_config());
            PresetIntegration::apply_printer_preset(*preset_db_->get_printer_preset(selected_printer_),
                                                     config_manager_->get_print_config());
        }
    }
}

void QuickPresetSelector::render_compatibility_status() {
    if (!preset_db_) return;

    auto combo = preset_db_->combine_presets(selected_quality_, selected_material_, selected_printer_);
    bool is_compatible = preset_db_->validate_preset_combination(combo);

    ImGui::SameLine();
    if (is_compatible) {
        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "✓");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "✗");
    }

    if (enable_tooltips_ && ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        if (is_compatible) {
            ImGui::Text("Preset combination is compatible");
        } else {
            auto warnings = preset_db_->get_validation_errors(combo);
            ImGui::Text("Compatibility issues:");
            for (const auto& warning : warnings) {
                ImGui::BulletText("%s", warning.c_str());
            }
        }
        ImGui::EndTooltip();
    }
}

ImVec2 QuickPresetSelector::get_selector_size() const {
    return compact_mode_ ? ImVec2(80, 0) : ImVec2(120, 0);
}

const char* QuickPresetSelector::get_quality_label(const std::string& preset_id) const {
    const auto* preset = preset_db_->get_quality_preset(preset_id);
    return preset ? preset->name.c_str() : "Unknown";
}

const char* QuickPresetSelector::get_material_label(const std::string& preset_id) const {
    const auto* preset = preset_db_->get_material_preset(preset_id);
    return preset ? preset->name.c_str() : "Unknown";
}

const char* QuickPresetSelector::get_printer_label(const std::string& preset_id) const {
    const auto* preset = preset_db_->get_printer_preset(preset_id);
    return preset ? preset->name.c_str() : "Unknown";
}

} // namespace presets
} // namespace config
} // namespace turbo_snail