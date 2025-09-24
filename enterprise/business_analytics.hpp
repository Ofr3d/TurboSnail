#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <set>
#include <mutex>
#include <atomic>
#include <thread>

namespace turbo_snail {
namespace enterprise {

/**
 * Business Intelligence and Analytics System
 * Provides comprehensive analytics, reporting, and business insights for enterprise 3D printing operations
 */
class BusinessAnalyticsSystem {
public:
    struct AnalyticsConfig {
        // Data collection
        bool enable_real_time_analytics = true;
        bool enable_historical_analysis = true;
        bool enable_predictive_analytics = true;
        std::chrono::minutes data_retention_period = std::chrono::minutes(30 * 24 * 60); // 30 days

        // Performance
        std::chrono::seconds analytics_update_interval = std::chrono::seconds(60);
        size_t max_data_points_per_metric = 10000;
        bool enable_data_compression = true;

        // Reporting
        bool enable_automated_reporting = true;
        std::chrono::hours report_generation_interval = std::chrono::hours(24);
        std::vector<std::string> report_recipients;
        std::string report_format = "pdf";

        // Machine Learning
        bool enable_ml_predictions = true;
        double confidence_threshold = 0.8;
        size_t min_training_samples = 100;

        // Integration
        bool enable_external_integration = true;
        std::string bi_tool_integration = "power_bi"; // power_bi, tableau, custom
        bool enable_webhook_notifications = true;

        // Security
        bool enable_data_anonymization = true;
        std::vector<std::string> sensitive_metrics = {"cost", "revenue", "profit"};
    };

    struct MetricData {
        std::string metric_id;
        std::string metric_name;
        std::string category;
        std::string unit;
        double value = 0.0;
        std::chrono::system_clock::time_point timestamp;
        std::map<std::string, std::string> metadata;
        std::string tenant_id;
        std::string user_id;

        // Aggregation info
        bool is_aggregated = false;
        std::chrono::minutes aggregation_period;
        size_t sample_count = 1;
    };

    struct KPI {
        enum class Type {
            EFFICIENCY,
            QUALITY,
            COST,
            THROUGHPUT,
            UTILIZATION,
            SATISFACTION,
            SUSTAINABILITY,
            INNOVATION
        };

        std::string kpi_id;
        std::string kpi_name;
        Type type;
        std::string description;
        std::string formula;
        std::string unit;

        // Targets and thresholds
        double target_value = 0.0;
        double minimum_acceptable = 0.0;
        double maximum_acceptable = 100.0;

        // Current values
        double current_value = 0.0;
        double trend = 0.0; // Positive = improving, Negative = declining
        std::chrono::system_clock::time_point last_updated;

        // Status
        enum class Status {
            EXCELLENT,
            GOOD,
            ACCEPTABLE,
            NEEDS_ATTENTION,
            CRITICAL
        };
        Status current_status = Status::ACCEPTABLE;

        // Weighting
        double weight = 1.0; // For composite scoring
        bool is_active = true;
    };

    struct AnalyticsReport {
        enum class Type {
            DAILY_SUMMARY,
            WEEKLY_ANALYSIS,
            MONTHLY_REVIEW,
            QUARTERLY_BUSINESS_REVIEW,
            CUSTOM
        };

        std::string report_id;
        Type report_type;
        std::string title;
        std::string description;
        std::chrono::system_clock::time_point report_period_start;
        std::chrono::system_clock::time_point report_period_end;
        std::chrono::system_clock::time_point generated_at;

        // Report content
        std::vector<std::string> sections;
        std::map<std::string, double> metrics;
        std::map<std::string, KPI> kpis;
        std::vector<std::string> insights;
        std::vector<std::string> recommendations;
        std::vector<std::string> alerts;

        // Metadata
        std::string tenant_id;
        std::string generated_by;
        std::string format;
        size_t page_count = 1;

        // Distribution
        std::vector<std::string> distribution_list;
        bool is_public = false;
    };

    struct PredictionModel {
        enum class Type {
            LINEAR_REGRESSION,
            TIME_SERIES,
            MACHINE_LEARNING,
            NEURAL_NETWORK,
            ENSEMBLE
        };

        std::string model_id;
        std::string model_name;
        Type model_type;
        std::string target_metric;
        std::vector<std::string> input_features;

        // Model performance
        double accuracy = 0.0;
        double precision = 0.0;
        double recall = 0.0;
        double f1_score = 0.0;
        std::chrono::system_clock::time_point trained_at;

        // Training data
        size_t training_samples = 0;
        size_t validation_samples = 0;
        std::chrono::system_clock::time_point data_period_start;
        std::chrono::system_clock::time_point data_period_end;

        // Status
        bool is_active = true;
        bool is_deployed = false;
        double confidence_threshold = 0.8;

        // Predictions
        std::map<std::chrono::system_clock::time_point, double> predictions;
        std::map<std::chrono::system_clock::time_point, double> confidence_intervals;
    };

    struct BusinessInsight {
        enum class Type {
            OPPORTUNITY,
            RISK,
            TREND,
            ANOMALY,
            OPTIMIZATION,
            COMPLIANCE,
            COST_SAVING,
            EFFICIENCY_GAIN
        };

        enum class Priority {
            LOW,
            MEDIUM,
            HIGH,
            CRITICAL
        };

        std::string insight_id;
        Type insight_type;
        Priority priority;
        std::string title;
        std::string description;
        std::string category;

        // Impact assessment
        double potential_value = 0.0; // Financial impact
        double probability = 0.0; // Likelihood of occurrence
        std::chrono::system_clock::time_point time_horizon;

        // Supporting data
        std::vector<std::string> related_metrics;
        std::vector<std::string> supporting_evidence;
        std::map<std::string, double> data_points;

        // Recommendations
        std::vector<std::string> action_items;
        std::vector<std::string> resource_requirements;
        std::string implementation_timeline;

        // Status
        std::string status; // OPEN, IN_PROGRESS, RESOLVED, DISMISSED
        std::string assigned_to;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point due_date;
        std::chrono::system_clock::time_point resolved_at;

        // Tracking
        double progress_percentage = 0.0;
        std::vector<std::string> updates;
    };

    struct Dashboard {
        std::string dashboard_id;
        std::string dashboard_name;
        std::string description;
        std::string tenant_id;

        // Layout
        int columns = 4;
        int rows = 3;
        std::string theme = "default";

        // Widgets
        std::vector<std::string> widget_ids;
        std::map<std::string, std::string> widget_configurations;

        // Access control
        std::vector<std::string> authorized_users;
        bool is_public = false;
        std::chrono::system_clock::time_point last_accessed;

        // Refresh settings
        bool auto_refresh = true;
        int refresh_interval_seconds = 60;
    };

    BusinessAnalyticsSystem(const AnalyticsConfig& config = AnalyticsConfig());
    ~BusinessAnalyticsSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Data collection
    bool record_metric(const MetricData& metric);
    bool record_metrics(const std::vector<MetricData>& metrics);
    std::vector<MetricData> get_metrics(const std::string& category = "",
                                        std::chrono::system_clock::time_point start = {},
                                        std::chrono::system_clock::time_point end = {}) const;
    std::vector<MetricData> get_metrics_by_tenant(const std::string& tenant_id,
                                                   std::chrono::system_clock::time_point start = {},
                                                   std::chrono::system_clock::time_point end = {}) const;

    // KPI management
    std::string create_kpi(const KPI& kpi);
    bool update_kpi(const std::string& kpi_id, const KPI& updates);
    bool delete_kpi(const std::string& kpi_id);
    KPI get_kpi(const std::string& kpi_id) const;
    std::vector<KPI> get_all_kpis() const;
    std::vector<KPI> get_kpis_by_type(KPI::Type type) const;
    std::vector<KPI> get_kpis_by_tenant(const std::string& tenant_id) const;

    // KPI calculation and monitoring
    bool calculate_kpi_values();
    bool calculate_kpi_value(const std::string& kpi_id);
    std::map<std::string, double> get_kpi_scores() const;
    std::vector<std::string> get_underperforming_kpis() const;
    std::vector<std::string> get_excelling_kpis() const;

    // Analytics and insights
    std::vector<BusinessInsight> generate_insights();
    std::vector<BusinessInsight> get_insights_by_type(BusinessInsight::Type type) const;
    std::vector<BusinessInsight> get_insights_by_priority(BusinessInsight::Priority priority) const;
    bool acknowledge_insight(const std::string& insight_id, const std::string& user_id);
    bool resolve_insight(const std::string& insight_id, const std::string& resolution_notes);

    // Predictive analytics
    std::string create_prediction_model(const PredictionModel& model);
    bool train_model(const std::string& model_id);
    std::map<std::chrono::system_clock::time_point, double> generate_predictions(
        const std::string& model_id,
        std::chrono::system_clock::time_point start,
        std::chrono::system_clock::time_point end);
    double get_model_accuracy(const std::string& model_id) const;
    std::vector<std::string> get_active_models() const;

    // Reporting
    std::string generate_report(AnalyticsReport::Type type,
                               std::chrono::system_clock::time_point start,
                               std::chrono::system_clock::time_point end,
                               const std::string& tenant_id = "");
    bool schedule_report(AnalyticsReport::Type type,
                        std::chrono::system_clock::time_point start,
                        std::chrono::system_clock::time_point end,
                        const std::string& schedule);
    std::vector<AnalyticsReport> get_reports(const std::string& tenant_id = "") const;
    bool export_report(const std::string& report_id, const std::string& format, const std::string& output_path);

    // Dashboard management
    std::string create_dashboard(const Dashboard& dashboard);
    bool update_dashboard(const std::string& dashboard_id, const Dashboard& updates);
    bool delete_dashboard(const std::string& dashboard_id);
    Dashboard get_dashboard(const std::string& dashboard_id) const;
    std::vector<Dashboard> get_dashboards_by_tenant(const std::string& tenant_id) const;
    std::map<std::string, double> get_dashboard_data(const std::string& dashboard_id) const;

    // Real-time analytics
    std::map<std::string, double> get_real_time_metrics() const;
    std::vector<std::string> get_trending_metrics() const;
    std::vector<std::string> get_anomalous_metrics() const;
    std::map<std::string, double> calculate_correlations(const std::string& metric_id) const;

    // Business intelligence queries
    std::map<std::string, double> get_cost_analysis(std::chrono::system_clock::time_point start,
                                                      std::chrono::system_clock::time_point end) const;
    std::map<std::string, double> get_efficiency_analysis(std::chrono::system_clock::time_point start,
                                                          std::chrono::system_clock::time_point end) const;
    std::map<std::string, double> get_utilization_analysis(std::chrono::system_clock::time_point start,
                                                           std::chrono::system_clock::time_point end) const;
    std::map<std::string, double> get_quality_analysis(std::chrono::system_clock::time_point start,
                                                       std::chrono::system_clock::time_point end) const;

    // Trend analysis
    std::map<std::chrono::system_clock::time_point, double> get_trend_data(
        const std::string& metric_id,
        std::chrono::system_clock::time_point start,
        std::chrono::system_clock::time_point end) const;
    double calculate_trend(const std::string& metric_id,
                          std::chrono::system_clock::time_point start,
                          std::chrono::system_clock::time_point end) const;
    std::vector<std::string> detect_trends(const std::string& category = "") const;

    // Anomaly detection
    std::vector<MetricData> detect_anomalies(const std::string& metric_id = "",
                                            std::chrono::system_clock::time_point start = {},
                                            std::chrono::system_clock::time_point end = {}) const;
    std::map<std::string, double> get_anomaly_scores() const;
    bool set_anomaly_threshold(const std::string& metric_id, double threshold);

    // Benchmarking
    std::map<std::string, double> get_benchmark_data(const std::string& industry_standard = "") const;
    std::map<std::string, double> compare_with_benchmarks(const std::string& tenant_id = "") const;
    std::vector<std::string> get_performance_ranking() const;

    // Forecasting
    std::map<std::chrono::system_clock::time_point, double> forecast_metric(
        const std::string& metric_id,
        std::chrono::system_clock::time_point forecast_start,
        std::chrono::system_clock::time_point forecast_end) const;
    std::map<std::string, double> forecast_resource_requirements(
        std::chrono::system_clock::time_point forecast_start,
        std::chrono::system_clock::time_point forecast_end) const;

    // Optimization recommendations
    std::vector<std::string> get_optimization_recommendations() const;
    std::map<std::string, double> calculate_optimization_potential() const;
    std::vector<std::string> prioritize_optimization_opportunities() const;

    // Configuration management
    void update_config(const AnalyticsConfig& config);
    AnalyticsConfig get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Event callbacks
    void set_metric_alert_callback(std::function<void(const MetricData&)> callback);
    void set_kpi_alert_callback(std::function<void(const KPI&)> callback);
    void set_insight_callback(std::function<void(const BusinessInsight&)> callback);
    void set_report_callback(std::function<void(const AnalyticsReport&)> callback);

    // Data management
    bool cleanup_old_data();
    bool backup_analytics_data(const std::string& backup_path);
    bool restore_analytics_data(const std::string& backup_path);
    bool export_analytics_data(const std::string& export_path, const std::string& format = "json");

    // Performance monitoring
    std::map<std::string, double> get_system_performance_metrics() const;
    std::map<std::string, size_t> get_data_processing_statistics() const;

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    AnalyticsConfig config_;
    bool initialized_ = false;

    // Data storage
    std::map<std::string, MetricData> metrics_;
    std::map<std::string, KPI> kpis_;
    std::map<std::string, BusinessInsight> insights_;
    std::map<std::string, PredictionModel> models_;
    std::map<std::string, AnalyticsReport> reports_;
    std::map<std::string, Dashboard> dashboards_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread analytics_thread_;
    std::thread insight_thread_;
    std::thread report_thread_;

    // Synchronization
    mutable std::mutex metrics_mutex_;
    mutable std::mutex kpis_mutex_;
    mutable std::mutex insights_mutex_;
    mutable std::mutex models_mutex_;
    mutable std::mutex reports_mutex_;
    mutable std::mutex dashboards_mutex_;

    // Callbacks
    std::function<void(const MetricData&)> metric_alert_callback_;
    std::function<void(const KPI&)> kpi_alert_callback_;
    std::function<void(const BusinessInsight&)> insight_callback_;
    std::function<void(const AnalyticsReport&)> report_callback_;

    // Internal helper functions
    void analytics_thread_func();
    void insight_thread_func();
    void report_thread_func();

    // Analytics processing
    void process_metrics();
    void update_kpi_values();
    void generate_insights_internal();
    void check_anomalies();

    // KPI calculation helpers
    double calculate_efficiency_kpi() const;
    double calculate_quality_kpi() const;
    double calculate_cost_kpi() const;
    double calculate_utilization_kpi() const;
    double calculate_throughput_kpi() const;

    // Insight generation helpers
    std::vector<BusinessInsight> generate_efficiency_insights() const;
    std::vector<BusinessInsight> generate_cost_insights() const;
    std::vector<BusinessInsight> generate_quality_insights() const;
    std::vector<BusinessInsight> generate_utilization_insights() const;

    // Prediction helpers
    double linear_regression_prediction(const std::vector<MetricData>& data,
                                      std::chrono::system_clock::time_point target_time) const;
    double time_series_prediction(const std::vector<MetricData>& data,
                                 std::chrono::system_clock::time_point target_time) const;

    // Anomaly detection helpers
    double calculate_z_score(double value, double mean, double std_dev) const;
    std::pair<double, double> calculate_moving_averages(const std::vector<MetricData>& data) const;

    // Utility functions
    std::string generate_metric_id() const;
    std::string generate_kpi_id() const;
    std::string generate_insight_id() const;
    std::string generate_model_id() const;
    std::string generate_report_id() const;
    std::string generate_dashboard_id() const;

    double calculate_correlation(const std::vector<MetricData>& data1,
                               const std::vector<MetricData>& data2) const;
    std::vector<MetricData> filter_metrics_by_time(const std::vector<MetricData>& metrics,
                                                    std::chrono::system_clock::time_point start,
                                                    std::chrono::system_clock::time_point end) const;

    // Validation helpers
    bool validate_metric_data(const MetricData& metric) const;
    bool validate_kpi_definition(const KPI& kpi) const;
    bool validate_model_config(const PredictionModel& model) const;
};

// Helper functions
std::string kpi_type_to_string(BusinessAnalyticsSystem::KPI::Type type);
BusinessAnalyticsSystem::KPI::Type string_to_kpi_type(const std::string& str);
std::string report_type_to_string(BusinessAnalyticsSystem::AnalyticsReport::Type type);
BusinessAnalyticsSystem::AnalyticsReport::Type string_to_report_type(const std::string& str);
std::string model_type_to_string(BusinessAnalyticsSystem::PredictionModel::Type type);
BusinessAnalyticsSystem::PredictionModel::Type string_to_model_type(const std::string& str);
std::string insight_type_to_string(BusinessAnalyticsSystem::BusinessInsight::Type type);
BusinessAnalyticsSystem::BusinessInsight::Type string_to_insight_type(const std::string& str);
std::string insight_priority_to_string(BusinessAnalyticsSystem::BusinessInsight::Priority priority);
BusinessAnalyticsSystem::BusinessInsight::Priority string_to_insight_priority(const std::string& str);
std::string kpi_status_to_string(BusinessAnalyticsSystem::KPI::Status status);
BusinessAnalyticsSystem::KPI::Status string_to_kpi_status(const std::string& str);

} // namespace enterprise
} // namespace turbo_snail