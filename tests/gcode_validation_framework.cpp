/**
 * @file gcode_validation_framework.cpp
 * @brief Implementation of the G-code Validation Framework
 */

#include "gcode_validation_framework.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <map>

namespace turbo_snail {
namespace qa {

// Initialize static member
std::unordered_map<std::string, PrinterLimits> PrinterProfileDatabase::profiles_;

GCodeValidationFramework::GCodeValidationFramework(const GCodeValidationConfig& config)
    : config_(config) {
    initialize_patterns();
    load_default_profiles();
}

void GCodeValidationFramework::initialize_patterns() {
    // G-code command patterns
    gcode_patterns_ = {
        std::regex(R"(^G0\s+)"),                    // G0 - Rapid move
        std::regex(R"(^G1\s+)"),                    // G1 - Linear move
        std::regex(R"(^G2\s+)"),                    // G2 - Arc move CW
        std::regex(R"(^G3\s+)"),                    // G3 - Arc move CCW
        std::regex(R"(^G4\s+)"),                    // G4 - Dwell
        std::regex(R"(^G10\s+)"),                   // G10 - Retract
        std::regex(R"(^G11\s+)"),                   // G11 - Unretract
        std::regex(R"(^G20\s*)"),                   // G20 - Inches
        std::regex(R"(^G21\s*)"),                   // G21 - Millimeters
        std::regex(R"(^G28\s+)"),                   // G28 - Home
        std::regex(R"(^G29\s+)"),                   // G29 - Auto bed leveling
        std::regex(R"(^G90\s*)"),                   // G90 - Absolute
        std::regex(R"(^G91\s*)"),                   // G91 - Relative
        std::regex(R"(^G92\s+)"),                   // G92 - Set position
        std::regex(R"(^M104\s+)"),                  // M104 - Set extruder temp
        std::regex(R"(^M106\s+)"),                  // M106 - Set fan speed
        std::regex(R"(^M109\s+)"),                  // M109 - Wait for extruder temp
        std::regex(R"(^M140\s+)"),                  // M140 - Set bed temp
        std::regex(R"(^M190\s+)"),                  // M190 - Wait for bed temp
        std::regex(R"(^M82\s*)"),                   // M82 - Absolute extrusion
        std::regex(R"(^M83\s*)"),                   // M83 - Relative extrusion
        std::regex(R"(^T[0-9]+\s*)"),               // Tn - Tool change
        std::regex(R"(^;.*)"),                      // Comment
        std::regex(R"(^\s*$)"),                     // Empty line
        std::regex(R"(^([GM][0-9]+)\s+)"),          // Generic G/M command
    };
}

void GCodeValidationFramework::load_default_profiles() {
    printer_profiles_ = PrinterProfileDatabase::get_all_profiles();
}

GCodeAnalysis GCodeValidationFramework::validate_gcode(const std::string& gcode_content,
                                                       const PrinterLimits& printer_limits) {
    GCodeAnalysis analysis;

    if (gcode_content.empty()) {
        GCodeValidationIssue issue;
        issue.line_number = 0;
        issue.severity = ValidationSeverity::CRITICAL;
        issue.message = "Empty G-code content";
        add_issue(analysis, issue);
        analysis.is_valid = false;
        return analysis;
    }

    std::istringstream stream(gcode_content);
    return validate_gcode_stream(stream, printer_limits);
}

GCodeAnalysis GCodeValidationFramework::validate_gcode_file(const std::string& file_path,
                                                            const PrinterLimits& printer_limits) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        GCodeAnalysis analysis;
        GCodeValidationIssue issue;
        issue.line_number = 0;
        issue.severity = ValidationSeverity::CRITICAL;
        issue.message = "Cannot open G-code file: " + file_path;
        add_issue(analysis, issue);
        analysis.is_valid = false;
        return analysis;
    }

    return validate_gcode_stream(file, printer_limits);
}

GCodeAnalysis GCodeValidationFramework::validate_gcode_stream(std::istream& gcode_stream,
                                                             const PrinterLimits& printer_limits) {
    GCodeAnalysis analysis;
    std::string line;
    int line_number = 0;

    // Position tracking for travel distance calculation
    double current_x = 0.0, current_y = 0.0, current_z = 0.0;
    double current_e = 0.0;
    bool absolute_positioning = true;
    bool absolute_extrusion = true;

    while (std::getline(gcode_stream, line)) {
        line_number++;
        analysis.total_lines++;

        // Parse the line
        GCodeCommand command = parse_gcode_line(line, line_number);
        if (!command.is_valid) {
            continue;
        }

        // Update command counts
        if (command.type < 50) {
            analysis.command_counts[static_cast<int>(command.type)]++;
        }

        // Perform validation
        if (config_.check_syntax) {
            validate_syntax(command, analysis);
        }

        if (config_.check_printability) {
            validate_printability(command, analysis, printer_limits);
        }

        if (config_.check_printer_limits) {
            validate_printer_limits(command, analysis, printer_limits);
        }

        if (config_.check_parameter_ranges) {
            validate_parameter_ranges(command, analysis, printer_limits);
        }

        // Analyze performance and calculate metrics
        analyze_performance(command, analysis);

        // Update position tracking for distance calculations
        if (command.type == GCodeCommandType::G0 || command.type == GCodeCommandType::G1) {
            double x = current_x, y = current_y, z = current_z;

            auto x_it = command.parameters.find("X");
            auto y_it = command.parameters.find("Y");
            auto z_it = command.parameters.find("Z");

            if (x_it != command.parameters.end()) {
                x = absolute_positioning ? x_it->second : current_x + x_it->second;
            }
            if (y_it != command.parameters.end()) {
                y = absolute_positioning ? y_it->second : current_y + y_it->second;
            }
            if (z_it != command.parameters.end()) {
                z = absolute_positioning ? z_it->second : current_z + z_it->second;
            }

            // Calculate travel distance (only for moves without extrusion)
            auto e_it = command.parameters.find("E");
            if (e_it == command.parameters.end()) {
                double distance = std::sqrt(std::pow(x - current_x, 2) +
                                         std::pow(y - current_y, 2) +
                                         std::pow(z - current_z, 2));
                analysis.total_travel_distance_mm += distance;
            }

            current_x = x;
            current_y = y;
            current_z = z;

            // Update feedrate statistics
            auto f_it = command.parameters.find("F");
            if (f_it != command.parameters.end()) {
                double feedrate = f_it->second / 60.0; // Convert mm/min to mm/s
                analysis.min_feedrate = std::min(analysis.min_feedrate, feedrate);
                analysis.max_feedrate = std::max(analysis.max_feedrate, feedrate);
            }
        }

        // Track extrusion
        if (command.type == GCodeCommandType::G1) {
            auto e_it = command.parameters.find("E");
            if (e_it != command.parameters.end()) {
                double e = absolute_extrusion ? e_it->second : current_e + e_it->second;
                double extrusion_distance = std::abs(e - current_e);
                analysis.total_extrusion_distance_mm += extrusion_distance;
                current_e = e;
            }
        }

        // Handle positioning mode changes
        if (command.type == GCodeCommandType::G90) {
            absolute_positioning = true;
        } else if (command.type == GCodeCommandType::G91) {
            absolute_positioning = false;
        } else if (command.type == GCodeCommandType::M82) {
            absolute_extrusion = true;
        } else if (command.type == GCodeCommandType::M83) {
            absolute_extrusion = false;
        }
    }

    // Post-processing analysis
    if (config_.estimate_print_time) {
        estimate_print_time(analysis);
    }

    if (config_.estimate_filament_usage) {
        estimate_filament_usage(analysis);
    }

    if (config_.check_layer_consistency) {
        analyze_layer_consistency(analysis);
    }

    // Calculate average feedrate
    if (analysis.max_feedrate > 0) {
        analysis.avg_feedrate = (analysis.min_feedrate + analysis.max_feedrate) / 2.0;
    }

    // Determine overall validity
    auto critical_issues = std::count_if(analysis.issues.begin(), analysis.issues.end(),
        [](const GCodeValidationIssue& issue) {
            return issue.severity == ValidationSeverity::CRITICAL;
        });

    auto error_issues = std::count_if(analysis.issues.begin(), analysis.issues.end(),
        [](const GCodeValidationIssue& issue) {
            return issue.severity == ValidationSeverity::ERROR;
        });

    analysis.is_valid = (critical_issues == 0);
    analysis.is_printable = (critical_issues == 0 && error_issues == 0);

    // Generate overall assessment
    if (analysis.issues.empty()) {
        analysis.overall_assessment = "G-code is valid and printable. No issues detected.";
    } else if (analysis.is_valid) {
        analysis.overall_assessment = "G-code is valid but has " + std::to_string(analysis.issues.size()) +
                                    " warnings that should be reviewed.";
    } else {
        analysis.overall_assessment = "G-code has " + std::to_string(critical_issues) +
                                    " critical issues that must be fixed before printing.";
    }

    return analysis;
}

GCodeCommand GCodeValidationFramework::parse_gcode_line(const std::string& line, int line_number) {
    GCodeCommand command;
    command.line_number = line_number;
    command.raw_command = line;

    // Remove leading/trailing whitespace
    std::string trimmed_line = line;
    trimmed_line.erase(0, trimmed_line.find_first_not_of(" \t"));
    trimmed_line.erase(trimmed_line.find_last_not_of(" \t"));

    if (trimmed_line.empty()) {
        command.type = GCodeCommandType::EMPTY;
        command.is_valid = true;
        return command;
    }

    // Check for comments
    if (trimmed_line[0] == ';') {
        command.type = GCodeCommandType::COMMENT;
        command.comment = trimmed_line.substr(1);
        command.is_valid = true;
        return command;
    }

    // Extract command and parameters
    size_t space_pos = trimmed_line.find(' ');
    std::string cmd_part = space_pos == std::string::npos ? trimmed_line : trimmed_line.substr(0, space_pos);
    std::string param_part = space_pos == std::string::npos ? "" : trimmed_line.substr(space_pos + 1);

    // Remove comment from parameters
    size_t comment_pos = param_part.find(';');
    if (comment_pos != std::string::npos) {
        command.comment = param_part.substr(comment_pos + 1);
        param_part = param_part.substr(0, comment_pos);
    }

    command.type = detect_command_type(cmd_part);
    command.parameters = parse_parameters(param_part);
    command.is_valid = (command.type != GCodeCommandType::CUSTOM);

    return command;
}

GCodeCommandType GCodeValidationFramework::detect_command_type(const std::string& command) const {
    if (command == "G0") return GCodeCommandType::G0;
    if (command == "G1") return GCodeCommandType::G1;
    if (command == "G2") return GCodeCommandType::G2;
    if (command == "G3") return GCodeCommandType::G3;
    if (command == "G4") return GCodeCommandType::G4;
    if (command == "G10") return GCodeCommandType::G10;
    if (command == "G11") return GCodeCommandType::G11;
    if (command == "G20") return GCodeCommandType::G20;
    if (command == "G21") return GCodeCommandType::G21;
    if (command == "G28") return GCodeCommandType::G28;
    if (command == "G29") return GCodeCommandType::G29;
    if (command == "G90") return GCodeCommandType::G90;
    if (command == "G91") return GCodeCommandType::G91;
    if (command == "G92") return GCodeCommandType::G92;
    if (command == "M104") return GCodeCommandType::M104;
    if (command == "M106") return GCodeCommandType::M106;
    if (command == "M109") return GCodeCommandType::M109;
    if (command == "M140") return GCodeCommandType::M140;
    if (command == "M190") return GCodeCommandType::M190;
    if (command == "M82") return GCodeCommandType::M82;
    if (command == "M83") return GCodeCommandType::M83;

    // Tool change commands
    if (command.size() >= 2 && command[0] == 'T' && std::isdigit(command[1])) {
        int tool_num = std::stoi(command.substr(1));
        if (tool_num == 0) return GCodeCommandType::T0;
        if (tool_num == 1) return GCodeCommandType::T1;
    }

    return GCodeCommandType::CUSTOM;
}

std::unordered_map<std::string, double> GCodeValidationFramework::parse_parameters(const std::string& param_str) const {
    std::unordered_map<std::string, double> parameters;
    if (param_str.empty()) {
        return parameters;
    }

    std::istringstream stream(param_str);
    std::string param;

    while (stream >> param) {
        if (param.size() >= 2 && std::isalpha(param[0])) {
            std::string key(1, param[0]);
            try {
                double value = std::stod(param.substr(1));
                parameters[key] = value;
            } catch (const std::exception&) {
                // Invalid parameter value, skip it
            }
        }
    }

    return parameters;
}

void GCodeValidationFramework::validate_syntax(const GCodeCommand& command, GCodeAnalysis& analysis) {
    if (command.type == GCodeCommandType::CUSTOM) {
        GCodeValidationIssue issue;
        issue.line_number = command.line_number;
        issue.line_content = command.raw_command;
        issue.severity = ValidationSeverity::WARNING;
        issue.message = "Unknown or custom G-code command detected";
        issue.command = command.raw_command;
        issue.suggested_fix = "Verify this command is supported by your printer firmware";
        add_issue(analysis, issue);
    }

    // Check for invalid parameter combinations
    if (command.type == GCodeCommandType::G0 || command.type == GCodeCommandType::G1) {
        bool has_movement = command.parameters.find("X") != command.parameters.end() ||
                           command.parameters.find("Y") != command.parameters.end() ||
                           command.parameters.find("Z") != command.parameters.end();

        bool has_extrusion = command.parameters.find("E") != command.parameters.end();

        if (!has_movement && !has_extrusion) {
            GCodeValidationIssue issue;
            issue.line_number = command.line_number;
            issue.line_content = command.raw_command;
            issue.severity = ValidationSeverity::WARNING;
            issue.message = "Movement command without position or extrusion parameters";
            issue.command = command.raw_command;
            issue.suggested_fix = "Add position parameters (X, Y, Z) or extrusion parameter (E)";
            add_issue(analysis, issue);
        }
    }
}

void GCodeValidationFramework::validate_printability(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                      const PrinterLimits& limits) {
    switch (command.type) {
        case GCodeCommandType::G0:
        case GCodeCommandType::G1:
            validate_move_command(command, analysis, limits);
            break;
        case GCodeCommandType::M104:
        case GCodeCommandType::M109:
            validate_temperature_command(command, analysis, limits);
            break;
        case GCodeCommandType::M106:
            validate_fan_command(command, analysis, limits);
            break;
        case GCodeCommandType::M140:
        case GCodeCommandType::M190:
            validate_temperature_command(command, analysis, limits);
            break;
        case GCodeCommandType::M82:
        case GCodeCommandType::M83:
            validate_positioning_command(command, analysis, limits);
            break;
        default:
            break;
    }
}

void GCodeValidationFramework::validate_printer_limits(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                     const PrinterLimits& limits) {
    switch (command.type) {
        case GCodeCommandType::G0:
        case GCodeCommandType::G1:
            // Check position limits
            auto x_it = command.parameters.find("X");
            auto y_it = command.parameters.find("Y");
            auto z_it = command.parameters.find("Z");

            if (x_it != command.parameters.end()) {
                if (std::abs(x_it->second) > limits.max_x) {
                    GCodeValidationIssue issue;
                    issue.line_number = command.line_number;
                    issue.line_content = command.raw_command;
                    issue.severity = ValidationSeverity::ERROR;
                    issue.message = "X position exceeds printer limits";
                    issue.command = command.raw_command;
                    issue.parameter = "X";
                    issue.suggested_fix = "Keep X position within ±" + std::to_string(limits.max_x) + "mm";
                    add_issue(analysis, issue);
                }
            }

            if (y_it != command.parameters.end()) {
                if (std::abs(y_it->second) > limits.max_y) {
                    GCodeValidationIssue issue;
                    issue.line_number = command.line_number;
                    issue.line_content = command.raw_command;
                    issue.severity = ValidationSeverity::ERROR;
                    issue.message = "Y position exceeds printer limits";
                    issue.command = command.raw_command;
                    issue.parameter = "Y";
                    issue.suggested_fix = "Keep Y position within ±" + std::to_string(limits.max_y) + "mm";
                    add_issue(analysis, issue);
                }
            }

            if (z_it != command.parameters.end()) {
                if (z_it->second < 0 || z_it->second > limits.max_z) {
                    GCodeValidationIssue issue;
                    issue.line_number = command.line_number;
                    issue.line_content = command.raw_command;
                    issue.severity = ValidationSeverity::ERROR;
                    issue.message = "Z position exceeds printer limits";
                    issue.command = command.raw_command;
                    issue.parameter = "Z";
                    issue.suggested_fix = "Keep Z position within 0 to " + std::to_string(limits.max_z) + "mm";
                    add_issue(analysis, issue);
                }
            }

            // Check feedrate limits
            auto f_it = command.parameters.find("F");
            if (f_it != command.parameters.end()) {
                double feedrate_mm_s = f_it->second / 60.0; // Convert to mm/s
                if (feedrate_mm_s > limits.max_feedrate) {
                    GCodeValidationIssue issue;
                    issue.line_number = command.line_number;
                    issue.line_content = command.raw_command;
                    issue.severity = ValidationSeverity::WARNING;
                    issue.message = "Feedrate exceeds printer limits";
                    issue.command = command.raw_command;
                    issue.parameter = "F";
                    issue.suggested_fix = "Reduce feedrate to " + std::to_string(limits.max_feedrate * 60) + "mm/min or less";
                    add_issue(analysis, issue);
                }
            }
            break;

        default:
            break;
    }
}

void GCodeValidationFramework::validate_parameter_ranges(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                         const PrinterLimits& limits) {
    // Validate temperature ranges
    if (command.type == GCodeCommandType::M104 || command.type == GCodeCommandType::M109) {
        auto s_it = command.parameters.find("S");
        if (s_it != command.parameters.end()) {
            double temp = s_it->second;
            if (temp < 0 || temp > limits.max_extruder_temp) {
                GCodeValidationIssue issue;
                issue.line_number = command.line_number;
                issue.line_content = command.raw_command;
                issue.severity = ValidationSeverity::ERROR;
                issue.message = "Extruder temperature out of valid range";
                issue.command = command.raw_command;
                issue.parameter = "S";
                issue.suggested_fix = "Set temperature between 0 and " + std::to_string(limits.max_extruder_temp) + "°C";
                add_issue(analysis, issue);
            }

            // Update temperature tracking
            analysis.min_extruder_temp = std::min(analysis.min_extruder_temp, temp);
            analysis.max_extruder_temp = std::max(analysis.max_extruder_temp, temp);
        }
    }

    // Validate bed temperature
    if (command.type == GCodeCommandType::M140 || command.type == GCodeCommandType::M190) {
        auto s_it = command.parameters.find("S");
        if (s_it != command.parameters.end()) {
            double temp = s_it->second;
            if (temp < 0 || temp > limits.max_bed_temp) {
                GCodeValidationIssue issue;
                issue.line_number = command.line_number;
                issue.line_content = command.raw_command;
                issue.severity = ValidationSeverity::ERROR;
                issue.message = "Bed temperature out of valid range";
                issue.command = command.raw_command;
                issue.parameter = "S";
                issue.suggested_fix = "Set bed temperature between 0 and " + std::to_string(limits.max_bed_temp) + "°C";
                add_issue(analysis, issue);
            }

            // Update temperature tracking
            analysis.min_bed_temp = std::min(analysis.min_bed_temp, temp);
            analysis.max_bed_temp = std::max(analysis.max_bed_temp, temp);
        }
    }

    // Validate fan speed
    if (command.type == GCodeCommandType::M106) {
        auto s_it = command.parameters.find("S");
        if (s_it != command.parameters.end()) {
            double fan_speed = s_it->second; // 0-255 typically
            double fan_speed_percent = (fan_speed / 255.0) * 100.0;

            if (fan_speed_percent < 0 || fan_speed_percent > limits.max_fan_speed) {
                GCodeValidationIssue issue;
                issue.line_number = command.line_number;
                issue.line_content = command.raw_command;
                issue.severity = ValidationSeverity::WARNING;
                issue.message = "Fan speed exceeds printer limits";
                issue.command = command.raw_command;
                issue.parameter = "S";
                issue.suggested_fix = "Set fan speed between 0 and " + std::to_string(limits.max_fan_speed) + "%";
                add_issue(analysis, issue);
            }
        }
    }
}

void GCodeValidationFramework::analyze_performance(const GCodeCommand& command, GCodeAnalysis& analysis) {
    // Additional performance analysis can be added here
    // For now, this is a placeholder for future enhancements
}

void GCodeValidationFramework::estimate_print_time(GCodeAnalysis& analysis) {
    // Simple print time estimation based on total distance and average speed
    if (analysis.total_travel_distance_mm > 0 && analysis.avg_feedrate > 0) {
        double total_time_seconds = analysis.total_travel_distance_mm / analysis.avg_feedrate;
        analysis.estimated_print_time_minutes = total_time_seconds / 60.0;

        // Add buffer for acceleration/deceleration and other factors
        analysis.estimated_print_time_minutes *= 1.2; // 20% buffer
    }
}

void GCodeValidationFramework::estimate_filament_usage(GCodeAnalysis& analysis) {
    // Estimate filament usage based on extrusion distance and filament diameter
    if (analysis.total_extrusion_distance_mm > 0) {
        double filament_area = M_PI * std::pow(1.75 / 2.0, 2); // 1.75mm filament
        double filament_volume_mm3 = analysis.total_extrusion_distance_mm * filament_area;
        double filament_density_g_per_mm3 = 0.00124; // PLA density

        double filament_usage_grams = filament_volume_mm3 * filament_density_g_per_mm3;
        analysis.estimated_filament_usage_mm = analysis.total_extrusion_distance_mm;
    }
}

void GCodeValidationFramework::analyze_layer_consistency(GCodeAnalysis& analysis) {
    // Analyze layer consistency by looking at Z movements
    // This is a simplified analysis - in practice, you'd need more sophisticated layer detection
    // For now, we'll leave this as a placeholder
}

void GCodeValidationFramework::analyze_temperature_ranges(GCodeAnalysis& analysis) {
    // Check for reasonable temperature ranges
    if (analysis.max_extruder_temp > 0 && analysis.max_extruder_temp < 150) {
        GCodeValidationIssue issue;
        issue.severity = ValidationSeverity::WARNING;
        issue.message = "Extruder temperature seems low for typical materials";
        issue.suggested_fix = "Consider increasing temperature to 180-220°C for PLA";
        add_issue(analysis, issue);
    }

    if (analysis.max_extruder_temp > 280) {
        GCodeValidationIssue issue;
        issue.severity = ValidationSeverity::WARNING;
        issue.message = "Extruder temperature is very high";
        issue.suggested_fix = "Verify this temperature is safe for your material and hotend";
        add_issue(analysis, issue);
    }
}

void GCodeValidationFramework::add_issue(GCodeAnalysis& analysis, const GCodeValidationIssue& issue) {
    analysis.issues.push_back(issue);
}

std::string GCodeValidationFramework::get_command_name(GCodeCommandType type) const {
    switch (type) {
        case GCodeCommandType::G0: return "G0 (Rapid Move)";
        case GCodeCommandType::G1: return "G1 (Linear Move)";
        case GCodeCommandType::G2: return "G2 (Arc CW)";
        case GCodeCommandType::G3: return "G3 (Arc CCW)";
        case GCodeCommandType::G4: return "G4 (Dwell)";
        case GCodeCommandType::G10: return "G10 (Retract)";
        case GCodeCommandType::G11: return "G11 (Unretract)";
        case GCodeCommandType::G28: return "G28 (Home)";
        case GCodeCommandType::G90: return "G90 (Absolute)";
        case GCodeCommandType::G91: return "G91 (Relative)";
        case GCodeCommandType::M104: return "M104 (Set Extruder Temp)";
        case GCodeCommandType::M106: return "M106 (Fan Speed)";
        case GCodeCommandType::M109: return "M109 (Wait for Temp)";
        case GCodeCommandType::M140: return "M140 (Set Bed Temp)";
        case GCodeCommandType::M190: return "M190 (Wait for Bed Temp)";
        default: return "Unknown Command";
    }
}

std::string GCodeValidationFramework::get_severity_string(ValidationSeverity severity) const {
    switch (severity) {
        case ValidationSeverity::INFO: return "INFO";
        case ValidationSeverity::WARNING: return "WARNING";
        case ValidationSeverity::ERROR: return "ERROR";
        case ValidationSeverity::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

void GCodeValidationFramework::validate_move_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                      const PrinterLimits& limits) {
    // Validate extrusion parameters
    auto e_it = command.parameters.find("E");
    if (e_it != command.parameters.end()) {
        double extrusion = e_it->second;
        if (extrusion < 0) {
            GCodeValidationIssue issue;
            issue.line_number = command.line_number;
            issue.line_content = command.raw_command;
            issue.severity = ValidationSeverity::WARNING;
            issue.message = "Negative extrusion detected - may indicate retraction";
            issue.command = command.raw_command;
            issue.parameter = "E";
            add_issue(analysis, issue);
        }
    }
}

void GCodeValidationFramework::validate_temperature_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                           const PrinterLimits& limits) {
    // Temperature validation is handled in validate_parameter_ranges
}

void GCodeValidationFramework::validate_fan_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                    const PrinterLimits& limits) {
    // Fan validation is handled in validate_parameter_ranges
}

void GCodeValidationFramework::validate_extrusion_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                        const PrinterLimits& limits) {
    // Extrusion validation is handled in validate_move_command
}

void GCodeValidationFramework::validate_positioning_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                                            const PrinterLimits& limits) {
    // Positioning commands are generally safe, but we can add validation if needed
}

std::string GCodeValidationFramework::generate_report(const GCodeAnalysis& analysis) const {
    std::ostringstream report;

    report << "=== G-CODE VALIDATION REPORT ===\n\n";
    report << "Overall Status: " << (analysis.is_valid ? "VALID" : "INVALID") << "\n";
    report << "Printable: " << (analysis.is_printable ? "YES" : "NO") << "\n";
    report << "Total Lines: " << analysis.total_lines << "\n";
    report << "Issues Found: " << analysis.issues.size() << "\n\n";

    if (!analysis.issues.empty()) {
        report << "=== ISSUES DETECTED ===\n\n";

        for (const auto& issue : analysis.issues) {
            report << "Line " << issue.line_number << ": [" << get_severity_string(issue.severity) << "] "
                   << issue.message << "\n";
            report << "  Command: " << issue.command << "\n";
            if (!issue.suggested_fix.empty()) {
                report << "  Suggestion: " << issue.suggested_fix << "\n";
            }
            report << "\n";
        }
    }

    report << "=== STATISTICS ===\n\n";
    report << "Estimated Print Time: " << std::fixed << std::setprecision(1)
           << analysis.estimated_print_time_minutes << " minutes\n";
    report << "Estimated Filament Usage: " << std::fixed << std::setprecision(1)
           << analysis.estimated_filament_usage_mm << " mm\n";
    report << "Total Travel Distance: " << std::fixed << std::setprecision(1)
           << analysis.total_travel_distance_mm << " mm\n";
    report << "Total Extrusion Distance: " << std::fixed << std::setprecision(1)
           << analysis.total_extrusion_distance_mm << " mm\n";
    report << "Feedrate Range: " << std::fixed << std::setprecision(1)
           << analysis.min_feedrate << " - " << analysis.max_feedrate << " mm/s\n";

    if (analysis.max_extruder_temp > 0) {
        report << "Extruder Temperature Range: " << std::fixed << std::setprecision(1)
               << analysis.min_extruder_temp << " - " << analysis.max_extruder_temp << " °C\n";
    }

    if (analysis.max_bed_temp > 0) {
        report << "Bed Temperature Range: " << std::fixed << std::setprecision(1)
               << analysis.min_bed_temp << " - " << analysis.max_bed_temp << " °C\n";
    }

    report << "\n" << analysis.overall_assessment << "\n";

    return report.str();
}

std::vector<std::string> GCodeValidationFramework::generate_optimization_suggestions(const GCodeAnalysis& analysis) const {
    std::vector<std::string> suggestions;

    if (analysis.total_travel_distance_mm > 0 && analysis.total_extrusion_distance_mm > 0) {
        double travel_ratio = analysis.total_travel_distance_mm / analysis.total_extrusion_distance_mm;
        if (travel_ratio > 2.0) {
            suggestions.push_back("High travel/extrusion ratio detected. Consider optimizing toolpath to reduce travel movements.");
        }
    }

    if (analysis.max_feedrate > 150) {
        suggestions.push_back("High feedrates detected. Ensure your printer can handle these speeds safely.");
    }

    if (analysis.estimated_print_time_minutes > 300) { // 5+ hours
        suggestions.push_back("Long print time detected. Consider reducing infill density or layer height to speed up printing.");
    }

    auto critical_issues = std::count_if(analysis.issues.begin(), analysis.issues.end(),
        [](const GCodeValidationIssue& issue) {
            return issue.severity == ValidationSeverity::CRITICAL;
        });

    if (critical_issues > 0) {
        suggestions.push_back("Critical issues detected that must be resolved before printing.");
    }

    return suggestions;
}

std::vector<GCodeValidationIssue> GCodeValidationFramework::check_compatibility(const std::string& gcode_content,
                                                                                const std::string& printer_name) {
    auto limits = load_printer_profile(printer_name);
    if (!limits) {
        throw std::runtime_error("Printer profile not found: " + printer_name);
    }

    auto analysis = validate_gcode(gcode_content, *limits);
    return analysis.issues;
}

std::optional<PrinterLimits> GCodeValidationFramework::load_printer_profile(const std::string& printer_name) {
    auto it = printer_profiles_.find(printer_name);
    if (it != printer_profiles_.end()) {
        return it->second;
    }

    // Try to load from file
    std::string profile_file = "printer_profiles/" + printer_name + ".json";
    std::ifstream file(profile_file);
    if (file.is_open()) {
        try {
            json j;
            file >> j;

            PrinterLimits limits;
            limits.max_x = j.value("max_x", 250.0);
            limits.max_y = j.value("max_y", 250.0);
            limits.max_z = j.value("max_z", 250.0);
            limits.max_feedrate = j.value("max_feedrate", 200.0);
            limits.max_extruder_temp = j.value("max_extruder_temp", 300.0);
            limits.max_bed_temp = j.value("max_bed_temp", 120.0);

            printer_profiles_[printer_name] = limits;
            return limits;
        } catch (const std::exception& e) {
            std::cerr << "Failed to load printer profile: " << e.what() << "\n";
        }
    }

    return std::nullopt;
}

bool GCodeValidationFramework::save_printer_profile(const std::string& printer_name,
                                                     const PrinterLimits& limits) {
    try {
        json j;
        j["max_x"] = limits.max_x;
        j["max_y"] = limits.max_y;
        j["max_z"] = limits.max_z;
        j["max_feedrate"] = limits.max_feedrate;
        j["max_extruder_temp"] = limits.max_extruder_temp;
        j["max_bed_temp"] = limits.max_bed_temp;

        std::filesystem::create_directories("printer_profiles");
        std::string profile_file = "printer_profiles/" + printer_name + ".json";
        std::ofstream file(profile_file);
        file << std::setw(4) << j << std::endl;

        printer_profiles_[printer_name] = limits;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to save printer profile: " << e.what() << "\n";
        return false;
    }
}

// GCodeTestHelper implementation
std::string GCodeTestHelper::create_test_gcode(const std::string& test_type) {
    if (test_type == "simple") {
        return R"(; Simple test G-code
G21 ; Set units to millimeters
G90 ; Absolute positioning
M82 ; Absolute extrusion
G28 ; Home all axes
G1 Z10 F3000 ; Move to safe height
G1 X50 Y50 F3000
G1 Z0.2 F600
G1 X100 Y100 E50 F1500
G1 Z10 F600
M84 ; Disable motors)";
    } else if (test_type == "complex") {
        return R"(; Complex test G-code
G21 ; Set units to millimeters
G90 ; Absolute positioning
M82 ; Absolute extrusion
G28 ; Home all axes
M104 S200 ; Set extruder temperature
M140 S60 ; Set bed temperature
M109 S200 ; Wait for extruder temperature
M190 S60 ; Wait for bed temperature
G1 Z10 F3000 ; Move to safe height
G1 X50 Y50 F3000
G1 Z0.2 F600
; Print a square
G1 X100 Y50 E10 F1500
G1 X100 Y100 E10 F1500
G1 X50 Y100 E10 F1500
G1 X50 Y50 E10 F1500
G1 Z10 F600
M104 S0 ; Turn off extruder
M140 S0 ; Turn off bed
M84 ; Disable motors)";
    } else {
        return create_test_gcode("simple"); // Default to simple
    }
}

std::string GCodeTestHelper::create_invalid_gcode() {
    return R"(; Invalid G-code with errors
G21
G90
G28
G1 X999 Y999 ; Position out of bounds
G1 Z-5 ; Negative Z position
M104 S500 ; Temperature too high
INVALID_COMMAND ; Unknown command
G1 X100 Y100 Z10 ABC123 ; Invalid parameters
M999999 ; Invalid M-code)";
}

std::string GCodeTestHelper::create_limit_violating_gcode(const PrinterLimits& limits) {
    std::ostringstream gcode;
    gcode << "; G-code that violates printer limits\n";
    gcode << "G21\n";
    gcode << "G90\n";
    gcode << "G28\n";
    gcode << "G1 X" << (limits.max_x + 10) << " Y" << (limits.max_y + 10) << " F3000\n";
    gcode << "G1 Z" << (limits.max_z + 5) << " F600\n";
    gcode << "G1 X0 Y0 E100 F" << (limits.max_feedrate * 60 + 1000) << "\n";
    gcode << "M104 S" << (limits.max_extruder_temp + 50) << "\n";
    gcode << "M106 S300 ; Fan speed too high\n";
    return gcode.str();
}

std::string GCodeTestHelper::create_optimized_gcode(int complexity) {
    std::ostringstream gcode;
    gcode << "; Optimized G-code (complexity: " << complexity << ")\n";
    gcode << "G21\n";
    gcode << "G90\n";
    gcode << "M82\n";
    gcode << "G28\n";
    gcode << "G1 Z10 F3000\n";

    // Generate a complex but optimized pattern
    for (int i = 0; i < complexity * 10; ++i) {
        gcode << "G1 X" << (i * 10) << " Y" << (i % 2 * 10) << " E" << (i * 2) << " F2000\n";
    }

    gcode << "G1 Z10 F600\n";
    gcode << "M84\n";
    return gcode.str();
}

std::unordered_map<ValidationSeverity, size_t> GCodeTestHelper::get_expected_issues(const std::string& test_type) {
    std::unordered_map<ValidationSeverity, size_t> expected;

    if (test_type == "simple") {
        expected[ValidationSeverity::INFO] = 0;
        expected[ValidationSeverity::WARNING] = 0;
        expected[ValidationSeverity::ERROR] = 0;
        expected[ValidationSeverity::CRITICAL] = 0;
    } else if (test_type == "complex") {
        expected[ValidationSeverity::INFO] = 1;
        expected[ValidationSeverity::WARNING] = 0;
        expected[ValidationSeverity::ERROR] = 0;
        expected[ValidationSeverity::CRITICAL] = 0;
    } else if (test_type == "invalid") {
        expected[ValidationSeverity::INFO] = 0;
        expected[ValidationSeverity::WARNING] = 2;
        expected[ValidationSeverity::ERROR] = 4;
        expected[ValidationSeverity::CRITICAL] = 1;
    }

    return expected;
}

// PrinterProfileDatabase implementation
std::unordered_map<std::string, PrinterLimits> PrinterProfileDatabase::get_all_profiles() {
    initialize_profiles();
    return profiles_;
}

std::unordered_map<std::string, PrinterLimits> PrinterProfileDatabase::get_consumer_profiles() {
    initialize_profiles();
    std::unordered_map<std::string, PrinterLimits> consumer;
    consumer["Ender 3"] = profiles_["Ender 3"];
    consumer["Creality CR-10"] = profiles_["Creality CR-10"];
    consumer["Prusa i3 MK4"] = profiles_["Prusa i3 MK4"];
    consumer["Bambu Lab A1"] = profiles_["Bambu Lab A1"];
    return consumer;
}

std::unordered_map<std::string, PrinterLimits> PrinterProfileDatabase::get_industrial_profiles() {
    initialize_profiles();
    std::unordered_map<std::string, PrinterLimits> industrial;
    industrial["Ultimaker S5"] = profiles_["Ultimaker S5"];
    industrial["Formlabs Form 3"] = profiles_["Formlabs Form 3"];
    return industrial;
}

std::optional<PrinterLimits> PrinterProfileDatabase::get_profile(const std::string& printer_name) {
    initialize_profiles();
    auto it = profiles_.find(printer_name);
    if (it != profiles_.end()) {
        return it->second;
    }
    return std::nullopt;
}

void PrinterProfileDatabase::initialize_profiles() {
    if (!profiles_.empty()) {
        return;
    }

    // Consumer printers
    PrinterLimits ender3;
    ender3.max_x = 220;
    ender3.max_y = 220;
    ender3.max_z = 250;
    ender3.max_feedrate = 200;
    ender3.max_extruder_temp = 260;
    ender3.max_bed_temp = 110;
    profiles_["Ender 3"] = ender3;

    PrinterLimits cr10;
    cr10.max_x = 300;
    cr10.max_y = 300;
    cr10.max_z = 400;
    cr10.max_feedrate = 200;
    cr10.max_extruder_temp = 260;
    cr10.max_bed_temp = 110;
    profiles_["Creality CR-10"] = cr10;

    PrinterLimits prusa_mk4;
    prusa_mk4.max_x = 250;
    prusa_mk4.max_y = 210;
    prusa_mk4.max_z = 220;
    prusa_mk4.max_feedrate = 200;
    prusa_mk4.max_extruder_temp = 300;
    prusa_mk4.max_bed_temp = 120;
    profiles_["Prusa i3 MK4"] = prusa_mk4;

    PrinterLimits bambu_a1;
    bambu_a1.max_x = 256;
    bambu_a1.max_y = 256;
    bambu_a1.max_z = 256;
    bambu_a1.max_feedrate = 500;
    bambu_a1.max_extruder_temp = 300;
    bambu_a1.max_bed_temp = 100;
    profiles_["Bambu Lab A1"] = bambu_a1;

    // Industrial printers
    PrinterLimits ultimaker_s5;
    ultimaker_s5.max_x = 330;
    ultimaker_s5.max_y = 240;
    ultimaker_s5.max_z = 300;
    ultimaker_s5.max_feedrate = 300;
    ultimaker_s5.max_extruder_temp = 280;
    ultimaker_s5.max_bed_temp = 120;
    profiles_["Ultimaker S5"] = ultimaker_s5;

    PrinterLimits formlabs_form3;
    formlabs_form3.max_x = 145;
    formlabs_form3.max_y = 145;
    formlabs_form3.max_z = 185;
    formlabs_form3.max_feedrate = 100;
    formlabs_form3.max_extruder_temp = 300;
    formlabs_form3.max_bed_temp = 80;
    profiles_["Formlabs Form 3"] = formlabs_form3;
}

} // namespace qa
} // namespace turbo_snail