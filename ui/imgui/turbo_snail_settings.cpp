/**
 * @file turbo_snail_settings.cpp
 * @brief Implementation of TurboSnail-style settings system
 */

#include "turbo_snail_settings.hpp"
#include "../../utils/logging.hpp"
#include <imgui.h>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

// ================================================================
// SCHEMA DEFINITION - Complete TurboSnail Settings Specification
// ================================================================

std::vector<SettingsTab> TurboSnailSettingsSchema::get_schema() {
    return create_schema();
}

std::vector<SettingsTab> TurboSnailSettingsSchema::create_schema() {
    std::vector<SettingsTab> tabs;

    // QUALITY TAB
    SettingsTab quality_tab;
    quality_tab.id = "quality";
    quality_tab.title = "Quality";

    SettingGroup quality_core;
    quality_core.id = "quality-core";
    quality_core.title = "Core";
    quality_core.fields = {
        {
            "layer_height", "Layer height", "range",
            0.06, 0.56, 0.01, "mm", 0.2
        },
        {
            "first_layer_height", "First layer height", "range",
            0.05, 0.4, 0.01, "mm", 0.2
        },
        {
            "line_width", "Line width (default)", "range",
            0.1, 1.0, 0.01, "mm", 0.42
        },
        {
            "resolution", "Resolution", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown)
            {"0.006", "0.008", "0.01", "0.012", "0.015", "0.02"},  // options
            std::string("0.012")  // default_value
        },
        {
            "arc_fitting", "Arc fitting", "toggle",
            0.0, 100.0, 1.0, "",  // Range fields (unused for toggle)
            {},  // Empty options
            true  // default_value
        },
        {
            "seam_position", "Seam position", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown)
            {"aligned", "nearest", "random", "back", "aligned back"},  // options
            std::string("aligned")  // default_value
        },
        {
            "seam_gap", "Seam gap", "range",
            0, 100, 1, "%", 10
        },
        {
            "scarf_joint", "Scarf joint", "toggle",
            true
        },
        {
            "scarf_joint_angle", "Scarf angle", "range",
            0, 180, 1, "deg", 155
        },
        {
            "elephant_foot_compensation", "Elephant foot compensation", "range",
            -0.5, 0.5, 0.01, "mm", 0.0
        },
        {
            "elephant_foot_layers", "Elephant foot layers", "range",
            0, 10, 1, "", 1
        },
        {
            "xy_hole_compensation", "X-Y hole compensation", "range",
            -0.5, 0.5, 0.01, "mm", 0.0
        },
        {
            "xy_contour_compensation", "X-Y contour compensation", "range",
            -0.5, 0.5, 0.01, "mm", 0.0
        },
        {
            "detect_overhang_walls", "Detect overhang walls", "toggle",
            true
        },
        {
            "top_bottom_solid_overlap", "Top/Bottom solid overlap", "range",
            0, 100, 1, "%", 25
        },
        {
            "only_one_wall_on_top", "Only one wall on top surfaces", "toggle",
            true
        }
    };
    quality_tab.groups.push_back(quality_core);

    // STRENGTH TAB
    SettingsTab strength_tab;
    strength_tab.id = "strength";
    strength_tab.title = "Strength";

    SettingGroup strength_core;
    strength_core.id = "strength-core";
    strength_core.title = "Core";
    strength_core.fields = {
        {
            "wall_loops", "Wall loops", "range",
            1, 10, 1, "", 2
        },
        {
            "wall_loop_direction", "Wall loop direction", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"auto", "inner to outer", "outer to inner"},
            std::string("auto")
        },
        {
            "top_shell_layers", "Top shell layers", "range",
            1, 10, 1, "", 5
        },
        {
            "bottom_shell_layers", "Bottom shell layers", "range",
            1, 10, 1, "", 3
        },
        {
            "top_density", "Top density", "range",
            0, 100, 1, "%", 100
        },
        {
            "bottom_density", "Bottom density", "range",
            0, 100, 1, "%", 100
        },
        {
            "top_pattern", "Top pattern", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"monotonic", "monotonic line", "align", "hilbert curve", "archimedean chords"},
            std::string("monotonic")
        },
        {
            "bottom_pattern", "Bottom pattern", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"monotonic", "monotonic line", "align", "hilbert curve", "archimedean chords"},
            std::string("monotonic")
        },
        {
            "sparse_infill_density", "Sparse infill density", "range",
            0, 100, 1, "%", 15
        },
        {
            "sparse_infill_pattern", "Sparse infill pattern", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"crosshatch", "grid", "lines", "rectilinear", "triangles", "honeycomb",
                       "cubic", "gyroid", "3d infill", "concentric", "zig-zag"},
            std::string("crosshatch")
        },
        {
            "sparse_infill_direction", "Sparse infill direction", "range",
            -90, 90, 1, "deg", 45
        },
        {
            "fill_multiline", "Fill multiline", "range",
            1, 10, 1, "", 1
        },
        {
            "sparse_anchor_length", "Sparse anchor length (max)", "range",
            0, 100, 1, "mm", 20
        },
        {
            "sparse_anchor_multiplier", "Sparse anchor multiplier", "range",
            0, 1000, 10, "%", 400
        },
        {
            "internal_solid_infill_pattern", "Internal solid infill pattern", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"monotonic", "monotonic line", "align", "hilbert curve", "archimedean chords"},
            std::string("monotonic")
        },
        {
            "solid_infill_direction", "Solid infill direction", "range",
            -90, 90, 1, "deg", 45
        },
        {
            "ensure_vertical_shell_thickness", "Ensure vertical shell thickness", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"none", "critical", "all"},
            std::string("all")
        },
        {
            "wall_generator", "Wall generator", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"classic", "arachne"},
            std::string("classic")
        }
    };
    strength_tab.groups.push_back(strength_core);

    // SUPPORTS TAB
    SettingsTab supports_tab;
    supports_tab.id = "supports";
    supports_tab.title = "Supports";

    SettingGroup supports_core;
    supports_core.id = "supports-core";
    supports_core.title = "Core";
    supports_core.fields = {
        {
            "enable_support", "Enable support", "toggle",
            false
        },
        {
            "support_type", "Support type", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"normal(auto)", "tree(organic)", "supports everywhere", "for support enforcers only"},
            std::string("normal(auto)")
        },
        {
            "support_style", "Support style", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"default", "grid", "lines", "zig-zag", "cross", "concentric", "snug"},
            std::string("default")
        },
        {
            "threshold_angle", "Threshold angle", "range",
            0, 90, 1, "deg", 30
        },
        {
            "threshold_overlap", "Threshold overlap", "range",
            0, 100, 1, "%", 50
        },
        {
            "on_build_plate_only", "On build plate only", "toggle",
            false
        },
        {
            "remove_small_overhangs", "Remove small overhangs", "toggle",
            true
        },
        {
            "raft_layers", "Raft layers", "range",
            0, 10, 1, "", 0
        },
        {
            "first_layer_density", "First layer density", "range",
            0, 100, 1, "%", 90
        },
        {
            "first_layer_expansion", "First layer expansion", "range",
            0, 20, 0.1, "mm", 2.0
        },
        {
            "support_object_xy_distance", "Support/object XY distance", "range",
            0.1, 1.0, 0.01, "mm", 0.35
        },
        {
            "support_object_first_layer_gap", "Support/object first layer gap", "range",
            0, 1.0, 0.01, "mm", 0.2
        },
        {
            "support_top_z_distance", "Top Z distance", "range",
            0, 0.5, 0.01, "mm", 0.2
        },
        {
            "support_bottom_z_distance", "Bottom Z distance", "range",
            0, 0.5, 0.01, "mm", 0.2
        },
        {
            "support_density", "Support density", "range",
            5, 50, 1, "%", 15
        },
        {
            "support_line_width", "Support line width", "range",
            0.2, 1.0, 0.01, "mm", 0.42
        },
        {
            "interface_layers_top", "Interface layers (top)", "range",
            0, 10, 1, "", 2
        },
        {
            "interface_layers_bottom", "Interface layers (bottom)", "range",
            0, 10, 1, "", 2
        },
        {
            "interface_pattern", "Interface pattern", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"auto", "rectilinear", "concentric"},
            std::string("auto")
        },
        {
            "interface_spacing", "Interface spacing", "range",
            0.2, 2.0, 0.1, "mm", 0.5
        },
        {
            "tree_branch_angle", "Tree branch angle", "range",
            10, 90, 1, "deg", 45,
            {}  // visible_if placeholder,{"support_type", std::string("tree(organic)")}}
        },
        {
            "tree_branch_diameter", "Tree branch diameter", "range",
            1, 10, 0.1, "mm", 2.0,
            {}  // visible_if placeholder,{"support_type", std::string("tree(organic)")}}
        },
        {
            "tree_wall_count", "Tree wall count", "range",
            0, 5, 1, "", 0,
            {}  // visible_if placeholder,{"support_type", std::string("tree(organic)")}}
        }
    };
    supports_tab.groups.push_back(supports_core);

    // MATERIAL TAB
    SettingsTab material_tab;
    material_tab.id = "material";
    material_tab.title = "Material";

    SettingGroup material_core;
    material_core.id = "material-core";
    material_core.title = "Core";
    material_core.fields = {
        {
            "material_type", "Material type", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {
                "PLA", "TPU", "PLA-CF", "PLA-AERO", "PVA", "BVOH", "SBS",
                "ABS", "ASA", "PC", "PA", "PA-CF", "PA-GF", "PA6-CF", "PET-CF", "PPS", "PPS-CF", "PPA-CF", "PPA-GF", "ABS-GF", "ASA-Aero",
                "HIPS", "PETG", "PE", "PP", "EVA", "PE-CF", "PP-CF", "PP-GF", "PHA"
            },
            std::string("PLA")
        },
        {
            "nozzle_temperature", "Nozzle temperature", "range",
            150, 350, 1, "°C", 220
        },
        {
            "bed_temperature", "Bed temperature", "range",
            0, 120, 1, "°C", 55
        },
        {
            "initial_layer_nozzle_temp", "Initial layer nozzle temp", "range",
            150, 350, 1, "°C", 220
        },
        {
            "initial_layer_bed_temp", "Initial layer bed temp", "range",
            0, 120, 1, "°C", 55
        },
        {
            "filament_diameter", "Filament diameter", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"1.75mm", "2.85mm", "3.00mm"},
            std::string("1.75mm")
        },
        {
            "flow_rate", "Flow rate", "range",
            80, 120, 1, "%", 98
        },
        {
            "cooling", "Cooling", "toggle",
            true
        },
        {
            "min_fan_speed", "Min fan speed", "range",
            0, 100, 1, "%", 100,
            {}  // visible_if placeholder,{"cooling", true}}
        },
        {
            "max_fan_speed", "Max fan speed", "range",
            0, 100, 1, "%", 100,
            {}  // visible_if placeholder,{"cooling", true}}
        },
        {
            "overhang_fan_threshold", "Overhang fan threshold", "range",
            0, 100, 1, "%", 50,
            {}  // visible_if placeholder,{"cooling", true}}
        },
        {
            "min_layer_time", "Minimum layer time", "range",
            0, 60, 1, "s", 4
        },
        {
            "shrinkage", "Shrinkage", "range",
            -5, 5, 0.1, "%", 0.0
        },
        {
            "density", "Density", "range",
            0.5, 2.0, 0.01, "g/cm³", 1.24
        },
        {
            "cost", "Cost", "range",
            0, 200, 1, "$/kg", 25.0
        }
    };
    material_tab.groups.push_back(material_core);

    // SPEED TAB
    SettingsTab speed_tab;
    speed_tab.id = "speed";
    speed_tab.title = "Speed";

    SettingGroup speed_core;
    speed_core.id = "speed-core";
    speed_core.title = "Core";
    speed_core.fields = {
        {
            "outer_wall_speed", "Outer wall", "range",
            10, 150, 1, "mm/s", 120
        },
        {
            "inner_wall_speed", "Inner wall", "range",
            10, 200, 1, "mm/s", 40
        },
        {
            "infill_speed", "Infill", "range",
            20, 200, 1, "mm/s", 50
        },
        {
            "top_bottom_skin_speed", "Top/Bottom skin", "range",
            10, 100, 1, "mm/s", 30
        },
        {
            "support_material_speed", "Support material", "range",
            10, 100, 1, "mm/s", 40
        },
        {
            "first_layer_speed", "First layer", "range",
            5, 50, 1, "mm/s", 20
        },
        {
            "travel_speed", "Travel", "range",
            50, 500, 1, "mm/s", 400
        },
        {
            "small_perimeter_speed", "Small perimeter", "range",
            10, 100, 1, "mm/s", 25
        }
    };
    speed_tab.groups.push_back(speed_core);

    // MACHINE TAB
    SettingsTab machine_tab;
    machine_tab.id = "machine";
    machine_tab.title = "Machine";

    SettingGroup machine_core;
    machine_core.id = "machine-core";
    machine_core.title = "Core";
    machine_core.fields = {
        {
            "nozzle_diameter", "Nozzle diameter", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"0.2mm", "0.25mm", "0.3mm", "0.4mm", "0.5mm", "0.6mm", "0.8mm", "1.0mm", "1.2mm"},
            std::string("0.4mm")
        },
        {
            "nozzle_type", "Nozzle type", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"brass", "stainless_steel", "hardened_steel"},
            std::string("brass")
        },
        {
            "extruder_offset_x", "Extruder offset X", "range",
            -100, 100, 0.1, "mm", 0.0
        },
        {
            "extruder_offset_y", "Extruder offset Y", "range",
            -100, 100, 0.1, "mm", 0.0
        },
        {
            "machine_max_velocity_xy", "Max velocity XY", "range",
            100, 1000, 10, "mm/s", 500
        },
        {
            "machine_max_acceleration_xy", "Max acceleration XY", "range",
            1000, 50000, 100, "mm/s²", 10000
        },
        {
            "machine_max_jerk_xy", "Max jerk XY", "range",
            1, 50, 0.5, "mm/s³", 10
        },
        {
            "gcode_flavor", "G-code flavor", "dropdown",
            0.0, 100.0, 1.0, "", 0.0,  // Range fields (unused for dropdown/toggle)
            {"Marlin", "RepRap", "Teacup", "Makerware", "Sailfish", "Mach3", "UltiGCode", "Smoothie", "Repetier", "Grbl"},
            std::string("Marlin")
        },
        {
            "use_relative_e_distances", "Use relative E distances", "toggle",
            false
        }
    };
    machine_tab.groups.push_back(machine_core);

    tabs.push_back(quality_tab);
    tabs.push_back(strength_tab);
    tabs.push_back(supports_tab);
    tabs.push_back(material_tab);
    tabs.push_back(speed_tab);
    tabs.push_back(machine_tab);

    return tabs;
}

// ================================================================
// SETTINGS STATE MANAGEMENT
// ================================================================

SettingsStateManager::SettingsStateManager() {
    // Initialize with default values from schema
    auto schema = TurboSnailSettingsSchema::get_schema();
    for (const auto& tab : schema) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                current_state_[field.key] = field.default_value;
            }
        }
    }
    save_to_history();
}

void SettingsStateManager::set_value(const std::string& key, const SettingValue& value) {
    save_to_history();
    current_state_[key] = value;
    redo_stack_.clear(); // Clear redo stack on new change
}

SettingValue SettingsStateManager::get_value(const std::string& key) const {
    auto it = current_state_.find(key);
    if (it != current_state_.end()) {
        return it->second;
    }
    return SettingValue(); // Return default-constructed value
}

SettingValue SettingsStateManager::get_value(const std::string& key, const SettingValue& default_val) const {
    auto it = current_state_.find(key);
    if (it != current_state_.end()) {
        return it->second;
    }
    return default_val;
}

void SettingsStateManager::undo() {
    if (!undo_stack_.empty()) {
        redo_stack_.push_back(current_state_);
        current_state_ = undo_stack_.back();
        undo_stack_.pop_back();
    }
}

void SettingsStateManager::redo() {
    if (!redo_stack_.empty()) {
        undo_stack_.push_back(current_state_);
        current_state_ = redo_stack_.back();
        redo_stack_.pop_back();
    }
}

void SettingsStateManager::push_state(const std::map<std::string, SettingValue>& state) {
    save_to_history();
    current_state_ = state;
    redo_stack_.clear();
}

void SettingsStateManager::save_to_history() {
    undo_stack_.push_back(current_state_);
    if (undo_stack_.size() > max_history_size_) {
        undo_stack_.pop_front();
    }
}

std::vector<std::string> SettingsStateManager::validate_all() const {
    std::vector<std::string> warnings;
    auto schema = TurboSnailSettingsSchema::get_schema();

    for (const auto& tab : schema) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                auto field_warnings = validate_field(field.key);
                warnings.insert(warnings.end(), field_warnings.begin(), field_warnings.end());
            }
        }
    }

    return warnings;
}

std::vector<std::string> SettingsStateManager::validate_field(const std::string& key) const {
    std::vector<std::string> warnings;
    auto schema = TurboSnailSettingsSchema::get_schema();

    // Find the field definition
    const SettingField* field = nullptr;
    for (const auto& tab : schema) {
        for (const auto& group : tab.groups) {
            auto it = std::find_if(group.fields.begin(), group.fields.end(),
                [&key](const SettingField& f) { return f.key == key; });
            if (it != group.fields.end()) {
                field = &(*it);
                break;
            }
        }
        if (field) break;
    }

    if (!field) return warnings;

    SettingValue value = get_value(key);

    // Run field-specific validator
    if (field->validator) {
        auto field_warnings = field->validator(value);
        warnings.insert(warnings.end(), field_warnings.begin(), field_warnings.end());
    }

    // Material-specific validation
    if (key == "nozzle_temperature") {
        std::string material = setting_utils::value_to_string(get_value("material_type"));
        double temp = setting_utils::value_to_double(value);
        auto material_warnings = MaterialValidator::validate_material_settings(material, temp,
            setting_utils::value_to_double(get_value("bed_temperature")));
        warnings.insert(warnings.end(), material_warnings.begin(), material_warnings.end());
    }

    // Layer height vs nozzle diameter validation
    if (key == "layer_height") {
        double layer_height = setting_utils::value_to_double(value);
        std::string nozzle_str = setting_utils::value_to_string(get_value("nozzle_diameter"));
        double nozzle_diameter = setting_utils::value_to_double(SettingValue(nozzle_str.substr(0, nozzle_str.length() - 2)));
        auto machine_warnings = MachineValidator::validate_layer_height_vs_nozzle(layer_height, nozzle_diameter);
        warnings.insert(warnings.end(), machine_warnings.begin(), machine_warnings.end());
    }

    return warnings;
}

// ================================================================
// MATERIAL VALIDATOR IMPLEMENTATION
// ================================================================

const std::map<std::string, MaterialValidator::MaterialRange> MaterialValidator::material_ranges_ = {
    {"PLA", {190, 240, 220, false, true}},
    {"ABS", {220, 280, 250, true, true}},
    {"PETG", {220, 260, 240, false, true}},
    {"TPU", {210, 240, 220, false, false}},
    {"PLA-CF", {200, 250, 230, false, true}},
    {"PA-CF", {280, 320, 300, true, true}},
    {"PC", {290, 330, 310, true, true}},
    {"HIPS", {210, 250, 230, true, true}}
};

MaterialValidator::MaterialRange MaterialValidator::get_material_range(const std::string& material) {
    auto it = material_ranges_.find(material);
    if (it != material_ranges_.end()) {
        return it->second;
    }
    return {190, 240, 220, false, true}; // Default PLA-like
}

std::vector<std::string> MaterialValidator::validate_material_settings(
    const std::string& material, double nozzle_temp, double bed_temp) {

    std::vector<std::string> warnings;
    auto range = get_material_range(material);

    if (nozzle_temp < range.min_temp || nozzle_temp > range.max_temp) {
        warnings.push_back("Nozzle temperature for " + material + " should be between " +
                          std::to_string(range.min_temp) + " and " + std::to_string(range.max_temp) + "°C");
    }

    if (range.requires_heated_bed && bed_temp < 40) {
        warnings.push_back(material + " requires heated bed temperature above 40°C");
    }

    return warnings;
}

// ================================================================
// MACHINE VALIDATOR IMPLEMENTATION
// ================================================================

std::vector<std::string> MachineValidator::validate_layer_height_vs_nozzle(
    double layer_height, double nozzle_diameter) {

    std::vector<std::string> warnings;
    double max_layer_height = nozzle_diameter * 0.5;

    if (layer_height > max_layer_height + 0.001) {
        warnings.push_back("Layer height must be <= 50% of nozzle diameter (" +
                           setting_utils::format_value(max_layer_height, "mm") + ")");
    }

    return warnings;
}

std::vector<std::string> MachineValidator::validate_print_speeds(
    double outer_wall_speed, double inner_wall_speed, double travel_speed) {

    std::vector<std::string> warnings;

    if (inner_wall_speed > outer_wall_speed * 2.0) {
        warnings.push_back("Inner wall speed is much faster than outer wall speed - may affect quality");
    }

    if (travel_speed < outer_wall_speed * 2.0) {
        warnings.push_back("Travel speed should be significantly faster than print speeds");
    }

    return warnings;
}

std::vector<std::string> MachineValidator::validate_temperature_limits(
    double nozzle_temp, double bed_temp, const std::string& material) {

    std::vector<std::string> warnings;

    if (nozzle_temp > 350) {
        warnings.push_back("Nozzle temperature exceeds safe limits (>350°C)");
    }

    if (bed_temp > 120) {
        warnings.push_back("Bed temperature exceeds typical limits (>120°C)");
    }

    return warnings;
}

// ================================================================
// UTILITY FUNCTIONS
// ================================================================

namespace setting_utils {

std::string value_to_string(const SettingValue& value) {
    return std::visit([](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg ? "true" : "false";
        } else if constexpr (std::is_same_v<T, int>) {
            return std::to_string(arg);
        } else if constexpr (std::is_same_v<T, double>) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2) << arg;
            return oss.str();
        } else if constexpr (std::is_same_v<T, std::string>) {
            return arg;
        }
        return "";
    }, value);
}

SettingValue string_to_value(const std::string& str, const std::string& type) {
    if (type == "toggle") {
        return str == "true" || str == "1";
    } else if (type == "range" || type == "text") {
        // Try double first, then int
        try {
            size_t pos;
            double dval = std::stod(str, &pos);
            if (pos == str.length()) {
                return dval;
            }
        } catch (...) {}
        try {
            size_t pos;
            int ival = std::stoi(str, &pos);
            if (pos == str.length()) {
                return ival;
            }
        } catch (...) {}
    }
    return str;
}

double value_to_double(const SettingValue& value) {
    return std::visit([](auto&& arg) -> double {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg ? 1.0 : 0.0;
        } else if constexpr (std::is_same_v<T, int>) {
            return static_cast<double>(arg);
        } else if constexpr (std::is_same_v<T, double>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::string>) {
            try { return std::stod(arg); } catch (...) { return 0.0; }
        }
        return 0.0;
    }, value);
}

int value_to_int(const SettingValue& value) {
    return static_cast<int>(value_to_double(value));
}

bool value_to_bool(const SettingValue& value) {
    return std::visit([](auto&& arg) -> bool {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg;
        } else if constexpr (std::is_same_v<T, int>) {
            return arg != 0;
        } else if constexpr (std::is_same_v<T, double>) {
            return arg != 0.0;
        } else if constexpr (std::is_same_v<T, std::string>) {
            return arg == "true" || arg == "1";
        }
        return false;
    }, value);
}

std::string format_value(const SettingValue& value, const std::string& unit) {
    std::string result = value_to_string(value);
    if (!unit.empty()) {
        result += " " + unit;
    }
    return result;
}

std::string format_range(double min, double max, const std::string& unit) {
    return "(" + std::to_string(min) + "-" + std::to_string(max) + " " + unit + ")";
}

} // namespace setting_utils

// ================================================================
// CONFIG INTEGRATION IMPLEMENTATION
// ================================================================

void ConfigIntegration::to_print_config(const SettingsStateManager& turbo_snail_state,
                                       turbo_snail::config::PrintConfig& config) {
    // Convert TurboSnail settings to PrintConfig
    // This is a simplified implementation - in production this would be more comprehensive

    // Basic settings
    config.layer_height = setting_utils::value_to_double(turbo_snail_state.get_value("layer_height"));
    config.nozzle_temperature = setting_utils::value_to_double(turbo_snail_state.get_value("nozzle_temperature"));
    config.bed_temperature = setting_utils::value_to_double(turbo_snail_state.get_value("bed_temperature"));
    config.infill_density = setting_utils::value_to_double(turbo_snail_state.get_value("sparse_infill_density")) / 100.0;
    config.print_speed = setting_utils::value_to_double(turbo_snail_state.get_value("outer_wall_speed"));

    // Perimeter settings
    config.perimeter_count = setting_utils::value_to_int(turbo_snail_state.get_value("wall_loops"));
    config.line_width = setting_utils::value_to_double(turbo_snail_state.get_value("line_width"));

    // Support settings
    config.enable_support = setting_utils::value_to_bool(turbo_snail_state.get_value("enable_support"));

    // Material and printer profiles
    auto material_value = turbo_snail_state.get_value("material_preset");
    if (std::holds_alternative<std::string>(material_value)) {
        config.selected_material_profile = std::get<std::string>(material_value);
    }

    auto printer_value = turbo_snail_state.get_value("printer_preset");
    if (std::holds_alternative<std::string>(printer_value)) {
        config.selected_printer_profile = std::get<std::string>(printer_value);
    }
}

void ConfigIntegration::from_print_config(const turbo_snail::config::PrintConfig& config,
                                         SettingsStateManager& turbo_snail_state) {
    // Convert PrintConfig to TurboSnail settings
    // This syncs the existing config with the new settings system

    // Basic settings
    turbo_snail_state.set_value("layer_height", config.layer_height);
    turbo_snail_state.set_value("nozzle_temperature", config.nozzle_temperature);
    turbo_snail_state.set_value("bed_temperature", config.bed_temperature);
    turbo_snail_state.set_value("sparse_infill_density", config.infill_density * 100.0);
    turbo_snail_state.set_value("outer_wall_speed", config.print_speed);

    // Perimeter settings
    turbo_snail_state.set_value("wall_loops", config.perimeter_count);
    turbo_snail_state.set_value("line_width", config.line_width);

    // Support settings
    turbo_snail_state.set_value("enable_support", config.enable_support);

    // Material and printer profiles
    turbo_snail_state.set_value("material_preset", config.selected_material_profile);
    turbo_snail_state.set_value("printer_preset", config.selected_printer_profile);
}

void ConfigIntegration::sync_quality_preset(const std::string& preset_name,
                                          SettingsStateManager& turbo_snail_state) {
    // Sync quality preset settings
    if (preset_name == "0.04mm Ultra Fine") {
        turbo_snail_state.set_value("layer_height", 0.04);
        turbo_snail_state.set_value("outer_wall_speed", 25.0);
        turbo_snail_state.set_value("sparse_infill_density", 15.0);
    } else if (preset_name == "0.08mm Fine") {
        turbo_snail_state.set_value("layer_height", 0.08);
        turbo_snail_state.set_value("outer_wall_speed", 40.0);
        turbo_snail_state.set_value("sparse_infill_density", 20.0);
    } else if (preset_name == "0.12mm Standard") {
        turbo_snail_state.set_value("layer_height", 0.12);
        turbo_snail_state.set_value("outer_wall_speed", 50.0);
        turbo_snail_state.set_value("sparse_infill_density", 25.0);
    } else if (preset_name == "0.16mm Draft") {
        turbo_snail_state.set_value("layer_height", 0.16);
        turbo_snail_state.set_value("outer_wall_speed", 80.0);
        turbo_snail_state.set_value("sparse_infill_density", 30.0);
    } else if (preset_name == "0.20mm Fast") {
        turbo_snail_state.set_value("layer_height", 0.20);
        turbo_snail_state.set_value("outer_wall_speed", 100.0);
        turbo_snail_state.set_value("sparse_infill_density", 40.0);
    }
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail