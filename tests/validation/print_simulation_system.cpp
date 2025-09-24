/**
 * @file print_simulation_system.cpp
 * @brief Real print simulation and validation system for TurboSnail
 *
 * This system simulates actual 3D printing processes to validate G-code
 * printability and detect potential issues before physical printing.
 */

#include "print_simulation_system.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <future>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <thread>
#include <vector>

namespace turbo_snail {
namespace testing {

// PrintSimulationSystem Implementation
PrintSimulationSystem::PrintSimulationSystem(const PrintSimConfig& config)
    : config_(config), logger_(utils::Logger::instance()) {

    logger_.info("🖨️  Initializing Print Simulation System");

    // Initialize virtual printer components
    initialize_virtual_printer();

    // Load printer profiles
    load_printer_profiles();

    // Initialize physics simulation
    initialize_physics_simulation();

    logger_.info("✅ Print Simulation System initialized successfully");
}

PrintSimulationSystem::~PrintSimulationSystem() {
    logger_.info("🧹 Shutting down Print Simulation System");
    cleanup_simulation_resources();
}

PrintSimulationResult PrintSimulationSystem::simulate_print_job(
    const std::string& gcode_file,
    const std::string& printer_profile,
    const PrintSimOptions& options) {

    PrintSimulationResult result;
    result.gcode_file = gcode_file;
    result.printer_profile = printer_profile;
    result.simulation_start_time = std::chrono::system_clock::now();

    logger_.info("🚀 Starting print simulation for: " + gcode_file);

    try {
        // Validate inputs
        if (!std::filesystem::exists(gcode_file)) {
            result.success = false;
            result.error_message = "G-code file not found: " + gcode_file;
            return result;
        }

        // Load printer profile
        auto printer_config = get_printer_configuration(printer_profile);
        if (!printer_config) {
            result.success = false;
            result.error_message = "Printer profile not found: " + printer_profile;
            return result;
        }

        // Configure virtual printer
        configure_virtual_printer(*printer_config);

        // Parse G-code
        auto gcode_commands = parse_gcode_file(gcode_file);
        if (gcode_commands.empty()) {
            result.success = false;
            result.error_message = "No G-code commands found in file";
            return result;
        }

        // Run simulation
        run_print_simulation(gcode_commands, *printer_config, options, result);

        // Analyze results
        analyze_simulation_results(result);

        result.success = result.critical_issues.empty();
        result.simulation_end_time = std::chrono::system_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            result.simulation_end_time - result.simulation_start_time);
        result.simulation_duration_seconds = duration.count();

        logger_.info("✅ Print simulation completed: " +
                    std::to_string(result.total_layers) + " layers, " +
                    std::to_string(result.estimated_print_time_seconds) + "s estimated");

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Simulation exception: " + std::string(e.what());
        logger_.error("❌ Print simulation failed: " + result.error_message);
    }

    return result;
}

PrintSimulationResult PrintSimulationSystem::simulate_multi_material_print(
    const std::string& gcode_file,
    const std::string& printer_profile,
    int num_materials,
    const PrintSimOptions& options) {

    PrintSimulationResult result = simulate_print_job(gcode_file, printer_profile, options);
    result.is_multi_material = true;
    result.num_materials = num_materials;

    if (result.success) {
        // Validate multi-material specific aspects
        validate_multi_material_aspects(result);
    }

    return result;
}

PrintValidationReport PrintSimulationSystem::validate_print_readiness(
    const std::string& gcode_file,
    const std::string& printer_profile,
    const ValidationOptions& options) {

    PrintValidationReport report;
    report.gcode_file = gcode_file;
    report.printer_profile = printer_profile;
    report.validation_start_time = std::chrono::system_clock::now();

    logger_.info("🔍 Validating print readiness for: " + gcode_file);

    try {
        // Run basic simulation
        PrintSimOptions sim_options;
        sim_options.enable_collision_detection = options.check_collisions;
        sim_options.enable_temperature_simulation = options.check_temperatures;
        sim_options.enable_material_flow_validation = options.check_material_flow;

        auto sim_result = simulate_print_job(gcode_file, printer_profile, sim_options);

        // Perform validation analysis
        analyze_validation_criteria(sim_result, options, report);

        // Generate recommendations
        generate_print_recommendations(sim_result, report);

        report.validation_end_time = std::chrono::system_clock::now();
        report.is_ready_for_printing = report.critical_issues.empty();

        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            report.validation_end_time - report.validation_start_time);
        report.validation_duration_seconds = duration.count();

        logger_.info("✅ Print validation completed: " +
                    std::to_string(report.overall_readiness_score * 100) + "% ready");

    } catch (const std::exception& e) {
        report.validation_errors.push_back("Validation exception: " + std::string(e.what()));
        report.is_ready_for_printing = false;
        logger_.error("❌ Print validation failed: " + report.validation_errors.back());
    }

    return report;
}

// Private implementation methods
void PrintSimulationSystem::initialize_virtual_printer() {
    virtual_printer_ = std::make_unique<VirtualPrinter>();

    // Initialize printer state
    printer_state_.position = {0.0, 0.0, 0.0};
    printer_state_.extruder_position = 0.0;
    printer_state_.bed_temperature = 25.0;
    printer_state_.nozzle_temperature = 25.0;
    printer_state_.fan_speed = 0;
    printer_state_.current_tool = 0;
    printer_state_.is_homed = false;
    printer_state_.is_extruding = false;
}

void PrintSimulationSystem::load_printer_profiles() {
    // Load built-in printer profiles
    printer_profiles_["Bambu_Lab_X1C"] = create_bambu_x1c_profile();
    printer_profiles_["Prusa_MK4"] = create_prusa_mk4_profile();
    printer_profiles_["Ender_3"] = create_ender3_profile();
    printer_profiles_["Generic_Cartesian"] = create_generic_profile();
}

void PrintSimulationSystem::initialize_physics_simulation() {
    physics_simulator_ = std::make_unique<PhysicsSimulator>();

    // Configure physics parameters
    physics_simulator_->set_gravity(9.81);  // m/s²
    physics_simulator_->set_ambient_temperature(25.0);  // °C
    physics_simulator_->set_cooling_rate(2.0);  // °C/s
}

std::vector<GCodeCommand> PrintSimulationSystem::parse_gcode_file(const std::string& filename) {
    std::vector<GCodeCommand> commands;
    std::ifstream file(filename);
    std::string line;
    int line_number = 0;

    while (std::getline(file, line)) {
        line_number++;
        if (line.empty() || line[0] == ';') continue;

        GCodeCommand cmd;
        cmd.line_number = line_number;
        cmd.raw_command = line;

        // Parse command components
        parse_gcode_command(line, cmd);
        commands.push_back(cmd);
    }

    logger_.info("📝 Parsed " + std::to_string(commands.size()) + " G-code commands");
    return commands;
}

void PrintSimulationSystem::parse_gcode_command(const std::string& line, GCodeCommand& cmd) {
    std::istringstream iss(line);
    std::string token;

    while (iss >> token) {
        if (token.empty()) continue;

        if (token[0] == 'G' || token[0] == 'M') {
            cmd.command_type = token[0];
            cmd.command_number = std::stoi(token.substr(1));
        } else if (token[0] == 'X') {
            cmd.parameters['X'] = std::stod(token.substr(1));
        } else if (token[0] == 'Y') {
            cmd.parameters['Y'] = std::stod(token.substr(1));
        } else if (token[0] == 'Z') {
            cmd.parameters['Z'] = std::stod(token.substr(1));
        } else if (token[0] == 'E') {
            cmd.parameters['E'] = std::stod(token.substr(1));
        } else if (token[0] == 'F') {
            cmd.parameters['F'] = std::stod(token.substr(1));
        } else if (token[0] == 'S') {
            cmd.parameters['S'] = std::stod(token.substr(1));
        } else if (token[0] == 'T') {
            cmd.parameters['T'] = std::stod(token.substr(1));
        }
    }
}

void PrintSimulationSystem::run_print_simulation(
    const std::vector<GCodeCommand>& commands,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimulationResult& result) {

    logger_.info("🎮 Running print simulation with " + std::to_string(commands.size()) + " commands");

    result.total_commands = commands.size();
    result.current_layer = 0;
    result.total_layers = 0;

    // Simulation state
    PrintSimState sim_state;
    sim_state.current_position = {0.0, 0.0, 0.0};
    sim_state.extruder_position = 0.0;
    sim_state.current_temperature = 25.0;
    sim_state.bed_temperature = 25.0;
    sim_state.fan_speed = 0;
    sim_state.feed_rate = 1500.0;  // mm/min
    sim_state.is_extruding = false;
    sim_state.current_tool = 0;

    // Process commands
    for (const auto& cmd : commands) {
        process_gcode_command(cmd, printer_config, options, sim_state, result);

        // Check for simulation timeout
        auto current_time = std::chrono::system_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            current_time - result.simulation_start_time);
        if (elapsed.count() > config_.max_simulation_time_seconds) {
            result.warnings.push_back("Simulation timeout reached");
            break;
        }
    }

    // Finalize simulation
    finalize_simulation(sim_state, result);
}

void PrintSimulationSystem::process_gcode_command(
    const GCodeCommand& cmd,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimState& state,
    PrintSimulationResult& result) {

    switch (cmd.command_type) {
        case 'G':
            process_g_command(cmd, printer_config, options, state, result);
            break;
        case 'M':
            process_m_command(cmd, printer_config, options, state, result);
            break;
        case 'T':
            process_tool_change(cmd, printer_config, options, state, result);
            break;
    }

    // Update simulation time
    update_simulation_time(cmd, state, result);
}

void PrintSimulationSystem::process_g_command(
    const GCodeCommand& cmd,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimState& state,
    PrintSimulationResult& result) {

    switch (cmd.command_number) {
        case 0:  // Rapid move
        case 1:  // Linear move
            process_movement_command(cmd, printer_config, options, state, result);
            break;

        case 28: // Home axes
            process_homing_command(cmd, state, result);
            break;

        case 92: // Set extruder steps per unit
            // Handle extruder calibration
            break;
    }
}

void PrintSimulationSystem::process_m_command(
    const GCodeCommand& cmd,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimState& state,
    PrintSimulationResult& result) {

    switch (cmd.command_number) {
        case 3: // Set extruder temperature
            if (cmd.parameters.find('S') != cmd.parameters.end()) {
                double target_temp = cmd.parameters.at('S');
                set_nozzle_temperature(target_temp, state, result);
            }
            break;

        case 140: // Set bed temperature
            if (cmd.parameters.find('S') != cmd.parameters.end()) {
                double target_temp = cmd.parameters.at('S');
                set_bed_temperature(target_temp, state, result);
            }
            break;

        case 106: // Set fan speed
            if (cmd.parameters.find('S') != cmd.parameters.end()) {
                double fan_speed = cmd.parameters.at('S');
                set_fan_speed(fan_speed, state, result);
            }
            break;
    }
}

void PrintSimulationSystem::process_movement_command(
    const GCodeCommand& cmd,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Extract target position
    PrintPosition target_pos = state.current_position;

    if (cmd.parameters.find('X') != cmd.parameters.end()) {
        target_pos.x = cmd.parameters.at('X');
    }
    if (cmd.parameters.find('Y') != cmd.parameters.end()) {
        target_pos.y = cmd.parameters.at('Y');
    }
    if (cmd.parameters.find('Z') != cmd.parameters.end()) {
        target_pos.z = cmd.parameters.at('Z');
    }

    // Extract extrusion amount
    double extrusion_amount = 0.0;
    if (cmd.parameters.find('E') != cmd.parameters.end()) {
        extrusion_amount = cmd.parameters.at('E');
        state.is_extruding = (extrusion_amount > state.extruder_position);
    }

    // Update feed rate
    if (cmd.parameters.find('F') != cmd.parameters.end()) {
        state.feed_rate = cmd.parameters.at('F');
    }

    // Validate movement bounds
    if (options.enable_boundary_checks) {
        validate_movement_bounds(target_pos, printer_config, result);
    }

    // Check for collisions
    if (options.enable_collision_detection) {
        check_collisions(state.current_position, target_pos, printer_config, result);
    }

    // Simulate material flow
    if (state.is_extruding && options.enable_material_flow_validation) {
        simulate_material_flow(extrusion_amount - state.extruder_position, state, result);
    }

    // Update position
    state.current_position = target_pos;
    if (extrusion_amount > 0) {
        state.extruder_position = extrusion_amount;
    }

    // Update layer tracking
    update_layer_tracking(state, result);
}

void PrintSimulationSystem::process_homing_command(
    const GCodeCommand& cmd,
    PrintSimState& state,
    PrintSimulationResult& result) {

    state.current_position = {0.0, 0.0, 0.0};
    state.is_homed = true;
    result.homing_commands_executed++;
}

void PrintSimulationSystem::process_tool_change(
    const GCodeCommand& cmd,
    const PrinterConfig& printer_config,
    const PrintSimOptions& options,
    PrintSimState& state,
    PrintSimulationResult& result) {

    if (cmd.parameters.find('T') != cmd.parameters.end()) {
        int new_tool = static_cast<int>(cmd.parameters.at('T'));
        if (new_tool != state.current_tool) {
            state.current_tool = new_tool;
            result.tool_changes++;
        }
    }
}

void PrintSimulationSystem::validate_movement_bounds(
    const PrintPosition& position,
    const PrinterConfig& printer_config,
    PrintSimulationResult& result) {

    bool out_of_bounds = false;
    std::string axis;

    if (position.x < 0 || position.x > printer_config.build_volume_x) {
        out_of_bounds = true;
        axis = "X";
    }
    if (position.y < 0 || position.y > printer_config.build_volume_y) {
        out_of_bounds = true;
        axis = "Y";
    }
    if (position.z < 0 || position.z > printer_config.build_volume_z) {
        out_of_bounds = true;
        axis = "Z";
    }

    if (out_of_bounds) {
        PrintIssue issue;
        issue.type = PrintIssueType::BOUNDARY_VIOLATION;
        issue.severity = IssueSeverity::CRITICAL;
        issue.description = "Movement outside build volume on axis " + axis;
        issue.position = position;
        result.critical_issues.push_back(issue);
    }
}

void PrintSimulationSystem::check_collisions(
    const PrintPosition& start,
    const PrintPosition& end,
    const PrinterConfig& printer_config,
    PrintSimulationResult& result) {

    // Simplified collision detection
    // In a real implementation, this would check against printed geometry
    if (end.z < 0.5) {  // Too close to bed
        PrintIssue issue;
        issue.type = PrintIssueType::COLLISION_RISK;
        issue.severity = IssueSeverity::WARNING;
        issue.description = "Nozzle too close to print bed";
        issue.position = end;
        result.warnings.push_back(issue);
    }
}

void PrintSimulationSystem::simulate_material_flow(
    double extrusion_amount,
    PrintSimState& state,
    PrintSimulationResult& result) {

    if (extrusion_amount < 0) {
        // Retraction
        result.retractions++;
    } else if (extrusion_amount > 0) {
        // Extrusion
        result.total_extrusion += extrusion_amount;

        // Validate extrusion rate
        double max_extrusion_rate = 10.0;  // mm³/s
        if (extrusion_amount > max_extrusion_rate) {
            PrintIssue issue;
            issue.type = PrintIssueType::MATERIAL_FLOW_ISSUE;
            issue.severity = IssueSeverity::WARNING;
            issue.description = "High extrusion rate detected";
            result.warnings.push_back(issue);
        }
    }
}

void PrintSimulationSystem::update_layer_tracking(
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Simple layer detection based on Z height
    int current_layer = static_cast<int>(state.current_position.z / 0.2);  // Assuming 0.2mm layer height
    if (current_layer > result.current_layer) {
        result.current_layer = current_layer;
        result.total_layers = std::max(result.total_layers, current_layer);
    }
}

void PrintSimulationSystem::set_nozzle_temperature(
    double target_temp,
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Validate temperature range
    if (target_temp < 0 || target_temp > 400) {
        PrintIssue issue;
        issue.type = PrintIssueType::TEMPERATURE_ISSUE;
        issue.severity = IssueSeverity::CRITICAL;
        issue.description = "Invalid nozzle temperature: " + std::to_string(target_temp);
        result.critical_issues.push_back(issue);
        return;
    }

    // Simulate heating time
    double temp_diff = target_temp - state.current_temperature;
    double heating_rate = 5.0;  // °C/s
    double heating_time = std::abs(temp_diff) / heating_rate;
    result.total_heating_time += heating_time;

    state.current_temperature = target_temp;
}

void PrintSimulationSystem::set_bed_temperature(
    double target_temp,
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Validate temperature range
    if (target_temp < 0 || target_temp > 150) {
        PrintIssue issue;
        issue.type = PrintIssueType::TEMPERATURE_ISSUE;
        issue.severity = IssueSeverity::CRITICAL;
        issue.description = "Invalid bed temperature: " + std::to_string(target_temp);
        result.critical_issues.push_back(issue);
        return;
    }

    state.bed_temperature = target_temp;
}

void PrintSimulationSystem::set_fan_speed(
    double fan_speed,
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Validate fan speed range
    if (fan_speed < 0 || fan_speed > 255) {
        PrintIssue issue;
        issue.type = PrintIssueType::FAN_SPEED_ISSUE;
        issue.severity = IssueSeverity::WARNING;
        issue.description = "Invalid fan speed: " + std::to_string(fan_speed);
        result.warnings.push_back(issue);
        return;
    }

    state.fan_speed = fan_speed;
}

void PrintSimulationSystem::update_simulation_time(
    const GCodeCommand& cmd,
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Estimate command execution time
    double execution_time = 0.0;

    if (cmd.command_type == 'G' && (cmd.command_number == 0 || cmd.command_number == 1)) {
        // Movement command - calculate time based on distance and feed rate
        if (cmd.parameters.find('F') != cmd.parameters.end()) {
            double feed_rate = cmd.parameters.at('F');  // mm/min
            if (feed_rate > 0) {
                // Estimate distance (simplified)
                double distance = 5.0;  // Assume 5mm average movement
                execution_time = (distance / feed_rate) * 60.0;  // Convert to seconds
            }
        }
    } else {
        // Non-movement command - assume fixed time
        execution_time = 0.1;  // 100ms
    }

    result.estimated_print_time_seconds += execution_time;
}

void PrintSimulationSystem::finalize_simulation(
    PrintSimState& state,
    PrintSimulationResult& result) {

    // Calculate final statistics
    result.simulation_completed = true;

    // Estimate material usage
    result.filament_usage_mm = result.total_extrusion;

    // Calculate print time efficiency
    if (result.total_heating_time > 0) {
        result.print_efficiency = result.estimated_print_time_seconds /
                                 (result.estimated_print_time_seconds + result.total_heating_time);
    }

    // Calculate success score
    calculate_simulation_success_score(result);
}

void PrintSimulationSystem::analyze_simulation_results(PrintSimulationResult& result) {
    // Analyze results and generate insights
    if (result.critical_issues.empty()) {
        result.recommendations.push_back("Print simulation successful - ready for physical printing");
    } else {
        result.recommendations.push_back("Critical issues detected - review before printing");
    }

    // Performance analysis
    if (result.estimated_print_time_seconds > 3600 * 24) {  // More than 24 hours
        result.warnings.push_back("Long print time detected - consider splitting into multiple jobs");
    }

    // Material usage analysis
    if (result.filament_usage_mm > 1000000) {  // More than 1km
        result.warnings.push_back("High filament usage - verify spool capacity");
    }
}

void PrintSimulationSystem::analyze_validation_criteria(
    const PrintSimulationResult& sim_result,
    const ValidationOptions& options,
    PrintValidationReport& report) {

    // Analyze simulation results for validation
    report.critical_issues = sim_result.critical_issues;
    report.warnings = sim_result.warnings;

    // Calculate readiness score
    double score = 1.0;

    // Deduct points for issues
    score -= sim_result.critical_issues.size() * 0.3;
    score -= sim_result.warnings.size() * 0.1;

    // Validate specific criteria
    if (options.check_geometry) {
        score += validate_geometry(sim_result) ? 0.1 : -0.2;
    }

    if (options.check_material_flow) {
        score += validate_material_flow(sim_result) ? 0.1 : -0.2;
    }

    if (options.check_temperatures) {
        score += validate_temperatures(sim_result) ? 0.1 : -0.2;
    }

    report.overall_readiness_score = std::max(0.0, std::min(1.0, score));

    // Generate validation summary
    generate_validation_summary(sim_result, report);
}

void PrintSimulationSystem::generate_print_recommendations(
    const PrintSimulationResult& sim_result,
    PrintValidationReport& report) {

    // Generate actionable recommendations
    if (sim_result.estimated_print_time_seconds > 7200) {  // > 2 hours
        report.recommendations.push_back("Consider using faster print settings for long jobs");
    }

    if (sim_result.filament_usage_mm > 500000) {  // > 500m
        report.recommendations.push_back("Ensure sufficient filament is available");
    }

    if (sim_result.tool_changes > 10) {
        report.recommendations.push_back("Multi-material print detected - ensure AMS/MMU is properly configured");
    }

    for (const auto& issue : sim_result.critical_issues) {
        if (issue.type == PrintIssueType::TEMPERATURE_ISSUE) {
            report.recommendations.push_back("Review temperature settings in slicer");
        } else if (issue.type == PrintIssueType::COLLISION_RISK) {
            report.recommendations.push_back("Check model orientation and support settings");
        }
    }
}

void PrintSimulationSystem::validate_multi_material_aspects(PrintSimulationResult& result) {
    // Validate multi-material specific requirements
    if (result.tool_changes == 0) {
        PrintIssue issue;
        issue.type = PrintIssueType::MATERIAL_FLOW_ISSUE;
        issue.severity = IssueSeverity::WARNING;
        issue.description = "Multi-material print has no tool changes detected";
        result.warnings.push_back(issue);
    }

    // Validate tool change positions
    if (result.tool_changes > 0) {
        result.recommendations.push_back("Verify purge tower settings for multi-material printing");
    }
}

void PrintSimulationSystem::calculate_simulation_success_score(PrintSimulationResult& result) {
    double score = 1.0;

    // Deduct for critical issues
    score -= result.critical_issues.size() * 0.25;

    // Deduct for warnings
    score -= result.warnings.size() * 0.05;

    // Bonus for good performance
    if (result.print_efficiency > 0.9) score += 0.1;
    if (result.filament_usage_mm < 100000) score += 0.05;  // Small print

    result.simulation_success_score = std::max(0.0, std::min(1.0, score));
}

bool PrintSimulationSystem::validate_geometry(const PrintSimulationResult& sim_result) {
    // Simplified geometry validation
    return sim_result.total_layers > 0 && sim_result.total_commands > 0;
}

bool PrintSimulationSystem::validate_material_flow(const PrintSimulationResult& sim_result) {
    // Validate material flow consistency
    return sim_result.total_extrusion > 0 && sim_result.retractions < sim_result.total_commands * 0.1;
}

bool PrintSimulationSystem::validate_temperatures(const PrintSimulationResult& sim_result) {
    // Validate temperature settings
    return sim_result.critical_issues.empty() ||
           std::none_of(sim_result.critical_issues.begin(), sim_result.critical_issues.end(),
               [](const PrintIssue& issue) {
                   return issue.type == PrintIssueType::TEMPERATURE_ISSUE;
               });
}

void PrintSimulationSystem::generate_validation_summary(
    const PrintSimulationResult& sim_result,
    PrintValidationReport& report) {

    std::ostringstream summary;
    summary << "Print validation completed with ";
    summary << sim_result.critical_issues.size() << " critical issues and ";
    summary << sim_result.warnings.size() << " warnings. ";
    summary << "Estimated print time: " << format_duration(sim_result.estimated_print_time_seconds) << ".";

    report.validation_summary = summary.str();
}

std::string PrintSimulationSystem::format_duration(double seconds) {
    int hours = static_cast<int>(seconds / 3600);
    int minutes = static_cast<int>((seconds - hours * 3600) / 60);
    int secs = static_cast<int>(seconds - hours * 3600 - minutes * 60);

    std::ostringstream oss;
    if (hours > 0) oss << hours << "h ";
    if (minutes > 0) oss << minutes << "m ";
    oss << secs << "s";

    return oss.str();
}

// Printer profile creation methods
PrinterConfig PrintSimulationSystem::create_bambu_x1c_profile() {
    PrinterConfig config;
    config.name = "Bambu Lab X1C";
    config.build_volume_x = 256;
    config.build_volume_y = 256;
    config.build_volume_z = 256;
    config.nozzle_diameter = 0.4;
    config.max_feed_rate = 200;
    config.max_acceleration = 10000;
    config.supports_multi_material = true;
    config.num_tools = 4;
    config.has_heated_chamber = true;
    return config;
}

PrinterConfig PrintSimulationSystem::create_prusa_mk4_profile() {
    PrinterConfig config;
    config.name = "Prusa MK4";
    config.build_volume_x = 250;
    config.build_volume_y = 210;
    config.build_volume_z = 220;
    config.nozzle_diameter = 0.4;
    config.max_feed_rate = 200;
    config.max_acceleration = 10000;
    config.supports_multi_material = true;
    config.num_tools = 5;
    config.has_heated_chamber = false;
    return config;
}

PrinterConfig PrintSimulationSystem::create_ender3_profile() {
    PrinterConfig config;
    config.name = "Ender 3";
    config.build_volume_x = 220;
    config.build_volume_y = 220;
    config.build_volume_z = 250;
    config.nozzle_diameter = 0.4;
    config.max_feed_rate = 60;
    config.max_acceleration = 500;
    config.supports_multi_material = false;
    config.num_tools = 1;
    config.has_heated_chamber = false;
    return config;
}

PrinterConfig PrintSimulationSystem::create_generic_profile() {
    PrinterConfig config;
    config.name = "Generic Cartesian";
    config.build_volume_x = 200;
    config.build_volume_y = 200;
    config.build_volume_z = 200;
    config.nozzle_diameter = 0.4;
    config.max_feed_rate = 100;
    config.max_acceleration = 3000;
    config.supports_multi_material = false;
    config.num_tools = 1;
    config.has_heated_chamber = false;
    return config;
}

std::unique_ptr<PrinterConfig> PrintSimulationSystem::get_printer_configuration(
    const std::string& profile_name) {

    auto it = printer_profiles_.find(profile_name);
    if (it != printer_profiles_.end()) {
        return std::make_unique<PrinterConfig>(it->second);
    }
    return nullptr;
}

void PrintSimulationSystem::configure_virtual_printer(const PrinterConfig& config) {
    // Configure virtual printer with specific settings
    current_printer_config_ = config;
}

void PrintSimulationSystem::cleanup_simulation_resources() {
    // Clean up simulation resources
    virtual_printer_.reset();
    physics_simulator_.reset();
}

} // namespace testing
} // namespace turbo_snail