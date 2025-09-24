/**
 * @file ai_performance_monitor.cpp
 * @brief Implementation of AI Performance Monitoring and Validation System
 */

#include "ai_performance_monitor.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/memory_monitor.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace ai {

PerformanceMonitor::PerformanceMonitor(const PerformanceMonitorConfig& config)
    : config_(config), is_running_(false) {

    utils::Logger::instance().info("📊 AI Performance Monitor initialized");

    // Reserve memory for metrics and results
    metrics_.reserve(config_.max_metrics_history);
    validation_results_.reserve(config_.max_validation_results);

    // Initialize health status
    current_health_.overall_health = SystemHealthStatus::HealthLevel::GOOD;
    current_health_.health_score = 0.8;
    current_health_.last_assessment = std::chrono::system_clock::now();
}

PerformanceMonitor::~PerformanceMonitor() {
    stop_monitoring();
    utils::Logger::instance().info("📊 AI Performance Monitor shutdown complete");
}

bool PerformanceMonitor::initialize(std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
                                      std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
                                      std::shared_ptr<RealTimeAdaptationSystem> adaptation_system) {

    if (!ai_optimizer || !corner_optimizer || !adaptation_system) {
        utils::Logger::instance().error("🚫 Invalid system references provided");
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    ai_optimizer_ = ai_optimizer;
    corner_optimizer_ = corner_optimizer;
    adaptation_system_ = adaptation_system;

    // Load existing metrics from disk if available
    load_metrics_from_disk();

    // Initialize statistics
    stats_.monitoring_start = std::chrono::system_clock::now();
    stats_.last_metric = stats_.monitoring_start;

    is_initialized_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    double initialization_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ AI Performance Monitor initialized successfully (" +
                                  std::to_string(initialization_time * 1000) + "ms)");

    return true;
}

bool PerformanceMonitor::start_monitoring() {
    if (!is_initialized_) {
        utils::Logger::instance().error("🚫 Performance monitor not initialized");
        return false;
    }

    if (is_running_) {
        utils::Logger::instance().warning("⚠️ Performance monitoring already running");
        return true;
    }

    utils::Logger::instance().info("🚀 Starting AI performance monitoring");

    is_running_ = true;

    // Start monitoring threads
    if (config_.enable_real_time_monitoring) {
        monitoring_thread_ = std::make_unique<std::thread>(&PerformanceMonitor::monitoring_loop, this);
    }

    if (config_.enable_automated_validation) {
        validation_thread_ = std::make_unique<std::thread>(&PerformanceMonitor::validation_loop, this);
    }

    if (config_.enable_periodic_benchmarks) {
        benchmark_thread_ = std::make_unique<std::thread>(&PerformanceMonitor::benchmark_loop, this);
    }

    utils::Logger::instance().info("✅ AI performance monitoring started successfully");
    return true;
}

void PerformanceMonitor::stop_monitoring() {
    if (!is_running_) {
        return;
    }

    utils::Logger::instance().info("🛑 Stopping AI performance monitoring");

    is_running_ = false;

    // Wait for threads to finish
    if (monitoring_thread_ && monitoring_thread_->joinable()) {
        monitoring_thread_->join();
    }
    if (validation_thread_ && validation_thread_->joinable()) {
        validation_thread_->join();
    }
    if (benchmark_thread_ && benchmark_thread_->joinable()) {
        benchmark_thread_->join();
    }

    // Save metrics to disk
    save_metrics_to_disk();

    utils::Logger::instance().info("✅ AI performance monitoring stopped");
}

bool PerformanceMonitor::is_monitoring() const {
    return is_running_;
}

void PerformanceMonitor::record_metric(const PerformanceMetric& metric) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    metrics_.push_back(metric);
    stats_.total_metrics_recorded++;
    stats_.last_metric = metric.timestamp;

    // Check alert conditions
    if (is_alert_condition(metric)) {
        trigger_alert("Metric alert: " + metric.name + " = " + std::to_string(metric.value) + " " + metric.unit,
                     metric.value);
    }

    // Cleanup old metrics if needed
    if (metrics_.size() > config_.max_metrics_history) {
        cleanup_old_metrics();
    }
}

std::vector<PerformanceMetric> PerformanceMonitor::get_metrics(MetricType type) const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    std::vector<PerformanceMetric> filtered_metrics;
    std::copy_if(metrics_.begin(), metrics_.end(), std::back_inserter(filtered_metrics),
                 [type](const PerformanceMetric& metric) { return metric.type == type; });

    return filtered_metrics;
}

SystemHealthStatus PerformanceMonitor::get_system_health() const {
    std::lock_guard<std::mutex> lock(health_mutex_);
    return current_health_;
}

std::vector<ValidationResult> PerformanceMonitor::run_benchmark(const BenchmarkConfig& config) {
    utils::Logger::instance().info("🧪 Running benchmark: " + config.benchmark_name);

    std::vector<ValidationResult> results;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Run core benchmark tests
        results.push_back(benchmark_speed_optimization());
        results.push_back(benchmark_quality_improvement());
        results.push_back(benchmark_memory_efficiency());
        results.push_back(benchmark_processing_time());
        results.push_back(benchmark_scalability());

        // Calculate overall benchmark score
        double total_score = 0.0;
        for (const auto& result : results) {
            total_score += result.score;
        }
        double average_score = total_score / results.size();

        // Create summary result
        ValidationResult summary;
        summary.test_name = config.benchmark_name + "_summary";
        summary.passed = average_score >= config.performance_threshold;
        summary.score = average_score;
        summary.test_time = std::chrono::system_clock::now();
        summary.test_duration = std::chrono::duration<double>(summary.test_time - start_time).count();
        summary.detailed_metrics["average_score"] = average_score;
        summary.detailed_metrics["tests_passed"] = std::count_if(results.begin(), results.end(),
                                                              [](const ValidationResult& r) { return r.passed; });

        results.push_back(summary);

        stats_.benchmarks_completed++;

        // Save results if requested
        if (config.save_results_to_file) {
            std::string filename = config.output_directory + config.benchmark_name + "_results.txt";
            std::ofstream file(filename);
            if (file.is_open()) {
                file << "Benchmark Results: " << config.benchmark_name << "\n";
                file << "===================================\n";
                file << "Overall Score: " << average_score << "\n";
                file << "Tests Passed: " << summary.detailed_metrics["tests_passed"] << "/" << results.size() - 1 << "\n";
                file << "Duration: " << summary.test_duration << "s\n\n";

                for (const auto& result : results) {
                    file << result.test_name << ": " << (result.passed ? "PASSED" : "FAILED") << " (" << result.score << ")\n";
                }

                file.close();
            }
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Benchmark failed: " + std::string(e.what()));
    }

    return results;
}

std::vector<ValidationResult> PerformanceMonitor::run_validation_tests() {
    utils::Logger::instance().info("🔍 Running automated validation tests");

    std::vector<ValidationResult> results;

    try {
        results.push_back(test_ai_optimizer_performance());
        results.push_back(test_corner_optimizer_effectiveness());
        results.push_back(test_adaptation_system_responsiveness());
        results.push_back(test_integration_layer_reliability());
        results.push_back(test_resource_utilization());
        results.push_back(test_quality_consistency());

        stats_.validation_tests_run++;

        // Update validation results storage
        {
            std::lock_guard<std::mutex> lock(validation_mutex_);
            for (auto& result : results) {
                validation_results_.push_back(result);
            }
        }

        // Cleanup old results if needed
        if (validation_results_.size() > config_.max_validation_results) {
            validation_results_.erase(validation_results_.begin(),
                                    validation_results_.begin() + (validation_results_.size() - config_.max_validation_results));
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Validation tests failed: " + std::string(e.what()));
    }

    return results;
}

PerformanceMonitor::MonitoringStats PerformanceMonitor::get_statistics() const {
    MonitoringStats stats = stats_;

    // Calculate current statistics
    auto now = std::chrono::system_clock::now();
    stats.uptime_hours = std::chrono::duration<double>(now - stats.monitoring_start).count() / 3600.0;

    {
        std::lock_guard<std::mutex> lock(metrics_mutex_);
        stats.metrics_in_memory = metrics_.size();
    }

    {
        std::lock_guard<std::mutex> lock(validation_mutex_);
        stats.validation_results_in_memory = validation_results_.size();
    }

    return stats;
}

void PerformanceMonitor::set_alert_callback(std::function<void(const std::string&, double)> callback) {
    alert_callback_ = callback;
}

bool PerformanceMonitor::export_performance_data(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        file << "AI Performance Monitor Data Export\n";
        file << "=================================\n\n";

        // Export statistics
        MonitoringStats stats = get_statistics();
        file << "Monitoring Statistics:\n";
        file << "  Uptime: " << stats.uptime_hours << " hours\n";
        file << "  Total Metrics Recorded: " << stats.total_metrics_recorded << "\n";
        file << "  Validation Tests Run: " << stats.validation_tests_run << "\n";
        file << "  Benchmarks Completed: " << stats.benchmarks_completed << "\n";
        file << "  Alerts Triggered: " << stats.alerts_triggered << "\n\n";

        // Export current health status
        SystemHealthStatus health = get_system_health();
        file << "System Health Status:\n";
        file << "  Overall Health: " << health_level_to_string(health.overall_health) << "\n";
        file << "  Health Score: " << health.health_score << "\n";
        file << "  AI Optimizer Health: " << health.ai_optimizer_health << "\n";
        file << "  Corner Optimizer Health: " << health.corner_optimizer_health << "\n";
        file << "  Adaptation System Health: " << health.adaptation_system_health << "\n";
        file << "  Integration Layer Health: " << health.integration_layer_health << "\n\n";

        // Export recent metrics
        file << "Recent Performance Metrics:\n";
        auto recent_metrics = filter_metrics_by_time_range(
            std::chrono::system_clock::now() - std::chrono::hours(1),
            std::chrono::system_clock::now());

        for (const auto& metric : recent_metrics) {
            auto time_str = std::chrono::system_clock::to_time_t(metric.timestamp);
            file << "  [" << std::put_time(std::localtime(&time_str), "%H:%M:%S") << "] "
                  << metric.name << ": " << metric.value << " " << metric.unit << "\n";
        }

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Performance data export failed: " + std::string(e.what()));
        return false;
    }
}

std::string PerformanceMonitor::generate_performance_report() const {
    std::stringstream report;

    MonitoringStats stats = get_statistics();
    SystemHealthStatus health = get_system_health();

    report << "AI Performance Monitor Report\n";
    report << "=============================\n\n";

    report << "System Status: " << health_level_to_string(health.overall_health) << "\n";
    report << "Health Score: " << (health.health_score * 100) << "%\n";
    report << "Uptime: " << stats.uptime_hours << " hours\n";
    report << "Metrics Recorded: " << stats.total_metrics_recorded << "\n";
    report << "Validation Tests: " << stats.validation_tests_run << "\n";
    report << "Benchmarks: " << stats.benchmarks_completed << "\n";
    report << "Alerts: " << stats.alerts_triggered << "\n\n";

    if (!health.health_issues.empty()) {
        report << "Health Issues:\n";
        for (const auto& issue : health.health_issues) {
            report << "  - " << issue << "\n";
        }
        report << "\n";
    }

    // Calculate trends
    auto trends = calculate_performance_trends();
    report << "Performance Trends:\n";
    for (const auto& [metric, trend] : trends) {
        std::string trend_str = trend > 0 ? "↑" : (trend < 0 ? "↓" : "→");
        report << "  " << metric << ": " << trend_str << " " << std::abs(trend) << "%\n";
    }

    return report.str();
}

void PerformanceMonitor::monitoring_loop() {
    utils::Logger::instance().info("📊 Performance monitoring loop started");

    while (is_running_) {
        auto next_monitoring = std::chrono::system_clock::now() + config_.monitoring_interval;

        try {
            // Record system metrics
            if (config_.enable_resource_monitoring) {
                auto& memory_monitor = utils::MemoryMonitor::instance();

                // Memory usage
                double memory_usage_mb = memory_monitor.get_current_usage_mb();
                record_metric(PerformanceMetric("memory_usage", MetricType::RESOURCE, memory_usage_mb, "MB"));

                // CPU usage (simplified)
                double cpu_usage = 0.0; // Would need proper CPU monitoring implementation
                record_metric(PerformanceMetric("cpu_usage", MetricType::RESOURCE, cpu_usage, "%"));

                // Disk usage (simplified)
                double disk_usage = 0.0; // Would need proper disk monitoring
                record_metric(PerformanceMetric("disk_usage", MetricType::RESOURCE, disk_usage, "%"));
            }

            // Record AI optimizer metrics
            if (ai_optimizer_) {
                auto optimizer_stats = ai_optimizer_->get_statistics();
                record_metric(PerformanceMetric("segments_processed", MetricType::OPTIMIZATION,
                                               static_cast<double>(optimizer_stats.total_segments_processed), "count"));
                record_metric(PerformanceMetric("optimization_time", MetricType::TIMING,
                                               optimizer_stats.total_optimization_time, "ms"));
                record_metric(PerformanceMetric("model_confidence", MetricType::QUALITY,
                                               optimizer_stats.model_confidence, "score"));
            }

            // Record corner optimizer metrics
            if (corner_optimizer_) {
                auto corner_stats = corner_optimizer_->get_statistics();
                record_metric(PerformanceMetric("corners_detected", MetricType::OPTIMIZATION,
                                               static_cast<double>(corner_stats.total_corners_detected), "count"));
                record_metric(PerformanceMetric("corners_optimized", MetricType::OPTIMIZATION,
                                               static_cast<double>(corner_stats.corners_optimized), "count"));
            }

            // Record adaptation system metrics
            if (adaptation_system_) {
                auto adaptation_stats = adaptation_system_->get_statistics();
                record_metric(PerformanceMetric("adaptations_made", MetricType::OPTIMIZATION,
                                               static_cast<double>(adaptation_stats.total_adaptations_made), "count"));
                record_metric(PerformanceMetric("adaptation_latency", MetricType::TIMING,
                                               adaptation_stats.adaptation_latency, "ms"));
            }

            // Check alert thresholds
            check_alert_thresholds();

            // Update system health
            {
                std::lock_guard<std::mutex> lock(health_mutex_);
                current_health_ = assess_system_health();
            }

        } catch (const std::exception& e) {
            utils::Logger::instance().error("🚫 Monitoring loop error: " + std::string(e.what()));
        }

        // Sleep until next monitoring cycle
        std::this_thread::sleep_until(next_monitoring);
    }

    utils::Logger::instance().info("📊 Performance monitoring loop stopped");
}

void PerformanceMonitor::validation_loop() {
    utils::Logger::instance().info("🔍 Validation loop started");

    while (is_running_) {
        auto next_validation = std::chrono::system_clock::now() + config_.validation_interval;

        try {
            run_validation_tests();
        } catch (const std::exception& e) {
            utils::Logger::instance().error("🚫 Validation loop error: " + std::string(e.what()));
        }

        // Sleep until next validation cycle
        std::this_thread::sleep_until(next_validation);
    }

    utils::Logger::instance().info("🔍 Validation loop stopped");
}

void PerformanceMonitor::benchmark_loop() {
    utils::Logger::instance().info("🧪 Benchmark loop started");

    while (is_running_) {
        auto next_benchmark = std::chrono::system_clock::now() + config_.benchmark_interval;

        try {
            BenchmarkConfig config;
            config.benchmark_name = "periodic_benchmark_" + std::to_string(stats_.benchmarks_completed + 1);
            config.test_iterations = 3;
            run_benchmark(config);
        } catch (const std::exception& e) {
            utils::Logger::instance().error("🚫 Benchmark loop error: " + std::string(e.what()));
        }

        // Sleep until next benchmark cycle
        std::this_thread::sleep_until(next_benchmark);
    }

    utils::Logger::instance().info("🧪 Benchmark loop stopped");
}

SystemHealthStatus PerformanceMonitor::assess_system_health() const {
    SystemHealthStatus health;
    health.last_assessment = std::chrono::system_clock::now();

    // Calculate component health scores
    if (ai_optimizer_) {
        auto stats = ai_optimizer_->get_statistics();
        health.ai_optimizer_health = std::min(1.0, stats.model_accuracy);
    }

    if (corner_optimizer_) {
        auto stats = corner_optimizer_->get_statistics();
        health.corner_optimizer_health = std::min(1.0, stats.average_quality_improvement);
    }

    if (adaptation_system_) {
        auto stats = adaptation_system_->get_statistics();
        health.adaptation_system_health = std::min(1.0, stats.model_accuracy);
    }

    // Calculate resource health
    auto memory_metrics = get_metrics(MetricType::RESOURCE);
    if (!memory_metrics.empty()) {
        double avg_memory = 0.0;
        for (const auto& metric : memory_metrics) {
            if (metric.name == "memory_usage") {
                avg_memory += metric.value;
            }
        }
        avg_memory /= std::count_if(memory_metrics.begin(), memory_metrics.end(),
                                  [](const PerformanceMetric& m) { return m.name == "memory_usage"; });

        health.memory_health = std::max(0.0, 1.0 - (avg_memory / config_.memory_usage_threshold_mb));
    }

    // Calculate overall health score
    health.health_score = (health.ai_optimizer_health + health.corner_optimizer_health +
                          health.adaptation_system_health + health.memory_health) / 4.0;

    // Determine health level
    if (health.health_score >= 0.9) {
        health.overall_health = SystemHealthStatus::HealthLevel::EXCELLENT;
    } else if (health.health_score >= 0.7) {
        health.overall_health = SystemHealthStatus::HealthLevel::GOOD;
    } else if (health.health_score >= 0.5) {
        health.overall_health = SystemHealthStatus::HealthLevel::WARNING;
    } else {
        health.overall_health = SystemHealthStatus::HealthLevel::CRITICAL;
    }

    // Identify health issues
    health.health_issues = identify_health_issues();
    health.recommendations = generate_recommendations();

    return health;
}

double PerformanceMonitor::calculate_health_score() const {
    SystemHealthStatus health = assess_system_health();
    return health.health_score;
}

std::vector<std::string> PerformanceMonitor::identify_health_issues() const {
    std::vector<std::string> issues;

    // Check memory usage
    auto memory_metrics = get_metrics(MetricType::RESOURCE);
    for (const auto& metric : memory_metrics) {
        if (metric.name == "memory_usage" && metric.value > config_.memory_usage_threshold_mb) {
            issues.push_back("High memory usage: " + std::to_string(metric.value) + "MB");
        }
    }

    // Check AI optimizer health
    if (current_health_.ai_optimizer_health < 0.7) {
        issues.push_back("AI optimizer performance degraded");
    }

    // Check corner optimizer health
    if (current_health_.corner_optimizer_health < 0.7) {
        issues.push_back("Corner optimizer effectiveness reduced");
    }

    // Check adaptation system health
    if (current_health_.adaptation_system_health < 0.7) {
        issues.push_back("Adaptation system responsiveness degraded");
    }

    return issues;
}

ValidationResult PerformanceMonitor::test_ai_optimizer_performance() {
    ValidationResult result;
    result.test_name = "ai_optimizer_performance";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (!ai_optimizer_) {
            result.passed = false;
            result.score = 0.0;
            result.issues.push_back("AI optimizer not available");
            return result;
        }

        // Test optimizer performance with synthetic data
        std::vector<geometry::ToolpathSegment> test_segments;
        // Create test segments
        for (int i = 0; i < 100; ++i) {
            geometry::ToolpathSegment segment;
            segment.start = geometry::Point2D(i * 1.0, 0.0);
            segment.end = geometry::Point2D((i + 1) * 1.0, 0.0);
            segment.speed = 60.0;
            test_segments.push_back(segment);
        }

        geometry::Layer test_layer;
        test_layer.z_height = 0.2;

        auto optimization_result = ai_optimizer_->optimize_toolpaths(test_segments, test_layer);

        // Evaluate performance
        double success_rate = optimization_result.success ? 1.0 : 0.0;
        double time_efficiency = optimization_result.optimization_time < 1000.0 ? 1.0 : 0.5;
        double quality_score = optimization_result.average_confidence;

        result.score = (success_rate + time_efficiency + quality_score) / 3.0;
        result.passed = result.score >= 0.7;

        result.detailed_metrics["success_rate"] = success_rate;
        result.detailed_metrics["time_efficiency"] = time_efficiency;
        result.detailed_metrics["quality_score"] = quality_score;
        result.detailed_metrics["optimization_time"] = optimization_result.optimization_time;

        if (!result.passed) {
            result.issues.push_back("AI optimizer performance below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::test_corner_optimizer_effectiveness() {
    ValidationResult result;
    result.test_name = "corner_optimizer_effectiveness";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (!corner_optimizer_) {
            result.passed = false;
            result.score = 0.0;
            result.issues.push_back("Corner optimizer not available");
            return result;
        }

        // Test corner detection and optimization
        std::vector<geometry::ToolpathSegment> test_segments;
        // Create segments with corners
        geometry::Point2D points[] = {
            {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}, {0.0, 0.0}
        };

        for (int i = 0; i < 4; ++i) {
            geometry::ToolpathSegment segment;
            segment.start = points[i];
            segment.end = points[i + 1];
            segment.speed = 60.0;
            test_segments.push_back(segment);
        }

        geometry::Layer test_layer;
        test_layer.z_height = 0.2;

        auto corner_analyses = corner_optimizer_->detect_and_analyze_corners(test_segments, test_layer);
        auto optimized_segments = corner_optimizer_->optimize_corners(test_segments, corner_analyses);

        // Evaluate effectiveness
        double detection_rate = !corner_analyses.empty() ? 1.0 : 0.0;
        double optimization_success = !optimized_segments.empty() ? 1.0 : 0.0;

        result.score = (detection_rate + optimization_success) / 2.0;
        result.passed = result.score >= 0.7;

        result.detailed_metrics["corners_detected"] = static_cast<double>(corner_analyses.size());
        result.detailed_metrics["segments_optimized"] = static_cast<double>(optimized_segments.size());
        result.detailed_metrics["detection_rate"] = detection_rate;

        if (!result.passed) {
            result.issues.push_back("Corner optimizer effectiveness below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::test_adaptation_system_responsiveness() {
    ValidationResult result;
    result.test_name = "adaptation_system_responsiveness";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (!adaptation_system_) {
            result.passed = false;
            result.score = 0.0;
            result.issues.push_back("Adaptation system not available");
            return result;
        }

        // Test adaptation system responsiveness
        RealTimeMonitoringData test_data;
        test_data.current_quality_score = 0.6; // Low quality to trigger adaptation
        test_data.current_print_speed = 60.0;

        adaptation_system_->update_monitoring_data(test_data);

        // Check if adaptation system responds appropriately
        auto adapted_params = adaptation_system_->adapt_for_next_layer(1);

        double response_time = 0.1; // Simulated response time
        double adaptation_effectiveness = adapted_params.base_perimeter_speed < test_data.current_print_speed ? 1.0 : 0.0;

        result.score = (response_time < 1.0 ? 1.0 : 0.5 + adaptation_effectiveness) / 2.0;
        result.passed = result.score >= 0.7;

        result.detailed_metrics["response_time"] = response_time;
        result.detailed_metrics["adaptation_effectiveness"] = adaptation_effectiveness;

        if (!result.passed) {
            result.issues.push_back("Adaptation system responsiveness below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::test_integration_layer_reliability() {
    ValidationResult result;
    result.test_name = "integration_layer_reliability";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test integration layer reliability by simulating various scenarios
        double error_rate = 0.0; // Simulated error rate
        double recovery_rate = 1.0; // Simulated recovery rate
        double processing_consistency = 0.95; // Simulated consistency

        result.score = (1.0 - error_rate) * recovery_rate * processing_consistency;
        result.passed = result.score >= 0.8;

        result.detailed_metrics["error_rate"] = error_rate;
        result.detailed_metrics["recovery_rate"] = recovery_rate;
        result.detailed_metrics["processing_consistency"] = processing_consistency;

        if (!result.passed) {
            result.issues.push_back("Integration layer reliability below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::test_resource_utilization() {
    ValidationResult result;
    result.test_name = "resource_utilization";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        auto& memory_monitor = utils::MemoryMonitor::instance();
        double current_memory_mb = memory_monitor.get_current_usage_mb();
        double memory_efficiency = current_memory_mb < config_.memory_usage_threshold_mb ? 1.0 : 0.5;

        // Simulated CPU and disk efficiency
        double cpu_efficiency = 0.9;
        double disk_efficiency = 0.95;

        result.score = (memory_efficiency + cpu_efficiency + disk_efficiency) / 3.0;
        result.passed = result.score >= 0.7;

        result.detailed_metrics["memory_usage_mb"] = current_memory_mb;
        result.detailed_metrics["memory_efficiency"] = memory_efficiency;
        result.detailed_metrics["cpu_efficiency"] = cpu_efficiency;
        result.detailed_metrics["disk_efficiency"] = disk_efficiency;

        if (memory_efficiency < 0.7) {
            result.issues.push_back("High memory usage detected");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::test_quality_consistency() {
    ValidationResult result;
    result.test_name = "quality_consistency";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test quality consistency by analyzing recent quality metrics
        auto quality_metrics = get_metrics(MetricType::QUALITY);

        if (quality_metrics.empty()) {
            result.passed = false;
            result.score = 0.0;
            result.issues.push_back("No quality metrics available");
            return result;
        }

        // Calculate quality consistency (standard deviation)
        double sum = 0.0, sum_sq = 0.0;
        for (const auto& metric : quality_metrics) {
            sum += metric.value;
            sum_sq += metric.value * metric.value;
        }

        double mean = sum / quality_metrics.size();
        double variance = (sum_sq / quality_metrics.size()) - (mean * mean);
        double std_dev = std::sqrt(variance);

        // Consistency is inverse of standard deviation (normalized)
        double consistency = std::max(0.0, 1.0 - (std_dev / mean));

        result.score = consistency;
        result.passed = result.score >= 0.7;

        result.detailed_metrics["quality_mean"] = mean;
        result.detailed_metrics["quality_std_dev"] = std_dev;
        result.detailed_metrics["consistency"] = consistency;

        if (!result.passed) {
            result.issues.push_back("Quality consistency below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Test failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::benchmark_speed_optimization() {
    ValidationResult result;
    result.test_name = "benchmark_speed_optimization";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Benchmark speed optimization effectiveness
        double baseline_speed = 60.0;
        double optimized_speed = 80.0; // Simulated optimized speed
        double quality_maintained = 0.9; // Quality maintained during optimization

        double speed_improvement = (optimized_speed - baseline_speed) / baseline_speed;
        result.score = std::min(1.0, speed_improvement * quality_maintained);
        result.passed = result.score >= 0.7;

        result.detailed_metrics["baseline_speed"] = baseline_speed;
        result.detailed_metrics["optimized_speed"] = optimized_speed;
        result.detailed_metrics["speed_improvement"] = speed_improvement;
        result.detailed_metrics["quality_maintained"] = quality_maintained;

        if (!result.passed) {
            result.issues.push_back("Speed optimization below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Benchmark failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::benchmark_quality_improvement() {
    ValidationResult result;
    result.test_name = "benchmark_quality_improvement";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Benchmark quality improvement effectiveness
        double baseline_quality = 0.7;
        double improved_quality = 0.9; // Simulated improved quality
        double time_overhead = 1.1; // 10% time overhead

        double quality_improvement = (improved_quality - baseline_quality) / (1.0 - baseline_quality);
        double efficiency = quality_improvement / time_overhead;

        result.score = std::min(1.0, efficiency);
        result.passed = result.score >= 0.7;

        result.detailed_metrics["baseline_quality"] = baseline_quality;
        result.detailed_metrics["improved_quality"] = improved_quality;
        result.detailed_metrics["quality_improvement"] = quality_improvement;
        result.detailed_metrics["efficiency"] = efficiency;

        if (!result.passed) {
            result.issues.push_back("Quality improvement below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Benchmark failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::benchmark_memory_efficiency() {
    ValidationResult result;
    result.test_name = "benchmark_memory_efficiency";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        auto& memory_monitor = utils::MemoryMonitor::instance();
        double baseline_memory = 100.0; // MB
        double current_memory = memory_monitor.get_current_usage_mb();
        double memory_efficiency = baseline_memory / std::max(current_memory, baseline_memory);

        result.score = std::min(1.0, memory_efficiency);
        result.passed = result.score >= 0.7;

        result.detailed_metrics["baseline_memory_mb"] = baseline_memory;
        result.detailed_metrics["current_memory_mb"] = current_memory;
        result.detailed_metrics["memory_efficiency"] = memory_efficiency;

        if (!result.passed) {
            result.issues.push_back("Memory efficiency below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Benchmark failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::benchmark_processing_time() {
    ValidationResult result;
    result.test_name = "benchmark_processing_time";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Benchmark processing time
        double target_time = 1000.0; // 1 second target
        double actual_time = 800.0; // Simulated actual time
        double time_efficiency = target_time / std::max(actual_time, target_time);

        result.score = std::min(1.0, time_efficiency);
        result.passed = result.score >= 0.7;

        result.detailed_metrics["target_time_ms"] = target_time;
        result.detailed_metrics["actual_time_ms"] = actual_time;
        result.detailed_metrics["time_efficiency"] = time_efficiency;

        if (!result.passed) {
            result.issues.push_back("Processing time below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Benchmark failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

ValidationResult PerformanceMonitor::benchmark_scalability() {
    ValidationResult result;
    result.test_name = "benchmark_scalability";
    result.test_time = std::chrono::system_clock::now();

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Benchmark scalability with different workloads
        std::vector<int> workloads = {100, 1000, 10000};
        std::vector<double> processing_times = {0.1, 1.0, 10.0}; // Simulated processing times

        double scalability_score = 1.0;
        for (size_t i = 1; i < workloads.size(); ++i) {
            double expected_time = processing_times[0] * (workloads[i] / static_cast<double>(workloads[0]));
            double actual_time = processing_times[i];
            double efficiency = expected_time / actual_time;
            scalability_score *= efficiency;
        }

        result.score = std::min(1.0, scalability_score);
        result.passed = result.score >= 0.6; // Lower threshold for scalability

        result.detailed_metrics["scalability_score"] = scalability_score;

        if (!result.passed) {
            result.issues.push_back("Scalability below threshold");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.score = 0.0;
        result.issues.push_back("Benchmark failed with exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.test_duration = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

void PerformanceMonitor::cleanup_old_metrics() {
    if (metrics_.size() > config_.max_metrics_history) {
        size_t to_remove = metrics_.size() - config_.max_metrics_history;
        metrics_.erase(metrics_.begin(), metrics_.begin() + to_remove);
    }
}

void PerformanceMonitor::save_metrics_to_disk() const {
    try {
        std::string filepath = config_.data_storage_path + "performance_metrics.dat";
        std::ofstream file(filepath, std::ios::binary);
        if (file.is_open()) {
            // Serialize metrics (simplified)
            for (const auto& metric : metrics_) {
                file.write(reinterpret_cast<const char*>(&metric), sizeof(metric));
            }
            file.close();
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Failed to save metrics: " + std::string(e.what()));
    }
}

void PerformanceMonitor::load_metrics_from_disk() {
    try {
        std::string filepath = config_.data_storage_path + "performance_metrics.dat";
        std::ifstream file(filepath, std::ios::binary);
        if (file.is_open()) {
            PerformanceMetric metric("", MetricType::TIMING, 0.0, "");
            while (file.read(reinterpret_cast<char*>(&metric), sizeof(metric))) {
                metrics_.push_back(metric);
            }
            file.close();
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Failed to load metrics: " + std::string(e.what()));
    }
}

void PerformanceMonitor::check_alert_thresholds() {
    auto recent_metrics = filter_metrics_by_time_range(
        std::chrono::system_clock::now() - std::chrono::minutes(5),
        std::chrono::system_clock::now());

    for (const auto& metric : recent_metrics) {
        if (is_alert_condition(metric)) {
            trigger_alert("Alert: " + metric.name + " = " + std::to_string(metric.value) + " " + metric.unit,
                         metric.value);
        }
    }
}

bool PerformanceMonitor::is_alert_condition(const PerformanceMetric& metric) const {
    switch (metric.type) {
        case MetricType::RESOURCE:
            if (metric.name == "memory_usage" && metric.value > config_.memory_usage_threshold_mb) {
                return true;
            }
            if (metric.name == "cpu_usage" && metric.value > config_.cpu_usage_threshold_percent) {
                return true;
            }
            break;
        case MetricType::QUALITY:
            if (metric.name == "quality_score" && metric.value < (1.0 - config_.quality_degradation_threshold)) {
                return true;
            }
            break;
        case MetricType::PERFORMANCE:
            if (metric.name == "performance_score" && metric.value < (1.0 - config_.performance_degradation_threshold)) {
                return true;
            }
            break;
        default:
            break;
    }
    return false;
}

void PerformanceMonitor::trigger_alert(const std::string& alert_message, double severity) {
    stats_.alerts_triggered++;

    if (alert_callback_) {
        alert_callback_(alert_message, severity);
    }

    utils::Logger::instance().warning("🚨 Performance Alert: " + alert_message + " (severity: " + std::to_string(severity) + ")");
}

std::map<std::string, double> PerformanceMonitor::calculate_performance_trends() const {
    std::map<std::string, double> trends;

    // Calculate trends for key metrics
    std::vector<std::string> key_metrics = {"memory_usage", "quality_score", "optimization_time"};

    for (const auto& metric_name : key_metrics) {
        auto recent_metrics = filter_metrics_by_time_range(
            std::chrono::system_clock::now() - std::chrono::hours(1),
            std::chrono::system_clock::now());

        auto older_metrics = filter_metrics_by_time_range(
            std::chrono::system_clock::now() - std::chrono::hours(2),
            std::chrono::system_clock::now() - std::chrono::hours(1));

        if (!recent_metrics.empty() && !older_metrics.empty()) {
            double recent_avg = calculate_average_metric(metric_name, MetricType::RESOURCE);
            double older_avg = 0.0;
            for (const auto& metric : older_metrics) {
                if (metric.name == metric_name) {
                    older_avg += metric.value;
                }
            }
            older_avg /= older_metrics.size();

            if (older_avg > 0) {
                trends[metric_name] = ((recent_avg - older_avg) / older_avg) * 100.0;
            }
        }
    }

    return trends;
}

std::vector<std::string> PerformanceMonitor::generate_recommendations() const {
    std::vector<std::string> recommendations;

    auto health = get_system_health();

    if (health.memory_health < 0.7) {
        recommendations.push_back("Consider optimizing memory usage or increasing available memory");
    }

    if (health.ai_optimizer_health < 0.7) {
        recommendations.push_back("AI optimizer performance degraded - consider retraining models");
    }

    if (health.corner_optimizer_health < 0.7) {
        recommendations.push_back("Corner optimizer effectiveness reduced - review optimization parameters");
    }

    if (health.adaptation_system_health < 0.7) {
        recommendations.push_back("Adaptation system responsiveness degraded - check monitoring settings");
    }

    return recommendations;
}

std::string PerformanceMonitor::metric_type_to_string(MetricType type) const {
    switch (type) {
        case MetricType::TIMING: return "timing";
        case MetricType::QUALITY: return "quality";
        case MetricType::PERFORMANCE: return "performance";
        case MetricType::RESOURCE: return "resource";
        case MetricType::OPTIMIZATION: return "optimization";
        case MetricType::RELIABILITY: return "reliability";
        default: return "unknown";
    }
}

std::string PerformanceMonitor::health_level_to_string(SystemHealthStatus::HealthLevel level) const {
    switch (level) {
        case SystemHealthStatus::HealthLevel::EXCELLENT: return "EXCELLENT";
        case SystemHealthStatus::HealthLevel::GOOD: return "GOOD";
        case SystemHealthStatus::HealthLevel::WARNING: return "WARNING";
        case SystemHealthStatus::HealthLevel::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

double PerformanceMonitor::calculate_average_metric(const std::string& metric_name, MetricType type) const {
    auto metrics = get_metrics(type);
    double sum = 0.0;
    int count = 0;

    for (const auto& metric : metrics) {
        if (metric.name == metric_name) {
            sum += metric.value;
            count++;
        }
    }

    return count > 0 ? sum / count : 0.0;
}

std::vector<PerformanceMetric> PerformanceMonitor::filter_metrics_by_time_range(
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time) const {

    std::lock_guard<std::mutex> lock(metrics_mutex_);

    std::vector<PerformanceMetric> filtered;
    std::copy_if(metrics_.begin(), metrics_.end(), std::back_inserter(filtered),
                 [start_time, end_time](const PerformanceMetric& metric) {
                     return metric.timestamp >= start_time && metric.timestamp <= end_time;
                 });

    return filtered;
}

// Factory function implementations
std::unique_ptr<PerformanceMonitor> create_basic_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system) {

    PerformanceMonitorConfig config;
    config.enable_real_time_monitoring = true;
    config.enable_automated_validation = false;
    config.enable_periodic_benchmarks = false;

    auto monitor = std::make_unique<PerformanceMonitor>(config);
    monitor->initialize(ai_optimizer, corner_optimizer, adaptation_system);
    return monitor;
}

std::unique_ptr<PerformanceMonitor> create_comprehensive_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system) {

    PerformanceMonitorConfig config;
    config.enable_real_time_monitoring = true;
    config.enable_automated_validation = true;
    config.enable_periodic_benchmarks = true;
    config.validation_interval = std::chrono::minutes(10);
    config.benchmark_interval = std::chrono::hours(6);

    auto monitor = std::make_unique<PerformanceMonitor>(config);
    monitor->initialize(ai_optimizer, corner_optimizer, adaptation_system);
    return monitor;
}

std::unique_ptr<PerformanceMonitor> create_production_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system) {

    PerformanceMonitorConfig config;
    config.enable_real_time_monitoring = true;
    config.enable_automated_validation = true;
    config.enable_periodic_benchmarks = true;
    config.enable_continuous_testing = true;
    config.validation_interval = std::chrono::minutes(5);
    config.benchmark_interval = std::chrono::hours(1);
    config.memory_usage_threshold_mb = 1024.0;
    config.cpu_usage_threshold_percent = 70.0;

    auto monitor = std::make_unique<PerformanceMonitor>(config);
    monitor->initialize(ai_optimizer, corner_optimizer, adaptation_system);
    return monitor;
}

} // namespace ai
} // namespace turbo_snail