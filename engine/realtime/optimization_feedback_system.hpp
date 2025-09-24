/**
 * @file optimization_feedback_system.hpp
 * @brief Real-time optimization feedback system for TurboSnail
 *
 * This module provides real-time feedback and optimization during printing:
 * - Live quality monitoring and adjustment
 * - Predictive optimization based on print progress
 * - Real-time error detection and correction
 * - Dynamic parameter adjustment
 * - Performance analytics and insights
 */

#pragma once

#include "../ai/orientation_optimizer.hpp"
#include "../multimat/multi_material_system.hpp"
#include "../calibration/calibration_integration.hpp"
#include "../surface/surface_optimizer.hpp"
#include "../infill/specialized_infill_patterns.hpp"
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace turbo_snail {
namespace realtime {

/**
 * @brief Feedback system modes
 */
enum class FeedbackMode {
    PASSIVE_MONITORING,      // Monitor without intervention
    SUGGESTIVE_ADJUSTMENT,   // Suggest adjustments to user
    AUTOMATIC_CORRECTION,    // Automatically correct issues
    PREDICTIVE_OPTIMIZATION // Predictive optimization
};

/**
 * @brief Optimization priority levels
 */
enum class OptimizationPriority {
    LOW,                    // Low priority optimizations
    MEDIUM,                 // Medium priority optimizations
    HIGH,                   // High priority optimizations
    CRITICAL                // Critical optimizations
};

/**
 * @brief Real-time feedback types
 */
enum class FeedbackType {
    QUALITY_METRIC,         // Quality metric updates
    PERFORMANCE_ALERT,       // Performance alerts
    OPTIMIZATION_SUGGESTION, // Optimization suggestions
    ERROR_DETECTION,        // Error detection
    PARAMETER_ADJUSTMENT,   // Parameter adjustment
    PREDICTION_UPDATE       // Prediction updates
};

/**
 * @brief Feedback system configuration
 */
struct FeedbackSystemConfig {
    // System settings
    FeedbackMode mode = FeedbackMode::SUGGESTIVE_ADJUSTMENT;
    bool enable_real_time_optimization = true;
    bool enable_predictive_analysis = true;
    bool enable_automatic_correction = false;
    double update_frequency_hz = 10.0;        // Update frequency in Hz

    // Quality monitoring settings
    bool enable_quality_monitoring = true;
    double quality_sampling_rate = 1.0;       // Quality sampling rate (Hz)
    double quality_threshold = 0.8;            // Quality threshold (0.0-1.0)
    bool enable_quality_trend_analysis = true;

    // Performance monitoring settings
    bool enable_performance_monitoring = true;
    double performance_window_seconds = 60.0;  // Performance analysis window
    bool enable_anomaly_detection = true;
    double anomaly_threshold = 2.0;            // Anomaly detection threshold

    // Optimization settings
    bool enable_adaptive_optimization = true;
    double optimization_aggressiveness = 0.5;   // Optimization aggressiveness (0.0-1.0)
    bool enable_constraint_validation = true;
    bool enable_safety_limits = true;

    // Feedback settings
    bool enable_visual_feedback = true;
    bool enable_audio_feedback = false;
    bool enable_notification_system = true;
    bool enable_detailed_logging = true;

    // Integration settings
    bool integrate_with_printer = true;
    bool integrate_with_gui = true;
    bool enable_cloud_sync = false;
    bool enable_remote_monitoring = false;

    FeedbackSystemConfig() = default;
};

/**
 * @brief Real-time optimization feedback data
 */
struct OptimizationFeedback {
    std::string feedback_id;                    // Unique feedback identifier
    FeedbackType feedback_type;                 // Type of feedback
    std::chrono::system_clock::time_point timestamp; // Feedback timestamp
    std::string source_system;                  // Source system/component

    // Feedback content
    std::string message;                        // Human-readable message
    std::map<std::string, double> metrics;    // Associated metrics
    std::vector<std::string> suggestions;      // Optimization suggestions
    std::vector<std::string> warnings;        // Associated warnings

    // Priority and severity
    OptimizationPriority priority;              // Optimization priority
    double urgency_score;                       // Urgency score (0.0-1.0)
    double confidence_score;                    // Confidence in feedback (0.0-1.0)

    // Action information
    bool requires_action;                       // Requires user/automatic action
    std::string recommended_action;             // Recommended action
    std::map<std::string, double> action_parameters; // Action parameters
    double estimated_impact;                   // Estimated impact of action

    // Context information
    std::string print_job_id;                  // Associated print job
    double print_progress_percentage;           // Print progress percentage
    std::string current_layer;                  // Current layer information
    std::string current_material;               // Current material

    OptimizationFeedback() : feedback_type(FeedbackType::QUALITY_METRIC),
                              priority(OptimizationPriority::MEDIUM), urgency_score(0.0),
                              confidence_score(0.0), requires_action(false), estimated_impact(0.0),
                              print_progress_percentage(0.0) {}
};

/**
 * @brief Real-time optimization state
 */
struct OptimizationState {
    std::string job_id;                          // Current job identifier
    std::chrono::system_clock::time_point start_time; // Job start time
    double progress_percentage;                 // Current progress percentage
    bool is_active;                             // Is optimization active
    bool is_paused;                             // Is optimization paused

    // Quality metrics
    double current_quality_score;               // Current quality score
    std::vector<double> quality_history;        // Quality score history
    double quality_trend;                       // Quality trend (-1.0 to 1.0)
    std::vector<std::string> quality_issues;    // Quality issues detected

    // Performance metrics
    double current_performance_score;           // Current performance score
    double print_speed_efficiency;              // Print speed efficiency
    double material_usage_efficiency;            // Material usage efficiency
    double time_estimate_accuracy;              // Time estimate accuracy

    // Optimization status
    int optimizations_performed;               // Number of optimizations performed
    double total_improvement_achieved;         // Total improvement achieved
    std::vector<OptimizationFeedback> recent_feedback; // Recent feedback
    std::map<std::string, double> active_adjustments; // Active parameter adjustments

    // System health
    double system_health_score;                 // System health score
    std::vector<std::string> system_alerts;    // System alerts
    bool requires_maintenance;                  // Requires maintenance flag

    OptimizationState() : progress_percentage(0.0), is_active(false), is_paused(false),
                          current_quality_score(0.0), quality_trend(0.0),
                          current_performance_score(0.0), print_speed_efficiency(0.0),
                          material_usage_efficiency(0.0), time_estimate_accuracy(0.0),
                          optimizations_performed(0), total_improvement_achieved(0.0),
                          system_health_score(0.0), requires_maintenance(false) {}
};

/**
 * @brief Real-time optimization feedback system
 */
class OptimizationFeedbackSystem {
public:
    explicit OptimizationFeedbackSystem(const FeedbackSystemConfig& config = FeedbackSystemConfig());
    ~OptimizationFeedbackSystem();

    // System lifecycle
    bool initialize();
    bool shutdown();
    bool is_initialized() const;
    bool is_ready() const;

    // Job management
    bool start_job_optimization(const std::string& job_id, const std::string& config_file);
    bool stop_job_optimization(const std::string& job_id);
    bool pause_job_optimization(const std::string& job_id);
    bool resume_job_optimization(const std::string& job_id);
    bool is_job_active(const std::string& job_id) const;

    // Real-time monitoring
    void start_real_time_monitoring();
    void stop_real_time_monitoring();
    bool is_monitoring_active() const;
    OptimizationState get_current_optimization_state(const std::string& job_id) const;

    // Feedback processing
    void process_sensor_data(const std::string& job_id, const std::map<std::string, double>& sensor_data);
    void process_quality_metrics(const std::string& job_id, const std::map<std::string, double>& quality_metrics);
    void process_performance_data(const std::string& job_id, const std::map<std::string, double>& performance_data);

    // Optimization engine
    std::vector<OptimizationFeedback> generate_optimization_feedback(const std::string& job_id);
    OptimizationFeedback get_highest_priority_feedback(const std::string& job_id);
    std::vector<OptimizationFeedback> get_feedback_by_type(const std::string& job_id, FeedbackType type);

    // Predictive optimization
    std::vector<OptimizationFeedback> predict_future_issues(const std::string& job_id, double lookahead_seconds = 300.0);
    double predict_quality_at_completion(const std::string& job_id);
    std::vector<std::string> predict_required_interventions(const std::string& job_id);

    // Automatic correction
    bool apply_automatic_correction(const std::string& job_id, const OptimizationFeedback& feedback);
    bool rollback_correction(const std::string& job_id, const std::string& correction_id);
    std::vector<std::string> get_active_corrections(const std::string& job_id) const;

    // Parameter adjustment
    bool adjust_print_parameter(const std::string& job_id, const std::string& parameter, double new_value);
    bool adjust_print_parameters(const std::string& job_id, const std::map<std::string, double>& parameters);
    std::map<std::string, double> get_current_parameters(const std::string& job_id) const;

    // Analytics and reporting
    std::map<std::string, double> generate_performance_report(const std::string& job_id);
    std::vector<std::string> generate_optimization_insights(const std::string& job_id);
    double calculate_roi_of_optimizations(const std::string& job_id);

    // Configuration management
    void set_config(const FeedbackSystemConfig& config);
    const FeedbackSystemConfig& get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Callbacks and notifications
    void set_feedback_callback(std::function<void(const OptimizationFeedback&)> callback);
    void set_state_callback(std::function<void(const OptimizationState&)> callback);
    void set_alert_callback(std::function<void(const std::string&)> callback);

    // Integration with other systems
    void set_orientation_optimizer(std::shared_ptr<ai::OrientationOptimizer> optimizer);
    void set_multi_material_system(std::shared_ptr<multimat::MultiMaterialSystem> mm_system);
    void set_calibration_system(std::shared_ptr<calibration::CalibrationIntegration> cal_system);
    void set_surface_optimizer(std::shared_ptr<surface::SurfaceOptimizer> surf_optimizer);

    // Diagnostics and testing
    bool run_diagnostics();
    std::vector<std::string> get_diagnostics_report() const;
    double get_system_health_score() const;
    bool test_feedback_loop(const std::string& test_job_id);

private:
    // Core feedback algorithms
    OptimizationFeedback analyze_quality_trends(const std::string& job_id);
    OptimizationFeedback detect_performance_anomalies(const std::string& job_id);
    OptimizationFeedback generate_parameter_optimization(const std::string& job_id);
    OptimizationFeedback predict_quality_issues(const std::string& job_id);

    // Real-time analysis
    double calculate_quality_score(const std::map<std::string, double>& metrics);
    double calculate_performance_score(const std::map<std::string, double>& metrics);
    std::vector<double> detect_anomalies(const std::vector<double>& data_series, double threshold);
    double calculate_trend(const std::vector<double>& data_series);

    // Predictive algorithms
    std::vector<double> forecast_quality_trajectory(const std::string& job_id, double forecast_seconds);
    double predict_parameter_optimal_value(const std::string& job_id, const std::string& parameter);
    std::vector<std::string> identify_risk_factors(const std::string& job_id);

    // Optimization strategies
    std::map<std::string, double> optimize_for_quality(const std::string& job_id);
    std::map<std::string, double> optimize_for_speed(const std::string& job_id);
    std::map<std::string, double> optimize_for_material_efficiency(const std::string& job_id);
    std::map<std::string, double> optimize_multi_objective(const std::string& job_id);

    // Correction and adjustment
    bool validate_parameter_adjustment(const std::string& parameter, double value);
    bool apply_safety_limits(std::map<std::string, double>& parameters);
    void log_correction_action(const std::string& job_id, const std::string& action, double impact);

    // Background processing
    void start_background_tasks();
    void stop_background_tasks();
    void monitoring_worker();
    void analysis_worker();
    void prediction_worker();

    // Job state management
    void update_job_state(const std::string& job_id, const std::map<std::string, double>& new_data);
    OptimizationState get_job_state(const std::string& job_id) const;
    void create_job_state(const std::string& job_id);
    void remove_job_state(const std::string& job_id);

    // Feedback generation and distribution
    void generate_and_distribute_feedback(const std::string& job_id);
    void notify_feedback(const OptimizationFeedback& feedback);
    void notify_state_change(const OptimizationState& state);
    void notify_alert(const std::string& alert);

    // Data persistence
    bool save_job_data(const std::string& job_id, const std::string& filepath) const;
    bool load_job_data(const std::string& filepath, std::string& job_id) const;
    void cleanup_old_job_data();

    // Member variables
    FeedbackSystemConfig config_;
    std::shared_ptr<ai::OrientationOptimizer> orientation_optimizer_;
    std::shared_ptr<multimat::MultiMaterialSystem> multi_material_system_;
    std::shared_ptr<calibration::CalibrationIntegration> calibration_system_;
    std::shared_ptr<surface::SurfaceOptimizer> surface_optimizer_;

    // Job management
    std::map<std::string, OptimizationState> job_states_;
    std::map<std::string, std::vector<OptimizationFeedback>> job_feedback_;
    std::map<std::string, std::map<std::string, double>> job_parameters_;
    std::string current_job_id_;

    // System state
    bool initialized_;
    bool ready_;
    bool monitoring_active_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread monitoring_thread_;
    std::thread analysis_thread_;
    std::thread prediction_thread_;

    // Callbacks
    std::function<void(const OptimizationFeedback&)> feedback_callback_;
    std::function<void(const OptimizationState&)> state_callback_;
    std::function<void(const std::string&)> alert_callback_;

    // Data buffers and caches
    std::map<std::string, std::vector<std::map<std::string, double>>> sensor_data_buffers_;
    std::map<std::string, std::vector<double>> quality_history_buffers_;
    std::map<std::string, std::chrono::system_clock::time_point> last_update_times_;

    // Analytics and statistics
    mutable struct {
        size_t total_jobs_processed = 0;
        size_t total_feedback_generated = 0;
        size_t total_optimizations_applied = 0;
        double average_quality_improvement = 0.0;
        double average_performance_improvement = 0.0;
        std::map<std::string, size_t> feedback_type_counts;
        std::map<std::string, double> parameter_adjustment_stats;
    } stats_;

    // Thread safety
    mutable std::mutex state_mutex_;
    mutable std::mutex feedback_mutex_;
    mutable std::mutex config_mutex_;
    std::condition_variable data_condition_;
};

// Factory functions for common configurations
FeedbackSystemConfig create_monitoring_config();
FeedbackSystemConfig create_optimization_config();
FeedbackSystemConfig create_predictive_config();
FeedbackSystemConfig create_automatic_config();

// Utility functions
std::string format_feedback_message(const OptimizationFeedback& feedback);
OptimizationPriority calculate_feedback_priority(const OptimizationFeedback& feedback);
double calculate_feedback_confidence(const OptimizationFeedback& feedback);
std::vector<std::string> generate_action_recommendations(const OptimizationFeedback& feedback);

} // namespace realtime
} // namespace turbo_snail