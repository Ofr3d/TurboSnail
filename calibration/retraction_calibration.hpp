#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Retraction calibration for optimal stringing reduction
 *
 * This calibration type determines the optimal retraction settings
 * to minimize stringing and oozing while maintaining print quality.
 */
class RetractionCalibration : public ICalibration {
public:
    RetractionCalibration();
    ~RetractionCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "retraction";
    }

    std::string get_name() const override {
        return "Retraction Calibration";
    }

    std::string get_description() const override {
        return "Calibrates retraction settings to minimize stringing and oozing";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"retraction_control", "extruder_control", "cooling_control"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"All printers with retraction capability"};
    }

    std::vector<std::string> get_compatible_materials() const override {
        return {"PLA", "ABS", "PETG", "TPU", "TPE", "Nylon", "PC", "ASA", "PVA", "HIPS", "All thermoplastics"};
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

    // Retraction specific methods
    struct RetractionTestParameters {
        double retraction_distance_min = 0.5;  // mm - minimum retraction distance
        double retraction_distance_max = 8.0;  // mm - maximum retraction distance
        int retraction_distance_steps = 16;    // Number of distance steps
        double retraction_speed_min = 20.0;    // mm/s - minimum retraction speed
        double retraction_speed_max = 80.0;    // mm/s - maximum retraction speed
        int retraction_speed_steps = 7;        // Number of speed steps
        double prime_speed_min = 20.0;        // mm/s - minimum priming speed
        double prime_speed_max = 80.0;        // mm/s - maximum priming speed
        double travel_speed = 150.0;          // mm/s - travel speed between test segments
        double travel_distance = 20.0;        // mm - travel distance between towers
        double test_line_width = 0.4;         // mm - test line width
        double test_layer_height = 0.2;        // mm - test layer height
        int test_tower_height = 10;           // Number of layers per tower
        double test_tower_spacing = 5.0;       // mm - spacing between test towers
        bool test_cooling_effect = true;       // Test cooling time effect
        bool test_z_hop = true;                // Test z-hop effect
        double z_hop_height = 0.4;             // mm - z-hop height for testing
    };

    struct RetractionMeasurement {
        double retraction_distance;           // mm - retraction distance
        double retraction_speed;              // mm/s - retraction speed
        double prime_speed;                   // mm/s - priming speed
        double stringing_score;               // 0-1 (higher = less stringing)
        double oozing_score;                  // 0-1 (higher = less oozing)
        double surface_quality_score;         // 0-1 surface quality
        double layer_adhesion_score;          // 0-1 layer adhesion
        double time_efficiency_score;         // 0-1 time efficiency
        std::string quality_assessment;
    };

    // Retraction analysis
    std::vector<RetractionMeasurement> analyze_retraction_test(const std::vector<std::map<std::string, double>>& measurements) const;
    std::map<std::string, double> calculate_optimal_retraction_settings(const std::vector<RetractionMeasurement>& measurements) const;
    std::vector<std::string> generate_retraction_recommendations(const std::vector<RetractionMeasurement>& measurements) const;

    // Material-specific retraction tuning
    struct MaterialRetractionProfile {
        double base_retraction_distance;      // mm - base retraction distance
        double base_retraction_speed;         // mm/s - base retraction speed
        double base_prime_speed;              // mm/s - base prime speed
        double temperature_coefficient;       // Temperature dependence coefficient
        double viscosity_coefficient;         // Material viscosity coefficient
        double elasticity_coefficient;        // Material elasticity coefficient
        std::vector<double> distance_vs_temp;  // Retraction distance vs temperature curve
        std::vector<double> speed_vs_temp;     // Retraction speed vs temperature curve
    };

    MaterialRetractionProfile generate_material_retraction_profile(
        const std::vector<RetractionMeasurement>& measurements,
        const MaterialProfile& material
    ) const;

    // Speed-dependent retraction
    struct SpeedRetractionProfile {
        std::vector<double> speed_points;     // Speed calibration points (mm/s)
        std::vector<double> retraction_distances; // Optimal retraction distance at each speed
        std::vector<double> retraction_speeds;  // Optimal retraction speed at each speed
        double speed_coefficient;             // Speed dependence coefficient
        double high_speed_factor;              // High-speed adjustment factor
        double low_speed_factor;               // Low-speed adjustment factor
    };

    SpeedRetractionProfile create_speed_retraction_profile(const std::vector<RetractionMeasurement>& measurements) const;

    // Advanced retraction optimization
    struct AdvancedRetractionConfig {
        double retraction_distance;            // mm - optimized retraction distance
        double retraction_speed;               // mm/s - optimized retraction speed
        double prime_speed;                    // mm/s - optimized prime speed
        double extra_prime_amount;             // mm - extra prime amount
        double minimum_travel_for_retraction;   // mm - minimum travel distance
        double wipe_distance;                   // mm - wipe distance after prime
        double coast_distance;                  // mm - coast distance before retraction
        bool enable_firmware_retraction = true;
        bool enable_linear_advance_retraction = false;
    };

    AdvancedRetractionConfig optimize_retraction_configuration(const std::vector<RetractionMeasurement>& measurements) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_retraction_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_retraction_test_pattern(const RetractionTestParameters& params) const;
    std::string generate_retraction_test_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement analysis
    std::vector<RetractionMeasurement> process_retraction_measurements(const std::vector<std::map<std::string, double>>& raw_measurements) const;
    double calculate_retraction_effectiveness(const RetractionMeasurement& measurement) const;
    std::vector<RetractionMeasurement> filter_retraction_outliers(const std::vector<RetractionMeasurement>& measurements) const;

    // Pattern generation
    std::vector<std::vector<double>> generate_retraction_tower_geometry(const RetractionTestParameters& params) const;
    std::vector<std::vector<int>> generate_retraction_tower_topology(const RetractionTestParameters& params) const;

    // Quality assessment
    double assess_stringing_quality(const std::map<std::string, double>& stringing_data) const;
    double assess_oozing_quality(const std::map<std::string, double>& oozing_data) const;
    double assess_surface_quality_after_retraction(const std::map<std::string, double>& surface_data) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced retraction with dynamic pressure management
 */
class AdvancedRetractionCalibration : public RetractionCalibration {
public:
    AdvancedRetractionCalibration();
    ~AdvancedRetractionCalibration() = default;

    // Dynamic pressure management
    struct PressureManagement {
        std::vector<double> pressure_decay_rates; // Pressure decay rates
        std::vector<double> pressure_buildup_rates; // Pressure buildup rates
        std::vector<double> optimal_retraction_timings; // Optimal retraction timing
        double pressure_response_time;            // Pressure response time
        std::vector<double> pressure_profiles;   // Pressure profiles for different materials
    };

    PressureManagement analyze_pressure_dynamics(const std::vector<RetractionMeasurement>& measurements) const;

    // Multi-nozzle retraction coordination
    struct MultiNozzleRetraction {
        std::vector<double> nozzle_offsets;     // Nozzle offsets
        std::vector<double> retraction_sequences; // Retraction sequences
        std::vector<double> coordination_delays; // Coordination delays
        std::vector<double> purge_volumes;      // Purge volumes between nozzles
        double synchronization_accuracy;         // Synchronization accuracy
    };

    MultiNozzleRetraction optimize_multi_nozzle_retraction(
        const std::vector<RetractionMeasurement>& measurements,
        int nozzle_count
    ) const;

    // Predictive retraction
    struct PredictiveRetraction {
        std::vector<double> prediction_horizon; // Prediction time horizon
        std::vector<double> retraction_triggers; // Retraction trigger conditions
        std::vector<double> adaptive_parameters; // Adaptive retraction parameters
        double prediction_accuracy;             // Prediction accuracy
        std::vector<double> learning_coefficients; // Learning coefficients
    };

    PredictiveRetraction design_predictive_retraction(const PressureManagement& pressure_analysis) const;

    // Smart retraction optimization
    struct SmartRetractionOptimization {
        std::vector<double> optimal_zones;      // Optimal retraction zones
        std::vector<double> adaptive_limits;    // Adaptive retraction limits
        std::vector<double> performance_metrics; // Performance metrics
        double overall_efficiency_score;         // Overall efficiency score
        std::vector<std::string> optimization_strategies; // Optimization strategies
    };

    SmartRetractionOptimization perform_smart_retraction_optimization(const std::vector<RetractionMeasurement>& measurements) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time retraction with adaptive control
 */
class RealTimeRetractionCalibration : public RetractionCalibration {
public:
    RealTimeRetractionCalibration();
    ~RealTimeRetractionCalibration() = default;

    // Real-time monitoring
    bool enable_real_time_retraction_monitoring();
    bool disable_real_time_retraction_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct RetractionMonitoringParameters {
        double sampling_rate = 100.0;       // Hz - retraction monitoring sampling rate
        double control_update_rate = 10.0;   // Hz - control update rate
        double performance_threshold = 0.1;  // Performance threshold for adaptation
        bool enable_adaptive_retraction = true;
        bool enable_predictive_adjustment = true;
        bool enable_quality_monitoring = true;
    };

    bool set_monitoring_parameters(const RetractionMonitoringParameters& params);
    RetractionMonitoringParameters get_monitoring_parameters() const;

    // Real-time retraction state
    struct RetractionState {
        double current_retraction_distance;   // mm - current retraction distance
        double current_retraction_speed;      // mm/s - current retraction speed
        double current_prime_speed;           // mm/s - current prime speed
        double stringing_level;               // Current stringing level (0-1)
        double oozing_level;                  // Current oozing level (0-1)
        std::vector<double> retraction_history; // Retraction history
        std::vector<double> quality_scores;   // Quality scores
        double performance_score;              // Current performance score
        std::chrono::system_clock::time_point timestamp;
        std::string status;                   // "optimal", "adapting", "degraded"
    };

    RetractionState get_current_retraction_state() const;

    // Adaptive retraction control
    struct AdaptiveRetractionControl {
        std::vector<double> learning_rates;   // Learning rates for different parameters
        std::vector<double> adaptation_gains;  // Adaptation gains
        double performance_threshold;         // Performance threshold for adaptation
        std::vector<double> parameter_bounds; // Parameter bounds for adaptation
        bool enable_real_time_adaptation = false;
    };

    bool enable_adaptive_control(const AdaptiveRetractionControl& config);
    AdaptiveRetractionControl get_adaptive_control_config() const;

    // Predictive retraction adjustment
    struct RetractionAdjustment {
        double new_retraction_distance;       // mm - recommended retraction distance
        double new_retraction_speed;          // mm/s - recommended retraction speed
        double new_prime_speed;               // mm/s - recommended prime speed
        double adjustment_confidence;         // Confidence in adjustment
        std::vector<std::string> adjustment_factors; // Factors contributing to adjustment
        std::chrono::system_clock::time_point adjustment_time;
        std::string adjustment_reason;         // Reason for adjustment
    };

    RetractionAdjustment calculate_retraction_adjustment(const std::vector<RetractionState>& state_history) const;

    // Retraction quality monitoring
    struct RetractionQualityMetrics {
        double stringing_score;               // 0-1 stringing score
        double oozing_score;                  // 0-1 oozing score
        double surface_quality_score;         // 0-1 surface quality score
        double layer_adhesion_score;          // 0-1 layer adhesion score
        double time_efficiency_score;         // 0-1 time efficiency score
        std::vector<std::string> quality_issues; // Identified quality issues
        double overall_quality_score;         // Overall quality score
    };

    RetractionQualityMetrics assess_retraction_quality(const std::vector<RetractionState>& state_history) const;

    // Retraction anomaly detection
    struct RetractionAnomaly {
        std::string anomaly_type;             // "excessive_stringing", "under_retraction", "over_retraction", "timing_issue"
        double severity;                      // Anomaly severity (0-1)
        std::chrono::system_clock::time_point detection_time;
        std::map<std::string, double> anomaly_metrics; // Anomaly characteristics
        std::string recommended_action;       // Recommended action
    };

    std::vector<RetractionAnomaly> detect_retraction_anomalies(const std::vector<RetractionState>& state_history) const;

    // Performance optimization
    struct RetractionOptimization {
        double current_performance_score;      // Current performance score
        double optimized_performance_score;    // Optimized performance score
        std::map<std::string, double> optimized_parameters; // Optimized parameters
        std::vector<std::string> optimization_strategies; // Optimization strategies
        double improvement_percentage;       // Performance improvement percentage
    };

    RetractionOptimization optimize_retraction_performance(const std::vector<RetractionState>& state_history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail