/**
 * @file performance_regression_system.hpp
 * @brief Automated Performance Regression Detection System
 *
 * This system provides:
 * - Continuous performance monitoring
 * - Automated regression detection
 * - Historical performance tracking
 * - Statistical analysis of performance data
 * - Alert system for performance degradation
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <mutex>
#include <atomic>
#include <filesystem>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace qa {

/**
 * @brief Performance metric types
 */
enum class PerformanceMetric {
    EXECUTION_TIME,    // Execution time in milliseconds
    MEMORY_USAGE,      // Memory usage in MB
    CPU_USAGE,         // CPU usage percentage
    THROUGHPUT,        // Operations per second
    LATENCY,          // Response time in milliseconds
    FRAMERATE,        // Frames per second (for UI)
    ACCURACY,          // Algorithm accuracy percentage
    ERROR_RATE         // Error rate percentage
};

/**
 * @brief Performance baseline data structure
 */
struct PerformanceBaseline {
    std::string test_name;
    std::string algorithm_name;
    PerformanceMetric metric_type;
    double mean_value;
    double standard_deviation;
    double min_value;
    double max_value;
    size_t sample_count;
    std::chrono::system_clock::time_point baseline_date;
    std::string hardware_config;
    std::string software_version;

    PerformanceBaseline() : mean_value(0.0), standard_deviation(0.0),
                           min_value(0.0), max_value(0.0), sample_count(0) {}
};

/**
 * @brief Performance measurement result
 */
struct PerformanceMeasurement {
    std::string test_name;
    std::string algorithm_name;
    PerformanceMetric metric_type;
    double value;
    std::chrono::system_clock::time_point timestamp;
    std::string hardware_config;
    std::string software_version;
    std::map<std::string, std::string> metadata;

    PerformanceMeasurement() : value(0.0) {}
};

/**
 * @brief Performance regression detection result
 */
struct RegressionResult {
    std::string test_name;
    std::string algorithm_name;
    PerformanceMetric metric_type;
    bool has_regression;
    double regression_percentage;
    double current_value;
    double baseline_value;
    double threshold_percentage;
    std::string severity;  // "low", "medium", "high", "critical"
    std::string recommendation;
    std::vector<std::string> contributing_factors;
    std::chrono::system_clock::time_point detection_time;

    RegressionResult() : has_regression(false), regression_percentage(0.0),
                        current_value(0.0), baseline_value(0.0),
                        threshold_percentage(0.0) {}
};

/**
 * @brief Performance trend analysis result
 */
struct TrendAnalysis {
    std::string test_name;
    std::string algorithm_name;
    PerformanceMetric metric_type;
    double trend_slope;      // Positive = worsening, Negative = improving
    double correlation_coefficient;
    bool is_significant;
    double confidence_level;
    std::string trend_direction;  // "improving", "stable", "degrading"
    std::vector<PerformanceMeasurement> historical_data;

    TrendAnalysis() : trend_slope(0.0), correlation_coefficient(0.0),
                     is_significant(false), confidence_level(0.0) {}
};

/**
 * @brief Performance monitoring configuration
 */
struct PerformanceMonitoringConfig {
    bool enabled = true;
    double regression_threshold = 5.0;  // 5% regression threshold
    size_t min_samples_for_baseline = 10;
    size_t max_historical_samples = 1000;
    std::string baseline_file = "performance_baseline.json";
    std::string historical_data_file = "performance_history.json";
    std::string report_directory = "performance_reports";
    bool generate_alerts = true;
    bool generate_trend_analysis = true;
    bool enable_statistical_analysis = true;
    std::vector<std::string> monitored_algorithms = {
        "mesh_plane_intersection",
        "layer_generation",
        "perimeter_generation",
        "infill_generation",
        "support_generation",
        "gcode_generation"
    };
};

/**
 * @brief Automated Performance Regression Detection System
 *
 * This class provides comprehensive performance monitoring and regression detection
 * for all TurboSnail algorithms and components.
 */
class PerformanceRegressionSystem {
public:
    /**
     * @brief Constructor
     * @param config Performance monitoring configuration
     */
    explicit PerformanceRegressionSystem(const PerformanceMonitoringConfig& config = {});

    /**
     * @brief Destructor
     */
    ~PerformanceRegressionSystem();

    /**
     * @brief Initialize the performance monitoring system
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Record a performance measurement
     * @param measurement Performance measurement data
     */
    void record_measurement(const PerformanceMeasurement& measurement);

    /**
     * @brief Check for performance regressions
     * @return List of detected regressions
     */
    std::vector<RegressionResult> check_regressions();

    /**
     * @brief Analyze performance trends
     * @return List of trend analysis results
     */
    std::vector<TrendAnalysis> analyze_trends();

    /**
     * @brief Update performance baseline
     * @param measurements New measurements to incorporate into baseline
     * @return true if baseline updated successfully
     */
    bool update_baseline(const std::vector<PerformanceMeasurement>& measurements);

    /**
     * @brief Load performance baseline from file
     * @return true if loaded successfully
     */
    bool load_baseline();

    /**
     * @brief Save performance baseline to file
     * @return true if saved successfully
     */
    bool save_baseline() const;

    /**
     * @brief Load historical performance data
     * @return true if loaded successfully
     */
    bool load_historical_data();

    /**
     * @brief Save historical performance data
     * @return true if saved successfully
     */
    bool save_historical_data() const;

    /**
     * @brief Generate performance report
     * @param include_trends Whether to include trend analysis
     * @return Path to generated report file
     */
    std::string generate_report(bool include_trends = true);

    /**
     * @brief Get current performance baseline
     * @return Map of baseline data
     */
    const std::unordered_map<std::string, PerformanceBaseline>& get_baseline() const {
        return baseline_data_;
    }

    /**
     * @brief Get historical performance data
     * @return Map of historical measurements
     */
    const std::unordered_map<std::string, std::vector<PerformanceMeasurement>>& get_historical_data() const {
        return historical_data_;
    }

    /**
     * @brief Get system configuration
     * @return Performance monitoring configuration
     */
    const PerformanceMonitoringConfig& get_config() const { return config_; }

    /**
     * @brief Set system configuration
     * @param config New configuration
     */
    void set_config(const PerformanceMonitoringConfig& config) { config_ = config; }

    /**
     * @brief Clear all performance data
     */
    void clear_data();

private:
    PerformanceMonitoringConfig config_;
    std::unordered_map<std::string, PerformanceBaseline> baseline_data_;
    std::unordered_map<std::string, std::vector<PerformanceMeasurement>> historical_data_;
    std::mutex data_mutex_;
    std::atomic<bool> initialized_{false};

    // Private helper methods
    std::string generate_measurement_key(const std::string& test_name,
                                        const std::string& algorithm_name,
                                        PerformanceMetric metric_type) const;

    bool is_regression_detected(const PerformanceMeasurement& measurement,
                               const PerformanceBaseline& baseline) const;

    double calculate_regression_percentage(const PerformanceMeasurement& measurement,
                                         const PerformanceBaseline& baseline) const;

    std::string determine_regression_severity(double regression_percentage) const;

    TrendAnalysis calculate_trend(const std::vector<PerformanceMeasurement>& measurements) const;

    double calculate_correlation(const std::vector<double>& x, const std::vector<double>& y) const;

    double calculate_slope(const std::vector<double>& x, const std::vector<double>& y) const;

    bool is_significant_trend(double correlation, size_t sample_size) const;

    void initialize_baseline_from_measurements(const std::vector<PerformanceMeasurement>& measurements);

    void cleanup_old_historical_data();

    void generate_alert(const RegressionResult& regression);

    std::string get_hardware_fingerprint() const;

    json serialize_baseline(const PerformanceBaseline& baseline) const;

    PerformanceBaseline deserialize_baseline(const json& j) const;

    json serialize_measurement(const PerformanceMeasurement& measurement) const;

    PerformanceMeasurement deserialize_measurement(const json& j) const;
};

/**
 * @brief Performance measurement helper class
 *
 * This class provides automatic timing and memory measurement for performance testing.
 */
class PerformanceTimer {
public:
    /**
     * @brief Constructor
     * @param test_name Name of the test being measured
     * @param algorithm_name Name of the algorithm being tested
     * @param regression_system Reference to regression detection system
     */
    PerformanceTimer(const std::string& test_name,
                    const std::string& algorithm_name,
                    PerformanceRegressionSystem& regression_system);

    /**
     * @brief Destructor - automatically records measurement
     */
    ~PerformanceTimer();

    /**
     * @brief Add custom metadata to the measurement
     * @param key Metadata key
     * @param value Metadata value
     */
    void add_metadata(const std::string& key, const std::string& value);

    /**
     * @brief Get elapsed time in milliseconds
     * @return Elapsed time
     */
    double get_elapsed_ms() const;

private:
    std::string test_name_;
    std::string algorithm_name_;
    PerformanceRegressionSystem& regression_system_;
    std::chrono::high_resolution_clock::time_point start_time_;
    std::map<std::string, std::string> metadata_;
};

/**
 * @brief Memory usage measurement helper
 */
class MemoryTracker {
public:
    /**
     * @brief Constructor
     * @param test_name Name of the test being measured
     * @param algorithm_name Name of the algorithm being tested
     * @param regression_system Reference to regression detection system
     */
    MemoryTracker(const std::string& test_name,
                 const std::string& algorithm_name,
                 PerformanceRegressionSystem& regression_system);

    /**
     * @brief Destructor - automatically records memory measurement
     */
    ~MemoryTracker();

    /**
     * @brief Get current memory usage in MB
     * @return Memory usage
     */
    static double get_current_memory_usage_mb();

private:
    std::string test_name_;
    std::string algorithm_name_;
    PerformanceRegressionSystem& regression_system_;
    double initial_memory_mb_;
};

/**
 * @brief Performance test macro for easy integration
 */
#define PERFORMANCE_TEST(test_name, algorithm_name, test_code) \
    do { \
        PerformanceRegressionSystem& system = turbo_snail::qa::get_performance_system(); \
        PerformanceTimer timer(test_name, algorithm_name, system); \
        MemoryTracker memory(test_name, algorithm_name, system); \
        test_code; \
    } while(0)

/**
 * @brief Global performance regression system instance
 */
extern std::unique_ptr<PerformanceRegressionSystem> g_performance_system;

/**
 * @brief Initialize global performance system
 * @param config Performance monitoring configuration
 * @return true if initialization successful
 */
bool initialize_performance_system(const PerformanceMonitoringConfig& config = {});

/**
 * @brief Get global performance system instance
 * @return Reference to global performance system
 */
PerformanceRegressionSystem& get_performance_system();

} // namespace qa
} // namespace turbo_snail