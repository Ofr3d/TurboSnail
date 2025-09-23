#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Bed leveling calibration for precise first layer adhesion
 *
 * This calibration type determines the optimal bed leveling and tramming settings
 * to ensure perfect first layer adhesion and dimensional accuracy.
 */
class BedLevelingCalibration : public ICalibration {
public:
    BedLevelingCalibration();
    ~BedLevelingCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "bed_leveling";
    }

    std::string get_name() const override {
        return "Bed Leveling Calibration";
    }

    std::string get_description() const override {
        return "Calibrates bed leveling and tramming for perfect first layer adhesion";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"bed_leveling", "z_probe", "auto_bed_leveling"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"All printers with auto bed leveling capability"};
    }

    std::vector<std::string> get_compatible_materials() const override {
        return {"All materials requiring bed adhesion"};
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

    // Bed leveling specific methods
    struct BedLevelingTestParameters {
        int grid_points_x = 5;               // Number of grid points in X direction
        int grid_points_y = 5;               // Number of grid points in Y direction
        double probe_speed = 50.0;           // mm/s - Z probe speed
        double probe_lift_height = 5.0;     // mm - lift height between probes
        int probe_samples_per_point = 3;     // Number of samples per point
        double probe_precision = 0.01;       // mm - probe precision
        bool test_mesh_leveling = true;      // Test mesh leveling
        bool test_bed_tramming = true;       // Test bed tramming
        bool test_first_layer = true;        // Test first layer adhesion
        double test_line_width = 0.4;        // mm - test line width
        double test_layer_height = 0.2;      // mm - test layer height
    };

    struct BedMeasurement {
        std::vector<double> x_positions;     // X positions of measurement points
        std::vector<double> y_positions;     // Y positions of measurement points
        std::vector<double> z_heights;        // Measured Z heights
        std::vector<double> deviations;       // Deviations from ideal plane
        double max_deviation;                // Maximum deviation
        double min_deviation;                // Minimum deviation
        double average_deviation;             // Average deviation
        double standard_deviation;            // Standard deviation
        double flatness_score;               // 0-1 flatness quality score
        std::string leveling_method;          // "mesh", "linear", "bicubic"
        std::vector<std::vector<double>> height_map; // Height map data
    };

    // Bed level analysis
    BedMeasurement analyze_bed_leveling(const std::vector<std::map<std::string, double>>& probe_data) const;
    std::vector<double> calculate_bed_corrections(const BedMeasurement& measurement) const;
    std::vector<std::string> generate_bed_leveling_recommendations(const BedMeasurement& measurement) const;

    // First layer quality assessment
    struct FirstLayerAssessment {
        double adhesion_score;               // 0-1 adhesion quality
        double surface_coverage;             // 0-1 surface coverage
        double line_width_consistency;       // 0-1 line width consistency
        double dimensional_accuracy;          // Dimensional accuracy percentage
        double warpage_measurement;          // mm - measured warpage
        std::vector<std::string> adhesion_issues; // Identified adhesion issues
        std::string overall_assessment;       // Overall quality assessment
    };

    FirstLayerAssessment assess_first_layer_quality(const std::vector<std::map<std::string, double>>& first_layer_data) const;

    // Bed leveling configuration
    struct BedLevelingConfig {
        std::string leveling_algorithm;      // "bilinear", "bicubic", "voxel", "unified"
        std::vector<double> mesh_points_x;   // Mesh X coordinates
        std::vector<double> mesh_points_y;   // Mesh Y coordinates
        std::vector<double> mesh_z_values;   // Mesh Z values
        std::vector<double> correction_values; // Correction values
        double fade_height;                  // mm - fade height for corrections
        bool enable_active_compensation = true;
        double compensation_strength;        // Compensation strength factor
    };

    BedLevelingConfig generate_bed_leveling_config(const BedMeasurement& measurement) const;

    // Advanced bed analysis
    struct BedDeformationAnalysis {
        std::vector<double> thermal_expansion_coefficients; // Thermal expansion coefficients
        std::vector<double> mechanical_stress_factors;      // Mechanical stress factors
        std::vector<double> long_term_deformation;         // Long-term deformation data
        double thermal_deformation_coefficient;           // Thermal deformation coefficient
        double mechanical_load_response;                  // Response to mechanical loads
        std::vector<std::string> deformation_sources;      // Sources of bed deformation
    };

    BedDeformationAnalysis analyze_bed_deformation(const std::vector<BedMeasurement>& historical_measurements) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_bed_leveling_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_bed_leveling_test_pattern(const BedLevelingTestParameters& params) const;
    std::string generate_bed_leveling_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement processing
    std::vector<double> calculate_ideal_bed_plane(const std::vector<double>& x_pos, const std::vector<double>& y_pos) const;
    std::vector<double> calculate_deviations_from_plane(const std::vector<double>& measured_z, const std::vector<double>& ideal_z) const;
    double calculate_bed_flatness_score(const std::vector<double>& deviations) const;

    // Mesh generation
    std::vector<std::vector<double>> generate_height_mesh(
        const std::vector<double>& x_pos,
        const std::vector<double>& y_pos,
        const std::vector<double>& z_heights,
        int interpolation_resolution = 50
    ) const;

    // First layer test generation
    std::vector<std::vector<double>> generate_first_layer_test_pattern(const BedLevelingTestParameters& params) const;
    std::vector<std::vector<int>> generate_first_layer_test_topology(const BedLevelingTestParameters& params) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced bed leveling with thermal compensation
 */
class AdvancedBedLevelingCalibration : public BedLevelingCalibration {
public:
    AdvancedBedLevelingCalibration();
    ~AdvancedBedLevelingCalibration() = default;

    // Thermal compensation
    struct ThermalCompensation {
        std::vector<double> thermal_expansion_map; // Thermal expansion map
        std::vector<double> temperature_compensation_factors; // Temperature compensation factors
        double reference_temperature;           // °C - reference temperature
        double thermal_coefficient;             // Thermal expansion coefficient
        std::vector<double> compensation_curves; // Temperature compensation curves
    };

    ThermalCompensation calculate_thermal_compensation(
        const std::vector<BedMeasurement>& temperature_dependent_measurements
    ) const;

    // Dynamic bed compensation
    struct DynamicBedCompensation {
        std::vector<double> vibration_compensation; // Vibration compensation factors
        std::vector<double> load_compensation;      // Load compensation factors
        std::vector<double> time_compensation;      // Time-dependent compensation
        double compensation_update_rate;       // Hz - update rate
        bool enable_real_time_compensation = true;
    };

    DynamicBedCompensation design_dynamic_compensation(const BedDeformationAnalysis& analysis) const;

    // Multi-sensor bed leveling
    struct MultiSensorConfig {
        std::vector<std::string> sensor_types; // "z_probe", "inductive", "capacitive", "optical"
        std::vector<std::vector<double>> sensor_positions; // Sensor positions
        std::vector<double> sensor_precisions; // Sensor precisions
        std::vector<double> sensor_weights;   // Sensor weights in fusion
        std::string fusion_algorithm;        // "kalman", "particle", "bayesian"
    };

    BedMeasurement perform_multi_sensor_bed_leveling(
        const MultiSensorConfig& config,
        const BedLevelingTestParameters& params
    ) const;

    // Predictive bed maintenance
    struct BedMaintenancePrediction {
        double current_wear_score;           // Current bed wear score
        double predicted_replacement_time;    // Days until replacement
        std::vector<std::string> wear_indicators; // Indicators of bed wear
        std::vector<std::string> maintenance_recommendations; // Maintenance recommendations
        double calibration_frequency_adjustment; // Calibration frequency adjustment
    };

    BedMaintenancePrediction predict_bed_maintenance(const std::vector<BedMeasurement>& calibration_history) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time bed monitoring and adaptive compensation
 */
class RealTimeBedLevelingCalibration : public BedLevelingCalibration {
public:
    RealTimeBedLevelingCalibration();
    ~RealTimeBedLevelingCalibration() = default;

    // Real-time monitoring
    bool enable_real_time_bed_monitoring();
    bool disable_real_time_bed_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct BedMonitoringParameters {
        double sampling_rate = 10.0;        // Hz - bed monitoring sampling rate
        double compensation_update_rate = 1.0; // Hz - compensation update rate
        double deviation_threshold = 0.05;   // mm - deviation threshold for alerts
        bool enable_thermal_compensation = true;
        bool enable_vibration_compensation = false;
        bool enable_predictive_adjustments = true;
    };

    bool set_monitoring_parameters(const BedMonitoringParameters& params);
    BedMonitoringParameters get_monitoring_parameters() const;

    // Real-time bed state
    struct BedState {
        std::vector<double> current_heights;  // Current bed heights at monitoring points
        std::vector<double> target_heights;   // Target bed heights
        std::vector<double> deviations;       // Current deviations
        std::vector<double> temperatures;     // Bed temperatures at monitoring points
        std::vector<double> compensation_values; // Active compensation values
        double max_deviation;                // Current maximum deviation
        double average_deviation;             // Current average deviation
        std::chrono::system_clock::time_point timestamp;
        std::string status;                   // "normal", "warning", "critical"
    };

    BedState get_current_bed_state() const;

    // Adaptive compensation
    struct AdaptiveBedCompensation {
        std::vector<double> learning_rates;   // Learning rates for different parameters
        std::vector<double> adaptation_gains;  // Adaptation gains
        double confidence_threshold;          // Confidence threshold for adaptation
        std::vector<double> parameter_history; // Historical parameter values
        bool is_adapting = false;
    };

    bool enable_adaptive_compensation(const AdaptiveBedCompensation& config);
    AdaptiveBedCompensation get_adaptive_compensation_config() const;

    // Bed anomaly detection
    struct BedAnomaly {
        std::string anomaly_type;             // "thermal_expansion", "mechanical_deformation", "sensor_failure", "surface_damage"
        double severity;                      // Anomaly severity (0-1)
        std::chrono::system_clock::time_point detection_time;
        std::map<std::string, double> anomaly_metrics; // Anomaly characteristics
        std::string recommended_action;      // Recommended action
    };

    std::vector<BedAnomaly> detect_bed_anomalies(const std::vector<BedState>& state_history) const;

    // Predictive leveling adjustments
    struct PredictiveAdjustment {
        std::vector<double> predicted_heights; // Predicted future bed heights
        std::vector<double> adjustment_values; // Recommended adjustment values
        double prediction_confidence;         // Prediction confidence
        std::chrono::system_clock::time_point prediction_time;
        std::vector<std::string> prediction_factors; // Factors influencing prediction
    };

    PredictiveAdjustment predict_bed_leveling_adjustment(const std::vector<BedState>& history) const;

    // Surface quality monitoring
    struct SurfaceQualityMetrics {
        double surface_roughness;             // mm - surface roughness
        flatness_score;                      // 0-1 flatness score
        double contact_quality;               // 0-1 contact quality score
        std::vector<std::string> quality_issues; // Identified quality issues
        double overall_quality_score;         // Overall surface quality score
    };

    SurfaceQualityMetrics assess_surface_quality(const std::vector<BedState>& state_history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail