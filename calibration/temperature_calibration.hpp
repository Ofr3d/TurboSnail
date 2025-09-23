#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Temperature calibration for optimal printing temperature
 *
 * This calibration type determines the optimal nozzle and bed temperatures
 * for different materials by printing test patterns at various temperatures.
 */
class TemperatureCalibration : public ICalibration {
public:
    TemperatureCalibration();
    ~TemperatureCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "temperature";
    }

    std::string get_name() const override {
        return "Temperature Calibration";
    }

    std::string get_description() const override {
        return "Determines optimal printing temperatures for material quality and adhesion";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"temperature_control", "bed_heating", "chamber_control"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"All printers with temperature control"};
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

    // Temperature calibration specific methods
    struct TemperatureTestParameters {
        double nozzle_temp_min = 180.0;     // °C - minimum nozzle temperature
        double nozzle_temp_max = 260.0;     // °C - maximum nozzle temperature
        int nozzle_temp_steps = 9;          // Number of temperature steps
        double bed_temp_min = 40.0;         // °C - minimum bed temperature
        double bed_temp_max = 110.0;        // °C - maximum bed temperature
        int bed_temp_steps = 5;             // Number of bed temperature steps
        double test_speed = 50.0;           // mm/s - print speed
        double layer_height = 0.2;          // mm - layer height
        double line_width = 0.4;            // mm - line width
        int layer_count = 5;                // Number of layers
        bool test_overhangs = true;          // Include overhang tests
        bool test_bridging = true;           // Include bridging tests
        bool test_surface_quality = true;    // Include surface quality tests
    };

    struct TemperatureMeasurement {
        double nozzle_temperature;           // °C
        double bed_temperature;              // °C
        double chamber_temperature;          // °C
        double layer_adhesion_score;         // 0-1 layer adhesion quality
        double surface_quality_score;        // 0-1 surface finish quality
        double dimensional_accuracy;         // Dimensional accuracy percentage
        double overhang_quality_score;       // 0-1 overhang quality
        double bridging_quality_score;       // 0-1 bridging quality
        double stringing_score;              // 0-1 (higher = less stringing)
        double warping_score;                // 0-1 (higher = less warping)
        std::string quality_assessment;
    };

    // Temperature analysis
    std::vector<TemperatureMeasurement> analyze_temperature_test(const std::vector<std::map<std::string, double>>& measurements) const;
    std::map<std::string, double> calculate_optimal_temperatures(const std::vector<TemperatureMeasurement>& measurements) const;
    std::vector<std::string> generate_temperature_recommendations(const std::vector<TemperatureMeasurement>& measurements) const;

    // Temperature sensitivity analysis
    struct TemperatureSensitivity {
        double nozzle_sensitivity;           // Quality change per degree C (nozzle)
        double bed_sensitivity;             // Quality change per degree C (bed)
        double optimal_nozzle_temp;         // Optimal nozzle temperature
        double optimal_bed_temp;             // Optimal bed temperature
        double nozzle_tolerance;             // Acceptable nozzle temp range (±°C)
        double bed_tolerance;                // Acceptable bed temp range (±°C)
        double thermal_stability_score;      // Thermal stability assessment
    };

    TemperatureSensitivity calculate_temperature_sensitivity(const std::vector<TemperatureMeasurement>& measurements) const;

    // Material-specific temperature profiling
    struct MaterialTemperatureProfile {
        double glass_transition_temp;       // °C - glass transition temperature
        double melting_temp;                // °C - melting temperature
        double optimal_nozzle_temp;         // °C - optimal printing temperature
        double optimal_bed_temp;             // °C - optimal bed temperature
        double temp_window_min;             // °C - minimum usable temperature
        double temp_window_max;             // °C - maximum usable temperature
        double crystallization_temp;        // °C - crystallization temperature (if applicable)
        double thermal_conductivity;        // W/m·K - thermal conductivity
        std::vector<double> viscosity_curve; // Viscosity vs temperature curve
    };

    MaterialTemperatureProfile generate_material_temperature_profile(
        const std::vector<TemperatureMeasurement>& measurements,
        const MaterialProfile& material
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_temperature_test_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_temperature_test_pattern(const TemperatureTestParameters& params) const;
    std::string generate_temperature_test_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement analysis
    std::vector<TemperatureMeasurement> process_temperature_measurements(const std::vector<std::map<std::string, double>>& raw_measurements) const;
    double calculate_temperature_quality_score(const TemperatureMeasurement& measurement) const;
    std::vector<TemperatureMeasurement> filter_outliers(const std::vector<TemperatureMeasurement>& measurements) const;

    // Pattern generation
    std::vector<std::vector<double>> generate_temperature_tower_geometry(const TemperatureTestParameters& params) const;
    std::vector<std::vector<int>> generate_temperature_tower_topology(const TemperatureTestParameters& params) const;

    // Quality assessment
    double assess_layer_adhesion(const std::map<std::string, double>& measurements) const;
    double assess_surface_quality(const std::map<std::string, double>& measurements) const;
    double assess_overhang_quality(const std::map<std::string, double>& measurements) const;
    double assess_bridging_quality(const std::map<std::string, double>& measurements) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced temperature calibration with thermal modeling
 */
class AdvancedTemperatureCalibration : public TemperatureCalibration {
public:
    AdvancedTemperatureCalibration();
    ~AdvancedTemperatureCalibration() = default;

    // Thermal modeling
    struct ThermalModel {
        std::vector<double> thermal_masses;      // Thermal masses (J/K)
        std::vector<double> thermal_conductances; // Thermal conductances (W/K)
        std::vector<double> heat_capacities;     // Heat capacities (J/kg·K)
        std::vector<double> thermal_time_constants; // Time constants (s)
        double model_accuracy_score;              // Model fit accuracy
        std::vector<double> temperature_profiles;  // Temperature profiles
    };

    ThermalModel identify_thermal_model(const std::vector<TemperatureMeasurement>& measurements) const;

    // Heat transfer analysis
    struct HeatTransferAnalysis {
        double convective_coefficient;      // W/m²·K - convection coefficient
        double radiative_coefficient;       // W/m²·K⁴ - radiation coefficient
        double conductive_loss;             // W - conductive heat loss
        std::vector<double> temperature_gradient; // Temperature gradient
        double thermal_resistance;          // K/W - thermal resistance
        double heat_dissipation_rate;      // W - heat dissipation rate
    };

    HeatTransferAnalysis analyze_heat_transfer(const std::vector<TemperatureMeasurement>& measurements) const;

    // Thermal optimization
    struct ThermalOptimization {
        double optimal_nozzle_power;        // W - optimal heater power
        double optimal_bed_power;            // W - optimal bed power
        double thermal_efficiency;          // Thermal efficiency
        std::vector<double> temperature_setpoints; // Optimized setpoints
        double energy_consumption_estimate;  // Wh - energy consumption
        std::vector<std::string> optimization_recommendations;
    };

    ThermalOptimization optimize_thermal_performance(
        const ThermalModel& model,
        const HeatTransferAnalysis& heat_transfer
    ) const;

    // Multi-zone temperature control
    struct MultiZoneControl {
        std::vector<double> zone_temperatures; // Temperature per zone
        std::vector<double> zone_powers;       // Power per zone
        std::vector<double> coupling_factors;  // Zone coupling factors
        double control_effectiveness;          // Control effectiveness
        std::vector<std::string> zone_configurations; // Zone configurations
    };

    MultiZoneControl design_multi_zone_control(
        const ThermalModel& model,
        const std::vector<double>& target_temperatures
    ) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time temperature monitoring and adaptive control
 */
class RealTimeTemperatureCalibration : public TemperatureCalibration {
public:
    RealTimeTemperatureCalibration();
    ~RealTimeTemperatureCalibration() = default;

    // Real-time monitoring
    bool enable_real_time_temperature_monitoring();
    bool disable_real_time_temperature_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct TemperatureMonitoringParameters {
        double sampling_rate = 10.0;        // Hz - temperature sampling rate
        double control_update_rate = 1.0;    // Hz - control update rate
        double safety_threshold = 10.0;      // °C - safety threshold
        bool enable_predictive_control = true;
        bool enable_thermal_protection = true;
        bool enable_energy_optimization = false;
    };

    bool set_monitoring_parameters(const TemperatureMonitoringParameters& params);
    TemperatureMonitoringParameters get_monitoring_parameters() const;

    // Real-time temperature state
    struct TemperatureState {
        double current_nozzle_temp;           // °C
        double current_bed_temp;              // °C
        double current_chamber_temp;          // °C
        double target_nozzle_temp;             // °C
        double target_bed_temp;                // °C
        double nozzle_heater_power;            // W
        double bed_heater_power;               // W
        std::vector<double> temperature_history; // Temperature history
        std::vector<double> power_history;     // Power history
        std::chrono::system_clock::time_point timestamp;
        std::string status;                    // "heating", "stable", "cooling", "error"
    };

    TemperatureState get_current_temperature_state() const;

    // Predictive temperature control
    struct TemperaturePrediction {
        double predicted_nozzle_temp;         // °C - predicted nozzle temperature
        double predicted_bed_temp;             // °C - predicted bed temperature
        double prediction_confidence;          // Prediction confidence
        std::chrono::system_clock::time_point prediction_time;
        std::vector<std::string> influencing_factors; // Factors affecting prediction
    };

    TemperaturePrediction predict_temperature_response(
        const std::vector<TemperatureState>& history,
        double target_nozzle_temp,
        double target_bed_temp
    ) const;

    // Adaptive temperature control
    struct AdaptiveTemperatureControl {
        double nozzle_pid_kp;                // Proportional gain
        double nozzle_pid_ki;                // Integral gain
        double nozzle_pid_kd;                // Derivative gain
        double bed_pid_kp;                   // Proportional gain
        double bed_pid_ki;                   // Integral gain
        double bed_pid_kd;                   // Derivative gain
        double adaptation_rate;               // PID adaptation rate
        bool enable_feedforward_control = true;
        bool enable_model_predictive_control = false;
    };

    bool set_adaptive_control_parameters(const AdaptiveTemperatureControl& params);
    AdaptiveTemperatureControl get_adaptive_control_parameters() const;

    // Thermal anomaly detection
    struct ThermalAnomaly {
        std::string anomaly_type;             // "heater_failure", "sensor_drift", "thermal_runaway", "insulation_failure"
        double severity;                      // Anomaly severity (0-1)
        std::chrono::system_clock::time_point detection_time;
        std::map<std::string, double> anomaly_metrics; // Anomaly characteristics
        std::string recommended_action;      // Recommended action
    };

    std::vector<ThermalAnomaly> detect_thermal_anomalies(const std::vector<TemperatureState>& state_history) const;

    // Energy optimization
    struct EnergyOptimization {
        double current_power_consumption;     // W - current power
        double optimized_power_consumption;   // W - optimized power
        double energy_savings_percent;        // Energy savings percentage
        std::vector<double> optimized_setpoints; // Optimized temperature setpoints
        std::vector<std::string> optimization_strategies; // Optimization strategies
    };

    EnergyOptimization optimize_energy_consumption(const std::vector<TemperatureState>& history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail