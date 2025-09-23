#pragma once

#include "../calibration_system.hpp"
#include <vector>
#include <memory>

namespace turbo_snail::calibration {

// Bed leveling calibration methods
enum class BedLevelingMethod {
    MANUAL_3_POINT,        // Traditional 3-point manual leveling
    MANUAL_5_POINT,        // 5-point manual leveling for better accuracy
    AUTO_MESH,             // Automatic mesh bed leveling
    ASSISTED_MANUAL,       // Assisted manual with on-screen guidance
    Z_OFFSET_CALIBRATION,  // Z offset calibration after leveling
    TRAMMING,              // Bed tramming with multiple points
    PROBE_CALIBRATION      // Probe offset calibration
};

// Bed measurement point
struct BedPoint {
    double x;              // X coordinate in mm
    double y;              // Y coordinate in mm
    double z_offset;       // Z offset in mm
    double quality;        // Measurement quality 0-1
    std::string notes;     // Notes about this point
};

// Bed leveling results
struct BedLevelingResult {
    std::vector<BedPoint> measurement_points;
    std::vector<std::vector<double>> mesh_data;  // For mesh leveling
    double avg_height_deviation = 0.0;          // Average deviation in mm
    double max_height_deviation = 0.0;          // Maximum deviation in mm
    double bed_tilt_x = 0.0;                     // Bed tilt in X axis (degrees)
    double bed_tilt_y = 0.0;                     // Bed tilt in Y axis (degrees)
    bool is_level = false;                        // Overall level assessment
    std::vector<std::string> recommendations;     // Improvement recommendations
    std::string leveling_method_used;            // Method that was used
};

// Advanced bed leveling calibration module
class BedLevelingCalibration : public ICalibrationModule {
public:
    BedLevelingCalibration();
    virtual ~BedLevelingCalibration() = default;

    // ICalibrationModule interface implementation
    CalibrationType get_type() const override { return CalibrationType::BED_LEVELING; }
    std::string get_name() const override { return "Bed Leveling Calibration"; }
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

    // Bed leveling specific methods
    bool set_leveling_method(BedLevelingMethod method);
    BedLevelingMethod get_leveling_method() const;

    bool set_measurement_pattern(const std::vector<BedPoint>& pattern);
    std::vector<BedPoint> get_measurement_pattern() const;

    bool calculate_bed_leveling_corrections(const std::vector<BedPoint>& measurements,
                                         BedLevelingResult& result) const;

    bool generate_mesh_correction_gcode(const BedLevelingResult& result,
                                       std::string& gcode) const;

    bool validate_bed_leveling_quality(const BedLevelingResult& result,
                                     CalibrationQuality& quality) const;

    // Interactive guidance methods
    std::string get_current_instruction() const;
    std::vector<std::string> get_safety_warnings() const;
    bool set_user_measurement(const BedPoint& point, int point_index);
    BedPoint get_expected_measurement_point(int point_index) const;

    // Analysis and reporting
    std::string generate_bed_leveling_report(const BedLevelingResult& result) const;
    std::vector<std::string> get_improvement_suggestions(const BedLevelingResult& result) const;
    bool is_bed_within_specifications(const BedLevelingResult& result, double tolerance = 0.1) const;

    // Predefined patterns
    static std::vector<BedPoint> get_3_point_pattern(double bed_width, double bed_height);
    static std::vector<BedPoint> get_5_point_pattern(double bed_width, double bed_height);
    static std::vector<BedPoint> get_9_point_pattern(double bed_width, double bed_height);
    static std::vector<BedPoint> get_grid_pattern(double bed_width, double bed_height, int grid_size);

private:
    // Configuration
    BedLevelingMethod method_ = BedLevelingMethod::MANUAL_3_POINT;
    std::vector<BedPoint> measurement_pattern_;
    std::map<std::string, std::string> settings_;

    // State management
    CalibrationStatus status_ = CalibrationStatus::NOT_STARTED;
    int progress_ = 0;
    std::string current_step_;
    CalibrationResult current_result_;
    BedLevelingResult leveling_result_;

    // Calibration state
    struct CalibrationState {
        std::vector<BedPoint> user_measurements;
        int current_point_index = 0;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        bool is_paused = false;
        std::string pause_reason;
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
    bool validate_bed_safety(const CalibrationParameters& params) const;
    bool prepare_bed_surface(const CalibrationParameters& params);
    bool execute_point_measurement(int point_index, const CalibrationParameters& params);
    bool analyze_leveling_results(const CalibrationParameters& params);
    bool generate_correction_commands(const CalibrationParameters& params);
    bool validate_final_results(const CalibrationParameters& params);

    // G-code generation helpers
    std::string generate_manual_leveling_gcode(const CalibrationParameters& params) const;
    std::string generate_auto_leveling_gcode(const CalibrationParameters& params) const;
    std::string generate_z_offset_calibration_gcode(const CalibrationParameters& params) const;
    std::string generate_probe_calibration_gcode(const CalibrationParameters& params) const;

    // Analysis helpers
    double calculate_bed_flatness(const std::vector<BedPoint>& points) const;
    double calculate_bed_tilt(const std::vector<BedPoint>& points, double& tilt_x, double& tilt_y) const;
    std::vector<double> fit_bed_plane(const std::vector<BedPoint>& points) const;
    bool detect_bed_issues(const std::vector<BedPoint>& points, std::vector<std::string>& issues) const;

    // User interaction helpers
    std::string generate_point_instruction(int point_index) const;
    std::string generate_measurement_guidance(int point_index) const;
    bool validate_user_input(const BedPoint& point, int point_index) const;

    // File operations
    bool save_leveling_data(const std::string& filepath, const BedLevelingResult& result) const;
    bool load_leveling_data(const std::string& filepath, BedLevelingResult& result) const;
};

// Bed leveling wizard implementation
class BedLevelingWizard : public ICalibrationWizard {
public:
    BedLevelingWizard();
    virtual ~BedLevelingWizard() = default;

    // ICalibrationWizard interface
    CalibrationType get_calibration_type() const override { return CalibrationType::BED_LEVELING; }
    std::string get_wizard_name() const override { return "Bed Leveling Wizard"; }
    int get_step_count() const override { return 8; }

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
    std::string get_welcome_title() const { return "Welcome to Bed Leveling Calibration"; }
    std::string get_welcome_description() const;
    std::string get_welcome_instructions() const;

    std::string get_method_selection_title() const { return "Select Leveling Method"; }
    std::string get_method_selection_description() const;
    std::string get_method_selection_instructions() const;

    std::string get_safety_title() const { return "Safety Precautions"; }
    std::string get_safety_description() const;
    std::string get_safety_instructions() const;

    std::string get_preparation_title() const { return "Bed Preparation"; }
    std::string get_preparation_description() const;
    std::string get_preparation_instructions() const;

    std::string get_measurement_title() const { return "Bed Measurement"; }
    std::string get_measurement_description() const;
    std::string get_measurement_instructions() const;

    std::string get_analysis_title() const { return "Result Analysis"; }
    std::string get_analysis_description() const;
    std::string get_analysis_instructions() const;

    std::string get_corrections_title() const { return "Apply Corrections"; }
    std::string get_corrections_description() const;
    std::string get_corrections_instructions() const;

    std::string get_completion_title() const { return "Calibration Complete"; }
    std::string get_completion_description() const;
    std::string get_completion_instructions() const;

    // Validation helpers
    bool validate_method_selection() const;
    bool validate_safety_checks() const;
    bool validate_bed_preparation() const;
    bool validate_measurements() const;
    bool validate_corrections() const;

    // Build final parameters
    CalibrationParameters build_final_parameters() const;
    BedLevelingMethod get_selected_method() const;
    std::vector<BedPoint> get_measurement_pattern() const;
};

// Factory function
std::unique_ptr<BedLevelingCalibration> create_bed_leveling_calibration();
std::unique_ptr<BedLevelingWizard> create_bed_leveling_wizard();

} // namespace turbo_snail::calibration