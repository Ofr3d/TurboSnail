/**
 * @file comprehensive_test_reporting.hpp
 * @brief Comprehensive test reporting and analytics system for TurboSnail
 *
 * This module provides advanced test reporting with:
 * - Multi-format report generation (HTML, JSON, XML, CSV)
 * - Interactive dashboards and visualizations
 * - Test trend analysis and forecasting
 * - Performance analytics and insights
 * - Quality metrics tracking
 * - Executive summary generation
 * - Real-time reporting capabilities
 * - Integration with external analytics platforms
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <numeric>

#include "testing_framework.hpp"
#include "automated_performance_benchmarks.hpp"
#include "regression_detection_framework.hpp"
#include "continuous_testing_pipeline.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Report formats
 */
enum class ReportFormat {
    HTML,                    // Interactive HTML report with visualizations
    JSON,                    // Machine-readable JSON format
    XML,                     // XML format for CI/CD integration
    CSV,                     // CSV format for spreadsheet analysis
    PDF,                     // PDF report for documentation
    MARKDOWN,                // Markdown format for documentation
    EXECUTIVE_SUMMARY,       // Executive summary format
    DASHBOARD_DATA           // Raw data for dashboard integration
};

/**
 * @brief Report types
 */
enum class ReportType {
    UNIT_TEST_REPORT,         // Unit test execution report
    INTEGRATION_TEST_REPORT,  // Integration test report
    PERFORMANCE_REPORT,       // Performance benchmark report
    REGRESSION_REPORT,        // Regression detection report
    QUALITY_REPORT,          // Quality metrics report
    TREND_ANALYSIS_REPORT,   // Trend analysis report
    EXECUTIVE_REPORT,        // Executive summary report
    COMPREHENSIVE_REPORT,    // Complete comprehensive report
    REAL_TIME_REPORT         // Real-time streaming report
};

/**
 * @brief Analytics categories
 */
enum class AnalyticsCategory {
    PERFORMANCE_ANALYTICS,    // Performance metrics and trends
    QUALITY_ANALYTICS,        // Quality metrics and compliance
    RELIABILITY_ANALYTICS,    // Reliability and stability metrics
    EFFICIENCY_ANALYTICS,     // Efficiency and optimization metrics
    COVERAGE_ANALYTICS,       // Test coverage analysis
    TREND_ANALYTICS,         // Trend and forecast analysis
    COMPARATIVE_ANALYTICS,    // Comparative analysis across versions
    PREDICTIVE_ANALYTICS     // Predictive analytics and forecasting
};

/**
 * @brief Visualization types
 */
enum class VisualizationType {
    LINE_CHART,              // Line chart for trends
    BAR_CHART,               // Bar chart for comparisons
    PIE_CHART,               // Pie chart for distributions
    SCATTER_PLOT,            // Scatter plot for correlations
    HEAT_MAP,                // Heat map for matrices
    HISTOGRAM,               // Histogram for distributions
    GAUGE_CHART,             // Gauge chart for metrics
    TREND_CHART,             // Trend chart with forecasting
    COMPARISON_CHART,        // Side-by-side comparison chart
    DASHBOARD_VIEW           // Complete dashboard view
};

/**
 * @brief Report generation configuration
 */
struct ReportGenerationConfig {
    ReportFormat format;
    ReportType type;
    std::string output_directory;
    std::string report_title;
    std::string report_subtitle;
    bool include_executive_summary;
    bool include_detailed_metrics;
    bool include_visualizations;
    bool include_raw_data;
    bool include_recommendations;
    bool include_trend_analysis;
    bool include_comparative_analysis;

    // Target audience
    bool for_executive_audience;
    bool for_development_team;
    bool for_quality_assurance;
    bool for_operations_team;

    // Distribution
    bool save_to_file;
    bool send_via_email;
    bool publish_to_dashboard;
    std::vector<std::string> distribution_list;

    // Advanced options
    std::string custom_stylesheet;
    std::string custom_logo_url;
    std::unordered_map<std::string, std::string> custom_parameters;

    ReportGenerationConfig() : format(ReportFormat::HTML),
                               type(ReportType::COMPREHENSIVE_REPORT),
                               output_directory("test_reports"),
                               include_executive_summary(true),
                               include_detailed_metrics(true),
                               include_visualizations(true),
                               include_raw_data(false),
                               include_recommendations(true),
                               include_trend_analysis(true),
                               include_comparative_analysis(true),
                               for_executive_audience(false),
                               for_development_team(true),
                               for_quality_assurance(true),
                               for_operations_team(false),
                               save_to_file(true),
                               send_via_email(false),
                               publish_to_dashboard(false) {}
};

/**
 * @brief Test analytics data point
 */
struct AnalyticsDataPoint {
    std::string metric_name;
    double value;
    std::string unit;
    std::chrono::system_clock::time_point timestamp;
    std::unordered_map<std::string, std::string> metadata;
    std::string category;
    double target_value;
    double threshold_value;

    AnalyticsDataPoint() : value(0), target_value(0), threshold_value(0) {}
};

/**
 * @brief Trend analysis result
 */
struct TrendAnalysisResult {
    std::string metric_name;
    std::vector<double> historical_values;
    std::vector<std::chrono::system_clock::time_point> timestamps;
    double trend_slope;
    double trend_correlation;
    std::string trend_direction;  // "improving", "stable", "declining"
    double confidence_level;
    std::string forecast_period;
    double forecasted_value;
    std::vector<std::string> insights;
    std::vector<std::string> recommendations;

    TrendAnalysisResult() : trend_slope(0), trend_correlation(0), confidence_level(0),
                           forecasted_value(0) {}
};

/**
 * @brief Quality metrics summary
 */
struct QualityMetricsSummary {
    // Test coverage metrics
    double overall_test_coverage_percent;
    double unit_test_coverage_percent;
    double integration_test_coverage_percent;
    double performance_test_coverage_percent;

    // Test execution metrics
    double test_success_rate_percent;
    double average_test_execution_time_ms;
    size_t total_tests_executed;
    size_t critical_tests_passed;

    // Performance metrics
    double average_performance_score;
    double performance_regression_rate_percent;
    double memory_efficiency_score;

    // Code quality metrics
    double code_quality_score;
    size_t static_analysis_violations;
    size_t security_vulnerabilities;

    // Reliability metrics
    double mean_time_between_failures_hours;
    double system_availability_percent;
    size_t production_incidents;

    // Trend indicators
    std::string quality_trend;
    double quality_improvement_rate_percent;

    QualityMetricsSummary() : overall_test_coverage_percent(0),
                             unit_test_coverage_percent(0),
                             integration_test_coverage_percent(0),
                             performance_test_coverage_percent(0),
                             test_success_rate_percent(0),
                             average_test_execution_time_ms(0),
                             total_tests_executed(0),
                             critical_tests_passed(0),
                             average_performance_score(0),
                             performance_regression_rate_percent(0),
                             memory_efficiency_score(0),
                             code_quality_score(0),
                             static_analysis_violations(0),
                             security_vulnerabilities(0),
                             mean_time_between_failures_hours(0),
                             system_availability_percent(0),
                             production_incidents(0),
                             quality_improvement_rate_percent(0) {}
};

/**
 * @brief Comparative analysis result
 */
struct ComparativeAnalysisResult {
    std::string baseline_version;
    std::string current_version;
    std::chrono::system_clock::time_point comparison_date;

    std::unordered_map<std::string, double> baseline_metrics;
    std::unordered_map<std::string, double> current_metrics;
    std::unordered_map<std::string, double> improvement_percentages;
    std::unordered_map<std::string, double> regression_percentages;

    std::vector<std::string> significant_improvements;
    std::vector<std::string> concerning_regressions;
    std::vector<std::string> neutral_changes;

    double overall_improvement_score;
    std::string overall_assessment;

    ComparativeAnalysisResult() : overall_improvement_score(0) {}
};

/**
 * @brief Test data visualizer
 */
class TestDataVisualizer {
public:
    static std::string generate_line_chart(const std::vector<AnalyticsDataPoint>& data_points,
                                          const std::string& title,
                                          const std::string& x_axis_label,
                                          const std::string& y_axis_label);

    static std::string generate_bar_chart(const std::unordered_map<std::string, double>& data,
                                         const std::string& title,
                                         const std::string& x_axis_label,
                                         const std::string& y_axis_label);

    static std::string generate_pie_chart(const std::unordered_map<std::string, double>& data,
                                         const std::string& title);

    static std::string generate_heat_map(const std::vector<std::vector<double>>& matrix,
                                         const std::vector<std::string>& row_labels,
                                         const std::vector<std::string>& column_labels,
                                         const std::string& title);

    static std::string generate_dashboard_view(const std::vector<VisualizationType>& chart_types,
                                              const std::vector<std::vector<AnalyticsDataPoint>>& data_sets);

private:
    static std::string generate_chart_container(const std::string& chart_type,
                                               const std::string& chart_id,
                                               const std::string& title);
    static std::string generate_chart_data(const std::vector<AnalyticsDataPoint>& data_points);
    static std::string generate_chart_options(const std::string& x_axis_label,
                                             const std::string& y_axis_label);
};

/**
 * @brief Trend analyzer
 */
class TrendAnalyzer {
public:
    static TrendAnalysisResult analyze_metric_trend(const std::string& metric_name,
                                                   const std::vector<AnalyticsDataPoint>& historical_data);

    static std::vector<TrendAnalysisResult> analyze_all_trends(const std::vector<AnalyticsDataPoint>& data_points);
    static std::vector<std::string> generate_trend_insights(const std::vector<TrendAnalysisResult>& trend_results);
    static std::vector<std::string> predict_future_trends(const std::vector<TrendAnalysisResult>& current_trends);

    static double calculate_linear_regression_slope(const std::vector<double>& x_values, const std::vector<double>& y_values);
    static double calculate_correlation_coefficient(const std::vector<double>& x_values, const std::vector<double>& y_values);
    static double calculate_confidence_level(const std::vector<double>& values, const double slope);

private:
    static std::vector<double> extract_time_values(const std::vector<AnalyticsDataPoint>& data_points);
    static std::vector<double> extract_metric_values(const std::vector<AnalyticsDataPoint>& data_points);
    static std::string categorize_trend(double slope, double correlation);
    static double predict_future_value(const std::vector<double>& historical_values, int periods_ahead);
};

/**
 * @brief Quality metrics calculator
 */
class QualityMetricsCalculator {
public:
    static QualityMetricsSummary calculate_quality_metrics(
        const std::vector<TestExecutionResult>& test_results,
        const std::vector<BenchmarkResult>& benchmark_results,
        const std::vector<RegressionDetectionResult>& regression_results);

    static double calculate_test_coverage(const std::vector<TestExecutionResult>& test_results);
    static double calculate_performance_score(const std::vector<BenchmarkResult>& benchmark_results);
    static double calculate_reliability_score(const std::vector<TestExecutionResult>& test_results);
    static double calculate_quality_trend(const std::vector<QualityMetricsSummary>& historical_metrics);

    static std::vector<std::string> generate_quality_insights(const QualityMetricsSummary& metrics);
    static std::vector<std::string> generate_quality_recommendations(const QualityMetricsSummary& metrics);

private:
    static double calculate_success_rate(const std::vector<TestExecutionResult>& results);
    static double calculate_coverage_percentage(size_t covered_items, size_t total_items);
    static std::string assess_quality_level(double overall_score);
};

/**
 * @brief Comparative analyzer
 */
class ComparativeAnalyzer {
public:
    static ComparativeAnalysisResult compare_versions(
        const QualityMetricsSummary& baseline_metrics,
        const QualityMetricsSummary& current_metrics,
        const std::string& baseline_version,
        const std::string& current_version);

    static std::vector<ComparativeAnalysisResult> compare_multiple_versions(
        const std::vector<std::pair<std::string, QualityMetricsSummary>>& version_metrics);

    static std::string generate_comparative_report(const ComparativeAnalysisResult& comparison);
    static std::vector<std::string> identify_significant_changes(const ComparativeAnalysisResult& comparison);

private:
    static double calculate_percentage_change(double baseline, double current);
    static std::string categorize_change(double percentage_change);
    static double calculate_overall_improvement_score(const ComparativeAnalysisResult& comparison);
};

/**
 * @brief Report generator
 */
class ReportGenerator {
public:
    static std::string generate_html_report(const ReportGenerationConfig& config,
                                           const std::vector<TestExecutionResult>& test_results,
                                           const std::vector<BenchmarkResult>& benchmark_results,
                                           const std::vector<RegressionDetectionResult>& regression_results);

    static std::string generate_json_report(const ReportGenerationConfig& config,
                                          const std::vector<TestExecutionResult>& test_results,
                                          const std::vector<BenchmarkResult>& benchmark_results,
                                          const std::vector<RegressionDetectionResult>& regression_results);

    static std::string generate_xml_report(const ReportGenerationConfig& config,
                                         const std::vector<TestExecutionResult>& test_results,
                                         const std::vector<BenchmarkResult>& benchmark_results,
                                         const std::vector<RegressionDetectionResult>& regression_results);

    static std::string generate_executive_summary(const QualityMetricsSummary& metrics,
                                                 const std::vector<TrendAnalysisResult>& trends);

    static std::string generate_dashboard_data(const ReportGenerationConfig& config,
                                              const std::vector<AnalyticsDataPoint>& analytics_data);

private:
    static std::string generate_html_header(const ReportGenerationConfig& config);
    static std::string generate_html_footer(const ReportGenerationConfig& config);
    static std::string generate_html_summary_section(const QualityMetricsSummary& metrics);
    static std::string generate_html_detailed_section(const std::vector<TestExecutionResult>& results);
    static std::string generate_html_visualization_section(const std::vector<AnalyticsDataPoint>& data);
    static std::string generate_html_recommendations_section(const std::vector<std::string>& recommendations);

    static std::string format_timestamp(std::chrono::system_clock::time_point time);
    static std::string format_percentage(double value);
    static std::string format_duration(std::chrono::milliseconds duration);
    static std::string color_code_metric(double value, double target, double threshold);
};

/**
 * @brief Real-time reporting system
 */
class RealTimeReporter {
public:
    static void start_real_time_reporting(const std::string& websocket_url);
    static void stop_real_time_reporting();
    static void send_test_update(const TestExecutionResult& result);
    static void send_performance_update(const BenchmarkResult& result);
    static void send_regression_alert(const RegressionDetectionResult& result);
    static void send_quality_update(const QualityMetricsSummary& metrics);

    static void subscribe_to_updates(const std::string& client_id, std::function<void(const std::string&)> callback);
    static void unsubscribe_from_updates(const std::string& client_id);

private:
    static std::unordered_map<std::string, std::function<void(const std::string&)>> subscribers_;
    static bool is_reporting_active_;
    static std::string websocket_url_;
};

/**
 * @brief Comprehensive test reporting system
 */
class ComprehensiveTestReportingSystem {
public:
    ComprehensiveTestReportingSystem();
    ~ComprehensiveTestReportingSystem();

    // Report generation
    std::string generate_report(const ReportGenerationConfig& config,
                              const std::vector<TestExecutionResult>& test_results,
                              const std::vector<BenchmarkResult>& benchmark_results,
                              const std::vector<RegressionDetectionResult>& regression_results);

    std::string generate_comprehensive_report(const std::vector<TestExecutionResult>& test_results,
                                            const std::vector<BenchmarkResult>& benchmark_results,
                                            const std::vector<RegressionDetectionResult>& regression_results);

    std::string generate_executive_dashboard_report();
    std::string generate_development_team_report();
    std::string generate_quality_assurance_report();

    // Analytics
    QualityMetricsSummary calculate_quality_metrics(
        const std::vector<TestExecutionResult>& test_results,
        const std::vector<BenchmarkResult>& benchmark_results,
        const std::vector<RegressionDetectionResult>& regression_results);

    std::vector<TrendAnalysisResult> analyze_trends(const std::vector<AnalyticsDataPoint>& historical_data);
    ComparativeAnalysisResult compare_with_baseline(const QualityMetricsSummary& current_metrics);

    // Real-time reporting
    void enable_real_time_reporting(const std::string& websocket_url = "");
    void disable_real_time_reporting();
    void broadcast_update(const std::string& update_type, const std::string& data);

    // Data management
    void store_analytics_data(const std::vector<AnalyticsDataPoint>& data_points);
    std::vector<AnalyticsDataPoint> retrieve_historical_data(const std::string& metric_name,
                                                             std::chrono::system_clock::time_point start_time,
                                                             std::chrono::system_clock::time_point end_time);

    // Configuration
    void set_default_config(const ReportGenerationConfig& config) { default_config_ = config; }
    void set_output_directory(const std::string& directory) { output_directory_ = directory; }
    void enable_automatic_reporting(bool enable) { automatic_reporting_enabled_ = enable; }

    // Scheduling
    void schedule_report_generation(std::chrono::hours interval);
    void cancel_scheduled_reports();

    // Integration
    void integrate_with_dashboard(const std::string& dashboard_url);
    void integrate_with_analytics_platform(const std::string& platform_api_key);

private:
    // Configuration
    ReportGenerationConfig default_config_;
    std::string output_directory_;
    bool automatic_reporting_enabled_;

    // Data storage
    std::vector<AnalyticsDataPoint> historical_data_;
    std::vector<QualityMetricsSummary> quality_history_;
    mutable std::mutex data_mutex_;

    // Scheduling
    std::thread scheduling_thread_;
    std::atomic<bool> scheduling_active_;
    std::condition_variable scheduling_cv_;

    // Integration
    std::string dashboard_url_;
    std::string analytics_platform_api_key_;

    // Internal methods
    void initialize_output_directory();
    void initialize_scheduling();

    // Report generation helpers
    std::string assemble_report_content(const ReportGenerationConfig& config,
                                       const QualityMetricsSummary& metrics,
                                       const std::vector<TrendAnalysisResult>& trends,
                                       const ComparativeAnalysisResult& comparison);

    std::vector<std::string> generate_recommendations(const QualityMetricsSummary& metrics,
                                                       const std::vector<TrendAnalysisResult>& trends);

    // Scheduling loop
    void scheduling_loop();
    std::chrono::system_clock::time_point calculate_next_report_time() const;

    // Data management
    void save_historical_data();
    void load_historical_data();
    void cleanup_old_data(std::chrono::hours max_age);

    // Integration helpers
    void push_to_dashboard(const std::string& dashboard_data);
    void push_to_analytics_platform(const std::vector<AnalyticsDataPoint>& data);
};

/**
 * @brief Global comprehensive test reporting system instance
 */
extern ComprehensiveTestReportingSystem g_test_reporting_system;

/**
 * @brief Convenience functions for test reporting
 */
std::string generate_test_report(const std::vector<TestExecutionResult>& test_results);
std::string generate_performance_report(const std::vector<BenchmarkResult>& benchmark_results);
std::string generate_quality_report(const QualityMetricsSummary& metrics);
bool enable_real_time_reporting(const std::string& websocket_url = "");
std::string generate_executive_summary();

} // namespace testing
} // namespace turbo_snail