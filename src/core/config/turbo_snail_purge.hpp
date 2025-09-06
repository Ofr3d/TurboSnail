/**
 * @file turbo_snail_purge.hpp
 * @brief Turbo Snail signature purging line generator
 * 
 * Creates the iconic spiral snail + trail purging pattern that adapts
 * to any printer's build bed size. Based on the Turbo Snail logo design.
 */

#pragma once

#include "printer_profile.hpp"
#include <string>
#include <vector>
#include <cmath>

namespace turbo_snail::config {

/**
 * @brief Coordinates for purge line path
 */
struct PurgePoint {
    double x, y, z;
    double extrusion_amount;
    double feed_rate;
    std::string comment;
};

/**
 * @brief Turbo Snail purging line generator
 * 
 * Generates the signature spiral snail + trail pattern from the logo,
 * automatically scaled to fit within the printer's build area.
 */
class TurboSnailPurgeGenerator {
public:
    /**
     * @brief Generate Turbo Snail purging G-code for specific printer
     */
    static std::string generate_purge_gcode(const PrinterProfile& printer, 
                                          double layer_height = 0.3,
                                          double nozzle_diameter = 0.4);
    
    /**
     * @brief Generate purge path points (for visualization or custom processing)
     */
    static std::vector<PurgePoint> generate_purge_path(const PrinterProfile& printer,
                                                     double layer_height = 0.3,
                                                     double nozzle_diameter = 0.4);
    
    /**
     * @brief Calculate optimal snail trail configuration for printer bed
     */
    static PrinterProfile::PurgingSystem::SnailTrailConfig calculate_optimal_config(
        double bed_width, double bed_depth, const std::string& orientation = "left");
    
    /**
     * @brief Validate that purge pattern fits within bed boundaries
     */
    static bool validate_purge_fits(const PrinterProfile& printer,
                                  const PrinterProfile::PurgingSystem::SnailTrailConfig& config);
    
    /**
     * @brief Get ASCII art representation of the purge pattern (for preview)
     */
    static std::string get_ascii_preview(const PrinterProfile& printer);

    /**
     * @brief Geometric constants based on the logo design
     */
    static constexpr double SPIRAL_TURNS = 2.5;           // Number of spiral turns
    static constexpr double SPIRAL_TIGHTNESS = 0.8;      // How tight the spiral is
    static constexpr double TRAIL_THICKNESS_RATIO = 1.2; // Trail line width vs normal
    static constexpr double POINTS_PER_TURN = 16;        // Resolution of spiral
    static constexpr double SAFE_MARGIN = 5.0;           // mm from bed edges

private:
    /**
     * @brief Generate the spiral snail shell part
     */
    static std::vector<PurgePoint> generate_snail_spiral(double center_x, double center_y, 
                                                       double diameter, double layer_height,
                                                       double extrusion_rate);
    
    /**
     * @brief Generate the straight trail part
     */
    static std::vector<PurgePoint> generate_snail_trail(double start_x, double start_y,
                                                      double length, double layer_height,
                                                      double extrusion_rate, 
                                                      const std::string& direction = "horizontal");
    
    /**
     * @brief Calculate extrusion amount for line segment
     */
    static double calculate_extrusion(double distance, double line_width, 
                                    double layer_height, double filament_diameter = 1.75);
    
    /**
     * @brief Convert path points to G-code
     */
    static std::string points_to_gcode(const std::vector<PurgePoint>& points,
                                     const std::string& printer_name);
};

/**
 * @brief Utility functions for purge system management
 */
namespace purge_utils {
    /**
     * @brief Get user-friendly description of purge type
     */
    std::string purge_type_description(PrinterProfile::PurgingSystem::PurgeType type);
    
    /**
     * @brief Estimate purge time in seconds
     */
    double estimate_purge_time(const PrinterProfile& printer, double feed_rate = 1800.0);
    
    /**
     * @brief Calculate total filament used in purge
     */
    double calculate_purge_filament(const PrinterProfile& printer, double layer_height = 0.3);
    
    /**
     * @brief Create backup of original OEM purge before switching to Turbo Snail
     */
    bool backup_oem_purge(PrinterProfile& printer, const std::string& original_gcode);
    
    /**
     * @brief Restore original OEM purge
     */
    std::string restore_oem_purge(const PrinterProfile& printer);
    
    /**
     * @brief Validate custom user purge G-code
     */
    bool validate_custom_purge(const std::string& gcode, std::string& error_message);
}

} // namespace turbo_snail::config