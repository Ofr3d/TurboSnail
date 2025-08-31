#include "machine_presets.hpp"
#include "../utilities/logging.hpp"
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>

namespace mako {
namespace presets {

MachinePresets::MachinePresets() {
    // Constructor implementation
}

bool MachinePresets::initialize() {
    try {
        // Load built-in presets for common printers
        load_builtin_presets();
        
        // Initialize preset templates
        preset_templates_["basic_start"] = MachinePresetTemplates::get_basic_start_template();
        preset_templates_["basic_end"] = MachinePresetTemplates::get_basic_end_template();
        preset_templates_["tool_change"] = MachinePresetTemplates::get_tool_change_template();
        preset_templates_["filament_change"] = MachinePresetTemplates::get_filament_change_template();
        preset_templates_["bed_leveling"] = MachinePresetTemplates::get_bed_leveling_template();
        
        auto pause_resume_templates = MachinePresetTemplates::get_pause_resume_templates();
        preset_templates_["pause"] = pause_resume_templates.first;
        preset_templates_["resume"] = pause_resume_templates.second;
        
        preset_templates_["emergency_stop"] = MachinePresetTemplates::get_emergency_stop_template();
        
        LOG_INFO("MachinePresets initialized with {} presets and {} templates", 
                 presets_.size(), preset_templates_.size());
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize MachinePresets: {}", e.what());
        return false;
    }
}

std::string MachinePresets::create_preset(const std::string& name, 
                                         PresetType type,
                                         const std::vector<std::string>& gcode_sequence) {
    std::string preset_id = generate_preset_id(name, type);
    
    MachinePreset preset;
    preset.preset_id = preset_id;
    preset.name = name;
    preset.type = type;
    preset.gcode_sequence = gcode_sequence;
    
    // Convert vector to single string
    std::stringstream ss;
    for (const auto& line : gcode_sequence) {
        ss << line << "\n";
    }
    preset.raw_gcode = ss.str();
    
    preset.is_builtin = false;
    preset.created_at = std::chrono::system_clock::now();
    preset.modified_at = preset.created_at;
    preset.usage_count = 0;
    preset.user_rating = 0.0;
    
    if (validate_preset(preset)) {
        presets_[preset_id] = preset;
        LOG_INFO("Created machine preset: {} ({})", name, preset_id);
        return preset_id;
    }
    
    return "";
}

bool MachinePresets::update_preset(const std::string& preset_id, const MachinePreset& updated_preset) {
    auto it = presets_.find(preset_id);
    if (it == presets_.end()) {
        LOG_ERROR("Preset not found: {}", preset_id);
        return false;
    }
    
    if (validate_preset(updated_preset)) {
        MachinePreset& preset = it->second;
        preset.name = updated_preset.name;
        preset.description = updated_preset.description;
        preset.gcode_sequence = updated_preset.gcode_sequence;
        preset.raw_gcode = updated_preset.raw_gcode;
        preset.parameters = updated_preset.parameters;
        preset.usage_notes = updated_preset.usage_notes;
        preset.modified_at = std::chrono::system_clock::now();
        
        LOG_INFO("Updated machine preset: {}", preset_id);
        return true;
    }
    
    return false;
}

MachinePresets::MachinePreset MachinePresets::get_preset(const std::string& preset_id) const {
    auto it = presets_.find(preset_id);
    if (it != presets_.end()) {
        return it->second;
    }
    
    // Return empty preset if not found
    MachinePreset empty_preset;
    empty_preset.preset_id = preset_id;
    return empty_preset;
}

std::vector<MachinePresets::MachinePreset> MachinePresets::get_presets_by_type(
    PresetType type, const std::string& printer_model) const {
    
    std::vector<MachinePreset> matching_presets;
    
    for (const auto& [id, preset] : presets_) {
        if (preset.type == type) {
            if (printer_model.empty() || 
                std::find(preset.compatible_printers.begin(), 
                         preset.compatible_printers.end(), 
                         printer_model) != preset.compatible_printers.end()) {
                matching_presets.push_back(preset);
            }
        }
    }
    
    return matching_presets;
}

std::string MachinePresets::create_machine_configuration(const std::string& machine_name,
                                                        const std::string& manufacturer,
                                                        const std::string& model) {
    std::string machine_id = generate_machine_id(machine_name, manufacturer);
    
    MachineConfiguration config;
    config.machine_id = machine_id;
    config.machine_name = machine_name;
    config.manufacturer = manufacturer;
    config.model = model;
    
    // Set default settings
    config.settings.build_volume_x = 200.0;
    config.settings.build_volume_y = 200.0;
    config.settings.build_volume_z = 200.0;
    config.settings.extruder_count = 1;
    config.settings.nozzle_diameters = {0.4};
    config.settings.extruder_type = "bowden";
    config.settings.has_heated_bed = true;
    config.settings.has_heated_chamber = false;
    config.settings.max_bed_temp = 100.0;
    config.settings.max_hotend_temp = 250.0;
    config.settings.max_chamber_temp = 0.0;
    config.settings.supports_auto_leveling = false;
    config.settings.communication_protocol = "USB";
    config.settings.baud_rate = 115200;
    
    machine_configurations_[machine_id] = config;
    
    LOG_INFO("Created machine configuration: {} ({})", machine_name, machine_id);
    return machine_id;
}

bool MachinePresets::assign_preset_to_machine(const std::string& machine_id,
                                             PresetType preset_type,
                                             const std::string& preset_id) {
    auto machine_it = machine_configurations_.find(machine_id);
    if (machine_it == machine_configurations_.end()) {
        LOG_ERROR("Machine configuration not found: {}", machine_id);
        return false;
    }
    
    auto preset_it = presets_.find(preset_id);
    if (preset_it == presets_.end()) {
        LOG_ERROR("Preset not found: {}", preset_id);
        return false;
    }
    
    machine_it->second.assigned_presets[preset_type] = preset_id;
    
    if (machine_config_changed_callback_) {
        machine_config_changed_callback_(machine_id);
    }
    
    LOG_INFO("Assigned preset {} to machine {} for type {}", 
             preset_id, machine_id, static_cast<int>(preset_type));
    return true;
}

std::vector<std::string> MachinePresets::generate_machine_gcode(
    const std::string& machine_id,
    PresetType preset_type,
    const std::unordered_map<std::string, std::string>& context) {
    
    auto machine_it = machine_configurations_.find(machine_id);
    if (machine_it == machine_configurations_.end()) {
        LOG_ERROR("Machine configuration not found: {}", machine_id);
        return {};
    }
    
    const MachineConfiguration& config = machine_it->second;
    
    // Find assigned preset for this type
    auto preset_assignment_it = config.assigned_presets.find(preset_type);
    if (preset_assignment_it == config.assigned_presets.end()) {
        LOG_WARNING("No preset assigned for machine {} and type {}", machine_id, static_cast<int>(preset_type));
        return {};
    }
    
    auto preset_it = presets_.find(preset_assignment_it->second);
    if (preset_it == presets_.end()) {
        LOG_ERROR("Assigned preset not found: {}", preset_assignment_it->second);
        return {};
    }
    
    const MachinePreset& preset = preset_it->second;
    
    // Prepare parameter substitution context
    std::unordered_map<std::string, std::string> substitution_params = context;
    
    // Add machine-specific parameters
    substitution_params["MACHINE_NAME"] = config.machine_name;
    substitution_params["MANUFACTURER"] = config.manufacturer;
    substitution_params["MODEL"] = config.model;
    substitution_params["BUILD_VOLUME_X"] = std::to_string(config.settings.build_volume_x);
    substitution_params["BUILD_VOLUME_Y"] = std::to_string(config.settings.build_volume_y);
    substitution_params["BUILD_VOLUME_Z"] = std::to_string(config.settings.build_volume_z);
    substitution_params["EXTRUDER_COUNT"] = std::to_string(config.settings.extruder_count);
    substitution_params["MAX_BED_TEMP"] = std::to_string(config.settings.max_bed_temp);
    substitution_params["MAX_HOTEND_TEMP"] = std::to_string(config.settings.max_hotend_temp);
    substitution_params["BAUD_RATE"] = std::to_string(config.settings.baud_rate);
    
    // Add custom variables
    for (const auto& [var_name, var_value] : config.custom_variables) {
        substitution_params[var_name] = var_value;
    }
    
    // Process G-code template with parameter substitution
    std::vector<std::string> processed_gcode = process_gcode_template(preset.gcode_sequence, substitution_params);
    
    // Update usage count
    const_cast<MachinePreset&>(preset).usage_count++;
    
    if (preset_applied_callback_) {
        preset_applied_callback_(preset.preset_id, machine_id);
    }
    
    return processed_gcode;
}

void MachinePresets::load_builtin_presets() {
    // Create built-in presets for common printer brands
    create_prusa_presets();
    create_ender_presets();
    create_bambu_presets();
    create_ultimaker_presets();
    create_generic_presets();
    
    LOG_INFO("Loaded {} built-in machine presets", presets_.size());
}

std::vector<std::string> MachinePresets::process_gcode_template(
    const std::vector<std::string>& gcode_template,
    const std::unordered_map<std::string, std::string>& parameters) {
    
    std::vector<std::string> processed_gcode;
    processed_gcode.reserve(gcode_template.size());
    
    for (const std::string& line : gcode_template) {
        std::string processed_line = substitute_parameters(line, parameters);
        processed_gcode.push_back(processed_line);
    }
    
    return processed_gcode;
}

std::vector<std::string> MachinePresets::extract_template_parameters(const std::vector<std::string>& gcode_template) {
    std::vector<std::string> parameters;
    std::regex param_regex(R"(\{([A-Z_][A-Z0-9_]*)\})");
    
    for (const std::string& line : gcode_template) {
        std::sregex_iterator iter(line.begin(), line.end(), param_regex);
        std::sregex_iterator end;
        
        for (; iter != end; ++iter) {
            std::string param_name = (*iter)[1].str();
            if (std::find(parameters.begin(), parameters.end(), param_name) == parameters.end()) {
                parameters.push_back(param_name);
            }
        }
    }
    
    return parameters;
}

// Private method implementations

std::string MachinePresets::generate_preset_id(const std::string& name, PresetType type) {
    std::string type_prefix;
    switch (type) {
        case PresetType::PRINT_START: type_prefix = "start_"; break;
        case PresetType::PRINT_END: type_prefix = "end_"; break;
        case PresetType::LAYER_CHANGE: type_prefix = "layer_"; break;
        case PresetType::TOOL_CHANGE: type_prefix = "tool_"; break;
        case PresetType::FILAMENT_CHANGE: type_prefix = "filament_"; break;
        default: type_prefix = "custom_"; break;
    }
    
    std::string clean_name = name;
    std::replace_if(clean_name.begin(), clean_name.end(),
                   [](char c) { return !std::isalnum(c); }, '_');
    
    return type_prefix + clean_name + "_" + std::to_string(presets_.size());
}

std::string MachinePresets::generate_machine_id(const std::string& name, const std::string& manufacturer) {
    std::string clean_name = name;
    std::string clean_manufacturer = manufacturer;
    
    std::replace_if(clean_name.begin(), clean_name.end(),
                   [](char c) { return !std::isalnum(c); }, '_');
    std::replace_if(clean_manufacturer.begin(), clean_manufacturer.end(),
                   [](char c) { return !std::isalnum(c); }, '_');
    
    return clean_manufacturer + "_" + clean_name + "_" + std::to_string(machine_configurations_.size());
}

bool MachinePresets::validate_preset(const MachinePreset& preset) {
    // Basic validation
    if (preset.name.empty() || preset.gcode_sequence.empty()) {
        return false;
    }
    
    // Additional validation could be added here
    return true;
}

std::string MachinePresets::substitute_parameters(const std::string& gcode_line,
                                                 const std::unordered_map<std::string, std::string>& parameters) {
    std::string result = gcode_line;
    std::regex param_regex(R"(\{([A-Z_][A-Z0-9_]*)\})");
    
    std::sregex_iterator iter(result.begin(), result.end(), param_regex);
    std::sregex_iterator end;
    
    // Process matches in reverse order to avoid position shifts
    std::vector<std::pair<std::size_t, std::pair<std::size_t, std::string>>> replacements;
    
    for (; iter != end; ++iter) {
        std::string param_name = (*iter)[1].str();
        auto param_it = parameters.find(param_name);
        
        if (param_it != parameters.end()) {
            replacements.emplace_back(iter->position(), 
                                    std::make_pair(iter->length(), param_it->second));
        }
    }
    
    // Apply replacements in reverse order
    std::sort(replacements.rbegin(), replacements.rend());
    
    for (const auto& replacement : replacements) {
        result.replace(replacement.first, replacement.second.first, replacement.second.second);
    }
    
    return result;
}

void MachinePresets::create_builtin_preset(const std::string& name, PresetType type,
                                          const std::vector<std::string>& gcode,
                                          const std::vector<std::string>& compatible_printers) {
    std::string preset_id = generate_preset_id(name, type);
    
    MachinePreset preset;
    preset.preset_id = preset_id;
    preset.name = name;
    preset.type = type;
    preset.gcode_sequence = gcode;
    preset.compatible_printers = compatible_printers;
    preset.is_builtin = true;
    preset.is_validated = true;
    preset.created_at = std::chrono::system_clock::now();
    preset.modified_at = preset.created_at;
    
    // Convert vector to single string
    std::stringstream ss;
    for (const auto& line : gcode) {
        ss << line << "\n";
    }
    preset.raw_gcode = ss.str();
    
    presets_[preset_id] = preset;
}

void MachinePresets::create_prusa_presets() {
    // Prusa i3 MK3S+ Start G-code
    std::vector<std::string> prusa_start_gcode = {
        "M862.3 P \"{PRINTER_MODEL}\" ; printer model check",
        "M862.1 P{NOZZLE_DIAMETER} ; nozzle diameter check", 
        "M115 U3.10.1 ; tell printer latest fw version",
        "G90 ; use absolute coordinates",
        "M83 ; extruder relative mode",
        "M104 S{FIRST_LAYER_TEMPERATURE} ; set extruder temp",
        "M140 S{FIRST_LAYER_BED_TEMPERATURE} ; set bed temp",
        "M190 S{FIRST_LAYER_BED_TEMPERATURE} ; wait for bed temp",
        "M109 S{FIRST_LAYER_TEMPERATURE} ; wait for extruder temp",
        "G28 W ; home all without mesh bed level",
        "G80 ; mesh bed leveling",
        "G1 Y-3.0 F1000.0 ; go outside print area",
        "G92 E0.0",
        "G1 X60.0 E9.0 F1000.0 ; intro line",
        "G1 X100.0 E12.5 F1000.0 ; intro line",
        "G92 E0.0"
    };
    
    create_builtin_preset("Prusa i3 MK3S+ Start", PresetType::PRINT_START, 
                         prusa_start_gcode, {"Prusa i3 MK3S+", "Prusa i3 MK3S", "Prusa MK3"});
    
    // Prusa i3 MK3S+ End G-code
    std::vector<std::string> prusa_end_gcode = {
        "G4 ; wait",
        "M221 S100",
        "M104 S0 ; turn off temperature",
        "M140 S0 ; turn off heatbed",
        "M107 ; turn off fan",
        "G1 X0 Y{BUILD_VOLUME_Y} ; home X axis and move Y to max",
        "M84 ; disable motors"
    };
    
    create_builtin_preset("Prusa i3 MK3S+ End", PresetType::PRINT_END,
                         prusa_end_gcode, {"Prusa i3 MK3S+", "Prusa i3 MK3S", "Prusa MK3"});
}

void MachinePresets::create_ender_presets() {
    // Ender 3 Start G-code
    std::vector<std::string> ender_start_gcode = {
        "G92 E0 ; Reset Extruder",
        "G28 ; Home all axes",
        "G1 Z2.0 F3000 ; Move Z Axis up little to prevent scratching of Heat Bed",
        "G1 X0.1 Y20 Z0.3 F5000.0 ; Move to start position",
        "G1 X0.1 Y200.0 Z0.3 F1500.0 E15 ; Draw the first line",
        "G1 X0.4 Y200.0 Z0.3 F5000.0 ; Move to side a little",
        "G1 X0.4 Y20 Z0.3 F1500.0 E30 ; Draw the second line",
        "G92 E0 ; Reset Extruder",
        "G1 Z2.0 F3000 ; Move Z Axis up little to prevent scratching of Heat Bed",
        "G1 X5 Y20 Z0.3 F5000.0 ; Move over to prevent blob squish"
    };
    
    create_builtin_preset("Ender 3 Start", PresetType::PRINT_START,
                         ender_start_gcode, {"Ender 3", "Ender 3 Pro", "Ender 3 V2"});
    
    // Ender 3 End G-code
    std::vector<std::string> ender_end_gcode = {
        "G91 ; Relative positioning",
        "G1 E-2 F2700 ; Retract a bit",
        "G1 E-2 Z0.2 F2400 ; Retract and raise Z",
        "G1 X5 Y5 F3000 ; Wipe out",
        "G1 Z10 ; Raise Z more",
        "G90 ; Absolute positioning",
        "G1 X0 Y{BUILD_VOLUME_Y} ; Present print",
        "M106 S0 ; Turn-off fan",
        "M104 S0 ; Turn-off hotend",
        "M140 S0 ; Turn-off bed",
        "M84 X Y E ; Disable all steppers but Z"
    };
    
    create_builtin_preset("Ender 3 End", PresetType::PRINT_END,
                         ender_end_gcode, {"Ender 3", "Ender 3 Pro", "Ender 3 V2"});
}

void MachinePresets::create_bambu_presets() {
    // Bambu Lab X1 Carbon Start G-code
    std::vector<std::string> bambu_start_gcode = {
        "M620 S[next_extruder]A",
        "M104 S{NOZZLE_TEMPERATURE_INITIAL_LAYER} ; set nozzle to initial layer temperature",
        "M140 S{BED_TEMPERATURE_INITIAL_LAYER_SINGLE} ; set bed to initial layer temperature",
        "G28 ; home all axes",
        "G29 P1 ; bed level matrix probing",
        "G29 P3 ; smart bed leveling",
        "M109 S{NOZZLE_TEMPERATURE_INITIAL_LAYER} ; wait for nozzle temp",
        "M190 S{BED_TEMPERATURE_INITIAL_LAYER_SINGLE} ; wait for bed temp",
        "G1 X20 Y1 F5000",
        "G1 Z0.3 F300",
        "G92 E0.0",
        "G1 Y140 E10 F1500 ; prime line",
        "G1 X22 F5000",
        "G1 Y10 E10 F1500",
        "G92 E0.0"
    };
    
    create_builtin_preset("Bambu Lab X1 Start", PresetType::PRINT_START,
                         bambu_start_gcode, {"Bambu Lab X1 Carbon", "Bambu Lab P1P", "Bambu Lab A1 mini"});
}

void MachinePresets::create_ultimaker_presets() {
    // Ultimaker S3/S5 Start G-code
    std::vector<std::string> ultimaker_start_gcode = {
        "G21 ; set units to millimeters",
        "G90 ; use absolute coordinates", 
        "M82 ; use absolute distances for extrusion",
        "G28 ; home all axes",
        "G1 X20 Y10 F6000 ; move to prime area",
        "G1 Z0.2 F600 ; lower nozzle",
        "M109 S{PRINT_TEMPERATURE} ; wait for hotend temp",
        "M190 S{BED_TEMPERATURE} ; wait for bed temp",
        "G92 E0 ; reset extruder",
        "G1 E10 F100 ; prime extruder",
        "G92 E0 ; reset extruder"
    };
    
    create_builtin_preset("Ultimaker S3/S5 Start", PresetType::PRINT_START,
                         ultimaker_start_gcode, {"Ultimaker S3", "Ultimaker S5", "Ultimaker 3"});
}

void MachinePresets::create_generic_presets() {
    // Generic RepRap Start G-code
    std::vector<std::string> generic_start_gcode = {
        "G21 ; set units to millimeters",
        "G90 ; use absolute coordinates",
        "M82 ; use absolute distances for extrusion", 
        "M104 S{HOTEND_TEMP} ; set hotend temperature",
        "M140 S{BED_TEMP} ; set bed temperature",
        "G28 ; home all axes",
        "M190 S{BED_TEMP} ; wait for bed temperature",
        "M109 S{HOTEND_TEMP} ; wait for hotend temperature",
        "G92 E0 ; reset extruder position"
    };
    
    create_builtin_preset("Generic RepRap Start", PresetType::PRINT_START,
                         generic_start_gcode, {"Generic", "RepRap", "Custom"});
    
    // Generic RepRap End G-code  
    std::vector<std::string> generic_end_gcode = {
        "M104 S0 ; turn off hotend",
        "M140 S0 ; turn off bed",
        "M107 ; turn off fan",
        "G91 ; relative positioning",
        "G1 E-3 F300 ; retract filament",
        "G1 Z+10 F300 ; lift Z axis", 
        "G90 ; absolute positioning",
        "G1 X0 Y{BUILD_VOLUME_Y} F3000 ; move to front",
        "M84 ; disable steppers"
    };
    
    create_builtin_preset("Generic RepRap End", PresetType::PRINT_END,
                         generic_end_gcode, {"Generic", "RepRap", "Custom"});
}

// Template implementations

std::vector<std::string> MachinePresetTemplates::get_basic_start_template() {
    return {
        "; Basic Start G-code Template",
        "G21 ; set units to millimeters",
        "G90 ; use absolute coordinates",
        "M82 ; use absolute distances for extrusion",
        "M104 S{HOTEND_TEMP} ; set hotend temperature",
        "M140 S{BED_TEMP} ; set bed temperature", 
        "G28 ; home all axes",
        "{IF_AUTO_LEVEL}G29{ENDIF} ; auto bed leveling if supported",
        "M190 S{BED_TEMP} ; wait for bed temperature",
        "M109 S{HOTEND_TEMP} ; wait for hotend temperature",
        "G92 E0 ; reset extruder position",
        "; End start sequence"
    };
}

std::vector<std::string> MachinePresetTemplates::get_basic_end_template() {
    return {
        "; Basic End G-code Template",
        "M104 S0 ; turn off hotend",
        "M140 S0 ; turn off bed",
        "M107 ; turn off fan",
        "G91 ; relative positioning", 
        "G1 E-{RETRACTION_DISTANCE} F{RETRACTION_SPEED} ; retract filament",
        "G1 Z+10 F300 ; lift Z axis",
        "G90 ; absolute positioning",
        "G1 X{PARK_X} Y{PARK_Y} F3000 ; move to park position",
        "M84 ; disable steppers",
        "; End sequence complete"
    };
}

std::vector<std::string> MachinePresetTemplates::get_tool_change_template() {
    return {
        "; Tool Change Template",
        "G91 ; relative positioning",
        "G1 E-{RETRACTION_DISTANCE} F{RETRACTION_SPEED} ; retract current tool",
        "G90 ; absolute positioning",
        "T{NEW_TOOL} ; select new tool",
        "G92 E0 ; reset extruder position",
        "M109 S{NEW_TOOL_TEMP} ; wait for new tool temperature",
        "G1 E{PRIME_AMOUNT} F{PRIME_SPEED} ; prime new tool",
        "G92 E0 ; reset extruder position",
        "; Tool change complete"
    };
}

std::vector<std::string> MachinePresetTemplates::get_filament_change_template() {
    return {
        "; Filament Change Template", 
        "M600 ; filament change command",
        "; Alternative manual sequence:",
        "G91 ; relative positioning",
        "G1 E5 F300 ; extrude slightly",
        "G1 E-50 F1800 ; unload filament",
        "M0 ; pause - change filament manually",
        "G1 E50 F300 ; load new filament",
        "G1 E20 F150 ; prime nozzle",
        "G90 ; absolute positioning",
        "; Filament change complete"
    };
}

std::vector<std::string> MachinePresetTemplates::get_bed_leveling_template() {
    return {
        "; Bed Leveling Template",
        "G28 ; home all axes",
        "M190 S{BED_TEMP} ; wait for bed temperature",
        "{IF_MESH_LEVELING}G29{ENDIF} ; mesh bed leveling",
        "{IF_MANUAL_LEVELING}G29 S1{ENDIF} ; manual bed leveling",
        "{IF_AUTO_LEVELING}G29{ENDIF} ; auto bed leveling",
        "M500 ; save bed leveling data",
        "; Bed leveling complete"
    };
}

std::pair<std::vector<std::string>, std::vector<std::string>> MachinePresetTemplates::get_pause_resume_templates() {
    std::vector<std::string> pause_template = {
        "; Pause Print Template",
        "M117 Pausing... ; display message",
        "M25 ; pause SD print",
        "G91 ; relative positioning", 
        "G1 E-{RETRACTION_DISTANCE} F{RETRACTION_SPEED} ; retract",
        "G1 Z{LIFT_Z} F300 ; lift nozzle",
        "G90 ; absolute positioning",
        "G1 X{PAUSE_X} Y{PAUSE_Y} F3000 ; move to pause position",
        "M104 S{PAUSE_TEMP} ; reduce hotend temperature",
        "; Print paused"
    };
    
    std::vector<std::string> resume_template = {
        "; Resume Print Template", 
        "M117 Resuming... ; display message",
        "M109 S{RESUME_TEMP} ; wait for hotend temperature",
        "G90 ; absolute positioning",
        "G1 X{RESUME_X} Y{RESUME_Y} F3000 ; return to print position",
        "G91 ; relative positioning",
        "G1 Z-{LIFT_Z} F300 ; lower nozzle",
        "G1 E{RETRACTION_DISTANCE} F{RETRACTION_SPEED} ; unretract",
        "G90 ; absolute positioning",
        "M24 ; resume SD print",
        "; Print resumed"
    };
    
    return std::make_pair(pause_template, resume_template);
}

std::vector<std::string> MachinePresetTemplates::get_emergency_stop_template() {
    return {
        "; Emergency Stop Template",
        "M112 ; emergency stop",
        "M104 S0 ; turn off hotend immediately",
        "M140 S0 ; turn off bed immediately", 
        "M107 ; turn off all fans",
        "G28 X Y ; home X and Y axes only",
        "M84 ; disable all steppers",
        "M117 EMERGENCY STOP ; display message",
        "; Emergency stop complete - check printer before restart"
    };
}

} // namespace presets
} // namespace mako