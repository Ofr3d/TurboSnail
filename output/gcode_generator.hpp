/**
 * @file gcode_generator.hpp
 * @brief G-code generation for 3D printing
 */

#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <memory>
#include <functional>

#include "core/geometry/geometry_types.hpp"
#include "core/config/macro_system.hpp"
#include "core/config/turbo_snail_purge.hpp"
#include "core/config/printer_profile.hpp"

namespace turbo_snail {
namespace output {

struct GCodeSettings {
    // Layer settings
    double layer_height = 0.2;
    double first_layer_height = 0.3;
    
    // Printer profile integration
    config::PrinterProfile printer_profile;
    
    // Extrusion settings
    double nozzle_diameter = 0.4;
    double extrusion_multiplier = 1.0;
    double filament_diameter = 1.75;
    
    // Speed settings (mm/s)
    double print_speed = 50.0;
    double first_layer_speed = 25.0;
    double travel_speed = 100.0;
    double infill_speed = 60.0;
    double perimeter_speed = 40.0;
    
    // Temperature settings
    int nozzle_temperature = 210;
    int bed_temperature = 60;
    int first_layer_nozzle_temp = 215;
    int first_layer_bed_temp = 65;
    
    // ADHESION SETTINGS - CRITICAL FOR G-CODE OUTPUT
    enum class AdhesionType { NONE, SKIRT, BRIM, RAFT };
    AdhesionType bed_adhesion_type = AdhesionType::SKIRT;
    
    // Skirt settings
    int skirt_line_count = 2;
    double skirt_distance = 6.0;
    int skirt_height = 1;
    
    // Brim settings
    double brim_width = 8.0;
    int brim_line_count = 10;
    
    // Raft settings
    int raft_layers = 3;
    double raft_contact_z_distance = 0.2;
    double raft_base_speed = 15.0;
    
    // COOLING SETTINGS - ENHANCED FOR G-CODE
    bool enable_cooling = true;
    double fan_speed = 100.0;
    double max_fan_speed = 100.0;
    double min_fan_speed = 35.0;
    int cooling_start_layer = 2;
    double bridge_fan_speed = 100.0;
    double overhang_fan_speed = 100.0;
    
    // SUPPORT SETTINGS - ENHANCED FOR G-CODE 
    bool enable_support = true;
    double support_overhang_threshold = 45.0;
    double support_density = 0.15;
    bool enable_support_interface = true;
    int support_interface_layers = 2;
    double support_interface_density = 0.8;
    
    // Infill settings
    double infill_density = 0.15;
    int infill_pattern = 0; // 0=lines, 1=grid, 2=cubic, 3=honeycomb, 4=gyroid, 5=triangular
    
    // Retraction settings
    double retraction_distance = 1.0;
    double retraction_speed = 35.0;
    double retraction_extra_prime = 0.0;
    
    // Support settings
    bool generate_supports = true;
    
    // Print bed settings (use printer_profile.build_volume_* and build_platform instead)
    // Legacy fields - DEPRECATED: Use printer_profile.build_volume_* instead
    double bed_size_x = 220.0;  // DEPRECATED
    double bed_size_y = 220.0;  // DEPRECATED
    double bed_size_z = 250.0;  // DEPRECATED
    
    // Quality settings
    int perimeter_count = 2;
    double line_width = 0.4;
    
    // Advanced settings
    bool use_adaptive_layers = false;
    bool use_smart_supports = true;
    bool optimize_travel_moves = true;
};

struct GCodeResult {
    bool success = false;
    std::string gcode;
    std::string error_message;
    
    // Statistics
    size_t total_lines = 0;
    double estimated_print_time = 0.0; // seconds
    double filament_used = 0.0; // mm
    double filament_cost = 0.0;
    size_t layer_count = 0;
    size_t tool_changes = 0;
    
    // Performance metrics
    double generation_time = 0.0; // seconds
    size_t total_moves = 0;
    size_t extrusion_moves = 0;
    size_t travel_moves = 0;
    size_t retraction_count = 0;
};

/**
 * @brief High-performance G-code generator for 3D printing
 */
class GCodeGenerator {
public:
    GCodeGenerator();
    ~GCodeGenerator() = default;
    
    /**
     * @brief Generate G-code from sliced contours
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings G-code generation settings
     * @return Generated G-code result
     */
    GCodeResult generate_gcode(const std::vector<geometry::Polygons>& layer_contours,
                              const std::vector<double>& layer_heights,
                              const GCodeSettings& settings);
    
    /**
     * @brief Generate G-code with advanced industrial-grade optimization
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings G-code generation settings
     * @param enable_optimization Enable industrial-grade optimization
     * @return Generated G-code result with optimization
     */
    GCodeResult generate_advanced_gcode(const std::vector<geometry::Polygons>& layer_contours,
                                       const std::vector<double>& layer_heights,
                                       const GCodeSettings& settings,
                                       bool enable_optimization = true);
    
    /**
     * @brief Set progress callback for long operations
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    std::stringstream gcode_stream_;
    GCodeSettings current_settings_;
    std::function<void(double)> progress_callback_;
    
    // Current printer state
    geometry::Point3D current_position_;
    double current_e_ = 0.0;
    double current_feed_rate_ = 0.0;
    bool retracted_ = false;
    int current_tool_ = 0;
    
    // Statistics tracking
    double total_filament_used_ = 0.0;
    double estimated_time_ = 0.0;
    size_t move_count_ = 0;
    size_t retraction_count_ = 0;
    
    // Macro system integration
    std::unique_ptr<config::MacroManager> macro_manager_;
    config::MacroContext macro_context_;

    // Industrial optimization system
    std::unique_ptr<class IndustrialOptimizationManager> optimization_manager_;
    
    // G-code generation methods  
    void generate_header(const GCodeSettings& settings);
    void generate_footer(const GCodeSettings& settings);
    void generate_turbo_snail_purge(const GCodeSettings& settings);
    
    // Macro execution methods
    void execute_macros(config::MacroType type);
    void update_macro_context(size_t layer_index, const GCodeSettings& settings);
    void generate_layer(const geometry::Polygons& contours, 
                       double layer_z, 
                       size_t layer_index,
                       const GCodeSettings& settings);
    
    // Movement and extrusion
    void move_to(const geometry::Point3D& position, double feed_rate = 0.0, bool extrude = false);
    void extrude_to(const geometry::Point3D& position, double feed_rate = 0.0);
    void travel_to(const geometry::Point3D& position, double feed_rate = 0.0);
    
    // Extrusion calculations
    double calculate_extrusion_amount(const geometry::Point3D& from, 
                                     const geometry::Point3D& to,
                                     double line_width,
                                     double layer_height) const;
    
    // Retraction
    void retract();
    void prime();
    
    // Temperature control
    void set_nozzle_temperature(int temperature, bool wait = false);
    void set_bed_temperature(int temperature, bool wait = false);
    
    // Infill generation
    geometry::Polygons generate_infill(const geometry::Polygons& contours, 
                                      const GCodeSettings& settings);
    geometry::Polygons generate_line_infill(const geometry::Polygons& contours,
                                           double spacing, 
                                           double angle = 0.0);
    geometry::Polygons generate_grid_infill(const geometry::Polygons& contours,
                                           double spacing);
    geometry::Polygons generate_honeycomb_infill(const geometry::Polygons& contours,
                                                double spacing);
    geometry::Polygons generate_gyroid_infill(const geometry::Polygons& contours,
                                             double spacing);
    geometry::Polygons generate_triangular_infill(const geometry::Polygons& contours,
                                                 double spacing);
    
    // Perimeter generation
    geometry::Polygons generate_perimeters(const geometry::Polygons& contours,
                                          int perimeter_count,
                                          double line_width);
    
    // Support generation
    geometry::Polygons generate_supports(const std::vector<geometry::Polygons>& all_layers,
                                        const std::vector<double>& layer_heights,
                                        const GCodeSettings& settings);
    
    // Path optimization
    void optimize_path_order(geometry::Polygons& contours);
    geometry::Point2D find_optimal_start_point(const geometry::Polygon& contour,
                                              const geometry::Point3D& current_pos);
    
    // Utility methods
    void emit_gcode_line(const std::string& line);
    void emit_comment(const std::string& comment);
    void update_progress(double progress);
    double calculate_move_time(const geometry::Point3D& from, 
                              const geometry::Point3D& to, 
                              double feed_rate) const;
    
    // Validation
    bool validate_settings(const GCodeSettings& settings, std::string& error_message);
    bool validate_contours(const std::vector<geometry::Polygons>& layer_contours,
                          std::string& error_message);
};

/**
 * @brief Utility functions for G-code generation
 */
namespace gcode_utils {
    /**
     * @brief Format G-code coordinate
     */
    std::string format_coordinate(char axis, double value, int precision = 3);
    
    /**
     * @brief Format feedrate
     */
    std::string format_feedrate(double feed_rate);
    
    /**
     * @brief Calculate print time estimate
     */
    double estimate_print_time(const std::string& gcode);
    
    /**
     * @brief Calculate filament usage
     */
    double calculate_filament_usage(const std::string& gcode, double filament_diameter = 1.75);
    
    /**
     * @brief Validate G-code syntax
     */
    bool validate_gcode(const std::string& gcode, std::string& error_message);
}

} // namespace output
} // namespace turbo_snail