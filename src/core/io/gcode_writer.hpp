#pragma once

#include "../geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <memory>

namespace mako::io {

// G-code command types
enum class GCodeCommand {
    RAPID_MOVE,      // G0
    LINEAR_MOVE,     // G1
    ARC_MOVE_CW,     // G2
    ARC_MOVE_CCW,    // G3
    DWELL,           // G4
    SET_POSITION,    // G92
    HOME_ALL,        // G28
    BED_LEVEL,       // G29
    SET_TEMP_HOTEND, // M104
    SET_TEMP_BED,    // M140
    WAIT_TEMP_HOTEND,// M109
    WAIT_TEMP_BED,   // M190
    FAN_ON,          // M106
    FAN_OFF,         // M107
    EXTRUDE_ABS,     // M82
    EXTRUDE_REL,     // M83
    RETRACT,         // G10
    UNRETRACT        // G11
};

// G-code parameters
struct GCodeParams {
    double x = std::numeric_limits<double>::quiet_NaN();
    double y = std::numeric_limits<double>::quiet_NaN();
    double z = std::numeric_limits<double>::quiet_NaN();
    double e = std::numeric_limits<double>::quiet_NaN();
    double f = std::numeric_limits<double>::quiet_NaN(); // Feed rate
    double s = std::numeric_limits<double>::quiet_NaN(); // Speed/temperature
    double p = std::numeric_limits<double>::quiet_NaN(); // Parameter
    std::string comment;
    
    bool has_x() const { return !std::isnan(x); }
    bool has_y() const { return !std::isnan(y); }
    bool has_z() const { return !std::isnan(z); }
    bool has_e() const { return !std::isnan(e); }
    bool has_f() const { return !std::isnan(f); }
    bool has_s() const { return !std::isnan(s); }
    bool has_p() const { return !std::isnan(p); }
};

// Print settings for G-code generation
struct PrintSettings {
    // Temperature settings
    double nozzle_temperature = 210.0;
    double bed_temperature = 60.0;
    
    // Speed settings (mm/min)
    double print_speed = 3000.0;      // 50 mm/s
    double travel_speed = 9000.0;     // 150 mm/s
    double first_layer_speed = 1800.0; // 30 mm/s
    
    // Extrusion settings
    double layer_height = 0.2;
    double line_width = 0.4;
    double filament_diameter = 1.75;
    
    // Retraction settings
    double retraction_distance = 2.0;
    double retraction_speed = 2400.0; // 40 mm/s
    
    // Print area settings
    double bed_width = 220.0;
    double bed_depth = 220.0;
    double max_z_height = 250.0;
    
    // Fan settings
    double fan_speed = 255.0; // 0-255
    int fan_layer_start = 2;  // Start fan after this layer
};

// G-code writer class
class GCodeWriter {
public:
    explicit GCodeWriter(const PrintSettings& settings = PrintSettings{});
    
    // File operations
    bool open_file(const std::string& filepath);
    void close_file();
    
    // High-level print operations
    void write_start_gcode();
    void write_end_gcode();
    void write_layer_change(int layer_number, double z_height);
    void write_toolpath(const geometry::ToolPath& toolpath, int layer_number = 0);
    
    // Low-level G-code operations
    void write_command(GCodeCommand command, const GCodeParams& params = GCodeParams{});
    void write_move(double x, double y, double z = std::numeric_limits<double>::quiet_NaN(), 
                   double e = std::numeric_limits<double>::quiet_NaN(), 
                   double speed = std::numeric_limits<double>::quiet_NaN());
    void write_travel_move(double x, double y, double z = std::numeric_limits<double>::quiet_NaN());
    void write_extrude_move(double x, double y, double e, double speed = std::numeric_limits<double>::quiet_NaN());
    void write_comment(const std::string& comment);
    void write_raw(const std::string& gcode_line);
    
    // Temperature control
    void set_nozzle_temperature(double temp, bool wait = false);
    void set_bed_temperature(double temp, bool wait = false);
    
    // Extrusion control
    void retract();
    void unretract();
    void set_extrusion_mode_absolute();
    void set_extrusion_mode_relative();
    
    // Fan control
    void set_fan_speed(double speed); // 0-255
    void fan_off();
    
    // Utility functions
    void home_all_axes();
    void auto_bed_level();
    void dwell(double seconds);
    
    // Position tracking
    geometry::Point3D get_current_position() const { return current_position_; }
    double get_current_e() const { return current_e_; }
    
    // Statistics
    double get_estimated_print_time() const { return estimated_print_time_; }
    double get_filament_used() const { return filament_used_; }
    
private:
    std::unique_ptr<std::ofstream> file_;
    PrintSettings settings_;
    
    // Current state tracking
    geometry::Point3D current_position_;
    double current_e_ = 0.0;
    bool is_extruding_ = false;
    bool is_retracted_ = false;
    
    // Statistics
    double estimated_print_time_ = 0.0; // seconds
    double filament_used_ = 0.0;        // mm
    
    // Helper functions
    std::string format_gcode_line(GCodeCommand command, const GCodeParams& params);
    std::string command_to_string(GCodeCommand command);
    void update_position(const GCodeParams& params);
    void update_statistics(const GCodeParams& params);
    double calculate_move_time(double distance, double speed);
    double calculate_extrusion_volume(double e_distance);
};