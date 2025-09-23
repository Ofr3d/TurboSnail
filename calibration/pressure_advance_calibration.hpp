#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Pressure Advance calibration for dynamic pressure compensation
 *
 * This calibration type determines the optimal pressure advance settings
 * to prevent corner bulging and improve print quality during sharp direction changes.
 * Also known as Linear Advance or Pressure Control.
 */
class PressureAdvanceCalibration : public ICalibration {
public:
    PressureAdvanceCalibration();
    ~PressureAdvanceCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "pressure_advance";
    }

    std::string get_name() const override {
        return "Pressure Advance Calibration";
    }

    std::string get_description() const override {
        return "Calibrates pressure advance settings for corner quality and extrusion consistency";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"pressure_advance", "acceleration_control", "extruder_pressure_control"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"Bambu A1", "Bambu X1C", "Prusa MK4", "Prusa MINI", "Ender 3 (with firmware support)", "Klipper-based printers"};
    }

    std::vector<std::string> get_compatible_materials() const override {
        return {"PLA", "ABS", "PETG", "TPU", "TPE", "Nylon", "PC", "ASA", "Flexible materials"};
    }

    CalibrationConfig get_default_config() const override;

    bool validate_config(const CalibrationConfig& config) const override;

    std::vector<CalibrationStep> create_workflow(const CalibrationConfig& config) const override;

    std::vector<CalibrationPattern> get_test_patterns() const override;

    bool can_execute(const PrinterProfile& printer, const MaterialProfile& material) const override;

    CalibrationResult execute(const CalibrationConfig& config, const PrinterProfile& printer) override;

    CalibrationResult optimize_parameters(const CalibrationResult& result, const PrinterProfile& printer) override;

    void set_progress_callback(CalibrationProgressCallback callback) override;
    void set_event_callback(CalibrationEventCallback callback) override;
    void set_result_callback(CalibrationResultCallback callback) override;

    // Pressure advance specific methods
    struct PressureTestParameters {
        double pressure_min = 0.0;        // Minimum pressure advance value
        double pressure_max = 0.2;        // Maximum pressure advance value
        int pressure_steps = 11;          // Number of test steps
        double test_speed = 50.0;         // mm/s - test print speed
        double corner_angle = 90.0;       // degrees - test corner angle
        double corner_radius = 5.0;      // mm - corner radius for testing
        double line_width = 0.4;          // mm - extrusion width
        double layer_height = 0.2;        // mm - layer height
        int pattern_repetitions = 3;      // Number of repetitions per pressure value
    };

    struct CornerQualityMeasurement {
        double pressure_advance_value;
        double corner_bulge_mm;           // Measured corner bulging
        double corner_sharpness_score;    // Visual sharpness assessment
        double extrusion_consistency;     // Consistency before/after corner
        double surface_quality_score;     // Overall surface quality
        std::string quality_assessment;
    };

    // Advanced pressure analysis
    std::vector<CornerQualityMeasurement> analyze_pressure_test(const std::vector<std::map<std::string, double>>& measurements) const;
    double calculate_optimal_pressure_advance(const std::vector<CornerQualityMeasurement>& measurements) const;
    std::vector<std::string> generate_pressure_recommendations(const std::vector<CornerQualityMeasurement>& measurements) const;

    // Material-specific pressure tuning
    struct MaterialPressureProfile {
        double base_pressure_advance;
        double temperature_coefficient;  // Pressure advance change per degree C
        double speed_coefficient;        // Pressure advance change per mm/s
        double viscosity_factor;         // Material viscosity adjustment
        bool enable_adaptive_pressure = false;
    };

    MaterialPressureProfile calculate_material_pressure_profile(
        const std::vector<CornerQualityMeasurement>& measurements,
        const MaterialProfile& material
    ) const;

    // Speed-dependent pressure advance
    struct SpeedPressureMap {
        std::vector<double> speed_points;      // Speed test points (mm/s)
        std::vector<double> pressure_values;   // Optimal pressure at each speed
        double interpolation_method = 1;      // 0=linear, 1=cubic spline
    };

    SpeedPressureMap calculate_speed_pressure_mapping(
        const std::vector<std::vector<CornerQualityMeasurement>>& speed_test_results
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_pressure_test_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_pressure_test_pattern(const PressureTestParameters& params) const;
    std::string generate_pressure_test_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement analysis
    std::vector<CornerQualityMeasurement> process_corner_measurements(const std::vector<std::map<std::string, double>>& raw_measurements) const;
    double calculate_corner_quality_score(const CornerQualityMeasurement& measurement) const;
    double calculate_pressure_effectiveness(const std::vector<CornerQualityMeasurement>& measurements) const;

    // Pattern generation
    std::vector<std::vector<double>> generate_pressure_test_geometry(const PressureTestParameters& params) const;
    std::vector<std::vector<int>> generate_pressure_test_topology(const PressureTestParameters& params) const;

    // Advanced corner analysis
    std::vector<double> analyze_corner_profile(const std::vector<std::map<std::string, double>>& corner_data) const;
    double calculate_corner_roundness(const std::vector<double>& corner_profile) const;
    double calculate_extrusion_smoothness(const std::vector<std::map<std::string, double>>& extrusion_data) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced pressure advance with resonance compensation
 */
class AdvancedPressureCalibration : public PressureAdvanceCalibration {
public:
    AdvancedPressureCalibration();
    ~AdvancedPressureCalibration() = default;

    // Resonance analysis and compensation
    struct ResonanceAnalysis {
        std::vector<double> resonance_frequencies;  // Hz
        std::vector<double> resonance_amplitudes;   // mm
        std::vector<double> damping_factors;        // damping coefficients
        double dominant_frequency;                 // Primary resonance frequency
        double resonance_severity_score;           // 0-1 severity rating
    };

    ResonanceAnalysis analyze_pressure_resonance(const std::vector<std::map<std::string, double>>& vibration_data) const;

    // Resonance compensation parameters
    struct ResonanceCompensation {
        double compensation_factor;      // Compensation strength (0-1)
        double filter_cutoff_frequency;   // Hz - filter cutoff
        double phase_adjustment;         // degrees - phase compensation
        bool enable_active_damping = false;
    };

    ResonanceCompensation calculate_resonance_compensation(const ResonanceAnalysis& analysis) const;

    // Multi-frequency pressure advance
    struct MultiFrequencyPressure {
        std::vector<double> frequency_bands;     // Frequency bands for analysis
        std::vector<double> pressure_coefficients; // Pressure advance per band
        std::vector<double> phase_delays;        // Phase delays per band
        double overall_effectiveness;             // Combined effectiveness score
    };

    MultiFrequencyPressure calculate_multi_frequency_pressure_advance(
        const std::vector<std::map<std::string, double>>& multi_frequency_data
    ) const;

    // Adaptive pressure control
    struct AdaptivePressureControl {
        double base_pressure_advance;
        double adaptation_rate;           // Rate of adaptation
        double learning_rate;             // Machine learning rate
        double confidence_threshold;      // Confidence for adaptation
        std::vector<double> adaptation_history; // Historical adaptations
    };

    AdaptivePressureControl create_adaptive_pressure_control(
        const std::vector<CornerQualityMeasurement>& measurements
    ) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time pressure advance with predictive control
 */
class RealTimePressureCalibration : public PressureAdvanceCalibration {
public:
    RealTimePressureCalibration();
    ~RealTimePressureCalibration() = default;

    // Real-time pressure monitoring
    bool enable_real_time_pressure_monitoring();
    bool disable_real_time_pressure_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct PressureControlParameters {
        double target_pressure_advance = 0.05;
        double tolerance_percent = 5.0;
        double adaptation_rate = 0.05;  // Rate of parameter adjustment
        double measurement_interval = 1.0; // seconds between measurements
        bool enable_predictive_control = true;
        bool enable_resonance_compensation = false;
    };

    bool set_pressure_control_parameters(const PressureControlParameters& params);
    PressureControlParameters get_pressure_control_parameters() const;

    // Predictive pressure adjustment
    struct PressureAdjustment {
        double current_pressure_advance;
        double target_pressure_advance;
        double adjustment_delta;
        std::chrono::system_clock::time_point adjustment_time;
        std::string adjustment_reason;
        std::vector<std::string> contributing_factors;
        double confidence_score;
    };

    PressureAdjustment calculate_pressure_adjustment(const std::map<std::string, double>& sensor_data) const;
    bool apply_pressure_adjustment(const PressureAdjustment& adjustment);

    // Corner prediction and optimization
    struct CornerPrediction {
        std::vector<double> corner_approach_angles;  // Upcoming corner angles
        std::vector<double> predicted_pressures;     // Predicted optimal pressures
        std::vector<double> confidence_scores;        // Prediction confidence
        std::chrono::system_clock::time_point prediction_time;
    };

    CornerPrediction predict_upcoming_corners(const std::vector<std::map<std::string, double>>& path_data) const;

    // Real-time resonance detection
    struct ResonanceDetection {
        double detected_frequency;          // Hz
        double amplitude;                   // mm
        double severity_score;              // 0-1 severity
        std::chrono::system_clock::time_point detection_time;
        std::string mitigation_strategy;
    };

    ResonanceDetection detect_resonance_in_real_time(const std::vector<double>& accelerometer_data) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail