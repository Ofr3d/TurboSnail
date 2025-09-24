/**
 * @file complete_tabbed_settings.cpp
 * @brief Implementation of complete tabbed settings interface
 */

#include "complete_tabbed_settings.hpp"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <fmt/format.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace settings {

// ═══════════════════════════════════════════════════════════════════════════
// CompleteTabbedSettings Implementation
// ═══════════════════════════════════════════════════════════════════════════

CompleteTabbedSettings::CompleteTabbedSettings(turbo_snail::config::PrintConfig& config) : config_(config) {
    SettingsStyles::apply_settings_style();
    initialize_schema();
    initialize_presets();
    sync_from_config();
    save_current_state();
}

CompleteTabbedSettings::~CompleteTabbedSettings() {
    // Cleanup if needed
}

void CompleteTabbedSettings::render() {
    // Apply styles
    SettingsStyles::apply_settings_style();

    // Header with controls
    render_header();

    // Search bar
    render_search_bar();

    // Tab bar
    render_tab_bar();

    // Validation summary
    if (show_validation_inline_ && !current_validation_.errors.empty()) {
        render_validation_summary();
    }

    // Active tab content
    for (const auto& tab : tabs_) {
        if (tab.id == active_tab_id_) {
            render_tab(tab);
            break;
        }
    }

    // Preset controls
    render_preset_controls();
}

void CompleteTabbedSettings::set_value(const std::string& key, const SettingValue& value) {
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        it->second = value;
        has_unsaved_changes_ = true;
        on_field_changed(key, value);

        if (auto_validate_) {
            update_validation();
        }
    }
}

const SettingValue& CompleteTabbedSettings::get_value(const std::string& key) const {
    static SettingValue default_value = false; // Fallback default
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        return it->second;
    }
    return default_value;
}

bool CompleteTabbedSettings::has_value(const std::string& key) const {
    return current_values_.find(key) != current_values_.end();
}

ValidationResult CompleteTabbedSettings::validate_all() {
    ValidationResult result;

    // Validate all fields in all tabs
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                if (has_value(field.key)) {
                    auto field_result = validate_field(field.key);
                    result.errors.insert(result.errors.end(), field_result.errors.begin(), field_result.errors.end());
                    result.warnings.insert(result.warnings.end(), field_result.warnings.begin(), field_result.warnings.end());
                    result.suggestions.insert(result.suggestions.end(), field_result.suggestions.begin(), field_result.suggestions.end());
                }
            }
        }
    }

    result.is_valid = result.errors.empty();
    current_validation_ = result;

    if (on_validation_changed_) {
        on_validation_changed_(result);
    }

    return result;
}

ValidationResult CompleteTabbedSettings::validate_tab(const std::string& tab_id) {
    ValidationResult result;

    // Find the tab
    auto tab_it = std::find_if(tabs_.begin(), tabs_.end(), [&tab_id](const SettingsTab& tab) {
        return tab.id == tab_id;
    });

    if (tab_it != tabs_.end()) {
        for (const auto& group : tab_it->groups) {
            for (const auto& field : group.fields) {
                if (has_value(field.key)) {
                    auto field_result = validate_field(field.key);
                    result.errors.insert(result.errors.end(), field_result.errors.begin(), field_result.errors.end());
                    result.warnings.insert(result.warnings.end(), field_result.warnings.begin(), field_result.warnings.end());
                    result.suggestions.insert(result.suggestions.end(), field_result.suggestions.begin(), field_result.suggestions.end());
                }
            }
        }
    }

    result.is_valid = result.errors.empty();
    return result;
}

ValidationResult CompleteTabbedSettings::validate_field(const std::string& field_key) {
    ValidationResult result;

    // Find the field
    const SettingField* field = nullptr;
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            auto it = std::find_if(group.fields.begin(), group.fields.end(), [&field_key](const SettingField& f) {
                return f.key == field_key;
            });
            if (it != group.fields.end()) {
                field = &(*it);
                break;
            }
        }
        if (field) break;
    }

    if (!field) {
        result.errors.push_back("Field not found: " + field_key);
        result.is_valid = false;
        return result;
    }

    // Get current value
    const SettingValue& value = get_value(field_key);

    // Custom validator
    if (field->validator) {
        std::string error = field->validator(value);
        if (!error.empty()) {
            result.errors.push_back(error);
        }
    }

    // Range validation
    if (field->type == "range") {
        std::string range_error = validate_range(*field, value);
        if (!range_error.empty()) {
            result.errors.push_back(range_error);
        }
    }

    // Dependency validation
    if (!field->dependency_key.empty()) {
        std::string dependency_error = validate_dependency(*field, value);
        if (!dependency_error.empty()) {
            result.warnings.push_back(dependency_error);
        }
    }

    // Physical constraints validation
    std::string physical_error = validate_physical_constraints(*field, value);
    if (!physical_error.empty()) {
        result.warnings.push_back(physical_error);
    }

    result.is_valid = result.errors.empty();
    return result;
}

void CompleteTabbedSettings::reset_to_defaults() {
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                if (current_values_.find(field.key) != current_values_.end()) {
                    current_values_[field.key] = field.default_value;
                }
            }
        }
    }
    has_unsaved_changes_ = true;
    update_validation();
    notify_settings_changed();
}

void CompleteTabbedSettings::reset_tab_to_defaults(const std::string& tab_id) {
    auto tab_it = std::find_if(tabs_.begin(), tabs_.end(), [&tab_id](const SettingsTab& tab) {
        return tab.id == tab_id;
    });

    if (tab_it != tabs_.end()) {
        for (const auto& group : tab_it->groups) {
            for (const auto& field : group.fields) {
                if (current_values_.find(field.key) != current_values_.end()) {
                    current_values_[field.key] = field.default_value;
                }
            }
        }
        has_unsaved_changes_ = true;
        update_validation();
        notify_settings_changed();
    }
}

void CompleteTabbedSettings::load_preset(const SettingsPreset& preset) {
    for (const auto& [key, value] : preset.values) {
        if (current_values_.find(key) != current_values_.end()) {
            current_values_[key] = value;
        }
    }
    has_unsaved_changes_ = true;
    update_validation();
    notify_settings_changed();

    if (on_preset_loaded_) {
        on_preset_loaded_(preset);
    }
}

void CompleteTabbedSettings::save_preset(const std::string& name, const std::string& category) {
    SettingsPreset preset = create_preset_from_current(name, category);
    presets_.push_back(preset);
    has_unsaved_changes_ = false;
}

void CompleteTabbedSettings::sync_from_config() {
    // Map PrintConfig to settings values
    current_values_["layer_height"] = config_.layer_height;
    current_values_["first_layer_height"] = config_.first_layer_height;
    current_values_["line_width"] = config_.line_width;
    current_values_["nozzle_diameter"] = config_.nozzle_diameter;

    // Comprehensive speed settings
    current_values_["print_speed"] = config_.print_speed;
    current_values_["travel_speed"] = config_.travel_speed;
    current_values_["first_layer_speed"] = config_.first_layer_speed;
    current_values_["outer_perimeter_speed"] = config_.outer_perimeter_speed;
    current_values_["inner_perimeter_speed"] = config_.inner_perimeter_speed;
    current_values_["perimeter_speed"] = config_.perimeter_speed;
    current_values_["infill_speed"] = config_.infill_speed;
    current_values_["solid_infill_speed"] = config_.solid_infill_speed;
    current_values_["sparse_infill_speed"] = config_.sparse_infill_speed;
    current_values_["support_speed"] = config_.support_speed;
    current_values_["support_interface_speed"] = config_.support_interface_speed;
    current_values_["bridge_speed"] = config_.bridge_speed;
    current_values_["gap_fill_speed"] = config_.gap_fill_speed;
    current_values_["ironing_speed"] = config_.ironing_speed;
    current_values_["skirt_speed"] = config_.skirt_speed;
    current_values_["top_surface_speed"] = config_.top_surface_speed;
    current_values_["thin_walls_speed"] = config_.thin_walls_speed;

    // Overhang speeds
    current_values_["overhang_speed_0"] = config_.overhang_speed_0;
    current_values_["overhang_speed_25"] = config_.overhang_speed_25;
    current_values_["overhang_speed_45"] = config_.overhang_speed_45;
    current_values_["overhang_speed_60"] = config_.overhang_speed_60;
    current_values_["overhang_speed_75"] = config_.overhang_speed_75;

    // Z-hop and machine motion limits
    current_values_["z_hop_speed"] = config_.z_hop_speed;
    current_values_["max_acceleration"] = config_.max_acceleration;
    current_values_["max_acceleration_x"] = config_.max_acceleration_x;
    current_values_["max_acceleration_y"] = config_.max_acceleration_y;
    current_values_["max_acceleration_z"] = config_.max_acceleration_z;
    current_values_["max_jerk"] = config_.max_jerk;
    current_values_["max_jerk_x"] = config_.max_jerk_x;
    current_values_["max_jerk_y"] = config_.max_jerk_y;
    current_values_["max_jerk_z"] = config_.max_jerk_z;
    current_values_["volumetric_flow_limit"] = config_.volumetric_flow_limit;
    current_values_["max_volumetric_speed"] = config_.max_volumetric_speed;

    // Temperature settings
    current_values_["nozzle_temperature"] = config_.nozzle_temperature;
    current_values_["bed_temperature"] = config_.bed_temperature;
    current_values_["chamber_temperature"] = config_.chamber_temperature;

    // Perimeter settings
    current_values_["perimeter_count"] = config_.perimeter_count;
    current_values_["perimeter_overlap"] = config_.perimeter_overlap;
    current_values_["external_perimeters_first"] = config_.external_perimeters_first;

    // Infill settings
    current_values_["infill_density"] = config_.infill_density;
    current_values_["infill_pattern"] = config_.infill_pattern;
    current_values_["infill_overlap"] = config_.infill_overlap;
    current_values_["solid_infill_threshold"] = config_.solid_infill_threshold;

    // Support settings
    current_values_["enable_support"] = config_.enable_support;
    current_values_["support_overhang_threshold"] = config_.support_overhang_threshold;
    current_values_["support_density"] = config_.support_density;
    current_values_["support_pattern"] = config_.support_pattern;
    current_values_["support_distance"] = config_.support_distance;
    current_values_["enable_support_interface"] = config_.enable_support_interface;
    current_values_["support_interface_layers"] = config_.support_interface_layers;
    current_values_["support_interface_pattern"] = config_.support_interface_pattern;
    current_values_["support_interface_density"] = config_.support_interface_density;
    current_values_["support_xy_distance"] = config_.support_xy_distance;
    current_values_["support_z_distance"] = config_.support_z_distance;
    current_values_["support_top_z_distance"] = config_.support_top_z_distance;
    current_values_["support_bottom_z_distance"] = config_.support_bottom_z_distance;
    current_values_["support_horizontal_expansion"] = config_.support_horizontal_expansion;
    current_values_["support_type"] = std::to_string(static_cast<int>(config_.support_type));
    current_values_["tree_support_branch_angle"] = config_.tree_support_branch_angle;
    current_values_["tree_support_branch_diameter"] = config_.tree_support_branch_diameter;
    current_values_["tree_support_branch_distance"] = config_.tree_support_branch_distance;
    current_values_["tree_support_adaptive_layers"] = config_.tree_support_adaptive_layers;
    current_values_["gradual_support_infill"] = config_.gradual_support_infill;
    current_values_["support_on_build_plate_only"] = config_.support_on_build_plate_only;
    current_values_["dont_support_bridges"] = config_.dont_support_bridges;
    current_values_["support_enforce_layers"] = config_.support_enforce_layers;
    current_values_["enable_pro_support_optimization"] = config_.enable_pro_support_optimization;
    current_values_["enable_adaptive_infill"] = config_.enable_adaptive_infill;
    current_values_["enable_pro_optimizations"] = config_.enable_pro_optimizations;

    // Bed adhesion settings
    current_values_["bed_adhesion_type"] = std::to_string(static_cast<int>(config_.bed_adhesion_type));
    current_values_["skirt_line_count"] = config_.skirt_line_count;
    current_values_["skirt_distance"] = config_.skirt_distance;
    current_values_["skirt_height"] = config_.skirt_height;
    current_values_["minimum_skirt_length"] = config_.minimum_skirt_length;
    current_values_["brim_width"] = config_.brim_width;
    current_values_["brim_line_count"] = config_.brim_line_count;
    current_values_["brim_only_on_outside"] = config_.brim_only_on_outside;
    current_values_["inner_brim_width"] = config_.inner_brim_width;
    current_values_["brim_ears"] = config_.brim_ears;
    current_values_["brim_ears_max_angle"] = config_.brim_ears_max_angle;
    current_values_["raft_layers"] = config_.raft_layers;
    current_values_["raft_contact_z_distance"] = config_.raft_contact_z_distance;
    current_values_["raft_base_speed"] = config_.raft_base_speed;
    current_values_["raft_interface_speed"] = config_.raft_interface_speed;
    current_values_["raft_surface_speed"] = config_.raft_surface_speed;
    current_values_["raft_base_layer_height"] = config_.raft_base_layer_height;
    current_values_["raft_interface_layer_height"] = config_.raft_interface_layer_height;
    current_values_["raft_surface_layer_height"] = config_.raft_surface_layer_height;
    current_values_["raft_expansion"] = config_.raft_expansion;

    // Retraction settings
    current_values_["retraction_distance"] = config_.retraction_distance;
    current_values_["retraction_speed"] = config_.retraction_speed;
    current_values_["retraction_lift"] = config_.retraction_lift;

    // Cooling settings
    current_values_["enable_cooling"] = config_.enable_cooling;
    current_values_["fan_speed"] = config_.fan_speed;
    current_values_["max_fan_speed"] = config_.max_fan_speed;
    current_values_["min_fan_speed"] = config_.min_fan_speed;
    current_values_["cooling_start_layer"] = config_.cooling_start_layer;
    current_values_["min_layer_time"] = config_.min_layer_time;
    current_values_["bridge_fan_speed"] = config_.bridge_fan_speed;
    current_values_["overhang_fan_speed"] = config_.overhang_fan_speed;
    current_values_["top_surface_fan_speed"] = config_.top_surface_fan_speed;
    current_values_["enable_auto_cooling"] = config_.enable_auto_cooling;
    current_values_["cooling_threshold_layer_time"] = config_.cooling_threshold_layer_time;
    current_values_["fan_kickstart_time"] = config_.fan_kickstart_time;

    // Quality settings
    current_values_["resolution"] = config_.resolution;
    current_values_["adaptive_layer_heights"] = config_.adaptive_layer_heights;
    current_values_["quality_preset"] = std::to_string(static_cast<int>(config_.quality_preset));

    // Advanced settings
    current_values_["enable_ai_optimization"] = config_.enable_ai_optimization;
    current_values_["enable_smart_width_distribution"] = config_.enable_smart_width_distribution;
    current_values_["enable_intelligent_toolpath"] = config_.enable_intelligent_toolpath;
    current_values_["enable_critical_zone_enhancement"] = config_.enable_critical_zone_enhancement;

    // Profile settings
    current_values_["selected_printer_profile"] = config_.selected_printer_profile;
    current_values_["selected_material_profile"] = config_.selected_material_profile;
    current_values_["selected_material_type"] = config_.selected_material_type;
    current_values_["auto_sync_printer_profile"] = config_.auto_sync_printer_profile;
    current_values_["auto_sync_material_profile"] = config_.auto_sync_material_profile;
    current_values_["enable_material_shrinkage_compensation"] = config_.enable_material_shrinkage_compensation;
    current_values_["target_dimensional_accuracy"] = config_.target_dimensional_accuracy;
}

void CompleteTabbedSettings::sync_to_config() {
    // Map settings values back to PrintConfig
    if (auto val = std::get_if<double>(&current_values_["layer_height"])) config_.layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["first_layer_height"])) config_.first_layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["line_width"])) config_.line_width = *val;
    if (auto val = std::get_if<double>(&current_values_["nozzle_diameter"])) config_.nozzle_diameter = *val;

    // Comprehensive speed settings
    if (auto val = std::get_if<double>(&current_values_["print_speed"])) config_.print_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["travel_speed"])) config_.travel_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["first_layer_speed"])) config_.first_layer_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["outer_perimeter_speed"])) config_.outer_perimeter_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["inner_perimeter_speed"])) config_.inner_perimeter_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["perimeter_speed"])) config_.perimeter_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["infill_speed"])) config_.infill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["solid_infill_speed"])) config_.solid_infill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["sparse_infill_speed"])) config_.sparse_infill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["support_speed"])) config_.support_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["support_interface_speed"])) config_.support_interface_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["bridge_speed"])) config_.bridge_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["gap_fill_speed"])) config_.gap_fill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["ironing_speed"])) config_.ironing_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["skirt_speed"])) config_.skirt_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["top_surface_speed"])) config_.top_surface_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["thin_walls_speed"])) config_.thin_walls_speed = *val;

    // Overhang speeds
    if (auto val = std::get_if<double>(&current_values_["overhang_speed_0"])) config_.overhang_speed_0 = *val;
    if (auto val = std::get_if<double>(&current_values_["overhang_speed_25"])) config_.overhang_speed_25 = *val;
    if (auto val = std::get_if<double>(&current_values_["overhang_speed_45"])) config_.overhang_speed_45 = *val;
    if (auto val = std::get_if<double>(&current_values_["overhang_speed_60"])) config_.overhang_speed_60 = *val;
    if (auto val = std::get_if<double>(&current_values_["overhang_speed_75"])) config_.overhang_speed_75 = *val;

    // Z-hop and machine motion limits
    if (auto val = std::get_if<double>(&current_values_["z_hop_speed"])) config_.z_hop_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["max_acceleration"])) config_.max_acceleration = *val;
    if (auto val = std::get_if<double>(&current_values_["max_acceleration_x"])) config_.max_acceleration_x = *val;
    if (auto val = std::get_if<double>(&current_values_["max_acceleration_y"])) config_.max_acceleration_y = *val;
    if (auto val = std::get_if<double>(&current_values_["max_acceleration_z"])) config_.max_acceleration_z = *val;
    if (auto val = std::get_if<double>(&current_values_["max_jerk"])) config_.max_jerk = *val;
    if (auto val = std::get_if<double>(&current_values_["max_jerk_x"])) config_.max_jerk_x = *val;
    if (auto val = std::get_if<double>(&current_values_["max_jerk_y"])) config_.max_jerk_y = *val;
    if (auto val = std::get_if<double>(&current_values_["max_jerk_z"])) config_.max_jerk_z = *val;
    if (auto val = std::get_if<double>(&current_values_["volumetric_flow_limit"])) config_.volumetric_flow_limit = *val;
    if (auto val = std::get_if<double>(&current_values_["max_volumetric_speed"])) config_.max_volumetric_speed = *val;

    // Temperature settings
    if (auto val = std::get_if<double>(&current_values_["nozzle_temperature"])) config_.nozzle_temperature = *val;
    if (auto val = std::get_if<double>(&current_values_["bed_temperature"])) config_.bed_temperature = *val;
    if (auto val = std::get_if<double>(&current_values_["chamber_temperature"])) config_.chamber_temperature = *val;

    // Perimeter settings
    if (auto val = std::get_if<int>(&current_values_["perimeter_count"])) config_.perimeter_count = *val;
    if (auto val = std::get_if<double>(&current_values_["perimeter_overlap"])) config_.perimeter_overlap = *val;
    if (auto val = std::get_if<bool>(&current_values_["external_perimeters_first"])) config_.external_perimeters_first = *val;

    // Infill settings
    if (auto val = std::get_if<double>(&current_values_["infill_density"])) config_.infill_density = *val;
    if (auto val = std::get_if<std::string>(&current_values_["infill_pattern"])) config_.infill_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["infill_overlap"])) config_.infill_overlap = *val;
    if (auto val = std::get_if<int>(&current_values_["solid_infill_threshold"])) config_.solid_infill_threshold = *val;

    // Support settings
    if (auto val = std::get_if<bool>(&current_values_["enable_support"])) config_.enable_support = *val;
    if (auto val = std::get_if<double>(&current_values_["support_overhang_threshold"])) config_.support_overhang_threshold = *val;
    if (auto val = std::get_if<double>(&current_values_["support_density"])) config_.support_density = *val;
    if (auto val = std::get_if<std::string>(&current_values_["support_pattern"])) config_.support_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["support_distance"])) config_.support_distance = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_support_interface"])) config_.enable_support_interface = *val;
    if (auto val = std::get_if<int>(&current_values_["support_interface_layers"])) config_.support_interface_layers = *val;
    if (auto val = std::get_if<std::string>(&current_values_["support_interface_pattern"])) config_.support_interface_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["support_interface_density"])) config_.support_interface_density = *val;
    if (auto val = std::get_if<double>(&current_values_["support_xy_distance"])) config_.support_xy_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["support_z_distance"])) config_.support_z_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["support_top_z_distance"])) config_.support_top_z_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["support_bottom_z_distance"])) config_.support_bottom_z_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["support_horizontal_expansion"])) config_.support_horizontal_expansion = *val;
    if (auto val = std::get_if<std::string>(&current_values_["support_type"])) {
        config_.support_type = static_cast<turbo_snail::config::PrintConfig::SupportType>(std::stoi(*val));
    }
    if (auto val = std::get_if<double>(&current_values_["tree_support_branch_angle"])) config_.tree_support_branch_angle = *val;
    if (auto val = std::get_if<double>(&current_values_["tree_support_branch_diameter"])) config_.tree_support_branch_diameter = *val;
    if (auto val = std::get_if<double>(&current_values_["tree_support_branch_distance"])) config_.tree_support_branch_distance = *val;
    if (auto val = std::get_if<bool>(&current_values_["tree_support_adaptive_layers"])) config_.tree_support_adaptive_layers = *val;
    if (auto val = std::get_if<bool>(&current_values_["gradual_support_infill"])) config_.gradual_support_infill = *val;
    if (auto val = std::get_if<bool>(&current_values_["support_on_build_plate_only"])) config_.support_on_build_plate_only = *val;
    if (auto val = std::get_if<bool>(&current_values_["dont_support_bridges"])) config_.dont_support_bridges = *val;
    if (auto val = std::get_if<int>(&current_values_["support_enforce_layers"])) config_.support_enforce_layers = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_pro_support_optimization"])) config_.enable_pro_support_optimization = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_adaptive_infill"])) config_.enable_adaptive_infill = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_pro_optimizations"])) config_.enable_pro_optimizations = *val;

    // Bed adhesion settings
    if (auto val = std::get_if<std::string>(&current_values_["bed_adhesion_type"])) {
        config_.bed_adhesion_type = static_cast<turbo_snail::config::PrintConfig::AdhesionType>(std::stoi(*val));
    }
    if (auto val = std::get_if<int>(&current_values_["skirt_line_count"])) config_.skirt_line_count = *val;
    if (auto val = std::get_if<double>(&current_values_["skirt_distance"])) config_.skirt_distance = *val;
    if (auto val = std::get_if<int>(&current_values_["skirt_height"])) config_.skirt_height = *val;
    if (auto val = std::get_if<double>(&current_values_["minimum_skirt_length"])) config_.minimum_skirt_length = *val;
    if (auto val = std::get_if<double>(&current_values_["brim_width"])) config_.brim_width = *val;
    if (auto val = std::get_if<int>(&current_values_["brim_line_count"])) config_.brim_line_count = *val;
    if (auto val = std::get_if<bool>(&current_values_["brim_only_on_outside"])) config_.brim_only_on_outside = *val;
    if (auto val = std::get_if<double>(&current_values_["inner_brim_width"])) config_.inner_brim_width = *val;
    if (auto val = std::get_if<bool>(&current_values_["brim_ears"])) config_.brim_ears = *val;
    if (auto val = std::get_if<double>(&current_values_["brim_ears_max_angle"])) config_.brim_ears_max_angle = *val;
    if (auto val = std::get_if<int>(&current_values_["raft_layers"])) config_.raft_layers = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_contact_z_distance"])) config_.raft_contact_z_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_base_speed"])) config_.raft_base_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_interface_speed"])) config_.raft_interface_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_surface_speed"])) config_.raft_surface_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_base_layer_height"])) config_.raft_base_layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_interface_layer_height"])) config_.raft_interface_layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_surface_layer_height"])) config_.raft_surface_layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["raft_expansion"])) config_.raft_expansion = *val;

    // Retraction settings
    if (auto val = std::get_if<double>(&current_values_["retraction_distance"])) config_.retraction_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["retraction_speed"])) config_.retraction_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["retraction_lift"])) config_.retraction_lift = *val;

    // Cooling settings
    if (auto val = std::get_if<bool>(&current_values_["enable_cooling"])) config_.enable_cooling = *val;
    if (auto val = std::get_if<double>(&current_values_["fan_speed"])) config_.fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["max_fan_speed"])) config_.max_fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["min_fan_speed"])) config_.min_fan_speed = *val;
    if (auto val = std::get_if<int>(&current_values_["cooling_start_layer"])) config_.cooling_start_layer = *val;
    if (auto val = std::get_if<double>(&current_values_["min_layer_time"])) config_.min_layer_time = *val;
    if (auto val = std::get_if<double>(&current_values_["bridge_fan_speed"])) config_.bridge_fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["overhang_fan_speed"])) config_.overhang_fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["top_surface_fan_speed"])) config_.top_surface_fan_speed = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_auto_cooling"])) config_.enable_auto_cooling = *val;
    if (auto val = std::get_if<double>(&current_values_["cooling_threshold_layer_time"])) config_.cooling_threshold_layer_time = *val;
    if (auto val = std::get_if<double>(&current_values_["fan_kickstart_time"])) config_.fan_kickstart_time = *val;

    // Quality settings
    if (auto val = std::get_if<double>(&current_values_["resolution"])) config_.resolution = *val;
    if (auto val = std::get_if<bool>(&current_values_["adaptive_layer_heights"])) config_.adaptive_layer_heights = *val;
    if (auto val = std::get_if<std::string>(&current_values_["quality_preset"])) {
        config_.quality_preset = static_cast<turbo_snail::config::PrintQuality>(std::stoi(*val));
    }

    // Advanced settings
    if (auto val = std::get_if<bool>(&current_values_["enable_ai_optimization"])) config_.enable_ai_optimization = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_smart_width_distribution"])) config_.enable_smart_width_distribution = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_intelligent_toolpath"])) config_.enable_intelligent_toolpath = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_critical_zone_enhancement"])) config_.enable_critical_zone_enhancement = *val;

    // Profile settings
    if (auto val = std::get_if<std::string>(&current_values_["selected_printer_profile"])) config_.selected_printer_profile = *val;
    if (auto val = std::get_if<std::string>(&current_values_["selected_material_profile"])) config_.selected_material_profile = *val;
    if (auto val = std::get_if<std::string>(&current_values_["selected_material_type"])) config_.selected_material_type = *val;
    if (auto val = std::get_if<bool>(&current_values_["auto_sync_printer_profile"])) config_.auto_sync_printer_profile = *val;
    if (auto val = std::get_if<bool>(&current_values_["auto_sync_material_profile"])) config_.auto_sync_material_profile = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_material_shrinkage_compensation"])) config_.enable_material_shrinkage_compensation = *val;
    if (auto val = std::get_if<double>(&current_values_["target_dimensional_accuracy"])) config_.target_dimensional_accuracy = *val;
}

void CompleteTabbedSettings::render_header() {
    ImGui::BeginGroup();

    // Title
    ImGui::Text("⚙️ Print Settings");
    ImGui::SameLine();

    // Expert mode toggle
    ImVec4 expert_color = expert_mode_ ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.8f, 0.2f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, expert_color);
    if (ImGui::Button(expert_mode_ ? "🧠 Expert Mode" : "👤 Simple Mode")) {
        toggle_expert_mode();
    }
    ImGui::PopStyleColor();

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(expert_mode_ ? "Switch to Simple Mode" : "Switch to Expert Mode for advanced options");
    }

    ImGui::SameLine();

    // Unsaved changes indicator
    if (has_unsaved_changes_) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "● Unsaved changes");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("You have unsaved changes");
        }
    }

    // Reset button
    ImGui::SameLine();
    if (ImGui::Button("🔄 Reset All")) {
        if (ImGui::IsPopupOpen("ConfirmReset")) {
            ImGui::CloseCurrentPopup();
        } else {
            ImGui::OpenPopup("ConfirmReset");
        }
    }

    if (ImGui::BeginPopup("ConfirmReset")) {
        ImGui::Text("Are you sure you want to reset all settings to defaults?");
        ImGui::Separator();
        if (ImGui::Button("Yes, reset all")) {
            reset_to_defaults();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::EndGroup();
    ImGui::Spacing();
}

void CompleteTabbedSettings::render_tab_bar() {
    if (ImGui::BeginTabBar("SettingsTabs")) {
        for (const auto& tab : tabs_) {
            ImVec4 tab_color = SettingsStyles::get_tab_color(tab.id == active_tab_id_);
            ImGui::PushStyleColor(ImGuiCol_Text, tab_color);

            if (ImGui::BeginTabItem(tab.title.c_str())) {
                active_tab_id_ = tab.id;
                ImGui::EndTabItem();
            }

            ImGui::PopStyleColor();
        }
        ImGui::EndTabBar();
    }
}

void CompleteTabbedSettings::render_tab(const SettingsTab& tab) {
    ImGui::BeginChild("TabContent", ImVec2(0, 0), false);

    for (const auto& group : tab.groups) {
        if (is_field_visible({group.fields[0]})) { // Check if any field in group is visible
            render_group(group);
        }
    }

    ImGui::EndChild();
}

void CompleteTabbedSettings::render_group(const SettingGroup& group) {
    // Group header with collapse functionality
    ImVec4 header_color = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, header_color);

    if (ImGui::CollapsingHeader(group.title.c_str(), group.is_collapsed ? 0 : ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PopStyleColor();

        // Group description
        if (!group.icon.empty()) {
            ImGui::SameLine();
            ImGui::Text("%s", group.icon.c_str());
        }

        // Render fields in this group
        for (const auto& field : group.fields) {
            if (is_field_visible(field)) {
                render_field(field);
            }
        }
    } else {
        ImGui::PopStyleColor();
    }
}

void CompleteTabbedSettings::render_field(const SettingField& field) {
    ImGui::PushID(field.key.c_str());

    // Field container
    if (!is_field_enabled(field)) {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
    }

    // Expert mode highlighting
    if (field.is_expert && !expert_mode_) {
        ImGui::PushStyleColor(ImGuiCol_Text, SettingsStyles::get_expert_field_color(true, false));
    }

    // Field label
    render_field_label(field);

    // Field value and controls
    ImGui::SameLine();
    render_field_controls(field);

    // Field description
    if (show_descriptions_ && !field.description.empty()) {
        render_field_description(field);
    }

    // Validation feedback
    if (show_validation_inline_) {
        render_field_validation(field);
    }

    // Real-time preview
    if (real_time_preview_enabled_ && field.has_preview) {
        render_field_preview(field);
    }

    // Cleanup
    if (field.is_expert && !expert_mode_) {
        ImGui::PopStyleColor();
    }

    if (!is_field_enabled(field)) {
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();
    }

    ImGui::PopID();
}

void CompleteTabbedSettings::render_field_label(const SettingField& field) {
    // Label width
    float label_width = 200.0f;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f);
    ImGui::SetNextItemWidth(label_width);

    // Expert mode indicator
    std::string label_text = field.title;
    if (field.is_expert) {
        label_text += " 🧠";
    }

    ImGui::Text("%s", label_text.c_str());

    if (ImGui::IsItemHovered() && !field.description.empty()) {
        ImGui::SetTooltip("%s", field.description.c_str());
    }
}

void CompleteTabbedSettings::render_field_controls(const SettingField& field) {
    float control_width = 150.0f;
    ImGui::SetNextItemWidth(control_width);

    const SettingValue& current_value = get_value(field.key);

    if (field.type == "range") {
        render_range_field(field);
    } else if (field.type == "toggle") {
        render_toggle_field(field);
    } else if (field.type == "dropdown") {
        render_dropdown_field(field);
    } else if (field.type == "text") {
        render_text_field(field);
    }
}

void CompleteTabbedSettings::render_range_field(const SettingField& field) {
    auto current_value = std::get_if<double>(&get_value(field.key));
    if (!current_value) return;

    double value = *current_value;
    double min = field.min;
    double max = field.max;
    double step = field.step;

    // Slider
    if (ImGui::SliderScalar(("##" + field.key).c_str(), ImGuiDataType_Double, &value, &min, &max,
                           field.unit.empty() ? "%.3f" : fmt::format("%.3f {}", field.unit).c_str())) {
        set_value(field.key, value);
    }

    // Drag input for precise control
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.0f);
    if (ImGui::DragScalar(("##drag_" + field.key).c_str(), ImGuiDataType_Double, &value, step, &min, &max,
                         field.unit.empty() ? "%.3f" : fmt::format("%.3f {}", field.unit).c_str())) {
        set_value(field.key, value);
    }
}

void CompleteTabbedSettings::render_toggle_field(const SettingField& field) {
    auto current_value = std::get_if<bool>(&get_value(field.key));
    if (!current_value) return;

    bool value = *current_value;
    if (ImGui::Checkbox(("##" + field.key).c_str(), &value)) {
        set_value(field.key, value);
    }
}

void CompleteTabbedSettings::render_dropdown_field(const SettingField& field) {
    auto current_value = std::get_if<std::string>(&get_value(field.key));
    if (!current_value) return;

    std::string value = *current_value;
    std::string preview = value;

    // Find display text for current value
    auto it = std::find(field.options.begin(), field.options.end(), value);
    if (it != field.options.end()) {
        preview = *it;
    }

    if (ImGui::BeginCombo(("##" + field.key).c_str(), preview.c_str())) {
        for (const auto& option : field.options) {
            bool is_selected = (option == value);
            if (ImGui::Selectable(option.c_str(), is_selected)) {
                set_value(field.key, option);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void CompleteTabbedSettings::render_text_field(const SettingField& field) {
    auto current_value = std::get_if<std::string>(&get_value(field.key));
    if (!current_value) return;

    std::string value = *current_value;
    char buffer[256];
    strncpy(buffer, value.c_str(), sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0';

    if (ImGui::InputText(("##" + field.key).c_str(), buffer, sizeof(buffer))) {
        set_value(field.key, std::string(buffer));
    }
}

void CompleteTabbedSettings::render_field_description(const SettingField& field) {
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", field.description.c_str());
    }
    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_field_validation(const SettingField& field) {
    auto field_result = validate_field(field.key);
    if (!field_result.is_valid) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
        ImGui::Text("⚠️");
        if (ImGui::IsItemHovered()) {
            std::string tooltip = "Validation errors:\n";
            for (const auto& error : field_result.errors) {
                tooltip += "• " + error + "\n";
            }
            ImGui::SetTooltip("%s", tooltip.c_str());
        }
        ImGui::PopStyleColor();
    } else if (!field_result.warnings.empty()) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
        ImGui::Text("⚡");
        if (ImGui::IsItemHovered()) {
            std::string tooltip = "Validation warnings:\n";
            for (const auto& warning : field_result.warnings) {
                tooltip += "• " + warning + "\n";
            }
            ImGui::SetTooltip("%s", tooltip.c_str());
        }
        ImGui::PopStyleColor();
    }
}

void CompleteTabbedSettings::render_field_preview(const SettingField& field) {
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 0.4f, 1.0f));
    ImGui::Text("👁️");
    if (ImGui::IsItemHovered()) {
        std::string preview_text = "Preview: " + get_field_display_value(field);
        if (!field.unit.empty()) {
            preview_text += " " + field.unit;
        }
        ImGui::SetTooltip("%s", preview_text.c_str());
    }
    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_validation_summary() {
    if (current_validation_.errors.empty()) return;

    ImVec4 error_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, error_color);

    if (ImGui::BeginChild("ValidationSummary", ImVec2(0, 60), true)) {
        ImGui::Text("❌ Validation Errors (%zu)", current_validation_.errors.size());
        ImGui::Text("Please fix the following issues:");
        for (const auto& error : current_validation_.errors) {
            ImGui::BulletText("%s", error.c_str());
        }
    }
    ImGui::EndChild();

    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_preset_controls() {
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::BeginGroup();

    // Preset selection
    ImGui::Text("📋 Presets:");
    ImGui::SameLine();

    std::string current_preset = "Custom";
    if (ImGui::BeginCombo("##PresetCombo", current_preset.c_str())) {
        for (const auto& preset : presets_) {
            bool is_selected = (preset.name == current_preset);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                load_preset(preset);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    // Save preset button
    ImGui::SameLine();
    if (ImGui::Button("💾 Save Preset")) {
        ImGui::OpenPopup("SavePresetDialog");
    }

    // Save preset dialog
    if (ImGui::BeginPopup("SavePresetDialog")) {
        static char preset_name[256] = "";
        static char preset_desc[512] = "";

        ImGui::Text("Save Current Settings as Preset");
        ImGui::Separator();
        ImGui::InputText("Name", preset_name, sizeof(preset_name));
        ImGui::InputTextMultiline("Description", preset_desc, sizeof(preset_desc));

        if (ImGui::Button("Save")) {
            if (strlen(preset_name) > 0) {
                save_preset(preset_name, "Custom");
                memset(preset_name, 0, sizeof(preset_name));
                memset(preset_desc, 0, sizeof(preset_desc));
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::EndGroup();
}

void CompleteTabbedSettings::render_search_bar() {
    if (ImGui::Button("🔍 Search")) {
        ImGui::OpenPopup("SearchSettings");
    }

    if (ImGui::BeginPopup("SearchSettings")) {
        static char search_buffer[256] = "";
        ImGui::InputText("##SearchBox", search_buffer, sizeof(search_buffer));
        ImGui::SameLine();
        if (ImGui::Button("Clear")) {
            search_buffer[0] = '\0';
            clear_search_filter();
        }

        if (strlen(search_buffer) > 0) {
            set_search_filter(search_buffer);
            ImGui::Text("Results for: %s", search_buffer);
        }

        ImGui::EndPopup();
    }

    ImGui::SameLine();

    if (!search_filter_.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "🔍 %s", search_filter_.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("×")) {
            clear_search_filter();
        }
    }
}

bool CompleteTabbedSettings::is_field_visible(const SettingField& field) const {
    // Check search filter
    if (!search_filter_.empty()) {
        return field_matches_search(field);
    }

    // Check expert mode
    if (field.is_expert && !expert_mode_) {
        return false;
    }

    // Check dependencies
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check) {
                return field.dependency_check(dep_it->second);
            }
        }
    }

    return true;
}

bool CompleteTabbedSettings::is_field_enabled(const SettingField& field) const {
    // Check dependencies for enabling/disabling
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check) {
                return field.dependency_check(dep_it->second);
            }
        }
    }

    return true;
}

std::string CompleteTabbedSettings::get_field_display_value(const SettingField& field) const {
    const SettingValue& value = get_value(field.key);

    if (auto val = std::get_if<double>(&value)) {
        return fmt::format("{:.3f}", *val);
    } else if (auto val = std::get_if<int>(&value)) {
        return fmt::format("{}", *val);
    } else if (auto val = std::get_if<bool>(&value)) {
        return *val ? "Yes" : "No";
    } else if (auto val = std::get_if<std::string>(&value)) {
        return *val;
    }

    return "Unknown";
}

void CompleteTabbedSettings::on_field_changed(const std::string& key, const SettingValue& value) {
    notify_settings_changed();

    // Trigger real-time preview if enabled
    if (real_time_preview_enabled_) {
        // Find the field and trigger preview
        for (const auto& tab : tabs_) {
            for (const auto& group : tab.groups) {
                auto it = std::find_if(group.fields.begin(), group.fields.end(),
                                      [&key](const SettingField& f) { return f.key == key; });
                if (it != group.fields.end()) {
                    trigger_real_time_preview(*it, value);
                    break;
                }
            }
        }
    }
}

void CompleteTabbedSettings::update_validation() {
    current_validation_ = validate_all();
}

void CompleteTabbedSettings::notify_settings_changed() {
    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void CompleteTabbedSettings::trigger_real_time_preview(const SettingField& field, const SettingValue& value) {
    if (field.on_preview_change) {
        field.on_preview_change(value);
    }
}

void CompleteTabbedSettings::save_current_state() {
    saved_values_ = current_values_;
    has_unsaved_changes_ = false;
}

void CompleteTabbedSettings::restore_last_saved_state() {
    current_values_ = saved_values_;
    has_unsaved_changes_ = false;
    update_validation();
    notify_settings_changed();
}

void CompleteTabbedSettings::initialize_schema() {
    initialize_quality_tab();
    initialize_strength_tab();
    initialize_speed_tab();
    initialize_support_tab();
    initialize_advanced_tab();
    initialize_material_tab();
    initialize_profile_tab();

    // Set default active tab
    if (!tabs_.empty()) {
        active_tab_id_ = tabs_[0].id;
    }
}

void CompleteTabbedSettings::initialize_quality_tab() {
    SettingsTab quality_tab;
    quality_tab.id = "quality";
    quality_tab.title = "Quality";
    quality_tab.icon = "⭐";
    quality_tab.order = 1;

    SettingGroup quality_group;
    quality_group.id = "quality_settings";
    quality_group.title = "Quality Settings";
    quality_group.icon = "🎯";

    // Layer height
    SettingField layer_height;
    layer_height.key = "layer_height";
    layer_height.title = "Layer Height";
    layer_height.description = "Height of each layer. Smaller values give better quality but longer print times.";
    layer_height.type = "range";
    layer_height.min = 0.05;
    layer_height.max = 0.4;
    layer_height.step = 0.01;
    layer_height.unit = "mm";
    layer_height.default_value = 0.2;
    layer_height.has_preview = true;
    quality_group.fields.push_back(layer_height);

    // First layer height
    SettingField first_layer_height;
    first_layer_height.key = "first_layer_height";
    first_layer_height.title = "First Layer Height";
    first_layer_height.description = "Height of the first layer. Thicker layers improve bed adhesion.";
    first_layer_height.type = "range";
    first_layer_height.min = 0.1;
    first_layer_height.max = 0.5;
    first_layer_height.step = 0.01;
    first_layer_height.unit = "mm";
    first_layer_height.default_value = 0.3;
    quality_group.fields.push_back(first_layer_height);

    // Line width
    SettingField line_width;
    line_width.key = "line_width";
    line_width.title = "Line Width";
    line_width.description = "Width of extruded lines. Should be slightly larger than nozzle diameter.";
    line_width.type = "range";
    line_width.min = 0.1;
    line_width.max = 1.0;
    line_width.step = 0.01;
    line_width.unit = "mm";
    line_width.default_value = 0.4;
    quality_group.fields.push_back(line_width);

    // Resolution
    SettingField resolution;
    resolution.key = "resolution";
    resolution.title = "Resolution";
    resolution.description = "Maximum detail resolution. Smaller values capture more detail but increase file size.";
    resolution.type = "range";
    resolution.min = 0.001;
    resolution.max = 0.1;
    resolution.step = 0.001;
    resolution.unit = "mm";
    resolution.default_value = 0.01;
    resolution.is_expert = true;
    quality_group.fields.push_back(resolution);

    // Adaptive layer heights
    SettingField adaptive_layer_heights;
    adaptive_layer_heights.key = "adaptive_layer_heights";
    adaptive_layer_heights.title = "Adaptive Layer Heights";
    adaptive_layer_heights.description = "Automatically adjust layer height based on model geometry for optimal quality.";
    adaptive_layer_heights.type = "toggle";
    adaptive_layer_heights.default_value = false;
    adaptive_layer_heights.is_expert = true;
    quality_group.fields.push_back(adaptive_layer_heights);

    quality_tab.groups.push_back(quality_group);
    tabs_.push_back(quality_tab);
}

void CompleteTabbedSettings::initialize_strength_tab() {
    SettingsTab strength_tab;
    strength_tab.id = "strength";
    strength_tab.title = "Strength";
    strength_tab.icon = "💪";
    strength_tab.order = 2;

    SettingGroup strength_group;
    strength_group.id = "strength_settings";
    strength_group.title = "Strength Settings";
    strength_group.icon = "🛡️";

    // Perimeter count
    SettingField perimeter_count;
    perimeter_count.key = "perimeter_count";
    perimeter_count.title = "Perimeter Count";
    perimeter_count.description = "Number of perimeter walls. More walls increase strength but print time.";
    perimeter_count.type = "range";
    perimeter_count.min = 1;
    perimeter_count.max = 10;
    perimeter_count.step = 1;
    perimeter_count.default_value = 2;
    strength_group.fields.push_back(perimeter_count);

    // Infill density
    SettingField infill_density;
    infill_density.key = "infill_density";
    infill_density.title = "Infill Density";
    infill_density.description = "Density of internal infill structure. Higher values make stronger but heavier parts.";
    infill_density.type = "range";
    infill_density.min = 0.05;
    infill_density.max = 1.0;
    infill_density.step = 0.05;
    infill_density.unit = "%";
    infill_density.default_value = 0.15;
    infill_density.has_preview = true;
    strength_group.fields.push_back(infill_density);

    // Infill pattern
    SettingField infill_pattern;
    infill_pattern.key = "infill_pattern";
    infill_pattern.title = "Infill Pattern";
    infill_pattern.description = "Pattern used for internal infill structure.";
    infill_pattern.type = "dropdown";
    infill_pattern.options = {"grid", "lines", "triangles", "honeycomb", "gyroid", "3d_honeycomb"};
    infill_pattern.default_value = std::string("grid");
    strength_group.fields.push_back(infill_pattern);

    // Infill overlap
    SettingField infill_overlap;
    infill_overlap.key = "infill_overlap";
    infill_overlap.title = "Infill Overlap";
    infill_overlap.description = "How much infill overlaps with perimeters. Too much can cause over-extrusion.";
    infill_overlap.type = "range";
    infill_overlap.min = 0.0;
    infill_overlap.max = 0.5;
    infill_overlap.step = 0.01;
    infill_overlap.unit = "mm";
    infill_overlap.default_value = 0.1;
    infill_overlap.is_expert = true;
    strength_group.fields.push_back(infill_overlap);

    strength_tab.groups.push_back(strength_group);
    tabs_.push_back(strength_tab);
}

void CompleteTabbedSettings::initialize_speed_tab() {
    SettingsTab speed_tab;
    speed_tab.id = "speed";
    speed_tab.title = "Speed";
    speed_tab.icon = "⚡";
    speed_tab.order = 3;

    SettingGroup general_speed_group;
    general_speed_group.id = "general_speed_settings";
    general_speed_group.title = "General Speed Settings";
    general_speed_group.icon = "🏃";

    // Print speed
    SettingField print_speed;
    print_speed.key = "print_speed";
    print_speed.title = "Print Speed";
    print_speed.description = "Default speed for printing moves. Higher values are faster but may reduce quality.";
    print_speed.type = "range";
    print_speed.min = 10.0;
    print_speed.max = 150.0;
    print_speed.step = 1.0;
    print_speed.unit = "mm/s";
    print_speed.default_value = 50.0;
    print_speed.has_preview = true;
    general_speed_group.fields.push_back(print_speed);

    // Travel speed
    SettingField travel_speed;
    travel_speed.key = "travel_speed";
    travel_speed.title = "Travel Speed";
    travel_speed.description = "Speed for non-printing moves. Higher values reduce print time.";
    travel_speed.type = "range";
    travel_speed.min = 50.0;
    travel_speed.max = 300.0;
    travel_speed.step = 5.0;
    travel_speed.unit = "mm/s";
    travel_speed.default_value = 150.0;
    general_speed_group.fields.push_back(travel_speed);

    // First layer speed
    SettingField first_layer_speed;
    first_layer_speed.key = "first_layer_speed";
    first_layer_speed.title = "First Layer Speed";
    first_layer_speed.description = "Speed for the first layer. Slower speeds improve bed adhesion.";
    first_layer_speed.type = "range";
    first_layer_speed.min = 10.0;
    first_layer_speed.max = 50.0;
    first_layer_speed.step = 1.0;
    first_layer_speed.unit = "mm/s";
    first_layer_speed.default_value = 25.0;
    general_speed_group.fields.push_back(first_layer_speed);

    speed_tab.groups.push_back(general_speed_group);

    // Perimeter speeds group
    SettingGroup perimeter_speed_group;
    perimeter_speed_group.id = "perimeter_speed_settings";
    perimeter_speed_group.title = "Perimeter Speeds";
    perimeter_speed_group.icon = "🛡️";

    // Outer perimeter speed
    SettingField outer_perimeter_speed;
    outer_perimeter_speed.key = "outer_perimeter_speed";
    outer_perimeter_speed.title = "Outer Perimeter Speed";
    outer_perimeter_speed.description = "Speed for outer perimeters. Slower speeds improve surface quality.";
    outer_perimeter_speed.type = "range";
    outer_perimeter_speed.min = 10.0;
    outer_perimeter_speed.max = 80.0;
    outer_perimeter_speed.step = 1.0;
    outer_perimeter_speed.unit = "mm/s";
    outer_perimeter_speed.default_value = 30.0;
    perimeter_speed_group.fields.push_back(outer_perimeter_speed);

    // Inner perimeter speed
    SettingField inner_perimeter_speed;
    inner_perimeter_speed.key = "inner_perimeter_speed";
    inner_perimeter_speed.title = "Inner Perimeter Speed";
    inner_perimeter_speed.description = "Speed for inner perimeters. Can be faster than outer perimeters.";
    inner_perimeter_speed.type = "range";
    inner_perimeter_speed.min = 20.0;
    inner_perimeter_speed.max = 100.0;
    inner_perimeter_speed.step = 1.0;
    inner_perimeter_speed.unit = "mm/s";
    inner_perimeter_speed.default_value = 45.0;
    inner_perimeter_speed.is_expert = true;
    perimeter_speed_group.fields.push_back(inner_perimeter_speed);

    // Perimeter speed (fallback)
    SettingField perimeter_speed;
    perimeter_speed.key = "perimeter_speed";
    perimeter_speed.title = "Perimeter Speed (Fallback)";
    perimeter_speed.description = "Fallback speed for generic perimeter operations.";
    perimeter_speed.type = "range";
    perimeter_speed.min = 20.0;
    perimeter_speed.max = 80.0;
    perimeter_speed.step = 1.0;
    perimeter_speed.unit = "mm/s";
    perimeter_speed.default_value = 40.0;
    perimeter_speed.is_expert = true;
    perimeter_speed_group.fields.push_back(perimeter_speed);

    speed_tab.groups.push_back(perimeter_speed_group);

    // Infill speeds group
    SettingGroup infill_speed_group;
    infill_speed_group.id = "infill_speed_settings";
    infill_speed_group.title = "Infill Speeds";
    infill_speed_group.icon = "🔄";

    // Infill speed
    SettingField infill_speed;
    infill_speed.key = "infill_speed";
    infill_speed.title = "Infill Speed";
    infill_speed.description = "Speed for regular infill patterns.";
    infill_speed.type = "range";
    infill_speed.min = 30.0;
    infill_speed.max = 150.0;
    infill_speed.step = 1.0;
    infill_speed.unit = "mm/s";
    infill_speed.default_value = 80.0;
    infill_speed_group.fields.push_back(infill_speed);

    // Solid infill speed
    SettingField solid_infill_speed;
    solid_infill_speed.key = "solid_infill_speed";
    solid_infill_speed.title = "Solid Infill Speed";
    solid_infill_speed.description = "Speed for top and bottom solid layers.";
    solid_infill_speed.type = "range";
    solid_infill_speed.min = 20.0;
    solid_infill_speed.max = 100.0;
    solid_infill_speed.step = 1.0;
    solid_infill_speed.unit = "mm/s";
    solid_infill_speed.default_value = 50.0;
    solid_infill_speed.is_expert = true;
    infill_speed_group.fields.push_back(solid_infill_speed);

    // Sparse infill speed
    SettingField sparse_infill_speed;
    sparse_infill_speed.key = "sparse_infill_speed";
    sparse_infill_speed.title = "Sparse Infill Speed";
    sparse_infill_speed.description = "Speed for low-density infill patterns.";
    sparse_infill_speed.type = "range";
    sparse_infill_speed.min = 50.0;
    sparse_infill_speed.max = 200.0;
    sparse_infill_speed.step = 5.0;
    sparse_infill_speed.unit = "mm/s";
    sparse_infill_speed.default_value = 100.0;
    sparse_infill_speed.is_expert = true;
    infill_speed_group.fields.push_back(sparse_infill_speed);

    speed_tab.groups.push_back(infill_speed_group);

    // Special feature speeds group
    SettingGroup special_speed_group;
    special_speed_group.id = "special_speed_settings";
    special_speed_group.title = "Special Feature Speeds";
    special_speed_group.icon = "⭐";

    // Bridge speed
    SettingField bridge_speed;
    bridge_speed.key = "bridge_speed";
    bridge_speed.title = "Bridge Speed";
    bridge_speed.description = "Speed for bridging over gaps. Slower speeds improve bridging quality.";
    bridge_speed.type = "range";
    bridge_speed.min = 10.0;
    bridge_speed.max = 50.0;
    bridge_speed.step = 1.0;
    bridge_speed.unit = "mm/s";
    bridge_speed.default_value = 25.0;
    special_speed_group.fields.push_back(bridge_speed);

    // Top surface speed
    SettingField top_surface_speed;
    top_surface_speed.key = "top_surface_speed";
    top_surface_speed.title = "Top Surface Speed";
    top_surface_speed.description = "Speed for top solid layers. Affects surface finish quality.";
    top_surface_speed.type = "range";
    top_surface_speed.min = 20.0;
    top_surface_speed.max = 80.0;
    top_surface_speed.step = 1.0;
    top_surface_speed.unit = "mm/s";
    top_surface_speed.default_value = 40.0;
    top_surface_speed.is_expert = true;
    special_speed_group.fields.push_back(top_surface_speed);

    // Thin walls speed
    SettingField thin_walls_speed;
    thin_walls_speed.key = "thin_walls_speed";
    thin_walls_speed.title = "Thin Walls Speed";
    thin_walls_speed.description = "Speed for printing thin walls and detailed features.";
    thin_walls_speed.type = "range";
    thin_walls_speed.min = 10.0;
    thin_walls_speed.max = 40.0;
    thin_walls_speed.step = 1.0;
    thin_walls_speed.unit = "mm/s";
    thin_walls_speed.default_value = 25.0;
    thin_walls_speed.is_expert = true;
    special_speed_group.fields.push_back(thin_walls_speed);

    // Gap fill speed
    SettingField gap_fill_speed;
    gap_fill_speed.key = "gap_fill_speed";
    gap_fill_speed.title = "Gap Fill Speed";
    gap_fill_speed.description = "Speed for filling small gaps between perimeters.";
    gap_fill_speed.type = "range";
    gap_fill_speed.min = 10.0;
    gap_fill_speed.max = 40.0;
    gap_fill_speed.step = 1.0;
    gap_fill_speed.unit = "mm/s";
    gap_fill_speed.default_value = 20.0;
    gap_fill_speed.is_expert = true;
    special_speed_group.fields.push_back(gap_fill_speed);

    // Ironing speed
    SettingField ironing_speed;
    ironing_speed.key = "ironing_speed";
    ironing_speed.title = "Ironing Speed";
    ironing_speed.description = "Speed for surface ironing operation.";
    ironing_speed.type = "range";
    ironing_speed.min = 5.0;
    ironing_speed.max = 30.0;
    ironing_speed.step = 1.0;
    ironing_speed.unit = "mm/s";
    ironing_speed.default_value = 15.0;
    ironing_speed.is_expert = true;
    special_speed_group.fields.push_back(ironing_speed);

    speed_tab.groups.push_back(special_speed_group);

    // Overhang speeds group (expert)
    SettingGroup overhang_speed_group;
    overhang_speed_group.id = "overhang_speed_settings";
    overhang_speed_group.title = "Overhang Speeds";
    overhang_speed_group.icon = "📐";

    // Overhang speeds by angle
    std::vector<std::tuple<std::string, std::string, double, double, double, double>> overhang_speeds = {
        {"overhang_speed_0", "0° Overhang", 0.0, 150.0, 50.0, 50.0},
        {"overhang_speed_25", "25° Overhang", 0.0, 120.0, 40.0, 40.0},
        {"overhang_speed_45", "45° Overhang", 0.0, 100.0, 30.0, 30.0},
        {"overhang_speed_60", "60° Overhang", 0.0, 80.0, 20.0, 20.0},
        {"overhang_speed_75", "75°+ Overhang", 0.0, 50.0, 15.0, 15.0}
    };

    for (const auto& [key, title, min_val, max_val, step_val, default_val] : overhang_speeds) {
        SettingField overhang_speed;
        overhang_speed.key = key;
        overhang_speed.title = title;
        overhang_speed.description = "Speed for printing at " + title.substr(0, title.find(' ')) + " overhang angles.";
        overhang_speed.type = "range";
        overhang_speed.min = min_val;
        overhang_speed.max = max_val;
        overhang_speed.step = step_val;
        overhang_speed.unit = "mm/s";
        overhang_speed.default_value = default_val;
        overhang_speed.is_expert = true;
        overhang_speed_group.fields.push_back(overhang_speed);
    }

    speed_tab.groups.push_back(overhang_speed_group);

    // Machine motion limits group
    SettingGroup motion_group;
    motion_group.id = "motion_limits";
    motion_group.title = "Machine Motion Limits";
    motion_group.icon = "🚀";

    // Z-hop speed
    SettingField z_hop_speed;
    z_hop_speed.key = "z_hop_speed";
    z_hop_speed.title = "Z-Hop Speed";
    z_hop_speed.description = "Speed for Z-axis movements during retraction.";
    z_hop_speed.type = "range";
    z_hop_speed.min = 1.0;
    z_hop_speed.max = 20.0;
    z_hop_speed.step = 0.5;
    z_hop_speed.unit = "mm/s";
    z_hop_speed.default_value = 5.0;
    z_hop_speed.is_expert = true;
    motion_group.fields.push_back(z_hop_speed);

    // Acceleration limits
    SettingField max_acceleration;
    max_acceleration.key = "max_acceleration";
    max_acceleration.title = "Max Acceleration";
    max_acceleration.description = "Maximum acceleration for all axes.";
    max_acceleration.type = "range";
    max_acceleration.min = 100.0;
    max_acceleration.max = 10000.0;
    max_acceleration.step = 100.0;
    max_acceleration.unit = "mm/s²";
    max_acceleration.default_value = 3000.0;
    max_acceleration.is_expert = true;
    motion_group.fields.push_back(max_acceleration);

    // Axis-specific accelerations
    SettingField max_acceleration_x;
    max_acceleration_x.key = "max_acceleration_x";
    max_acceleration_x.title = "Max X Acceleration";
    max_acceleration_x.description = "Maximum acceleration for X-axis movements.";
    max_acceleration_x.type = "range";
    max_acceleration_x.min = 100.0;
    max_acceleration_x.max = 10000.0;
    max_acceleration_x.step = 100.0;
    max_acceleration_x.unit = "mm/s²";
    max_acceleration_x.default_value = 3000.0;
    max_acceleration_x.is_expert = true;
    motion_group.fields.push_back(max_acceleration_x);

    SettingField max_acceleration_y;
    max_acceleration_y.key = "max_acceleration_y";
    max_acceleration_y.title = "Max Y Acceleration";
    max_acceleration_y.description = "Maximum acceleration for Y-axis movements.";
    max_acceleration_y.type = "range";
    max_acceleration_y.min = 100.0;
    max_acceleration_y.max = 10000.0;
    max_acceleration_y.step = 100.0;
    max_acceleration_y.unit = "mm/s²";
    max_acceleration_y.default_value = 3000.0;
    max_acceleration_y.is_expert = true;
    motion_group.fields.push_back(max_acceleration_y);

    SettingField max_acceleration_z;
    max_acceleration_z.key = "max_acceleration_z";
    max_acceleration_z.title = "Max Z Acceleration";
    max_acceleration_z.description = "Maximum acceleration for Z-axis movements.";
    max_acceleration_z.type = "range";
    max_acceleration_z.min = 10.0;
    max_acceleration_z.max = 500.0;
    max_acceleration_z.step = 10.0;
    max_acceleration_z.unit = "mm/s²";
    max_acceleration_z.default_value = 100.0;
    max_acceleration_z.is_expert = true;
    motion_group.fields.push_back(max_acceleration_z);

    // Jerk limits
    SettingField max_jerk;
    max_jerk.key = "max_jerk";
    max_jerk.title = "Max Jerk";
    max_jerk.description = "Maximum jerk for all axes.";
    max_jerk.type = "range";
    max_jerk.min = 1.0;
    max_jerk.max = 30.0;
    max_jerk.step = 0.5;
    max_jerk.unit = "mm/s³";
    max_jerk.default_value = 10.0;
    max_jerk.is_expert = true;
    motion_group.fields.push_back(max_jerk);

    // Axis-specific jerks
    SettingField max_jerk_x;
    max_jerk_x.key = "max_jerk_x";
    max_jerk_x.title = "Max X Jerk";
    max_jerk_x.description = "Maximum jerk for X-axis movements.";
    max_jerk_x.type = "range";
    max_jerk_x.min = 1.0;
    max_jerk_x.max = 30.0;
    max_jerk_x.step = 0.5;
    max_jerk_x.unit = "mm/s³";
    max_jerk_x.default_value = 10.0;
    max_jerk_x.is_expert = true;
    motion_group.fields.push_back(max_jerk_x);

    SettingField max_jerk_y;
    max_jerk_y.key = "max_jerk_y";
    max_jerk_y.title = "Max Y Jerk";
    max_jerk_y.description = "Maximum jerk for Y-axis movements.";
    max_jerk_y.type = "range";
    max_jerk_y.min = 1.0;
    max_jerk_y.max = 30.0;
    max_jerk_y.step = 0.5;
    max_jerk_y.unit = "mm/s³";
    max_jerk_y.default_value = 10.0;
    max_jerk_y.is_expert = true;
    motion_group.fields.push_back(max_jerk_y);

    SettingField max_jerk_z;
    max_jerk_z.key = "max_jerk_z";
    max_jerk_z.title = "Max Z Jerk";
    max_jerk_z.description = "Maximum jerk for Z-axis movements.";
    max_jerk_z.type = "range";
    max_jerk_z.min = 0.1;
    max_jerk_z.max = 2.0;
    max_jerk_z.step = 0.1;
    max_jerk_z.unit = "mm/s³";
    max_jerk_z.default_value = 0.3;
    max_jerk_z.is_expert = true;
    motion_group.fields.push_back(max_jerk_z);

    // Volumetric flow limits
    SettingField volumetric_flow_limit;
    volumetric_flow_limit.key = "volumetric_flow_limit";
    volumetric_flow_limit.title = "Volumetric Flow Limit";
    volumetric_flow_limit.description = "Maximum volumetric flow rate for the hotend.";
    volumetric_flow_limit.type = "range";
    volumetric_flow_limit.min = 1.0;
    volumetric_flow_limit.max = 50.0;
    volumetric_flow_limit.step = 0.5;
    volumetric_flow_limit.unit = "mm³/s";
    volumetric_flow_limit.default_value = 15.0;
    volumetric_flow_limit.is_expert = true;
    motion_group.fields.push_back(volumetric_flow_limit);

    SettingField max_volumetric_speed;
    max_volumetric_speed.key = "max_volumetric_speed";
    max_volumetric_speed.title = "Max Volumetric Speed";
    max_volumetric_speed.description = "Alternative name for volumetric flow limit.";
    max_volumetric_speed.type = "range";
    max_volumetric_speed.min = 1.0;
    max_volumetric_speed.max = 50.0;
    max_volumetric_speed.step = 0.5;
    max_volumetric_speed.unit = "mm³/s";
    max_volumetric_speed.default_value = 15.0;
    max_volumetric_speed.is_expert = true;
    motion_group.fields.push_back(max_volumetric_speed);

    speed_tab.groups.push_back(motion_group);
    tabs_.push_back(speed_tab);
}

void CompleteTabbedSettings::initialize_support_tab() {
    SettingsTab support_tab;
    support_tab.id = "support";
    support_tab.title = "Support";
    support_tab.icon = "🏗️";
    support_tab.order = 4;

    SettingGroup basic_support_group;
    basic_support_group.id = "basic_support_settings";
    basic_support_group.title = "Basic Support Settings";
    basic_support_group.icon = "🆘";

    // Enable support
    SettingField enable_support;
    enable_support.key = "enable_support";
    enable_support.title = "Generate Support";
    enable_support.description = "Automatically generate support structures for overhangs.";
    enable_support.type = "toggle";
    enable_support.default_value = true;
    enable_support.has_preview = true;
    basic_support_group.fields.push_back(enable_support);

    // Support overhang threshold
    SettingField support_overhang_threshold;
    support_overhang_threshold.key = "support_overhang_threshold";
    support_overhang_threshold.title = "Support Overhang Threshold";
    support_overhang_threshold.description = "Angle at which supports are generated. Smaller values generate more supports.";
    support_overhang_threshold.type = "range";
    support_overhang_threshold.min = 20.0;
    support_overhang_threshold.max = 70.0;
    support_overhang_threshold.step = 1.0;
    support_overhang_threshold.unit = "°";
    support_overhang_threshold.default_value = 45.0;
    support_overhang_threshold.dependency_key = "enable_support";
    support_overhang_threshold.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    basic_support_group.fields.push_back(support_overhang_threshold);

    // Support density
    SettingField support_density;
    support_density.key = "support_density";
    support_density.title = "Support Density";
    support_density.description = "Density of support structure. Lower values are easier to remove.";
    support_density.type = "range";
    support_density.min = 0.05;
    support_density.max = 0.5;
    support_density.step = 0.05;
    support_density.unit = "%";
    support_density.default_value = 0.15;
    support_density.dependency_key = "enable_support";
    support_density.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    basic_support_group.fields.push_back(support_density);

    // Support pattern
    SettingField support_pattern;
    support_pattern.key = "support_pattern";
    support_pattern.title = "Support Pattern";
    support_pattern.description = "Pattern used for support structure.";
    support_pattern.type = "dropdown";
    support_pattern.options = {"grid", "lines", "rectilinear", "honeycomb", "gyroid"};
    support_pattern.default_value = std::string("grid");
    support_pattern.dependency_key = "enable_support";
    support_pattern.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    basic_support_group.fields.push_back(support_pattern);

    support_tab.groups.push_back(basic_support_group);

    // Support interface group
    SettingGroup support_interface_group;
    support_interface_group.id = "support_interface_settings";
    support_interface_group.title = "Support Interface";
    support_interface_group.icon = "🔗";

    // Enable support interface
    SettingField enable_support_interface;
    enable_support_interface.key = "enable_support_interface";
    enable_support_interface.title = "Enable Support Interface";
    enable_support_interface.description = "Add interface layers between support and model for better surface quality.";
    enable_support_interface.type = "toggle";
    enable_support_interface.default_value = true;
    enable_support_interface.dependency_key = "enable_support";
    enable_support_interface.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_interface_group.fields.push_back(enable_support_interface);

    // Support interface layers
    SettingField support_interface_layers;
    support_interface_layers.key = "support_interface_layers";
    support_interface_layers.title = "Support Interface Layers";
    support_interface_layers.description = "Number of interface layers between support and model.";
    support_interface_layers.type = "range";
    support_interface_layers.min = 1;
    support_interface_layers.max = 10;
    support_interface_layers.step = 1;
    support_interface_layers.default_value = 2;
    support_interface_layers.dependency_key = "enable_support";
    support_interface_layers.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_interface_group.fields.push_back(support_interface_layers);

    // Support interface pattern
    SettingField support_interface_pattern;
    support_interface_pattern.key = "support_interface_pattern";
    support_interface_pattern.title = "Support Interface Pattern";
    support_interface_pattern.description = "Pattern used for support interface layers.";
    support_interface_pattern.type = "dropdown";
    support_interface_pattern.options = {"rectilinear", "concentric", "hilbertcurve", "archimedeanchords", "octagramspiral"};
    support_interface_pattern.default_value = std::string("concentric");
    support_interface_pattern.dependency_key = "enable_support";
    support_interface_pattern.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_interface_group.fields.push_back(support_interface_pattern);

    // Support interface density
    SettingField support_interface_density;
    support_interface_density.key = "support_interface_density";
    support_interface_density.title = "Support Interface Density";
    support_interface_density.description = "Density of support interface layers.";
    support_interface_density.type = "range";
    support_interface_density.min = 0.1;
    support_interface_density.max = 1.0;
    support_interface_density.step = 0.1;
    support_interface_density.unit = "%";
    support_interface_density.default_value = 0.8;
    support_interface_density.dependency_key = "enable_support";
    support_interface_density.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_interface_group.fields.push_back(support_interface_density);

    // Support interface speed
    SettingField support_interface_speed;
    support_interface_speed.key = "support_interface_speed";
    support_interface_speed.title = "Support Interface Speed";
    support_interface_speed.description = "Speed for printing support interface layers.";
    support_interface_speed.type = "range";
    support_interface_speed.min = 10.0;
    support_interface_speed.max = 50.0;
    support_interface_speed.step = 1.0;
    support_interface_speed.unit = "mm/s";
    support_interface_speed.default_value = 25.0;
    support_interface_speed.dependency_key = "enable_support";
    support_interface_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_interface_group.fields.push_back(support_interface_speed);

    support_tab.groups.push_back(support_interface_group);

    // Support distances group
    SettingGroup support_distance_group;
    support_distance_group.id = "support_distance_settings";
    support_distance_group.title = "Support Distances";
    support_distance_group.icon = "📏";

    // Support XY distance
    SettingField support_xy_distance;
    support_xy_distance.key = "support_xy_distance";
    support_xy_distance.title = "Support XY Distance";
    support_xy_distance.description = "Horizontal distance between support and model.";
    support_xy_distance.type = "range";
    support_xy_distance.min = 0.1;
    support_xy_distance.max = 2.0;
    support_xy_distance.step = 0.1;
    support_xy_distance.unit = "mm";
    support_xy_distance.default_value = 0.7;
    support_xy_distance.dependency_key = "enable_support";
    support_xy_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_distance_group.fields.push_back(support_xy_distance);

    // Support Z distance
    SettingField support_z_distance;
    support_z_distance.key = "support_z_distance";
    support_z_distance.title = "Support Z Distance";
    support_z_distance.description = "Vertical distance between support and model.";
    support_z_distance.type = "range";
    support_z_distance.min = 0.1;
    support_z_distance.max = 1.0;
    support_z_distance.step = 0.05;
    support_z_distance.unit = "mm";
    support_z_distance.default_value = 0.2;
    support_z_distance.dependency_key = "enable_support";
    support_z_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_distance_group.fields.push_back(support_z_distance);

    // Support top Z distance
    SettingField support_top_z_distance;
    support_top_z_distance.key = "support_top_z_distance";
    support_top_z_distance.title = "Support Top Z Distance";
    support_top_z_distance.description = "Vertical distance for top interface layers.";
    support_top_z_distance.type = "range";
    support_top_z_distance.min = 0.1;
    support_top_z_distance.max = 1.0;
    support_top_z_distance.step = 0.05;
    support_top_z_distance.unit = "mm";
    support_top_z_distance.default_value = 0.2;
    support_top_z_distance.is_expert = true;
    support_top_z_distance.dependency_key = "enable_support";
    support_top_z_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_distance_group.fields.push_back(support_top_z_distance);

    // Support bottom Z distance
    SettingField support_bottom_z_distance;
    support_bottom_z_distance.key = "support_bottom_z_distance";
    support_bottom_z_distance.title = "Support Bottom Z Distance";
    support_bottom_z_distance.description = "Vertical distance for bottom interface layers.";
    support_bottom_z_distance.type = "range";
    support_bottom_z_distance.min = 0.1;
    support_bottom_z_distance.max = 1.0;
    support_bottom_z_distance.step = 0.05;
    support_bottom_z_distance.unit = "mm";
    support_bottom_z_distance.default_value = 0.2;
    support_bottom_z_distance.is_expert = true;
    support_bottom_z_distance.dependency_key = "enable_support";
    support_bottom_z_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_distance_group.fields.push_back(support_bottom_z_distance);

    // Support horizontal expansion
    SettingField support_horizontal_expansion;
    support_horizontal_expansion.key = "support_horizontal_expansion";
    support_horizontal_expansion.title = "Support Horizontal Expansion";
    support_horizontal_expansion.description = "Horizontal expansion of support structures.";
    support_horizontal_expansion.type = "range";
    support_horizontal_expansion.min = 0.0;
    support_horizontal_expansion.max = 5.0;
    support_horizontal_expansion.step = 0.1;
    support_horizontal_expansion.unit = "mm";
    support_horizontal_expansion.default_value = 0.0;
    support_horizontal_expansion.is_expert = true;
    support_horizontal_expansion.dependency_key = "enable_support";
    support_horizontal_expansion.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_distance_group.fields.push_back(support_horizontal_expansion);

    support_tab.groups.push_back(support_distance_group);

    // Advanced support types group
    SettingGroup support_type_group;
    support_type_group.id = "support_type_settings";
    support_type_group.title = "Advanced Support Types";
    support_type_group.icon = "🎯";

    // Support type
    SettingField support_type;
    support_type.key = "support_type";
    support_type.title = "Support Type";
    support_type.description = "Type of support structure to generate.";
    support_type.type = "dropdown";
    support_type.options = {"0", "1", "2", "3", "4"}; // Corresponding to SupportType enum
    support_type.default_value = std::string("1"); // TREE_AUTO
    support_type.is_expert = true;
    support_type.dependency_key = "enable_support";
    support_type.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_type_group.fields.push_back(support_type);

    // Tree support settings
    SettingField tree_support_branch_angle;
    tree_support_branch_angle.key = "tree_support_branch_angle";
    tree_support_branch_angle.title = "Tree Support Branch Angle";
    tree_support_branch_angle.description = "Angle for tree support branches.";
    tree_support_branch_angle.type = "range";
    tree_support_branch_angle.min = 20.0;
    tree_support_branch_angle.max = 60.0;
    tree_support_branch_angle.step = 1.0;
    tree_support_branch_angle.unit = "°";
    tree_support_branch_angle.default_value = 40.0;
    tree_support_branch_angle.is_expert = true;
    tree_support_branch_angle.dependency_key = "enable_support";
    tree_support_branch_angle.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_type_group.fields.push_back(tree_support_branch_angle);

    SettingField tree_support_branch_diameter;
    tree_support_branch_diameter.key = "tree_support_branch_diameter";
    tree_support_branch_diameter.title = "Tree Support Branch Diameter";
    tree_support_branch_diameter.description = "Diameter for tree support branches.";
    tree_support_branch_diameter.type = "range";
    tree_support_branch_diameter.min = 1.0;
    tree_support_branch_diameter.max = 10.0;
    tree_support_branch_diameter.step = 0.5;
    tree_support_branch_diameter.unit = "mm";
    tree_support_branch_diameter.default_value = 2.0;
    tree_support_branch_diameter.is_expert = true;
    tree_support_branch_diameter.dependency_key = "enable_support";
    tree_support_branch_diameter.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_type_group.fields.push_back(tree_support_branch_diameter);

    SettingField tree_support_branch_distance;
    tree_support_branch_distance.key = "tree_support_branch_distance";
    tree_support_branch_distance.title = "Tree Support Branch Distance";
    tree_support_branch_distance.description = "Distance between tree support branches.";
    tree_support_branch_distance.type = "range";
    tree_support_branch_distance.min = 0.5;
    tree_support_branch_distance.max = 5.0;
    tree_support_branch_distance.step = 0.5;
    tree_support_branch_distance.unit = "mm";
    tree_support_branch_distance.default_value = 1.0;
    tree_support_branch_distance.is_expert = true;
    tree_support_branch_distance.dependency_key = "enable_support";
    tree_support_branch_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_type_group.fields.push_back(tree_support_branch_distance);

    SettingField tree_support_adaptive_layers;
    tree_support_adaptive_layers.key = "tree_support_adaptive_layers";
    tree_support_adaptive_layers.title = "Tree Support Adaptive Layers";
    tree_support_adaptive_layers.description = "Use adaptive layer heights for tree supports.";
    tree_support_adaptive_layers.type = "toggle";
    tree_support_adaptive_layers.default_value = true;
    tree_support_adaptive_layers.is_expert = true;
    tree_support_adaptive_layers.dependency_key = "enable_support";
    tree_support_adaptive_layers.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_type_group.fields.push_back(tree_support_adaptive_layers);

    support_tab.groups.push_back(support_type_group);

    // Advanced support options group
    SettingGroup advanced_support_group;
    advanced_support_group.id = "advanced_support_settings";
    advanced_support_group.title = "Advanced Support Options";
    advanced_support_group.icon = "⚙️";

    // Gradual support infill
    SettingField gradual_support_infill;
    gradual_support_infill.key = "gradual_support_infill";
    gradual_support_infill.title = "Gradual Support Infill";
    gradual_support_infill.description = "Gradually increase support infill density.";
    gradual_support_infill.type = "toggle";
    gradual_support_infill.default_value = false;
    gradual_support_infill.is_expert = true;
    gradual_support_infill.dependency_key = "enable_support";
    gradual_support_infill.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(gradual_support_infill);

    // Support on build plate only
    SettingField support_on_build_plate_only;
    support_on_build_plate_only.key = "support_on_build_plate_only";
    support_on_build_plate_only.title = "Support on Build Plate Only";
    support_on_build_plate_only.description = "Only generate supports from build plate.";
    support_on_build_plate_only.type = "toggle";
    support_on_build_plate_only.default_value = false;
    support_on_build_plate_only.is_expert = true;
    support_on_build_plate_only.dependency_key = "enable_support";
    support_on_build_plate_only.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(support_on_build_plate_only);

    // Don't support bridges
    SettingField dont_support_bridges;
    dont_support_bridges.key = "dont_support_bridges";
    dont_support_bridges.title = "Don't Support Bridges";
    dont_support_bridges.description = "Skip generating supports for bridging areas.";
    dont_support_bridges.type = "toggle";
    dont_support_bridges.default_value = true;
    dont_support_bridges.is_expert = true;
    dont_support_bridges.dependency_key = "enable_support";
    dont_support_bridges.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(dont_support_bridges);

    // Support enforce layers
    SettingField support_enforce_layers;
    support_enforce_layers.key = "support_enforce_layers";
    support_enforce_layers.title = "Support Enforce Layers";
    support_enforce_layers.description = "Manually enforce support for specific layers.";
    support_enforce_layers.type = "range";
    support_enforce_layers.min = 0;
    support_enforce_layers.max = 100;
    support_enforce_layers.step = 1;
    support_enforce_layers.default_value = 0;
    support_enforce_layers.is_expert = true;
    support_enforce_layers.dependency_key = "enable_support";
    support_enforce_layers.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(support_enforce_layers);

    // Pro-tier optimizations
    SettingField enable_pro_support_optimization;
    enable_pro_support_optimization.key = "enable_pro_support_optimization";
    enable_pro_support_optimization.title = "Enable Pro Support Optimization";
    enable_pro_support_optimization.description = "Enable Pro-tier Easy-Removal supports.";
    enable_pro_support_optimization.type = "toggle";
    enable_pro_support_optimization.default_value = false;
    enable_pro_support_optimization.is_expert = true;
    enable_pro_support_optimization.dependency_key = "enable_support";
    enable_pro_support_optimization.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(enable_pro_support_optimization);

    SettingField enable_adaptive_infill;
    enable_adaptive_infill.key = "enable_adaptive_infill";
    enable_adaptive_infill.title = "Enable Adaptive Infill";
    enable_adaptive_infill.description = "Enable Pro-tier Structure-Aware Adaptive Infill.";
    enable_adaptive_infill.type = "toggle";
    enable_adaptive_infill.default_value = false;
    enable_adaptive_infill.is_expert = true;
    enable_adaptive_infill.dependency_key = "enable_support";
    enable_adaptive_infill.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(enable_adaptive_infill);

    SettingField enable_pro_optimizations;
    enable_pro_optimizations.key = "enable_pro_optimizations";
    enable_pro_optimizations.title = "Enable Pro Optimizations";
    enable_pro_optimizations.description = "Enable all Pro-tier features.";
    enable_pro_optimizations.type = "toggle";
    enable_pro_optimizations.default_value = false;
    enable_pro_optimizations.is_expert = true;
    enable_pro_optimizations.dependency_key = "enable_support";
    enable_pro_optimizations.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_support_group.fields.push_back(enable_pro_optimizations);

    support_tab.groups.push_back(advanced_support_group);
    tabs_.push_back(support_tab);
}

void CompleteTabbedSettings::initialize_advanced_tab() {
    SettingsTab advanced_tab;
    advanced_tab.id = "advanced";
    advanced_tab.title = "Advanced";
    advanced_tab.icon = "🧪";
    advanced_tab.order = 5;

    SettingGroup advanced_group;
    advanced_group.id = "advanced_settings";
    advanced_group.title = "Advanced Settings";
    advanced_group.icon = "⚙️";

    // AI optimization
    SettingField enable_ai_optimization;
    enable_ai_optimization.key = "enable_ai_optimization";
    enable_ai_optimization.title = "AI Optimization";
    enable_ai_optimization.description = "Use AI to optimize print parameters for best results.";
    enable_ai_optimization.type = "toggle";
    enable_ai_optimization.default_value = false;
    enable_ai_optimization.is_expert = true;
    advanced_group.fields.push_back(enable_ai_optimization);

    // Nozzle diameter
    SettingField nozzle_diameter;
    nozzle_diameter.key = "nozzle_diameter";
    nozzle_diameter.title = "Nozzle Diameter";
    nozzle_diameter.description = "Diameter of the printer nozzle. Affects extrusion calculations.";
    nozzle_diameter.type = "range";
    nozzle_diameter.min = 0.1;
    nozzle_diameter.max = 1.2;
    nozzle_diameter.step = 0.05;
    nozzle_diameter.unit = "mm";
    nozzle_diameter.default_value = 0.4;
    nozzle_diameter.is_expert = true;
    advanced_group.fields.push_back(nozzle_diameter);

    // Retraction settings
    SettingField retraction_distance;
    retraction_distance.key = "retraction_distance";
    retraction_distance.title = "Retraction Distance";
    retraction_distance.description = "Distance to retract filament during travel moves. Reduces oozing.";
    retraction_distance.type = "range";
    retraction_distance.min = 0.0;
    retraction_distance.max = 10.0;
    retraction_distance.step = 0.1;
    retraction_distance.unit = "mm";
    retraction_distance.default_value = 2.0;
    retraction_distance.is_expert = true;
    advanced_group.fields.push_back(retraction_distance);

    // Retraction speed
    SettingField retraction_speed;
    retraction_speed.key = "retraction_speed";
    retraction_speed.title = "Retraction Speed";
    retraction_speed.description = "Speed of filament retraction. Higher values reduce stringing but may cause grinding.";
    retraction_speed.type = "range";
    retraction_speed.min = 10.0;
    retraction_speed.max = 100.0;
    retraction_speed.step = 1.0;
    retraction_speed.unit = "mm/s";
    retraction_speed.default_value = 40.0;
    retraction_speed.is_expert = true;
    advanced_group.fields.push_back(retraction_speed);

    advanced_tab.groups.push_back(advanced_group);
    tabs_.push_back(advanced_tab);
}

void CompleteTabbedSettings::initialize_material_tab() {
    SettingsTab material_tab;
    material_tab.id = "material";
    material_tab.title = "Material";
    material_tab.icon = "🧬";
    material_tab.order = 6;

    // Temperature settings group
    SettingGroup temperature_group;
    temperature_group.id = "temperature_settings";
    temperature_group.title = "Temperature Settings";
    temperature_group.icon = "🌡️";

    // Nozzle temperature
    SettingField nozzle_temperature;
    nozzle_temperature.key = "nozzle_temperature";
    nozzle_temperature.title = "Nozzle Temperature";
    nozzle_temperature.description = "Temperature of the hotend. Varies by material type.";
    nozzle_temperature.type = "range";
    nozzle_temperature.min = 150.0;
    nozzle_temperature.max = 300.0;
    nozzle_temperature.step = 1.0;
    nozzle_temperature.unit = "°C";
    nozzle_temperature.default_value = 210.0;
    temperature_group.fields.push_back(nozzle_temperature);

    // Bed temperature
    SettingField bed_temperature;
    bed_temperature.key = "bed_temperature";
    bed_temperature.title = "Bed Temperature";
    bed_temperature.description = "Temperature of the heated bed. Improves adhesion for many materials.";
    bed_temperature.type = "range";
    bed_temperature.min = 0.0;
    bed_temperature.max = 120.0;
    bed_temperature.step = 1.0;
    bed_temperature.unit = "°C";
    bed_temperature.default_value = 60.0;
    temperature_group.fields.push_back(bed_temperature);

    // Chamber temperature
    SettingField chamber_temperature;
    chamber_temperature.key = "chamber_temperature";
    chamber_temperature.title = "Chamber Temperature";
    chamber_temperature.description = "Temperature of the enclosed chamber. Helps with high-temperature materials.";
    chamber_temperature.type = "range";
    chamber_temperature.min = 0.0;
    chamber_temperature.max = 80.0;
    chamber_temperature.step = 1.0;
    chamber_temperature.unit = "°C";
    chamber_temperature.default_value = 0.0;
    chamber_temperature.is_expert = true;
    temperature_group.fields.push_back(chamber_temperature);

    material_tab.groups.push_back(temperature_group);

    // Cooling settings group
    SettingGroup cooling_group;
    cooling_group.id = "cooling_settings";
    cooling_group.title = "Cooling Settings";
    cooling_group.icon = "❄️";

    // Enable cooling
    SettingField enable_cooling;
    enable_cooling.key = "enable_cooling";
    enable_cooling.title = "Enable Cooling";
    enable_cooling.description = "Enable part cooling fan. Essential for PLA and other fast-cooling materials.";
    enable_cooling.type = "toggle";
    enable_cooling.default_value = true;
    cooling_group.fields.push_back(enable_cooling);

    // Fan speed
    SettingField fan_speed;
    fan_speed.key = "fan_speed";
    fan_speed.title = "Fan Speed";
    fan_speed.description = "Speed of the part cooling fan.";
    fan_speed.type = "range";
    fan_speed.min = 0.0;
    fan_speed.max = 100.0;
    fan_speed.step = 1.0;
    fan_speed.unit = "%";
    fan_speed.default_value = 100.0;
    fan_speed.dependency_key = "enable_cooling";
    fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    cooling_group.fields.push_back(fan_speed);

    // Max fan speed
    SettingField max_fan_speed;
    max_fan_speed.key = "max_fan_speed";
    max_fan_speed.title = "Max Fan Speed";
    max_fan_speed.description = "Maximum fan speed for automatic cooling adjustments.";
    max_fan_speed.type = "range";
    max_fan_speed.min = 0.0;
    max_fan_speed.max = 100.0;
    max_fan_speed.step = 1.0;
    max_fan_speed.unit = "%";
    max_fan_speed.default_value = 100.0;
    max_fan_speed.dependency_key = "enable_cooling";
    max_fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    cooling_group.fields.push_back(max_fan_speed);

    // Min fan speed
    SettingField min_fan_speed;
    min_fan_speed.key = "min_fan_speed";
    min_fan_speed.title = "Min Fan Speed";
    min_fan_speed.description = "Minimum fan speed for automatic cooling adjustments.";
    min_fan_speed.type = "range";
    min_fan_speed.min = 0.0;
    min_fan_speed.max = 100.0;
    min_fan_speed.step = 1.0;
    min_fan_speed.unit = "%";
    min_fan_speed.default_value = 35.0;
    min_fan_speed.dependency_key = "enable_cooling";
    min_fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    cooling_group.fields.push_back(min_fan_speed);

    // Cooling start layer
    SettingField cooling_start_layer;
    cooling_start_layer.key = "cooling_start_layer";
    cooling_start_layer.title = "Cooling Start Layer";
    cooling_start_layer.description = "Layer at which to start cooling fan.";
    cooling_start_layer.type = "range";
    cooling_start_layer.min = 1;
    cooling_start_layer.max = 10;
    cooling_start_layer.step = 1;
    cooling_start_layer.default_value = 2;
    cooling_start_layer.dependency_key = "enable_cooling";
    cooling_start_layer.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    cooling_group.fields.push_back(cooling_start_layer);

    // Minimum layer time
    SettingField min_layer_time;
    min_layer_time.key = "min_layer_time";
    min_layer_time.title = "Minimum Layer Time";
    min_layer_time.description = "Minimum time to spend on each layer. Ensures proper cooling.";
    min_layer_time.type = "range";
    min_layer_time.min = 1.0;
    min_layer_time.max = 60.0;
    min_layer_time.step = 1.0;
    min_layer_time.unit = "s";
    min_layer_time.default_value = 10.0;
    min_layer_time.dependency_key = "enable_cooling";
    min_layer_time.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    cooling_group.fields.push_back(min_layer_time);

    material_tab.groups.push_back(cooling_group);

    // Advanced cooling group
    SettingGroup advanced_cooling_group;
    advanced_cooling_group.id = "advanced_cooling_settings";
    advanced_cooling_group.title = "Advanced Cooling";
    advanced_cooling_group.icon = "🌬️";

    // Bridge fan speed
    SettingField bridge_fan_speed;
    bridge_fan_speed.key = "bridge_fan_speed";
    bridge_fan_speed.title = "Bridge Fan Speed";
    bridge_fan_speed.description = "Fan speed for bridging operations.";
    bridge_fan_speed.type = "range";
    bridge_fan_speed.min = 0.0;
    bridge_fan_speed.max = 100.0;
    bridge_fan_speed.step = 1.0;
    bridge_fan_speed.unit = "%";
    bridge_fan_speed.default_value = 100.0;
    bridge_fan_speed.dependency_key = "enable_cooling";
    bridge_fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(bridge_fan_speed);

    // Overhang fan speed
    SettingField overhang_fan_speed;
    overhang_fan_speed.key = "overhang_fan_speed";
    overhang_fan_speed.title = "Overhang Fan Speed";
    overhang_fan_speed.description = "Fan speed for overhang operations.";
    overhang_fan_speed.type = "range";
    overhang_fan_speed.min = 0.0;
    overhang_fan_speed.max = 100.0;
    overhang_fan_speed.step = 1.0;
    overhang_fan_speed.unit = "%";
    overhang_fan_speed.default_value = 100.0;
    overhang_fan_speed.dependency_key = "enable_cooling";
    overhang_fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(overhang_fan_speed);

    // Top surface fan speed
    SettingField top_surface_fan_speed;
    top_surface_fan_speed.key = "top_surface_fan_speed";
    top_surface_fan_speed.title = "Top Surface Fan Speed";
    top_surface_fan_speed.description = "Fan speed for top surface operations.";
    top_surface_fan_speed.type = "range";
    top_surface_fan_speed.min = 0.0;
    top_surface_fan_speed.max = 100.0;
    top_surface_fan_speed.step = 1.0;
    top_surface_fan_speed.unit = "%";
    top_surface_fan_speed.default_value = 100.0;
    top_surface_fan_speed.dependency_key = "enable_cooling";
    top_surface_fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(top_surface_fan_speed);

    // Enable auto cooling
    SettingField enable_auto_cooling;
    enable_auto_cooling.key = "enable_auto_cooling";
    enable_auto_cooling.title = "Enable Auto Cooling";
    enable_auto_cooling.description = "Enable automatic cooling adjustments based on layer time.";
    enable_auto_cooling.type = "toggle";
    enable_auto_cooling.default_value = true;
    enable_auto_cooling.dependency_key = "enable_cooling";
    enable_auto_cooling.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(enable_auto_cooling);

    // Cooling threshold layer time
    SettingField cooling_threshold_layer_time;
    cooling_threshold_layer_time.key = "cooling_threshold_layer_time";
    cooling_threshold_layer_time.title = "Cooling Threshold Layer Time";
    cooling_threshold_layer_time.description = "Layer time threshold for enabling cooling.";
    cooling_threshold_layer_time.type = "range";
    cooling_threshold_layer_time.min = 10.0;
    cooling_threshold_layer_time.max = 120.0;
    cooling_threshold_layer_time.step = 5.0;
    cooling_threshold_layer_time.unit = "s";
    cooling_threshold_layer_time.default_value = 60.0;
    cooling_threshold_layer_time.is_expert = true;
    cooling_threshold_layer_time.dependency_key = "enable_cooling";
    cooling_threshold_layer_time.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(cooling_threshold_layer_time);

    // Fan kickstart time
    SettingField fan_kickstart_time;
    fan_kickstart_time.key = "fan_kickstart_time";
    fan_kickstart_time.title = "Fan Kickstart Time";
    fan_kickstart_time.description = "Duration of fan kickstart when turning on.";
    fan_kickstart_time.type = "range";
    fan_kickstart_time.min = 0.0;
    fan_kickstart_time.max = 5.0;
    fan_kickstart_time.step = 0.1;
    fan_kickstart_time.unit = "s";
    fan_kickstart_time.default_value = 0.5;
    fan_kickstart_time.is_expert = true;
    fan_kickstart_time.dependency_key = "enable_cooling";
    fan_kickstart_time.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    advanced_cooling_group.fields.push_back(fan_kickstart_time);

    material_tab.groups.push_back(advanced_cooling_group);

    // Bed adhesion group
    SettingGroup bed_adhesion_group;
    bed_adhesion_group.id = "bed_adhesion_settings";
    bed_adhesion_group.title = "Bed Adhesion";
    bed_adhesion_group.icon = "🔗";

    // Bed adhesion type
    SettingField bed_adhesion_type;
    bed_adhesion_type.key = "bed_adhesion_type";
    bed_adhesion_type.title = "Bed Adhesion Type";
    bed_adhesion_type.description = "Type of bed adhesion to use.";
    bed_adhesion_type.type = "dropdown";
    bed_adhesion_type.options = {"0", "1", "2", "3"}; // Corresponding to AdhesionType enum
    bed_adhesion_type.default_value = std::string("1"); // SKIRT
    bed_adhesion_group.fields.push_back(bed_adhesion_type);

    // Skirt settings
    SettingField skirt_line_count;
    skirt_line_count.key = "skirt_line_count";
    skirt_line_count.title = "Skirt Line Count";
    skirt_line_count.description = "Number of skirt lines.";
    skirt_line_count.type = "range";
    skirt_line_count.min = 1;
    skirt_line_count.max = 10;
    skirt_line_count.step = 1;
    skirt_line_count.default_value = 2;
    bed_adhesion_group.fields.push_back(skirt_line_count);

    SettingField skirt_distance;
    skirt_distance.key = "skirt_distance";
    skirt_distance.title = "Skirt Distance";
    skirt_distance.description = "Distance from model to skirt.";
    skirt_distance.type = "range";
    skirt_distance.min = 1.0;
    skirt_distance.max = 20.0;
    skirt_distance.step = 1.0;
    skirt_distance.unit = "mm";
    skirt_distance.default_value = 6.0;
    bed_adhesion_group.fields.push_back(skirt_distance);

    SettingField skirt_height;
    skirt_height.key = "skirt_height";
    skirt_height.title = "Skirt Height";
    skirt_height.description = "Height of skirt in layers.";
    skirt_height.type = "range";
    skirt_height.min = 1;
    skirt_height.max = 5;
    skirt_height.step = 1;
    skirt_height.default_value = 1;
    skirt_height.is_expert = true;
    bed_adhesion_group.fields.push_back(skirt_height);

    SettingField minimum_skirt_length;
    minimum_skirt_length.key = "minimum_skirt_length";
    minimum_skirt_length.title = "Minimum Skirt Length";
    minimum_skirt_length.description = "Minimum length of skirt.";
    minimum_skirt_length.type = "range";
    minimum_skirt_length.min = 0.0;
    minimum_skirt_length.max = 200.0;
    minimum_skirt_length.step = 10.0;
    minimum_skirt_length.unit = "mm";
    minimum_skirt_length.default_value = 0.0;
    minimum_skirt_length.is_expert = true;
    bed_adhesion_group.fields.push_back(minimum_skirt_length);

    // Brim settings
    SettingField brim_width;
    brim_width.key = "brim_width";
    brim_width.title = "Brim Width";
    brim_width.description = "Width of brim.";
    brim_width.type = "range";
    brim_width.min = 0.0;
    brim_width.max = 20.0;
    brim_width.step = 1.0;
    brim_width.unit = "mm";
    brim_width.default_value = 8.0;
    bed_adhesion_group.fields.push_back(brim_width);

    SettingField brim_line_count;
    brim_line_count.key = "brim_line_count";
    brim_line_count.title = "Brim Line Count";
    brim_line_count.description = "Number of brim lines.";
    brim_line_count.type = "range";
    brim_line_count.min = 1;
    brim_line_count.max = 20;
    brim_line_count.step = 1;
    brim_line_count.default_value = 10;
    brim_line_count.is_expert = true;
    bed_adhesion_group.fields.push_back(brim_line_count);

    SettingField brim_only_on_outside;
    brim_only_on_outside.key = "brim_only_on_outside";
    brim_only_on_outside.title = "Brim Only on Outside";
    brim_only_on_outside.description = "Only generate brim on outside of model.";
    brim_only_on_outside.type = "toggle";
    brim_only_on_outside.default_value = true;
    brim_only_on_outside.is_expert = true;
    bed_adhesion_group.fields.push_back(brim_only_on_outside);

    SettingField inner_brim_width;
    inner_brim_width.key = "inner_brim_width";
    inner_brim_width.title = "Inner Brim Width";
    inner_brim_width.description = "Width of inner brim.";
    inner_brim_width.type = "range";
    inner_brim_width.min = 0.0;
    inner_brim_width.max = 5.0;
    inner_brim_width.step = 0.5;
    inner_brim_width.unit = "mm";
    inner_brim_width.default_value = 1.5;
    inner_brim_width.is_expert = true;
    bed_adhesion_group.fields.push_back(inner_brim_width);

    SettingField brim_ears;
    brim_ears.key = "brim_ears";
    brim_ears.title = "Brim Ears";
    brim_ears.description = "Enable brim ears.";
    brim_ears.type = "toggle";
    brim_ears.default_value = false;
    brim_ears.is_expert = true;
    bed_adhesion_group.fields.push_back(brim_ears);

    SettingField brim_ears_max_angle;
    brim_ears_max_angle.key = "brim_ears_max_angle";
    brim_ears_max_angle.title = "Brim Ears Max Angle";
    brim_ears_max_angle.description = "Maximum angle for brim ears.";
    brim_ears_max_angle.type = "range";
    brim_ears_max_angle.min = 30.0;
    brim_ears_max_angle.max = 90.0;
    brim_ears_max_angle.step = 5.0;
    brim_ears_max_angle.unit = "°";
    brim_ears_max_angle.default_value = 60.0;
    brim_ears_max_angle.is_expert = true;
    bed_adhesion_group.fields.push_back(brim_ears_max_angle);

    // Raft settings
    SettingField raft_layers;
    raft_layers.key = "raft_layers";
    raft_layers.title = "Raft Layers";
    raft_layers.description = "Number of raft layers.";
    raft_layers.type = "range";
    raft_layers.min = 1;
    raft_layers.max = 10;
    raft_layers.step = 1;
    raft_layers.default_value = 3;
    raft_layers.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_layers);

    SettingField raft_contact_z_distance;
    raft_contact_z_distance.key = "raft_contact_z_distance";
    raft_contact_z_distance.title = "Raft Contact Z Distance";
    raft_contact_z_distance.description = "Z distance from raft to model.";
    raft_contact_z_distance.type = "range";
    raft_contact_z_distance.min = 0.1;
    raft_contact_z_distance.max = 1.0;
    raft_contact_z_distance.step = 0.05;
    raft_contact_z_distance.unit = "mm";
    raft_contact_z_distance.default_value = 0.2;
    raft_contact_z_distance.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_contact_z_distance);

    SettingField raft_base_speed;
    raft_base_speed.key = "raft_base_speed";
    raft_base_speed.title = "Raft Base Speed";
    raft_base_speed.description = "Speed for raft base layer.";
    raft_base_speed.type = "range";
    raft_base_speed.min = 10.0;
    raft_base_speed.max = 50.0;
    raft_base_speed.step = 1.0;
    raft_base_speed.unit = "mm/s";
    raft_base_speed.default_value = 15.0;
    raft_base_speed.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_base_speed);

    SettingField raft_interface_speed;
    raft_interface_speed.key = "raft_interface_speed";
    raft_interface_speed.title = "Raft Interface Speed";
    raft_interface_speed.description = "Speed for raft interface layer.";
    raft_interface_speed.type = "range";
    raft_interface_speed.min = 10.0;
    raft_interface_speed.max = 50.0;
    raft_interface_speed.step = 1.0;
    raft_interface_speed.unit = "mm/s";
    raft_interface_speed.default_value = 20.0;
    raft_interface_speed.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_interface_speed);

    SettingField raft_surface_speed;
    raft_surface_speed.key = "raft_surface_speed";
    raft_surface_speed.title = "Raft Surface Speed";
    raft_surface_speed.description = "Speed for raft surface layer.";
    raft_surface_speed.type = "range";
    raft_surface_speed.min = 10.0;
    raft_surface_speed.max = 50.0;
    raft_surface_speed.step = 1.0;
    raft_surface_speed.unit = "mm/s";
    raft_surface_speed.default_value = 25.0;
    raft_surface_speed.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_surface_speed);

    SettingField raft_base_layer_height;
    raft_base_layer_height.key = "raft_base_layer_height";
    raft_base_layer_height.title = "Raft Base Layer Height";
    raft_base_layer_height.description = "Height of raft base layer.";
    raft_base_layer_height.type = "range";
    raft_base_layer_height.min = 0.2;
    raft_base_layer_height.max = 0.5;
    raft_base_layer_height.step = 0.05;
    raft_base_layer_height.unit = "mm";
    raft_base_layer_height.default_value = 0.3;
    raft_base_layer_height.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_base_layer_height);

    SettingField raft_interface_layer_height;
    raft_interface_layer_height.key = "raft_interface_layer_height";
    raft_interface_layer_height.title = "Raft Interface Layer Height";
    raft_interface_layer_height.description = "Height of raft interface layer.";
    raft_interface_layer_height.type = "range";
    raft_interface_layer_height.min = 0.1;
    raft_interface_layer_height.max = 0.3;
    raft_interface_layer_height.step = 0.05;
    raft_interface_layer_height.unit = "mm";
    raft_interface_layer_height.default_value = 0.2;
    raft_interface_layer_height.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_interface_layer_height);

    SettingField raft_surface_layer_height;
    raft_surface_layer_height.key = "raft_surface_layer_height";
    raft_surface_layer_height.title = "Raft Surface Layer Height";
    raft_surface_layer_height.description = "Height of raft surface layer.";
    raft_surface_layer_height.type = "range";
    raft_surface_layer_height.min = 0.1;
    raft_surface_layer_height.max = 0.3;
    raft_surface_layer_height.step = 0.05;
    raft_surface_layer_height.unit = "mm";
    raft_surface_layer_height.default_value = 0.1;
    raft_surface_layer_height.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_surface_layer_height);

    SettingField raft_expansion;
    raft_expansion.key = "raft_expansion";
    raft_expansion.title = "Raft Expansion";
    raft_expansion.description = "Expansion of raft beyond model.";
    raft_expansion.type = "range";
    raft_expansion.min = 0.0;
    raft_expansion.max = 5.0;
    raft_expansion.step = 0.5;
    raft_expansion.unit = "mm";
    raft_expansion.default_value = 1.5;
    raft_expansion.is_expert = true;
    bed_adhesion_group.fields.push_back(raft_expansion);

    material_tab.groups.push_back(bed_adhesion_group);
    tabs_.push_back(material_tab);
}

void CompleteTabbedSettings::initialize_profile_tab() {
    SettingsTab profile_tab;
    profile_tab.id = "profile";
    profile_tab.title = "Profile";
    profile_tab.icon = "📋";
    profile_tab.order = 7;

    // Printer profile group
    SettingGroup printer_profile_group;
    printer_profile_group.id = "printer_profile_settings";
    printer_profile_group.title = "Printer Profile";
    printer_profile_group.icon = "🖨️";

    // Selected printer profile
    SettingField selected_printer_profile;
    selected_printer_profile.key = "selected_printer_profile";
    selected_printer_profile.title = "Selected Printer Profile";
    selected_printer_profile.description = "Currently selected printer profile.";
    selected_printer_profile.type = "text";
    selected_printer_profile.default_value = std::string("Ender 3 V2");
    printer_profile_group.fields.push_back(selected_printer_profile);

    // Auto sync printer profile
    SettingField auto_sync_printer_profile;
    auto_sync_printer_profile.key = "auto_sync_printer_profile";
    auto_sync_printer_profile.title = "Auto Sync Printer Profile";
    auto_sync_printer_profile.description = "Automatically sync settings with selected printer profile.";
    auto_sync_printer_profile.type = "toggle";
    auto_sync_printer_profile.default_value = true;
    printer_profile_group.fields.push_back(auto_sync_printer_profile);

    profile_tab.groups.push_back(printer_profile_group);

    // Material profile group
    SettingGroup material_profile_group;
    material_profile_group.id = "material_profile_settings";
    material_profile_group.title = "Material Profile";
    material_profile_group.icon = "🧪";

    // Selected material profile
    SettingField selected_material_profile;
    selected_material_profile.key = "selected_material_profile";
    selected_material_profile.title = "Selected Material Profile";
    selected_material_profile.description = "Currently selected material profile.";
    selected_material_profile.type = "text";
    selected_material_profile.default_value = std::string("PLA Standard");
    material_profile_group.fields.push_back(selected_material_profile);

    // Selected material type
    SettingField selected_material_type;
    selected_material_type.key = "selected_material_type";
    selected_material_type.title = "Selected Material Type";
    selected_material_type.description = "Type of material being used.";
    selected_material_type.type = "text";
    selected_material_type.default_value = std::string("PLA");
    material_profile_group.fields.push_back(selected_material_type);

    // Auto sync material profile
    SettingField auto_sync_material_profile;
    auto_sync_material_profile.key = "auto_sync_material_profile";
    auto_sync_material_profile.title = "Auto Sync Material Profile";
    auto_sync_material_profile.description = "Automatically sync settings with selected material profile.";
    auto_sync_material_profile.type = "toggle";
    auto_sync_material_profile.default_value = true;
    material_profile_group.fields.push_back(auto_sync_material_profile);

    profile_tab.groups.push_back(material_profile_group);

    // Advanced profile options group
    SettingGroup advanced_profile_group;
    advanced_profile_group.id = "advanced_profile_settings";
    advanced_profile_group.title = "Advanced Profile Options";
    advanced_profile_group.icon = "⚙️";

    // Enable material shrinkage compensation
    SettingField enable_material_shrinkage_compensation;
    enable_material_shrinkage_compensation.key = "enable_material_shrinkage_compensation";
    enable_material_shrinkage_compensation.title = "Enable Material Shrinkage Compensation";
    enable_material_shrinkage_compensation.description = "Automatically compensate for material shrinkage.";
    enable_material_shrinkage_compensation.type = "toggle";
    enable_material_shrinkage_compensation.default_value = true;
    enable_material_shrinkage_compensation.is_expert = true;
    advanced_profile_group.fields.push_back(enable_material_shrinkage_compensation);

    // Target dimensional accuracy
    SettingField target_dimensional_accuracy;
    target_dimensional_accuracy.key = "target_dimensional_accuracy";
    target_dimensional_accuracy.title = "Target Dimensional Accuracy";
    target_dimensional_accuracy.description = "Target precision for dimensional accuracy.";
    target_dimensional_accuracy.type = "range";
    target_dimensional_accuracy.min = 0.01;
    target_dimensional_accuracy.max = 1.0;
    target_dimensional_accuracy.step = 0.01;
    target_dimensional_accuracy.unit = "mm";
    target_dimensional_accuracy.default_value = 0.1;
    target_dimensional_accuracy.is_expert = true;
    advanced_profile_group.fields.push_back(target_dimensional_accuracy);

    profile_tab.groups.push_back(advanced_profile_group);
    tabs_.push_back(profile_tab);
}

void CompleteTabbedSettings::initialize_presets() {
    // Quality presets
    SettingsPreset draft_quality;
    draft_quality.id = "draft";
    draft_quality.name = "Draft Quality";
    draft_quality.description = "Fast printing with lower quality";
    draft_quality.category = "Quality";
    draft_quality.is_built_in = true;
    draft_quality.values = {
        {"layer_height", 0.3},
        {"infill_density", 0.15},
        {"print_speed", 80.0},
        {"perimeter_count", 2}
    };
    presets_.push_back(draft_quality);

    SettingsPreset normal_quality;
    normal_quality.id = "normal";
    normal_quality.name = "Normal Quality";
    normal_quality.description = "Balanced speed and quality";
    normal_quality.category = "Quality";
    normal_quality.is_built_in = true;
    normal_quality.values = {
        {"layer_height", 0.2},
        {"infill_density", 0.2},
        {"print_speed", 50.0},
        {"perimeter_count", 3}
    };
    presets_.push_back(normal_quality);

    SettingsPreset high_quality;
    high_quality.id = "high";
    high_quality.name = "High Quality";
    high_quality.description = "Slow printing with best quality";
    high_quality.category = "Quality";
    high_quality.is_built_in = true;
    high_quality.values = {
        {"layer_height", 0.1},
        {"infill_density", 0.25},
        {"print_speed", 30.0},
        {"perimeter_count", 4}
    };
    presets_.push_back(high_quality);

    // Material presets
    SettingsPreset pla_material;
    pla_material.id = "pla";
    pla_material.name = "PLA Standard";
    pla_material.description = "Standard PLA settings";
    pla_material.category = "Material";
    pla_material.is_built_in = true;
    pla_material.values = {
        {"nozzle_temperature", 210.0},
        {"bed_temperature", 60.0},
        {"fan_speed", 100.0},
        {"enable_cooling", true}
    };
    presets_.push_back(pla_material);

    SettingsPreset abs_material;
    abs_material.id = "abs";
    abs_material.name = "ABS Standard";
    abs_material.description = "Standard ABS settings";
    abs_material.category = "Material";
    abs_material.is_built_in = true;
    abs_material.values = {
        {"nozzle_temperature", 250.0},
        {"bed_temperature", 100.0},
        {"fan_speed", 30.0},
        {"enable_cooling", false}
    };
    presets_.push_back(abs_material);

    // Strength presets
    SettingsPreset strong_part;
    strong_part.id = "strong";
    strong_part.name = "Strong Part";
    strong_part.description = "Maximum strength settings";
    strong_part.category = "Strength";
    strong_part.is_built_in = true;
    strong_part.values = {
        {"infill_density", 0.4},
        {"perimeter_count", 5},
        {"layer_height", 0.15},
        {"print_speed", 30.0}
    };
    presets_.push_back(strong_part);

    // Speed presets
    SettingsPreset fast_print;
    fast_print.id = "fast";
    fast_print.name = "Fast Print";
    fast_print.description = "Maximum speed settings";
    fast_print.category = "Speed";
    fast_print.is_built_in = true;
    fast_print.values = {
        {"layer_height", 0.3},
        {"print_speed", 100.0},
        {"travel_speed", 200.0},
        {"infill_density", 0.1}
    };
    presets_.push_back(fast_print);
}

SettingsPreset CompleteTabbedSettings::create_preset_from_current(const std::string& name, const std::string& category) {
    SettingsPreset preset;
    preset.id = name;
    preset.name = name;
    preset.description = "Custom preset";
    preset.category = category;
    preset.is_built_in = false;
    preset.values = current_values_;
    return preset;
}

void CompleteTabbedSettings::add_preset(const SettingsPreset& preset) {
    // Remove existing preset with same ID
    auto it = std::remove_if(presets_.begin(), presets_.end(),
                           [&preset](const SettingsPreset& p) { return p.id == preset.id; });
    presets_.erase(it, presets_.end());

    presets_.push_back(preset);
}

void CompleteTabbedSettings::remove_preset(const std::string& preset_id) {
    presets_.erase(
        std::remove_if(presets_.begin(), presets_.end(),
                      [&preset_id](const SettingsPreset& p) { return p.id == preset_id; }),
        presets_.end()
    );
}

std::vector<SettingsPreset> CompleteTabbedSettings::get_presets_for_category(const std::string& category) const {
    std::vector<SettingsPreset> result;
    for (const auto& preset : presets_) {
        if (preset.category == category) {
            result.push_back(preset);
        }
    }
    return result;
}

std::string CompleteTabbedSettings::validate_range(const SettingField& field, const SettingValue& value) {
    if (auto val = std::get_if<double>(&value)) {
        if (*val < field.min || *val > field.max) {
            return fmt::format("Value must be between {} and {}", field.min, field.max);
        }
    } else if (auto val = std::get_if<int>(&value)) {
        if (*val < field.min || *val > field.max) {
            return fmt::format("Value must be between {} and {}", static_cast<int>(field.min), static_cast<int>(field.max));
        }
    }
    return "";
}

std::string CompleteTabbedSettings::validate_dependency(const SettingField& field, const SettingValue& value) {
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check && !field.dependency_check(dep_it->second)) {
                return "This setting is disabled by its dependencies";
            }
        }
    }
    return "";
}

std::string CompleteTabbedSettings::validate_physical_constraints(const SettingField& field, const SettingValue& value) {
    // Comprehensive physical constraint validations

    // Quality and geometry constraints
    if (field.key == "layer_height") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 0.5) {
                return "Layer heights above 0.5mm may cause quality issues";
            }
            if (*val < 0.05) {
                return "Layer heights below 0.05mm may be impractical for most printers";
            }
            // Check against nozzle diameter
            auto nozzle_it = current_values_.find("nozzle_diameter");
            if (nozzle_it != current_values_.end()) {
                if (auto nozzle_val = std::get_if<double>(&nozzle_it->second)) {
                    if (*val > *nozzle_val * 0.8) {
                        return "Layer height should not exceed 80% of nozzle diameter";
                    }
                }
            }
        }
    }

    // Speed constraints
    else if (field.key == "print_speed") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 120.0) {
                return "High speeds may cause quality issues on some printers";
            }
            if (*val < 10.0) {
                return "Very low speeds may cause overheating";
            }
        }
    }

    // Infill constraints
    else if (field.key == "infill_density") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 0.8) {
                return "High infill density may cause overheating and long print times";
            }
            if (*val < 0.05) {
                return "Very low infill density may result in weak parts";
            }
        }
    }

    // Nozzle diameter constraints
    else if (field.key == "nozzle_diameter") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 1.2) {
                return "Nozzle diameters above 1.2mm are uncommon";
            }
            if (*val < 0.1) {
                return "Nozzle diameters below 0.1mm are impractical";
            }
        }
    }

    // Temperature constraints
    else if (field.key == "nozzle_temperature") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 300.0) {
                return "Temperatures above 300°C may damage some hotends";
            }
            if (*val < 150.0) {
                return "Temperatures below 150°C may not melt common filaments";
            }
        }
    }

    // Line width constraints
    else if (field.key == "line_width") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 1.0) {
                return "Line widths above 1.0mm may cause extrusion issues";
            }
            if (*val < 0.1) {
                return "Line widths below 0.1mm may under-extrude";
            }
            // Check against nozzle diameter
            auto nozzle_it = current_values_.find("nozzle_diameter");
            if (nozzle_it != current_values_.end()) {
                if (auto nozzle_val = std::get_if<double>(&nozzle_it->second)) {
                    if (*val < *nozzle_val * 0.8) {
                        return "Line width should not be less than 80% of nozzle diameter";
                    }
                    if (*val > *nozzle_val * 1.5) {
                        return "Line width should not exceed 150% of nozzle diameter";
                    }
                }
            }
        }
    }

    // First layer height constraints
    else if (field.key == "first_layer_height") {
        if (auto val = std::get_if<double>(&value)) {
            auto layer_it = current_values_.find("layer_height");
            if (layer_it != current_values_.end()) {
                if (auto layer_val = std::get_if<double>(&layer_it->second)) {
                    if (*val < *layer_val) {
                        return "First layer height should not be less than regular layer height";
                    }
                    if (*val > *layer_val * 2.0) {
                        return "First layer height should not exceed 2x regular layer height";
                    }
                }
            }
        }
    }

    // Retraction constraints
    else if (field.key == "retraction_distance") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 10.0) {
                return "Retraction distances above 10mm may cause clogs";
            }
            if (*val < 0.0) {
                return "Retraction distance cannot be negative";
            }
        }
    }

    // Retraction speed constraints
    else if (field.key == "retraction_speed") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 100.0) {
                return "Retraction speeds above 100mm/s may cause grinding";
            }
            if (*val < 10.0) {
                return "Retraction speeds below 10mm/s may be ineffective";
            }
        }
    }

    // Speed ratio constraints
    else if (field.key == "outer_perimeter_speed") {
        if (auto val = std::get_if<double>(&value)) {
            auto print_speed_it = current_values_.find("print_speed");
            if (print_speed_it != current_values_.end()) {
                if (auto print_speed_val = std::get_if<double>(&print_speed_it->second)) {
                    if (*val > *print_speed_val) {
                        return "Outer perimeter speed should not exceed print speed";
                    }
                }
            }
        }
    }

    // Fan speed constraints
    else if (field.key == "fan_speed") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 100.0) {
                return "Fan speeds above 100% are not meaningful";
            }
            if (*val < 0.0) {
                return "Fan speed cannot be negative";
            }
        }
    }

    // Perimeter count constraints
    else if (field.key == "perimeter_count") {
        if (auto val = std::get_if<int>(&value)) {
            if (*val > 10) {
                return "Perimeter counts above 10 may cause over-extrusion";
            }
            if (*val < 1) {
                return "At least 1 perimeter is required";
            }
        }
    }

    // Support angle constraints
    else if (field.key == "support_overhang_threshold") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 70.0) {
                return "Support thresholds above 70° may not provide adequate support";
            }
            if (*val < 20.0) {
                return "Support thresholds below 20° may generate excessive supports";
            }
        }
    }

    // Bed temperature constraints
    else if (field.key == "bed_temperature") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 120.0) {
                return "Bed temperatures above 120°C may damage some surfaces";
            }
            if (*val < 0.0) {
                return "Bed temperature cannot be negative";
            }
        }
    }

    // Minimum layer time constraints
    else if (field.key == "min_layer_time") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 120.0) {
                return "Minimum layer times above 120s may be impractical";
            }
            if (*val < 1.0) {
                return "Minimum layer times below 1s may cause overheating";
            }
        }
    }

    // Volumetric flow constraints
    else if (field.key == "volumetric_flow_limit" || field.key == "max_volumetric_speed") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 50.0) {
                return "Volumetric flow rates above 50mm³/s may exceed hotend capabilities";
            }
            if (*val < 1.0) {
                return "Volumetric flow rates below 1mm³/s may be impractical";
            }
        }
    }

    // Acceleration constraints
    else if (field.key.find("acceleration") != std::string::npos) {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 10000.0) {
                return "Acceleration values above 10000mm/s² may cause mechanical stress";
            }
            if (*val < 100.0) {
                return "Acceleration values below 100mm/s² may be impractical";
            }
        }
    }

    // Jerk constraints
    else if (field.key.find("jerk") != std::string::npos) {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 30.0) {
                return "Jerk values above 30mm/s³ may cause mechanical stress";
            }
            if (*val < 0.1) {
                return "Jerk values below 0.1mm/s³ may be impractical";
            }
        }
    }

    return "";
}

bool CompleteTabbedSettings::field_matches_search(const SettingField& field) const {
    std::string search_lower = search_filter_;
    std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);

    std::string title_lower = field.title;
    std::transform(title_lower.begin(), title_lower.end(), title_lower.begin(), ::tolower);

    std::string desc_lower = field.description;
    std::transform(desc_lower.begin(), desc_lower.end(), desc_lower.begin(), ::tolower);

    return title_lower.find(search_lower) != std::string::npos ||
           desc_lower.find(search_lower) != std::string::npos ||
           field.key.find(search_lower) != std::string::npos;
}

// ═══════════════════════════════════════════════════════════════════════════
// SettingsStyles Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool SettingsStyles::styles_initialized_ = false;

void SettingsStyles::apply_settings_style() {
    if (!styles_initialized_) {
        initialize_styles();
        styles_initialized_ = true;
    }

    ImGuiStyle& style = ImGui::GetStyle();

    // Settings-specific colors
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
}

void SettingsStyles::apply_tab_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Tab-specific styling
    style.TabRounding = 4.0f;
    style.TabBorderSize = 1.0f;
    style.TabMinWidthForCloseButton = 0.0f;
}

void SettingsStyles::apply_field_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Field-specific styling
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.FrameRounding = 4.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
}

void SettingsStyles::apply_validation_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Validation-specific styling
    style.Colors[ImGuiCol_Text] = ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
}

ImVec4 SettingsStyles::get_tab_color(bool is_active) {
    if (is_active) {
        return ImVec4(0.4f, 0.8f, 0.4f, 1.0f);
    } else {
        return ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_validation_color(bool is_valid) {
    if (is_valid) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_expert_field_color(bool is_expert, bool is_expert_mode) {
    if (is_expert) {
        if (is_expert_mode) {
            return ImVec4(0.6f, 0.4f, 0.8f, 1.0f);
        } else {
            return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
        }
    } else {
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_dependency_color(bool is_enabled) {
    if (is_enabled) {
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    } else {
        return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    }
}

void SettingsStyles::initialize_styles() {
    // Initialize custom styles here
}

} // namespace settings
} // namespace gui
} // namespace turbo_snail