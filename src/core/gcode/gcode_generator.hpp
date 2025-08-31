#pragma once

/**
 * @file gcode_generator.hpp
 * @brief Commercial-quality G-code generation engine
 * 
 * Generates production-ready G-code that works with all major 3D printer
 * firmwares: Marlin, Klipper, RepRap, Smoothie, etc.
 * 
 * Features:
 * - Multi-firmware compatibility
 * - Advanced features (Linear Advance, Pressure Advance, Input Shaping)
 * - Optimal move planning and acceleration
 * - Print time estimation
 * - Filament usage calculation
 * - Error prevention and validation
 */

#include "../slicing/precision_slicer.hpp"
#include "../geometry/geometry_types.hpp"
#include "../../utils/logging.hpp"
#include <string>
#include <vector>
#include <memory>
#include <fstream>

namespace mako::gcode {

/**
 * @brief Firmware types for G-code compatibility
 */
enum class FirmwareType {
    MARLIN,        // Marlin 2.x (most common)
    KLIPPER,       // Klipper (high-performance)
    REPRAP,        // RepRap Firmware
    SMOOTHIE,      // Smoothieware
    GENERIC        // Basic G-code only
};

/**
 * @brief Print settings that affect G-code generation
 */
struct PrintSettings {
    // Temperatures
    int nozzle_temp = 210;              // °C
    int bed_temp = 60;                  // °C
    int nozzle_temp_first_layer = 215;  // °C for better adhesion
    int bed_temp_first_layer = 65;      // °C
    
    // Speeds (mm/s)
    double print_speed = 50.0;
    double perimeter_speed = 30.0;
    double infill_speed = 80.0;
    double first_layer_speed = 20.0;
    double travel_speed = 150.0;
    
    // Extrusion settings
    double nozzle_diameter = 0.4;       // mm
    double filament_diameter = 1.75;    // mm
    double extrusion_multiplier = 1.0;  // Flow rate adjustment
    double linear_advance_k = 0.0;      // Linear advance factor
    
    // Retraction
    double retraction_distance = 4.0;   // mm
    double retraction_speed = 45.0;     // mm/s
    double retraction_extra_prime = 0.0; // mm
    
    // Z-hop during travel
    bool z_hop_enabled = false;
    double z_hop_height = 0.2;          // mm
    
    // Bed mesh/leveling
    bool bed_leveling_enabled = true;
    std::string bed_leveling_type = "bilinear"; // bilinear, 3point, mesh
    
    // Advanced features
    bool pressure_advance_enabled = false;
    double pressure_advance_value = 0.0;
    bool input_shaping_enabled = false;
    std::string input_shaping_type = "mzv";
};

/**
 * @brief Printer-specific configuration
 */
struct PrinterProfile {
    std::string name = "Generic";
    FirmwareType firmware = FirmwareType::MARLIN;
    
    // Build volume
    double bed_size_x = 220.0;          // mm
    double bed_size_y = 220.0;          // mm
    double bed_size_z = 250.0;          // mm
    
    // Physical limits
    double max_feedrate_x = 300.0;      // mm/s
    double max_feedrate_y = 300.0;      // mm/s
    double max_feedrate_z = 5.0;        // mm/s
    double max_feedrate_e = 25.0;       // mm/s
    
    // Acceleration limits
    double max_acceleration_x = 3000.0; // mm/s²
    double max_acceleration_y = 3000.0; // mm/s²
    double max_acceleration_z = 100.0;  // mm/s²
    double max_acceleration_e = 5000.0; // mm/s²
    
    // Jerk limits
    double max_jerk_x = 10.0;           // mm/s
    double max_jerk_y = 10.0;           // mm/s
    double max_jerk_z = 0.4;            // mm/s
    double max_jerk_e = 5.0;            // mm/s
    
    // Start/end G-code
    std::string start_gcode;
    std::string end_gcode;
    std::string layer_change_gcode;
    
    // Features supported by this printer/firmware
    bool supports_linear_advance = true;
    bool supports_pressure_advance = false;
    bool supports_input_shaping = false;
    bool supports_arc_moves = false;    // G2/G3 commands
};

/**
 * @brief G-code generation result
 */
struct GCodeResult {
    bool success = false;
    std::string error_message;
    
    // Output information
    std::string output_file;
    size_t total_lines = 0;
    size_t total_commands = 0;
    
    // Print estimates
    double estimated_print_time_minutes = 0.0;
    double estimated_filament_length_mm = 0.0;
    double estimated_filament_weight_grams = 0.0;
    double estimated_filament_cost_dollars = 0.0;
    
    // Layer information
    int total_layers = 0;
    double total_height_mm = 0.0;
    
    // Movement analysis
    double total_travel_distance_mm = 0.0;
    double total_extrusion_distance_mm = 0.0;
    size_t retraction_count = 0;
    
    // Quality checks
    bool has_warnings = false;
    std::vector<std::string> warnings;
    bool bounds_check_passed = true;
    bool speed_check_passed = true;
    
    // Performance metrics
    double generation_time_seconds = 0.0;
    size_t memory_usage_mb = 0;
};

/**
 * @brief Individual G-code command
 */
struct GCodeCommand {
    std::string command;        // e.g., "G1"
    std::string parameters;     // e.g., "X10 Y20 F1500"
    std::string comment;        // Optional comment
    
    // Movement data (for analysis)
    geometry::Point3D start_pos;
    geometry::Point3D end_pos;
    double feedrate = 0.0;
    double extrude_amount = 0.0;
    bool is_travel_move = false;
};

/**
 * @brief Production G-code generator
 * 
 * Converts sliced layers into optimized G-code for any 3D printer.
 * Handles complex motion planning, acceleration limits, and firmware
 * compatibility automatically.
 * 
 * Usage:
 * ```cpp
 * GCodeGenerator generator;
 * PrinterProfile profile = load_printer_profile("ender3");
 * PrintSettings settings;
 * settings.layer_height = 0.2;
 * 
 * auto result = generator.generate(slicing_result, profile, settings, "output.gcode");
 * ```
 */
class GCodeGenerator {
public:
    /**
     * @brief Constructor
     */
    GCodeGenerator();
    
    /**
     * @brief Destructor
     */
    ~GCodeGenerator();
    
    // ========================================================================
    // MAIN G-CODE GENERATION API
    // ========================================================================
    
    /**
     * @brief Generate complete G-code file from sliced layers
     * 
     * @param slicing_result Output from PrecisionSlicer
     * @param printer_profile Printer configuration
     * @param print_settings Print parameters
     * @param output_file Path to write G-code
     * @return Generation result with statistics
     */
    GCodeResult generate(const slicing::SlicingResult& slicing_result,
                        const PrinterProfile& printer_profile,
                        const PrintSettings& print_settings,
                        const std::string& output_file);
    
    /**
     * @brief Generate G-code to string (for preview or analysis)
     * 
     * @param slicing_result Sliced layers
     * @param printer_profile Printer configuration  
     * @param print_settings Print parameters
     * @return G-code as string
     */
    std::string generate_to_string(const slicing::SlicingResult& slicing_result,
                                  const PrinterProfile& printer_profile,
                                  const PrintSettings& print_settings);
    
    /**
     * @brief Generate single layer G-code (for incremental processing)
     * 
     * @param layer Single layer data
     * @param layer_number Layer index
     * @param printer_profile Printer configuration
     * @param print_settings Print parameters
     * @return G-code commands for this layer
     */
    std::vector<GCodeCommand> generate_layer(const slicing::LayerSlice& layer,
                                            int layer_number,
                                            const PrinterProfile& printer_profile,
                                            const PrintSettings& print_settings);
    
    // ========================================================================
    // SPECIALIZED GENERATION FUNCTIONS
    // ========================================================================
    
    /**
     * @brief Generate start G-code sequence
     * 
     * Includes homing, heating, bed leveling, priming, etc.
     * 
     * @param printer_profile Printer configuration
     * @param print_settings Print parameters
     * @return Start G-code commands
     */
    std::vector<GCodeCommand> generate_start_gcode(const PrinterProfile& printer_profile,
                                                  const PrintSettings& print_settings);
    
    /**
     * @brief Generate end G-code sequence
     * 
     * Includes cooling, retraction, homing, motor disable, etc.
     * 
     * @param printer_profile Printer configuration
     * @param print_settings Print parameters
     * @return End G-code commands
     */
    std::vector<GCodeCommand> generate_end_gcode(const PrinterProfile& printer_profile,
                                               const PrintSettings& print_settings);
    
    /**
     * @brief Generate toolpath for polygon perimeter
     * 
     * @param polygon Perimeter to trace
     * @param z_height Layer height
     * @param line_width Extrusion width
     * @param speed Print speed
     * @param is_outer_perimeter True if outermost perimeter
     * @return Toolpath commands
     */
    std::vector<GCodeCommand> generate_perimeter_toolpath(const geometry::Polygon& polygon,
                                                         double z_height,
                                                         double line_width,
                                                         double speed,
                                                         bool is_outer_perimeter = false);
    
    // ========================================================================
    // PRINT TIME & COST ESTIMATION  
    // ========================================================================
    
    /**
     * @brief Calculate accurate print time from G-code
     * 
     * Takes into account acceleration, jerk limits, and actual motion planning.
     * 
     * @param commands G-code command sequence
     * @param printer_profile Printer limits
     * @return Estimated print time in minutes
     */
    double calculate_print_time(const std::vector<GCodeCommand>& commands,
                              const PrinterProfile& printer_profile);
    
    /**
     * @brief Calculate filament usage
     * 
     * @param commands G-code commands
     * @param filament_diameter Filament diameter (mm)
     * @param filament_density Material density (g/cm³)
     * @return Filament length (mm) and weight (g)
     */
    std::pair<double, double> calculate_filament_usage(const std::vector<GCodeCommand>& commands,
                                                      double filament_diameter = 1.75,
                                                      double filament_density = 1.25);
    
    // ========================================================================
    // VALIDATION & OPTIMIZATION
    // ========================================================================
    
    /**
     * @brief Validate G-code against printer limits
     * 
     * @param commands G-code to validate
     * @param printer_profile Printer constraints
     * @return Validation warnings
     */
    std::vector<std::string> validate_gcode(const std::vector<GCodeCommand>& commands,
                                           const PrinterProfile& printer_profile);
    
    /**
     * @brief Optimize G-code for better print quality
     * 
     * - Removes unnecessary moves
     * - Optimizes acceleration
     * - Adds arc fitting (if supported)
     * - Balances speeds for quality vs time
     * 
     * @param commands Input G-code
     * @param printer_profile Printer capabilities
     * @return Optimized G-code
     */
    std::vector<GCodeCommand> optimize_gcode(const std::vector<GCodeCommand>& commands,
                                            const PrinterProfile& printer_profile);
    
    // ========================================================================
    // CONFIGURATION
    // ========================================================================
    
    /**
     * @brief Set extrusion calculation mode
     */
    void set_absolute_extrusion(bool absolute);
    
    /**
     * @brief Enable/disable motion planning optimization
     */
    void set_motion_planning(bool enable);
    
    /**
     * @brief Set precision for coordinates (decimal places)
     */
    void set_coordinate_precision(int decimal_places);
    
private:
    // ========================================================================
    // INTERNAL IMPLEMENTATION
    // ========================================================================
    
    class Impl;
    std::unique_ptr<Impl> impl_;
    
    utils::Logger& logger_;
    
    // Internal generation functions
    void write_command(std::ofstream& file, const GCodeCommand& cmd);
    GCodeCommand create_move_command(const geometry::Point3D& to, double feedrate, double extrude = 0.0);
    GCodeCommand create_temperature_command(int temp, bool bed = false);
    GCodeCommand create_home_command(const std::string& axes = "");
    
    // Motion planning
    double calculate_move_time(const GCodeCommand& cmd, const PrinterProfile& profile);
    double plan_acceleration(const GCodeCommand& from, const GCodeCommand& to, const PrinterProfile& profile);
    
    // Extrusion calculation
    double calculate_extrusion_amount(double line_length, double line_width, double layer_height, 
                                    double nozzle_diameter, double filament_diameter, double multiplier);
    
    // Optimization algorithms
    std::vector<GCodeCommand> remove_redundant_moves(const std::vector<GCodeCommand>& commands);
    std::vector<GCodeCommand> optimize_travel_moves(const std::vector<GCodeCommand>& commands);
    std::vector<GCodeCommand> fit_arcs(const std::vector<GCodeCommand>& commands, double tolerance = 0.1);
    
    // Firmware-specific formatting
    std::string format_command_marlin(const GCodeCommand& cmd);
    std::string format_command_klipper(const GCodeCommand& cmd);
    std::string format_command_generic(const GCodeCommand& cmd);
};

// ============================================================================
// PRINTER PROFILES & PRESETS
// ============================================================================

/**
 * @brief Load printer profile from preset name
 */
PrinterProfile load_printer_profile(const std::string& printer_name);

/**
 * @brief Create default print settings for material type
 */
PrintSettings create_print_settings(const std::string& material = "PLA");

/**
 * @brief Get list of available printer presets
 */
std::vector<std::string> get_available_printer_profiles();

/**
 * @brief Get list of available material presets
 */
std::vector<std::string> get_available_material_profiles();

} // namespace mako::gcode