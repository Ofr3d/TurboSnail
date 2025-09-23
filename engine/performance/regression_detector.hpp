/**
 * @file regression_detector.hpp
 * @brief Performance regression detection and prevention system
 *
 * Automatically detects performance regressions by comparing current performance
 * against historical baselines and predicts potential issues before they impact users.
 */

#pragma once

#include "../performance/performance_profiler.hpp"
#include "../performance/real_time_monitor.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <functional>
#include <variant>

namespace turbo_snail {
namespace performance {

/**
 * @brief Performance baseline data
 */
struct PerformanceBaseline {
    std::string operation_name;
    std::string test_scenario;
    std::chrono::system_clock::time_point baseline_time;
    size_t sample_count = 0;

    // Timing metrics
    double average_duration_ms = 0.0;
    double min_duration_ms = std::numeric_limits<double>::max();
    double max_duration_ms = 0.0;
    double standard_deviation_ms = 0.0;
    double p95_duration_ms = 0.0;   // 95th percentile
    double p99_duration_ms = 0.0;   // 99th percentile

    // Resource metrics
    double average_memory_mb = 0.0;
    double peak_memory_mb = 0.0;
    double average_cpu_percent = 0.0;
    double average_gpu_percent = 0.0;

    // Quality metrics
    double cache_hit_rate = 0.0;
    double success_rate = 0.0;
    size_t error_count = 0;

    // Environment info
    std::string hardware_config;
    std::string software_version;
    std::string compiler_info;
    std::unordered_map<std::string, std::string> environment_variables;

    // Validity
    bool is_valid = true;
    std::chrono::system_clock::time_point expiry_time;
};

/**
 * @brief Regression detection result
 */
struct RegressionResult {
    enum class Severity {
        NONE,
        LOW,
        MEDIUM,
        HIGH,
        CRITICAL
    };

    std::string operation_name;
    Severity severity = Severity::NONE;
    bool regression_detected = false;
    double performance_degradation_percent = 0.0;
    double confidence_level = 0.0;  // 0.0 to 1.0
    std::chrono::system_clock::time_point detection_time;

    // Detailed metrics
    double baseline_duration_ms = 0.0;
    double current_duration_ms = 0.0;
    double degradation_ms = 0.0;
    double statistical_significance = 0.0;  // p-value

    // Affected resources
    bool memory_regression = false;
    bool cpu_regression = false;
    bool gpu_regression = false;
    bool cache_regression = false;

    // Root cause analysis
    std::vector<std::string> suspected_causes;
    std::string primary_suspect;
    std::vector<std::string> recommendations;

    // Metadata
    std::string baseline_version;
    std::string current_version;
    std::unordered_map<std::string, double> additional_metrics;
};

/**
 * @brief Performance prediction model
 */
struct PredictionModel {
    std::string model_name;
    std::string algorithm_type;  // "linear_regression", "polynomial", "neural_network", etc.
    double accuracy_score = 0.0;      // 0.0 to 1.0
    double mean_absolute_error = 0.0;
    double root_mean_square_error = 0.0;
    std::chrono::system_clock::time_point training_time;
    size_t training_samples = 0;
    std::unordered_map<std::string, double> model_parameters;
};

/**
 * @brief Configuration for regression detection
 */
struct RegressionDetectorConfig {
    // Detection thresholds
    double minor_regression_threshold = 5.0;      // 5% degradation
    double major_regression_threshold = 15.0;     // 15% degradation
    double critical_regression_threshold = 50.0;  // 50% degradation

    // Statistical significance
    double statistical_significance_threshold = 0.05;  // p-value threshold
    int minimum_sample_size = 5;                       // Minimum samples for analysis

    // Baseline management
    std::chrono::hours baseline_retention{168};       // 7 days
    std::chrono::hours baseline_update_interval{24}; // Update baselines daily
    double baseline_confidence_interval = 0.95;     // 95% confidence interval

    // Prediction settings
    bool enable_predictions = true;
    std::chrono::hours prediction_horizon{24};        // Predict 24 hours ahead
    double prediction_confidence_threshold = 0.8;    // 80% confidence required

    // Alert settings
    bool enable_alerts = true;
    std::vector<std::string> alert_recipients;
    std::string alert_webhook_url;
    int alert_cooldown_minutes = 60;

    // Auto-mitigation
    bool enable_auto_mitigation = false;
    std::vector<std::string> auto_mitigation_actions;
    double mitigation_threshold = 0.1;  // 10% degradation triggers mitigation
};

/**
 * @brief Advanced performance regression detector
 */
class PerformanceRegressionDetector {
public:
    explicit PerformanceRegressionDetector(const RegressionDetectorConfig& config = RegressionDetectorConfig{});
    ~PerformanceRegressionDetector();

    /**
     * @brief Start regression detection
     */
    void start_detection();

    /**
     * @brief Stop regression detection
     */
    void stop_detection();

    /**
     * @brief Check if detection is active
     */
    bool is_detecting() const { return detection_active_.load(); }

    /**
     * @brief Establish performance baseline
     */
    void establish_baseline(
        const std::string& operation_name,
        const std::string& test_scenario,
        const std::vector<double>& duration_samples,
        const std::unordered_map<std::string, double>& resource_metrics = {});

    /**
     * @brief Check for regression in current performance
     */
    RegressionResult check_regression(
        const std::string& operation_name,
        double current_duration_ms,
        const std::unordered_map<std::string, double>& current_metrics = {});

    /**
     * @brief Batch check multiple operations for regression
     */
    std::vector<RegressionResult> batch_regression_check(
        const std::unordered_map<std::string, std::pair<double, std::unordered_map<std::string, double>>>& current_data);

    /**
     * @brief Get all established baselines
     */
    std::vector<PerformanceBaseline> get_baselines() const;

    /**
     * @brief Get baseline for specific operation
     */
    std::unique_ptr<PerformanceBaseline> get_baseline(
        const std::string& operation_name,
        const std::string& test_scenario = "") const;

    /**
     * @brief Update baseline with new performance data
     */
    bool update_baseline(
        const std::string& operation_name,
        const std::vector<double>& new_samples,
        const std::unordered_map<std::string, double>& new_metrics = {});

    /**
     * @brief Remove expired baselines
     */
    void cleanup_expired_baselines();

    /**
     * @brief Predict future performance
     */
    struct PerformancePrediction {
        std::string operation_name;
        double predicted_duration_ms = 0.0;
        double confidence_interval_lower = 0.0;
        double confidence_interval_upper = 0.0;
        double confidence_level = 0.0;
        RegressionResult::Severity predicted_severity = RegressionResult::Severity::NONE;
        std::chrono::system_clock::time_point prediction_time;
        std::chrono::system_clock::time_point target_time;
    };

    PerformancePrediction predict_future_performance(
        const std::string& operation_name,
        const std::chrono::hours& horizon = std::chrono::hours{24});

    /**
     * @brief Get regression history
     */
    std::vector<RegressionResult> get_regression_history(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) const;

    /**
     * @brief Get detector statistics
     */
    struct DetectorStats {
        size_t total_baselines = 0;
        size_t active_baselines = 0;
        size_t regressions_detected = 0;
        size_t predictions_made = 0;
        double average_detection_time_ms = 0.0;
        double prediction_accuracy = 0.0;
        size_t false_positive_count = 0;
        size_t false_negative_count = 0;
    };

    DetectorStats get_statistics() const;

    /**
     * @brief Export regression report
     */
    std::string export_regression_report() const;

    /**
     * @brief Set regression alert callback
     */
    void set_regression_alert_callback(std::function<void(const RegressionResult&)> callback);

    /**
     * @brief Configure detection parameters
     */
    void set_config(const RegressionDetectorConfig& config);

private:
    RegressionDetectorConfig config_;
    std::atomic<bool> detection_active_{false};
    std::atomic<bool> shutdown_requested_{false};

    // Baseline storage
    mutable std::mutex baselines_mutex_;
    std::unordered_map<std::string, PerformanceBaseline> baselines_;  // key: "operation_name:scenario"

    // Regression history
    mutable std::mutex history_mutex_;
    std::vector<RegressionResult> regression_history_;

    // Prediction models
    mutable std::mutex models_mutex_;
    std::unordered_map<std::string, PredictionModel> prediction_models_;

    // Background threads
    std::thread baseline_update_thread_;
    std::thread prediction_thread_;
    std::thread cleanup_thread_;

    // Alert callback
    std::function<void(const RegressionResult&)> alert_callback_;

    // Thread functions
    void baseline_update_loop();
    void prediction_loop();
    void cleanup_loop();

    // Core detection algorithms
    RegressionResult perform_regression_analysis(
        const PerformanceBaseline& baseline,
        double current_duration,
        const std::unordered_map<std::string, double>& current_metrics);

    double calculate_statistical_significance(
        const std::vector<double>& baseline_samples,
        double current_value);

    RegressionResult::Severity classify_regression_severity(
        double degradation_percent,
        double statistical_significance);

    std::vector<std::string> analyze_root_causes(
        const RegressionResult& result,
        const PerformanceBaseline& baseline);

    // Prediction algorithms
    PredictionModel train_prediction_model(
        const std::string& operation_name,
        const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& historical_data);

    double predict_with_model(
        const PredictionModel& model,
        const std::vector<double>& features);

    // Utility methods
    void trigger_alert(const RegressionResult& result);
    void log_regression_event(const RegressionResult& result);
    std::string generate_regression_id() const;
    bool is_baseline_valid(const PerformanceBaseline& baseline) const;
    void update_statistics(const RegressionResult& result);
};

/**
 * @brief Automated performance testing system
 */
class AutomatedPerformanceTester {
public:
    /**
     * @brief Test configuration
     */
    struct TestConfig {
        std::string test_name;
        std::vector<std::string> operations_to_test;
        int iterations_per_operation = 10;
        std::chrono::seconds timeout_per_operation{60};
        bool enable_memory_tracking = true;
        bool enable_cache_clearing = true;
        std::unordered_map<std::string, std::string> test_parameters;
    };

    /**
     * @brief Test result
     */
    struct TestResult {
        std::string test_name;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        std::chrono::seconds duration{0};
        bool success = true;
        std::string error_message;

        std::unordered_map<std::string, RegressionResult> regression_results;
        std::unordered_map<std::string, PerformanceBaseline> established_baselines;
        size_t operations_tested = 0;
        size_t operations_passed = 0;
        size_t operations_failed = 0;
    };

    /**
     * @brief Run automated performance test
     */
    static TestResult run_performance_test(
        const TestConfig& config,
        PerformanceRegressionDetector& detector);

    /**
     * @brief Compare two versions
     */
    static struct VersionComparison {
        std::string version_a;
        std::string version_b;
        std::vector<std::string> improvements;
        std::vector<std::string> regressions;
        double overall_performance_change = 0.0;
        std::string conclusion;
    } compare_versions(
        const std::string& version_a_label,
        const std::unordered_map<std::string, std::vector<double>>& version_a_results,
        const std::string& version_b_label,
        const std::unordered_map<std::string, std::vector<double>>& version_b_results);

    /**
     * @brief Generate performance trend report
     */
    static std::string generate_trend_report(
        const PerformanceRegressionDetector& detector,
        const std::chrono::days& period = std::chrono::days{30});
};

/**
 * @brief Performance guardrails for CI/CD integration
 */
class PerformanceGuardrails {
public:
    /**
     * @brief Guardrail configuration
     */
    struct GuardrailConfig {
        std::string pipeline_name;
        std::vector<std::string> critical_operations;
        double max_regression_percent = 10.0;      // Maximum allowed regression
        double min_improvement_percent = -5.0;    // Minimum required improvement (negative for optional)
        bool fail_on_regression = true;            // Fail CI/CD on regression
        bool generate_report = true;               // Generate detailed report
        std::string report_output_path;             // Path for report file
    };

    /**
     * @brief Guardrail result
     */
    struct GuardrailResult {
        std::string pipeline_name;
        bool passed = true;
        std::vector<std::string> failed_operations;
        std::vector<std::string> passed_operations;
        double max_regression_detected = 0.0;
        std::string report_path;
        std::chrono::system_clock::time_point evaluation_time;
    };

    /**
     * @brief Evaluate performance against guardrails
     */
    static GuardrailResult evaluate_guardrails(
        const GuardrailConfig& config,
        PerformanceRegressionDetector& detector,
        const std::unordered_map<std::string, double>& current_performance);

    /**
     * @brief Generate CI/CD compatible output
     */
    static std::string generate_ci_output(const GuardrailResult& result);

    /**
     * @brief Generate markdown report
     */
    static std::string generate_markdown_report(const GuardrailResult& result);
};

/**
 * @brief Performance optimization advisor
 */
class PerformanceAdvisor {
public:
    /**
     * @brief Optimization recommendation
     */
    struct Recommendation {
        enum class Priority {
            LOW,
            MEDIUM,
            HIGH,
            CRITICAL
        };

        enum class Category {
            MEMORY,
            CPU,
            GPU,
            ALGORITHM,
            CACHE,
            I_O,
            CONFIGURATION
        };

        Priority priority = Priority::MEDIUM;
        Category category = Category::ALGORITHM;
        std::string title;
        std::string description;
        std::string implementation_steps;
        double expected_improvement_percent = 0.0;
        double implementation_complexity = 0.0;  // 0.0 to 1.0
        std::vector<std::string> affected_operations;
        std::unordered_map<std::string, std::string> references;
        bool is_automatically_applicable = false;
    };

    /**
     * @brief Analyze performance and provide recommendations
     */
    static std::vector<Recommendation> analyze_and_recommend(
        const PerformanceRegressionDetector& detector,
        const RealTimePerformanceMonitor& monitor);

    /**
     * @brief Get recommendations for specific operation
     */
    static std::vector<Recommendation> get_operation_recommendations(
        const std::string& operation_name,
        const PerformanceRegressionDetector& detector);

    /**
     * @brief Apply automatic optimizations (where safe)
     */
    static size_t apply_automatic_optimizations(
        std::vector<Recommendation>& recommendations,
        std::function<bool(const Recommendation&)> apply_function);

private:
    static std::vector<Recommendation> analyze_memory_patterns(
        const std::vector<PerformanceBaseline>& baselines);

    static std::vector<Recommendation> analyze_cpu_usage(
        const std::vector<PerformanceBaseline>& baselines);

    static std::vector<Recommendation> analyze_cache_performance(
        const std::vector<PerformanceBaseline>& baselines);

    static std::vector<Recommendation> analyze_algorithm_efficiency(
        const std::vector<PerformanceBaseline>& baselines);
};

} // namespace performance
} // namespace turbo_snail