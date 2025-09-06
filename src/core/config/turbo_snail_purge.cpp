/**
 * @file turbo_snail_purge.cpp
 * @brief Implementation of Turbo Snail signature purging line generator
 */

#include "turbo_snail_purge.hpp"
#include "../../utils/logging.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail::config {

std::string TurboSnailPurgeGenerator::generate_purge_gcode(const PrinterProfile& printer, 
                                                         double layer_height,
                                                         double nozzle_diameter) {
    auto points = generate_purge_path(printer, layer_height, nozzle_diameter);
    return points_to_gcode(points, printer.name);
}

std::vector<PurgePoint> TurboSnailPurgeGenerator::generate_purge_path(const PrinterProfile& printer,
                                                                     double layer_height,
                                                                     double nozzle_diameter) {
    std::vector<PurgePoint> path;
    
    // Get optimal configuration for this printer
    auto config = printer.purging_system.snail_config;
    if (config.adapt_to_bed_size) {
        config = calculate_optimal_config(printer.build_volume_x, printer.build_volume_y, 
                                        config.orientation);
    }
    
    // Validate that the pattern fits
    if (!validate_purge_fits(printer, config)) {
        utils::Logger::instance().warn("Turbo Snail purge pattern too large for bed, scaling down");
        // Scale down by 80% and try again
        config.spiral_diameter *= 0.8;
        config.trail_length *= 0.8;
    }
    
    double extrusion_rate = calculate_extrusion(1.0, nozzle_diameter * 1.2, layer_height);
    
    // Generate the spiral snail shell (the geometric part of the logo)
    auto spiral_points = generate_snail_spiral(config.start_x + config.spiral_diameter/2, 
                                              config.start_y + config.spiral_diameter/2,
                                              config.spiral_diameter, layer_height, extrusion_rate);
    
    // Generate the trail (the purge line extending from the snail)
    double trail_start_x = config.start_x + config.spiral_diameter;
    double trail_start_y = config.start_y + config.spiral_diameter/2;
    
    auto trail_points = generate_snail_trail(trail_start_x, trail_start_y,
                                            config.trail_length, layer_height, 
                                            extrusion_rate, "horizontal");
    
    // Combine spiral and trail
    path.insert(path.end(), spiral_points.begin(), spiral_points.end());
    path.insert(path.end(), trail_points.begin(), trail_points.end());
    
    utils::Logger::instance().info("Generated Turbo Snail purge pattern with " + 
                                  std::to_string(path.size()) + " points");
    
    return path;
}

PrinterProfile::PurgingSystem::SnailTrailConfig TurboSnailPurgeGenerator::calculate_optimal_config(
    double bed_width, double bed_depth, const std::string& orientation) {
    
    PrinterProfile::PurgingSystem::SnailTrailConfig config;
    
    // Calculate maximum sizes that fit on the bed with safe margins
    double available_width = bed_width - (2 * SAFE_MARGIN);
    double available_depth = bed_depth - (2 * SAFE_MARGIN);
    
    // Spiral diameter should be reasonable but not too large
    config.spiral_diameter = std::min(12.0, available_depth * 0.15);
    
    // Trail length should use remaining space efficiently
    config.trail_length = std::min(available_width - config.spiral_diameter - 10.0, 60.0);
    
    // Position based on orientation
    if (orientation == "left") {
        config.start_x = SAFE_MARGIN;
        config.start_y = SAFE_MARGIN;
    } else if (orientation == "right") {
        config.start_x = bed_width - config.spiral_diameter - config.trail_length - SAFE_MARGIN;
        config.start_y = SAFE_MARGIN;
    } else { // center
        config.start_x = (bed_width - config.spiral_diameter - config.trail_length) / 2.0;
        config.start_y = SAFE_MARGIN;
    }
    
    // Adjust purge amount based on pattern size
    config.purge_amount = (config.spiral_diameter + config.trail_length) * 0.3;
    config.orientation = orientation;
    config.adapt_to_bed_size = true;
    
    return config;
}

bool TurboSnailPurgeGenerator::validate_purge_fits(const PrinterProfile& printer,
                                                  const PrinterProfile::PurgingSystem::SnailTrailConfig& config) {
    double total_width = config.spiral_diameter + config.trail_length;
    double total_height = config.spiral_diameter;
    
    bool fits_x = (config.start_x + total_width + SAFE_MARGIN) <= printer.build_volume_x;
    bool fits_y = (config.start_y + total_height + SAFE_MARGIN) <= printer.build_volume_y;
    
    return fits_x && fits_y;
}

std::string TurboSnailPurgeGenerator::get_ascii_preview(const PrinterProfile& printer) {
    auto config = printer.purging_system.snail_config;
    if (config.adapt_to_bed_size) {
        config = calculate_optimal_config(printer.build_volume_x, printer.build_volume_y);
    }
    
    std::stringstream preview;
    preview << "; Turbo Snail Purge Preview for " << printer.name << "\n";
    preview << "; Bed size: " << printer.build_volume_x << "x" << printer.build_volume_y << "mm\n";
    preview << "; Pattern: ";
    
    // ASCII representation of the snail + trail pattern
    preview << "  ○○○○○ ────────────\n";
    preview << "; ○○●○○○ (snail)  (trail " << config.trail_length << "mm)\n";
    preview << ";  ○○○○○\n";
    preview << "; Position: " << config.start_x << "," << config.start_y << "mm\n";
    preview << "; Size: " << config.spiral_diameter << "mm spiral + " << config.trail_length << "mm trail\n";
    preview << "; Total filament: ~" << std::fixed << std::setprecision(1) << config.purge_amount << "mm\n";
    
    return preview.str();
}

std::vector<PurgePoint> TurboSnailPurgeGenerator::generate_snail_spiral(double center_x, double center_y, 
                                                                       double diameter, double layer_height,
                                                                       double extrusion_rate) {
    std::vector<PurgePoint> points;
    
    double radius = diameter / 2.0;
    int total_points = static_cast<int>(SPIRAL_TURNS * POINTS_PER_TURN);
    
    // Generate the geometric spiral from the logo design
    for (int i = 0; i <= total_points; ++i) {
        double t = static_cast<double>(i) / POINTS_PER_TURN;
        double angle = t * 2.0 * M_PI;
        
        // Spiral equation: radius decreases as we go inward
        double current_radius = radius * (1.0 - (t / SPIRAL_TURNS) * SPIRAL_TIGHTNESS);
        
        double x = center_x + current_radius * std::cos(angle);
        double y = center_y + current_radius * std::sin(angle);
        
        PurgePoint point;
        point.x = x;
        point.y = y;
        point.z = layer_height;
        point.extrusion_amount = extrusion_rate;
        point.feed_rate = 1200.0; // Slower for precise spiral
        point.comment = (i == 0) ? "Start Turbo Snail spiral" : 
                       (i == total_points) ? "End spiral" : "";
        
        points.push_back(point);
    }
    
    return points;
}

std::vector<PurgePoint> TurboSnailPurgeGenerator::generate_snail_trail(double start_x, double start_y,
                                                                      double length, double layer_height,
                                                                      double extrusion_rate, 
                                                                      const std::string& direction) {
    std::vector<PurgePoint> points;
    
    int segments = static_cast<int>(length / 2.0); // One point every 2mm
    
    for (int i = 0; i <= segments; ++i) {
        double progress = static_cast<double>(i) / segments;
        
        PurgePoint point;
        
        if (direction == "horizontal") {
            point.x = start_x + (length * progress);
            point.y = start_y;
        } else { // vertical
            point.x = start_x;
            point.y = start_y + (length * progress);
        }
        
        point.z = layer_height;
        point.extrusion_amount = extrusion_rate * TRAIL_THICKNESS_RATIO; // Slightly thicker trail
        point.feed_rate = 1800.0; // Normal speed for trail
        point.comment = (i == 0) ? "Start snail trail" : 
                       (i == segments) ? "End Turbo Snail purge" : "";
        
        points.push_back(point);
    }
    
    return points;
}

double TurboSnailPurgeGenerator::calculate_extrusion(double distance, double line_width, 
                                                   double layer_height, double filament_diameter) {
    double cross_section_area = line_width * layer_height;
    double filament_cross_section = M_PI * std::pow(filament_diameter / 2.0, 2);
    
    return (distance * cross_section_area) / filament_cross_section;
}

std::string TurboSnailPurgeGenerator::points_to_gcode(const std::vector<PurgePoint>& points,
                                                    const std::string& printer_name) {
    std::stringstream gcode;
    
    // Header with Turbo Snail branding
    gcode << "; ═══════════════════════════════════════════════════════════════\n";
    gcode << "; 🐌⚡ TURBO SNAIL SIGNATURE PURGE LINE ⚡🐌\n";
    gcode << "; Lightning-Fast Precision Purging System\n";
    gcode << "; Printer: " << printer_name << "\n";
    gcode << "; Pattern: Geometric spiral + trail (based on Turbo Snail logo)\n";
    gcode << "; Points: " << points.size() << "\n";
    gcode << "; ═══════════════════════════════════════════════════════════════\n";
    
    if (points.empty()) {
        gcode << "; Error: No purge points generated\n";
        return gcode.str();
    }
    
    // Move to start position without extruding
    const auto& first_point = points[0];
    gcode << std::fixed << std::setprecision(3);
    gcode << "G1 X" << first_point.x << " Y" << first_point.y << " Z" << first_point.z;
    gcode << " F" << first_point.feed_rate << " ; Move to start of Turbo Snail\n";
    gcode << "G92 E0 ; Reset extruder\n";
    
    double cumulative_extrusion = 0.0;
    
    // Generate purge path
    for (size_t i = 0; i < points.size(); ++i) {
        const auto& point = points[i];
        cumulative_extrusion += point.extrusion_amount;
        
        gcode << "G1 X" << point.x << " Y" << point.y << " Z" << point.z;
        gcode << " E" << cumulative_extrusion << " F" << point.feed_rate;
        
        if (!point.comment.empty()) {
            gcode << " ; " << point.comment;
        }
        gcode << "\n";
    }
    
    // Footer
    gcode << "G92 E0 ; Reset extruder after Turbo Snail purge\n";
    gcode << "; 🐌⚡ Turbo Snail purge complete - Ready for lightning-fast printing! ⚡🐌\n";
    
    return gcode.str();
}

// Utility functions implementation
namespace purge_utils {

std::string purge_type_description(PrinterProfile::PurgingSystem::PurgeType type) {
    switch (type) {
        case PrinterProfile::PurgingSystem::TURBO_SNAIL_TRAIL:
            return "Turbo Snail Signature Purge - Geometric spiral + trail pattern for optimal priming";
        case PrinterProfile::PurgingSystem::OEM_ORIGINAL:
            return "Original Equipment Manufacturer purge line (as designed by printer maker)";
        case PrinterProfile::PurgingSystem::CUSTOM_USER:
            return "Custom user-defined purge sequence";
        default:
            return "Unknown purge type";
    }
}

double estimate_purge_time(const PrinterProfile& printer, double feed_rate) {
    auto config = printer.purging_system.snail_config;
    
    // Estimate total distance
    double spiral_distance = config.spiral_diameter * M_PI * TurboSnailPurgeGenerator::SPIRAL_TURNS;
    double trail_distance = config.trail_length;
    double total_distance = spiral_distance + trail_distance;
    
    // Time = distance / speed (convert feed_rate from mm/min to mm/s)
    return total_distance / (feed_rate / 60.0);
}

double calculate_purge_filament(const PrinterProfile& printer, double layer_height) {
    auto config = printer.purging_system.snail_config;
    
    if (config.adapt_to_bed_size) {
        config = TurboSnailPurgeGenerator::calculate_optimal_config(
            printer.build_volume_x, printer.build_volume_y, config.orientation);
    }
    
    return config.purge_amount;
}

bool backup_oem_purge(PrinterProfile& printer, const std::string& original_gcode) {
    printer.purging_system.oem_purge_gcode = original_gcode;
    utils::Logger::instance().info("Backed up OEM purge for: " + printer.name);
    return true;
}

std::string restore_oem_purge(const PrinterProfile& printer) {
    if (printer.purging_system.oem_purge_gcode.empty()) {
        utils::Logger::instance().warn("No OEM purge backup found for: " + printer.name);
        return "";
    }
    return printer.purging_system.oem_purge_gcode;
}

bool validate_custom_purge(const std::string& gcode, std::string& error_message) {
    if (gcode.empty()) {
        error_message = "Custom purge G-code cannot be empty";
        return false;
    }
    
    // Check for potentially dangerous commands
    std::vector<std::string> dangerous_commands = {"M999", "M112", "M81", "M80"};
    
    for (const auto& cmd : dangerous_commands) {
        if (gcode.find(cmd) != std::string::npos) {
            error_message = "Dangerous command found: " + cmd;
            return false;
        }
    }
    
    // Ensure it contains movement commands
    if (gcode.find("G1") == std::string::npos && gcode.find("G0") == std::string::npos) {
        error_message = "Purge G-code must contain movement commands (G0/G1)";
        return false;
    }
    
    return true;
}

} // namespace purge_utils

} // namespace turbo_snail::config