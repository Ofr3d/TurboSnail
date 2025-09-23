#pragma once

#include "../calibration_system.hpp"
#include <vector>
#include <memory>

namespace turbo_snail::calibration {

// Extruder calibration types
enum class ExtruderCalibrationType {
    E_STEPS,               // E-steps per millimeter calibration
    FLOW_RATE,             // Extrusion flow rate calibration
    FILAMENT_DIAMETER,     // Filament diameter measurement
    PRESSURE_ADVANCE,      // Pressure advance calibration
    RETRACTION_SETTINGS,   // Retraction distance and speed
    TEMPERATURE_TUNING,    // Temperature vs flow optimization
    EXTRUSION_MULTIPLIER,  // Overall extrusion multiplier
    COMPREHENSIVE          // Complete extruder system calibration
};

// Extruder test pattern types
enum class TestPatternType {
    STRAIGHT_LINE,         // Single straight line extrusion
    CALIBRATION_CUBE,      // 20mm calibration cube
    THICKNESS_TOWER,       // Wall thickness test
    FLOW_PATTERN,          // Flow rate test pattern
    TEMPERATURE_TOWER,     // Temperature optimization tower
    BRIDGE_TEST,           // Bridging performance test
    OVERHANG_TEST,         // Overhang angle test
    CUSTOM_PATTERN         // User-defined test pattern
};

// Extruder measurement result
struct ExtruderMeasurement {
    double actual_length;           // Actually extruded length (mm)
    double expected_length;         // Expected length (mm)
    double flow_rate;              // Calculated flow rate
    double filament_diameter;      // Measured filament diameter
    double temperature;            // Nozzle temperature
    double extrusion_multiplier;   // Calculated multiplier
    double quality_score;          // Quality assessment 0-1
    std::vector<std::string> notes; // Notes about the measurement
};

// Extruder calibration results
struct ExtruderCalibrationResult {
    std::vector<ExtruderMeasurement> measurements;
    double avg_e_steps = 0.0;                   // Average E-steps/mm
    double target_e_steps = 0.0;                 // Target E-steps/mm
    double e_steps_correction = 0.0;             // Correction factor
    double flow_rate_correction = 0.0;           // Flow rate multiplier
    double extrusion_multiplier = 1.0;            // Final extrusion multiplier
    double optimal_temperature = 200.0;          // Optimal nozzle temperature
    std::map<std::string, double> settings;      // Recommended settings
    bool is_calibrated = false;                  // Overall calibration status
    std::vector<std::string> recommendations;    // Improvement suggestions
    ExtruderCalibrationType calibration_type;    // Type performed
};

// Advanced extruder calibration module
class ExtruderCalibration : public ICalibrationModule {
public:
    ExtruderCalibration();
    virtual ~ExtruderCalibration() = default;

    // ICalibrationModule interface implementation
    CalibrationType get_type() const override { return CalibrationType::EXTRUDER; }
    std::string get_name() const override { return "Extruder Calibration"; }
    std::string get_description() const override;
    std::vector<std::string> get_required_capabilities() const override;

    bool can_calibrate(const printer::PrinterCapabilities& capabilities) const override;
    bool validate_parameters(const CalibrationParameters& params) const override;
    std::vector<std::string> get_prerequisites() const override;

    bool start_calibration(const CalibrationParameters& params,
                          CalibrationProgressCallback progress,
                          CalibrationStatusCallback status,
                          CalibrationResultCallback result,
                          CalibrationErrorCallback error) override;

    bool pause_calibration() override;
    bool resume_calibration() override;
    bool cancel_calibration() override;

    CalibrationStatus get_status() const override;
    int get_progress() const override;
    std::string get_current_step() const override;

    CalibrationResult get_result() const override;
    std::vector<CalibrationResult> get_historical_results() const override;

    std::map<std::string, std::string> get_default_settings() const override;
    bool apply_settings(const std::map<std::string, std::string>& settings) override;

    std::string generate_calibration_gcode(const CalibrationParameters& params) const override;
    bool validate_generated_gcode(const std::string& gcode) const override;

    // Extruder calibration specific methods
    bool set_calibration_type(ExtruderCalibrationType type);
    ExtruderCalibrationType get_calibration_type() const;

    bool set_test_pattern(TestPatternType pattern);
    TestPatternType get_test_pattern() const;

    bool calculate_e_steps_correction(const std::vector<ExtruderMeasurement>& measurements,
                                    double& correction_factor) const;

    bool calculate_flow_rate_correction(const std::vector<ExtruderMeasurement>& measurements,
                                       double& flow_multiplier) const;

    bool generate_extrusion_test_gcode(const ExtruderCalibrationType type,
                                     const TestPatternType pattern,
                                     std::string& gcode) const;

    bool validate_extrusion_quality(const ExtruderCalibrationResult& result,
                                   CalibrationQuality& quality) const;

    // Interactive measurement methods
    bool set_user_measurement(const ExtruderMeasurement& measurement, int measurement_index);
    ExtruderMeasurement get_expected_measurement(int measurement_index) const;

    std::string get_measurement_instructions(int step) const;
    std::vector<std::string> get_measurement_warnings() const;

    // Analysis and optimization
    std::string generate_extruder_report(const ExtruderCalibrationResult& result) const;
    std::vector<std::string> get_optimization_suggestions(const ExtruderCalibrationResult& result) const;
    bool is_extruder_within_specifications(const ExtruderCalibrationResult& result, double tolerance = 0.02) const;

    // Temperature optimization
    bool optimize_temperature_for_material(const std::string& material_type,
                                         ExtruderCalibrationResult& result) const;

    // Material-specific calibration
    bool load_material_profile(const std::string& material_type,
                             std::map<std::string, double>& profile) const;
    bool save_material_profile(const std::string& material_type,
                             const std::map<std::string, double>& profile) const;

    // Advanced flow analysis
    bool analyze_flow_consistency(const std::vector<ExtruderMeasurement>& measurements,
                                double& consistency_score) const;
    bool detect_extrusion_issues(const std::vector<ExtruderMeasurement>& measurements,
                                std::vector<std::string>& issues) const;

    // Filament diameter management
    bool measure_filament_diameter(std::vector<double>& diameter_measurements) const;
    double calculate_avg_filament_diameter(const std::vector<double>& measurements) const;
    bool validate_filament_diameter(const std::vector<double>& measurements,
                                  double& avg_diameter, double& tolerance) const;

    // Pressure advance calculation
    bool calculate_pressure_advance(const std::vector<ExtruderMeasurement>& measurements,
                                  double& pressure_advance_factor) const;

    // Retraction optimization
    bool optimize_retraction_settings(const std::vector<ExtruderMeasurement>& measurements,
                                     double& optimal_distance, double& optimal_speed) const;

private:
    // Configuration
    ExtruderCalibrationType calibration_type_ = ExtruderCalibrationType::COMPREHENSIVE;
    TestPatternType test_pattern_ = TestPatternType::CALIBRATION_CUBE;
    std::map<std::string, std::string> settings_;

    // State management
    CalibrationStatus status_ = CalibrationStatus::NOT_STARTED;
    int progress_ = 0;
    std::string current_step_;
    CalibrationResult current_result_;
    ExtruderCalibrationResult extruder_result_;

    // Calibration state
    struct CalibrationState {
        std::vector<ExtruderMeasurement> user_measurements;
        int current_measurement_index = 0;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        bool is_paused = false;
        std::string pause_reason;
        std::vector<double> filament_diameter_measurements;
        std::map<std::string, double> material_profile;
    } state_;

    // Callbacks
    CalibrationProgressCallback progress_callback_;
    CalibrationStatusCallback status_callback_;
    CalibrationResultCallback result_callback_;
    CalibrationErrorCallback error_callback_;

    // Thread control
    std::atomic<bool> running_{false};
    std::atomic<bool> cancelled_{false};
    std::unique_ptr<std::thread> calibration_thread_;

    // Private methods
    void calibration_thread_main(const CalibrationParameters& params);
    void execute_calibration_steps(const CalibrationParameters& params);
    void progress_update(int percent, const std::string& description);
    void status_update(CalibrationStatus status, const std::string& message);
    void result_ready(const CalibrationResult& result);
    void error_occurred(const std::string& error_code, const std::string& error_message);

    // Step implementations
    bool validate_extruder_safety(const CalibrationParameters& params) const;
    bool prepare_extruder_system(const CalibrationParameters& params);
    bool execute_e_steps_calibration(const CalibrationParameters& params);
    bool execute_flow_rate_calibration(const CalibrationParameters& params);
    bool execute_filament_diameter_calibration(const CalibrationParameters& params);
    bool execute_pressure_advance_calibration(const CalibrationParameters& params);
    bool analyze_extruder_results(const CalibrationParameters& params);
    bool generate_extruder_corrections(const CalibrationParameters& params);
    bool validate_final_extruder_results(const CalibrationParameters& params);

    // G-code generation helpers
    std::string generate_e_steps_test_gcode(const CalibrationParameters& params) const;
    std::string generate_flow_rate_test_gcode(const CalibrationParameters& params) const;
    std::string generate_filament_diameter_test_gcode(const CalibrationParameters& params) const;
    std::string generate_pressure_advance_test_gcode(const CalibrationParameters& params) const;
    std::string generate_temperature_tower_gcode(const CalibrationParameters& params) const;

    // Analysis helpers
    double calculate_extrusion_accuracy(const ExtruderMeasurement& measurement) const;
    double calculate_flow_consistency(const std::vector<ExtruderMeasurement>& measurements) const;
    std::vector<double> calculate_optimal_settings(const std::vector<ExtruderMeasurement>& measurements) const;
    bool detect_anomalies(const std::vector<ExtruderMeasurement>& measurements,
                          std::vector<std::string>& anomalies) const;

    // User interaction helpers
    std::string generate_e_steps_instructions() const;
    std::string generate_flow_rate_instructions() const;
    std::string generate_filament_measurement_instructions() const;
    std::string generate_pressure_advance_instructions() const;
    bool validate_extruder_measurement(const ExtruderMeasurement& measurement) const;

    // File operations
    bool save_extruder_calibration_data(const std::string& filepath, const ExtruderCalibrationResult& result) const;
    bool load_extruder_calibration_data(const std::string& filepath, ExtruderCalibrationResult& result) const;
};

// Extruder calibration wizard implementation
class ExtruderWizard : public ICalibrationWizard {
public:
    ExtruderWizard();
    virtual ~ExtruderWizard() = default;

    // ICalibrationWizard interface
    CalibrationType get_calibration_type() const override { return CalibrationType::EXTRUDER; }
    std::string get_wizard_name() const override { return "Extruder Calibration Wizard"; }
    int get_step_count() const override { return 10; }

    bool start_wizard() override;
    bool next_step() override;
    bool previous_step() override;
    bool skip_step() override;

    int get_current_step() const override { return current_step_; }
    std::string get_step_title() const override;
    std::string get_step_description() const override;
    std::string get_step_instructions() const override;
    std::vector<std::string> get_step_warnings() const override;

    bool set_user_input(const std::string& parameter, const std::string& value) override;
    std::string get_user_input(const std::string& parameter) const override;
    std::map<std::string, std::string> get_all_user_input() const override;

    bool validate_current_step() const override;
    std::vector<std::string> get_validation_errors() const override;

    bool is_complete() const override;
    CalibrationParameters get_final_parameters() const override;

private:
    int current_step_ = 0;
    std::map<std::string, std::string> user_input_;
    std::map<int, bool> completed_steps_;
    bool wizard_complete_ = false;

    // Step content generators
    std::string get_welcome_title() const { return "Welcome to Extruder Calibration"; }
    std::string get_welcome_description() const;
    std::string get_welcome_instructions() const;

    std::string get_type_selection_title() const { return "Select Calibration Type"; }
    std::string get_type_selection_description() const;
    std::string get_type_selection_instructions() const;

    std::string get_material_selection_title() const { return "Material Selection"; }
    std::string get_material_selection_description() const;
    std::string get_material_selection_instructions() const;

    std::string get_filament_measurement_title() const { return "Filament Diameter Measurement"; }
    std::string get_filament_measurement_description() const;
    std::string get_filament_measurement_instructions() const;

    std::string get_pattern_selection_title() const { return "Test Pattern Selection"; }
    std::string get_pattern_selection_description() const;
    std::string get_pattern_selection_instructions() const;

    std::string get_preparation_title() const { return "Extruder Preparation"; }
    std::string get_preparation_description() const;
    std::string get_preparation_instructions() const;

    std::string get_esteps_title() const { return "E-Steps Calibration"; }
    std::string get_esteps_description() const;
    std::string get_esteps_instructions() const;

    std::string get_flow_title() const { return "Flow Rate Calibration"; }
    std::string get_flow_description() const;
    std::string get_flow_instructions() const;

    std::string get_analysis_title() const { return "Result Analysis"; }
    std::string get_analysis_description() const;
    std::string get_analysis_instructions() const;

    std::string get_completion_title() const { return "Calibration Complete"; }
    std::string get_completion_description() const;
    std::string get_completion_instructions() const;

    // Validation helpers
    bool validate_type_selection() const;
    bool validate_material_selection() const;
    bool validate_filament_measurement() const;
    bool validate_pattern_selection() const;
    bool validate_extruder_preparation() const;
    bool validate_esteps_calibration() const;
    bool validate_flow_calibration() const;
    bool validate_results() const;

    // Build final parameters
    CalibrationParameters build_final_parameters() const;
    ExtruderCalibrationType get_selected_calibration_type() const;
    TestPatternType get_selected_test_pattern() const;

    // Material profiles
    std::map<std::string, std::map<std::string, double>> material_profiles_;
    void initialize_material_profiles();
};

// Factory function
std::unique_ptr<ExtruderCalibration> create_extruder_calibration();
std::unique_ptr<ExtruderWizard> create_extruder_wizard();

} // namespace turbo_snail::calibration