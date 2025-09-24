/**
 * @file print_simulation_system.hpp
 * @brief Header for real print simulation and validation system
 */

#ifndef TURBOSNAIL_PRINT_SIMULATION_SYSTEM_HPP
#define TURBOSNAIL_PRINT_SIMULATION_SYSTEM_HPP

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// Simulation configuration
struct PrintSimConfig {
    int max_simulation_time_seconds = 300;  // Maximum simulation time
    bool enable_detailed_logging = true;
    bool enable_performance_tracking = true;
    double time_acceleration_factor = 100.0;  // Speed up simulation
    bool enable_collision_detection = true;
    bool enable_temperature_simulation = true;
};

// Printer configuration
struct PrinterConfig {
    std::string name;
    double build_volume_x;
    double build_volume_y;
    double build_volume_z;
    double nozzle_diameter;
    double max_feed_rate;
    double max_acceleration;
    bool supports_multi_material;
    int num_tools;
    bool has_heated_chamber;
};

// G-code command structure
struct GCodeCommand {
    int line_number;
    char command_type;
    int command_number;
    std::map<char, double> parameters;
    std::string raw_command;
};

// Print position structure
struct PrintPosition {
    double x;
    double y;
    double z;

    PrintPosition() : x(0.0), y(0.0), z(0.0) {}
    PrintPosition(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
};

// Print issue types
enum class PrintIssueType {
    BOUNDARY_VIOLATION,
    COLLISION_RISK,
    MATERIAL_FLOW_ISSUE,
    TEMPERATURE_ISSUE,
    FAN_SPEED_ISSUE,
    GEOMETRY_ERROR,
    SUPPORT_FAILURE,
    EXTRUSION_PROBLEM
};

// Issue severity levels
enum class IssueSeverity {
    INFO,
    WARNING,
    CRITICAL,
    FATAL
};

// Print issue structure
struct PrintIssue {
    PrintIssueType type;
    IssueSeverity severity;
    std::string description;
    PrintPosition position;
    std::chrono::system_clock::time_point timestamp;
};

// Simulation options
struct PrintSimOptions {
    bool enable_collision_detection = true;
    bool enable_temperature_simulation = true;
    bool enable_material_flow_validation = true;
    bool enable_boundary_checks = true;
    bool enable_layer_time_analysis = true;
    bool enable_support_validation = true;
    bool check_printability = true;
};

// Simulation state
struct PrintSimState {
    PrintPosition current_position;
    double extruder_position;
    double current_temperature;
    double bed_temperature;
    double fan_speed;
    double feed_rate;
    bool is_extruding;
    int current_tool;
    std::chrono::system_clock::time_point last_update;
};

// Print simulation result
struct PrintSimulationResult {
    // Basic information
    std::string gcode_file;
    std::string printer_profile;
    bool success;
    std::string error_message;
    bool simulation_completed;

    // Timing
    std::chrono::system_clock::time_point simulation_start_time;
    std::chrono::system_clock::time_point simulation_end_time;
    int simulation_duration_seconds;

    // Print statistics
    int total_commands;
    int total_layers;
    int current_layer;
    double estimated_print_time_seconds;
    double total_heating_time;
    double print_efficiency;

    // Material usage
    double filament_usage_mm;
    double total_extrusion;
    int retractions;
    int tool_changes;

    // Issues and warnings
    std::vector<PrintIssue> critical_issues;
    std::vector<PrintIssue> warnings;
    std::vector<std::string> recommendations;

    // Scoring
    double simulation_success_score;

    // Multi-material info
    bool is_multi_material = false;
    int num_materials = 1;

    // Additional metrics
    int homing_commands_executed;
    std::map<std::string, double> performance_metrics;
};

// Validation options
struct ValidationOptions {
    bool check_geometry = true;
    bool check_material_flow = true;
    bool check_temperatures = true;
    bool check_collisions = true;
    bool check_printability = true;
    bool check_layer_times = true;
    bool check_support_structures = true;
    bool check_filament_usage = true;
    double max_acceptable_layer_time = 60.0;  // seconds
    double max_temperature_deviation = 10.0;  // degrees
    double geometric_tolerance = 0.1;  // mm
};

// Print validation report
struct PrintValidationReport {
    // Basic information
    std::string gcode_file;
    std::string printer_profile;
    bool is_ready_for_printing;

    // Timing
    std::chrono::system_clock::time_point validation_start_time;
    std::chrono::system_clock::time_point validation_end_time;
    int validation_duration_seconds;

    // Validation results
    std::vector<PrintIssue> critical_issues;
    std::vector<PrintIssue> warnings;
    std::vector<std::string> validation_errors;
    std::vector<std::string> recommendations;
    std::string validation_summary;

    // Readiness assessment
    double overall_readiness_score;  // 0.0 to 1.0
    std::map<std::string, double> category_scores;
};

// Virtual printer interface
class VirtualPrinter {
public:
    virtual ~VirtualPrinter() = default;
    virtual void configure(const PrinterConfig& config) = 0;
    virtual void execute_command(const GCodeCommand& cmd) = 0;
    virtual PrintPosition get_position() const = 0;
    virtual double get_temperature() const = 0;
    virtual std::vector<PrintIssue> get_issues() const = 0;
};

// Physics simulator interface
class PhysicsSimulator {
public:
    virtual ~PhysicsSimulator() = default;
    virtual void set_gravity(double gravity) = 0;
    virtual void set_ambient_temperature(double temperature) = 0;
    virtual void set_cooling_rate(double rate) = 0;
    virtual double simulate_cooling(double current_temp, double target_temp, double time) = 0;
    virtual bool check_collision(const PrintPosition& from, const PrintPosition& to) = 0;
};

// Main print simulation system
class PrintSimulationSystem {
public:
    explicit PrintSimulationSystem(const PrintSimConfig& config = PrintSimConfig());
    ~PrintSimulationSystem();

    // Main simulation methods
    PrintSimulationResult simulate_print_job(
        const std::string& gcode_file,
        const std::string& printer_profile,
        const PrintSimOptions& options = PrintSimOptions());

    PrintSimulationResult simulate_multi_material_print(
        const std::string& gcode_file,
        const std::string& printer_profile,
        int num_materials,
        const PrintSimOptions& options = PrintSimOptions());

    PrintValidationReport validate_print_readiness(
        const std::string& gcode_file,
        const std::string& printer_profile,
        const ValidationOptions& options = ValidationOptions());

    // Printer management
    void register_printer_profile(const std::string& name, const PrinterConfig& config);
    std::vector<std::string> get_available_printer_profiles() const;

    // Configuration
    void set_simulation_config(const PrintSimConfig& config);
    PrintSimConfig get_simulation_config() const;

    // Statistics
    std::map<std::string, double> get_simulation_statistics() const;
    void reset_statistics();

private:
    // Initialization
    void initialize_virtual_printer();
    void load_printer_profiles();
    void initialize_physics_simulation();

    // G-code parsing
    std::vector<GCodeCommand> parse_gcode_file(const std::string& filename);
    void parse_gcode_command(const std::string& line, GCodeCommand& cmd);

    // Simulation execution
    void run_print_simulation(
        const std::vector<GCodeCommand>& commands,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimulationResult& result);

    // Command processing
    void process_gcode_command(
        const GCodeCommand& cmd,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimState& state,
        PrintSimulationResult& result);

    void process_g_command(
        const GCodeCommand& cmd,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimState& state,
        PrintSimulationResult& result);

    void process_m_command(
        const GCodeCommand& cmd,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimState& state,
        PrintSimulationResult& result);

    void process_movement_command(
        const GCodeCommand& cmd,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimState& state,
        PrintSimulationResult& result);

    void process_homing_command(
        const GCodeCommand& cmd,
        PrintSimState& state,
        PrintSimulationResult& result);

    void process_tool_change(
        const GCodeCommand& cmd,
        const PrinterConfig& printer_config,
        const PrintSimOptions& options,
        PrintSimState& state,
        PrintSimulationResult& result);

    // Validation methods
    void validate_movement_bounds(
        const PrintPosition& position,
        const PrinterConfig& printer_config,
        PrintSimulationResult& result);

    void check_collisions(
        const PrintPosition& start,
        const PrintPosition& end,
        const PrinterConfig& printer_config,
        PrintSimulationResult& result);

    void simulate_material_flow(
        double extrusion_amount,
        PrintSimState& state,
        PrintSimulationResult& result);

    // State management
    void update_layer_tracking(PrintSimState& state, PrintSimulationResult& result);
    void update_simulation_time(
        const GCodeCommand& cmd,
        PrintSimState& state,
        PrintSimulationResult& result);

    // Temperature control
    void set_nozzle_temperature(
        double target_temp,
        PrintSimState& state,
        PrintSimulationResult& result);

    void set_bed_temperature(
        double target_temp,
        PrintSimState& state,
        PrintSimulationResult& result);

    void set_fan_speed(
        double fan_speed,
        PrintSimState& state,
        PrintSimulationResult& result);

    // Finalization
    void finalize_simulation(PrintSimState& state, PrintSimulationResult& result);
    void analyze_simulation_results(PrintSimulationResult& result);

    // Validation analysis
    void analyze_validation_criteria(
        const PrintSimulationResult& sim_result,
        const ValidationOptions& options,
        PrintValidationReport& report);

    void generate_print_recommendations(
        const PrintSimulationResult& sim_result,
        PrintValidationReport& report);

    void validate_multi_material_aspects(PrintSimulationResult& result);

    // Scoring and metrics
    void calculate_simulation_success_score(PrintSimulationResult& result);
    bool validate_geometry(const PrintSimulationResult& sim_result);
    bool validate_material_flow(const PrintSimulationResult& sim_result);
    bool validate_temperatures(const PrintSimulationResult& sim_result);
    void generate_validation_summary(
        const PrintSimulationResult& sim_result,
        PrintValidationReport& report);

    // Utility methods
    std::string format_duration(double seconds);
    std::unique_ptr<PrinterConfig> get_printer_configuration(const std::string& profile_name);
    void configure_virtual_printer(const PrinterConfig& config);
    void cleanup_simulation_resources();

    // Printer profile creation
    PrinterConfig create_bambu_x1c_profile();
    PrinterConfig create_prusa_mk4_profile();
    PrinterConfig create_ender3_profile();
    PrinterConfig create_generic_profile();

    // Member variables
    PrintSimConfig config_;
    std::map<std::string, PrinterConfig> printer_profiles_;
    PrinterConfig current_printer_config_;

    // Simulation components
    std::unique_ptr<VirtualPrinter> virtual_printer_;
    std::unique_ptr<PhysicsSimulator> physics_simulator_;

    // Logging
    utils::Logger& logger_;
};

// Factory function
std::unique_ptr<PrintSimulationSystem> create_print_simulation_system(
    const PrintSimConfig& config = PrintSimConfig());

// Convenience functions
PrintSimulationResult simulate_print_job(
    const std::string& gcode_file,
    const std::string& printer_profile,
    const PrintSimOptions& options = PrintSimOptions());

PrintValidationReport validate_print_readiness(
    const std::string& gcode_file,
    const std::string& printer_profile,
    const ValidationOptions& options = ValidationOptions());

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_PRINT_SIMULATION_SYSTEM_HPP