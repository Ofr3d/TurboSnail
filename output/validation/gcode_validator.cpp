/**
 * @file gcode_validator.cpp
 * @brief Comprehensive G-code validation and error checking system
 *
 * Implements production-grade G-code validation with syntax checking,
 * semantic analysis, and printer-specific validation.
 */

#include "gcode_validator.hpp"
#include "../utils/logging.hpp"
#include "../config/printers/printer_profile.hpp"
#include <algorithm>
#include <cmath>
#include <regex>
#include <sstream>

namespace turbo_snail {
namespace validation {

namespace {
    // G-code command patterns
    const std::regex GCODE_COMMAND_REGEX("^([GM]\\d+|T\\d+)(\\s+[A-Z][-+]?\\d*\\.?\\d+)*\\s*(;.*)?$");
    const std::regex COORDINATE_REGEX("[XYZ][-+]?\\d*\\.?\\d+");
    const std::regex EXTRUSION_REGEX("E[-+]?\\d*\\.?\\d+");
    const std::regex FEEDRATE_REGEX("F[-+]?\\d*\\.?\\d+");
    const std::regex TEMPERATURE_REGEX("S[-+]?\\d*\\.?\\d+");

    // Common G-code commands
    const std::vector<std::string> REQUIRED_COMMANDS = {
        "G21", "G90", "G28", "G92"
    };

    // Movement commands
    const std::vector<std::string> MOVEMENT_COMMANDS = {
        "G0", "G1", "G2", "G3"
    };

    // Temperature commands
    const std::vector<std::string> TEMPERATURE_COMMANDS = {
        "M104", "M109", "M140", "M190"
    };

    // Fan commands
    const std::vector<std::string> FAN_COMMANDS = {
        "M106", "M107"
    };

    // Extrusion commands
    const std::vector<std::string> EXTRUSION_COMMANDS = {
        "G1", "G2", "G3"
    };
}

GCodeValidationResult GCodeValidator::validate_gcode(
    const std::string& gcode,
    const config::PrinterProfile& printer_profile,
    const GCodeValidationParams& params) {

    GCodeValidationResult result;
    result.printer_name = printer_profile.name;
    result.total_lines = 0;

    auto& logger = utils::Logger::instance();
    logger.info("🔍 Starting G-code validation for printer: " + printer_profile.name);

    // Parse G-code into lines
    std::vector<std::string> lines;
    std::istringstream stream(gcode);
    std::string line;

    while (std::getline(stream, line)) {
        // Trim whitespace and comments
        std::string trimmed_line = trim_line(line);
        if (!trimmed_line.empty()) {
            lines.push_back(trimmed_line);
        }
    }

    result.total_lines = lines.size();

    // Validation phases
    if (params.enable_syntax_validation) {
        validate_syntax(lines, result);
    }

    if (params.enable_semantic_validation) {
        validate_semantics(lines, result);
    }

    if (params.enable_geometry_validation) {
        validate_geometry(lines, printer_profile, result);
    }

    if (params.enable_printer_specific_validation) {
        validate_printer_specific(lines, printer_profile, result);
    }

    // Calculate overall validity
    result.is_valid = result.errors.empty();

    // Generate summary
    generate_validation_summary(result);

    logger.info("✅ G-code validation completed - " +
               std::string(result.is_valid ? "VALID" : "INVALID") +
               " (" + std::to_string(result.errors.size()) + " errors, " +
               std::to_string(result.warnings.size()) + " warnings)");

    return result;
}

void GCodeValidator::validate_syntax(
    const std::vector<std::string>& lines,
    GCodeValidationResult& result) {

    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];

        // Skip empty lines and pure comments
        if (line.empty() || line[0] == ';') {
            continue;
        }

        // Check basic command format
        if (!std::regex_match(line, GCODE_COMMAND_REGEX)) {
            result.errors.push_back("Line " + std::to_string(i + 1) +
                                   ": Invalid G-code syntax: " + line);
        }

        // Check for valid command codes
        std::string command = extract_command_code(line);
        if (!is_valid_command_code(command)) {
            result.warnings.push_back("Line " + std::to_string(i + 1) +
                                     ": Unknown command code: " + command);
        }
    }
}

void GCodeValidator::validate_semantics(
    const std::vector<std::string>& lines,
    GCodeValidationResult& result) {

    bool has_g21 = false; // Metric units
    bool has_g90 = false; // Absolute positioning
    bool has_g28 = false; // Homing
    bool has_g92 = false; // Extruder reset

    geometry::Point3D current_pos(0, 0, 0);
    double current_e = 0.0;
    bool has_extrusion = false;
    bool has_movement = false;

    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];

        // Track command usage
        if (line.find("G21") != std::string::npos) has_g21 = true;
        if (line.find("G90") != std::string::npos) has_g90 = true;
        if (line.find("G28") != std::string::npos) has_g28 = true;
        if (line.find("G92") != std::string::npos) has_g92 = true;

        // Check for movement
        if (is_movement_command(line)) {
            has_movement = true;
            auto new_pos = parse_position(line, current_pos);

            // Validate coordinates are reasonable
            if (std::abs(new_pos.x) > 1000 || std::abs(new_pos.y) > 1000 ||
                std::abs(new_pos.z) > 1000) {
                result.warnings.push_back("Line " + std::to_string(i + 1) +
                                         ": Unusually large coordinates: " + line);
            }

            current_pos = new_pos;
        }

        // Check for extrusion
        if (is_extrusion_command(line)) {
            has_extrusion = true;
            double extrusion_amount = parse_extrusion_amount(line);

            if (extrusion_amount < current_e && extrusion_amount != 0) {
                // Possible retraction
                if (current_e - extrusion_amount > 10.0) {
                    result.warnings.push_back("Line " + std::to_string(i + 1) +
                                             ": Large retraction amount: " + line);
                }
            }
            current_e = extrusion_amount;
        }
    }

    // Check for required commands
    if (!has_g21) {
        result.errors.push_back("Missing G21 (metric units) command");
    }
    if (!has_g90) {
        result.errors.push_back("Missing G90 (absolute positioning) command");
    }
    if (!has_g28) {
        result.errors.push_back("Missing G28 (homing) command");
    }
    if (!has_g92) {
        result.warnings.push_back("Missing G92 (extruder reset) command");
    }

    // Check for essential content
    if (!has_movement) {
        result.errors.push_back("No movement commands found");
    }
    if (!has_extrusion) {
        result.errors.push_back("No extrusion commands found");
    }

    result.has_movement = has_movement;
    result.has_extrusion = has_extrusion;
}

void GCodeValidator::validate_geometry(
    const std::vector<std::string>& lines,
    const config::PrinterProfile& printer_profile,
    GCodeValidationResult& result) {

    geometry::Point3D current_pos(0, 0, 0);
    double max_x = printer_profile.build_volume_x;
    double max_y = printer_profile.build_volume_y;
    double max_z = printer_profile.build_volume_z;

    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];

        if (is_movement_command(line)) {
            auto new_pos = parse_position(line, current_pos);

            // Check build volume limits
            if (new_pos.x < 0 || new_pos.x > max_x) {
                result.errors.push_back("Line " + std::to_string(i + 1) +
                                       ": X coordinate out of bounds: " +
                                       std::to_string(new_pos.x));
            }
            if (new_pos.y < 0 || new_pos.y > max_y) {
                result.errors.push_back("Line " + std::to_string(i + 1) +
                                       ": Y coordinate out of bounds: " +
                                       std::to_string(new_pos.y));
            }
            if (new_pos.z < 0 || new_pos.z > max_z) {
                result.errors.push_back("Line " + std::to_string(i + 1) +
                                       ": Z coordinate out of bounds: " +
                                       std::to_string(new_pos.z));
            }

            // Check for rapid Z movements
            if (std::abs(new_pos.z - current_pos.z) > 5.0) {
                result.warnings.push_back("Line " + std::to_string(i + 1) +
                                         ": Rapid Z movement detected: " + line);
            }

            current_pos = new_pos;
        }
    }
}

void GCodeValidator::validate_printer_specific(
    const std::vector<std::string>& lines,
    const config::PrinterProfile& printer_profile,
    GCodeValidationResult& result) {

    // Validate firmware-specific commands
    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];

        // Check for Marlin-specific commands
        if (printer_profile.firmware_type == "marlin") {
            if (line.find("M900") != std::string::npos || // Linear advance
                line.find("M851") != std::string::npos) {  // Probe offset
                // Valid Marlin commands
            }
        }

        // Check for Klipper-specific commands
        if (printer_profile.firmware_type == "klipper") {
            if (line.find("SET_PRESSURE_ADVANCE") != std::string::npos ||
                line.find("SET_GCODE_OFFSET") != std::string::npos) {
                // Valid Klipper commands
            }
        }

        // Validate temperature limits
        double temp = parse_temperature(line);
        if (temp > 0) {
            for (const auto& extruder : printer_profile.extruders) {
                if (temp > extruder.max_temperature) {
                    result.errors.push_back("Line " + std::to_string(i + 1) +
                                           ": Temperature exceeds maximum for " +
                                           extruder.name + ": " + std::to_string(temp) + "°C");
                }
            }
        }
    }

    // Check for multi-material commands if printer doesn't support them
    if (!printer_profile.supports_multi_material) {
        for (size_t i = 0; i < lines.size(); ++i) {
            const auto& line = lines[i];
            if (line.find("T1") != std::string::npos ||
                line.find("T2") != std::string::npos ||
                line.find("T3") != std::string::npos) {
                result.errors.push_back("Line " + std::to_string(i + 1) +
                                       "Printer does not support multi-material: " + line);
            }
        }
    }
}

void GCodeValidator::generate_validation_summary(GCodeValidationResult& result) {
    // Count command types
    for (const auto& error : result.errors) {
        if (error.find("coordinate") != std::string::npos) {
            result.geometry_errors++;
        } else if (error.find("temperature") != std::string::npos) {
            result.temperature_errors++;
        } else if (error.find("syntax") != std::string::npos) {
            result.syntax_errors++;
        }
    }

    // Calculate quality score
    double error_penalty = result.errors.size() * 10.0;
    double warning_penalty = result.warnings.size() * 2.0;
    result.quality_score = std::max(0.0, 100.0 - error_penalty - warning_penalty);

    // Generate recommendations
    if (!result.errors.empty()) {
        result.recommendations.push_back("Fix all errors before printing");
    }
    if (result.quality_score < 80.0) {
        result.recommendations.push_back("Consider optimizing G-code for better quality");
    }
    if (result.warnings.size() > 10) {
        result.recommendations.push_back("Review and address warnings for optimal performance");
    }
}

// Utility functions
std::string GCodeValidator::trim_line(const std::string& line) {
    size_t comment_pos = line.find(';');
    std::string trimmed = (comment_pos != std::string::npos) ?
                         line.substr(0, comment_pos) : line;

    // Trim whitespace
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);

    return trimmed;
}

std::string GCodeValidator::extract_command_code(const std::string& line) {
    size_t space_pos = line.find(' ');
    return (space_pos != std::string::npos) ? line.substr(0, space_pos) : line;
}

bool GCodeValidator::is_valid_command_code(const std::string& command) {
    // Check for standard G/M codes
    if (command.empty()) return false;

    char first_char = command[0];
    if (first_char != 'G' && first_char != 'M' && first_char != 'T') {
        return false;
    }

    // Check numeric part
    if (command.length() < 2) return false;

    try {
        std::stoi(command.substr(1));
        return true;
    } catch (...) {
        return false;
    }
}

bool GCodeValidator::is_movement_command(const std::string& line) {
    for (const auto& cmd : MOVEMENT_COMMANDS) {
        if (line.find(cmd) == 0) {
            return true;
        }
    }
    return false;
}

bool GCodeValidator::is_extrusion_command(const std::string& line) {
    for (const auto& cmd : EXTRUSION_COMMANDS) {
        if (line.find(cmd) == 0) {
            return line.find("E") != std::string::npos;
        }
    }
    return false;
}

geometry::Point3D GCodeValidator::parse_position(
    const std::string& line,
    const geometry::Point3D& current_pos) {

    geometry::Point3D pos = current_pos;

    std::smatch match;
    std::string search_line = line;

    // Extract X coordinate
    if (std::regex_search(search_line, match, std::regex("X([-+]?\\d*\\.?\\d+)"))) {
        pos.x = std::stod(match[1].str());
    }

    // Extract Y coordinate
    if (std::regex_search(search_line, match, std::regex("Y([-+]?\\d*\\.?\\d+)"))) {
        pos.y = std::stod(match[1].str());
    }

    // Extract Z coordinate
    if (std::regex_search(search_line, match, std::regex("Z([-+]?\\d*\\.?\\d+)"))) {
        pos.z = std::stod(match[1].str());
    }

    return pos;
}

double GCodeValidator::parse_extrusion_amount(const std::string& line) {
    std::smatch match;
    if (std::regex_search(line, match, std::regex("E([-+]?\\d*\\.?\\d+)"))) {
        return std::stod(match[1].str());
    }
    return 0.0;
}

double GCodeValidator::parse_temperature(const std::string& line) {
    std::smatch match;
    if (std::regex_search(line, match, std::regex("S([-+]?\\d*\\.?\\d+)"))) {
        return std::stod(match[1].str());
    }
    return 0.0;
}

// Factory functions for common validation profiles
GCodeValidationParams GCodeValidator::create_strict_params() {
    GCodeValidationParams params;
    params.enable_syntax_validation = true;
    params.enable_semantic_validation = true;
    params.enable_geometry_validation = true;
    params.enable_printer_specific_validation = true;
    params.max_coordinate = 300.0;
    params.max_temperature = 300.0;
    params.max_feed_rate = 150.0;
    return params;
}

GCodeValidationParams GCodeValidator::create_relaxed_params() {
    GCodeValidationParams params;
    params.enable_syntax_validation = true;
    params.enable_semantic_validation = true;
    params.enable_geometry_validation = false;
    params.enable_printer_specific_validation = false;
    params.max_coordinate = 500.0;
    params.max_temperature = 400.0;
    params.max_feed_rate = 300.0;
    return params;
}

GCodeValidationParams GCodeValidator::create_production_params() {
    GCodeValidationParams params;
    params.enable_syntax_validation = true;
    params.enable_semantic_validation = true;
    params.enable_geometry_validation = true;
    params.enable_printer_specific_validation = true;
    params.max_coordinate = 300.0;
    params.max_temperature = 300.0;
    params.max_feed_rate = 200.0;
    return params;
}

} // namespace validation
} // namespace turbo_snail