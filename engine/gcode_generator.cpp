/**
 * @file gcode_generator.cpp
 * @brief Implementation of G-code Generation System
 */

#include "gcode_generator.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <thread>
#include <atomic>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace geometry {

GCodeGenerator::GCodeGenerator() {
    // Initialize with default profiles
    register_printer_profile(printer_profiles::generic_marlin);
    register_printer_profile(printer_profiles::prusa_i3_mk3);
    register_printer_profile(printer_profiles::bambu_lab_a1);
    register_printer_profile(printer_profiles::creality_ender3);
    register_printer_profile(printer_profiles::ultimaker_s5);

    register_material_profile(material_profiles::pla);
    register_material_profile(material_profiles::abs);
    register_material_profile(material_profiles::petg);
    register_material_profile(material_profiles::tpu);
    register_material_profile(material_profiles::nylon);

    reset_state();
}

GCodeGenerator::~GCodeGenerator() {
    // Cleanup
}

GCodeGenerationResult GCodeGenerator::generate_gcode(const std::vector<LayerToolpath>& toolpaths,
                                                     const PrinterProfile& printer,
                                                     const MaterialProfile& material,
                                                     const PrintSettings& settings) {
    auto start_time = std::chrono::high_resolution_clock::now();
    GCodeGenerationResult result;

    if (toolpaths.empty()) {
        result.errors.push_back("No toolpaths provided for G-code generation");
        result.is_valid = false;
        return result;
    }

    update_progress(0.0);

    // Initialize result
    result.layer_count = static_cast<int>(toolpaths.size());

    // Check memory requirements
    auto& memory_monitor = utils::MemoryMonitor::instance();
    size_t estimated_mb = memory_monitor.estimate_vector_memory_mb<GCodeCommand>(toolpaths.size() * 100); // Rough estimate

    if (!memory_monitor.can_allocate(estimated_mb)) {
        result.errors.push_back("Insufficient memory for G-code generation");
        result.is_valid = false;
        return result;
    }

    update_progress(0.1);

    // Generate G-code phases
    utils::PerformanceTimer generation_timer("G-code Generation - Total");

    // 1. Start G-code
    std::vector<GCodeCommand> start_commands = generate_start_gcode(printer, material, settings);
    result.commands.insert(result.commands.end(), start_commands.begin(), start_commands.end());

    update_progress(0.2);

    // 2. Layer G-code
    utils::PerformanceTimer layer_timer("G-code Generation - Layers");

    for (size_t i = 0; i < toolpaths.size(); ++i) {
        std::vector<GCodeCommand> layer_commands = generate_layer_gcode(
            toolpaths[i], static_cast<int>(i), printer, material, settings);

        result.commands.insert(result.commands.end(), layer_commands.begin(), layer_commands.end());

        if (i % 10 == 0 || i == toolpaths.size() - 1) {
            update_progress(0.2 + 0.6 * (i / static_cast<double>(toolpaths.size())));
        }
    }

    layer_timer.stop();

    update_progress(0.8);

    // 3. End G-code
    std::vector<GCodeCommand> end_commands = generate_end_gcode(printer, settings);
    result.commands.insert(result.commands.end(), end_commands.begin(), end_commands.end());

    generation_timer.stop();

    update_progress(0.9);

    // 4. Optimize and validate
    optimize_gcode_sequence(result.commands, printer);
    add_print_time_estimates(result.commands);

    // 5. Validate
    if (!validate_gcode(result.commands, printer, settings)) {
        result.is_valid = false;
        auto issues = check_gcode_issues(result.commands, printer);
        result.errors.insert(result.errors.end(), issues.begin(), issues.end());

        // Attempt to fix issues
        fix_gcode_issues(result.commands, printer);
        if (validate_gcode(result.commands, printer, settings)) {
            result.is_valid = true;
            result.warnings.push_back("Some issues were automatically fixed");
        }
    }

    // 6. Calculate statistics
    calculate_statistics(result, printer, settings);

    // 7. Generate text representation
    std::stringstream gcode_stream;
    for (const auto& command : result.commands) {
        gcode_stream << format_gcode_command(command) << "\n";
    }
    result.gcode_text = gcode_stream.str();

    // Calculate final statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    result.generation_time = std::chrono::duration<double>(end_time - start_time).count();
    result.memory_used_mb = memory_monitor.get_current_usage_mb();
    result.total_lines = static_cast<int>(result.commands.size());

    update_progress(1.0);

    return result;
}

bool GCodeGenerator::generate_gcode_file(const std::string& input_file,
                                         const std::string& output_file,
                                         const PrinterProfile& printer,
                                         const MaterialProfile& material,
                                         const PrintSettings& settings) {
    utils::Logger::instance().info("🔧 Generating G-code: " + input_file + " -> " + output_file);

    // For this implementation, we'll assume we have toolpaths ready
    // In a full implementation, this would involve loading and slicing the input file
    std::vector<LayerToolpath> toolpaths; // Placeholder

    auto result = generate_gcode(toolpaths, printer, material, settings);

    if (!result.is_valid) {
        utils::Logger::instance().error("🚫 G-code generation failed:");
        for (const auto& error : result.errors) {
            utils::Logger::instance().error("   " + error);
        }
        return false;
    }

    return save_gcode_to_file(output_file, result.commands);
}

std::vector<GCodeCommand> GCodeGenerator::generate_start_gcode(const PrinterProfile& printer,
                                                              const MaterialProfile& material,
                                                              const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Use custom start G-code if available
    if (!printer.start_gcode.empty()) {
        commands.push_back(create_custom_command("; Custom start G-code"));
        std::istringstream stream(printer.start_gcode);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line[0] != ';') {
                commands.push_back(create_custom_command(line));
            }
        }
    } else {
        // Default start G-code
        commands.push_back(create_custom_command("; Start G-code"));
        commands.push_back(create_gcode_command(GCodeCommandType::G28)); // Home all
        commands.push_back(create_gcode_command(GCodeCommandType::G90)); // Absolute positioning
        commands.push_back(create_gcode_command(GCodeCommandType::M82)); // Absolute extrusion

        // Set temperatures
        if (printer.gcode_flavor == PrinterProfile::GCodeFlavor::MARLIN) {
            commands.push_back(create_gcode_command(GCodeCommandType::M104, {material.hotend_temp})); // Set hotend temp
            commands.push_back(create_gcode_command(GCodeCommandType::M140, {material.bed_temp}));     // Set bed temp
            commands.push_back(create_gcode_command(GCodeCommandType::M190, {material.bed_temp}));     // Wait for bed
            commands.push_back(create_gcode_command(GCodeCommandType::M109, {material.hotend_temp})); // Wait for hotend
        }

        // Set extrusion parameters
        if (printer.supports_volumetric_extrusion) {
            commands.push_back(create_gcode_command(GCodeCommandType::M200, {printer.filament_diameter}));
        }

        // Set fan off for first layer
        commands.push_back(create_gcode_command(GCodeCommandType::M107)); // Fan off

        // Prime nozzle
        commands.push_back(create_custom_command("; Prime nozzle"));
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {10, 10, settings.first_layer_height, 30.0})); // Move to start position
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {10, 10, settings.first_layer_height, 10.0, 5.0})); // Extrude a little
    }

    // Update state
    state_.current_x = 10.0;
    state_.current_y = 10.0;
    state_.current_z = settings.first_layer_height;
    state_.current_e = 5.0;
    state_.current_hotend_temp = material.hotend_temp;
    state_.current_bed_temp = material.bed_temp;
    state_.current_fan_speed = 0.0;
    state_.current_layer = 0;

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_layer_gcode(const LayerToolpath& layer,
                                                               int layer_index,
                                                               const PrinterProfile& printer,
                                                               const MaterialProfile& material,
                                                               const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    if (layer.segments.empty()) {
        return commands;
    }

    // Layer change
    if (layer_index != state_.current_layer) {
        auto layer_change_commands = generate_layer_change(layer_index, layer.z_height, printer, settings);
        commands.insert(commands.end(), layer_change_commands.begin(), layer_change_commands.end());
        state_.current_layer = layer_index;
    }

    // Temperature and cooling management
    auto temp_commands = manage_temperature(layer, layer_index, printer, material, settings);
    commands.insert(commands.end(), temp_commands.begin(), temp_commands.end());

    auto cooling_commands = manage_cooling(layer, layer_index, material, settings);
    commands.insert(commands.end(), cooling_commands.begin(), cooling_commands.end());

    // Process each toolpath segment
    for (const auto& segment : layer.segments) {
        auto segment_commands = convert_toolpath_segment(segment, printer, material, settings);
        commands.insert(commands.end(), segment_commands.begin(), segment_commands.end());
        update_position(segment);
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_end_gcode(const PrinterProfile& printer,
                                                             const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Use custom end G-code if available
    if (!printer.end_gcode.empty()) {
        commands.push_back(create_custom_command("; Custom end G-code"));
        std::istringstream stream(printer.end_gcode);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line[0] != ';') {
                commands.push_back(create_custom_command(line));
            }
        }
    } else {
        // Default end G-code
        commands.push_back(create_custom_command("; End G-code"));

        // Retract filament
        if (state_.is_retracted) {
            auto deretraction_commands = generate_deretraction(printer, material_profiles::pla); // Use default material
            commands.insert(commands.end(), deretraction_commands.begin(), deretraction_commands.end());
        }

        auto retraction_commands = generate_retraction(printer, material_profiles::pla);
        commands.insert(commands.end(), retraction_commands.begin(), retraction_commands.end());

        // Move to safe position
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {state_.current_x, state_.current_y, state_.current_z + 5, 100.0}));

        // Turn off heaters
        commands.push_back(create_gcode_command(GCodeCommandType::M104, {0})); // Hotend off
        commands.push_back(create_gcode_command(GCodeCommandType::M140, {0})); // Bed off

        // Turn off fan
        commands.push_back(create_gcode_command(GCodeCommandType::M107)); // Fan off

        // Home axes or move to park position
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {printer.bed_size_x / 2, printer.bed_size_y / 2, 50, 100.0}));

        // End of print
        commands.push_back(create_custom_command("; Print complete"));
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::convert_toolpath_segment(const ToolpathSegment& segment,
                                                                   const PrinterProfile& printer,
                                                                   const MaterialProfile& material,
                                                                   const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    if (segment.is_travel) {
        commands = generate_travel_move(segment, printer, material, settings);
    } else {
        commands = generate_extrusion_move(segment, printer, material, settings);
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_travel_move(const ToolpathSegment& segment,
                                                               const PrinterProfile& printer,
                                                               const MaterialProfile& material,
                                                               const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Handle retraction for travel moves
    if (segment.is_retracted && !state_.is_retracted) {
        auto retraction_commands = generate_retraction(printer, material);
        commands.insert(commands.end(), retraction_commands.begin(), retraction_commands.end());
    }

    // Handle Z-hop
    double target_z = state_.current_z;
    if (segment.should_z_hop) {
        target_z = state_.current_z + settings.layer_height;
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {state_.current_x, state_.current_y, target_z, settings.travel_speed}));
    }

    // Generate travel move
    double feedrate = std::min(segment.speed, printer.max_speed_xy) * 60; // Convert to mm/min
    std::vector<double> params = {segment.end.x, segment.end.y, target_z, feedrate};

    if (state_.absolute_positioning) {
        commands.push_back(create_gcode_command(GCodeCommandType::G1, params));
    } else {
        // Relative positioning
        double dx = segment.end.x - state_.current_x;
        double dy = segment.end.y - state_.current_y;
        double dz = target_z - state_.current_z;
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {dx, dy, dz, feedrate}));
    }

    // Reset Z position after Z-hop
    if (segment.should_z_hop) {
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {segment.end.x, segment.end.y, state_.current_z, settings.travel_speed}));
    }

    // Handle deretraction
    if (segment.is_retracted && state_.is_retracted && !segment.is_travel) {
        auto deretraction_commands = generate_deretraction(printer, material);
        commands.insert(commands.end(), deretraction_commands.begin(), deretraction_commands.end());
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_extrusion_move(const ToolpathSegment& segment,
                                                                  const PrinterProfile& printer,
                                                                  const MaterialProfile& material,
                                                                  const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Handle deretraction before extrusion
    if (state_.is_retracted) {
        auto deretraction_commands = generate_deretraction(printer, material);
        commands.insert(commands.end(), deretraction_commands.begin(), deretraction_commands.end());
    }

    // Calculate extrusion amount
    double extrusion_amount = calculate_extrusion_amount(segment, printer, settings);
    double feedrate = calculate_feedrate(segment, printer, settings) * 60; // Convert to mm/min

    // Generate extrusion move
    std::vector<double> params = {segment.end.x, segment.end.y, state_.current_z, feedrate, extrusion_amount};

    if (state_.absolute_positioning) {
        commands.push_back(create_gcode_command(GCodeCommandType::G1, params));
    } else {
        // Relative positioning
        double dx = segment.end.x - state_.current_x;
        double dy = segment.end.y - state_.current_y;
        double dz = state_.current_z - state_.current_z;
        double de = extrusion_amount - state_.current_e;
        commands.push_back(create_gcode_command(GCodeCommandType::G1, {dx, dy, dz, feedrate, de}));
    }

    // Add wipe move if enabled
    if (settings.wipe && segment.type == ToolpathType::PERIMETER) {
        // Simple wipe - move slightly in the direction of travel
        double dx = segment.end.x - segment.start.x;
        double dy = segment.end.y - segment.start.y;
        double length = std::sqrt(dx * dx + dy * dy);
        if (length > 1e-6) {
            dx /= length;
            dy /= length;
            double wipe_distance = std::min(settings.extrusion_width, 1.0);
            Point2D wipe_end(segment.end.x + dx * wipe_distance, segment.end.y + dy * wipe_distance);
            commands.push_back(create_gcode_command(GCodeCommandType::G1, {wipe_end.x, wipe_end.y, state_.current_z, feedrate}));
        }
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_retraction(const PrinterProfile& printer,
                                                              const MaterialProfile& material) {
    std::vector<GCodeCommand> commands;

    double retraction_length = material.retraction_distance;
    double retraction_speed = material.retraction_speed * 60; // Convert to mm/min

    commands.push_back(create_gcode_command(GCodeCommandType::G1, {0, 0, 0, retraction_speed, -retraction_length}));
    commands.push_back(create_custom_command("; Retraction"));

    state_.is_retracted = true;
    state_.current_e -= retraction_length;

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_deretraction(const PrinterProfile& printer,
                                                                const MaterialProfile& material) {
    std::vector<GCodeCommand> commands;

    double deretraction_length = material.retraction_distance + material.retraction_extra_prime;
    double deretraction_speed = material.deretraction_speed * 60; // Convert to mm/min

    commands.push_back(create_gcode_command(GCodeCommandType::G1, {0, 0, 0, deretraction_speed, deretraction_length}));
    commands.push_back(create_custom_command("; Deretraction"));

    state_.is_retracted = false;
    state_.current_e += deretraction_length;

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::manage_temperature(const LayerToolpath& layer,
                                                              int layer_index,
                                                              const PrinterProfile& printer,
                                                              const MaterialProfile& material,
                                                              const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Simple temperature management - adjust for first few layers
    double target_temp = material.hotend_temp;

    if (layer_index < 3) {
        // Slightly higher temperature for better adhesion on first layers
        target_temp += 5;
    }

    if (std::abs(state_.current_hotend_temp - target_temp) > 1.0) {
        commands.push_back(create_gcode_command(GCodeCommandType::M104, {target_temp}));
        commands.push_back(create_custom_command("; Set hotend temperature to " + std::to_string(static_cast<int>(target_temp)) + "C"));
        state_.current_hotend_temp = target_temp;
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::manage_cooling(const LayerToolpath& layer,
                                                          int layer_index,
                                                          const MaterialProfile& material,
                                                          const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    // Manage fan speed based on layer and cooling requirements
    double target_fan_speed = 0.0;

    if (layer_index >= material.disable_fan_first_layers) {
        if (needs_cooling_adjustment(layer, settings)) {
            target_fan_speed = material.max_fan_speed;
        } else {
            target_fan_speed = material.min_fan_speed;
        }
    }

    if (std::abs(state_.current_fan_speed - target_fan_speed) > 1.0) {
        commands.push_back(create_gcode_command(GCodeCommandType::M106, {target_fan_speed}));
        commands.push_back(create_custom_command("; Set fan speed to " + std::to_string(static_cast<int>(target_fan_speed)) + "%"));
        state_.current_fan_speed = target_fan_speed;
    }

    return commands;
}

bool GCodeGenerator::needs_cooling_adjustment(const LayerToolpath& layer,
                                               const PrintSettings& settings) {
    // Simple cooling check - if layer time is short, increase cooling
    if (layer.estimated_time < settings.cooling_min_layer_time) {
        return true;
    }
    return false;
}

std::vector<GCodeCommand> GCodeGenerator::generate_layer_change(int layer_index,
                                                                double z_height,
                                                                const PrinterProfile& printer,
                                                                const PrintSettings& settings) {
    std::vector<GCodeCommand> commands;

    commands.push_back(create_custom_command("; LAYER:" + std::to_string(layer_index)));

    // Move to new Z height
    if (std::abs(z_height - state_.current_z) > 0.001) {
        auto z_move_commands = generate_z_move(z_height, printer);
        commands.insert(commands.end(), z_move_commands.begin(), z_move_commands.end());
    }

    // Custom layer change G-code if available
    if (!printer.layer_change_gcode.empty()) {
        std::istringstream stream(printer.layer_change_gcode);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line[0] != ';') {
                commands.push_back(create_custom_command(line));
            }
        }
    }

    return commands;
}

std::vector<GCodeCommand> GCodeGenerator::generate_z_move(double z_height,
                                                           const PrinterProfile& printer) {
    std::vector<GCodeCommand> commands;

    double feedrate = std::min(printer.max_speed_z, 10.0) * 60; // Z speed in mm/min

    commands.push_back(create_gcode_command(GCodeCommandType::G1, {state_.current_x, state_.current_y, z_height, feedrate}));
    commands.push_back(create_custom_command("; Move to Z " + std::to_string(z_height)));

    state_.current_z = z_height;

    return commands;
}

GCodeCommand GCodeGenerator::create_gcode_command(GCodeCommandType type, const std::vector<double>& params) {
    GCodeCommand command(type);
    command.parameters = params;
    return command;
}

GCodeCommand GCodeGenerator::create_custom_command(const std::string& command) {
    GCodeCommand cmd(GCodeCommandType::CUSTOM);
    cmd.raw_command = command;
    return cmd;
}

std::string GCodeGenerator::format_gcode_command(const GCodeCommand& command) const {
    std::stringstream ss;

    if (command.type == GCodeCommandType::CUSTOM) {
        ss << command.raw_command;
    } else {
        // Map command type to string
        std::string cmd_str;
        switch (command.type) {
            case GCodeCommandType::G0: cmd_str = "G0"; break;
            case GCodeCommandType::G1: cmd_str = "G1"; break;
            case GCodeCommandType::G28: cmd_str = "G28"; break;
            case GCodeCommandType::G29: cmd_str = "G29"; break;
            case GCodeCommandType::G90: cmd_str = "G90"; break;
            case GCodeCommandType::G91: cmd_str = "G91"; break;
            case GCodeCommandType::G92: cmd_str = "G92"; break;
            case GCodeCommandType::M82: cmd_str = "M82"; break;
            case GCodeCommandType::M83: cmd_str = "M83"; break;
            case GCodeCommandType::M104: cmd_str = "M104"; break;
            case GCodeCommandType::M105: cmd_str = "M105"; break;
            case GCodeCommandType::M106: cmd_str = "M106"; break;
            case GCodeCommandType::M107: cmd_str = "M107"; break;
            case GCodeCommandType::M109: cmd_str = "M109"; break;
            case GCodeCommandType::M140: cmd_str = "M140"; break;
            case GCodeCommandType::M190: cmd_str = "M190"; break;
            case GCodeCommandType::M200: cmd_str = "M200"; break;
            case GCodeCommandType::T0: cmd_str = "T0"; break;
            case GCodeCommandType::T1: cmd_str = "T1"; break;
            default: cmd_str = "G1"; break;
        }

        ss << cmd_str;

        // Add parameters
        if (!command.parameters.empty()) {
            if (command.parameters.size() > 0) ss << " X" << std::fixed << std::setprecision(3) << command.parameters[0];
            if (command.parameters.size() > 1) ss << " Y" << std::fixed << std::setprecision(3) << command.parameters[1];
            if (command.parameters.size() > 2) ss << " Z" << std::fixed << std::setprecision(3) << command.parameters[2];
            if (command.parameters.size() > 3) ss << " F" << std::fixed << std::setprecision(0) << command.parameters[3];
            if (command.parameters.size() > 4) ss << " E" << std::fixed << std::setprecision(5) << command.parameters[4];
        }
    }

    // Add comment
    if (!command.comment.empty()) {
        ss << " ; " << command.comment;
    }

    return ss.str();
}

double GCodeGenerator::calculate_feedrate(const ToolpathSegment& segment,
                                         const PrinterProfile& printer,
                                         const PrintSettings& settings) const {
    double base_speed = segment.speed;

    // Adjust speed based on segment type
    switch (segment.type) {
        case ToolpathType::PERIMETER:
            base_speed = settings.external_perimeter_speed;
            break;
        case ToolpathType::INNER_PERIMETER:
            base_speed = settings.perimeter_speed;
            break;
        case ToolpathType::INFILL:
            base_speed = settings.infill_speed;
            break;
        case ToolpathType::SUPPORT:
            base_speed = settings.support_speed;
            break;
        default:
            break;
    }

    // Adjust for first layer
    if (segment.layer_index == 0) {
        base_speed = std::min(base_speed, settings.first_layer_speed);
    }

    // Ensure within printer limits
    return std::min(base_speed, printer.max_speed_xy);
}

double GCodeGenerator::calculate_extrusion_amount(const ToolpathSegment& segment,
                                                  const PrinterProfile& printer,
                                                  const PrintSettings& settings) const {
    if (segment.is_travel) {
        return 0.0;
    }

    double length = segment.start.distance_to(segment.end);
    double volume = length * segment.extrusion_width * segment.extrusion_height;

    // Convert to filament length
    double filament_area = M_PI * std::pow(printer.filament_diameter / 2.0, 2);
    return volume / filament_area;
}

void GCodeGenerator::optimize_gcode_sequence(std::vector<GCodeCommand>& commands,
                                             const PrinterProfile& printer) {
    // Remove duplicate consecutive commands
    auto it = std::unique(commands.begin(), commands.end(),
        [](const GCodeCommand& a, const GCodeCommand& b) {
            return a.type == b.type && a.parameters == b.parameters;
        });

    commands.erase(it, commands.end());

    // Combine redundant moves (simplified)
    combine_redundant_moves(commands);

    // Optimize temperature changes
    optimize_temperature_changes(commands);
}

void GCodeGenerator::combine_redundant_moves(std::vector<GCodeCommand>& commands) {
    // Simple combination of consecutive G1 moves with same feedrate
    for (size_t i = 0; i + 1 < commands.size(); ++i) {
        if (commands[i].type == GCodeCommandType::G1 && commands[i + 1].type == GCodeCommandType::G1) {
            // Check if we can combine these moves
            if (commands[i].parameters.size() >= 4 && commands[i + 1].parameters.size() >= 4) {
                double f1 = commands[i].parameters[3];
                double f2 = commands[i + 1].parameters[3];

                if (std::abs(f1 - f2) < 1.0) {
                    // Combine moves - simplified implementation
                    // In full implementation, would properly combine XYZE coordinates
                }
            }
        }
    }
}

void GCodeGenerator::optimize_temperature_changes(std::vector<GCodeCommand>& commands) {
    // Remove redundant temperature changes
    double last_temp = -1.0;
    for (auto it = commands.begin(); it != commands.end(); ) {
        if (it->type == GCodeCommandType::M104 || it->type == GCodeCommandType::M109) {
            if (!it->parameters.empty()) {
                double temp = it->parameters[0];
                if (std::abs(temp - last_temp) < 1.0) {
                    it = commands.erase(it);
                    continue;
                }
                last_temp = temp;
            }
        }
        ++it;
    }
}

void GCodeGenerator::add_print_time_estimates(std::vector<GCodeCommand>& commands) {
    // Add time estimate comments (simplified)
    double total_time = 0.0;
    for (auto& command : commands) {
        if (command.type == GCodeCommandType::G1 && !command.parameters.empty()) {
            if (command.parameters.size() >= 4) {
                double speed = command.parameters[3] / 60.0; // Convert to mm/s
                if (command.parameters.size() >= 3) {
                    double distance = std::sqrt(std::pow(command.parameters[0] - state_.current_x, 2) +
                                               std::pow(command.parameters[1] - state_.current_y, 2) +
                                               std::pow(command.parameters[2] - state_.current_z, 2));
                    total_time += distance / speed;
                }
            }
        }
    }

    commands.insert(commands.begin(), create_custom_command("; Estimated print time: " + std::to_string(total_time / 60.0) + " minutes"));
}

bool GCodeGenerator::validate_gcode(const std::vector<GCodeCommand>& commands,
                                    const PrinterProfile& printer,
                                    const PrintSettings& settings) {
    // Basic validation
    for (const auto& command : commands) {
        // Check for out-of-bounds moves
        if (command.type == GCodeCommandType::G1 && !command.parameters.empty()) {
            if (command.parameters.size() >= 1 && (command.parameters[0] < 0 || command.parameters[0] > printer.bed_size_x)) {
                return false;
            }
            if (command.parameters.size() >= 2 && (command.parameters[1] < 0 || command.parameters[1] > printer.bed_size_y)) {
                return false;
            }
            if (command.parameters.size() >= 3 && (command.parameters[2] < 0 || command.parameters[2] > printer.max_height)) {
                return false;
            }
        }
    }

    return true;
}

std::vector<std::string> GCodeGenerator::check_gcode_issues(const std::vector<GCodeCommand>& commands,
                                                           const PrinterProfile& printer) {
    std::vector<std::string> issues;

    // Check for potential issues
    bool has_homing = false;
    bool has_temp_setting = false;

    for (const auto& command : commands) {
        if (command.type == GCodeCommandType::G28) has_homing = true;
        if (command.type == GCodeCommandType::M104 || command.type == GCodeCommandType::M109) has_temp_setting = true;
    }

    if (!has_homing) {
        issues.push_back("No homing command (G28) found");
    }
    if (!has_temp_setting) {
        issues.push_back("No temperature setting found");
    }

    return issues;
}

void GCodeGenerator::fix_gcode_issues(std::vector<GCodeCommand>& commands,
                                      const PrinterProfile& printer) {
    // Add homing if missing
    bool has_homing = false;
    for (const auto& command : commands) {
        if (command.type == GCodeCommandType::G28) {
            has_homing = true;
            break;
        }
    }

    if (!has_homing) {
        commands.insert(commands.begin(), create_gcode_command(GCodeCommandType::G28));
    }
}

void GCodeGenerator::calculate_statistics(GCodeGenerationResult& result,
                                         const PrinterProfile& printer,
                                         const PrintSettings& settings) {
    result.total_print_time = estimate_print_time(result.commands, printer);
    result.total_filament_used = estimate_filament_usage(result.commands, printer);
    result.total_extrusion_moves = 0;
    result.total_travel_moves = 0;
    result.retraction_count = 0;

    double total_time = 0.0;
    std::vector<double> layer_times;

    for (const auto& command : result.commands) {
        if (command.type == GCodeCommandType::G1) {
            if (!command.parameters.empty() && command.parameters.size() >= 4) {
                result.total_extrusion_moves++;

                // Calculate move time
                double speed = command.parameters[3] / 60.0; // mm/s
                if (command.parameters.size() >= 3) {
                    double distance = std::sqrt(std::pow(command.parameters[0], 2) +
                                               std::pow(command.parameters[1], 2) +
                                               std::pow(command.parameters[2], 2));
                    total_time += distance / speed;
                }
            }
        } else if (command.type == GCodeCommandType::CUSTOM) {
            if (command.raw_command.find("Retraction") != std::string::npos) {
                result.retraction_count++;
            }
        }
    }

    result.total_travel_moves = result.total_extrusion_moves - result.total_extrusion_moves; // Simplified
    result.average_layer_time = result.layer_count > 0 ? total_time / result.layer_count : 0.0;
}

double GCodeGenerator::estimate_print_time(const std::vector<GCodeCommand>& commands,
                                          const PrinterProfile& printer) const {
    double total_time = 0.0;

    for (const auto& command : commands) {
        if (command.type == GCodeCommandType::G1 && !command.parameters.empty()) {
            if (command.parameters.size() >= 4) {
                double speed = command.parameters[3] / 60.0; // Convert to mm/s
                if (command.parameters.size() >= 3) {
                    double distance = std::sqrt(std::pow(command.parameters[0], 2) +
                                               std::pow(command.parameters[1], 2) +
                                               std::pow(command.parameters[2], 2));
                    total_time += distance / speed;
                }
            }
        }
    }

    return total_time;
}

double GCodeGenerator::estimate_filament_usage(const std::vector<GCodeCommand>& commands,
                                               const PrinterProfile& printer) const {
    double total_extrusion = 0.0;

    for (const auto& command : commands) {
        if (command.type == GCodeCommandType::G1 && !command.parameters.empty()) {
            if (command.parameters.size() >= 5) {
                total_extrusion += std::abs(command.parameters[4]);
            }
        }
    }

    return total_extrusion;
}

bool GCodeGenerator::save_gcode_to_file(const std::string& filename,
                                         const std::vector<GCodeCommand>& commands) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        utils::Logger::instance().error("🚫 Failed to open file for writing: " + filename);
        return false;
    }

    for (const auto& command : commands) {
        file << format_gcode_command(command) << "\n";
    }

    file.close();
    utils::Logger::instance().info("✅ G-code saved to: " + filename);
    return true;
}

void GCodeGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void GCodeGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void GCodeGenerator::register_printer_profile(const PrinterProfile& profile) {
    printer_profiles_[profile.name] = profile;
}

PrinterProfile GCodeGenerator::get_printer_profile(const std::string& name) {
    auto it = printer_profiles_.find(name);
    if (it != printer_profiles_.end()) {
        return it->second;
    }
    return PrinterProfile(); // Return default profile
}

void GCodeGenerator::register_material_profile(const MaterialProfile& profile) {
    material_profiles_[profile.name] = profile;
}

MaterialProfile GCodeGenerator::get_material_profile(const std::string& name) {
    auto it = material_profiles_.find(name);
    if (it != material_profiles_.end()) {
        return it->second;
    }
    return MaterialProfile(); // Return default profile
}

void GCodeGenerator::reset_state() {
    state_ = GeneratorState{};
}

void GCodeGenerator::update_position(const ToolpathSegment& segment) {
    state_.current_x = segment.end.x;
    state_.current_y = segment.end.y;
    state_.current_e += segment.extrusion_amount;
}

Point2D GCodeGenerator::get_current_position_2d() const {
    return Point2D(state_.current_x, state_.current_y);
}

double GCodeGenerator::get_z_height_for_layer(int layer_index, const PrintSettings& settings) const {
    if (layer_index == 0) {
        return settings.first_layer_height;
    }
    return settings.first_layer_height + (layer_index - 1) * settings.layer_height;
}

std::string GCodeCommand::to_string() const {
    std::stringstream ss;

    if (type == GCodeCommandType::CUSTOM) {
        ss << raw_command;
    } else {
        switch (type) {
            case GCodeCommandType::G0: ss << "G0"; break;
            case GCodeCommandType::G1: ss << "G1"; break;
            case GCodeCommandType::G28: ss << "G28"; break;
            case GCodeCommandType::G29: ss << "G29"; break;
            case GCodeCommandType::G90: ss << "G90"; break;
            case GCodeCommandType::G91: ss << "G91"; break;
            case GCodeCommandType::G92: ss << "G92"; break;
            case GCodeCommandType::M82: ss << "M82"; break;
            case GCodeCommandType::M83: ss << "M83"; break;
            case GCodeCommandType::M104: ss << "M104"; break;
            case GCodeCommandType::M105: ss << "M105"; break;
            case GCodeCommandType::M106: ss << "M106"; break;
            case GCodeCommandType::M107: ss << "M107"; break;
            case GCodeCommandType::M109: ss << "M109"; break;
            case GCodeCommandType::M140: ss << "M140"; break;
            case GCodeCommandType::M190: ss << "M190"; break;
            case GCodeCommandType::M200: ss << "M200"; break;
            case GCodeCommandType::T0: ss << "T0"; break;
            case GCodeCommandType::T1: ss << "T1"; break;
            default: ss << "G1"; break;
        }

        // Add parameters
        if (!parameters.empty()) {
            if (parameters.size() > 0) ss << " X" << std::fixed << std::setprecision(3) << parameters[0];
            if (parameters.size() > 1) ss << " Y" << std::fixed << std::setprecision(3) << parameters[1];
            if (parameters.size() > 2) ss << " Z" << std::fixed << std::setprecision(3) << parameters[2];
            if (parameters.size() > 3) ss << " F" << std::fixed << std::setprecision(0) << parameters[3];
            if (parameters.size() > 4) ss << " E" << std::fixed << std::setprecision(5) << parameters[4];
        }
    }

    if (!comment.empty()) {
        ss << " ; " << comment;
    }

    return ss.str();
}

// Pre-defined printer profiles
namespace printer_profiles {
    const PrinterProfile generic_marlin {
        "Generic Marlin", "Generic", "Marlin",
        200.0, 200.0, 200.0, 0.4, 1.75,
        150.0, 10.0, 25.0,
        250.0, 100.0,
        false, false, false, false, false,
        PrinterProfile::GCodeFlavor::MARLIN
    };

    const PrinterProfile prusa_i3_mk3 {
        "Prusa i3 MK3", "Prusa Research", "Marlin",
        250.0, 210.0, 210.0, 0.4, 1.75,
        200.0, 12.0, 45.0,
        275.0, 100.0,
        true, true, false, false, true,
        PrinterProfile::GCodeFlavor::MARLIN,
        "G28 ; Home all axes\\nG90 ; Absolute positioning\\nM82 ; Absolute extrusion",
        "M104 S0 ; Turn off hotend\\nM140 S0 ; Turn off bed\\nM107 ; Turn off fan\\nG1 X125 Y125 F3000 ; Park nozzle\\nM84 ; Disable motors"
    };

    const PrinterProfile bambu_lab_a1 {
        "Bambu Lab A1", "Bambu Lab", "Klipper",
        256.0, 256.0, 256.0, 0.4, 1.75,
        300.0, 20.0, 50.0,
        300.0, 120.0,
        true, true, true, false, true,
        PrinterProfile::GCodeFlavor::KLIPPER
    };

    const PrinterProfile creality_ender3 {
        "Creality Ender-3", "Creality", "Marlin",
        220.0, 220.0, 250.0, 0.4, 1.75,
        180.0, 7.0, 25.0,
        260.0, 110.0,
        false, false, false, false, false,
        PrinterProfile::GCodeFlavor::MARLIN
    };

    const PrinterProfile ultimaker_s5 {
        "Ultimaker S5", "Ultimaker", "Marlin",
        330.0, 240.0, 300.0, 0.4, 2.85,
        300.0, 30.0, 35.0,
        280.0, 120.0,
        true, false, false, true, true,
        PrinterProfile::GCodeFlavor::MARLIN
    };
}

// Pre-defined material profiles
namespace material_profiles {
    const MaterialProfile pla {
        "PLA", "PLA",
        200.0, 60.0, 100.0,
        1.0, 25.0, 25.0, 0.0,
        0.0, 100.0, 100.0, 1,
        5.0, 30.0, 15.0, 10.0
    };

    const MaterialProfile abs {
        "ABS", "ABS",
        240.0, 100.0, 0.0,
        1.5, 35.0, 35.0, 0.0,
        0.0, 100.0, 100.0, 3,
        8.0, 30.0, 15.0, 10.0
    };

    const MaterialProfile petg {
        "PETG", "PETG",
        230.0, 75.0, 50.0,
        1.2, 30.0, 30.0, 0.0,
        20.0, 100.0, 80.0, 2,
        6.0, 30.0, 15.0, 10.0
    };

    const MaterialProfile tpu {
        "TPU", "TPU",
        220.0, 50.0, 30.0,
        0.8, 20.0, 20.0, 0.0,
        0.0, 80.0, 80.0, 1,
        8.0, 25.0, 15.0, 5.0
    };

    const MaterialProfile nylon {
        "Nylon", "Nylon",
        250.0, 90.0, 100.0,
        1.0, 30.0, 30.0, 0.0,
        30.0, 100.0, 80.0, 2,
        10.0, 30.0, 20.0, 10.0
    };
}

// Pre-defined print profiles
namespace print_profiles {
    const PrintSettings draft {
        0.3, 0.35, 2, 0.15,
        80.0, 60.0, 100.0, 80.0, 60.0, 50.0, 150.0, 40.0,
        0.45, 0.5,
        true, true, true, true,
        false, 0.2, false, 3,
        false, false, 45.0, 2.0
    };

    const PrintSettings standard {
        0.2, 0.3, 2, 0.2,
        60.0, 40.0, 80.0, 60.0, 40.0, 50.0, 120.0, 30.0,
        0.45, 0.48,
        true, true, true, true,
        false, 0.2, false, 3,
        false, false, 45.0, 2.0
    };

    const PrintSettings quality {
        0.1, 0.2, 3, 0.3,
        40.0, 30.0, 60.0, 40.0, 30.0, 40.0, 80.0, 20.0,
        0.4, 0.45,
        true, true, true, true,
        false, 0.15, false, 4,
        false, false, 40.0, 1.5
    };

    const PrintSettings high_quality {
        0.05, 0.1, 4, 0.4,
        30.0, 20.0, 40.0, 30.0, 20.0, 30.0, 60.0, 15.0,
        0.35, 0.4,
        true, true, true, true,
        false, 0.1, true, 5,
        false, false, 35.0, 1.0
    };
}

// Convenience function implementations
GCodeGenerationResult generate_simple_gcode(const std::vector<LayerToolpath>& toolpaths) {
    GCodeGenerator generator;
    return generator.generate_gcode(toolpaths,
                                  printer_profiles::generic_marlin,
                                  material_profiles::pla,
                                  print_profiles::standard);
}

GCodeGenerationResult generate_quality_gcode(const std::vector<LayerToolpath>& toolpaths) {
    GCodeGenerator generator;
    return generator.generate_gcode(toolpaths,
                                  printer_profiles::prusa_i3_mk3,
                                  material_profiles::pla,
                                  print_profiles::quality);
}

GCodeGenerationResult generate_speed_gcode(const std::vector<LayerToolpath>& toolpaths) {
    GCodeGenerator generator;
    return generator.generate_gcode(toolpaths,
                                  printer_profiles::creality_ender3,
                                  material_profiles::pla,
                                  print_profiles::draft);
}

std::vector<std::string> validate_gcode_file(const std::string& filename) {
    std::vector<std::string> issues;
    // Implementation would read and validate G-code file
    return issues;
}

GCodeGenerationResult analyze_gcode_file(const std::string& filename) {
    GCodeGenerationResult result;
    // Implementation would analyze G-code file
    return result;
}

} // namespace geometry
} // namespace turbo_snail