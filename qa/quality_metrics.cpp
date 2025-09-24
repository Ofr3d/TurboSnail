/**
 * @file quality_metrics.cpp
 * @brief Implementation of quality metrics collection and analysis
 */

#include "quality_metrics.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace qa {

// MetricsUtils implementation
double MetricsUtils::calculate_code_quality_score(const CodeQualityMetrics& metrics) {
    double score = 0.0;

    // Test coverage (40% of score)
    double coverage_score = (metrics.unit_test_coverage + metrics.integration_test_coverage) / 2.0;
    score += coverage_score * 0.4;

    // Complexity (25% of score)
    double complexity_score = 100.0;
    if (metrics.max_function_complexity > 15) complexity_score -= 20.0;
    else if (metrics.max_function_complexity > 10) complexity_score -= 10.0;
    if (metrics.average_cyclomatic_complexity > 8.0) complexity_score -= 15.0;
    complexity_score = std::max(0.0, complexity_score);
    score += complexity_score * 0.25;

    // Duplication (15% of score)
    double duplication_score = 100.0 - (metrics.code_duplication_percentage * 10);
    duplication_score = std::max(0.0, duplication_score);
    score += duplication_score * 0.15;

    // Documentation (10% of score)
    score += metrics.documentation_coverage * 0.1;

    // Style and static analysis (10% of score)
    double style_score = 100.0;
    style_score -= metrics.style_violations * 2.0;
    style_score -= metrics.compilation_warnings * 1.0;
    style_score -= metrics.static_analysis_issues * 3.0;
    style_score = std::max(0.0, style_score);
    score += style_score * 0.1;

    return std::min(100.0, std::max(0.0, score));
}

double MetricsUtils::calculate_performance_score(const PerformanceMetrics& metrics) {
    double score = 100.0;

    // Deductions for performance issues
    if (metrics.slicing_speed_triangles_per_sec < 10000) score -= 20.0;
    if (metrics.average_slicing_time_ms > 1000) score -= 15.0;
    if (metrics.peak_memory_usage_mb > 1024) score -= 25.0;
    if (metrics.memory_efficiency_ratio < 0.7) score -= 15.0;
    if (metrics.gpu_utilization_percentage < 60.0) score -= 10.0;
    if (metrics.thread_utilization_percentage < 70.0) score -= 10.0;

    return std::max(0.0, score);
}

double MetricsUtils::calculate_reliability_score(const ReliabilityMetrics& metrics) {
    double score = 100.0;

    // Crash rate impact (40% of score)
    score -= metrics.crash_rate * 50.0;  // Each crash per 1000 runs = 50 point deduction

    // Error recovery (30% of score)
    score -= (100.0 - metrics.error_recovery_rate) * 0.3;

    // Edge case coverage (20% of score)
    score -= (100.0 - metrics.edge_case_coverage_percentage) * 0.2;

    // Load stability (10% of score)
    score -= (1.0 - metrics.load_stability_factor) * 10.0;

    return std::max(0.0, score);
}

double MetricsUtils::calculate_security_score(const SecurityMetrics& metrics) {
    double score = 100.0;

    // Critical vulnerabilities (automatic failure if present)
    if (metrics.critical_vulnerabilities > 0) return 0.0;

    // High vulnerabilities (major deductions)
    score -= metrics.high_vulnerabilities * 25.0;

    // Medium vulnerabilities (moderate deductions)
    score -= metrics.medium_vulnerabilities * 10.0;

    // Low vulnerabilities (minor deductions)
    score -= metrics.low_vulnerabilities * 2.0;

    // Input validation (bonus if perfect)
    if (metrics.input_validation_success_rate >= 100.0) score += 5.0;

    // Buffer safety (bonus if perfect)
    if (metrics.buffer_safety_rate >= 100.0) score += 5.0;

    return std::max(0.0, score);
}

double MetricsUtils::calculate_trend(const std::vector<double>& values) {
    if (values.size() < 2) return 0.0;

    // Simple linear regression to determine trend
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;
    int n = static_cast<int>(values.size());

    for (int i = 0; i < n; ++i) {
        sum_x += i;
        sum_y += values[i];
        sum_xy += i * values[i];
        sum_x2 += i * i;
    }

    double denominator = n * sum_x2 - sum_x * sum_x;
    if (std::abs(denominator) < 1e-10) return 0.0;

    double slope = (n * sum_xy - sum_x * sum_y) / denominator;
    return slope;
}

bool MetricsUtils::is_regression(const std::vector<double>& values, double threshold) {
    if (values.size() < 2) return false;

    // Compare most recent value with average of previous values
    double current = values.back();
    if (values.size() < 3) return false;

    // Calculate average of all but the most recent value
    double sum = std::accumulate(values.begin(), values.end() - 1, 0.0);
    double average = sum / (values.size() - 1);

    double change = ((current - average) / average) * 100.0;
    return change < -threshold;
}

double MetricsUtils::calculate_stability(const std::vector<double>& values) {
    if (values.size() < 2) return 100.0;

    // Calculate coefficient of variation (lower = more stable)
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();

    if (std::abs(mean) < 1e-10) return 100.0;

    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }
    variance /= values.size();

    double std_dev = std::sqrt(variance);
    double coefficient_of_variation = (std_dev / std::abs(mean)) * 100.0;

    // Convert to stability score (inverse of coefficient of variation)
    double stability = std::max(0.0, 100.0 - coefficient_of_variation);
    return stability;
}

double MetricsUtils::compare_metrics(const QualityMetrics& current, const QualityMetrics& baseline) {
    double current_score = current.overall_quality_score;
    double baseline_score = baseline.overall_quality_score;

    if (std::abs(baseline_score) < 1e-10) return 0.0;

    return ((current_score - baseline_score) / baseline_score) * 100.0;
}

std::vector<std::string> MetricsUtils::find_regressions(const QualityMetrics& current, const QualityMetrics& baseline) {
    std::vector<std::string> regressions;

    // Check overall score
    if (current.overall_quality_score < baseline.overall_quality_score * 0.95) {
        regressions.push_back("Overall quality score regression");
    }

    // Check performance metrics
    if (current.performance.average_slicing_time_ms > baseline.performance.average_slicing_time_ms * 1.1) {
        regressions.push_back("Slicing performance regression");
    }

    // Check memory usage
    if (current.performance.peak_memory_usage_mb > baseline.performance.peak_memory_usage_mb * 1.2) {
        regressions.push_back("Memory usage regression");
    }

    // Check reliability
    if (current.reliability.crash_rate > baseline.reliability.crash_rate * 2.0) {
        regressions.push_back("Crash rate regression");
    }

    // Check security
    if (current.security.critical_vulnerabilities > baseline.security.critical_vulnerabilities) {
        regressions.push_back("Security regression - new critical vulnerabilities");
    }

    return regressions;
}

std::string MetricsUtils::format_metric_value(double value, const std::string& unit) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value << " " << unit;
    return oss.str();
}

std::string MetricsUtils::format_score(double score) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << score << "/100";
    return oss.str();
}

std::string MetricsUtils::format_timestamp(const std::chrono::system_clock::time_point& time) {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// RealTimeMetricsCollector implementation
class RealTimeMetricsCollector::Impl {
public:
    Impl() : running_(false), collection_interval_(std::chrono::milliseconds(1000)) {}

    void start_collection() {
        running_ = true;
        collection_thread_ = std::thread(&Impl::collection_loop, this);
    }

    void stop_collection() {
        running_ = false;
        if (collection_thread_.joinable()) {
            collection_thread_.join();
        }
    }

    void collection_loop() {
        while (running_) {
            try {
                QualityMetrics metrics = collect_current_metrics();
                {
                    std::lock_guard<std::mutex> lock(metrics_mutex_);
                    current_metrics_ = metrics;
                    metrics_history_.push_back(metrics);

                    // Keep only last 1000 measurements
                    if (metrics_history_.size() > 1000) {
                        metrics_history_.pop_front();
                    }
                }

                std::this_thread::sleep_for(collection_interval_);
            } catch (const std::exception& e) {
                std::cerr << "Error in metrics collection: " << e.what() << std::endl;
            }
        }
    }

    QualityMetrics collect_current_metrics() {
        QualityMetrics metrics;
        metrics.collection_time = std::chrono::system_clock::now();
        metrics.test_run_id = generate_test_run_id();

        // TODO: Implement actual metrics collection from system
        // For now, use placeholder values
        metrics.code_quality.unit_test_coverage = 95.0;
        metrics.code_quality.integration_test_coverage = 90.0;
        metrics.code_quality.average_cyclomatic_complexity = 6.5;
        metrics.code_quality.max_function_complexity = 12;
        metrics.code_quality.code_duplication_percentage = 2.1;

        metrics.performance.slicing_speed_triangles_per_sec = 25000;
        metrics.performance.average_slicing_time_ms = 45.0;
        metrics.performance.peak_memory_usage_mb = 512;
        metrics.performance.memory_efficiency_ratio = 0.85;
        metrics.performance.gpu_utilization_percentage = 85.0;

        metrics.reliability.crash_rate = 0.0;
        metrics.reliability.error_recovery_rate = 100.0;
        metrics.reliability.edge_case_coverage_percentage = 98.0;
        metrics.reliability.load_stability_factor = 0.98;

        metrics.security.critical_vulnerabilities = 0;
        metrics.security.high_vulnerabilities = 0;
        metrics.security.medium_vulnerabilities = 1;
        metrics.security.low_vulnerabilities = 3;
        metrics.security.input_validation_success_rate = 100.0;
        metrics.security.buffer_safety_rate = 100.0;

        // Calculate scores
        metrics.code_quality_score = MetricsUtils::calculate_code_quality_score(metrics.code_quality);
        metrics.performance_score = MetricsUtils::calculate_performance_score(metrics.performance);
        metrics.reliability_score = MetricsUtils::calculate_reliability_score(metrics.reliability);
        metrics.security_score = MetricsUtils::calculate_security_score(metrics.security);

        // Calculate overall score (weighted average)
        metrics.overall_quality_score =
            metrics.code_quality_score * 0.3 +
            metrics.performance_score * 0.3 +
            metrics.reliability_score * 0.25 +
            metrics.security_score * 0.15;

        return metrics;
    }

    std::string generate_test_run_id() {
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count();
        return "qa_" + std::to_string(timestamp);
    }

    std::atomic<bool> running_;
    std::chrono::milliseconds collection_interval_;
    std::thread collection_thread_;
    std::mutex metrics_mutex_;
    QualityMetrics current_metrics_;
    std::deque<QualityMetrics> metrics_history_;
};

RealTimeMetricsCollector::RealTimeMetricsCollector() : impl_(std::make_unique<Impl>()) {}
RealTimeMetricsCollector::~RealTimeMetricsCollector() = default;

CodeQualityMetrics RealTimeMetricsCollector::collect_code_quality_metrics() {
    auto metrics = collect_all_metrics();
    return metrics.code_quality;
}

PerformanceMetrics RealTimeMetricsCollector::collect_performance_metrics() {
    auto metrics = collect_all_metrics();
    return metrics.performance;
}

ReliabilityMetrics RealTimeMetricsCollector::collect_reliability_metrics() {
    auto metrics = collect_all_metrics();
    return metrics.reliability;
}

SecurityMetrics RealTimeMetricsCollector::collect_security_metrics() {
    auto metrics = collect_all_metrics();
    return metrics.security;
}

QualityMetrics RealTimeMetricsCollector::collect_all_metrics() {
    std::lock_guard<std::mutex> lock(impl_->metrics_mutex_);
    return impl_->current_metrics_;
}

void RealTimeMetricsCollector::start_monitoring() {
    impl_->start_collection();
}

void RealTimeMetricsCollector::stop_monitoring() {
    impl_->stop_collection();
}

bool RealTimeMetricsCollector::is_monitoring() const {
    return impl_->running_;
}

QualityMetrics RealTimeMetricsCollector::get_current_metrics() const {
    std::lock_guard<std::mutex> lock(impl_->metrics_mutex_);
    return impl_->current_metrics_;
}

std::vector<QualityMetrics> RealTimeMetricsCollector::get_historical_metrics(int days) const {
    std::lock_guard<std::mutex> lock(impl_->metrics_mutex_);

    auto cutoff_time = std::chrono::system_clock::now() - std::chrono::hours(24 * days);
    std::vector<QualityMetrics> result;

    for (const auto& metrics : impl_->metrics_history_) {
        if (metrics.collection_time >= cutoff_time) {
            result.push_back(metrics);
        }
    }

    return result;
}

bool RealTimeMetricsCollector::save_metrics(const QualityMetrics& metrics) {
    try {
        std::ofstream file("qa_metrics_" + metrics.test_run_id + ".json");
        if (!file.is_open()) return false;

        // TODO: Implement JSON serialization
        file << "Test Run ID: " << metrics.test_run_id << std::endl;
        file << "Overall Score: " << metrics.overall_quality_score << std::endl;
        file << "Collection Time: " << MetricsUtils::format_timestamp(metrics.collection_time) << std::endl;

        file.close();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving metrics: " << e.what() << std::endl;
        return false;
    }
}

bool RealTimeMetricsCollector::load_metrics(const std::string& filename) {
    // TODO: Implement metrics loading from file
    return false;
}

double RealTimeMetricsCollector::calculate_quality_score(const QualityMetrics& metrics) {
    return metrics.overall_quality_score;
}

std::vector<std::string> RealTimeMetricsCollector::analyze_trends(const std::vector<QualityMetrics>& history) {
    std::vector<std::string> analysis;

    if (history.size() < 5) {
        analysis.push_back("Insufficient data for trend analysis (need at least 5 data points)");
        return analysis;
    }

    // Extract quality scores for trend analysis
    std::vector<double> quality_scores;
    for (const auto& metrics : history) {
        quality_scores.push_back(metrics.overall_quality_score);
    }

    double trend = MetricsUtils::calculate_trend(quality_scores);

    if (trend > 1.0) {
        analysis.push_back("Quality score is improving (trend: +" + std::to_string(trend) + ")");
    } else if (trend < -1.0) {
        analysis.push_back("Quality score is declining (trend: " + std::to_string(trend) + ")");
    } else {
        analysis.push_back("Quality score is stable (trend: " + std::to_string(trend) + ")");
    }

    // Check for regressions
    if (MetricsUtils::is_regression(quality_scores, 5.0)) {
        analysis.push_back("Warning: Quality regression detected (>5% decline)");
    }

    // Calculate stability
    double stability = MetricsUtils::calculate_stability(quality_scores);
    analysis.push_back("Quality stability: " + std::to_string(stability) + "%");

    return analysis;
}

std::vector<std::string> RealTimeMetricsCollector::generate_recommendations(const QualityMetrics& metrics) {
    std::vector<std::string> recommendations;

    // Code quality recommendations
    if (metrics.code_quality.unit_test_coverage < 95.0) {
        recommendations.push_back("Increase unit test coverage to 95%+ (currently: " +
            std::to_string(metrics.code_quality.unit_test_coverage) + "%)");
    }

    if (metrics.code_quality.max_function_complexity > 10) {
        recommendations.push_back("Refactor functions with complexity > 10 (highest: " +
            std::to_string(metrics.code_quality.max_function_complexity) + ")");
    }

    if (metrics.code_quality.code_duplication_percentage > 3.0) {
        recommendations.push_back("Reduce code duplication below 3% (currently: " +
            std::to_string(metrics.code_quality.code_duplication_percentage) + "%)");
    }

    // Performance recommendations
    if (metrics.performance.peak_memory_usage_mb > 1024) {
        recommendations.push_back("Optimize memory usage (currently: " +
            std::to_string(metrics.performance.peak_memory_usage_mb) + "MB)");
    }

    if (metrics.performance.gpu_utilization_percentage < 70.0) {
        recommendations.push_back("Improve GPU utilization (currently: " +
            std::to_string(metrics.performance.gpu_utilization_percentage) + "%)");
    }

    // Security recommendations
    if (metrics.security.high_vulnerabilities > 0) {
        recommendations.push_back("Address " + std::to_string(metrics.security.high_vulnerabilities) +
            " high-severity security vulnerabilities");
    }

    if (metrics.security.medium_vulnerabilities > 2) {
        recommendations.push_back("Address " + std::to_string(metrics.security.medium_vulnerabilities) +
            " medium-severity security vulnerabilities");
    }

    if (recommendations.empty()) {
        recommendations.push_back("All quality metrics are within acceptable ranges");
    }

    return recommendations;
}

} // namespace qa
} // namespace turbo_snail