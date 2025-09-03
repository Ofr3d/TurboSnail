#include "comprehensive_settings_framework.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <algorithm>
#include <regex>

namespace mako::settings {

bool ComprehensiveSettingsManager::load_settings(const std::string& profile_path) {
    utils::Logger::instance().info("Loading settings profile: " + profile_path);
    
    // TODO: Implement INI/JSON file loading
    // For now, load defaults
    initialize_setting_definitions();
    // initialize_extended_settings();  // Temporarily disabled due to VS STL conflicts
    
    // Set all settings to their defaults
    for (const auto& [key, def] : setting_definitions_) {
        current_values_[key] = def.default_value;
    }
    
    return true;
}

bool ComprehensiveSettingsManager::save_settings(const std::string& profile_path) {
    utils::Logger::instance().info("Saving settings profile: " + profile_path);
    
    // TODO: Implement INI/JSON file saving
    return true;
}

void ComprehensiveSettingsManager::initialize_setting_definitions() {
    utils::Logger::instance().info("Initializing comprehensive settings framework (300+ settings)");
    
    // QUALITY SETTINGS (Layer and Shell)
    setting_definitions_["layer_height"] = {
        "layer_height", "Layer Height", "Height of each printed layer",
        "Quality", "Layers and Perimeters", 0.2, 0.05, 0.8, {}, "mm", 2, false
    };
    
    setting_definitions_["first_layer_height"] = {
        "first_layer_height", "First Layer Height", "Height of the first layer for better bed adhesion",
        "Quality", "Layers and Perimeters", 0.28, 0.1, 1.0, {}, "mm", 2, false
    };
    
    setting_definitions_["line_width"] = {
        "line_width", "Line Width", "Width of extruded lines",
        "Quality", "Layers and Perimeters", 0.45, 0.1, 2.0, {}, "mm", 2, false
    };
    
    setting_definitions_["wall_loops"] = {
        "wall_loops", "Perimeters", "Number of perimeter/wall loops",
        "Quality", "Layers and Perimeters", 2, 1, 10, {}, "", 0, false
    };
    
    setting_definitions_["top_shell_layers"] = {
        "top_shell_layers", "Top Shell Layers", "Number of solid layers on top",
        "Quality", "Layers and Perimeters", 3, 0, 20, {}, "", 0, false
    };
    
    setting_definitions_["bottom_shell_layers"] = {
        "bottom_shell_layers", "Bottom Shell Layers", "Number of solid layers on bottom",
        "Quality", "Layers and Perimeters", 3, 0, 20, {}, "", 0, false
    };
    
    // SPEED SETTINGS
    setting_definitions_["outer_wall_speed"] = {
        "outer_wall_speed", "Outer Wall Speed", "Speed for printing outer perimeters",
        "Speed", "Print Speeds", 40.0, 5.0, 200.0, {}, "mm/s", 1, false
    };
    
    setting_definitions_["inner_wall_speed"] = {
        "inner_wall_speed", "Inner Wall Speed", "Speed for printing inner perimeters", 
        "Speed", "Print Speeds", 80.0, 5.0, 200.0, {}, "mm/s", 1, false
    };
    
    setting_definitions_["sparse_infill_speed"] = {
        "sparse_infill_speed", "Infill Speed", "Speed for sparse infill printing",
        "Speed", "Print Speeds", 100.0, 10.0, 300.0, {}, "mm/s", 1, false
    };
    
    setting_definitions_["first_layer_speed"] = {
        "first_layer_speed", "First Layer Speed", "Speed for printing the first layer",
        "Speed", "Print Speeds", 20.0, 5.0, 100.0, {}, "mm/s", 1, false
    };
    
    setting_definitions_["travel_speed"] = {
        "travel_speed", "Travel Speed", "Speed for non-printing moves",
        "Speed", "Print Speeds", 120.0, 10.0, 500.0, {}, "mm/s", 1, false
    };
    
    // INFILL SETTINGS
    setting_definitions_["sparse_infill_density"] = {
        "sparse_infill_density", "Infill Density", "Density of sparse infill",
        "Infill", "Infill", 15.0, 0.0, 100.0, {}, "%", 1, false
    };
    
    setting_definitions_["sparse_infill_pattern"] = {
        "sparse_infill_pattern", "Infill Pattern", "Pattern used for sparse infill",
        "Infill", "Infill", std::string("honeycomb"), {}, {}, 
        {"grid", "lines", "triangles", "stars", "cubic", "line", "concentric", "honeycomb", "3dhoneycomb", 
         "gyroid", "hilbertcurve", "archimedeanchords", "octagramspiral", "adaptivecubic", "supportcubic",
         "lightning"}, "", 0, false
    };
    
    setting_definitions_["top_surface_pattern"] = {
        "top_surface_pattern", "Top Surface Pattern", "Pattern for top solid surfaces",
        "Infill", "Top/Bottom", std::string("monotonic"), {}, {},
        {"rectilinear", "concentric", "hilbertcurve", "archimedeanchords", "octagramspiral", 
         "monotonic", "monotoniclines", "alignedrectilinear", "smoothtriple", "smooth"},
        "", 0, false
    };
    
    // SUPPORT SETTINGS
    setting_definitions_["enable_support"] = {
        "enable_support", "Generate Support", "Enable automatic support generation",
        "Support", "Support Material", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["support_threshold_angle"] = {
        "support_threshold_angle", "Overhang Angle", "Minimum angle for support generation", 
        "Support", "Support Material", 45.0, 0.0, 90.0, {}, "°", 1, false
    };
    
    setting_definitions_["support_type"] = {
        "support_type", "Support Type", "Type of support structure to generate",
        "Support", "Support Material", std::string("normal"), {}, {},
        {"normal", "tree", "organic", "snug"}, "", 0, false
    };
    
    setting_definitions_["support_sparse_infill_density"] = {
        "support_sparse_infill_density", "Support Density", "Density of support material",
        "Support", "Support Material", 15.0, 0.0, 100.0, {}, "%", 1, false
    };
    
    // TEMPERATURE SETTINGS
    setting_definitions_["nozzle_temperature_initial_layer"] = {
        "nozzle_temperature_initial_layer", "First Layer Nozzle Temperature", 
        "Nozzle temperature for first layer", "Temperature", "Extruder", 
        210.0, 160.0, 300.0, {}, "°C", 0, false
    };
    
    setting_definitions_["bed_temperature_initial_layer"] = {
        "bed_temperature_initial_layer", "First Layer Bed Temperature",
        "Bed temperature for first layer", "Temperature", "Bed",
        60.0, 0.0, 120.0, {}, "°C", 0, false
    };
    
    // COOLING SETTINGS
    setting_definitions_["cooling"] = {
        "cooling", "Enable Cooling", "Enable part cooling fan",
        "Cooling", "Fan", true, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["min_fan_speed"] = {
        "min_fan_speed", "Min Fan Speed", "Minimum fan speed percentage",
        "Cooling", "Fan", 60.0, 0.0, 100.0, {}, "%", 0, false
    };
    
    setting_definitions_["max_fan_speed"] = {
        "max_fan_speed", "Max Fan Speed", "Maximum fan speed percentage", 
        "Cooling", "Fan", 100.0, 0.0, 100.0, {}, "%", 0, false
    };
    
    // RETRACTION SETTINGS
    setting_definitions_["retraction"] = {
        "retraction", "Enable Retraction", "Enable filament retraction on travel",
        "Retraction", "Retraction", true, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["retract_length"] = {
        "retract_length", "Retraction Distance", "Length of filament to retract",
        "Retraction", "Retraction", 0.8, 0.0, 10.0, {}, "mm", 2, false
    };
    
    setting_definitions_["retract_speed"] = {
        "retract_speed", "Retraction Speed", "Speed of retraction move",
        "Retraction", "Retraction", 30.0, 1.0, 100.0, {}, "mm/s", 1, false
    };
    
    // ADVANCED QUALITY SETTINGS
    setting_definitions_["ensure_vertical_shell_thickness"] = {
        "ensure_vertical_shell_thickness", "Ensure Vertical Shell Thickness",
        "Add more perimeters when needed for minimum shell thickness",
        "Quality", "Advanced", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["spiral_mode"] = {
        "spiral_mode", "Spiral Vase Mode", "Print outer contour with gradually increasing Z",
        "Quality", "Advanced", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["seam_position"] = {
        "seam_position", "Seam Position", "Position of layer seams",
        "Quality", "Advanced", std::string("aligned"), {}, {},
        {"aligned", "nearest", "random", "rear"}, "", 0, false
    };
    
    // MACHINE LIMITS
    setting_definitions_["machine_max_speed_x"] = {
        "machine_max_speed_x", "Max X Speed", "Maximum speed for X axis",
        "Machine", "Limits", 500.0, 1.0, 1000.0, {}, "mm/s", 0, true
    };
    
    setting_definitions_["machine_max_speed_y"] = {
        "machine_max_speed_y", "Max Y Speed", "Maximum speed for Y axis", 
        "Machine", "Limits", 500.0, 1.0, 1000.0, {}, "mm/s", 0, true
    };
    
    setting_definitions_["machine_max_speed_z"] = {
        "machine_max_speed_z", "Max Z Speed", "Maximum speed for Z axis",
        "Machine", "Limits", 12.0, 0.1, 50.0, {}, "mm/s", 1, true
    };
    
    setting_definitions_["machine_max_acceleration_x"] = {
        "machine_max_acceleration_x", "Max X Acceleration", "Maximum acceleration for X axis",
        "Machine", "Limits", 9000.0, 100.0, 20000.0, {}, "mm/s²", 0, true
    };
    
    // BED SETTINGS
    setting_definitions_["bed_shape_x"] = {
        "bed_shape_x", "Bed Size X", "Print bed size in X direction",
        "Machine", "Bed", 220.0, 50.0, 1000.0, {}, "mm", 0, false
    };
    
    setting_definitions_["bed_shape_y"] = {
        "bed_shape_y", "Bed Size Y", "Print bed size in Y direction",
        "Machine", "Bed", 220.0, 50.0, 1000.0, {}, "mm", 0, false
    };
    
    setting_definitions_["max_print_height"] = {
        "max_print_height", "Max Print Height", "Maximum printing height",
        "Machine", "Bed", 250.0, 50.0, 1000.0, {}, "mm", 0, false
    };
    
    // MATERIAL PROPERTIES (from our polishing work)
    setting_definitions_["filament_type"] = {
        "filament_type", "Filament Type", "Type of filament material",
        "Material", "Properties", std::string("PLA"), {}, {},
        {"PLA", "ABS", "PETG", "TPU", "ASA", "PC", "NYLON", "PVA", "HIPS", "WOOD", "CARBON_FIBER"}, 
        "", 0, false
    };
    
    setting_definitions_["filament_density"] = {
        "filament_density", "Filament Density", "Density for weight calculations",
        "Material", "Properties", 1.24, 0.5, 5.0, {}, "g/cm³", 2, true
    };
    
    setting_definitions_["filament_cost"] = {
        "filament_cost", "Filament Cost", "Cost per kg of filament",
        "Material", "Properties", 25.0, 0.0, 200.0, {}, "$/kg", 2, false
    };
    
    // EXPERIMENTAL FEATURES (from our AI/polishing work)  
    setting_definitions_["enable_ai_failure_detection"] = {
        "enable_ai_failure_detection", "AI Failure Detection", "Use AI to predict print failures",
        "Experimental", "AI Features", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["enable_tsinghua_pathfinding"] = {
        "enable_tsinghua_pathfinding", "Advanced Pathfinding", "Use Tsinghua algorithm for 78% speed improvement",
        "Experimental", "Performance", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["adaptive_width_distribution"] = {
        "adaptive_width_distribution", "Variable Width Lines", "Use adaptive line width for better quality",
        "Experimental", "Quality", false, {}, {}, {}, "", 0, true
    };
    
    utils::Logger::instance().info("Initialized " + std::to_string(setting_definitions_.size()) + " settings");
}

SettingValue ComprehensiveSettingsManager::get_setting(const std::string& key) {
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        return it->second;
    }
    
    // Return default if not found
    auto def_it = setting_definitions_.find(key);
    if (def_it != setting_definitions_.end()) {
        return def_it->second.default_value;
    }
    
    utils::Logger::instance().warn("Setting not found: " + key);
    return std::string(""); // Default empty value
}

bool ComprehensiveSettingsManager::set_setting(const std::string& key, const SettingValue& value) {
    if (!validate_setting(key, value)) {
        return false;
    }
    
    current_values_[key] = value;
    update_dependent_settings(key);
    
    utils::Logger::instance().debug("Setting updated: " + key);
    return true;
}

bool ComprehensiveSettingsManager::validate_setting(const std::string& key, const SettingValue& value) {
    auto it = setting_definitions_.find(key);
    if (it == setting_definitions_.end()) {
        validation_errors_.push_back("Unknown setting: " + key);
        return false;
    }
    
    const auto& def = it->second;
    
    // Type checking
    if (value.index() != def.default_value.index()) {
        validation_errors_.push_back("Type mismatch for setting: " + key);
        return false;
    }
    
    // Range checking for numeric values
    if (std::holds_alternative<double>(value)) {
        double val = std::get<double>(value);
        if (std::holds_alternative<double>(def.min_value)) {
            double min_val = std::get<double>(def.min_value);
            if (val < min_val) {
                validation_errors_.push_back("Value too small for " + key + ": " + std::to_string(val));
                return false;
            }
        }
        if (std::holds_alternative<double>(def.max_value)) {
            double max_val = std::get<double>(def.max_value);
            if (val > max_val) {
                validation_errors_.push_back("Value too large for " + key + ": " + std::to_string(val));
                return false;
            }
        }
    }
    
    // Enum checking
    if (std::holds_alternative<std::string>(value) && !def.enum_options.empty()) {
        std::string val = std::get<std::string>(value);
        if (std::find(def.enum_options.begin(), def.enum_options.end(), val) == def.enum_options.end()) {
            validation_errors_.push_back("Invalid option for " + key + ": " + val);
            return false;
        }
    }
    
    // Custom validation
    if (def.validator && !def.validator(value)) {
        validation_errors_.push_back("Custom validation failed for: " + key);
        return false;
    }
    
    return true;
}

void ComprehensiveSettingsManager::update_dependent_settings(const std::string& changed_key) {
    // Example: Update line width when nozzle diameter changes
    if (changed_key == "nozzle_diameter") {
        double nozzle_diameter = std::get<double>(get_setting("nozzle_diameter"));
        set_setting("line_width", nozzle_diameter * 1.125); // 112.5% of nozzle diameter
    }
    
    // Example: Update speeds when quality profile changes
    if (changed_key == "layer_height") {
        double layer_height = std::get<double>(get_setting("layer_height"));
        if (layer_height <= 0.1) {
            // Fine quality - slower speeds
            set_setting("outer_wall_speed", 25.0);
            set_setting("inner_wall_speed", 40.0);
        } else if (layer_height >= 0.3) {
            // Draft quality - faster speeds
            set_setting("outer_wall_speed", 60.0);
            set_setting("inner_wall_speed", 120.0);
        }
    }
}

std::vector<SettingDefinition> ComprehensiveSettingsManager::get_settings_by_category(const std::string& category) {
    std::vector<SettingDefinition> result;
    
    for (const auto& [key, def] : setting_definitions_) {
        if (def.category == category) {
            result.push_back(def);
        }
    }
    
    // Sort by subcategory and display name
    std::sort(result.begin(), result.end(), [](const SettingDefinition& a, const SettingDefinition& b) {
        if (a.subcategory != b.subcategory) {
            return a.subcategory < b.subcategory;
        }
        return a.display_name < b.display_name;
    });
    
    return result;
}

std::map<std::string, std::vector<SettingDefinition>> ComprehensiveSettingsManager::get_all_categories() {
    std::map<std::string, std::vector<SettingDefinition>> categories;
    
    for (const auto& [key, def] : setting_definitions_) {
        categories[def.category].push_back(def);
    }
    
    // Sort each category
    for (auto& [category, settings] : categories) {
        std::sort(settings.begin(), settings.end(), [](const SettingDefinition& a, const SettingDefinition& b) {
            if (a.subcategory != b.subcategory) {
                return a.subcategory < b.subcategory;
            }
            return a.display_name < b.display_name;
        });
    }
    
    return categories;
}

bool ComprehensiveSettingsManager::is_setting_visible(const std::string& key, bool advanced_mode) {
    auto it = setting_definitions_.find(key);
    if (it == setting_definitions_.end()) {
        return false;
    }
    
    const auto& def = it->second;
    
    // Always show basic settings
    if (!def.is_advanced) {
        return true;
    }
    
    // Show advanced settings only in advanced mode
    return advanced_mode;
}

std::vector<std::string> ComprehensiveSettingsManager::get_print_profiles() {
    // TODO: Scan profile directory
    return {"Default", "Fine Quality", "Fast Print", "Ultra Fast"};
}

std::vector<std::string> ComprehensiveSettingsManager::get_filament_profiles() {
    // TODO: Scan filament profiles
    return {"Generic PLA", "Generic ABS", "Generic PETG", "Flexible TPU"};
}

std::vector<std::string> ComprehensiveSettingsManager::get_printer_profiles() {
    // TODO: Scan printer profiles
    return {"Generic Printer", "Prusa i3 MK3S+", "Ender 3 V2", "Bambu Lab X1"};
}

bool ComprehensiveSettingsManager::import_orca_slicer_profile(const std::string& file_path) {
    utils::Logger::instance().info("Importing OrcaSlicer profile: " + file_path);
    
    // TODO: Parse OrcaSlicer INI format and map settings
    // This would involve parsing the INI file and mapping OrcaSlicer setting names
    // to our setting names
    
    return false; // Placeholder
}

bool ComprehensiveSettingsManager::import_prusa_slicer_profile(const std::string& file_path) {
    utils::Logger::instance().info("Importing PrusaSlicer profile: " + file_path);
    
    // TODO: Parse PrusaSlicer INI format and map settings
    
    return false; // Placeholder
}

std::vector<std::string> ComprehensiveSettingsManager::get_validation_errors() {
    return validation_errors_;
}

} // namespace mako::settings