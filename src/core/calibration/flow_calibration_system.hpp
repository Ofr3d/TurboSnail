#pragma once

#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <atomic>
#include <map>
#include "../geometry/geometry_types.hpp"

namespace mako::calibration {

// Flow calibration test parameters
struct FlowCalibrationTest {
    std::string test_name;                 // "Linear Advance", "Flow Rate", "E-steps"
    double extruder_steps_per_mm = 415.0;  // Current steps/mm setting
    double test_length_mm = 100.0;         // Length of filament to extrude
    double extrusion_speed = 5.0;          // mm/s extrusion speed
    double nozzle_temperature = 210.0;     // °C for test
    
    // Test-specific parameters
    double target_weight_grams = 0.0;      // Expected weight (calculated)
    double measured_weight_grams = 0.0;    // Actual measured weight
    int test_iterations = 3;               // Number of test runs
    bool use_scale_integration = false;    // Automatic weighing if available
};

// Weighing module integration (manual or automatic)
struct WeighingModule {
    enum Type { MANUAL_SCALE, USB_SCALE, LOAD_CELL, INTEGRATED };
    Type module_type = MANUAL_SCALE;
    
    std::string device_name = "Manual Scale"; // User-readable name
    std::string device_path;               // USB/serial path if applicable
    double precision_grams = 0.01;        // Scale precision
    double max_weight_grams = 500.0;       // Maximum scale capacity
    bool auto_tare = false;                // Automatic tare functionality
    bool continuous_reading = false;      // Real-time weight monitoring
    
    // Calibration
    bool requires_calibration = true;
    double calibration_weight = 100.0;     // Known calibration weight
    std::vector<std::string> calibration_notes;
};

// Flow calibration results
struct FlowCalibrationResults {
    std::string test_name;
    double original_steps_per_mm = 415.0;
    double corrected_steps_per_mm = 415.0;
    double correction_factor = 1.0;        // New / Original steps
    
    // Test measurements
    double target_weight = 0.0;
    double measured_weight = 0.0;
    double weight_error_percentage = 0.0;
    
    // Quality metrics
    double repeatability = 0.0;           // Consistency across test runs
    double accuracy = 0.0;                // How close to expected
    std::string quality_rating;           // "Excellent", "Good", "Needs Improvement"
    
    // Historical tracking
    std::string timestamp;
    std::string material_type = "PLA";
    double nozzle_diameter = 0.4;
    std::vector<double> individual_measurements; // All test run results
    
    // Recommendations
    bool calibration_needed = false;
    std::string recommendation;
    std::vector<std::string> troubleshooting_notes;
};

// Real-time extrusion monitoring
struct ExtrusionMonitor {
    bool is_monitoring = false;
    double current_flow_rate = 0.0;       // mm³/s current flow
    double target_flow_rate = 0.0;        // mm³/s target flow
    double flow_deviation = 0.0;          // % deviation from target
    
    // Real-time feedback
    bool under_extrusion_detected = false;
    bool over_extrusion_detected = false;
    double consistency_score = 1.0;       // 0.0-1.0 flow consistency
    
    // Historical data (ring buffer)
    std::vector<double> flow_history;     // Last N flow measurements
    int history_size = 100;               // Number of samples to keep
    
    // Alerts and notifications
    std::function<void(const std::string&)> alert_callback;
    double alert_threshold = 10.0;        // % deviation before alert
};

// Main flow calibration system
class FlowCalibrationSystem {
public:
    // Primary calibration methods
    static FlowCalibrationResults calibrate_e_steps(
        const FlowCalibrationTest& test_params,
        const WeighingModule& weighing_setup
    );
    
    // Manual weighing workflow
    static FlowCalibrationResults manual_calibration_workflow(
        double current_steps_per_mm,
        const std::string& material_type = "PLA",
        double nozzle_diameter = 0.4
    );
    
    // Integrated scale calibration (if available)
    static FlowCalibrationResults automatic_calibration_workflow(
        const WeighingModule& scale,
        double current_steps_per_mm,
        const std::string& material_type = "PLA"
    );
    
    // Quick calibration using single test
    static FlowCalibrationResults quick_calibration(
        double measured_weight,
        double expected_weight,
        double current_steps_per_mm
    );
    
    // Multi-point calibration for better accuracy
    static FlowCalibrationResults multi_point_calibration(
        const std::vector<FlowCalibrationTest>& test_series,
        const WeighingModule& weighing_setup
    );
    
    // Real-time flow monitoring
    static ExtrusionMonitor& get_extrusion_monitor();
    static void start_flow_monitoring(
        std::function<void(const std::string&)> alert_callback = nullptr
    );
    static void stop_flow_monitoring();
    
    // Weighing module management
    static std::vector<WeighingModule> detect_available_scales();
    static bool test_scale_connection(const WeighingModule& scale);
    static bool calibrate_scale(WeighingModule& scale, double known_weight);
    
    // G-code generation for calibration tests
    static std::string generate_calibration_gcode(
        const FlowCalibrationTest& test,
        double nozzle_diameter = 0.4
    );
    
    // Result analysis and recommendations
    static std::string analyze_calibration_quality(const FlowCalibrationResults& results);
    static std::vector<std::string> generate_troubleshooting_tips(const FlowCalibrationResults& results);
    
    // Historical tracking and trends
    static void save_calibration_result(const FlowCalibrationResults& results);
    static std::vector<FlowCalibrationResults> get_calibration_history(
        const std::string& material_type = "",
        int max_results = 10
    );
    
    // Material-specific flow calculations
    static double calculate_expected_weight(
        double filament_length_mm,
        double filament_diameter_mm = 1.75,
        const std::string& material_type = "PLA"
    );
    
    static double get_material_density(const std::string& material_type);
    
    // Validation and error checking
    static bool validate_calibration_setup(
        const FlowCalibrationTest& test,
        const WeighingModule& weighing,
        std::string& error_message
    );
    
    // User interface helpers
    static std::string format_calibration_instructions(const FlowCalibrationTest& test);
    static std::string format_results_summary(const FlowCalibrationResults& results);
    
    // ADVANCED CALIBRATION METHODS (from thoughts.md enhancement)
    // Multi-point calibration for ultimate accuracy
    static FlowCalibrationResults advanced_multi_point_calibration(
        double current_steps_per_mm,
        const std::string& material_type = "PLA", 
        double nozzle_diameter = 0.4
    );
    
    // Integrated scale calibration (automatic weighing)
    static std::string start_integrated_scale_calibration(
        double current_steps_per_mm,
        const std::string& material_type = "PLA",
        double nozzle_diameter = 0.4
    );
    
    // Temperature compensation calibration
    static std::map<double, double> create_temperature_compensation_table(
        double base_steps_per_mm,
        const std::string& material_type = "PLA"
    );
    
    // Speed-dependent flow calibration  
    static std::map<double, double> create_speed_compensation_table(
        double base_steps_per_mm,
        const std::string& material_type = "PLA"
    );
    
    // Real-time filament diameter compensation
    static double calculate_diameter_flow_compensation(
        double measured_diameter,
        double nominal_diameter = 1.75
    );
    
private:
    // Internal calculation methods
    static double calculate_correction_factor(
        double measured_weight,
        double expected_weight
    );
    
    static double calculate_new_steps_per_mm(
        double current_steps,
        double correction_factor
    );
    
    static double calculate_repeatability(
        const std::vector<double>& measurements
    );
    
    // Scale communication
    static double read_scale_weight(const WeighingModule& scale);
    static bool send_scale_command(const WeighingModule& scale, const std::string& command);
    
    // File I/O for historical data
    static void save_results_to_file(const FlowCalibrationResults& results);
    static std::vector<FlowCalibrationResults> load_results_from_file();
    
    // Real-time monitoring
    static ExtrusionMonitor monitor_instance_;
    static std::thread monitoring_thread_;
    static std::atomic<bool> monitoring_active_;
    
    // Material database
    static std::map<std::string, double> material_densities_;
    static void initialize_material_densities();
    
    // Error handling and logging
    static void log_calibration_event(const std::string& event, const std::string& details = "");
    static bool handle_scale_error(const WeighingModule& scale, const std::string& error);
};

// Utility functions for UI integration
namespace flow_calibration_ui {
    
    // Step-by-step wizard data
    struct CalibrationWizardStep {
        std::string title;
        std::string instructions;
        std::string expected_action;        // "heat_nozzle", "load_filament", "weigh_sample"
        bool requires_user_input = false;
        std::string input_prompt;
        std::vector<std::string> validation_tips;
    };
    
    std::vector<CalibrationWizardStep> get_calibration_wizard_steps(
        const FlowCalibrationTest& test,
        const WeighingModule& weighing
    );
    
    // Progress tracking
    struct CalibrationProgress {
        int current_step = 0;
        int total_steps = 0;
        std::string current_status;
        double completion_percentage = 0.0;
        bool error_occurred = false;
        std::string error_message;
    };
    
    CalibrationProgress track_calibration_progress(
        const FlowCalibrationTest& test,
        int completed_iterations = 0
    );
    
    // Result visualization
    std::string generate_results_chart_data(const FlowCalibrationResults& results);
    std::string generate_trend_analysis(const std::vector<FlowCalibrationResults>& history);
    
    // Quick setup presets
    struct CalibrationPreset {
        std::string name;                  // "PLA Standard", "PETG Fine"
        FlowCalibrationTest test_params;
        std::string description;
        std::vector<std::string> requirements;
    };
    
    std::vector<CalibrationPreset> get_calibration_presets();
    CalibrationPreset get_recommended_preset(const std::string& material_type, double nozzle_diameter);
}

} // namespace mako::calibration