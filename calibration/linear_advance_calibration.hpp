#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Linear Advance calibration for extrusion consistency
 *
 * This calibration type determines the optimal linear advance settings
 * to maintain consistent extrusion pressure during acceleration and deceleration.
 */
class LinearAdvanceCalibration : public ICalibration {
public:
    LinearAdvanceCalibration();
    ~LinearAdvanceCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "linear_advance";
    }

    std::string get_name() const override {
        return "Linear Advance Calibration";
    }

    std::string get_description() const override {
        return "Calibrates linear advance for consistent extrusion during acceleration changes";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"linear_advance", "acceleration_control", "extruder_control"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"Bambu A1", "Bambu X1C", "Prusa MK4", "Prusa MINI", "Klipper-based printers", "Marlin with linear advance"};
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

    // Linear advance specific methods
    struct LinearAdvanceTestParameters {
        double advance_factor_min = 0.0;    // Minimum advance factor (K factor)
        double advance_factor_max = 0.2;    // Maximum advance factor
        int advance_factor_steps = 21;       // Number of test steps
        double test_speed_min = 20.0;       // mm/s - minimum test speed
        double test_speed_max = 100.0;      // mm/s - maximum test speed
        int speed_steps = 5;                // Number of speed steps
        double acceleration_min = 500.0;    // mm/s² - minimum acceleration
        double acceleration_max = 5000.0;   // mm/s² - maximum acceleration
        double line_width = 0.4;            // mm - line width
        double layer_height = 0.2;           // mm - layer height
        double test_length = 50.0;           // mm - test segment length
        int repetitions_per_setting = 3;    // Repetitions per setting
    };

    struct LinearAdvanceMeasurement {
        double advance_factor;               // K factor
        double test_speed;                   // mm/s
        double acceleration;                 // mm/s²
        double extrusion_consistency;        // 0-1 consistency score
        double line_width_variation;         // Line width variation percentage
        double pressure_buildup_score;       // Pressure buildup assessment
        double pressure_release_score;       // Pressure release assessment
        double corner_quality_score;         // Corner quality during acceleration changes
        std::string quality_assessment;
    };

    // Linear advance analysis
    std::vector<LinearAdvanceMeasurement> analyze_linear_advance_test(const std::vector<std::map<std::string, double>>& measurements) const;
    double calculate_optimal_advance_factor(const std::vector<LinearAdvanceMeasurement>& measurements) const;
    std::vector<std::string> generate_linear_advance_recommendations(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Speed-dependent advance calibration
    struct SpeedAdvanceProfile {
        std::vector<double> speed_points;    // Speed calibration points (mm/s)
        std::vector<double> advance_factors; // Optimal advance factor at each speed
        double interpolation_factor;         // Interpolation smoothing factor
        double profile_accuracy_score;       // Profile accuracy
        std::string interpolation_method;    // "linear", "cubic", "adaptive"
    };

    SpeedAdvanceProfile create_speed_advance_profile(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Acceleration-dependent advance
    struct AccelerationAdvanceProfile {
        std::vector<double> acceleration_points; // Acceleration calibration points (mm/s²)
        std::vector<double> advance_factors;     // Optimal advance factor at each acceleration
        double acceleration_coefficient;         // Acceleration dependence coefficient
        double high_speed_factor;                // High-speed adjustment factor
        double low_speed_factor;                 // Low-speed adjustment factor
    };

    AccelerationAdvanceProfile create_acceleration_advance_profile(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Material-specific advance tuning
    struct MaterialAdvanceProfile {
        double base_advance_factor;             // Base advance factor for material
        double temperature_coefficient;         // Temperature dependence coefficient
        double viscosity_coefficient;           // Material viscosity coefficient
        double elasticity_coefficient;          // Material elasticity coefficient
        std::vector<double> advance_curve;      // Advance factor vs temperature curve
        std::vector<double> advance_vs_speed;   // Advance factor vs speed curve
    };

    MaterialAdvanceProfile generate_material_advance_profile(
        const std::vector<LinearAdvanceMeasurement>& measurements,
        const MaterialProfile& material
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_linear_advance_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_linear_advance_test_pattern(const LinearAdvanceTestParameters& params) const;
    std::string generate_linear_advance_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement analysis
    std::vector<LinearAdvanceMeasurement> process_advance_measurements(const std::vector<std::map<std::string, double>>& raw_measurements) const;
    double calculate_advance_effectiveness(const LinearAdvanceMeasurement& measurement) const;
    std::vector<LinearAdvanceMeasurement> filter_advance_outliers(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Pattern generation
    std::vector<std::vector<double>> generate_advance_test_geometry(const LinearAdvanceTestParameters& params) const;
    std::vector<std::vector<int>> generate_advance_test_topology(const LinearAdvanceTestParameters& params) const;

    // Extrusion analysis
    double analyze_extrusion_consistency(const std::map<std::string, double>& extrusion_data) const;
    double analyze_pressure_dynamics(const std::map<std::string, double>& pressure_data) const;
    double analyze_acceleration_response(const std::map<std::string, double>& response_data) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced linear advance with dynamic pressure modeling
 */
class AdvancedLinearAdvanceCalibration : public LinearAdvanceCalibration {
public:
    AdvancedLinearAdvanceCalibration();
    ~AdvancedLinearAdvanceCalibration() = default;

    // Dynamic pressure modeling
    struct PressureModel {
        std::vector<double> pressure_coefficients; // Pressure model coefficients
        std::vector<double> time_constants;        // Time constants for pressure response
        std::vector<double> frequency_response;    // Frequency response data
        double model_accuracy_score;               // Model fit accuracy
        std::vector<double> pressure_profiles;     // Pressure profiles for different scenarios
    };

    PressureModel identify_pressure_model(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Multi-axis advance compensation
    struct MultiAxisAdvance {
        std::vector<double> x_axis_factors;       // X-axis advance factors
        std::vector<double> y_axis_factors;       // Y-axis advance factors
        std::vector<double> diagonal_factors;     // Diagonal advance factors
        std::vector<double> coupling_factors;     // Axis coupling factors
        double compensation_matrix[4][4];         // 4x4 compensation matrix
    };

    MultiAxisAdvance calculate_multi_axis_advance(const std::vector<LinearAdvanceMeasurement>& measurements) const;

    // Predictive advance control
    struct PredictiveAdvanceControl {
        std::vector<double> prediction_horizon;  // Prediction time horizon
        std::vector<double> control_weights;     // Control optimization weights
        double adaptation_rate;                  // Adaptation rate for predictions
        double confidence_threshold;             // Confidence threshold for predictions
        std::vector<double> prediction_accuracy_history; // Historical prediction accuracy
    };

    PredictiveAdvanceControl design_predictive_advance_control(const PressureModel& model) const;

    // Adaptive advance tuning
    struct AdaptiveAdvanceTuning {
        std::vector<double> learning_rates;      // Learning rates for different parameters
        std::vector<double> exploration_rates;   // Exploration rates for parameter search
        double performance_threshold;            // Performance threshold for adaptation
        std::vector<double> parameter_bounds;    // Parameter bounds for adaptation
        bool enable_real_time_adaptation = false;
    };

    AdaptiveAdvanceTuning configure_adaptive_advance_tuning(const std::vector<LinearAdvanceMeasurement>& baseline) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time linear advance with closed-loop control
 */
class RealTimeLinearAdvanceCalibration : public LinearAdvanceCalibration {
public:
    RealTimeLinearAdvanceCalibration();
    ~RealTimeLinearAdvanceCalibration() = default;

    // Real-time monitoring
    bool enable_real_time_advance_monitoring();
    bool disable_real_time_advance_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct AdvanceMonitoringParameters {
        double sampling_rate = 100.0;       // Hz - advance monitoring sampling rate
        double control_update_rate = 10.0;   // Hz - control update rate
        double performance_threshold = 0.1;  // Performance threshold for adaptation
        bool enable_closed_loop_control = true;
        bool enable_predictive_adjustment = true;
        bool enable_fault_detection = true;
    };

    bool set_monitoring_parameters(const AdvanceMonitoringParameters& params);
    AdvanceMonitoringParameters get_monitoring_parameters() const;

    // Real-time advance state
    struct AdvanceState {
        double current_advance_factor;        // Current advance factor
        double target_advance_factor;         // Target advance factor
        double current_speed;                 // Current print speed
        double current_acceleration;           // Current acceleration
        std::vector<double> extrusion_errors; // Extrusion error history
        std::vector<double> pressure_readings; // Pressure sensor readings
        double performance_score;              // Current performance score
        std::chrono::system_clock::time_point timestamp;
        std::string status;                    // "optimal", "adapting", "degraded"
    };

    AdvanceState get_current_advance_state() const;

    // Closed-loop advance control
    struct ClosedLoopAdvanceControl {
        double pid_kp;                         // Proportional gain
        double pid_ki;                         // Integral gain
        double pid_kd;                         // Derivative gain
        double feedforward_gain;               // Feedforward gain
        double adaptation_rate;                 // Rate of parameter adaptation
        std::vector<double> control_limits;    // Control limits
        bool enable_adaptive_pid = true;
    };

    bool set_closed_loop_control(const ClosedLoopAdvanceControl& config);
    ClosedLoopAdvanceControl get_closed_loop_control_config() const;

    // Predictive advance adjustment
    struct AdvanceAdjustment {
        double new_advance_factor;             // Recommended advance factor
        double adjustment_confidence;          // Confidence in adjustment
        std::vector<std::string> adjustment_factors; // Factors contributing to adjustment
        std::chrono::system_clock::time_point adjustment_time;
        std::string adjustment_reason;          // Reason for adjustment
    };

    AdvanceAdjustment calculate_advance_adjustment(const std::vector<AdvanceState>& state_history) const;

    // Advance fault detection
    struct AdvanceFault {
        std::string fault_type;                // "extrusion_inconsistency", "pressure_spike", "oscillation", "divergence"
        double severity;                       // Fault severity (0-1)
        std::chrono::system_clock::time_point detection_time;
        std::map<std::string, double> fault_metrics; // Fault characteristics
        std::string recommended_action;       // Recommended action
    };

    std::vector<AdvanceFault> detect_advance_faults(const std::vector<AdvanceState>& state_history) const;

    // Performance optimization
    struct AdvanceOptimization {
        double current_performance_score;       // Current performance score
        double optimized_performance_score;     // Optimized performance score
        std::vector<double> optimized_parameters; // Optimized parameters
        std::vector<std::string> optimization_strategies; // Optimization strategies
        double improvement_percentage;          // Performance improvement percentage
    };

    AdvanceOptimization optimize_advance_performance(const std::vector<AdvanceState>& state_history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail