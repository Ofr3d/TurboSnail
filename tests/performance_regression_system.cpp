/**
 * @file performance_regression_system.cpp
 * @brief Implementation of the Automated Performance Regression Detection System
 */

#include "performance_regression_system.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <thread>
#include <future>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#elif defined(__linux__)
#include <fstream>
#include <unistd.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace turbo_snail {
namespace qa {

// Global performance system instance
std::unique_ptr<PerformanceRegressionSystem> g_performance_system;

PerformanceRegressionSystem::PerformanceRegressionSystem(const PerformanceMonitoringConfig& config)
    : config_(config), initialized_(false) {
}

PerformanceRegressionSystem::~PerformanceRegressionSystem() {
    save_historical_data();
    save_baseline();
}

bool PerformanceRegressionSystem::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        // Create report directory
        std::filesystem::create_directories(config_.report_directory);

        // Load existing data
        load_baseline();
        load_historical_data();

        initialized_ = true;
        std::cout << "Performance Regression System initialized successfully\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize Performance Regression System: " << e.what() << "\n";
        return false;
    }
}

void PerformanceRegressionSystem::record_measurement(const PerformanceMeasurement& measurement) {
    if (!initialized_) {
        std::cerr << "Performance system not initialized\n";
        return;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    std::string key = generate_measurement_key(measurement.test_name,
                                              measurement.algorithm_name,
                                              measurement.metric_type);

    // Add to historical data
    historical_data_[key].push_back(measurement);

    // Cleanup old data if necessary
    cleanup_old_historical_data();

    // Save updated historical data
    save_historical_data();

    // Check for regression
    auto baseline_it = baseline_data_.find(key);
    if (baseline_it != baseline_data_.end()) {
        if (is_regression_detected(measurement, baseline_it->second)) {
            RegressionResult regression;
            regression.test_name = measurement.test_name;
            regression.algorithm_name = measurement.algorithm_name;
            regression.metric_type = measurement.metric_type;
            regression.has_regression = true;
            regression.regression_percentage = calculate_regression_percentage(measurement, baseline_it->second);
            regression.current_value = measurement.value;
            regression.baseline_value = baseline_it->second.mean_value;
            regression.threshold_percentage = config_.regression_threshold;
            regression.severity = determine_regression_severity(regression.regression_percentage);
            regression.detection_time = std::chrono::system_clock::now();
            regression.recommendation = "Investigate performance degradation in " + measurement.algorithm_name;

            generate_alert(regression);
        }
    }
}

std::vector<RegressionResult> PerformanceRegressionSystem::check_regressions() {
    std::vector<RegressionResult> regressions;

    if (!initialized_) {
        std::cerr << "Performance system not initialized\n";
        return regressions;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    // Check all recent measurements against baselines
    for (const auto& [key, measurements] : historical_data_) {
        if (measurements.empty()) {
            continue;
        }

        // Get the most recent measurement
        const auto& recent_measurement = measurements.back();
        auto baseline_it = baseline_data_.find(key);

        if (baseline_it != baseline_data_.end()) {
            if (is_regression_detected(recent_measurement, baseline_it->second)) {
                RegressionResult regression;
                regression.test_name = recent_measurement.test_name;
                regression.algorithm_name = recent_measurement.algorithm_name;
                regression.metric_type = recent_measurement.metric_type;
                regression.has_regression = true;
                regression.regression_percentage = calculate_regression_percentage(recent_measurement, baseline_it->second);
                regression.current_value = recent_measurement.value;
                regression.baseline_value = baseline_it->second.mean_value;
                regression.threshold_percentage = config_.regression_threshold;
                regression.severity = determine_regression_severity(regression.regression_percentage);
                regression.detection_time = std::chrono::system_clock::now();
                regression.recommendation = "Investigate performance degradation in " + recent_measurement.algorithm_name;

                regressions.push_back(regression);
            }
        }
    }

    return regressions;
}

std::vector<TrendAnalysis> PerformanceRegressionSystem::analyze_trends() {
    std::vector<TrendAnalysis> trends;

    if (!initialized_ || !config_.enable_statistical_analysis) {
        return trends;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    for (const auto& [key, measurements] : historical_data_) {
        if (measurements.size() < 5) {  // Need at least 5 samples for trend analysis
            continue;
        }

        // Parse key to extract test and algorithm names
        size_t first_sep = key.find("::");
        size_t second_sep = key.find("::", first_sep + 2);
        if (first_sep == std::string::npos || second_sep == std::string::npos) {
            continue;
        }

        std::string test_name = key.substr(0, first_sep);
        std::string algorithm_name = key.substr(first_sep + 2, second_sep - first_sep - 2);
        PerformanceMetric metric_type = static_cast<PerformanceMetric>(std::stoi(key.substr(second_sep + 2)));

        TrendAnalysis trend = calculate_trend(measurements);
        trend.test_name = test_name;
        trend.algorithm_name = algorithm_name;
        trend.metric_type = metric_type;
        trend.historical_data = measurements;

        // Determine trend direction
        if (std::abs(trend.trend_slope) < 0.01) {
            trend.trend_direction = "stable";
        } else if (trend.trend_slope > 0) {
            trend.trend_direction = "degrading";
        } else {
            trend.trend_direction = "improving";
        }

        trends.push_back(trend);
    }

    return trends;
}

bool PerformanceRegressionSystem::update_baseline(const std::vector<PerformanceMeasurement>& measurements) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    // Group measurements by key
    std::unordered_map<std::string, std::vector<PerformanceMeasurement>> grouped_measurements;
    for (const auto& measurement : measurements) {
        std::string key = generate_measurement_key(measurement.test_name,
                                                  measurement.algorithm_name,
                                                  measurement.metric_type);
        grouped_measurements[key].push_back(measurement);
    }

    // Update baseline for each group
    for (const auto& [key, key_measurements] : grouped_measurements) {
        if (key_measurements.size() < config_.min_samples_for_baseline) {
            continue;
        }

        // Calculate statistics
        double sum = 0.0;
        double min_val = std::numeric_limits<double>::max();
        double max_val = std::numeric_limits<double>::lowest();

        for (const auto& measurement : key_measurements) {
            sum += measurement.value;
            min_val = std::min(min_val, measurement.value);
            max_val = std::max(max_val, measurement.value);
        }

        double mean = sum / key_measurements.size();

        // Calculate standard deviation
        double variance = 0.0;
        for (const auto& measurement : key_measurements) {
            variance += std::pow(measurement.value - mean, 2);
        }
        variance /= key_measurements.size();
        double std_dev = std::sqrt(variance);

        // Update baseline
        PerformanceBaseline& baseline = baseline_data_[key];
        if (key_measurements.size() > 0) {
            baseline.test_name = key_measurements[0].test_name;
            baseline.algorithm_name = key_measurements[0].algorithm_name;
            baseline.metric_type = key_measurements[0].metric_type;
        }
        baseline.mean_value = mean;
        baseline.standard_deviation = std_dev;
        baseline.min_value = min_val;
        baseline.max_value = max_val;
        baseline.sample_count = key_measurements.size();
        baseline.baseline_date = std::chrono::system_clock::now();
        baseline.hardware_config = get_hardware_fingerprint();
        baseline.software_version = "1.0.0";  // TODO: Get actual version
    }

    return save_baseline();
}

bool PerformanceRegressionSystem::load_baseline() {
    try {
        std::ifstream file(config_.baseline_file);
        if (!file.is_open()) {
            std::cout << "Baseline file not found, starting with empty baseline\n";
            return false;
        }

        json j;
        file >> j;

        baseline_data_.clear();
        for (const auto& item : j.items()) {
            baseline_data_[item.key()] = deserialize_baseline(item.value());
        }

        std::cout << "Loaded baseline data for " << baseline_data_.size() << " metrics\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to load baseline: " << e.what() << "\n";
        return false;
    }
}

bool PerformanceRegressionSystem::save_baseline() const {
    try {
        json j;
        for (const auto& [key, baseline] : baseline_data_) {
            j[key] = serialize_baseline(baseline);
        }

        std::ofstream file(config_.baseline_file);
        file << std::setw(4) << j << std::endl;

        std::cout << "Saved baseline data for " << baseline_data_.size() << " metrics\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to save baseline: " << e.what() << "\n";
        return false;
    }
}

bool PerformanceRegressionSystem::load_historical_data() {
    try {
        std::ifstream file(config_.historical_data_file);
        if (!file.is_open()) {
            std::cout << "Historical data file not found, starting empty\n";
            return false;
        }

        json j;
        file >> j;

        historical_data_.clear();
        for (const auto& item : j.items()) {
            std::vector<PerformanceMeasurement> measurements;
            for (const auto& measurement_json : item.value()) {
                measurements.push_back(deserialize_measurement(measurement_json));
            }
            historical_data_[item.key()] = measurements;
        }

        std::cout << "Loaded historical data for " << historical_data_.size() << " metrics\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to load historical data: " << e.what() << "\n";
        return false;
    }
}

bool PerformanceRegressionSystem::save_historical_data() const {
    try {
        json j;
        for (const auto& [key, measurements] : historical_data_) {
            json measurements_json;
            for (const auto& measurement : measurements) {
                measurements_json.push_back(serialize_measurement(measurement));
            }
            j[key] = measurements_json;
        }

        std::ofstream file(config_.historical_data_file);
        file << std::setw(4) << j << std::endl;

        std::cout << "Saved historical data for " << historical_data_.size() << " metrics\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to save historical data: " << e.what() << "\n";
        return false;
    }
}

std::string PerformanceRegressionSystem::generate_report(bool include_trends) {
    if (!initialized_) {
        return "";
    }

    std::string report_file = config_.report_directory + "/performance_report_" +
                             std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) + ".html";

    try {
        std::ofstream file(report_file);

        // HTML header
        file << "<!DOCTYPE html>\n"
             << "<html>\n<head>\n"
             << "<title>TurboSnail Performance Report</title>\n"
             << "<style>\n"
             << "body { font-family: Arial, sans-serif; margin: 20px; }\n"
             << ".header { background-color: #f0f0f0; padding: 20px; border-radius: 5px; }\n"
             << ".section { margin: 20px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }\n"
             << ".regression { background-color: #fff3cd; border-color: #ffeaa7; }\n"
             << ".improvement { background-color: #d4edda; border-color: #c3e6cb; }\n"
             << ".stable { background-color: #e2e3e5; border-color: #d6d8db; }\n"
             << "table { width: 100%; border-collapse: collapse; }\n"
             << "th, td { padding: 8px; text-align: left; border-bottom: 1px solid #ddd; }\n"
             << "th { background-color: #f2f2f2; }\n"
             << "</style>\n</head>\n<body>\n";

        // Header
        file << "<div class=\"header\">\n"
             << "<h1>TurboSnail Performance Report</h1>\n"
             << "<p>Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "</p>\n"
             << "<p>Hardware: " << get_hardware_fingerprint() << "</p>\n"
             << "</div>\n";

        // Regression analysis
        auto regressions = check_regressions();
        if (!regressions.empty()) {
            file << "<div class=\"section regression\">\n"
                 << "<h2>Performance Regressions Detected</h2>\n"
                 << "<table>\n"
                 << "<tr><th>Algorithm</th><th>Metric</th><th>Regression</th><th>Severity</th></tr>\n";

            for (const auto& regression : regressions) {
                file << "<tr><td>" << regression.algorithm_name << "</td>"
                     << "<td>" << static_cast<int>(regression.metric_type) << "</td>"
                     << "<td>" << std::fixed << std::setprecision(1) << regression.regression_percentage << "%</td>"
                     << "<td>" << regression.severity << "</td></tr>\n";
            }

            file << "</table>\n"
                 << "</div>\n";
        }

        // Trend analysis
        if (include_trends) {
            auto trends = analyze_trends();
            if (!trends.empty()) {
                file << "<div class=\"section\">\n"
                     << "<h2>Performance Trends</h2>\n"
                     << "<table>\n"
                     << "<tr><th>Algorithm</th><th>Trend</th><th>Confidence</th><th>Direction</th></tr>\n";

                for (const auto& trend : trends) {
                    std::string trend_class = trend.trend_direction == "improving" ? "improvement" :
                                           trend.trend_direction == "degrading" ? "regression" : "stable";

                    file << "<tr class=\"" << trend_class << "\"><td>" << trend.algorithm_name << "</td>"
                         << "<td>" << std::fixed << std::setprecision(3) << trend.trend_slope << "</td>"
                         << "<td>" << std::fixed << std::setprecision(1) << (trend.confidence_level * 100) << "%</td>"
                         << "<td>" << trend.trend_direction << "</td></tr>\n";
                }

                file << "</table>\n"
                     << "</div>\n";
            }
        }

        // Summary statistics
        file << "<div class=\"section\">\n"
             << "<h2>Summary Statistics</h2>\n"
             << "<p>Baseline metrics: " << baseline_data_.size() << "</p>\n"
             << "<p>Historical data points: ";
        size_t total_data_points = 0;
        for (const auto& [key, measurements] : historical_data_) {
            total_data_points += measurements.size();
        }
        file << total_data_points << "</p>\n"
             << "<p>Regression threshold: " << config_.regression_threshold << "%</p>\n"
             << "</div>\n";

        file << "</body>\n</html>\n";

        std::cout << "Performance report generated: " << report_file << "\n";
        return report_file;
    } catch (const std::exception& e) {
        std::cerr << "Failed to generate performance report: " << e.what() << "\n";
        return "";
    }
}

void PerformanceRegressionSystem::clear_data() {
    std::lock_guard<std::mutex> lock(data_mutex_);
    baseline_data_.clear();
    historical_data_.clear();
}

// Private helper methods
std::string PerformanceRegressionSystem::generate_measurement_key(const std::string& test_name,
                                                                  const std::string& algorithm_name,
                                                                  PerformanceMetric metric_type) const {
    return test_name + "::" + algorithm_name + "::" + std::to_string(static_cast<int>(metric_type));
}

bool PerformanceRegressionSystem::is_regression_detected(const PerformanceMeasurement& measurement,
                                                         const PerformanceBaseline& baseline) const {
    double regression_percentage = calculate_regression_percentage(measurement, baseline);
    return regression_percentage > config_.regression_threshold;
}

double PerformanceRegressionSystem::calculate_regression_percentage(const PerformanceMeasurement& measurement,
                                                                   const PerformanceBaseline& baseline) const {
    if (baseline.mean_value == 0.0) {
        return 0.0;
    }
    return ((measurement.value - baseline.mean_value) / baseline.mean_value) * 100.0;
}

std::string PerformanceRegressionSystem::determine_regression_severity(double regression_percentage) const {
    if (regression_percentage > 50.0) {
        return "critical";
    } else if (regression_percentage > 20.0) {
        return "high";
    } else if (regression_percentage > 10.0) {
        return "medium";
    } else {
        return "low";
    }
}

TrendAnalysis PerformanceRegressionSystem::calculate_trend(const std::vector<PerformanceMeasurement>& measurements) const {
    TrendAnalysis trend;

    if (measurements.size() < 2) {
        return trend;
    }

    // Extract time and value data
    std::vector<double> time_values;
    std::vector<double> performance_values;

    auto start_time = measurements.front().timestamp;
    for (const auto& measurement : measurements) {
        double time_diff = std::chrono::duration<double>(
            measurement.timestamp - start_time).count();
        time_values.push_back(time_diff);
        performance_values.push_back(measurement.value);
    }

    // Calculate trend slope
    trend.trend_slope = calculate_slope(time_values, performance_values);
    trend.correlation_coefficient = calculate_correlation(time_values, performance_values);
    trend.is_significant = is_significant_trend(trend.correlation_coefficient, measurements.size());
    trend.confidence_level = std::abs(trend.correlation_coefficient);

    return trend;
}

double PerformanceRegressionSystem::calculate_correlation(const std::vector<double>& x, const std::vector<double>& y) const {
    if (x.size() != y.size() || x.empty()) {
        return 0.0;
    }

    double mean_x = std::accumulate(x.begin(), x.end(), 0.0) / x.size();
    double mean_y = std::accumulate(y.begin(), y.end(), 0.0) / y.size();

    double numerator = 0.0;
    double sum_sq_x = 0.0;
    double sum_sq_y = 0.0;

    for (size_t i = 0; i < x.size(); ++i) {
        double diff_x = x[i] - mean_x;
        double diff_y = y[i] - mean_y;
        numerator += diff_x * diff_y;
        sum_sq_x += diff_x * diff_x;
        sum_sq_y += diff_y * diff_y;
    }

    double denominator = std::sqrt(sum_sq_x * sum_sq_y);
    if (denominator == 0.0) {
        return 0.0;
    }

    return numerator / denominator;
}

double PerformanceRegressionSystem::calculate_slope(const std::vector<double>& x, const std::vector<double>& y) const {
    if (x.size() != y.size() || x.empty()) {
        return 0.0;
    }

    double mean_x = std::accumulate(x.begin(), x.end(), 0.0) / x.size();
    double mean_y = std::accumulate(y.begin(), y.end(), 0.0) / y.size();

    double numerator = 0.0;
    double denominator = 0.0;

    for (size_t i = 0; i < x.size(); ++i) {
        double diff_x = x[i] - mean_x;
        double diff_y = y[i] - mean_y;
        numerator += diff_x * diff_y;
        denominator += diff_x * diff_x;
    }

    if (denominator == 0.0) {
        return 0.0;
    }

    return numerator / denominator;
}

bool PerformanceRegressionSystem::is_significant_trend(double correlation, size_t sample_size) const {
    if (sample_size < 3) {
        return false;
    }

    // Simple significance test based on correlation strength and sample size
    double threshold = 2.0 / std::sqrt(sample_size);
    return std::abs(correlation) > threshold;
}

void PerformanceRegressionSystem::cleanup_old_historical_data() {
    for (auto& [key, measurements] : historical_data_) {
        while (measurements.size() > config_.max_historical_samples) {
            measurements.erase(measurements.begin());
        }
    }
}

void PerformanceRegressionSystem::generate_alert(const RegressionResult& regression) {
    if (!config_.generate_alerts) {
        return;
    }

    std::cout << "\n🚨 PERFORMANCE REGRESSION ALERT 🚨\n"
             << "Algorithm: " << regression.algorithm_name << "\n"
             << "Metric: " << static_cast<int>(regression.metric_type) << "\n"
             << "Regression: " << std::fixed << std::setprecision(1) << regression.regression_percentage << "%\n"
             << "Severity: " << regression.severity << "\n"
             << "Current value: " << regression.current_value << "\n"
             << "Baseline value: " << regression.baseline_value << "\n"
             << "Recommendation: " << regression.recommendation << "\n"
             << "Detection time: " << std::chrono::system_clock::to_time_t(regression.detection_time) << "\n"
             << "=======================================\n";
}

std::string PerformanceRegressionSystem::get_hardware_fingerprint() const {
    std::ostringstream oss;

#ifdef _WIN32
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    oss << "RAM:" << (memInfo.ullTotalPhys / (1024 * 1024)) << "MB;";

    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    oss << "Cores:" << sysInfo.dwNumberOfProcessors << ";";
#elif defined(__linux__)
    std::ifstream meminfo("/proc/meminfo");
    std::string line;
    while (std::getline(meminfo, line)) {
        if (line.find("MemTotal:") == 0) {
            size_t space = line.find(' ');
            size_t kb = line.find(" kB");
            std::string mem_str = line.substr(space + 1, kb - space - 1);
            oss << "RAM:" << (std::stol(mem_str) / 1024) << "MB;";
            break;
        }
    }
    oss << "Cores:" << std::thread::hardware_concurrency() << ";";
#elif defined(__APPLE__)
    // Mac OS implementation
    oss << "Cores:" << std::thread::hardware_concurrency() << ";";
#endif

    return oss.str();
}

json PerformanceRegressionSystem::serialize_baseline(const PerformanceBaseline& baseline) const {
    json j;
    j["test_name"] = baseline.test_name;
    j["algorithm_name"] = baseline.algorithm_name;
    j["metric_type"] = static_cast<int>(baseline.metric_type);
    j["mean_value"] = baseline.mean_value;
    j["standard_deviation"] = baseline.standard_deviation;
    j["min_value"] = baseline.min_value;
    j["max_value"] = baseline.max_value;
    j["sample_count"] = baseline.sample_count;
    j["baseline_date"] = std::chrono::system_clock::to_time_t(baseline.baseline_date);
    j["hardware_config"] = baseline.hardware_config;
    j["software_version"] = baseline.software_version;
    return j;
}

PerformanceBaseline PerformanceRegressionSystem::deserialize_baseline(const json& j) const {
    PerformanceBaseline baseline;
    baseline.test_name = j.value("test_name", "");
    baseline.algorithm_name = j.value("algorithm_name", "");
    baseline.metric_type = static_cast<PerformanceMetric>(j.value("metric_type", 0));
    baseline.mean_value = j.value("mean_value", 0.0);
    baseline.standard_deviation = j.value("standard_deviation", 0.0);
    baseline.min_value = j.value("min_value", 0.0);
    baseline.max_value = j.value("max_value", 0.0);
    baseline.sample_count = j.value("sample_count", 0);
    baseline.baseline_date = std::chrono::system_clock::from_time_t(j.value("baseline_date", 0));
    baseline.hardware_config = j.value("hardware_config", "");
    baseline.software_version = j.value("software_version", "");
    return baseline;
}

json PerformanceRegressionSystem::serialize_measurement(const PerformanceMeasurement& measurement) const {
    json j;
    j["test_name"] = measurement.test_name;
    j["algorithm_name"] = measurement.algorithm_name;
    j["metric_type"] = static_cast<int>(measurement.metric_type);
    j["value"] = measurement.value;
    j["timestamp"] = std::chrono::system_clock::to_time_t(measurement.timestamp);
    j["hardware_config"] = measurement.hardware_config;
    j["software_version"] = measurement.software_version;

    json metadata_json;
    for (const auto& [key, value] : measurement.metadata) {
        metadata_json[key] = value;
    }
    j["metadata"] = metadata_json;

    return j;
}

PerformanceMeasurement PerformanceRegressionSystem::deserialize_measurement(const json& j) const {
    PerformanceMeasurement measurement;
    measurement.test_name = j.value("test_name", "");
    measurement.algorithm_name = j.value("algorithm_name", "");
    measurement.metric_type = static_cast<PerformanceMetric>(j.value("metric_type", 0));
    measurement.value = j.value("value", 0.0);
    measurement.timestamp = std::chrono::system_clock::from_time_t(j.value("timestamp", 0));
    measurement.hardware_config = j.value("hardware_config", "");
    measurement.software_version = j.value("software_version", "");

    if (j.contains("metadata")) {
        for (const auto& item : j["metadata"].items()) {
            measurement.metadata[item.key()] = item.value();
        }
    }

    return measurement;
}

// PerformanceTimer implementation
PerformanceTimer::PerformanceTimer(const std::string& test_name,
                                   const std::string& algorithm_name,
                                   PerformanceRegressionSystem& regression_system)
    : test_name_(test_name),
      algorithm_name_(algorithm_name),
      regression_system_(regression_system),
      start_time_(std::chrono::high_resolution_clock::now()) {
}

PerformanceTimer::~PerformanceTimer() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time_);

    PerformanceMeasurement measurement;
    measurement.test_name = test_name_;
    measurement.algorithm_name = algorithm_name_;
    measurement.metric_type = PerformanceMetric::EXECUTION_TIME;
    measurement.value = duration.count() / 1000.0;  // Convert to milliseconds
    measurement.timestamp = std::chrono::system_clock::now();
    measurement.metadata = metadata_;

    regression_system_.record_measurement(measurement);
}

void PerformanceTimer::add_metadata(const std::string& key, const std::string& value) {
    metadata_[key] = value;
}

double PerformanceTimer::get_elapsed_ms() const {
    auto current_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(current_time - start_time_);
    return duration.count() / 1000.0;
}

// MemoryTracker implementation
MemoryTracker::MemoryTracker(const std::string& test_name,
                             const std::string& algorithm_name,
                             PerformanceRegressionSystem& regression_system)
    : test_name_(test_name),
      algorithm_name_(algorithm_name),
      regression_system_(regression_system),
      initial_memory_mb_(get_current_memory_usage_mb()) {
}

MemoryTracker::~MemoryTracker() {
    double final_memory = get_current_memory_usage_mb();
    double memory_used = final_memory - initial_memory_mb_;

    PerformanceMeasurement measurement;
    measurement.test_name = test_name_;
    measurement.algorithm_name = algorithm_name_;
    measurement.metric_type = PerformanceMetric::MEMORY_USAGE;
    measurement.value = memory_used;
    measurement.timestamp = std::chrono::system_clock::now();

    regression_system_.record_measurement(measurement);
}

double MemoryTracker::get_current_memory_usage_mb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / (1024.0 * 1024.0);
    }
#elif defined(__linux__)
    std::ifstream file("/proc/self/status");
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("VmRSS:") == 0) {
            size_t space = line.find(' ');
            size_t kb = line.find(" kB");
            std::string mem_str = line.substr(space + 1, kb - space - 1);
            return std::stol(mem_str) / 1024.0;
        }
    }
#elif defined(__APPLE__)
    struct mach_task_basic_info info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count) == KERN_SUCCESS) {
        return info.resident_size / (1024.0 * 1024.0);
    }
#endif
    return 0.0;
}

// Global system functions
bool initialize_performance_system(const PerformanceMonitoringConfig& config) {
    g_performance_system = std::make_unique<PerformanceRegressionSystem>(config);
    return g_performance_system->initialize();
}

PerformanceRegressionSystem& get_performance_system() {
    if (!g_performance_system) {
        throw std::runtime_error("Performance system not initialized");
    }
    return *g_performance_system;
}

} // namespace qa
} // namespace turbo_snail