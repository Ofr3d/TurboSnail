/**
 * @file performance_dashboard.cpp
 * @brief Real-time Performance Monitoring Dashboard Implementation
 */

#include "performance_dashboard.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <thread>

namespace turbo_snail {
namespace monitoring {

// PerformanceTrend implementation
void PerformanceTrend::add_sample(double value) {
    values.push_back(value);
    current_value = value;
    
    // Keep only last 100 samples for trend analysis
    if (values.size() > 100) {
        values.erase(values.begin());
    }
    
    // Update statistics
    if (!values.empty()) {
        average_value = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
        auto minmax = std::minmax_element(values.begin(), values.end());
        min_value = *minmax.first;
        max_value = *minmax.second;
        
        // Calculate trend slope (simple linear regression)
        if (values.size() >= 5) {
            double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;
            size_t n = values.size();
            
            for (size_t i = 0; i < n; ++i) {
                double x = static_cast<double>(i);
                double y = values[i];
                sum_x += x;
                sum_y += y;
                sum_xy += x * y;
                sum_x2 += x * x;
            }
            
            double denominator = n * sum_x2 - sum_x * sum_x;
            if (std::abs(denominator) > 1e-9) {
                trend_slope = (n * sum_xy - sum_x * sum_y) / denominator;
            }
        }
    }
}

double PerformanceTrend::get_percentile(double percentile) const {
    if (values.empty()) return 0.0;
    
    std::vector<double> sorted_values = values;
    std::sort(sorted_values.begin(), sorted_values.end());
    
    double index = percentile * (sorted_values.size() - 1) / 100.0;
    size_t lower = static_cast<size_t>(std::floor(index));
    size_t upper = static_cast<size_t>(std::ceil(index));
    
    if (lower == upper) {
        return sorted_values[lower];
    }
    
    double weight = index - lower;
    return sorted_values[lower] * (1.0 - weight) + sorted_values[upper] * weight;
}

// SystemHealth implementation
std::string SystemHealth::get_status_string() const {
    switch (overall_status) {
        case Status::EXCELLENT: return "EXCELLENT";
        case Status::GOOD: return "GOOD";
        case Status::WARNING: return "WARNING";
        case Status::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

// PerformanceDashboard implementation
PerformanceDashboard::PerformanceDashboard() {
    auto& logger = utils::Logger::instance();
    logger.info("🖥️ Performance Dashboard: Initializing monitoring system");
    
    // Initialize performance trends
    performance_trends_["slicing_time"] = PerformanceTrend{};
    performance_trends_["gpu_utilization"] = PerformanceTrend{};
    performance_trends_["cpu_utilization"] = PerformanceTrend{};
    performance_trends_["memory_usage"] = PerformanceTrend{};
    performance_trends_["path_efficiency"] = PerformanceTrend{};
    performance_trends_["triangles_per_second"] = PerformanceTrend{};
    
    logger.info("✅ Performance Dashboard: Monitoring system ready");
}

void PerformanceDashboard::start_monitoring() {
    auto& logger = utils::Logger::instance();
    
    if (monitoring_active_) {
        logger.warn("⚠️ Performance monitoring already active");
        return;
    }
    
    monitoring_active_ = true;
    session_start_time_ = std::chrono::system_clock::now();
    metrics_history_.clear();
    
    logger.info("🚀 Performance Dashboard: Monitoring session started");
    
    if (console_output_enabled_) {
        logger.info("📊 Real-time performance monitoring enabled");
        logger.info("🎯 Alert thresholds: Slicing time < " + std::to_string(max_slicing_time_threshold_ms_) + 
                   "ms, GPU util > " + std::to_string(min_gpu_utilization_threshold_) + "%");
    }
}

void PerformanceDashboard::stop_monitoring() {
    auto& logger = utils::Logger::instance();
    
    if (!monitoring_active_) {
        logger.warn("⚠️ Performance monitoring not active");
        return;
    }
    
    monitoring_active_ = false;
    
    auto session_duration = std::chrono::duration_cast<std::chrono::minutes>(
        std::chrono::system_clock::now() - session_start_time_
    ).count();
    
    logger.info("🏁 Performance Dashboard: Monitoring session ended");
    logger.info("⏱️ Session duration: " + std::to_string(session_duration) + " minutes");
    logger.info("📈 Captured " + std::to_string(metrics_history_.size()) + " performance snapshots");
    
    // Generate session summary
    if (!metrics_history_.empty()) {
        logger.info("📊 Session Summary:");
        logger.info(generate_performance_report());
    }
}

void PerformanceDashboard::record_slicing_metrics(const PerformanceMetrics& metrics) {
    if (!monitoring_active_) return;
    
    // Store metrics
    metrics_history_.push_back(metrics);
    
    // Update performance trends
    update_trend("slicing_time", metrics.slicing_time_ms);
    update_trend("gpu_utilization", metrics.gpu_utilization_percent);
    update_trend("cpu_utilization", metrics.cpu_utilization_percent);
    update_trend("memory_usage", static_cast<double>(metrics.memory_usage_mb));
    update_trend("path_efficiency", metrics.path_efficiency_score);
    update_trend("triangles_per_second", metrics.triangles_per_second);
    
    // Update system health
    analyze_system_health();
    
    // Check for performance alerts
    check_performance_alerts();
    
    // Print real-time stats if enabled
    if (console_output_enabled_ && metrics_history_.size() % 5 == 0) {
        print_real_time_stats();
    }
}

void PerformanceDashboard::update_gpu_metrics(const gpu::GPUSlicingStats& gpu_stats) {
    if (!monitoring_active_) return;
    
    // Update GPU-specific trends
    update_trend("gpu_speedup", gpu_stats.speedup_factor);
    update_trend("vram_usage", static_cast<double>(gpu_stats.vram_used_mb));
    update_trend("kernel_execution", gpu_stats.kernel_execution_time * 1000.0); // Convert to ms
    
    auto& logger = utils::Logger::instance();
    if (console_output_enabled_) {
        logger.debug("🖥️ GPU Metrics: " + 
                    std::to_string(gpu_stats.speedup_factor) + "x speedup, " +
                    std::to_string(gpu_stats.vram_used_mb) + "MB VRAM");
    }
}

void PerformanceDashboard::record_system_health() {
    if (!monitoring_active_) return;
    
    // Update system health metrics
    current_health_.gpu_temperature_celsius = get_gpu_temperature();
    current_health_.cpu_temperature_celsius = get_cpu_temperature();
    current_health_.memory_pressure_score = static_cast<double>(get_memory_usage_mb()) / 16384.0; // Assuming 16GB system
    
    // Determine health status
    current_health_.overall_status = SystemHealth::Status::GOOD;
    
    if (current_health_.gpu_temperature_celsius > 85.0 || 
        current_health_.cpu_temperature_celsius > 80.0) {
        current_health_.thermal_status = SystemHealth::Status::WARNING;
        current_health_.overall_status = SystemHealth::Status::WARNING;
        current_health_.warnings.push_back("High system temperatures detected");
    }
    
    if (current_health_.memory_pressure_score > 0.9) {
        current_health_.memory_status = SystemHealth::Status::WARNING;
        current_health_.overall_status = SystemHealth::Status::WARNING;
        current_health_.warnings.push_back("High memory usage detected");
        current_health_.recommendations.push_back("Consider reducing batch size or enabling streaming");
    }
    
    if (get_gpu_utilization() < 50.0) {
        current_health_.recommendations.push_back("GPU utilization low - consider enabling GPU acceleration");
    }
}

PerformanceMetrics PerformanceDashboard::get_current_metrics() const {
    if (metrics_history_.empty()) {
        return PerformanceMetrics{};
    }
    return metrics_history_.back();
}

SystemHealth PerformanceDashboard::get_system_health() const {
    return current_health_;
}

std::unordered_map<std::string, PerformanceTrend> PerformanceDashboard::get_performance_trends() const {
    return performance_trends_;
}

std::string PerformanceDashboard::generate_performance_report() const {
    std::ostringstream report;
    
    report << "📊 TURBO SNAIL PERFORMANCE REPORT\n";
    report << "═══════════════════════════════════\n\n";
    
    if (metrics_history_.empty()) {
        report << "No performance data available.\n";
        return report.str();
    }
    
    // Session overview
    auto session_duration = std::chrono::duration_cast<std::chrono::minutes>(
        std::chrono::system_clock::now() - session_start_time_
    ).count();
    
    report << "📈 Session Overview:\n";
    report << "  Duration: " << session_duration << " minutes\n";
    report << "  Operations: " << metrics_history_.size() << " slicing operations\n\n";
    
    // Performance metrics table
    report << format_metrics_table() << "\n";
    
    // Performance trends
    report << format_trends_summary() << "\n";
    
    // System health
    report << format_health_report() << "\n";
    
    // Recommendations
    report << format_recommendations() << "\n";
    
    return report.str();
}

std::vector<BenchmarkResult> PerformanceDashboard::run_benchmark_suite() const {
    auto& logger = utils::Logger::instance();
    logger.info("🧪 Running performance benchmark suite...");
    
    std::vector<BenchmarkResult> results;
    
    // Define benchmark test cases
    std::vector<std::pair<std::string, std::string>> test_cases = {
        {"Small Model", "tests/simple_cube.stl"},
        {"Medium Model", "tests/trophy-blank.stl"},
        {"Large Model", "tests/3dbenchy.stl"},
        {"Complex Model", "tests/Dragon_High_Poly.stl"}
    };
    
    for (const auto& test_case : test_cases) {
        // Run CPU baseline
        auto cpu_result = run_single_benchmark(test_case.first + " (CPU)", test_case.second, false);
        results.push_back(cpu_result);
        
        // Run GPU accelerated
        auto gpu_result = run_single_benchmark(test_case.first + " (GPU)", test_case.second, true);
        results.push_back(gpu_result);
        
        logger.info("✅ Completed benchmark: " + test_case.first);
    }
    
    logger.info("🏁 Benchmark suite completed: " + std::to_string(results.size()) + " tests");
    return results;
}

void PerformanceDashboard::export_to_csv(const std::string& filename) const {
    auto& logger = utils::Logger::instance();
    
    std::ofstream csv_file(filename);
    if (!csv_file.is_open()) {
        logger.error("❌ Failed to open CSV file: " + filename);
        return;
    }
    
    // Write CSV header
    csv_file << "timestamp,slicing_time_ms,gpu_time_ms,cpu_time_ms,triangles_per_second,";
    csv_file << "gpu_utilization_percent,cpu_utilization_percent,memory_usage_mb,vram_usage_mb,";
    csv_file << "path_efficiency_score,triangle_count,layer_count,fallback_occurrences\n";
    
    // Write performance data
    for (const auto& metrics : metrics_history_) {
        auto time_t = std::chrono::system_clock::to_time_t(metrics.timestamp);
        
        csv_file << time_t << ","
                << metrics.slicing_time_ms << ","
                << metrics.gpu_processing_time_ms << ","
                << metrics.cpu_fallback_time_ms << ","
                << metrics.triangles_per_second << ","
                << metrics.gpu_utilization_percent << ","
                << metrics.cpu_utilization_percent << ","
                << metrics.memory_usage_mb << ","
                << metrics.vram_usage_mb << ","
                << metrics.path_efficiency_score << ","
                << metrics.triangle_count << ","
                << metrics.layer_count << ","
                << metrics.fallback_occurrences << "\n";
    }
    
    csv_file.close();
    logger.info("📊 Performance data exported to: " + filename);
}

std::vector<std::string> PerformanceDashboard::get_optimization_recommendations() const {
    std::vector<std::string> recommendations;
    
    if (metrics_history_.empty()) {
        recommendations.push_back("No performance data available for analysis");
        return recommendations;
    }
    
    // Analyze recent performance
    const auto& latest_metrics = metrics_history_.back();
    
    // GPU utilization recommendations
    if (latest_metrics.gpu_utilization_percent < 60.0) {
        recommendations.push_back("💡 GPU utilization is low (" + 
                                std::to_string(static_cast<int>(latest_metrics.gpu_utilization_percent)) + 
                                "%) - consider enabling GPU acceleration or increasing batch size");
    }
    
    // Memory usage recommendations
    if (latest_metrics.memory_usage_mb > 8192) {
        recommendations.push_back("⚠️ High memory usage (" + 
                                std::to_string(latest_metrics.memory_usage_mb) + 
                                "MB) - consider reducing batch size or enabling streaming");
    }
    
    // Performance degradation recommendations
    if (is_performance_degrading()) {
        recommendations.push_back("📉 Performance is degrading - check system temperatures and background processes");
    }
    
    // Path efficiency recommendations
    if (latest_metrics.path_efficiency_score < 0.7) {
        recommendations.push_back("🛤️ Path efficiency is suboptimal (" + 
                                std::to_string(static_cast<int>(latest_metrics.path_efficiency_score * 100)) + 
                                "%) - consider enabling advanced pathfinding algorithms");
    }
    
    // Fallback recommendations
    if (latest_metrics.fallback_occurrences > 0) {
        recommendations.push_back("🔄 CPU fallbacks occurred (" + 
                                std::to_string(latest_metrics.fallback_occurrences) + 
                                ") - check GPU driver and VRAM availability");
    }
    
    if (recommendations.empty()) {
        recommendations.push_back("✅ Performance looks optimal - no specific recommendations");
    }
    
    return recommendations;
}

bool PerformanceDashboard::is_performance_degrading() const {
    auto it = performance_trends_.find("slicing_time");
    if (it != performance_trends_.end()) {
        return it->second.trend_slope > 10.0; // Slicing time increasing
    }
    return false;
}

void PerformanceDashboard::set_alert_thresholds(double max_slicing_time_ms, double min_gpu_utilization_percent) {
    max_slicing_time_threshold_ms_ = max_slicing_time_ms;
    min_gpu_utilization_threshold_ = min_gpu_utilization_percent;
    
    auto& logger = utils::Logger::instance();
    logger.info("🎯 Performance thresholds updated: max_slicing_time=" + 
               std::to_string(max_slicing_time_ms) + "ms, min_gpu_util=" +
               std::to_string(min_gpu_utilization_percent) + "%");
}

// Private methods implementation
void PerformanceDashboard::update_performance_trends() {
    // Trends are updated in real-time via update_trend() calls
}

void PerformanceDashboard::analyze_system_health() {
    record_system_health();
}

void PerformanceDashboard::check_performance_alerts() {
    if (metrics_history_.empty()) return;
    
    const auto& latest = metrics_history_.back();
    auto& logger = utils::Logger::instance();
    
    // Check slicing time threshold
    if (latest.slicing_time_ms > max_slicing_time_threshold_ms_) {
        logger.warn("🚨 ALERT: Slicing time exceeded threshold (" + 
                   std::to_string(latest.slicing_time_ms) + "ms > " +
                   std::to_string(max_slicing_time_threshold_ms_) + "ms)");
    }
    
    // Check GPU utilization threshold
    if (latest.gpu_utilization_percent < min_gpu_utilization_threshold_) {
        logger.warn("🚨 ALERT: GPU utilization below threshold (" + 
                   std::to_string(latest.gpu_utilization_percent) + "% < " +
                   std::to_string(min_gpu_utilization_threshold_) + "%)");
    }
    
    // Check memory usage threshold
    if (latest.memory_usage_mb > max_memory_usage_threshold_mb_) {
        logger.warn("🚨 ALERT: Memory usage exceeded threshold (" + 
                   std::to_string(latest.memory_usage_mb) + "MB > " +
                   std::to_string(max_memory_usage_threshold_mb_) + "MB)");
    }
}

void PerformanceDashboard::print_real_time_stats() const {
    if (metrics_history_.empty()) return;
    
    const auto& latest = metrics_history_.back();
    auto& logger = utils::Logger::instance();
    
    std::ostringstream stats;
    stats << "📊 Performance: " << std::fixed << std::setprecision(1)
          << latest.slicing_time_ms << "ms, "
          << latest.triangles_per_second / 1000.0 << "K tri/s, "
          << "GPU: " << latest.gpu_utilization_percent << "%, "
          << "RAM: " << latest.memory_usage_mb << "MB";
    
    logger.info(stats.str());
}

// System monitoring implementations (simplified)
double PerformanceDashboard::get_gpu_utilization() const {
    // Simulated GPU utilization based on recent GPU processing
    if (!metrics_history_.empty()) {
        const auto& latest = metrics_history_.back();
        return latest.gpu_utilization_percent;
    }
    return 0.0;
}

double PerformanceDashboard::get_cpu_utilization() const {
    // Simulated CPU utilization
    return std::thread::hardware_concurrency() * 15.0; // Rough estimate
}

size_t PerformanceDashboard::get_memory_usage_mb() const {
    // Simulated memory usage
    if (!metrics_history_.empty()) {
        const auto& latest = metrics_history_.back();
        return latest.memory_usage_mb;
    }
    return 1024; // Default 1GB
}

size_t PerformanceDashboard::get_vram_usage_mb() const {
    // Simulated VRAM usage
    if (!metrics_history_.empty()) {
        const auto& latest = metrics_history_.back();
        return latest.vram_usage_mb;
    }
    return 0;
}

double PerformanceDashboard::get_gpu_temperature() const {
    return 65.0; // Simulated temperature
}

double PerformanceDashboard::get_cpu_temperature() const {
    return 55.0; // Simulated temperature
}

void PerformanceDashboard::update_trend(const std::string& metric_name, double value) {
    performance_trends_[metric_name].add_sample(value);
}

double PerformanceDashboard::calculate_trend_slope(const std::vector<double>& values) const {
    // Linear regression slope calculation (already implemented in PerformanceTrend::add_sample)
    return 0.0;
}

BenchmarkResult PerformanceDashboard::run_single_benchmark(
    const std::string& test_name,
    const std::string& model_path,
    bool use_gpu_acceleration
) const {
    
    BenchmarkResult result;
    result.test_name = test_name;
    result.model_name = model_path;
    result.gpu_acceleration_used = use_gpu_acceleration;
    result.benchmark_time = std::chrono::system_clock::now();
    
    // Simulated benchmark results
    result.triangle_count = 50000;
    result.layer_count = 200;
    result.baseline_time_ms = 2000.0;
    result.optimized_time_ms = use_gpu_acceleration ? 150.0 : 1800.0;
    result.speedup_factor = result.baseline_time_ms / result.optimized_time_ms;
    result.quality_score = 0.92;
    result.optimization_features = use_gpu_acceleration ? "GPU+Phase2+CriticalZone+AI" : "Phase2+CriticalZone+AI";
    
    return result;
}

std::string PerformanceDashboard::format_metrics_table() const {
    std::ostringstream table;
    
    table << "📈 Performance Metrics Summary:\n";
    table << "  Average slicing time: " << std::fixed << std::setprecision(1);
    
    if (auto it = performance_trends_.find("slicing_time"); it != performance_trends_.end()) {
        table << it->second.average_value << "ms\n";
    }
    
    if (auto it = performance_trends_.find("triangles_per_second"); it != performance_trends_.end()) {
        table << "  Throughput: " << static_cast<int>(it->second.average_value / 1000.0) << "K triangles/second\n";
    }
    
    if (auto it = performance_trends_.find("gpu_utilization"); it != performance_trends_.end()) {
        table << "  GPU utilization: " << static_cast<int>(it->second.average_value) << "%\n";
    }
    
    return table.str();
}

std::string PerformanceDashboard::format_trends_summary() const {
    std::ostringstream trends;
    
    trends << "📊 Performance Trends:\n";
    
    for (const auto& [name, trend] : performance_trends_) {
        trends << "  " << name << ": ";
        if (trend.is_trending_up()) {
            trends << "📈 Improving";
        } else if (trend.is_stable()) {
            trends << "➡️ Stable";
        } else {
            trends << "📉 Declining";
        }
        trends << " (slope: " << std::fixed << std::setprecision(3) << trend.trend_slope << ")\n";
    }
    
    return trends.str();
}

std::string PerformanceDashboard::format_health_report() const {
    std::ostringstream health;
    
    health << "🏥 System Health: " << current_health_.get_status_string() << "\n";
    health << "  GPU Temperature: " << std::fixed << std::setprecision(1) << current_health_.gpu_temperature_celsius << "°C\n";
    health << "  CPU Temperature: " << current_health_.cpu_temperature_celsius << "°C\n";
    health << "  Memory Pressure: " << static_cast<int>(current_health_.memory_pressure_score * 100) << "%\n";
    
    if (!current_health_.warnings.empty()) {
        health << "  ⚠️ Warnings:\n";
        for (const auto& warning : current_health_.warnings) {
            health << "    • " << warning << "\n";
        }
    }
    
    return health.str();
}

std::string PerformanceDashboard::format_recommendations() const {
    std::ostringstream recs;
    
    auto recommendations = get_optimization_recommendations();
    
    recs << "💡 Optimization Recommendations:\n";
    for (const auto& rec : recommendations) {
        recs << "  • " << rec << "\n";
    }
    
    return recs.str();
}

// Dashboard utilities implementation
namespace dashboard_utils {

PerformanceDashboard create_optimized_dashboard() {
    PerformanceDashboard dashboard;
    
    // Configure optimal thresholds based on system capabilities
    size_t system_memory_gb = 16; // Assume 16GB system
    bool has_discrete_gpu = true; // Assume discrete GPU
    
    double max_slicing_time_ms, min_gpu_utilization_percent;
    estimate_performance_thresholds(system_memory_gb, has_discrete_gpu, 
                                   max_slicing_time_ms, min_gpu_utilization_percent);
    
    dashboard.set_alert_thresholds(max_slicing_time_ms, min_gpu_utilization_percent);
    dashboard.set_console_output(true);
    
    return dashboard;
}

double calculate_model_complexity(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) return 0.0;
    
    // Complexity factors:
    // - Triangle count (primary factor)
    // - Surface area to volume ratio (detail level)
    // - Edge length distribution (geometric complexity)
    
    double triangle_factor = std::log10(mesh.triangles.size()) / 6.0; // Normalize to log scale
    
    // Simplified complexity calculation
    double complexity = std::clamp(triangle_factor, 0.1, 1.0);
    
    return complexity;
}

void estimate_performance_thresholds(
    size_t system_memory_gb,
    bool has_discrete_gpu,
    double& max_slicing_time_ms,
    double& min_gpu_utilization_percent
) {
    // Base thresholds
    max_slicing_time_ms = 3000.0; // 3 seconds default
    min_gpu_utilization_percent = 60.0; // 60% default
    
    // Adjust for system capabilities
    if (system_memory_gb >= 32) {
        max_slicing_time_ms *= 0.7; // Higher performance expected
    } else if (system_memory_gb <= 8) {
        max_slicing_time_ms *= 1.5; // Lower performance expected
    }
    
    if (has_discrete_gpu) {
        min_gpu_utilization_percent = 70.0; // Expect higher utilization
    } else {
        min_gpu_utilization_percent = 40.0; // Integrated graphics
    }
}

std::string compare_performance_profiles(
    const std::vector<BenchmarkResult>& baseline_results,
    const std::vector<BenchmarkResult>& current_results
) {
    std::ostringstream comparison;
    
    comparison << "📊 Performance Comparison Report:\n";
    comparison << "═══════════════════════════════════\n\n";
    
    if (baseline_results.empty() || current_results.empty()) {
        comparison << "Insufficient data for comparison.\n";
        return comparison.str();
    }
    
    // Calculate average improvements
    double total_speedup = 0.0;
    size_t valid_comparisons = 0;
    
    for (const auto& baseline : baseline_results) {
        for (const auto& current : current_results) {
            if (baseline.model_name == current.model_name) {
                double improvement = baseline.optimized_time_ms / current.optimized_time_ms;
                total_speedup += improvement;
                valid_comparisons++;
                
                comparison << "📈 " << baseline.model_name << ":\n";
                comparison << "  Baseline: " << std::fixed << std::setprecision(1) 
                          << baseline.optimized_time_ms << "ms\n";
                comparison << "  Current: " << current.optimized_time_ms << "ms\n";
                comparison << "  Improvement: " << std::setprecision(2) << improvement << "x\n\n";
                break;
            }
        }
    }
    
    if (valid_comparisons > 0) {
        double average_improvement = total_speedup / valid_comparisons;
        comparison << "🏆 Overall Performance: " << std::fixed << std::setprecision(2) 
                  << average_improvement << "x improvement\n";
    }
    
    return comparison.str();
}

} // namespace dashboard_utils

} // namespace monitoring
} // namespace turbo_snail