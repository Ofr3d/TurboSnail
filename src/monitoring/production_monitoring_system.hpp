#ifndef MAKO_PRODUCTION_MONITORING_SYSTEM_HPP
#define MAKO_PRODUCTION_MONITORING_SYSTEM_HPP

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <unordered_map>
#include <functional>
#include <atomic>
#include <queue>

namespace mako::monitoring {

/**
 * @brief Production-grade monitoring and analytics system
 * 
 * Features:
 * - Real-time performance profiling
 * - Quality metrics tracking
 * - User behavior analytics
 * - Failure pattern detection
 * - Automatic optimization suggestions
 * - Health monitoring and alerting
 * - Resource usage tracking
 * - Predictive maintenance indicators
 */
class ProductionMonitoringSystem {
public:
    enum class MetricType {
        COUNTER,        // Incrementing count (e.g., prints completed)
        GAUGE,          // Point-in-time value (e.g., memory usage)
        HISTOGRAM,      // Distribution of values (e.g., processing times)
        RATE,           // Events per unit time (e.g., failures per hour)
        PERCENTAGE,     // Ratio expressed as percentage
        DURATION        // Time-based measurements
    };

    enum class AlertSeverity {
        INFO,           // Informational message
        WARNING,        // Warning condition
        ERROR,          // Error condition requiring attention
        CRITICAL        // Critical condition requiring immediate action
    };

    struct Metric {
        std::string metric_id;
        std::string metric_name;
        std::string description;
        MetricType type;
        std::string units;
        
        // Current state
        double current_value = 0;
        std::chrono::system_clock::time_point last_updated;
        
        // Historical data (ring buffer)
        std::vector<std::pair<std::chrono::system_clock::time_point, double>> history;
        size_t max_history_size = 10000;
        
        // Statistics
        double min_value = std::numeric_limits<double>::max();
        double max_value = std::numeric_limits<double>::lowest();
        double sum_value = 0;
        size_t sample_count = 0;
        double average_value = 0;
        double std_deviation = 0;
        
        // Thresholds and alerting
        double warning_threshold = 0;
        double error_threshold = 0;
        double critical_threshold = 0;
        bool alerting_enabled = false;
        std::function<void(double, AlertSeverity)> alert_callback;
        
        // Aggregation settings
        std::chrono::seconds aggregation_window{60}; // How to group data points
        std::string aggregation_method = "average";  // "sum", "average", "max", "min", "count"
    };

    struct PerformanceProfile {
        std::string operation_name;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        std::chrono::milliseconds duration{0};
        
        // Resource usage during operation
        size_t peak_memory_mb = 0;
        size_t average_memory_mb = 0;
        double peak_cpu_percent = 0;
        double average_cpu_percent = 0;
        size_t disk_reads_bytes = 0;
        size_t disk_writes_bytes = 0;
        size_t network_bytes = 0;
        
        // Operation-specific metrics
        std::unordered_map<std::string, double> custom_metrics;
        
        // Context information
        std::string input_file_path;
        size_t input_file_size_bytes = 0;
        std::string output_file_path;
        size_t output_file_size_bytes = 0;
        std::unordered_map<std::string, std::string> operation_parameters;
        
        // Quality indicators
        double operation_success_score = 1.0; // 0-1, how successful was the operation
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        bool operation_completed = false;
    };

    struct QualityMetrics {
        std::chrono::system_clock::time_point measurement_time;
        std::string model_id;
        std::string operation_type; // "slice", "path_optimize", etc.
        
        // Dimensional accuracy metrics
        double xy_dimensional_accuracy = 0;     // How close to target dimensions
        double z_dimensional_accuracy = 0;      // Layer height accuracy
        double feature_accuracy_score = 0;      // Small feature reproduction
        
        // Surface quality metrics
        double surface_smoothness_score = 0;    // Surface finish quality
        double layer_adhesion_score = 0;        // Inter-layer bonding
        double seam_quality_score = 0;          // Seam placement and hiding
        
        // Efficiency metrics
        double material_usage_efficiency = 0;   // Waste minimization
        double print_time_efficiency = 0;       // Speed vs quality balance
        double support_efficiency = 0;          // Support material optimization
        double infill_efficiency = 0;           // Infill pattern effectiveness
        
        // Toolpath quality
        double path_smoothness_score = 0;       // Toolpath continuity
        double retraction_optimization = 0;     // Stringing prevention
        double travel_optimization = 0;         // Non-printing move efficiency
        
        // Overall scores
        double overall_quality_score = 0;       // Weighted average of all metrics
        double user_satisfaction_estimate = 0;  // Predicted user satisfaction
        
        std::vector<std::string> quality_issues; // Specific problems identified
        std::vector<std::string> improvement_suggestions; // Recommended improvements
    };

    struct UserBehaviorAnalytics {
        std::string user_id; // Anonymous user identifier
        std::chrono::system_clock::time_point session_start;
        std::chrono::system_clock::time_point session_end;
        
        // Usage patterns
        std::vector<std::string> operations_performed;
        std::vector<std::chrono::milliseconds> operation_durations;
        std::unordered_map<std::string, int> feature_usage_counts;
        std::vector<std::string> settings_changed;
        
        // File and model statistics
        size_t models_processed = 0;
        size_t total_triangles_processed = 0;
        std::vector<std::string> file_formats_used;
        std::vector<size_t> model_complexities; // Triangle counts
        
        // Error and issue patterns
        std::vector<std::string> errors_encountered;
        std::vector<std::string> warnings_encountered;
        int help_requests_count = 0;
        std::vector<std::string> help_topics_accessed;
        
        // Performance impact on user
        std::chrono::milliseconds total_waiting_time{0}; // Time spent waiting for operations
        int operations_canceled = 0;                      // User-canceled operations
        int retry_attempts = 0;                          // Operations retried
        
        // Preferences and patterns
        std::unordered_map<std::string, std::string> preferred_settings;
        std::vector<std::string> most_used_features;
        std::string usage_pattern; // "casual", "professional", "production", etc.
    };

    struct SystemHealth {
        std::chrono::system_clock::time_point health_check_time;
        
        // Overall health scores (0-1, 1 = perfect health)
        double overall_health_score = 1.0;
        double performance_health = 1.0;
        double reliability_health = 1.0;
        double resource_health = 1.0;
        double quality_health = 1.0;
        
        // System resource status
        double cpu_usage_percent = 0;
        size_t memory_usage_mb = 0;
        size_t memory_available_mb = 0;
        double disk_usage_percent = 0;
        size_t disk_available_gb = 0;
        double gpu_usage_percent = 0; // If applicable
        
        // Performance indicators
        double average_processing_speed = 0;     // Triangles per second
        double cache_hit_rate = 0;               // Percentage of cache hits
        double error_rate = 0;                   // Errors per operation
        double success_rate = 0;                 // Successful operations percentage
        
        // Stability indicators
        std::chrono::milliseconds uptime{0};     // Time since last restart
        int crashes_in_last_24h = 0;            // Crash count
        int memory_leaks_detected = 0;          // Active memory leaks
        double average_memory_growth_mb_h = 0;   // Memory growth rate
        
        // Quality indicators
        double average_output_quality = 0;       // Recent output quality
        double user_satisfaction_score = 0;      // Estimated user satisfaction
        int quality_issues_reported = 0;        // Recent quality problems
        
        // Predictive maintenance indicators
        std::vector<std::string> potential_issues; // Predicted problems
        std::vector<std::string> maintenance_recommendations; // Suggested actions
        int days_until_next_maintenance = 0;    // Recommended maintenance schedule
        
        // Alert summary
        int active_alerts_count = 0;
        int critical_alerts_count = 0;
        std::vector<std::string> recent_alerts;
    };

    static ProductionMonitoringSystem& instance();

    // Metric management
    void register_metric(const Metric& metric);
    void update_metric(const std::string& metric_id, double value);
    void increment_metric(const std::string& metric_id, double increment = 1.0);
    void set_metric_threshold(const std::string& metric_id, AlertSeverity severity, double threshold);
    Metric get_metric(const std::string& metric_id) const;
    std::vector<Metric> get_all_metrics() const;

    // Performance profiling
    void start_performance_profile(const std::string& operation_name, const std::string& profile_id = "");
    void end_performance_profile(const std::string& profile_id);
    void add_profile_metric(const std::string& profile_id, const std::string& metric_name, double value);
    PerformanceProfile get_performance_profile(const std::string& profile_id) const;
    std::vector<PerformanceProfile> get_recent_profiles(std::chrono::minutes time_window = std::chrono::minutes{60}) const;

    // Quality tracking
    void record_quality_metrics(const QualityMetrics& metrics);
    std::vector<QualityMetrics> get_quality_history(std::chrono::hours time_window = std::chrono::hours{24}) const;
    double get_average_quality_score(std::chrono::hours time_window = std::chrono::hours{24}) const;
    std::vector<std::string> identify_quality_trends() const;

    // User behavior analytics
    void start_user_session(const std::string& user_id = "");
    void end_user_session(const std::string& user_id = "");
    void record_user_action(const std::string& action, const std::unordered_map<std::string, std::string>& context = {});
    void record_user_error(const std::string& error_type, const std::string& error_details = "");
    UserBehaviorAnalytics get_user_analytics(const std::string& user_id = "") const;
    std::vector<UserBehaviorAnalytics> get_aggregated_user_analytics(std::chrono::days time_window = std::chrono::days{7}) const;

    // Failure pattern detection
    struct FailurePattern {
        std::string pattern_id;
        std::string pattern_description;
        std::vector<std::string> failure_indicators; // Metrics or conditions
        double pattern_confidence = 0;               // 0-1, confidence in detection
        int occurrences_detected = 0;               // How many times detected
        std::chrono::system_clock::time_point first_occurrence;
        std::chrono::system_clock::time_point last_occurrence;
        std::vector<std::string> suggested_mitigations; // How to fix/prevent
        bool pattern_active = false;                 // Currently occurring
    };

    void register_failure_pattern(const FailurePattern& pattern);
    std::vector<FailurePattern> detect_active_failure_patterns() const;
    std::vector<FailurePattern> get_failure_pattern_history() const;
    void update_failure_pattern_status(const std::string& pattern_id, bool active);

    // System health monitoring
    SystemHealth get_current_system_health() const;
    void perform_health_check();
    void set_health_check_interval(std::chrono::minutes interval);
    std::vector<SystemHealth> get_health_history(std::chrono::hours time_window = std::chrono::hours{24}) const;

    // Alerting system
    struct Alert {
        std::string alert_id;
        std::string alert_message;
        AlertSeverity severity;
        std::chrono::system_clock::time_point alert_time;
        std::string source_metric_id;
        double trigger_value = 0;
        double threshold_value = 0;
        bool alert_acknowledged = false;
        std::chrono::system_clock::time_point acknowledged_time;
        std::string acknowledged_by;
        std::string resolution_notes;
        bool alert_resolved = false;
        std::chrono::system_clock::time_point resolved_time;
    };

    void register_alert_handler(std::function<void(const Alert&)> handler);
    std::vector<Alert> get_active_alerts() const;
    std::vector<Alert> get_alert_history(std::chrono::hours time_window = std::chrono::hours{24}) const;
    void acknowledge_alert(const std::string& alert_id, const std::string& acknowledged_by = "");
    void resolve_alert(const std::string& alert_id, const std::string& resolution_notes = "");

    // Optimization suggestions
    struct OptimizationSuggestion {
        std::string suggestion_id;
        std::string suggestion_title;
        std::string suggestion_description;
        std::string category; // "performance", "quality", "resource_usage", etc.
        double potential_improvement = 0;     // Expected improvement (metric-specific units)
        double implementation_effort = 0;     // 0-1, effort required to implement
        double confidence = 0;                // 0-1, confidence in suggestion
        
        std::vector<std::string> implementation_steps;
        std::vector<std::string> metrics_to_monitor;
        std::chrono::system_clock::time_point suggestion_time;
        bool suggestion_implemented = false;
        std::string implementation_notes;
    };

    std::vector<OptimizationSuggestion> get_optimization_suggestions() const;
    void mark_suggestion_implemented(const std::string& suggestion_id, const std::string& notes = "");
    void evaluate_suggestion_effectiveness(const std::string& suggestion_id, double actual_improvement);

    // Data export and reporting
    void export_metrics_data(const std::string& file_path, std::chrono::hours time_window = std::chrono::hours{24}) const;
    void export_performance_report(const std::string& file_path, std::chrono::hours time_window = std::chrono::hours{24}) const;
    void export_quality_report(const std::string& file_path, std::chrono::hours time_window = std::chrono::hours{24}) const;
    void export_user_analytics_report(const std::string& file_path, std::chrono::days time_window = std::chrono::days{7}) const;
    void export_health_report(const std::string& file_path) const;

    // Real-time monitoring dashboard data
    struct DashboardData {
        SystemHealth current_health;
        std::vector<Metric> key_metrics;
        std::vector<Alert> recent_alerts;
        std::vector<PerformanceProfile> recent_operations;
        std::vector<OptimizationSuggestion> priority_suggestions;
        std::unordered_map<std::string, double> trend_indicators; // Metric trends
    };

    DashboardData get_dashboard_data() const;
    void register_dashboard_update_callback(std::function<void(const DashboardData&)> callback);

    // Configuration and settings
    void set_metric_retention_period(std::chrono::days retention_period);
    void set_performance_profile_retention_limit(size_t max_profiles);
    void set_quality_metrics_retention_limit(size_t max_metrics);
    void enable_real_time_monitoring(bool enabled);
    void set_monitoring_precision_level(int level); // 1-5, higher = more detailed
    void enable_predictive_analytics(bool enabled);

    // Data persistence
    void save_monitoring_data(const std::string& file_path) const;
    void load_monitoring_data(const std::string& file_path);
    void enable_auto_save(bool enabled, std::chrono::minutes save_interval = std::chrono::minutes{10});
    void compress_old_data(std::chrono::days age_threshold = std::chrono::days{30});

    // Integration with external systems
    void configure_external_logging(const std::string& log_server_url, const std::string& api_key = "");
    void configure_metrics_export(const std::string& metrics_server_url, std::chrono::minutes export_interval = std::chrono::minutes{5});
    void enable_cloud_analytics(bool enabled, const std::string& cloud_config_path = "");

    // Advanced analytics
    struct TrendAnalysis {
        std::string metric_id;
        std::string trend_direction; // "increasing", "decreasing", "stable", "volatile"
        double trend_strength = 0;   // 0-1, how strong the trend is
        double trend_significance = 0; // Statistical significance
        std::vector<double> future_predictions; // Predicted values
        std::chrono::system_clock::time_point analysis_time;
        std::string trend_interpretation; // Human-readable description
    };

    std::vector<TrendAnalysis> analyze_metric_trends(std::chrono::hours analysis_window = std::chrono::hours{168}) const; // Default 1 week
    TrendAnalysis analyze_specific_metric_trend(const std::string& metric_id, std::chrono::hours analysis_window = std::chrono::hours{168}) const;
    std::vector<std::string> predict_future_issues(std::chrono::hours prediction_horizon = std::chrono::hours{24}) const;

private:
    ProductionMonitoringSystem() = default;
    ~ProductionMonitoringSystem() = default;
    ProductionMonitoringSystem(const ProductionMonitoringSystem&) = delete;
    ProductionMonitoringSystem& operator=(const ProductionMonitoringSystem&) = delete;

    // Internal metric management
    void update_metric_statistics(Metric& metric, double new_value);
    void check_metric_thresholds(const Metric& metric, double value);
    void trigger_alert(const std::string& metric_id, AlertSeverity severity, double value, double threshold);
    
    // Performance monitoring internals
    void collect_resource_usage_data(PerformanceProfile& profile);
    void analyze_performance_trends();
    
    // Quality analysis internals
    void analyze_quality_correlations();
    void update_quality_predictions();
    
    // Health monitoring internals
    void update_system_health();
    void detect_anomalies();
    void generate_optimization_suggestions();
    
    // Data management
    void cleanup_old_data();
    void compress_historical_data();
    
    // Internal state
    std::unordered_map<std::string, Metric> metrics_;
    std::unordered_map<std::string, PerformanceProfile> active_profiles_;
    std::vector<PerformanceProfile> performance_history_;
    std::vector<QualityMetrics> quality_history_;
    std::vector<UserBehaviorAnalytics> user_analytics_history_;
    std::vector<FailurePattern> failure_patterns_;
    std::vector<SystemHealth> health_history_;
    std::vector<Alert> alert_history_;
    std::vector<OptimizationSuggestion> optimization_suggestions_;
    
    // Configuration
    std::chrono::days metric_retention_period_{365};
    size_t max_performance_profiles_{10000};
    size_t max_quality_metrics_{10000};
    bool real_time_monitoring_enabled_ = true;
    int monitoring_precision_level_ = 3;
    bool predictive_analytics_enabled_ = true;
    std::chrono::minutes health_check_interval_{5};
    bool auto_save_enabled_ = true;
    std::chrono::minutes auto_save_interval_{10};
    
    // Callbacks and handlers
    std::vector<std::function<void(const Alert&)>> alert_handlers_;
    std::vector<std::function<void(const DashboardData&)>> dashboard_callbacks_;
    
    // Threading and synchronization
    std::atomic<bool> monitoring_active_{true};
    mutable std::mutex metrics_mutex_;
    mutable std::mutex profiles_mutex_;
    mutable std::mutex quality_mutex_;
    mutable std::mutex alerts_mutex_;
};

// Convenience macros for monitoring
#define MAKO_MONITOR_OPERATION_START(op_name) \
    mako::monitoring::ProductionMonitoringSystem::instance().start_performance_profile(op_name, __FUNCTION__)

#define MAKO_MONITOR_OPERATION_END() \
    mako::monitoring::ProductionMonitoringSystem::instance().end_performance_profile(__FUNCTION__)

#define MAKO_RECORD_METRIC(metric_id, value) \
    mako::monitoring::ProductionMonitoringSystem::instance().update_metric(metric_id, value)

#define MAKO_INCREMENT_COUNTER(counter_id) \
    mako::monitoring::ProductionMonitoringSystem::instance().increment_metric(counter_id)

#define MAKO_RECORD_USER_ACTION(action) \
    mako::monitoring::ProductionMonitoringSystem::instance().record_user_action(action)

} // namespace mako::monitoring

#endif // MAKO_PRODUCTION_MONITORING_SYSTEM_HPP