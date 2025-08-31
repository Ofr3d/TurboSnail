#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include "../ai/learning/neural_network_optimizer.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include "../communication/printer_interface.hpp"
#include "../prediction/material_predictor.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <functional>
#include <atomic>
#include <mutex>

namespace mako {
namespace reliability {

// Comprehensive failure mode definitions
enum class FailureMode {
    // Layer-related failures
    LAYER_ADHESION_FAILURE,
    LAYER_DELAMINATION,
    FIRST_LAYER_ADHESION_FAILURE,
    INCONSISTENT_LAYER_HEIGHT,
    
    // Temperature-related failures
    TEMPERATURE_RUNAWAY,
    HOTEND_CLOGGING,
    HEAT_CREEP,
    BED_TEMPERATURE_FAILURE,
    THERMAL_EXPANSION_CRACKING,
    
    // Mechanical failures
    WARPING,
    CRACKING,
    SUPPORT_STRUCTURE_FAILURE,
    BRIDGE_COLLAPSE,
    OVERHANG_SAGGING,
    
    // Extrusion failures
    UNDER_EXTRUSION,
    OVER_EXTRUSION,
    STRINGING,
    OOZING,
    FILAMENT_JAMMING,
    FILAMENT_GRINDING,
    FILAMENT_RUNOUT,
    
    // Print quality failures
    POOR_SURFACE_FINISH,
    DIMENSIONAL_INACCURACY,
    LAYER_SHIFTING,
    GHOSTING_RINGING,
    INFILL_VISIBILITY,
    
    // Structural failures
    PART_BREAKING_DURING_PRINT,
    INSUFFICIENT_STRENGTH,
    BRITTLE_FRACTURE,
    FATIGUE_FAILURE,
    
    // Environmental failures
    AMBIENT_TEMPERATURE_DRIFT,
    HUMIDITY_ABSORPTION,
    VIBRATION_INDUCED_DEFECTS,
    DUST_CONTAMINATION,
    
    // Equipment failures
    NOZZLE_WEAR,
    BED_LEVELING_DRIFT,
    BELT_STRETCHING,
    STEPPER_MOTOR_SKIPPING,
    ENDSTOP_MALFUNCTION,
    POWER_SUPPLY_INSTABILITY,
    
    // Software/firmware failures
    GCODE_CORRUPTION,
    FIRMWARE_BUG,
    COMMUNICATION_ERROR,
    MEMORY_OVERFLOW,
    THERMAL_PROTECTION_TRIGGER,
    
    // Multi-material failures
    MATERIAL_COMPATIBILITY_ISSUE,
    PURGE_TOWER_FAILURE,
    TOOL_CHANGE_FAILURE,
    COLOR_BLEEDING,
    
    // Advanced failures
    RESONANCE_VIBRATION,
    LINEAR_ADVANCE_INSTABILITY,
    PRESSURE_ADVANCE_FAILURE,
    INPUT_SHAPING_MALFUNCTION,
    
    UNKNOWN_FAILURE = 1000
};

// Failure severity classification
enum class FailureSeverity {
    COSMETIC,        // Minor surface defects, doesn't affect functionality
    QUALITY,         // Affects print quality but part is still usable
    FUNCTIONAL,      // Part may not function as intended
    STRUCTURAL,      // Part structurally compromised
    SAFETY,          // Safety hazard (fire, toxic fumes, etc.)
    CATASTROPHIC     // Complete print failure, possible equipment damage
};

// Failure timing classification
enum class FailureTiming {
    IMMEDIATE,       // Failure occurs within minutes
    EARLY,           // Failure in first 25% of print
    MID_PRINT,       // Failure in middle 50% of print
    LATE,            // Failure in last 25% of print
    POST_PRINT,      // Issues discovered after print completion
    LONG_TERM        // Degradation over multiple prints
};

// Comprehensive failure prediction result
struct FailurePrediction {
    std::string prediction_id;
    std::chrono::system_clock::time_point prediction_timestamp;
    
    // Primary failure analysis
    FailureMode primary_failure_mode;
    double failure_probability = 0.0;        // 0-1 probability of failure
    FailureSeverity severity;
    FailureTiming expected_timing;
    std::chrono::minutes time_to_failure{0}; // Estimated time until failure
    
    // Multiple failure modes with probabilities
    std::unordered_map<FailureMode, double> failure_mode_probabilities;
    std::unordered_map<FailureMode, FailureSeverity> failure_severities;
    std::unordered_map<FailureMode, FailureTiming> failure_timings;
    
    // Failure location predictions
    std::vector<geometry::Region> high_risk_regions;
    std::vector<int> critical_layers;
    std::vector<std::string> critical_features;
    
    // Root cause analysis
    struct RootCause {
        std::string category;                // "material", "environment", "design", "process", "equipment"
        std::string specific_cause;
        double contribution_factor = 0.0;    // 0-1, how much this contributes to failure
        std::string evidence;
        std::vector<std::string> supporting_data;
    };
    std::vector<RootCause> root_causes;
    
    // Risk factors and their impact
    std::unordered_map<std::string, double> risk_factors; // factor -> impact (0-1)
    std::string primary_risk_factor;
    
    // Environmental and contextual factors
    double ambient_temperature_impact = 0.0;
    double humidity_impact = 0.0;
    double vibration_impact = 0.0;
    double material_age_impact = 0.0;
    
    // Prediction confidence and uncertainty
    double prediction_confidence = 0.0;      // 0-1 confidence in prediction
    double uncertainty_range = 0.0;          // ±range for probability estimate
    std::string confidence_explanation;
    std::vector<std::string> uncertainty_factors;
    
    // Historical context
    int similar_failures_in_database = 0;
    double historical_accuracy = 0.0;        // Historical accuracy for this type of prediction
    std::string closest_historical_match;
    
    // Mitigation and prevention
    struct PreventionStrategy {
        std::string strategy_name;
        std::string strategy_type;           // "immediate", "design_change", "process_change", "equipment_upgrade"
        double effectiveness = 0.0;          // 0-1 expected reduction in failure probability
        double implementation_cost = 0.0;    // Relative cost (0-1)
        std::chrono::minutes implementation_time{0}; // Time to implement
        std::vector<std::string> implementation_steps;
        bool can_be_automated = false;
    };
    std::vector<PreventionStrategy> prevention_strategies;
    
    // Recovery planning
    struct RecoveryPlan {
        std::string plan_name;
        bool can_continue_print = false;
        bool requires_print_restart = false;
        bool requires_manual_intervention = false;
        std::chrono::minutes recovery_time{0};
        double success_probability = 0.0;    // Probability recovery will work
        std::vector<std::string> recovery_steps;
        std::unordered_map<std::string, std::string> parameter_adjustments;
    };
    std::vector<RecoveryPlan> recovery_plans;
    
    // Real-time monitoring recommendations
    std::vector<std::string> monitoring_points;  // Which sensors/metrics to watch
    std::unordered_map<std::string, std::pair<double, double>> alert_thresholds; // metric -> (warning, critical)
    std::chrono::seconds monitoring_frequency{10}; // How often to check
    
    // Impact assessment
    double estimated_material_waste_g = 0.0;
    double estimated_time_waste_hours = 0.0;
    double estimated_cost_impact_usd = 0.0;
    std::string business_impact_assessment;
    
    // Cascading failure analysis
    std::vector<FailureMode> potential_cascading_failures;
    std::unordered_map<FailureMode, double> cascading_probabilities;
    
    // Learning and feedback
    bool prediction_was_verified = false;
    bool actual_failure_occurred = false;
    FailureMode actual_failure_mode = FailureMode::UNKNOWN_FAILURE;
    std::chrono::system_clock::time_point actual_failure_time;
    std::string feedback_notes;
};

// Real-time failure monitoring and early warning system
struct FailureWarning {
    std::string warning_id;
    std::chrono::system_clock::time_point warning_timestamp;
    
    FailureMode predicted_failure_mode;
    FailureSeverity severity;
    double escalation_probability = 0.0;     // Probability warning becomes actual failure
    std::chrono::minutes estimated_time_to_failure{0};
    
    // Triggering conditions
    std::vector<std::string> triggering_sensors;
    std::unordered_map<std::string, double> sensor_values;
    std::unordered_map<std::string, double> threshold_violations;
    
    // Warning escalation
    enum class WarningLevel {
        INFO,           // Informational, no action needed
        NOTICE,         // Worth monitoring
        WARNING,        // Attention recommended
        CRITICAL,       // Immediate attention required
        EMERGENCY       // Stop print immediately
    } level = WarningLevel::INFO;
    
    std::string warning_message;
    std::vector<std::string> recommended_actions;
    bool requires_immediate_action = false;
    bool can_be_auto_corrected = false;
    
    // Auto-correction attempts
    struct AutoCorrection {
        std::string action_name;
        std::unordered_map<std::string, double> parameter_changes;
        std::chrono::system_clock::time_point attempted_at;
        bool was_successful = false;
        std::string result_message;
    };
    std::vector<AutoCorrection> auto_corrections_attempted;
};

// Advanced failure prediction and recovery engine
class FailurePredictionEngine {
public:
    struct EngineConfig {
        // Prediction settings
        bool enable_continuous_monitoring = true;
        bool enable_predictive_analytics = true;
        bool enable_ml_predictions = true;
        bool enable_physics_based_models = true;
        bool enable_statistical_analysis = true;
        
        // Monitoring frequency and sensitivity
        std::chrono::seconds sensor_monitoring_interval{1};
        std::chrono::seconds prediction_update_interval{30};
        double failure_probability_threshold = 0.3;  // Warn if failure prob > 30%
        double critical_failure_threshold = 0.7;     // Critical if failure prob > 70%
        
        // Early warning system
        bool enable_early_warnings = true;
        bool enable_automatic_interventions = true;
        int max_auto_corrections_per_print = 5;
        double auto_correction_confidence_threshold = 0.8;
        
        // Learning and adaptation
        bool enable_online_learning = true;
        bool learn_from_user_feedback = true;
        bool adapt_thresholds_based_on_history = true;
        int min_samples_for_learning = 20;
        double learning_rate = 0.01;
        
        // Integration settings
        bool integrate_with_printer_interface = true;
        bool integrate_with_material_predictor = true;
        bool enable_cloud_prediction_models = false;
        
        // Recovery and mitigation
        bool enable_automatic_recovery = true;
        bool enable_predictive_maintenance_alerts = true;
        int max_recovery_attempts = 3;
        double recovery_success_threshold = 0.6;
        
        // Logging and analysis
        bool enable_detailed_logging = true;
        bool enable_failure_forensics = true;
        bool store_prediction_history = true;
        int prediction_history_retention_days = 90;
        
        // Performance optimization
        bool use_parallel_processing = true;
        int max_concurrent_predictions = 4;
        std::chrono::milliseconds max_prediction_time{5000};
    };
    
    explicit FailurePredictionEngine(const EngineConfig& config = EngineConfig{});
    ~FailurePredictionEngine();
    
    // Core prediction methods
    FailurePrediction predict_print_failure(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& current_sensor_data = {},
        const communication::PrinterProfile& printer_profile = {}) const;
    
    FailurePrediction predict_ongoing_print_failure(
        const std::string& print_job_id,
        const std::vector<communication::PrinterSensorData>& sensor_history) const;
    
    // Batch predictions for optimization
    std::vector<FailurePrediction> predict_batch_failures(
        const std::vector<std::pair<geometry::TriangleMesh, core::MakoSlicingConfig>>& print_jobs,
        const std::string& material_name) const;
    
    // Real-time monitoring and early warning
    void start_real_time_monitoring(const std::string& print_job_id,
                                   const communication::PrinterProfile& printer_profile);
    
    void stop_real_time_monitoring(const std::string& print_job_id);
    
    void update_sensor_data(const std::string& print_job_id,
                           const communication::PrinterSensorData& sensor_data);
    
    std::vector<FailureWarning> get_active_warnings(const std::string& print_job_id = "") const;
    FailureWarning get_latest_warning(const std::string& print_job_id) const;
    
    // Failure mode analysis
    struct FailureModeAnalysis {
        FailureMode failure_mode;
        std::string failure_description;
        std::vector<std::string> typical_causes;
        std::vector<std::string> symptoms;
        std::vector<std::string> prevention_methods;
        std::vector<std::string> detection_methods;
        
        // Statistical information
        double frequency_in_database = 0.0;    // How often this failure occurs
        double average_severity_score = 0.0;
        std::chrono::minutes average_time_to_failure{0};
        
        // Failure mode relationships
        std::vector<FailureMode> often_occurs_with;
        std::vector<FailureMode> can_lead_to;
        std::vector<FailureMode> can_prevent;
    };
    
    FailureModeAnalysis analyze_failure_mode(FailureMode mode) const;
    std::vector<FailureModeAnalysis> get_all_failure_modes() const;
    
    // Recovery and mitigation
    struct RecoveryResult {
        bool recovery_attempted = false;
        bool recovery_successful = false;
        std::string recovery_method_used;
        std::unordered_map<std::string, double> parameters_adjusted;
        std::chrono::minutes recovery_time{0};
        
        double predicted_quality_improvement = 0.0;
        double predicted_failure_probability_reduction = 0.0;
        
        std::string recovery_log;
        std::vector<std::string> follow_up_recommendations;
    };
    
    RecoveryResult attempt_automatic_recovery(const std::string& print_job_id,
                                            const FailureWarning& warning);
    
    std::vector<std::string> recommend_manual_interventions(const FailurePrediction& prediction) const;
    
    // Historical analysis and learning
    void add_failure_case_to_database(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        FailureMode actual_failure_mode,
        const std::vector<communication::PrinterSensorData>& sensor_history,
        const std::string& failure_description = "");
    
    void update_prediction_accuracy(const std::string& prediction_id,
                                   bool prediction_was_correct,
                                   FailureMode actual_failure_mode = FailureMode::UNKNOWN_FAILURE,
                                   const std::string& notes = "");
    
    // Statistical analysis and reporting
    struct FailureStatistics {
        int total_predictions_made = 0;
        int correct_predictions = 0;
        int false_positives = 0;
        int false_negatives = 0;
        double overall_accuracy = 0.0;
        double precision = 0.0;
        double recall = 0.0;
        double f1_score = 0.0;
        
        // Failure mode statistics
        std::unordered_map<FailureMode, int> failure_mode_counts;
        std::unordered_map<FailureMode, double> failure_mode_accuracy;
        
        // Temporal analysis
        std::unordered_map<std::string, double> accuracy_by_material;
        std::unordered_map<std::string, double> accuracy_by_printer;
        std::vector<std::pair<std::chrono::system_clock::time_point, double>> accuracy_over_time;
        
        // Economic impact
        double total_material_saved_kg = 0.0;
        double total_time_saved_hours = 0.0;
        double total_cost_saved_usd = 0.0;
        int failures_prevented = 0;
    };
    
    FailureStatistics get_prediction_statistics(
        std::chrono::system_clock::time_point start_date = {},
        std::chrono::system_clock::time_point end_date = {}) const;
    
    // Advanced analytics
    struct TrendAnalysis {
        std::string analysis_summary;
        std::vector<std::string> identified_trends;
        std::vector<std::string> emerging_failure_patterns;
        std::vector<std::string> improvement_recommendations;
        
        // Predictive insights
        std::vector<FailureMode> increasing_failure_modes;
        std::vector<FailureMode> decreasing_failure_modes;
        std::unordered_map<std::string, std::string> seasonal_patterns; // season -> pattern description
        
        // Equipment health trends
        std::vector<std::string> equipment_degradation_indicators;
        std::vector<std::string> maintenance_recommendations;
        std::chrono::system_clock::time_point next_recommended_maintenance;
    };
    
    TrendAnalysis analyze_failure_trends(std::chrono::days analysis_period = std::chrono::days{30}) const;
    
    // Model management and optimization
    void retrain_prediction_models();
    void optimize_model_parameters();
    void validate_model_performance();
    
    struct ModelPerformance {
        std::string model_name;
        double accuracy = 0.0;
        double precision = 0.0;
        double recall = 0.0;
        std::chrono::milliseconds average_prediction_time{0};
        int training_samples_used = 0;
        std::chrono::system_clock::time_point last_training_date;
        
        std::vector<std::string> strengths;
        std::vector<std::string> weaknesses;
        std::vector<std::string> improvement_suggestions;
    };
    
    std::vector<ModelPerformance> evaluate_all_models() const;
    
    // Integration with other systems
    void integrate_printer_interface(std::shared_ptr<communication::RealTimePrinterInterface> printer_interface);
    void integrate_material_predictor(std::shared_ptr<prediction::MaterialPredictor> material_predictor);
    void integrate_neural_optimizer(std::shared_ptr<ai::learning::NeuralNetworkOptimizer> neural_optimizer);
    void integrate_rl_optimizer(std::shared_ptr<ai::learning::ReinforcementOptimizer> rl_optimizer);
    
    // Event handling and notifications
    enum class FailureEvent {
        PREDICTION_GENERATED,
        WARNING_ISSUED,
        CRITICAL_WARNING_ISSUED,
        RECOVERY_ATTEMPTED,
        RECOVERY_SUCCESSFUL,
        RECOVERY_FAILED,
        ACTUAL_FAILURE_DETECTED,
        PREDICTION_VERIFIED,
        MODEL_RETRAINED
    };
    
    using EventCallback = std::function<void(FailureEvent, const std::string&, const std::string&)>;
    void register_event_callback(FailureEvent event, EventCallback callback);
    
    // Configuration and utilities
    void update_config(const EngineConfig& new_config);
    EngineConfig get_config() const { return config_; }
    
    void save_failure_database(const std::string& filename) const;
    void load_failure_database(const std::string& filename);
    
    void export_prediction_history(const std::string& filename,
                                  const std::string& format = "csv") const; // "csv", "json", "xml"
    
    // Advanced features
    struct PredictiveMaintenanceAlert {
        std::string component_name;
        double degradation_level = 0.0;       // 0-1, 1 = needs immediate replacement
        std::chrono::system_clock::time_point estimated_failure_date;
        std::vector<std::string> symptoms;
        std::vector<std::string> maintenance_actions;
        double maintenance_cost_estimate = 0.0;
        double failure_cost_estimate = 0.0;   // Cost if component actually fails
    };
    
    std::vector<PredictiveMaintenanceAlert> generate_maintenance_alerts(
        const communication::PrinterProfile& printer_profile,
        const std::vector<communication::PrinterSensorData>& sensor_history) const;
    
    // Quality assurance and validation
    struct ValidationReport {
        std::string validation_date;
        int test_cases_evaluated = 0;
        int correct_predictions = 0;
        std::vector<std::string> validation_insights;
        std::vector<std::string> model_limitations_found;
        std::vector<std::string> recommended_improvements;
        double confidence_in_predictions = 0.0;
    };
    
    ValidationReport validate_against_test_cases(const std::string& test_data_file) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    EngineConfig config_;
    
    // Integrated systems
    std::shared_ptr<communication::RealTimePrinterInterface> printer_interface_;
    std::shared_ptr<prediction::MaterialPredictor> material_predictor_;
    std::shared_ptr<ai::learning::NeuralNetworkOptimizer> neural_optimizer_;
    std::shared_ptr<ai::learning::ReinforcementOptimizer> rl_optimizer_;
    
    // Failure knowledge base
    std::unordered_map<FailureMode, FailureModeAnalysis> failure_mode_database_;
    std::vector<std::pair<FailurePrediction, bool>> prediction_history_; // prediction, was_correct
    
    // Real-time monitoring
    std::unordered_map<std::string, std::vector<communication::PrinterSensorData>> sensor_histories_;
    std::unordered_map<std::string, std::vector<FailureWarning>> active_warnings_;
    
    // Thread management
    std::vector<std::thread> monitoring_threads_;
    std::atomic<bool> shutdown_requested_{false};
    mutable std::mutex data_mutex_;
    
    // Event system
    std::unordered_map<FailureEvent, EventCallback> event_callbacks_;
    
    // Internal prediction methods
    FailurePrediction physics_based_failure_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) const;
    
    FailurePrediction ml_based_failure_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) const;
    
    FailurePrediction statistical_failure_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) const;
    
    FailurePrediction ensemble_failure_prediction(
        const std::vector<FailurePrediction>& individual_predictions) const;
    
    // Internal monitoring methods
    void real_time_monitoring_thread(const std::string& print_job_id);
    void analyze_sensor_trends(const std::string& print_job_id,
                              const std::vector<communication::PrinterSensorData>& sensor_history);
    
    FailureWarning generate_failure_warning(const std::string& print_job_id,
                                          const communication::PrinterSensorData& sensor_data,
                                          const FailurePrediction& prediction) const;
    
    // Recovery methods
    std::unordered_map<std::string, double> calculate_recovery_parameters(
        const FailureWarning& warning,
        const communication::PrinterSensorData& current_sensor_data) const;
    
    bool apply_parameter_adjustments(const std::string& print_job_id,
                                   const std::unordered_map<std::string, double>& adjustments);
    
    // Utility methods
    std::string generate_prediction_id() const;
    std::string generate_warning_id() const;
    void trigger_event(FailureEvent event, const std::string& source_id, const std::string& data);
    
    double calculate_cascading_failure_probability(FailureMode primary_failure,
                                                  FailureMode secondary_failure) const;
    
    std::vector<geometry::Region> identify_high_risk_regions(
        const geometry::TriangleMesh& mesh,
        FailureMode predicted_failure_mode) const;
};

// Utility functions for failure prediction and analysis
namespace failure_utils {
    // Failure mode utilities
    std::string failure_mode_to_string(FailureMode mode);
    FailureMode string_to_failure_mode(const std::string& mode_str);
    
    std::string failure_severity_to_string(FailureSeverity severity);
    FailureSeverity string_to_failure_severity(const std::string& severity_str);
    
    // Risk assessment utilities
    double calculate_overall_risk_score(const FailurePrediction& prediction);
    std::string classify_risk_level(double risk_score);
    
    // Sensor analysis utilities
    bool detect_anomaly_in_sensor_data(const std::vector<communication::PrinterSensorData>& history,
                                      const std::string& sensor_name,
                                      double threshold_multiplier = 2.0);
    
    std::vector<std::string> identify_degrading_sensors(
        const std::vector<communication::PrinterSensorData>& history);
    
    // Geometric analysis for failure prediction
    std::vector<geometry::Region> find_overhang_regions(const geometry::TriangleMesh& mesh,
                                                       double angle_threshold = 45.0);
    
    std::vector<geometry::Region> find_thin_wall_regions(const geometry::TriangleMesh& mesh,
                                                        double thickness_threshold = 0.8);
    
    std::vector<geometry::Region> find_bridge_regions(const geometry::TriangleMesh& mesh);
    
    // Statistical analysis utilities
    double calculate_prediction_accuracy(const std::vector<std::pair<FailurePrediction, bool>>& history);
    double calculate_false_positive_rate(const std::vector<std::pair<FailurePrediction, bool>>& history);
    double calculate_false_negative_rate(const std::vector<std::pair<FailurePrediction, bool>>& history);
    
    // Recovery optimization utilities
    std::vector<std::string> rank_recovery_strategies_by_effectiveness(
        const std::vector<FailurePrediction::PreventionStrategy>& strategies);
    
    double estimate_recovery_time(const FailurePrediction::RecoveryPlan& plan);
    double estimate_recovery_cost(const FailurePrediction::RecoveryPlan& plan);
    
    // Data preprocessing for ML models
    std::vector<double> extract_features_from_mesh(const geometry::TriangleMesh& mesh);
    std::vector<double> extract_features_from_config(const core::MakoSlicingConfig& config);
    std::vector<double> extract_features_from_sensor_data(const communication::PrinterSensorData& data);
    
    // Report generation utilities
    std::string generate_failure_report(const FailurePrediction& prediction,
                                       const std::vector<communication::PrinterSensorData>& sensor_history = {});
    
    std::string generate_recovery_report(const FailurePredictionEngine::RecoveryResult& result);
    
    std::string generate_trend_analysis_report(const FailurePredictionEngine::TrendAnalysis& analysis);
}

} // namespace reliability
} // namespace mako