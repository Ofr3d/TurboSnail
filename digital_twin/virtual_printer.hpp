#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <atomic>

namespace turbo_snail {
namespace digital_twin {

/**
 * Digital Twin system for virtual printer simulation and testing
 * Provides physics-based simulation of 3D printing processes
 */
class VirtualPrinter {
public:
    struct PrinterConfig {
        // Physical dimensions
        double build_volume_x = 220.0; // mm
        double build_volume_y = 220.0; // mm
        double build_volume_z = 250.0; // mm
        double nozzle_diameter = 0.4; // mm
        double filament_diameter = 1.75; // mm

        // Motion system
        double max_velocity_x = 150.0; // mm/s
        double max_velocity_y = 150.0; // mm/s
        double max_velocity_z = 15.0; // mm/s
        double max_velocity_e = 25.0; // mm/s
        double max_acceleration = 1000.0; // mm/s²
        double max_jerk = 10.0; // mm/s³

        // Hotend and bed
        double max_nozzle_temp = 300.0; // °C
        double max_bed_temp = 120.0; // °C
        double nozzle_heating_rate = 5.0; // °C/s
        double bed_heating_rate = 2.0; // °C/s

        // Extrusion system
        double extruder_steps_per_mm = 400.0;
        double extruder_max_force = 50.0; // N
        double retraction_distance = 1.0; // mm
        double retraction_speed = 25.0; // mm/s

        // Cooling
        double max_fan_speed = 100.0; // %
        double fan_heating_coefficient = 0.1; // temperature rise per % fan speed

        // Simulation parameters
        double simulation_time_step = 0.01; // seconds
        bool enable_physics_simulation = true;
        bool enable_thermal_simulation = true;
        bool enable_vibration_simulation = true;
    };

    struct PrinterState {
        // Position
        double x = 0.0, y = 0.0, z = 0.0, e = 0.0; // mm
        double vx = 0.0, vy = 0.0, vz = 0.0, ve = 0.0; // mm/s
        double ax = 0.0, ay = 0.0, az = 0.0, ae = 0.0; // mm/s²

        // Temperature
        double nozzle_temp = 25.0; // °C
        double bed_temp = 25.0; // °C
        double ambient_temp = 25.0; // °C
        double fan_speed = 0.0; // %

        // Extrusion
        bool is_extruding = false;
        double extrusion_rate = 0.0; // mm³/s
        double filament_consumed = 0.0; // mm³
        double retracted_length = 0.0; // mm

        // Status
        bool is_homing = false;
        bool is_heating = false;
        bool is_printing = false;
        bool has_error = false;
        std::string error_message;

        // Time
        std::chrono::system_clock::time_point last_update;
        double simulation_time = 0.0; // seconds
    };

    struct GCodeCommand {
        std::string command;
        std::string comment;
        std::map<char, double> parameters;
        std::chrono::system_clock::time_point timestamp;
        double estimated_execution_time = 0.0; // seconds
    };

    struct SimulationResult {
        bool success = true;
        std::string error_message;
        double execution_time = 0.0; // seconds
        double filament_used = 0.0; // mm³
        double energy_consumed = 0.0; // Wh
        std::vector<std::string> warnings;
        std::map<std::string, double> metrics;
    };

    struct VirtualPrint {
        std::string print_id;
        std::vector<GCodeCommand> gcode_commands;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        SimulationResult result;
        bool is_completed = false;
        bool is_running = false;
        double progress = 0.0; // 0.0 to 1.0
    };

    VirtualPrinter(const PrinterConfig& config = PrinterConfig());
    ~VirtualPrinter();

    // Core simulation functions
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // State management
    const PrinterState& get_current_state() const;
    void set_state(const PrinterState& state);
    void reset_state();

    // G-code processing
    SimulationResult execute_command(const GCodeCommand& command);
    SimulationResult execute_gcode_line(const std::string& gcode_line);
    std::vector<SimulationResult> execute_gcode_program(const std::vector<GCodeCommand>& program);

    // Print simulation
    std::string start_virtual_print(const std::vector<GCodeCommand>& gcode_commands);
    bool pause_virtual_print(const std::string& print_id);
    bool resume_virtual_print(const std::string& print_id);
    bool stop_virtual_print(const std::string& print_id);
    VirtualPrint get_virtual_print(const std::string& print_id) const;

    // Physics simulation
    void simulate_time_step(double dt);
    void simulate_thermal_dynamics(double dt);
    void simulate_motion_dynamics(double dt);
    void simulate_vibration_effects(double dt);

    // Prediction and analysis
    double estimate_print_time(const std::vector<GCodeCommand>& gcode_commands) const;
    double estimate_filament_usage(const std::vector<GCodeCommand>& gcode_commands) const;
    double estimate_energy_consumption(const std::vector<GCodeCommand>& gcode_commands) const;
    std::vector<std::string> detect_potential_issues(const std::vector<GCodeCommand>& gcode_commands) const;

    // Configuration
    void update_config(const PrinterConfig& config);
    PrinterConfig get_config() const;

    // Calibration and testing
    bool run_calibration_sequence();
    std::map<std::string, double> measure_performance_metrics();
    bool validate_gcode_syntax(const std::vector<GCodeCommand>& gcode_commands) const;

    // Callback system
    void set_state_change_callback(std::function<void(const PrinterState&)> callback);
    void set_command_callback(std::function<void(const GCodeCommand&, const SimulationResult&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

    // Export/Import
    bool export_simulation_data(const std::string& filepath, const std::string& print_id = "") const;
    bool import_simulation_data(const std::string& filepath);
    std::string generate_simulation_report(const std::string& print_id = "") const;

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    PrinterConfig config_;
    bool initialized_ = false;

    // State management
    PrinterState current_state_;
    std::map<std::string, VirtualPrint> active_prints_;

    // Threading
    std::atomic<bool> simulation_running_;
    std::thread simulation_thread_;

    // Synchronization
    mutable std::mutex state_mutex_;
    mutable std::mutex prints_mutex_;

    // Callbacks
    std::function<void(const PrinterState&)> state_change_callback_;
    std::function<void(const GCodeCommand&, const SimulationResult&)> command_callback_;
    std::function<void(const std::string&)> error_callback_;

    // Internal helper functions
    void simulation_thread_func();
    SimulationResult execute_g_command(const GCodeCommand& command);
    SimulationResult execute_m_command(const GCodeCommand& command);
    SimulationResult execute_t_command(const GCodeCommand& command);
    SimulationResult execute_other_command(const GCodeCommand& command);

    // Physics calculations
    void update_kinematics(double dt);
    void update_thermodynamics(double dt);
    void update_extrusion_dynamics(double dt);
    void check_collision_and_limits();
    void update_vibration_state(double dt);

    // Motion planning
    void plan_motion(const GCodeCommand& command, double dt);
    void calculate_jerk_profile(double target_pos, double current_pos, double current_vel,
                                 double max_vel, double max_acc, double max_jerk,
                                 double& new_pos, double& new_vel, double& new_acc);
    void apply_acceleration_limits(double& accel, double max_accel);
    void apply_velocity_limits(double& vel, double max_vel);

    // Thermal calculations
    void calculate_nozzle_temperature(double dt);
    void calculate_bed_temperature(double dt);
    void calculate_thermal_effects(double dt);
    double calculate_heat_transfer(double temp, double ambient, double heating_rate,
                                  double thermal_mass, double dt);

    // Extrusion calculations
    void calculate_extrusion_rate(const GCodeCommand& command);
    void calculate_filament_consumption(double dt);
    bool check_extrusion_limits(double extrusion_rate);

    // Error detection
    bool detect_collision(double x, double y, double z);
    bool detect_thermal_error();
    bool detect_extrusion_error();
    bool detect_motion_error();

    // Utility functions
    double parse_parameter(const std::map<char, double>& params, char key, double default_value) const;
    std::vector<GCodeCommand> parse_gcode_file(const std::string& filepath) const;
    std::string generate_print_id() const;
    std::map<std::string, double> calculate_print_metrics(const VirtualPrint& print) const;

    // Constants
    static constexpr double ROOM_TEMPERATURE = 25.0; // °C
    static constexpr double HEAT_DISSIPATION_RATE = 0.1; // heat loss coefficient
    static constexpr double THERMAL_MASS_NOZZLE = 0.1; // kg
    static constexpr double THERMAL_MASS_BED = 2.0; // kg
    static constexpr double MIN_RETRACTION_DISTANCE = 0.1; // mm
    static constexpr double MAX_RETRACTION_DISTANCE = 10.0; // mm
};

// Helper functions
std::string generate_simulation_report_html(const VirtualPrinter::VirtualPrint& print);
std::string generate_simulation_report_json(const VirtualPrinter::VirtualPrint& print);
std::string format_gcode_command(const VirtualPrinter::GCodeCommand& command);
VirtualPrinter::GCodeCommand parse_gcode_line(const std::string& line);

} // namespace digital_twin
} // namespace turbo_snail