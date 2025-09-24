/**
 * @file regression_detection_framework.hpp
 * @brief Comprehensive regression detection and prevention framework for TurboSnail
 *
 * This module provides automated regression detection with:
 * - Performance regression monitoring
 * - Functional regression detection
 * - Memory regression tracking
 * - API compatibility validation
 * - Cross-version compatibility testing
 * - Automated baseline management
 * - Predictive regression analysis
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <future>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <numeric>

#include "testing_framework.hpp"
#include "automated_performance_benchmarks.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Regression detection categories
 */
enum class RegressionCategory {
    PERFORMANCE_REGRESSION,     // Performance degradation
    FUNCTIONAL_REGRESSION,      // Broken functionality
    MEMORY_REGRESSION,          // Memory leaks/inefficiency
    API_REGRESSION,             // API compatibility issues
    BUILD_REGRESSION,           // Build/compilation issues
    COMPATIBILITY_REGRESSION,   // Cross-version incompatibility
    SECURITY_REGRESSION,        // Security vulnerability introduction
    STABILITY_REGRESSION        // Stability/reliability degradation
};

/**
 * @brief Regression severity levels
 */
enum class RegressionSeverity {
    LOW,           // Minor issue, cosmetic impact
    MEDIUM,        // Noticeable impact, affects user experience
    HIGH,          // Significant impact, affects core functionality
    CRITICAL,      // Severe impact, renders system unusable
    CATASTROPHIC   // Complete system failure, data loss potential
};

/**
 * @brief Regression detection configuration
 */
struct RegressionDetectionConfig {
    // Performance thresholds
    double max_performance_degradation_percent;      // Maximum allowed performance loss
    double max_memory_increase_percent;             // Maximum allowed memory increase
    double max_execution_time_increase_ms;         // Maximum allowed execution time increase

    // Functional thresholds
    size_t max_failed_tests;                        // Maximum allowed test failures
    double max_test_failure_rate_percent;           // Maximum allowed test failure rate
    bool require_all_critical_tests_pass;           // Whether all critical tests must pass

    // Memory thresholds
    size_t max_memory_leak_bytes;                   // Maximum allowed memory leak
    double max_memory_fragmentation_percent;         // Maximum allowed memory fragmentation
    bool enable_memory_leak_detection;               // Enable memory leak detection

    // API compatibility
    bool enforce_api_compatibility;                  // Enforce backward compatibility
    bool allow_api_deprecation_with_notice;          // Allow deprecated APIs with notice
    std::vector<std::string> protected_apis;         // APIs that must remain compatible

    // Detection frequency
    std::chrono::hours detection_interval;           // How often to run regression detection
    bool enable_continuous_monitoring;               // Enable continuous monitoring
    bool enable_predictive_analysis;                // Enable predictive regression analysis

    // Alert thresholds
    size_t min_regression_history_size;             // Minimum history size for analysis
    double regression_trend_sensitivity;             // Sensitivity of trend detection
    bool enable_early_warning_system;               // Enable early warning notifications

    RegressionDetectionConfig() : max_performance_degradation_percent(5.0),
                                 max_memory_increase_percent(10.0),
                                 max_execution_time_increase_ms(100),
                                 max_failed_tests(0),
                                 max_test_failure_rate_percent(0.0),
                                 require_all_critical_tests_pass(true),
                                 max_memory_leak_bytes(0),
                                 max_memory_fragmentation_percent(5.0),
                                 enable_memory_leak_detection(true),
                                 enforce_api_compatibility(true),
                                 allow_api_deprecation_with_notice(true),
                                 detection_interval(std::chrono::hours(24)),
                                 enable_continuous_monitoring(true),
                                 enable_predictive_analysis(true),
                                 min_regression_history_size(10),
                                 regression_trend_sensitivity(0.1),
                                 enable_early_warning_system(true) {}
};

/**
 * @brief Regression detection result
 */
struct RegressionDetectionResult {
    std::string regression_id;
    RegressionCategory category;
    RegressionSeverity severity;
    std::string component_name;
    std::string description;
    std::chrono::system_clock::time_point detection_time;
    std::chrono::system_clock::time_point introduction_time;

    // Impact assessment
    double impact_score;                               // 0.0 to 1.0, higher = more severe
    std::vector<std::string> affected_components;     // List of affected components
    std::vector<std::string> affected_tests;          // List of failed tests
    std::vector<std::string> affected_apis;           // List of affected APIs

    // Metrics comparison
    std::unordered_map<std::string, double> baseline_metrics;   // Baseline values
    std::unordered_map<std::string, double> current_metrics;    // Current values
    std::unordered_map<std::string, double> degradation_amount;  // Amount of degradation

    // Context information
    std::string commit_hash;                          // Git commit where regression was introduced
    std::string branch_name;                          // Branch name
    std::vector<std::string> changed_files;          // Files changed in regression commit
    std::vector<std::string> suspected_causes;      // Potential causes

    // Status and actions
    bool is_confirmed;                                // Whether regression is confirmed
    bool is_resolved;                                 // Whether regression has been resolved
    bool requires_immediate_attention;               // Whether immediate action is needed
    std::vector<std::string> recommended_actions;    // Recommended remediation steps
    std::string assigned_to;                          // Team/person assigned to fix

    RegressionDetectionResult() : category(RegressionCategory::PERFORMANCE_REGRESSION),
                                 severity(RegressionSeverity::LOW),
                                 impact_score(0.0),
                                 is_confirmed(false),
                                 is_resolved(false),
                                 requires_immediate_attention(false) {}
};

/**
 * @brief Baseline data for regression detection
 */
struct RegressionBaseline {
    std::string baseline_id;
    std::string version;
    std::chrono::system_clock::time_point creation_time;
    std::string commit_hash;

    // Performance baselines
    std::unordered_map<std::string, double> performance_metrics;
    std::unordered_map<std::string, double> timing_metrics;
    std::unordered_map<std::string, double> memory_metrics;

    // Functional baselines
    std::vector<std::string> passing_tests;
    std::vector<std::string> test_results;
    std::unordered_map<std::string, bool> api_compatibility_status;

    // System information
    std::string system_info;
    std::string build_configuration;
    std::unordered_map<std::string, std::string> environment_variables;

    void save_to_file(const std::string& filename);
    void load_from_file(const std::string& filename);
    bool is_valid() const;
    bool is_compatible_with(const RegressionBaseline& other) const;
};

/**
 * @brief Performance regression detector
 */
class PerformanceRegressionDetector {
public:
    static std::vector<RegressionDetectionResult> detect_performance_regressions(
        const RegressionBaseline& baseline,
        const RegressionDetectionConfig& config);

    static RegressionDetectionResult analyze_performance_change(
        const std::string& component,
        double baseline_value,
        double current_value,
        const RegressionDetectionConfig& config);

    static bool is_performance_regression(const RegressionDetectionResult& result);
    static RegressionSeverity assess_performance_severity(const RegressionDetectionResult& result);

private:
    static double calculate_performance_change_percent(double baseline, double current);
    static double calculate_performance_impact_score(const RegressionDetectionResult& result);
    static std::vector<std::string> identify_performance_causes(const RegressionDetectionResult& result);
};

/**
 * @brief Functional regression detector
 */
class FunctionalRegressionDetector {
public:
    static std::vector<RegressionDetectionResult> detect_functional_regressions(
        const std::vector<TestExecutionResult>& test_results,
        const RegressionBaseline& baseline,
        const RegressionDetectionConfig& config);

    static RegressionDetectionResult analyze_test_failure(
        const TestExecutionResult& test_result,
        const RegressionBaseline& baseline,
        const RegressionDetectionConfig& config);

    static bool is_functional_regression(const RegressionDetectionResult& result);
    static RegressionSeverity assess_functional_severity(const RegressionDetectionResult& result);

private:
    static bool is_critical_test_failure(const TestExecutionResult& result);
    static std::vector<std::string> analyze_failure_patterns(const std::vector<TestExecutionResult>& results);
    static std::vector<std::string> identify_root_causes(const RegressionDetectionResult& result);
};

/**
 * @brief Memory regression detector
 */
class MemoryRegressionDetector {
public:
    static std::vector<RegressionDetectionResult> detect_memory_regressions(
        const std::unordered_map<std::string, double>& memory_metrics,
        const RegressionBaseline& baseline,
        const RegressionDetectionConfig& config);

    static RegressionDetectionResult analyze_memory_change(
        const std::string& component,
        double baseline_memory,
        double current_memory,
        const RegressionDetectionConfig& config);

    static std::vector<RegressionDetectionResult> detect_memory_leaks(
        const std::unordered_map<std::string, size_t>& leak_data,
        const RegressionDetectionConfig& config);

    static bool is_memory_regression(const RegressionDetectionResult& result);
    static RegressionSeverity assess_memory_severity(const RegressionDetectionResult& result);

private:
    static double calculate_memory_change_percent(double baseline, double current);
    static bool is_memory_leak_significant(const RegressionDetectionResult& result);
    static std::vector<std::string> identify_memory_causes(const RegressionDetectionResult& result);
};

/**
 * @brief API compatibility detector
 */
class APICompatibilityDetector {
public:
    static std::vector<RegressionDetectionResult> detect_api_regressions(
        const std::unordered_map<std::string, bool>& api_status,
        const RegressionBaseline& baseline,
        const RegressionDetectionConfig& config);

    static RegressionDetectionResult analyze_api_change(
        const std::string& api_name,
        bool was_compatible,
        bool is_compatible,
        const RegressionDetectionConfig& config);

    static std::vector<RegressionDetectionResult> detect_api_breaking_changes(
        const std::vector<std::string>& header_files,
        const RegressionDetectionConfig& config);

    static bool is_api_regression(const RegressionDetectionResult& result);
    static RegressionSeverity assess_api_severity(const RegressionDetectionResult& result);

private:
    static bool is_protected_api(const std::string& api_name, const RegressionDetectionConfig& config);
    static std::vector<std::string> analyze_api_impact(const RegressionDetectionResult& result);
};

/**
 * @brief Predictive regression analyzer
 */
class PredictiveRegressionAnalyzer {
public:
    struct TrendAnalysis {
        std::string metric_name;
        double trend_slope;                    // Positive = degrading, Negative = improving
        double confidence_level;               // 0.0 to 1.0, confidence in trend
        std::string trend_direction;           // "improving", "stable", "degrading"
        double predicted_regression_time_days;  // Days until predicted regression
        bool requires_attention;
    };

    static std::vector<TrendAnalysis> analyze_performance_trends(
        const std::vector<RegressionBaseline>& baseline_history);

    static std::vector<RegressionDetectionResult> predict_potential_regressions(
        const std::vector<TrendAnalysis>& trend_analysis,
        const RegressionDetectionConfig& config);

    static TrendAnalysis analyze_metric_trend(
        const std::string& metric_name,
        const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& measurements);

    static bool is_regression_prediction_reliable(const TrendAnalysis& analysis);

private:
    static double calculate_linear_regression(const std::vector<double>& x_values, const std::vector<double>& y_values);
    static double calculate_correlation_coefficient(const std::vector<double>& x_values, const std::vector<double>& y_values);
    static double calculate_confidence_interval(const std::vector<double>& values);
};

/**
 * @brief Comprehensive regression detection framework
 */
class RegressionDetectionFramework {
public:
    RegressionDetectionFramework();
    ~RegressionDetectionFramework();

    // Configuration
    void set_config(const RegressionDetectionConfig& config) { config_ = config; }
    void set_baseline_directory(const std::string& directory) { baseline_directory_ = directory; }
    void enable_continuous_monitoring(bool enable) { continuous_monitoring_enabled_ = enable; }
    void enable_predictive_analysis(bool enable) { predictive_analysis_enabled_ = enable; }

    // Baseline management
    void create_baseline(const std::string& version, const std::string& commit_hash);
    void load_latest_baseline();
    void load_baseline(const std::string& baseline_id);
    void save_baseline(const RegressionBaseline& baseline);
    RegressionBaseline get_current_baseline() const { return current_baseline_; }

    // Regression detection
    std::vector<RegressionDetectionResult> run_regression_detection();
    std::vector<RegressionDetectionResult> detect_performance_regressions();
    std::vector<RegressionDetectionResult> detect_functional_regressions();
    std::vector<RegressionDetectionResult> detect_memory_regressions();
    std::vector<RegressionDetectionResult> detect_api_regressions();
    std::vector<RegressionDetectionResult> predict_potential_regressions();

    // Continuous monitoring
    void start_continuous_monitoring();
    void stop_continuous_monitoring();
    bool is_monitoring_active() const { return monitoring_active_; }

    // Results and reporting
    const std::vector<RegressionDetectionResult>& get_detected_regressions() const { return detected_regressions_; }
    const std::vector<RegressionDetectionResult>& get_predicted_regressions() const { return predicted_regressions_; }
    std::string generate_regression_report() const;
    std::string generate_predictive_analysis_report() const;
    bool save_regression_report(const std::string& filename) const;

    // Statistics and analysis
    std::unordered_map<std::string, size_t> get_regression_statistics() const;
    std::vector<std::string> get_regression_trends() const;
    double calculate_regression_risk_score() const;

    // Alert system
    void set_alert_callback(std::function<void(const RegressionDetectionResult&)> callback);
    void send_regression_alert(const RegressionDetectionResult& regression);
    bool should_send_alert(const RegressionDetectionResult& regression) const;

private:
    // Configuration
    RegressionDetectionConfig config_;
    std::string baseline_directory_;
    bool continuous_monitoring_enabled_;
    bool predictive_analysis_enabled_;

    // Baseline management
    RegressionBaseline current_baseline_;
    std::vector<RegressionBaseline> baseline_history_;

    // Results storage
    std::vector<RegressionDetectionResult> detected_regressions_;
    std::vector<RegressionDetectionResult> predicted_regressions_;
    std::vector<RegressionDetectionResult> regression_history_;

    // Monitoring
    std::atomic<bool> monitoring_active_;
    std::thread monitoring_thread_;
    std::mutex results_mutex_;
    std::condition_variable monitoring_cv_;

    // Alert system
    std::function<void(const RegressionDetectionResult&)> alert_callback_;

    // Internal methods
    void initialize_baseline_directory();
    void load_baseline_history();
    void save_regression_history();

    // Monitoring loop
    void monitoring_loop();
    std::chrono::system_clock::time_point calculate_next_detection_time() const;

    // Analysis methods
    void analyze_regression_patterns();
    void update_regression_statistics();
    void perform_predictive_analysis();

    // Report generation
    std::string generate_html_report() const;
    std::string generate_json_report() const;
    std::string generate_csv_report() const;

    // Helper methods
    std::string generate_regression_id();
    RegressionSeverity calculate_overall_severity(const RegressionDetectionResult& result);
    std::vector<std::string> generate_recommended_actions(const RegressionDetectionResult& result);
    bool is_regression_severe(const RegressionDetectionResult& result) const;
};

/**
 * @brief Regression prevention system
 */
class RegressionPreventionSystem {
public:
    struct PreventionStrategy {
        std::string strategy_name;
        std::string description;
        std::function<bool()> prevention_action;
        std::vector<RegressionCategory> applicable_categories;
        double effectiveness_score;  // 0.0 to 1.0
        bool is_enabled;
    };

    static std::vector<PreventionStrategy> get_prevention_strategies();
    static bool apply_prevention_strategy(const PreventionStrategy& strategy);
    static std::vector<std::string> recommend_prevention_measures(
        const RegressionDetectionResult& regression);

    static bool enable_automated_prevention(const std::vector<RegressionCategory>& categories);
    static bool disable_automated_prevention(const std::vector<RegressionCategory>& categories);

private:
    static std::vector<PreventionStrategy> prevention_strategies_;
    static bool apply_performance_prevention(const RegressionDetectionResult& regression);
    static bool apply_functional_prevention(const RegressionDetectionResult& regression);
    static bool apply_memory_prevention(const RegressionDetectionResult& regression);
};

/**
 * @brief Global regression detection framework instance
 */
extern RegressionDetectionFramework g_regression_detection_framework;

/**
 * @brief Convenience functions for regression detection
 */
bool run_regression_detection();
bool create_regression_baseline(const std::string& version, const std::string& commit_hash);
std::string generate_regression_report();
bool enable_continuous_regression_monitoring();
std::vector<RegressionDetectionResult> get_current_regressions();

} // namespace testing
} // namespace turbo_snail