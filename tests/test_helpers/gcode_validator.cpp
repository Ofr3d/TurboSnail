/**
 * @file gcode_validator.cpp
 * @brief G-code validation utilities for TurboSnail testing
 */

#include "gcode_validator.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <map>
#include <set>

namespace turbo_snail {
namespace testing {

// GCodeValidationResult implementation
GCodeValidationResult::GCodeValidationResult()
    : is_valid(false)
    , total_lines(0)
    , movement_commands(0)
    , extrusion_commands(0)
    , temperature_commands(0)
    , layer_change_commands(0)
    , retraction_commands(0)
    , fan_commands(0)
    , has_proper_header(false)
    , has_proper_footer(false)
    , has_temperature_control(false)
    , has_extrusion(false)
    , has_movement(false)
    , estimated_print_time(0.0)
    , estimated_filament_usage(0.0) {
}

// G-code validation
GCodeValidationResult validate_gcode_file(const std::string& filename, const GCodeValidationParams& params) {
    GCodeValidationResult result;
    result.filename = filename;

    std::ifstream file(filename);
    if (!file.is_open()) {
        result.errors.push_back("Cannot open file: " + filename);
        return result;
    }

    std::string line;
    int line_number = 0;
    bool in_comment_block = false;

    // State tracking
    std::array<double, 3> current_position = {0.0, 0.0, 0.0};
    double current_extrusion = 0.0;
    double current_temp = 0.0;
    double current_bed_temp = 0.0;
    bool absolute_positioning = true;
    bool absolute_extrusion = true;
    bool heating_active = false;

    // Command tracking
    std::set<std::string> seen_commands;
    std::map<std::string, int> command_counts;

    while (std::getline(file, line)) {
        line_number++;
        result.total_lines++;

        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        if (line.empty()) {
            continue;
        }

        // Skip comments
        if (line[0] == ';') {
            // Check for specific comment markers
            if (line.find("LAYER:") != std::string::npos || line.find("layer") != std::string::npos) {
                result.layer_change_commands++;
            }
            continue;
        }

        // Parse G-code command
        std::string command;
        std::map<char, double> parameters;

        // Extract command
        size_t space_pos = line.find(' ');
        if (space_pos == std::string::npos) {
            command = line;
        } else {
            command = line.substr(0, space_pos);
            std::string params_str = line.substr(space_pos + 1);

            // Parse parameters
            std::istringstream param_stream(params_str);
            std::string param;
            while (param_stream >> param) {
                if (param.length() > 1 && std::isalpha(param[0])) {
                    char code = std::toupper(param[0]);
                    try {
                        double value = std::stod(param.substr(1));
                        parameters[code] = value;
                    } catch (const std::exception&) {
                        // Invalid parameter value
                        result.errors.push_back("Invalid parameter value in line " + std::to_string(line_number) + ": " + line);
                    }
                }
            }
        }

        // Track command usage
        seen_commands.insert(command);
        command_counts[command]++;

        // Validate command format
        if (!validate_gcode_command_format(command)) {
            result.errors.push_back("Invalid command format in line " + std::to_string(line_number) + ": " + command);
        }

        // Process specific commands
        if (command == "G0" || command == "G1") {
            result.movement_commands++;
            result.has_movement = true;

            // Update position
            if (parameters.count('X')) current_position[0] = parameters.at('X');
            if (parameters.count('Y')) current_position[1] = parameters.at('Y');
            if (parameters.count('Z')) current_position[2] = parameters.at('Z');

            // Check for extrusion
            if (parameters.count('E')) {
                double e_value = parameters.at('E');
                if (e_value > current_extrusion) {
                    result.extrusion_commands++;
                    result.has_extrusion = true;
                }
                current_extrusion = e_value;
            }

            // Estimate filament usage
            if (parameters.count('E') && parameters.count('E') > current_extrusion) {
                result.estimated_filament_usage += (parameters.at('E') - current_extrusion);
            }

        } else if (command == "G28") {
            // Homing command
            seen_commands.insert("homing");

        } else if (command == "G90") {
            absolute_positioning = true;

        } else if (command == "G91") {
            absolute_positioning = false;

        } else if (command == "M82") {
            absolute_extrusion = true;

        } else if (command == "M83") {
            absolute_extrusion = false;

        } else if (command == "M104" || command == "M109") {
            // Set hotend temperature
            result.temperature_commands++;
            result.has_temperature_control = true;
            heating_active = true;
            if (parameters.count('S')) {
                current_temp = parameters.at('S');
            }

        } else if (command == "M140" || command == "M190") {
            // Set bed temperature
            result.temperature_commands++;
            result.has_temperature_control = true;
            if (parameters.count('S')) {
                current_bed_temp = parameters.at('S');
            }

        } else if (command == "M106") {
            // Fan on
            result.fan_commands++;

        } else if (command == "M107") {
            // Fan off
            result.fan_commands++;

        } else if (command == "G92") {
            // Position reset
            if (parameters.count('E')) {
                current_extrusion = parameters.at('E');
            }

        } else if (command == "M84") {
            // Disable steppers (often in footer)
            seen_commands.insert("stepper_disable");

        } else if (command == "M104" && parameters.count('S') && parameters.at('S') == 0) {
            // Turn off hotend (often in footer)
            seen_commands.insert("hotend_off");

        } else if (command == "M140" && parameters.count('S') && parameters.at('S') == 0) {
            // Turn off bed (often in footer)
            seen_commands.insert("bed_off");
        }
    }

    // Check for proper header
    result.has_proper_header = seen_commands.count("G21") > 0 ||  // Set units to mm
                                 seen_commands.count("G90") > 0 ||  // Absolute positioning
                                 seen_commands.count("M82") > 0;   // Absolute extrusion

    // Check for proper footer
    result.has_proper_footer = seen_commands.count("hotend_off") > 0 ||
                              seen_commands.count("bed_off") > 0 ||
                              seen_commands.count("stepper_disable") > 0;

    // Validate structure
    validate_gcode_structure(result, params);

    // Calculate estimates
    calculate_gcode_estimates(result);

    // Set overall validity
    result.is_valid = result.errors.empty();

    return result;
}

// G-code command format validation
bool validate_gcode_command_format(const std::string& command) {
    if (command.empty()) {
        return false;
    }

    // Check if command starts with G or M (case insensitive)
    char first_char = std::toupper(command[0]);
    if (first_char != 'G' && first_char != 'M' && first_char != 'T') {
        return false;
    }

    // Check if the rest of the command is numeric
    if (command.length() > 1) {
        for (size_t i = 1; i < command.length(); ++i) {
            if (!std::isdigit(command[i]) && command[i] != '.') {
                return false;
            }
        }
    }

    return true;
}

// G-code structure validation
void validate_gcode_structure(GCodeValidationResult& result, const GCodeValidationParams& params) {
    // Basic validation checks
    if (!result.has_movement) {
        result.errors.push_back("No movement commands found");
    }

    if (params.require_extrusion && !result.has_extrusion) {
        result.errors.push_back("No extrusion commands found (required by validation params)");
    }

    if (params.require_temperature_control && !result.has_temperature_control) {
        result.errors.push_back("No temperature control commands found (required by validation params)");
    }

    if (!result.has_proper_header && params.require_proper_header) {
        result.errors.push_back("Missing proper G-code header");
    }

    if (!result.has_proper_footer && params.require_proper_footer) {
        result.errors.push_back("Missing proper G-code footer");
    }

    // Movement range validation
    if (params.max_coordinate_range > 0) {
        // This would require tracking min/max coordinates during parsing
        // For now, we'll skip this implementation
    }

    // Temperature range validation
    if (params.max_temperature > 0) {
        // This would require tracking actual temperature values during parsing
        // For now, we'll skip this implementation
    }

    // Speed validation
    if (params.max_feed_rate > 0) {
        // This would require parsing F parameters from movement commands
        // For now, we'll skip this implementation
    }
}

// Calculate G-code estimates
void calculate_gcode_estimates(GCodeValidationResult& result) {
    // Simple estimate based on number of movement commands
    // In a real implementation, this would use actual distances and feed rates

    // Rough print time estimate (very approximate)
    double base_time_per_move = 0.1; // seconds per movement command
    result.estimated_print_time = result.movement_commands * base_time_per_move;

    // Add time for temperature commands
    result.estimated_print_time += result.temperature_commands * 5.0; // 5 seconds per temp command

    // Add time for layer changes
    result.estimated_print_time += result.layer_change_commands * 2.0; // 2 seconds per layer change

    // Filament usage estimate (very approximate)
    // Convert to mm (assuming 1.75mm filament)
    result.estimated_filament_usage *= 1.75 * 1.75 * 3.14159 / 4.0; // cross-sectional area
}

// G-code comparison
GCodeComparisonResult compare_gcode_files(const std::string& file1, const std::string& file2) {
    GCodeComparisonResult result;

    auto validation1 = validate_gcode_file(file1);
    auto validation2 = validate_gcode_file(file2);

    result.file1_valid = validation1.is_valid;
    result.file2_valid = validation2.is_valid;
    result.file1_lines = validation1.total_lines;
    result.file2_lines = validation2.total_lines;
    result.file1_movement_commands = validation1.movement_commands;
    result.file2_movement_commands = validation2.movement_commands;

    if (!validation1.is_valid || !validation2.is_valid) {
        result.are_similar = false;
        result.differences.push_back("One or both files are invalid G-code");
        return result;
    }

    // Compare basic statistics
    double line_diff_ratio = std::abs(static_cast<double>(validation1.total_lines) - validation2.total_lines) /
                            std::max(validation1.total_lines, validation2.total_lines);

    double move_diff_ratio = std::abs(static_cast<double>(validation1.movement_commands) - validation2.movement_commands) /
                            std::max(validation1.movement_commands, validation2.movement_commands);

    // Similarity threshold (10% difference allowed)
    const double similarity_threshold = 0.1;

    result.are_similar = (line_diff_ratio <= similarity_threshold) && (move_diff_ratio <= similarity_threshold);

    if (!result.are_similar) {
        result.differences.push_back("Files differ significantly in size or complexity");
        if (line_diff_ratio > similarity_threshold) {
            result.differences.push_back("Line count differs by " + std::to_string(line_diff_ratio * 100) + "%");
        }
        if (move_diff_ratio > similarity_threshold) {
            result.differences.push_back("Movement command count differs by " + std::to_string(move_diff_ratio * 100) + "%");
        }
    }

    return result;
}

// G-code optimization suggestions
std::vector<GCodeOptimizationSuggestion> suggest_gcode_optimizations(const std::string& filename) {
    std::vector<GCodeOptimizationSuggestion> suggestions;

    auto validation = validate_gcode_file(filename);

    if (!validation.is_valid) {
        suggestions.push_back({
            "Fix G-code errors",
            "The file contains errors that should be fixed before optimization",
            "High"
        });
        return suggestions;
    }

    // Check for redundant temperature commands
    if (validation.temperature_commands > validation.layer_change_commands + 2) {
        suggestions.push_back({
            "Reduce redundant temperature commands",
            "Consider consolidating temperature settings to reduce command count",
            "Medium"
        });
    }

    // Check for lack of retraction commands
    if (validation.extrusion_commands > 100 && validation.retraction_commands == 0) {
        suggestions.push_back({
            "Add retraction commands",
            "Consider adding retraction for better print quality",
            "Medium"
        });
    }

    // Check for missing fan control
    if (validation.layer_change_commands > 5 && validation.fan_commands == 0) {
        suggestions.push_back({
            "Add cooling fan control",
            "Consider adding fan commands for better layer cooling",
            "Low"
        });
    }

    // Check for inefficient movement
    double moves_per_line = static_cast<double>(validation.movement_commands) / validation.total_lines;
    if (moves_per_line < 0.3) {
        suggestions.push_back({
            "Optimize movement efficiency",
            "Consider optimizing toolpaths to reduce travel movements",
            "Medium"
        });
    }

    return suggestions;
}

// Utility functions
std::vector<std::string> parse_gcode_commands(const std::string& filename) {
    std::vector<std::string> commands;
    std::ifstream file(filename);
    std::string line;

    while (std::getline(file, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        if (!line.empty() && line[0] != ';') {
            commands.push_back(line);
        }
    }

    return commands;
}

std::map<std::string, int> count_gcode_commands(const std::string& filename) {
    std::map<std::string, int> command_counts;
    auto commands = parse_gcode_commands(filename);

    for (const auto& command : commands) {
        // Extract just the command part (before parameters)
        size_t space_pos = command.find(' ');
        std::string cmd = (space_pos == std::string::npos) ? command : command.substr(0, space_pos);
        command_counts[cmd]++;
    }

    return command_counts;
}

bool is_gcode_comment(const std::string& line) {
    return line.empty() || line[0] == ';';
}

std::string extract_gcode_command(const std::string& line) {
    std::string trimmed = line;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));

    size_t space_pos = trimmed.find(' ');
    if (space_pos == std::string::npos) {
        return trimmed;
    } else {
        return trimmed.substr(0, space_pos);
    }
}

} // namespace testing
} // namespace turbo_snail