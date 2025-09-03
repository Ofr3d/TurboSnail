#ifndef MAKO_AUTO_CALIBRATION_SYSTEM_HPP
#define MAKO_AUTO_CALIBRATION_SYSTEM_HPP

#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <chrono>

namespace mako::calibration {

/**
 * @brief Comprehensive automatic calibration and measurement system
 * 
 * Features:
 * - Automatic flow rate calibration
 * - Bed leveling compensation
 * - Thermal expansion modeling
 * - Extrusion multiplier auto-tuning
 * - Print quality feedback loops
 * - Dimensional accuracy optimization
 * - Multi-material calibration
 * - Real-time parameter adjustment
 */
class AutoCalibrationSystem {
public:
    enum class CalibrationType {
        FLOW_RATE,          // Extrusion flow calibration
        BED_LEVELING,       // Bed height mapping
        THERMAL_EXPANSION,  // Temperature expansion compensation
        LINEAR_ADVANCE,     // Pressure advance tuning
        RETRACTION,         // Retraction distance and speed
        TEMPERATURE,        // Optimal printing temperatures
        SPEED_LIMITS,       // Maximum safe speeds
        DIMENSIONAL_ACCURACY, // Size compensation
        MULTI_MATERIAL,     // Tool change and purging
        COMPREHENSIVE       // Full printer characterization
    };

    enum class CalibrationMethod {
        SINGLE_WALL_TEST,      // Thin wall dimensional test
        FLOW_CUBE_TEST,        // Cube with measured dimensions
        TEMPERATURE_TOWER,     // Multi-temperature test print
        RETRACTION_TEST,       // Stringing and oozing test
        BRIDGING_TEST,         // Overhang and bridging capability
        FIRST_LAYER_TEST,      // Bed adhesion and leveling
        SPEED_TEST,            // Maximum speed determination
        LINEAR_ADVANCE_TEST,   // Pressure advance optimization
        MULTI_COLOR_TEST,      // Tool change precision
        COMPREHENSIVE_TEST     // All-in-one calibration print
    };

    struct CalibrationTarget {
        std::string parameter_name;        // Parameter being calibrated
        double target_value = 0;          // Target measurement value
        double tolerance = 0.02;          // Acceptable deviation (±)
        double current_estimate = 0;      // Current parameter estimate
        double confidence_level = 0.5;   // Confidence in current estimate (0-1)
        std::vector<double> test_values;  // Values to test during calibration
        int max_iterations = 10;          // Maximum calibration attempts
    };

    struct CalibrationResult {
        std::string parameter_name;
        double calibrated_value = 0;      // Final calibrated parameter value
        double measurement_accuracy = 0;  // Achieved measurement accuracy
        double confidence_score = 0;      // Confidence in calibration (0-1)
        int iterations_required = 0;      // Number of test iterations needed
        std::chrono::milliseconds calibration_time{0}; // Time taken
        
        // Measurement data
        std::vector<double> test_measurements; // Measured values during calibration
        std::vector<double> test_parameters;   // Parameter values tested
        std::vector<double> measurement_errors; // Error from target for each test
        
        // Quality metrics
        double repeatability_score = 0;       // Consistency of measurements (0-1)
        double stability_score = 0;           // Parameter stability over time (0-1)
        bool calibration_successful = false;  // Whether calibration met targets
        std::vector<std::string> warnings;    // Issues encountered during calibration
        std::vector<std::string> recommendations; // Suggestions for improvement
    };

    struct PrinterCharacterization {
        // Flow characteristics
        double optimal_flow_multiplier = 1.0;     // Global flow adjustment
        std::vector<double> temperature_flow_curve; // Flow vs temperature relationship
        std::vector<double> speed_flow_curve;      // Flow vs speed relationship
        double linear_advance_coefficient = 0.0;   // Pressure advance value
        
        // Thermal characteristics
        std::vector<double> temperature_stability_curve; // Temperature consistency over time
        double thermal_expansion_xy = 0.000024;     // Linear expansion per °C
        double thermal_expansion_z = 0.000024;      // Z expansion per °C
        std::vector<double> optimal_temperatures;   // Per material optimal temps
        
        // Mechanical characteristics
        std::vector<double> bed_height_mesh;        // Bed leveling mesh
        double backlash_x_mm = 0.0;                // X-axis backlash
        double backlash_y_mm = 0.0;                // Y-axis backlash
        std::vector<double> max_accelerations;     // Safe acceleration limits per axis
        std::vector<double> max_velocities;        // Safe velocity limits per axis
        
        // Dimensional accuracy
        double xy_size_compensation = 1.0;         // XY scaling factor
        double z_size_compensation = 1.0;          // Z scaling factor
        std::vector<double> feature_size_corrections; // Size corrections per feature type
        double hole_size_compensation = 1.0;       // Specific compensation for holes
        
        // Multi-material characteristics (if applicable)
        std::vector<double> tool_offsets_x;        // X offset per tool
        std::vector<double> tool_offsets_y;        // Y offset per tool
        std::vector<double> purge_volumes;         // Purge volume per material transition
        std::vector<std::chrono::milliseconds> tool_change_times; // Time per tool change
        
        // Quality metrics
        double overall_accuracy_score = 0;        // Overall printer accuracy (0-1)
        double reliability_score = 0;             // Consistency over multiple prints (0-1)
        std::chrono::system_clock::time_point last_calibration; // When calibration was performed
        bool requires_recalibration = false;      // Whether recalibration is needed
    };

    static AutoCalibrationSystem& instance();

    // Core calibration functions
    CalibrationResult calibrate_parameter(
        const CalibrationTarget& target,
        CalibrationMethod method,
        std::function<double(double)> measurement_function // Function to measure result of parameter value
    );

    std::vector<CalibrationResult> calibrate_multiple_parameters(
        const std::vector<CalibrationTarget>& targets,
        CalibrationMethod method,
        bool optimize_order = true // Optimize calibration order for efficiency
    );

    PrinterCharacterization perform_full_characterization(
        const std::vector<std::string>& material_ids = {}, // Materials to characterize
        bool quick_mode = false // Fast calibration with reduced accuracy
    );

    // Specific calibration procedures
    CalibrationResult calibrate_flow_rate(
        const std::string& material_id,
        double target_line_width_mm = 0.4,
        double nozzle_diameter_mm = 0.4
    );

    CalibrationResult calibrate_bed_leveling(
        int mesh_resolution = 9, // 9x9 mesh
        double probing_precision_mm = 0.01
    );

    CalibrationResult calibrate_linear_advance(
        const std::string& material_id,
        double test_speed_mm_s = 100,
        std::vector<double> test_values = {0.0, 0.02, 0.04, 0.06, 0.08, 0.1}
    );

    CalibrationResult calibrate_retraction_settings(
        const std::string& material_id,
        double max_retraction_distance_mm = 10.0,
        double max_retraction_speed_mm_s = 50.0
    );

    CalibrationResult calibrate_optimal_temperature(
        const std::string& material_id,
        double min_temperature_c = 190,
        double max_temperature_c = 230,
        double temperature_step_c = 5
    );

    // Advanced calibration features
    struct AdaptiveCalibration {
        bool enable_machine_learning = true;      // Use ML to improve calibration
        bool enable_historical_data = true;      // Use past calibration data
        int min_data_points = 5;                 // Minimum measurements per parameter
        double learning_rate = 0.1;              // How quickly to adapt
        bool enable_cross_correlation = true;    // Consider parameter interactions
        
        // Optimization settings
        std::string optimization_algorithm = "bayesian"; // "grid", "random", "bayesian", "genetic"
        int max_total_iterations = 50;          // Maximum calibration iterations
        double convergence_threshold = 0.001;   // When to stop calibration
        bool enable_early_stopping = true;      // Stop when good enough
    };

    void configure_adaptive_calibration(const AdaptiveCalibration& config);
    CalibrationResult perform_adaptive_calibration(const CalibrationTarget& target);

    // Real-time calibration adjustment
    struct RealTimeAdjustment {
        std::string parameter_name;
        double adjustment_value = 0;       // Amount to adjust parameter
        double confidence = 0;             // Confidence in adjustment (0-1)
        std::string adjustment_reason;     // Why this adjustment is suggested
        bool requires_immediate_action = false; // Critical adjustment needed
    };

    std::vector<RealTimeAdjustment> analyze_print_quality_realtime(
        const std::vector<double>& recent_measurements,
        const std::vector<std::string>& quality_issues_detected
    );

    void apply_realtime_adjustments(const std::vector<RealTimeAdjustment>& adjustments);

    // Multi-material calibration
    struct MultiMaterialCalibration {
        std::unordered_map<std::string, double> material_flow_multipliers; // Per-material flow
        std::unordered_map<std::string, double> material_temperatures;     // Per-material temps
        std::unordered_map<std::string, double> material_speeds;          // Per-material speeds
        
        // Tool change calibration
        std::vector<std::vector<double>> tool_change_purge_volumes; // From material A to B
        std::vector<std::vector<double>> tool_change_temperatures;  // Temp sequences for changes
        std::vector<std::chrono::milliseconds> tool_change_durations; // Time per change
        
        // Interface quality
        std::unordered_map<std::pair<std::string, std::string>, double> interface_strengths; // Material pair adhesion
        std::unordered_map<std::pair<std::string, std::string>, double> color_bleeding;     // Color mixing
        
        double overall_multi_material_score = 0; // Quality score for multi-material printing
    };

    MultiMaterialCalibration calibrate_multi_material_system(
        const std::vector<std::string>& material_ids,
        bool include_interface_testing = true
    );

    // Calibration validation and verification
    struct ValidationResult {
        bool calibration_valid = true;        // Whether calibration is still accurate
        double validation_score = 1.0;        // How well calibration predicts reality (0-1)
        std::vector<std::string> failed_parameters; // Parameters that failed validation
        std::vector<double> parameter_drift;  // How much each parameter has drifted
        bool requires_recalibration = false;  // Whether recalibration is recommended
        
        std::chrono::system_clock::time_point validation_time; // When validation was performed
        std::vector<std::string> validation_recommendations;   // Suggested actions
    };

    ValidationResult validate_calibration(
        const PrinterCharacterization& characterization,
        const std::vector<std::string>& test_print_files = {} // Optional test prints
    );

    // Scheduled and automatic calibration
    enum class CalibrationSchedule {
        NEVER,          // Manual calibration only
        DAILY,          // Daily quick check
        WEEKLY,         // Weekly comprehensive check
        MONTHLY,        // Monthly full recalibration
        ON_MATERIAL_CHANGE, // When switching materials
        ON_QUALITY_DEGRADATION, // When print quality drops
        ADAPTIVE        // AI-determined schedule based on usage
    };

    void set_calibration_schedule(CalibrationSchedule schedule);
    void enable_background_calibration(bool enabled); // Calibrate during idle time
    bool is_calibration_due() const;
    void trigger_scheduled_calibration();

    // Data management and history
    void save_calibration_data(const std::string& file_path) const;
    void load_calibration_data(const std::string& file_path);
    std::vector<CalibrationResult> get_calibration_history(const std::string& parameter_name) const;
    void export_calibration_report(const std::string& file_path) const;

    // Machine learning and optimization
    struct MLCalibrationModel {
        std::function<double(const std::vector<double>&)> prediction_model; // Predict parameter value
        std::function<std::vector<double>(const std::vector<double>&)> uncertainty_model; // Predict uncertainty
        double model_accuracy = 0;         // Cross-validation accuracy
        size_t training_data_points = 0;   // Number of data points used for training
        std::chrono::system_clock::time_point last_training; // When model was trained
    };

    void train_ml_calibration_model(const std::string& parameter_name);
    MLCalibrationModel get_ml_model(const std::string& parameter_name) const;
    double predict_optimal_parameter(const std::string& parameter_name, const std::vector<double>& conditions) const;

    // Integration with other systems
    void integrate_with_quality_monitoring(bool enabled); // Use quality metrics for calibration
    void integrate_with_thermal_modeling(bool enabled);   // Use thermal simulation for calibration
    void integrate_with_flow_simulation(bool enabled);    // Use flow modeling for calibration

    // Configuration and settings
    void set_measurement_precision(double precision_mm = 0.01); // Measurement accuracy requirement
    void set_calibration_timeout(std::chrono::minutes timeout); // Maximum time per calibration
    void enable_verbose_logging(bool enabled);                  // Detailed calibration logs
    void set_safety_limits(const std::unordered_map<std::string, std::pair<double, double>>& limits); // Parameter ranges

private:
    AutoCalibrationSystem() = default;
    ~AutoCalibrationSystem() = default;
    AutoCalibrationSystem(const AutoCalibrationSystem&) = delete;
    AutoCalibrationSystem& operator=(const AutoCalibrationSystem&) = delete;

    // Optimization algorithms
    double optimize_parameter_grid_search(const CalibrationTarget& target, std::function<double(double)> measure);
    double optimize_parameter_bayesian(const CalibrationTarget& target, std::function<double(double)> measure);
    double optimize_parameter_genetic(const CalibrationTarget& target, std::function<double(double)> measure);
    
    // Measurement analysis
    double calculate_measurement_quality(const std::vector<double>& measurements);
    double estimate_measurement_uncertainty(const std::vector<double>& measurements);
    bool detect_measurement_outliers(const std::vector<double>& measurements, std::vector<bool>& outliers);
    
    // Statistical analysis
    double calculate_parameter_correlation(const std::string& param1, const std::string& param2) const;
    std::vector<std::string> find_correlated_parameters(const std::string& parameter) const;
    
    // Internal state
    PrinterCharacterization current_characterization_;
    std::unordered_map<std::string, std::vector<CalibrationResult>> calibration_history_;
    std::unordered_map<std::string, MLCalibrationModel> ml_models_;
    
    AdaptiveCalibration adaptive_config_;
    CalibrationSchedule schedule_ = CalibrationSchedule::WEEKLY;
    std::chrono::system_clock::time_point last_calibration_;
    
    // Settings
    double measurement_precision_mm_ = 0.01;
    std::chrono::minutes calibration_timeout_{30};
    bool verbose_logging_enabled_ = false;
    bool background_calibration_enabled_ = false;
    std::unordered_map<std::string, std::pair<double, double>> safety_limits_;
    
    // Integration flags
    bool quality_monitoring_integration_ = true;
    bool thermal_modeling_integration_ = true;
    bool flow_simulation_integration_ = true;
};

} // namespace mako::calibration

#endif // MAKO_AUTO_CALIBRATION_SYSTEM_HPP