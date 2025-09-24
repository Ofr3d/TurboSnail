/**
 * @file gcode_generator.hpp
 * @brief G-code Generation System for 3D Printing
 *
 * Converts toolpaths into printer-specific G-code commands with proper
 * syntax, timing, and printer compatibility.
 */

#pragma once

#include "geometry_types.hpp"
#include "toolpath_planner.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <string>
#include <sstream>

namespace turbo_snail {
namespace geometry {

/**
 * @brief G-code command types
 */
enum class GCodeCommandType {
    G0,     // Rapid move
    G1,     // Linear move
    G28,    // Home all axes
    G29,    // Auto bed leveling
    G90,    // Absolute positioning
    G91,    // Relative positioning
    G92,    // Set position
    M82,    // Absolute extrusion
    M83,    // Relative extrusion
    M104,   // Set hotend temperature
    M105,   // Get temperatures
    M106,   // Set fan speed
    M107,   // Turn fan off
    M109,   // Wait for hotend temperature
    M140,   // Set bed temperature
    M190,   // Wait for bed temperature
    M200,   // Set filament diameter
    M201,   // Set max printing acceleration
    M204,   // Set acceleration
    M205,   // Set advanced settings
    M206,   // Set home offset
    M207,   // Set retract length
    M208,   // Set retract recover length
    M209,   // Set retract recover feedrate
    T0,     // Select tool 0
    T1,     // Select tool 1
    CUSTOM  // Custom command
};

/**
 * @brief Printer profile for G-code generation
 */
struct PrinterProfile {
    std::string name;                     // Printer name
    std::string manufacturer;             // Manufacturer
    std::string firmware;                 // Firmware type (Marlin, Klipper, etc.)

    // Physical dimensions
    double bed_size_x = 200.0;            // Bed size X (mm)
    double bed_size_y = 200.0;            // Bed size Y (mm)
    double max_height = 200.0;            // Maximum build height (mm)
    double nozzle_diameter = 0.4;         // Nozzle diameter (mm)
    double filament_diameter = 1.75;      // Filament diameter (mm)

    // Speed limits
    double max_speed_xy = 150.0;          // Maximum XY speed (mm/s)
    double max_speed_z = 10.0;            // Maximum Z speed (mm/s)
    double max_speed_e = 25.0;            // Maximum extrusion speed (mm/s)

    // Temperature limits
    double max_hotend_temp = 250.0;       // Maximum hotend temperature (°C)
    double max_bed_temp = 100.0;          // Maximum bed temperature (°C)

    // Advanced features
    bool supports_linear_advance = false;  // Supports pressure advance
    bool supports_pressure_advance = false; // Supports pressure advance
    bool supports_input_shaping = false;  // Supports input shaping
    bool supports_arc_welding = false;    // Supports arc welding (G2/G3)
    bool supports_volumetric_extrusion = false; // Supports M200 volumetric

    // G-code flavor
    enum class GCodeFlavor {
        MARLIN,
        KLIPPER,
        REPRAP,
        CREATOR,
        CUSTOM
    } gcode_flavor = GCodeFlavor::MARLIN;

    // Start and end G-code templates
    std::string start_gcode;
    std::string end_gcode;
    std::string layer_change_gcode;
    std::string tool_change_gcode;
};

/**
 * @brief Material profile for printing parameters
 */
struct MaterialProfile {
    std::string name;                     // Material name
    std::string type;                     // PLA, ABS, PETG, etc.

    // Temperature settings
    double hotend_temp = 200.0;           // Hotend temperature (°C)
    double bed_temp = 60.0;               // Bed temperature (°C)
    double fan_speed = 100.0;             // Fan speed (%)

    // Retraction settings
    double retraction_distance = 1.0;     // Retraction distance (mm)
    double retraction_speed = 25.0;       // Retraction speed (mm/s)
    double deretraction_speed = 25.0;     // Deretraction speed (mm/s)
    double retraction_extra_prime = 0.0; // Extra prime amount (mm)

    // Cooling settings
    double min_fan_speed = 0.0;           // Minimum fan speed (%)
    double max_fan_speed = 100.0;         // Maximum fan speed (%)
    double bridge_fan_speed = 100.0;      // Fan speed for bridges (%)
    double disable_fan_first_layers = 1; // Disable fan for first N layers

    // Advanced settings
    double cooling_min_layer_time = 5.0;  // Minimum layer time (s)
    double fan_cooling_layer_time = 30.0;  // Enable fan cooling if layer time exceeds this (s)
    double slow_down_layer_time = 15.0;   // Slow down if layer time below this (s)
    double min_speed = 10.0;               // Minimum print speed (mm/s)
};

/**
 * @brief Print settings for overall print configuration
 */
struct PrintSettings {
    // Layer settings
    double layer_height = 0.2;            // Layer height (mm)
    double first_layer_height = 0.3;      // First layer height (mm)
    int perimeters = 2;                   // Number of perimeters
    double infill_density = 0.2;          // Infill density (0-1)

    // Speed settings
    double perimeter_speed = 60.0;        // Perimeter speed (mm/s)
    double external_perimeter_speed = 40.0; // External perimeter speed (mm/s)
    double infill_speed = 80.0;           // Infill speed (mm/s)
    double solid_infill_speed = 60.0;     // Solid infill speed (mm/s)
    double top_solid_infill_speed = 40.0; // Top solid infill speed (mm/s)
    double support_speed = 50.0;          // Support speed (mm/s)
    double travel_speed = 120.0;          // Travel speed (mm/s)
    double first_layer_speed = 30.0;      // First layer speed (mm/s)

    // Extrusion settings
    double extrusion_width = 0.45;        // Extrusion width (mm)
    double first_layer_extrusion_width = 0.5; // First layer extrusion width (mm)

    // Quality settings
    bool detect_thin_walls = true;        // Detect and handle thin walls
    bool overhangs = true;                // Handle overhangs
    bool seam_alignment = true;          // Align seams
    bool wipe = true;                     // Wipe nozzle after extrusion

    // Raft/brim settings
    bool generate_raft = false;           // Generate raft
    double raft_spacing = 0.2;            // Raft layer spacing (mm)
    bool generate_brim = false;           // Generate brim
    int brim_width = 3;                   // Brim width (lines)

    // Support settings
    bool generate_support = false;        // Generate support
    bool support_material = false;        // Use support material
    double support_threshold = 45.0;      // Support threshold angle (degrees)
    double support_pattern_spacing = 2.0; // Support pattern spacing (mm)
};

/**
 * @brief Individual G-code command
 */
struct GCodeCommand {
    GCodeCommandType type;               // Command type
    std::vector<double> parameters;      // Command parameters
    std::string comment;                 // Optional comment
    std::string raw_command;             // Raw command string for custom commands
    int line_number = -1;                // Line number in output

    GCodeCommand(GCodeCommandType t = GCodeCommandType::G1)
        : type(t) {}

    std::string to_string() const;
};

/**
 * @brief G-code generation result
 */
struct GCodeGenerationResult {
    std::vector<GCodeCommand> commands;  // Generated G-code commands
    std::string gcode_text;              // Complete G-code text

    // Statistics
    int total_lines = 0;                  // Total number of G-code lines
    double total_print_time = 0.0;        // Estimated print time (seconds)
    double total_filament_used = 0.0;    // Total filament used (mm)
    double total_extrusion_moves = 0;     // Total extrusion moves
    double total_travel_moves = 0;        // Total travel moves
    int layer_count = 0;                 // Number of layers

    // Quality metrics
    double average_layer_time = 0.0;      // Average time per layer
    double longest_layer_time = 0.0;      // Longest layer time
    double shortest_layer_time = 0.0;     // Shortest layer time
    int retraction_count = 0;             // Number of retractions

    // Performance metrics
    double generation_time = 0.0;         // Time to generate G-code (seconds)
    size_t memory_used_mb = 0;            // Memory used during generation (MB)

    // Validation results
    bool is_valid = true;                 // G-code is valid
    std::vector<std::string> warnings;   // Warnings encountered
    std::vector<std::string> errors;     // Errors encountered
};

/**
 * @brief G-code Generator
 *
 * Converts toolpaths into printer-specific G-code with proper syntax,
 * timing, and printer compatibility.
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

    /**
     * @brief Generate G-code from toolpaths
     * @param toolpaths Input toolpaths
     * @param printer Printer profile
     * @param material Material profile
     * @param settings Print settings
     * @return Complete G-code generation result
     */
    GCodeGenerationResult generate_gcode(const std::vector<LayerToolpath>& toolpaths,
                                        const PrinterProfile& printer,
                                        const MaterialProfile& material,
                                        const PrintSettings& settings);

    /**
     * @brief Generate G-code from file path (convenience function)
     * @param input_file Path to input file (STL, OBJ, etc.)
     * @param output_file Path to output G-code file
     * @param printer Printer profile
     * @param material Material profile
     * @param settings Print settings
     * @return True if generation succeeded
     */
    bool generate_gcode_file(const std::string& input_file,
                            const std::string& output_file,
                            const PrinterProfile& printer,
                            const MaterialProfile& material,
                            const PrintSettings& settings);

    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Register custom printer profile
     * @param profile Printer profile to register
     */
    void register_printer_profile(const PrinterProfile& profile);

    /**
     * @brief Get registered printer profile
     * @param name Profile name
     * @return Printer profile or empty profile if not found
     */
    PrinterProfile get_printer_profile(const std::string& name);

    /**
     * @brief Register custom material profile
     * @param profile Material profile to register
     */
    void register_material_profile(const MaterialProfile& profile);

    /**
     * @brief Get registered material profile
     * @param name Profile name
     * @return Material profile or empty profile if not found
     */
    MaterialProfile get_material_profile(const std::string& name);

private:
    // G-code generation phases
    std::vector<GCodeCommand> generate_start_gcode(const PrinterProfile& printer,
                                                   const MaterialProfile& material,
                                                   const PrintSettings& settings);
    std::vector<GCodeCommand> generate_layer_gcode(const LayerToolpath& layer,
                                                  int layer_index,
                                                  const PrinterProfile& printer,
                                                  const MaterialProfile& material,
                                                  const PrintSettings& settings);
    std::vector<GCodeCommand> generate_end_gcode(const PrinterProfile& printer,
                                                const PrintSettings& settings);

    // Toolpath to G-code conversion
    std::vector<GCodeCommand> convert_toolpath_segment(const ToolpathSegment& segment,
                                                       const PrinterProfile& printer,
                                                       const MaterialProfile& material,
                                                       const PrintSettings& settings);
    std::vector<GCodeCommand> generate_travel_move(const ToolpathSegment& segment,
                                                   const PrinterProfile& printer,
                                                   const MaterialProfile& material,
                                                   const PrintSettings& settings);
    std::vector<GCodeCommand> generate_extrusion_move(const ToolpathSegment& segment,
                                                      const PrinterProfile& printer,
                                                      const MaterialProfile& material,
                                                      const PrintSettings& settings);
    std::vector<GCodeCommand> generate_retraction(const PrinterProfile& printer,
                                                const MaterialProfile& material);
    std::vector<GCodeCommand> generate_deretraction(const PrinterProfile& printer,
                                                   const MaterialProfile& material);

    // G-code utilities
    GCodeCommand create_gcode_command(GCodeCommandType type, const std::vector<double>& params = {});
    GCodeCommand create_custom_command(const std::string& command);
    std::string format_gcode_command(const GCodeCommand& command) const;
    double calculate_feedrate(const ToolpathSegment& segment,
                             const PrinterProfile& printer,
                             const PrintSettings& settings) const;
    double calculate_extrusion_amount(const ToolpathSegment& segment,
                                      const PrinterProfile& printer,
                                      const PrintSettings& settings) const;

    // Temperature and cooling management
    std::vector<GCodeCommand> manage_temperature(const LayerToolpath& layer,
                                                int layer_index,
                                                const PrinterProfile& printer,
                                                const MaterialProfile& material,
                                                const PrintSettings& settings);
    std::vector<GCodeCommand> manage_cooling(const LayerToolpath& layer,
                                            int layer_index,
                                            const MaterialProfile& material,
                                            const PrintSettings& settings);
    bool needs_cooling_adjustment(const LayerToolpath& layer,
                                 const PrintSettings& settings);

    // Layer management
    std::vector<GCodeCommand> generate_layer_change(int layer_index,
                                                   double z_height,
                                                   const PrinterProfile& printer,
                                                   const PrintSettings& settings);
    std::vector<GCodeCommand> generate_z_move(double z_height,
                                            const PrinterProfile& printer);

    // Quality and optimization
    void optimize_gcode_sequence(std::vector<GCodeCommand>& commands,
                                const PrinterProfile& printer);
    void combine_redundant_moves(std::vector<GCodeCommand>& commands);
    void optimize_temperature_changes(std::vector<GCodeCommand>& commands);
    void add_print_time_estimates(std::vector<GCodeCommand>& commands);

    // Validation and error checking
    bool validate_gcode(const std::vector<GCodeCommand>& commands,
                       const PrinterProfile& printer,
                       const PrintSettings& settings);
    std::vector<std::string> check_gcode_issues(const std::vector<GCodeCommand>& commands,
                                               const PrinterProfile& printer);
    void fix_gcode_issues(std::vector<GCodeCommand>& commands,
                         const PrinterProfile& printer);

    // Statistics calculation
    void calculate_statistics(GCodeGenerationResult& result,
                            const PrinterProfile& printer,
                            const PrintSettings& settings);
    double estimate_print_time(const std::vector<GCodeCommand>& commands,
                              const PrinterProfile& printer) const;
    double estimate_filament_usage(const std::vector<GCodeCommand>& commands,
                                  const PrinterProfile& printer) const;

    // File I/O
    bool save_gcode_to_file(const std::string& filename,
                           const std::vector<GCodeCommand>& commands);

    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);

    // Profile management
    std::unordered_map<std::string, PrinterProfile> printer_profiles_;
    std::unordered_map<std::string, MaterialProfile> material_profiles_;

    // State management
    struct GeneratorState {
        double current_x = 0.0;
        double current_y = 0.0;
        double current_z = 0.0;
        double current_e = 0.0;
        double current_f = 0.0;
        bool is_retracted = false;
        double current_hotend_temp = 0.0;
        double current_bed_temp = 0.0;
        double current_fan_speed = 0.0;
        int current_layer = -1;
        bool absolute_positioning = true;
        bool absolute_extrusion = true;
    } state_;

    // Helper functions
    void reset_state();
    void update_position(const ToolpathSegment& segment);
    Point2D get_current_position_2d() const;
    double get_z_height_for_layer(int layer_index, const PrintSettings& settings) const;
};

/**
 * @brief Pre-defined printer profiles
 */
namespace printer_profiles {
    extern const PrinterProfile generic_marlin;
    extern const PrinterProfile prusa_i3_mk3;
    extern const PrinterProfile bambu_lab_a1;
    extern const PrinterProfile creality_ender3;
    extern const PrinterProfile ultimaker_s5;
}

/**
 * @brief Pre-defined material profiles
 */
namespace material_profiles {
    extern const MaterialProfile pla;
    extern const MaterialProfile abs;
    extern const MaterialProfile petg;
    extern const MaterialProfile tpu;
    extern const MaterialProfile nylon;
}

/**
 * @brief Pre-defined print profiles
 */
namespace print_profiles {
    extern const PrintSettings draft;
    extern const PrintSettings standard;
    extern const PrintSettings quality;
    extern const PrintSettings high_quality;
}

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Generate G-code with default profiles
 * @param toolpaths Input toolpaths
 * @return Complete G-code generation result
 */
GCodeGenerationResult generate_simple_gcode(const std::vector<LayerToolpath>& toolpaths);

/**
 * @brief Generate G-code optimized for quality
 * @param toolpaths Input toolpaths
 * @return Quality-optimized G-code
 */
GCodeGenerationResult generate_quality_gcode(const std::vector<LayerToolpath>& toolpaths);

/**
 * @brief Generate G-code optimized for speed
 * @param toolpaths Input toolpaths
 * @return Speed-optimized G-code
 */
GCodeGenerationResult generate_speed_gcode(const std::vector<LayerToolpath>& toolpaths);

/**
 * @brief Validate G-code file
 * @param filename Path to G-code file
 * @return Validation result with errors and warnings
 */
std::vector<std::string> validate_gcode_file(const std::string& filename);

/**
 * @brief Analyze G-code file
 * @param filename Path to G-code file
 * @return Analysis statistics
 */
GCodeGenerationResult analyze_gcode_file(const std::string& filename);

} // namespace geometry
} // namespace turbo_snail