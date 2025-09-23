#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Flow calibration for precise extrusion rate calibration
 *
 * This calibration type determines the optimal extrusion multiplier (flow rate)
 * by printing test patterns and measuring extrusion accuracy.
 */
class FlowCalibration : public ICalibration {
public:
    FlowCalibration();
    ~FlowCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "flow";
    }

    std::string get_name() const override {
        return "Flow Rate Calibration";
    }

    std::string get_description() const override {
        return "Calibrates extrusion flow rate for precise dimensional accuracy";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"flow_calibration", "temperature_control", "extruder_control"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"Bambu A1", "Bambu X1C", "Prusa MK4", "Prusa MINI", "Ender 3", "Creality CR-10", "Any Marlin-based printer"};
    }

    std::vector<std::string> get_compatible_materials() const override {
        return {"PLA", "ABS", "PETG", "TPU", "TPE", "Nylon", "PC", "ASA", "PVA", "HIPS"};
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

    // Flow calibration specific methods
    struct FlowTestParameters {
        double flow_rate_min = 0.85;     // 85% of nominal flow
        double flow_rate_max = 1.15;     // 115% of nominal flow
        int flow_rate_steps = 7;         // Number of test steps
        double test_line_width = 0.8;    // mm - target line width
        double test_line_length = 100.0; // mm - length of test lines
        double test_line_spacing = 2.0;  // mm - spacing between test lines
        int layer_count = 3;             // Number of layers to print
        double print_speed = 50.0;       // mm/s - consistent print speed
    };

    struct FlowMeasurement {
        double flow_rate;
        double measured_width;    // Measured line width
        double measured_length;   // Measured line length
        double dimensional_error; // Percentage error from target
        double consistency_score; // Consistency across layers
        std::string quality_assessment;
    };

    // Advanced flow analysis
    std::vector<FlowMeasurement> analyze_flow_test(const std::vector<std::map<std::string, double>>& measurements) const;
    double calculate_optimal_flow_rate(const std::vector<FlowMeasurement>& measurements) const;
    std::vector<std::string> generate_flow_recommendations(const std::vector<FlowMeasurement>& measurements) const;

    // Temperature compensation
    struct TemperatureCompensation {
        double base_temperature;
        double temperature_coefficient; // Flow rate change per degree C
        bool enable_compensation = false;
    };

    TemperatureCompensation calculate_temperature_compensation(const std::vector<FlowMeasurement>& measurements, double base_temp) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_flow_test_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_flow_test_pattern(const FlowTestParameters& params) const;
    std::string generate_flow_test_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Measurement analysis
    std::vector<FlowMeasurement> process_measurements(const std::vector<std::map<std::string, double>>& raw_measurements) const;
    double calculate_flow_accuracy(const FlowMeasurement& measurement) const;
    double calculate_flow_consistency(const std::vector<FlowMeasurement>& measurements) const;

    // Pattern generation
    std::vector<std::vector<double>> generate_flow_test_geometry(const FlowTestParameters& params) const;
    std::vector<std::vector<int>> generate_flow_test_topology(const FlowTestParameters& params) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced flow calibration with multi-material support
 */
class AdvancedFlowCalibration : public FlowCalibration {
public:
    AdvancedFlowCalibration();
    ~AdvancedFlowCalibration() = default;

    // Enhanced methods for multi-material systems
    std::map<int, CalibrationResult> calibrate_multi_material_flow(
        const CalibrationConfig& config,
        const PrinterProfile& printer,
        const std::map<int, MaterialProfile>& materials
    );

    struct MultiMaterialFlowTest {
        std::map<int, FlowTestParameters> material_params; // Parameters per extruder
        std::map<int, std::vector<FlowMeasurement>> material_measurements; // Results per extruder
        std::map<int, double> optimal_flow_rates; // Optimal flow per material
        std::map<int, TemperatureCompensation> temp_compensations; // Temp compensation per material
    };

    MultiMaterialFlowTest execute_multi_material_flow_test(
        const CalibrationConfig& config,
        const PrinterProfile& printer,
        const std::map<int, MaterialProfile>& materials
    );

    // Cross-material consistency analysis
    double calculate_cross_material_consistency(const MultiMaterialFlowTest& test) const;
    std::vector<std::string> generate_multi_material_recommendations(const MultiMaterialFlowTest& test) const;

    // Purge tower optimization
    struct PurgeTowerOptimization {
        double purge_volume_mm3;
        double purge_distance_mm;
        double purge_speed_mm_s;
        std::string purge_pattern;
        double efficiency_score;
    };

    PurgeTowerOptimization optimize_purge_tower(const MultiMaterialFlowTest& test) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time flow calibration with adaptive control
 */
class RealTimeFlowCalibration : public FlowCalibration {
public:
    RealTimeFlowCalibration();
    ~RealTimeFlowCalibration() = default;

    // Real-time monitoring and adjustment
    bool enable_real_time_flow_monitoring();
    bool disable_real_time_flow_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct FlowControlParameters {
        double target_flow_rate = 1.0;
        double tolerance_percent = 2.0;
        double adjustment_rate = 0.1;  // Rate of flow adjustment
        double measurement_interval = 5.0; // seconds between measurements
        bool enable_predictive_adjustment = true;
    };

    bool set_flow_control_parameters(const FlowControlParameters& params);
    FlowControlParameters get_flow_control_parameters() const;

    // Adaptive flow adjustment
    struct FlowAdjustment {
        double current_flow_rate;
        double target_flow_rate;
        double adjustment_delta;
        std::chrono::system_clock::time_point adjustment_time;
        std::string adjustment_reason;
        double confidence_score;
    };

    FlowAdjustment calculate_flow_adjustment(const std::map<std::string, double>& sensor_data) const;
    bool apply_flow_adjustment(const FlowAdjustment& adjustment);

    // Predictive flow control
    struct FlowPrediction {
        double predicted_flow_rate;
        double confidence_interval;
        std::chrono::system_clock::time_point prediction_time;
        std::vector<std::string> prediction_factors;
    };

    FlowPrediction predict_flow_optimization(const std::vector<FlowAdjustment>& history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail