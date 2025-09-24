/**
 * @file performance_regression_detection.hpp
 * @brief Performance regression detection system for TurboSnail
 *
 * This module provides comprehensive performance regression detection including:
 * - Baseline performance tracking
 * - Regression detection algorithms
 * - Performance trend analysis
 * - Automated alerting
 * - Performance report generation
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <fstream>
#include <algorithm>

namespace turbo_snail {
namespace qa {

/**
 * @struct PerformanceMetrics
 * @brief Performance metrics for regression detection
 */
struct PerformanceMetrics {
    double file_loading_ms;
    double slicing_ms;
    double gcode_generation_ms;
    double memory_usage_mb;
    double cpu_usage_percent;
    double gpu_usage_percent;
    
    std::chrono::system_clock::time_point timestamp;
    std::string test_configuration;
    std::map<std::string, double> additional_metrics;
    
    PerformanceMetrics() : file_loading_ms(0.0), slicing_ms(0.0), gcode_generation_ms(0.0),
                         memory_usage_mb(0.0), cpu_usage_percent(0.0), gpu_usage_percent(0.0) {}
};

/**
 * @struct RegressionAlert
 * @brief Regression alert information
 */
struct RegressionAlert {
    std::string metric_name;
    double current_value;
    double baseline_value;
    double regression_percentage;
    std::string severity;
    std::string description;
    std::string recommendation;
    
    RegressionAlert() : current_value(0.0), baseline_value(0.0), regression_percentage(0.0) {}
};

/**
 * @struct PerformanceBaseline
 * @brief Performance baseline configuration
 */
struct PerformanceBaseline {
    std::string version;
    std::map<std::string, double> baseline_metrics;
    std::map<std::string, double> tolerance_thresholds;
    std::chrono::system_clock::time_point created_at;
    
    PerformanceBaseline() : version("1.0.0") {}
};

/**
 * @class PerformanceRegressionDetector
 * @brief Comprehensive performance regression detection system
 */
class PerformanceRegressionDetector {
public:
    PerformanceRegressionDetector();
    ~PerformanceRegressionDetector();
    
    // Regression detection
    std::vector<RegressionAlert> detect_regressions(const PerformanceMetrics& current);
    bool has_regressions(const PerformanceMetrics& current);
    std::vector<RegressionAlert> get_critical_regressions() const;
    
    // Baseline management
    bool load_baseline(const std::string& baseline_file);
    bool save_baseline(const std::string& baseline_file);
    void update_baseline(const PerformanceMetrics& metrics);
    bool establish_new_baseline(const std::vector<PerformanceMetrics>& historical_data);
    
    // Performance tracking
    void record_performance_metrics(const PerformanceMetrics& metrics);
    std::vector<PerformanceMetrics> get_performance_history() const;
    std::map<std::string, double> calculate_performance_trends() const;
    
    // Configuration
    void set_tolerance_threshold(const std::string& metric, double threshold);
    void set_alert_threshold(const std::string& metric, double threshold);
    void enable_trend_analysis(bool enable);
    
    // Reporting
    std::string generate_regression_report() const;
    std::string generate_performance_trend_report() const;
    bool save_regression_report(const std::string& filename) const;
    
private:
    PerformanceBaseline baseline_;
    std::vector<PerformanceMetrics> performance_history_;
    std::vector<RegressionAlert> regression_alerts_;
    std::map<std::string, double> tolerance_thresholds_;
    std::map<std::string, double> alert_thresholds_;
    bool trend_analysis_enabled_;
    
    // Regression detection algorithms
    double calculate_regression_percentage(double current, double baseline) const;
    bool is_regression_significant(const std::string& metric, double regression_pct) const;
    std::string determine_severity(double regression_percentage) const;
    std::string generate_recommendation(const RegressionAlert& alert) const;
    
    // Trend analysis
    std::map<std::string, double> calculate_moving_averages(size_t window_size) const;
    std::map<std::string, double> calculate_growth_rates() const;
    bool detect_performance_degradation_trend(const std::string& metric) const;
    
    // Utility methods
    void load_historical_performance_data();
    void save_performance_history();
    void log_regression_alert(const RegressionAlert& alert);
    bool validate_performance_metrics(const PerformanceMetrics& metrics) const;
};

/**
 * @brief Factory function to create performance regression detector
 */
std::unique_ptr<PerformanceRegressionDetector> create_performance_regression_detector();

} // namespace qa
} // namespace turbo_snail