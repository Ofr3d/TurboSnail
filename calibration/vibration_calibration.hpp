#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Vibration calibration for resonance detection and compensation
 *
 * This calibration type identifies printer resonant frequencies and creates
 * input shaping profiles to minimize vibrations during printing.
 */
class VibrationCalibration : public ICalibration {
public:
    VibrationCalibration();
    ~VibrationCalibration() = default;

    // ICalibration interface implementation
    std::string get_calibration_type() const override {
        return "vibration";
    }

    std::string get_name() const override {
        return "Vibration Calibration";
    }

    std::string get_description() const override {
        return "Detects and compensates for printer resonant frequencies to reduce vibrations";
    }

    std::vector<std::string> get_required_capabilities() const override {
        return {"input_shaping", "accelerometer", "resonance_detection"};
    }

    std::vector<std::string> get_compatible_printers() const override {
        return {"Bambu A1", "Bambu X1C", "Prusa XL", "Klipper-based printers", "Custom printers with accelerometer"};
    }

    std::vector<std::string> get_compatible_materials() const override {
        return {"PLA", "ABS", "PETG", "TPU", "TPE", "Nylon", "PC", "ASA", "All materials"};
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

    // Vibration calibration specific methods
    struct VibrationTestParameters {
        double frequency_min = 5.0;       // Hz - minimum test frequency
        double frequency_max = 150.0;     // Hz - maximum test frequency
        int frequency_steps = 50;         // Number of frequency steps
        double amplitude_mm = 1.0;         // mm - test amplitude
        double test_duration_per_freq = 2.0; // seconds per frequency
        double sampling_rate = 1000.0;     // Hz - accelerometer sampling rate
        bool test_x_axis = true;           // Test X-axis vibrations
        bool test_y_axis = true;           // Test Y-axis vibrations
        bool test_z_axis = false;          // Test Z-axis vibrations (usually not needed)
    };

    struct ResonanceData {
        double frequency_hz;               // Resonant frequency
        double amplitude_mm;              // Vibration amplitude
        double phase_degrees;             // Phase shift
        double damping_ratio;             // Damping coefficient
        double q_factor;                  // Quality factor
        std::string axis;                 // X, Y, or Z axis
        double severity_score;            // 0-1 severity rating
        std::string risk_assessment;      // Risk assessment
    };

    // Resonance analysis
    std::vector<ResonanceData> analyze_vibration_test(const std::vector<std::map<std::string, double>>& accelerometer_data) const;
    std::vector<ResonanceData> identify_resonant_peaks(const std::vector<double>& frequencies, const std::vector<double>& amplitudes) const;
    double calculate_resonance_severity(const ResonanceData& resonance) const;

    // Input shaping configuration
    struct InputShapingConfig {
        std::string shaping_type;          // "zv", "zvd", "ei", "2hump_ei", "3hump_ei"
        double frequency_hz;              // Target frequency for shaping
        double damping_ratio;             // Damping ratio for shaping
        double vibration_reduction;       // Expected vibration reduction (dB)
        double smoothing_factor;          // Smoothness vs response tradeoff
        std::vector<double> filter_coefficients; // Digital filter coefficients
        bool enable_adaptive_shaping = false;
    };

    InputShapingConfig generate_input_shaping_config(const std::vector<ResonanceData>& resonances) const;
    std::vector<InputShapingConfig> generate_multi_axis_shaping(const std::map<std::string, std::vector<ResonanceData>>& axis_resonances) const;

    // Frequency response analysis
    struct FrequencyResponse {
        std::vector<double> frequencies;  // Frequency points
        std::vector<double> amplitudes;   // Amplitude response
        std::vector<double> phases;      // Phase response
        std::vector<double> coherence;    // Coherence values
        double dominant_frequency;        // Most significant frequency
        double bandwidth_hz;              // System bandwidth
    };

    FrequencyResponse calculate_frequency_response(const std::vector<std::map<std::string, double>>& time_domain_data) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal helper methods
    std::vector<CalibrationStep> create_vibration_test_workflow(const CalibrationConfig& config) const;
    CalibrationPattern create_vibration_test_pattern(const VibrationTestParameters& params) const;
    std::string generate_vibration_test_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;

    // Signal processing
    std::vector<double> apply_window_function(const std::vector<double>& signal, const std::string& window_type = "hanning") const;
    std::vector<std::complex<double>> compute_fft(const std::vector<double>& signal) const;
    std::vector<double> compute_psd(const std::vector<std::complex<double>>& fft, double sampling_rate) const;

    // Peak detection
    std::vector<size_t> find_peaks(const std::vector<double>& signal, double prominence_threshold = 0.1) const;
    double calculate_peak_prominence(const std::vector<double>& signal, size_t peak_index) const;

    // Pattern generation for vibration testing
    std::vector<std::vector<double>> generate_vibration_test_path(const VibrationTestParameters& params) const;
    std::vector<double> generate_frequency_sweep(const VibrationTestParameters& params) const;

    // Event emission
    void emit_progress(double progress);
    void emit_event(const CalibrationEvent& event);
    void emit_result(const CalibrationResult& result);
};

/**
 * @brief Advanced vibration calibration with multi-axis coupling
 */
class AdvancedVibrationCalibration : public VibrationCalibration {
public:
    AdvancedVibrationCalibration();
    ~AdvancedVibrationCalibration() = default;

    // Multi-axis coupling analysis
    struct CouplingAnalysis {
        std::map<std::string, std::map<std::string, double>> coupling_matrix; // Cross-axis coupling
        std::vector<double> natural_frequencies;      // System natural frequencies
        std::vector<std::vector<double>> mode_shapes; // Vibration mode shapes
        double coupling_strength;                    // Overall coupling strength
        std::vector<std::string> dominant_coupling_paths; // Main coupling paths
    };

    CouplingAnalysis analyze_axis_coupling(const std::map<std::string, std::vector<ResonanceData>>& axis_resonances) const;

    // Dynamic model identification
    struct DynamicModel {
        std::vector<double> masses;           // Mass matrix elements
        std::vector<double> stiffnesses;      // Stiffness matrix elements
        std::vector<double> dampings;         // Damping matrix elements
        std::vector<double> natural_freqs;    // Natural frequencies
        std::vector<std::vector<double>> mode_shapes; // Mode shape matrix
        double model_accuracy_score;          // Model fit accuracy
    };

    DynamicModel identify_dynamic_model(const std::vector<ResonanceData>& resonance_data) const;

    // Advanced input shaping
    struct AdvancedInputShaping {
        std::vector<InputShapingConfig> axis_configs; // Per-axis configurations
        std::vector<double> decoupling_matrix;       // Decoupling transformation
        double cross_axis_compensation;              // Cross-axis compensation factor
        bool enable_adaptive_shaping = true;
        double adaptation_rate = 0.1;
    };

    AdvancedInputShaping generate_advanced_input_shaping(
        const CouplingAnalysis& coupling,
        const std::map<std::string, std::vector<ResonanceData>>& axis_resonances
    ) const;

    // Real-time vibration compensation
    struct RealTimeCompensation {
        std::vector<double> current_vibration_state; // Current vibration state
        std::vector<double> compensation_signals;    // Compensation signals
        double effectiveness_score;                  // Compensation effectiveness
        std::chrono::system_clock::time_point last_update;
    };

    RealTimeCompensation calculate_real_time_compensation(
        const std::vector<double>& accelerometer_data,
        const AdvancedInputShaping& shaping_config
    ) const;

private:
    struct AdvancedImplementation;
    std::unique_ptr<AdvancedImplementation> advanced_pimpl_;
};

/**
 * @brief Real-time vibration monitoring and adaptive compensation
 */
class RealTimeVibrationCalibration : public VibrationCalibration {
public:
    RealTimeVibrationCalibration();
    ~RealTimeVibrationCalibration() = default;

    // Real-time monitoring
    bool enable_real_time_vibration_monitoring();
    bool disable_real_time_vibration_monitoring();
    bool is_real_time_monitoring_enabled() const;

    struct VibrationMonitoringParameters {
        double sampling_rate = 1000.0;     // Hz
        double analysis_window_size = 1.0;  // seconds
        double alert_threshold_mm = 0.5;    // mm vibration threshold for alerts
        bool enable_spectral_analysis = true;
        bool enable_trend_analysis = true;
        bool enable_predictive_alerts = false;
    };

    bool set_monitoring_parameters(const VibrationMonitoringParameters& params);
    VibrationMonitoringParameters get_monitoring_parameters() const;

    // Real-time vibration state
    struct VibrationState {
        double current_rms_amplitude;       // RMS vibration amplitude
        double peak_amplitude;              // Peak amplitude in current window
        double dominant_frequency;          // Current dominant frequency
        std::vector<double> frequency_spectrum; // Current frequency spectrum
        std::vector<double> axis_amplitudes; // Amplitudes per axis
        std::chrono::system_clock::time_point timestamp;
        std::string status;                 // "normal", "warning", "critical"
    };

    VibrationState get_current_vibration_state() const;

    // Predictive vibration analysis
    struct VibrationPrediction {
        double predicted_rms_amplitude;     // Predicted amplitude
        double confidence_interval;          // Prediction confidence
        std::vector<std::string> risk_factors; // Contributing risk factors
        std::chrono::system_clock::time_point prediction_time;
        std::string recommended_action;      // Recommended mitigation action
    };

    VibrationPrediction predict_vibration_increase(const std::vector<VibrationState>& history) const;

    // Adaptive compensation
    struct AdaptiveCompensation {
        std::vector<InputShapingConfig> active_configs; // Currently active shaping configs
        double adaptation_threshold;          // Threshold for adaptation
        double learning_rate;                 // Adaptation rate
        std::vector<double> performance_history; // Historical performance
        bool is_adapting = false;
    };

    bool enable_adaptive_compensation(const AdaptiveCompensation& config);
    AdaptiveCompensation get_adaptive_compensation_config() const;

    // Vibration event detection
    struct VibrationEvent {
        std::string event_type;              // "spike", "resonance", "drift", "anomaly"
        double severity;                     // Event severity (0-1)
        std::chrono::system_clock::time_point timestamp;
        std::map<std::string, double> characteristics; // Event characteristics
        std::string recommended_action;      // Suggested action
    };

    std::vector<VibrationEvent> detect_vibration_events(const std::vector<VibrationState>& state_history) const;

private:
    struct RealTimeImplementation;
    std::unique_ptr<RealTimeImplementation> realtime_pimpl_;
};

} // namespace calibration
} // namespace turbo_snail