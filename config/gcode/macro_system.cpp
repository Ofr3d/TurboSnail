/**
 * @file macro_system.cpp
 * @brief Implementation of comprehensive macro system for G-code generation
 */

#include "macro_system.hpp"
#include "../../utils/logging.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <chrono>
#include <iomanip>

namespace turbo_snail::config {

MacroManager::MacroManager() {
    initialize_default_profiles();
}

bool MacroManager::load_macro_profile(const std::string& printer_name) {
    std::string filename = get_profile_filename(printer_name);
    
    if (std::filesystem::exists(filename)) {
        auto profile = load_profile_from_file(filename);
        if (!profile.printer_name.empty()) {
            profiles_[printer_name] = profile;
            utils::Logger::instance().info("Loaded macro profile for: " + printer_name);
            return true;
        }
    }
    
    // Create default profile if none exists
    auto& logger = utils::Logger::instance();
    logger.info("Creating default macro profile for: " + printer_name);
    
    // Determine printer type from name
    std::string printer_type = "generic";
    std::string lower_name = printer_name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);
    
    if (lower_name.find("prusa") != std::string::npos) printer_type = "prusa";
    else if (lower_name.find("ender") != std::string::npos || lower_name.find("creality") != std::string::npos) printer_type = "creality";
    else if (lower_name.find("bambu") != std::string::npos) printer_type = "bambu";
    else if (lower_name.find("voron") != std::string::npos) printer_type = "voron";
    
    auto profile = create_default_profile(printer_name, printer_type);
    profiles_[printer_name] = profile;
    save_macro_profile(profile);
    
    return true;
}

bool MacroManager::save_macro_profile(const MacroProfile& profile) {
    std::string error_message;
    if (!validate_macro_profile(profile, error_message)) {
        utils::Logger::instance().error("Invalid macro profile: " + error_message);
        return false;
    }
    
    std::string filename = get_profile_filename(profile.printer_name);
    return save_profile_to_file(profile, filename);
}

MacroProfile MacroManager::get_macro_profile(const std::string& printer_name) const {
    auto it = profiles_.find(printer_name);
    if (it != profiles_.end()) {
        return it->second;
    }
    
    // Return default profile
    utils::Logger::instance().warn("Macro profile not found for: " + printer_name + ", using generic");
    return create_default_profile(printer_name, "generic");
}

std::vector<std::string> MacroManager::get_available_profiles() const {
    std::vector<std::string> names;
    for (const auto& pair : profiles_) {
        names.push_back(pair.first);
    }
    return names;
}

std::string MacroManager::execute_macros(MacroType type, const MacroContext& context) const {
    auto profile = get_macro_profile(context.printer_name);
    std::stringstream result;
    
    // Find macros of the requested type
    std::vector<Macro> applicable_macros;
    for (const auto& macro : profile.macros) {
        if (macro.type == type && macro.enabled) {
            // Check conditions
            if (macro_utils::should_execute_macro(macro, context)) {
                applicable_macros.push_back(macro);
            }
        }
    }
    
    // Sort by priority
    std::sort(applicable_macros.begin(), applicable_macros.end(),
        [](const Macro& a, const Macro& b) {
            return a.priority < b.priority;
        });
    
    // Execute macros
    for (const auto& macro : applicable_macros) {
        std::string error;
        if (validate_macro_variables(macro, context, error)) {
            result << "; " << macro.name << " - " << macro.description << "\n";
            result << substitute_variables(macro.gcode, context) << "\n";
        } else {
            utils::Logger::instance().warn("Macro validation failed: " + macro.name + " - " + error);
        }
    }
    
    return result.str();
}

std::vector<std::string> MacroManager::get_macros_for_type(MacroType type, const std::string& printer_name) const {
    auto profile = get_macro_profile(printer_name);
    std::vector<std::string> macro_names;
    
    for (const auto& macro : profile.macros) {
        if (macro.type == type) {
            macro_names.push_back(macro.name);
        }
    }
    
    return macro_names;
}

bool MacroManager::add_custom_macro(const std::string& printer_name, const Macro& macro) {
    auto& profile = profiles_[printer_name];
    
    // Check for duplicate names
    for (const auto& existing : profile.macros) {
        if (existing.name == macro.name) {
            utils::Logger::instance().error("Macro name already exists: " + macro.name);
            return false;
        }
    }
    
    profile.macros.push_back(macro);
    
    // Update modification date
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    profile.last_modified = ss.str();
    
    save_macro_profile(profile);
    utils::Logger::instance().info("Added custom macro: " + macro.name);
    return true;
}

bool MacroManager::update_macro(const std::string& printer_name, const std::string& macro_name, const Macro& updated_macro) {
    auto& profile = profiles_[printer_name];
    
    for (auto& macro : profile.macros) {
        if (macro.name == macro_name) {
            macro = updated_macro;
            
            // Update modification date
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            std::stringstream ss;
            ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
            profile.last_modified = ss.str();
            
            save_macro_profile(profile);
            utils::Logger::instance().info("Updated macro: " + macro_name);
            return true;
        }
    }
    
    utils::Logger::instance().error("Macro not found: " + macro_name);
    return false;
}

bool MacroManager::remove_macro(const std::string& printer_name, const std::string& macro_name) {
    auto& profile = profiles_[printer_name];
    
    auto it = std::remove_if(profile.macros.begin(), profile.macros.end(),
        [&macro_name](const Macro& m) { return m.name == macro_name; });
    
    if (it != profile.macros.end()) {
        profile.macros.erase(it, profile.macros.end());
        save_macro_profile(profile);
        utils::Logger::instance().info("Removed macro: " + macro_name);
        return true;
    }
    
    return false;
}

bool MacroManager::enable_macro(const std::string& printer_name, const std::string& macro_name, bool enabled) {
    auto& profile = profiles_[printer_name];
    
    for (auto& macro : profile.macros) {
        if (macro.name == macro_name) {
            macro.enabled = enabled;
            save_macro_profile(profile);
            utils::Logger::instance().info((enabled ? "Enabled" : "Disabled") + std::string(" macro: ") + macro_name);
            return true;
        }
    }
    
    return false;
}

std::string MacroManager::substitute_variables(const std::string& gcode, const MacroContext& context) const {
    auto variable_map = macro_utils::create_variable_map(context);
    std::string result = gcode;
    
    // Substitute variables in format {variable_name}
    std::regex variable_regex(R"(\{([^}]+)\})");
    std::sregex_iterator iter(result.begin(), result.end(), variable_regex);
    std::sregex_iterator end;
    
    // Process matches in reverse order to maintain positions
    std::vector<std::pair<size_t, size_t>> replacements;
    std::vector<std::string> replacement_values;
    
    for (auto it = iter; it != end; ++it) {
        std::string var_name = it->str(1);
        auto var_it = variable_map.find(var_name);
        
        if (var_it != variable_map.end()) {
            replacements.push_back({it->position(), it->length()});
            replacement_values.push_back(var_it->second);
        }
    }
    
    // Apply replacements in reverse order
    for (int i = static_cast<int>(replacements.size()) - 1; i >= 0; --i) {
        result.replace(replacements[i].first, replacements[i].second, replacement_values[i]);
    }
    
    return result;
}

std::vector<std::string> MacroManager::extract_variables(const std::string& gcode) const {
    std::vector<std::string> variables;
    std::regex variable_regex(R"(\{([^}]+)\})");
    std::sregex_iterator iter(gcode.begin(), gcode.end(), variable_regex);
    std::sregex_iterator end;
    
    for (auto it = iter; it != end; ++it) {
        std::string var_name = it->str(1);
        if (std::find(variables.begin(), variables.end(), var_name) == variables.end()) {
            variables.push_back(var_name);
        }
    }
    
    return variables;
}

bool MacroManager::validate_macro_variables(const Macro& macro, const MacroContext& context, std::string& error) const {
    auto variables = extract_variables(macro.gcode);
    auto available_vars = macro_utils::create_variable_map(context);
    
    for (const auto& var : variables) {
        if (available_vars.find(var) == available_vars.end()) {
            error = "Undefined variable: " + var;
            return false;
        }
    }
    
    return true;
}

void MacroManager::initialize_default_profiles() {
    utils::Logger::instance().info("Initializing default macro profiles");
    
    create_prusa_profile();
    create_creality_profile();
    create_bambu_profile();
    create_voron_profile();
    create_generic_profile();
}

MacroProfile MacroManager::create_default_profile(const std::string& printer_name, const std::string& printer_type) const {
    MacroProfile profile;
    profile.printer_name = printer_name;
    profile.version = "1.0";
    profile.created_by = "TurboSnail";
    
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    profile.last_modified = ss.str();
    
    // Create macros based on printer type
    if (printer_type == "prusa") {
        // Prusa-specific macros with mesh bed leveling
        profile.macros.push_back({
            MacroType::AFTER_STARTUP, "Prusa Startup", "Initialize Prusa printer with mesh leveling",
            "G28 ; home all axes\nG80 ; mesh bed leveling\nG92 E0 ; reset extruder", true, 0
        });
        
        profile.macros.push_back({
            MacroType::BEFORE_PRINT_START, "Prusa Pre-Print", "Prusa specific pre-print sequence",
            "; Prusa i3 MK3S+ optimized start sequence\nM862.3 P \"[printer_model]\" ; printer model check\nM862.1 P[nozzle_diameter] ; nozzle diameter check", true, 0
        });
        
    } else if (printer_type == "creality") {
        // Creality-specific macros
        profile.macros.push_back({
            MacroType::AFTER_STARTUP, "Creality Startup", "Basic Creality printer initialization",
            "G28 ; home all axes\nG29 ; auto bed leveling (if available)\nG92 E0 ; reset extruder", true, 0
        });
        
        profile.macros.push_back({
            MacroType::BEFORE_PRIME, "Creality Prime Line", "Draw prime line on bed edge",
            "G1 X0.1 Y20 Z{layer_height} F5000.0 ; move to start position\nG1 X0.1 Y200.0 Z{layer_height} F1500.0 E15 ; draw first line\nG1 X0.4 Y200.0 Z{layer_height} F5000.0 ; move to side\nG1 X0.4 Y20 Z{layer_height} F1500.0 E30 ; draw second line\nG92 E0 ; reset extruder", true, 10
        });
        
    } else if (printer_type == "bambu") {
        // Bambu Lab specific macros
        profile.macros.push_back({
            MacroType::BEFORE_PRINT_START, "Bambu Calibration", "Bambu Lab automatic calibration",
            "G28 ; home all axes\nG1006 S1 ; start bed leveling\nG1006 S0 ; finish bed leveling", true, 0
        });
        
    } else if (printer_type == "voron") {
        // Voron specific macros with advanced features
        profile.macros.push_back({
            MacroType::AFTER_STARTUP, "Voron Startup", "Voron printer initialization with QGL",
            "G28 ; home all axes\nQUAD_GANTRY_LEVEL ; quad gantry leveling\nG28 Z ; re-home Z after QGL\nG90 ; absolute positioning", true, 0
        });
        
        profile.macros.push_back({
            MacroType::BEFORE_PRINT_START, "Voron Heat Soak", "Heat soak for chamber temperature",
            "M117 Heat soaking...\nG4 P{heat_soak_time} ; wait for heat soak\nM117 Starting print", true, 0
        });
    }
    
    // Add common macros for all printer types
    add_common_macros(profile);
    
    return profile;
}

void MacroManager::create_prusa_profile() {
    // Prusa profiles are created in create_default_profile
}

void MacroManager::create_creality_profile() {
    // Creality profiles are created in create_default_profile
}

void MacroManager::create_bambu_profile() {
    // Bambu profiles are created in create_default_profile
}

void MacroManager::create_voron_profile() {
    // Voron profiles are created in create_default_profile
}

void MacroManager::create_generic_profile() {
    // Generic profiles are created in create_default_profile
}

MacroProfile MacroManager::load_profile_from_file(const std::string& filename) const {
    MacroProfile profile;

    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open macro profile file: " + filename);
            return profile;
        }

        nlohmann::json json_data;
        file >> json_data;
        file.close();

        // Load basic profile information
        if (json_data.contains("printer_name")) {
            profile.printer_name = json_data["printer_name"].get<std::string>();
        }
        if (json_data.contains("version")) {
            profile.version = json_data["version"].get<std::string>();
        }
        if (json_data.contains("description")) {
            profile.description = json_data["description"].get<std::string>();
        }
        if (json_data.contains("last_modified")) {
            profile.last_modified = json_data["last_modified"].get<std::string>();
        }

        // Load macros
        if (json_data.contains("macros") && json_data["macros"].is_array()) {
            for (const auto& macro_json : json_data["macros"]) {
                GCodeMacro macro;

                if (macro_json.contains("name")) {
                    macro.name = macro_json["name"].get<std::string>();
                }
                if (macro_json.contains("description")) {
                    macro.description = macro_json["description"].get<std::string>();
                }
                if (macro_json.contains("enabled")) {
                    macro.enabled = macro_json["enabled"].get<bool>();
                }
                if (macro_json.contains("category")) {
                    macro.category = macro_json["category"].get<std::string>();
                }

                // Load G-code commands
                if (macro_json.contains("commands") && macro_json["commands"].is_array()) {
                    for (const auto& cmd : macro_json["commands"]) {
                        macro.commands.push_back(cmd.get<std::string>());
                    }
                }

                // Load parameters
                if (macro_json.contains("parameters") && macro_json["parameters"].is_object()) {
                    for (auto& [key, value] : macro_json["parameters"].items()) {
                        if (value.is_number()) {
                            macro.parameters[key] = value.get<double>();
                        } else if (value.is_string()) {
                            macro.parameters[key] = value.get<std::string>();
                        } else if (value.is_boolean()) {
                            macro.parameters[key] = value.get<bool>();
                        }
                    }
                }

                // Load conditions
                if (macro_json.contains("conditions") && macro_json["conditions"].is_array()) {
                    for (const auto& cond : macro_json["conditions"]) {
                        if (cond.is_string()) {
                            macro.conditions.push_back(cond.get<std::string>());
                        }
                    }
                }

                profile.macros.push_back(macro);
            }
        }

        utils::Logger::instance().info("Loaded macro profile: " + profile.printer_name +
                                      " with " + std::to_string(profile.macros.size()) + " macros");
        return profile;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error loading macro profile: " + std::string(e.what()));
        return profile;
    }
}

bool MacroManager::save_profile_to_file(const MacroProfile& profile, const std::string& filename) const {
    // Ensure directory exists
    std::filesystem::path file_path(filename);
    std::filesystem::create_directories(file_path.parent_path());

    try {
        nlohmann::json json_data;

        // Save basic profile information
        json_data["printer_name"] = profile.printer_name;
        json_data["version"] = profile.version;
        json_data["description"] = profile.description;
        json_data["last_modified"] = profile.last_modified;

        // Save macros
        nlohmann::json macros_array = nlohmann::json::array();
        for (const auto& macro : profile.macros) {
            nlohmann::json macro_json;

            macro_json["name"] = macro.name;
            macro_json["description"] = macro.description;
            macro_json["enabled"] = macro.enabled;
            macro_json["category"] = macro.category;

            // Save G-code commands
            nlohmann::json commands_array = nlohmann::json::array();
            for (const auto& cmd : macro.commands) {
                commands_array.push_back(cmd);
            }
            macro_json["commands"] = commands_array;

            // Save parameters
            nlohmann::json params_json = nlohmann::json::object();
            for (const auto& [key, value] : macro.parameters) {
                if (std::holds_alternative<double>(value)) {
                    params_json[key] = std::get<double>(value);
                } else if (std::holds_alternative<std::string>(value)) {
                    params_json[key] = std::get<std::string>(value);
                } else if (std::holds_alternative<bool>(value)) {
                    params_json[key] = std::get<bool>(value);
                }
            }
            macro_json["parameters"] = params_json;

            // Save conditions
            nlohmann::json conditions_array = nlohmann::json::array();
            for (const auto& cond : macro.conditions) {
                conditions_array.push_back(cond);
            }
            macro_json["conditions"] = conditions_array;

            macros_array.push_back(macro_json);
        }
        json_data["macros"] = macros_array;

        // Add metadata
        json_data["metadata"] = {
            {"exporter", "TurboSnail"},
            {"export_timestamp", std::time(nullptr)},
            {"macro_count", profile.macros.size()}
        };

        // Write JSON to file
        std::ofstream file(filename);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open macro profile file for writing: " + filename);
            return false;
        }

        file << json_data.dump(4); // Pretty print with 4-space indentation
        file.close();

        utils::Logger::instance().info("Saved macro profile: " + profile.printer_name +
                                      " with " + std::to_string(profile.macros.size()) + " macros");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error saving macro profile: " + std::string(e.what()));
        return false;
    }
}

std::string MacroManager::evaluate_condition(const std::string& condition, const MacroContext& context) const {
    // TODO: Implement condition evaluation
    return "true";
}

// Helper method to add common macros to all profiles
void MacroManager::add_common_macros(MacroProfile& profile) const {
    // Layer change notification
    profile.macros.push_back({
        MacroType::BEFORE_LAYER, "Layer Progress", "Show layer progress",
        "; Layer {layer_index}/{total_layers} - {progress_percentage}% complete\nM117 Layer {layer_index}/{total_layers}", true, 0
    });
    
    // Time estimation
    profile.macros.push_back({
        MacroType::BEFORE_LAYER, "Time Update", "Update time estimates",
        "; Estimated time remaining: {time_remaining} minutes", true, 5
    });
    
    // Pause macro
    profile.macros.push_back({
        MacroType::ON_PAUSE, "Safe Pause", "Safely pause the print",
        "M25 ; pause print\nG91 ; relative positioning\nG1 E-2 F2700 ; retract\nG1 Z10 F3000 ; lift nozzle\nG90 ; absolute positioning\nG1 X0 Y0 F3000 ; move to front", true, 0
    });
    
    // Resume macro
    profile.macros.push_back({
        MacroType::ON_RESUME, "Resume Print", "Resume from pause",
        "G90 ; absolute positioning\nG1 X{current_x} Y{current_y} F3000 ; return to position\nG1 Z{current_z} F3000 ; return to height\nG91 ; relative positioning\nG1 E2 F2700 ; prime\nG90 ; absolute positioning\nM24 ; resume print", true, 0
    });
    
    // Filament change
    profile.macros.push_back({
        MacroType::ON_FILAMENT_CHANGE, "Filament Change", "Automatic filament change sequence",
        "M600 ; filament change\n; or manual sequence:\n; M25 ; pause\n; G91 ; relative\n; G1 E-50 F1000 ; retract filament\n; M117 Change filament now\n; M0 ; wait for user\n; G1 E50 F1000 ; load new filament\n; G90 ; absolute\n; M24 ; resume", true, 0
    });
    
    // End sequence
    profile.macros.push_back({
        MacroType::AFTER_PRINT_COMPLETE, "Print Complete", "Final cleanup and notification",
        "; Print completed successfully!\n; Total time: {total_time} minutes\n; Filament used: {filament_used}mm\nM117 Print Complete!\nG4 P2000 ; wait 2 seconds\nM300 S440 P200 ; beep\nM300 S660 P250 ; beep\nM300 S880 P300 ; beep", true, 100
    });
}

std::string MacroManager::get_profile_filename(const std::string& printer_name) const {
    std::string safe_name = printer_name;
    // Replace unsafe characters
    std::replace_if(safe_name.begin(), safe_name.end(), 
        [](char c) { return !std::isalnum(c) && c != '_' && c != '-'; }, '_');
    
    return "config/macros/" + safe_name + "_macros.json";
}

bool MacroManager::validate_macro_profile(const MacroProfile& profile, std::string& error_message) const {
    if (profile.printer_name.empty()) {
        error_message = "Printer name cannot be empty";
        return false;
    }
    
    // Validate each macro
    for (const auto& macro : profile.macros) {
        if (macro.name.empty()) {
            error_message = "Macro name cannot be empty";
            return false;
        }
        
        std::string gcode_error;
        if (!validate_gcode_syntax(macro.gcode, gcode_error)) {
            error_message = "Invalid G-code in macro '" + macro.name + "': " + gcode_error;
            return false;
        }
    }
    
    return true;
}

bool MacroManager::validate_gcode_syntax(const std::string& gcode, std::string& error_message) const {
    // Basic G-code syntax validation
    std::istringstream stream(gcode);
    std::string line;
    int line_number = 0;
    
    while (std::getline(stream, line)) {
        line_number++;
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == ';') continue;
        
        // Check for basic G-code format (starts with G, M, T, etc.)
        if (!line.empty() && !std::isspace(line[0])) {
            char first_char = std::toupper(line[0]);
            if (first_char != 'G' && first_char != 'M' && first_char != 'T' && 
                first_char != 'N' && first_char != '{') {
                error_message = "Invalid G-code command on line " + std::to_string(line_number) + ": " + line;
                return false;
            }
        }
    }
    
    return true;
}

// Utility functions implementation
namespace macro_utils {

std::string macro_type_to_string(MacroType type) {
    switch (type) {
        case MacroType::BEFORE_PRINT_START: return "BEFORE_PRINT_START";
        case MacroType::AFTER_STARTUP: return "AFTER_STARTUP";
        case MacroType::AFTER_HEATING: return "AFTER_HEATING";
        case MacroType::BEFORE_PRIME: return "BEFORE_PRIME";
        case MacroType::AFTER_PRIME: return "AFTER_PRIME";
        case MacroType::BEFORE_LAYER: return "BEFORE_LAYER";
        case MacroType::AFTER_LAYER: return "AFTER_LAYER";
        case MacroType::ON_LAYER_CHANGE: return "ON_LAYER_CHANGE";
        case MacroType::BEFORE_PERIMETER: return "BEFORE_PERIMETER";
        case MacroType::AFTER_PERIMETER: return "AFTER_PERIMETER";
        case MacroType::BEFORE_INFILL: return "BEFORE_INFILL";
        case MacroType::AFTER_INFILL: return "AFTER_INFILL";
        case MacroType::BEFORE_SUPPORT: return "BEFORE_SUPPORT";
        case MacroType::AFTER_SUPPORT: return "AFTER_SUPPORT";
        case MacroType::ON_PAUSE: return "ON_PAUSE";
        case MacroType::ON_RESUME: return "ON_RESUME";
        case MacroType::ON_FILAMENT_CHANGE: return "ON_FILAMENT_CHANGE";
        case MacroType::ON_TOOL_CHANGE: return "ON_TOOL_CHANGE";
        case MacroType::ON_ERROR: return "ON_ERROR";
        case MacroType::ON_CANCEL: return "ON_CANCEL";
        case MacroType::BEFORE_END: return "BEFORE_END";
        case MacroType::AFTER_RETRACT: return "AFTER_RETRACT";
        case MacroType::BEFORE_COOLING: return "BEFORE_COOLING";
        case MacroType::AFTER_COOLING: return "AFTER_COOLING";
        case MacroType::BEFORE_MOVE_AWAY: return "BEFORE_MOVE_AWAY";
        case MacroType::AFTER_PRINT_COMPLETE: return "AFTER_PRINT_COMPLETE";
        default: return "UNKNOWN";
    }
}


std::map<std::string, std::string> create_variable_map(const MacroContext& context) {
    std::map<std::string, std::string> variables;
    
    // Print state
    variables["layer_index"] = std::to_string(context.layer_index);
    variables["total_layers"] = std::to_string(context.total_layers);
    variables["layer_height"] = std::to_string(context.layer_height);
    variables["current_z"] = std::to_string(context.current_z);
    variables["progress_percentage"] = std::to_string(static_cast<int>(context.progress_percentage));
    
    // Temperatures
    variables["nozzle_temperature"] = std::to_string(static_cast<int>(context.nozzle_temperature));
    variables["bed_temperature"] = std::to_string(static_cast<int>(context.bed_temperature));
    
    // Speeds
    variables["print_speed"] = std::to_string(static_cast<int>(context.print_speed));
    
    // Materials and printer
    variables["material_type"] = context.material_type;
    variables["printer_name"] = context.printer_name;
    
    // Position
    variables["current_x"] = std::to_string(context.current_x);
    variables["current_y"] = std::to_string(context.current_y);
    variables["current_z_pos"] = std::to_string(context.current_z_pos);
    variables["current_e"] = std::to_string(context.current_e);
    
    // Statistics
    variables["estimated_time"] = std::to_string(static_cast<int>(context.estimated_time / 60));
    variables["total_time"] = variables["estimated_time"];
    variables["time_remaining"] = std::to_string(static_cast<int>((context.estimated_time * (100.0 - context.progress_percentage) / 100.0) / 60));
    variables["filament_used"] = std::to_string(static_cast<int>(context.filament_used));
    variables["total_moves"] = std::to_string(context.total_moves);
    
    // Build volume
    variables["max_x"] = std::to_string(context.max_x);
    variables["max_y"] = std::to_string(context.max_y);
    variables["max_z"] = std::to_string(context.max_z);
    
    // Add custom variables
    for (const auto& custom : context.custom_variables) {
        variables[custom.first] = custom.second;
    }
    
    return variables;
}

bool should_execute_macro(const Macro& macro, const MacroContext& context) {
    // Check material filter
    if (!macro.material_filter.empty() && macro.material_filter != context.material_type) {
        return false;
    }
    
    // Check printer type filter
    if (!macro.printer_type_filter.empty()) {
        std::string lower_printer = context.printer_name;
        std::transform(lower_printer.begin(), lower_printer.end(), lower_printer.begin(), ::tolower);
        
        std::string lower_filter = macro.printer_type_filter;
        std::transform(lower_filter.begin(), lower_filter.end(), lower_filter.begin(), ::tolower);
        
        if (lower_printer.find(lower_filter) == std::string::npos) {
            return false;
        }
    }
    
    // TODO: Implement condition evaluation for more complex conditions
    
    return true;
}

} // namespace macro_utils

} // namespace turbo_snail::config