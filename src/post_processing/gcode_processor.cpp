#include "gcode_processor.hpp"
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <cmath>

namespace mako {
namespace post_processing {

GCodeProcessor::GCodeProcessor(const mako::parameters::PostProcessingParameters& params)
    : params_(params) {
    current_state_.temperatures.resize(4, 0.0); // Support up to 4 extruders
}

bool GCodeProcessor::processGCodeFile(const std::string& input_path, const std::string& output_path) {
    std::ifstream input_file(input_path);
    if (!input_file.is_open()) {
        return false;
    }
    
    std::stringstream content;
    content << input_file.rdbuf();
    input_file.close();
    
    std::string processed_content = processGCode(content.str());
    
    if (!output_path.empty()) {
        std::ofstream output_file(output_path);
        if (!output_file.is_open()) {
            return false;
        }
        output_file << processed_content;
        output_file.close();
    }
    
    return true;
}

std::string GCodeProcessor::processGCode(const std::string& gcode_content) {
    std::stringstream input(gcode_content);
    std::stringstream output;
    std::string line;
    int line_number = 0;
    
    // Sort modifications by priority
    std::sort(modifications_.begin(), modifications_.end(),
              [](const ModificationOperation& a, const ModificationOperation& b) {
                  return a.priority < b.priority;
              });
    
    while (std::getline(input, line)) {
        line_number++;
        
        // Parse command
        GCodeCommand command = parseCommand(line, line_number);
        updatePrinterState(command);
        
        std::string processed_line = line;
        
        // Apply modifications
        for (const auto& modification : modifications_) {
            if (modification.enabled) {
                processed_line = modification.modify_function(processed_line);
            }
        }
        
        output << processed_line << "\n";
    }
    
    return output.str();
}

GCodeCommand GCodeProcessor::parseCommand(const std::string& line, int line_number) {
    GCodeCommand command;
    command.line_number = line_number;
    
    // Remove comments
    size_t comment_pos = line.find(';');
    std::string code_part = (comment_pos != std::string::npos) ? line.substr(0, comment_pos) : line;
    if (comment_pos != std::string::npos) {
        command.comment = line.substr(comment_pos + 1);
    }
    
    // Trim whitespace
    code_part.erase(0, code_part.find_first_not_of(" \t"));
    code_part.erase(code_part.find_last_not_of(" \t") + 1);
    
    command.command = code_part;
    
    if (code_part.empty()) {
        return command;
    }
    
    // Extract command type and code
    std::regex cmd_regex(R"(([GMT])(\d+))");
    std::smatch match;
    
    if (std::regex_search(code_part, match, cmd_regex)) {
        command.type = match[1].str();
        command.code = std::stoi(match[2].str());
        
        // Extract parameters
        std::regex param_regex(R"(([XYZEFIJKPQRS])(-?\d+\.?\d*))");
        std::sregex_iterator params_begin(code_part.begin(), code_part.end(), param_regex);
        std::sregex_iterator params_end;
        
        for (std::sregex_iterator i = params_begin; i != params_end; ++i) {
            std::smatch param_match = *i;
            char param_letter = param_match[1].str()[0];
            double param_value = std::stod(param_match[2].str());
            command.parameters[param_letter] = param_value;
        }
    }
    
    return command;
}

TimeEstimate GCodeProcessor::estimatePrintTime(const std::string& gcode_content) {
    time_estimate_ = TimeEstimate();
    current_state_ = PrinterState(); // Reset state
    
    std::stringstream input(gcode_content);
    std::string line;
    int line_number = 0;
    
    while (std::getline(input, line)) {
        line_number++;
        GCodeCommand command = parseCommand(line, line_number);
        
        if (command.type == "G") {
            switch (command.code) {
                case 1: // Linear move
                case 0: // Rapid move
                {
                    double distance = calculateMoveDistance(command);
                    double speed = command.hasParameter('F') ? 
                                 command.getParameter('F') / 60.0 : // Convert mm/min to mm/s
                                 current_state_.speed / 60.0;
                    
                    double move_time = calculateMoveTime(distance, speed, 
                                                       current_state_.acceleration, 
                                                       current_state_.jerk);
                    
                    time_estimate_.total_time += move_time;
                    
                    if (isExtrusionMove(command)) {
                        time_estimate_.extrusion_time += move_time;
                    } else {
                        time_estimate_.travel_time += move_time;
                    }
                    break;
                }
                case 4: // Dwell
                {
                    double dwell_time = command.hasParameter('P') ? 
                                      command.getParameter('P') / 1000.0 : // Convert ms to s
                                      command.getParameter('S', 0.0);
                    time_estimate_.total_time += dwell_time;
                    break;
                }
                case 28: // Home
                {
                    time_estimate_.total_time += 30.0; // Assume 30 seconds for homing
                    break;
                }
            }
        } else if (command.type == "M") {
            switch (command.code) {
                case 104: // Set extruder temperature
                case 109: // Set extruder temperature and wait
                {
                    if (command.code == 109) {
                        // Estimate heating time
                        double target_temp = command.getParameter('S', 0.0);
                        double current_temp = current_state_.temperatures[current_state_.current_extruder];
                        double temp_diff = std::abs(target_temp - current_temp);
                        double heating_time = temp_diff / 3.0; // Assume 3°C/s heating rate
                        time_estimate_.heating_time += heating_time;
                        time_estimate_.total_time += heating_time;
                    }
                    break;
                }
                case 140: // Set bed temperature
                case 190: // Set bed temperature and wait
                {
                    if (command.code == 190) {
                        double target_temp = command.getParameter('S', 0.0);
                        double heating_time = target_temp / 2.0; // Assume 2°C/s for bed
                        time_estimate_.heating_time += heating_time;
                        time_estimate_.total_time += heating_time;
                    }
                    break;
                }
            }
        }
        
        updatePrinterState(command);
    }
    
    return time_estimate_;
}

MaterialUsage GCodeProcessor::calculateMaterialUsage(
    const std::string& gcode_content,
    const std::unordered_map<std::string, double>& material_densities,
    const std::unordered_map<std::string, double>& material_costs
) {
    material_usage_ = MaterialUsage();
    current_state_ = PrinterState(); // Reset state
    
    std::stringstream input(gcode_content);
    std::string line;
    double total_extrusion = 0.0;
    
    while (std::getline(input, line)) {
        GCodeCommand command = parseCommand(line);
        
        if (isExtrusionMove(command)) {
            double extrusion_length = calculateExtrusionLength(command);
            total_extrusion += extrusion_length;
            
            // Track per-extruder usage
            material_usage_.extruder_lengths[current_state_.current_extruder] += extrusion_length;
        }
        
        updatePrinterState(command);
    }
    
    // Calculate volumes and weights
    double filament_diameter = 1.75; // mm - assume 1.75mm filament
    double cross_sectional_area = M_PI * (filament_diameter / 2.0) * (filament_diameter / 2.0);
    
    material_usage_.length_mm = total_extrusion;
    material_usage_.volume_mm3 = total_extrusion * cross_sectional_area;
    
    // Use default density if not provided
    double density = 1.25; // g/cm³ for PLA
    if (!material_densities.empty()) {
        density = material_densities.begin()->second;
    }
    
    material_usage_.weight_g = (material_usage_.volume_mm3 / 1000.0) * density;
    
    // Calculate cost
    double cost_per_kg = 25.0; // Default $25/kg
    if (!material_costs.empty()) {
        cost_per_kg = material_costs.begin()->second;
    }
    
    material_usage_.cost = (material_usage_.weight_g / 1000.0) * cost_per_kg;
    
    return material_usage_;
}

PrintStatistics GCodeProcessor::generateStatisticsReport(const std::string& gcode_content) {
    PrintStatistics stats;
    
    stats.time_estimate = estimatePrintTime(gcode_content);
    
    std::unordered_map<std::string, double> default_densities = {{"PLA", 1.25}};
    std::unordered_map<std::string, double> default_costs = {{"PLA", 25.0}};
    
    stats.material_usage = calculateMaterialUsage(gcode_content, default_densities, default_costs);
    stats.quality_analysis = analyzePrintQuality(gcode_content);
    
    // Generate summary
    std::stringstream summary;
    summary << "Print Time: " << static_cast<int>(stats.time_estimate.total_time / 3600) << "h " 
            << static_cast<int>((stats.time_estimate.total_time / 60)) % 60 << "m\n";
    summary << "Material: " << std::fixed << std::setprecision(1) << stats.material_usage.weight_g << "g\n";
    summary << "Cost: $" << std::fixed << std::setprecision(2) << stats.material_usage.cost << "\n";
    summary << "Layers: " << stats.quality_analysis.total_layers << "\n";
    summary << "Average Speed: " << std::fixed << std::setprecision(1) 
            << stats.quality_analysis.avg_print_speed << " mm/s\n";
    
    stats.summary_text = summary.str();
    
    // Generate warnings and recommendations
    if (stats.time_estimate.total_time > 24 * 3600) {
        stats.warnings.push_back("Very long print time - consider splitting into multiple parts");
    }
    
    if (stats.quality_analysis.retraction_count > 1000) {
        stats.warnings.push_back("High number of retractions - may cause extruder wear");
        stats.recommendations.push_back("Consider optimizing part orientation or print settings");
    }
    
    if (stats.quality_analysis.avg_print_speed < 30.0) {
        stats.recommendations.push_back("Print speed is quite slow - consider increasing speeds for faster printing");
    }
    
    return stats;
}

// Helper method implementations
bool GCodeCommand::hasParameter(char param) const {
    return parameters.find(param) != parameters.end();
}

double GCodeCommand::getParameter(char param, double default_value) const {
    auto it = parameters.find(param);
    return (it != parameters.end()) ? it->second : default_value;
}

void GCodeCommand::setParameter(char param, double value) {
    parameters[param] = value;
}

void GCodeProcessor::updatePrinterState(const GCodeCommand& command) {
    if (command.type == "G") {
        switch (command.code) {
            case 1: // Linear move
            case 0: // Rapid move
            {
                if (command.hasParameter('X')) current_state_.x = command.getParameter('X');
                if (command.hasParameter('Y')) current_state_.y = command.getParameter('Y');
                if (command.hasParameter('Z')) current_state_.z = command.getParameter('Z');
                if (command.hasParameter('E')) {
                    if (current_state_.absolute_extrusion) {
                        current_state_.e = command.getParameter('E');
                    } else {
                        current_state_.e += command.getParameter('E');
                    }
                }
                if (command.hasParameter('F')) current_state_.speed = command.getParameter('F');
                break;
            }
            case 90: // Absolute positioning
                current_state_.absolute_positioning = true;
                break;
            case 91: // Relative positioning
                current_state_.absolute_positioning = false;
                break;
        }
    } else if (command.type == "M") {
        switch (command.code) {
            case 82: // Absolute extrusion
                current_state_.absolute_extrusion = true;
                break;
            case 83: // Relative extrusion
                current_state_.absolute_extrusion = false;
                break;
            case 104: // Set extruder temperature
            case 109: // Set extruder temperature and wait
            {
                int extruder = static_cast<int>(command.getParameter('T', current_state_.current_extruder));
                double temperature = command.getParameter('S', 0.0);
                if (extruder < static_cast<int>(current_state_.temperatures.size())) {
                    current_state_.temperatures[extruder] = temperature;
                }
                break;
            }
        }
    } else if (command.type == "T") {
        current_state_.current_extruder = command.code;
    }
}

bool GCodeProcessor::isExtrusionMove(const GCodeCommand& command) {
    if (command.type == "G" && (command.code == 1 || command.code == 0)) {
        return command.hasParameter('E') && command.getParameter('E') > 0.0;
    }
    return false;
}

bool GCodeProcessor::isTravelMove(const GCodeCommand& command) {
    if (command.type == "G" && (command.code == 1 || command.code == 0)) {
        return !command.hasParameter('E') || command.getParameter('E') <= 0.0;
    }
    return false;
}

double GCodeProcessor::calculateMoveDistance(const GCodeCommand& command) {
    double dx = command.hasParameter('X') ? command.getParameter('X') - current_state_.x : 0.0;
    double dy = command.hasParameter('Y') ? command.getParameter('Y') - current_state_.y : 0.0;
    double dz = command.hasParameter('Z') ? command.getParameter('Z') - current_state_.z : 0.0;
    
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double GCodeProcessor::calculateExtrusionLength(const GCodeCommand& command) {
    if (!command.hasParameter('E')) return 0.0;
    
    double e_value = command.getParameter('E');
    if (current_state_.absolute_extrusion) {
        double extrusion_length = e_value - current_state_.e;
        return std::max(0.0, extrusion_length);
    } else {
        return std::max(0.0, e_value);
    }
}

double GCodeProcessor::calculateMoveTime(double distance, double speed, double acceleration, double jerk) {
    if (distance <= 0.0 || speed <= 0.0) return 0.0;
    
    // Simplified time calculation - in reality this would be more complex
    double time_to_max_speed = speed / acceleration;
    double distance_to_max_speed = 0.5 * acceleration * time_to_max_speed * time_to_max_speed;
    
    if (distance <= 2.0 * distance_to_max_speed) {
        // Triangular velocity profile (never reach max speed)
        double max_achievable_speed = std::sqrt(distance * acceleration);
        return 2.0 * max_achievable_speed / acceleration;
    } else {
        // Trapezoidal velocity profile
        double constant_speed_distance = distance - 2.0 * distance_to_max_speed;
        double constant_speed_time = constant_speed_distance / speed;
        return 2.0 * time_to_max_speed + constant_speed_time;
    }
}

QualityAnalysis GCodeProcessor::analyzePrintQuality(const std::string& gcode_content) {
    quality_analysis_ = QualityAnalysis();
    current_state_ = PrinterState();
    
    std::stringstream input(gcode_content);
    std::string line;
    std::vector<double> speeds;
    double total_travel = 0.0;
    int retractions = 0;
    int tool_changes = 0;
    
    while (std::getline(input, line)) {
        GCodeCommand command = parseCommand(line);
        
        if (command.type == "G" && (command.code == 1 || command.code == 0)) {
            double distance = calculateMoveDistance(command);
            total_travel += distance;
            
            if (command.hasParameter('F')) {
                speeds.push_back(command.getParameter('F') / 60.0); // Convert to mm/s
            }
            
            // Check for bridging keywords in comments
            if (command.comment.find("bridge") != std::string::npos) {
                quality_analysis_.has_bridging = true;
            }
            if (command.comment.find("overhang") != std::string::npos) {
                quality_analysis_.has_overhangs = true;
            }
            if (command.comment.find("support") != std::string::npos) {
                quality_analysis_.has_supports = true;
            }
        }
        
        // Count retractions
        if (command.type == "G" && command.code == 1 && 
            command.hasParameter('E') && command.getParameter('E') < 0) {
            retractions++;
        }
        
        // Count tool changes
        if (command.type == "T") {
            tool_changes++;
        }
        
        // Count layers (simplified - look for Z changes)
        if (command.type == "G" && command.hasParameter('Z')) {
            double new_z = command.getParameter('Z');
            if (new_z != current_state_.z && new_z > current_state_.z) {
                quality_analysis_.total_layers++;
                quality_analysis_.layer_heights.push_back(new_z - current_state_.z);
            }
        }
        
        updatePrinterState(command);
    }
    
    // Calculate statistics
    if (!speeds.empty()) {
        quality_analysis_.avg_print_speed = std::accumulate(speeds.begin(), speeds.end(), 0.0) / speeds.size();
        quality_analysis_.max_print_speed = *std::max_element(speeds.begin(), speeds.end());
    }
    
    if (!quality_analysis_.layer_heights.empty()) {
        quality_analysis_.avg_layer_height = 
            std::accumulate(quality_analysis_.layer_heights.begin(), quality_analysis_.layer_heights.end(), 0.0) / 
            quality_analysis_.layer_heights.size();
    }
    
    quality_analysis_.retraction_count = retractions;
    quality_analysis_.total_travel_distance = total_travel;
    quality_analysis_.tool_changes = tool_changes;
    
    // Calculate complexity score
    quality_analysis_.complexity_score = 0.0;
    if (quality_analysis_.has_bridging) quality_analysis_.complexity_score += 0.2;
    if (quality_analysis_.has_overhangs) quality_analysis_.complexity_score += 0.2;
    if (quality_analysis_.has_supports) quality_analysis_.complexity_score += 0.3;
    if (tool_changes > 0) quality_analysis_.complexity_score += 0.3;
    
    quality_analysis_.complexity_score = std::min(1.0, quality_analysis_.complexity_score);
    
    return quality_analysis_;
}

void GCodeProcessor::addFindReplaceModification(const std::string& find, const std::string& replace) {
    ModificationOperation op;
    op.operation_name = "Find and Replace";
    op.description = "Replace '" + find + "' with '" + replace + "'";
    op.priority = 1;
    op.modify_function = [find, replace](const std::string& line) {
        std::string result = line;
        size_t pos = 0;
        while ((pos = result.find(find, pos)) != std::string::npos) {
            result.replace(pos, find.length(), replace);
            pos += replace.length();
        }
        return result;
    };
    
    modifications_.push_back(op);
}

} // namespace post_processing
} // namespace mako