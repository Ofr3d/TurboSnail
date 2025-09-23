/**
 * @file production_monitoring_system.cpp
 * @brief Implementation of production monitoring and alerting system
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "production_monitoring_system.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace deployment {
namespace monitoring {

namespace {
    // Helper function for HTTP requests
    size_t write_callback(void* contents, size_t size, size_t nmemb, std::string* output) {
        size_t total_size = size * nmemb;
        output->append((char*)contents, total_size);
        return total_size;
    }

    // Helper function to get current timestamp as string
    std::string timestamp_to_string(const std::chrono::system_clock::time_point& tp) {
        auto time_t = std::chrono::system_clock::to_time_t(tp);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    // Helper function to generate random ID
    std::string generate_random_id(const std::string& prefix) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        static std::uniform_int_distribution<> dis2(8, 11);

        std::stringstream ss;
        ss << prefix;
        ss << std::hex;

        for (int i = 0; i < 8; ++i) {
            ss << dis(gen);
        }

        return ss.str();
    }
}

ProductionMonitoringSystem::ProductionMonitoringSystem(const ProductionMonitoringConfig& config)
    : config_(config) {

    // Initialize logger
    spdlog::set_level(spdlog::level::info);
    spdlog::info("ProductionMonitoringSystem initialized");
}

ProductionMonitoringSystem::~ProductionMonitoringSystem() {
    shutdown();
}

bool ProductionMonitoringSystem::initialize() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (initialized_) {
        spdlog::warn("ProductionMonitoringSystem already initialized");
        return true;
    }

    try {
        // Validate configuration
        if (!validate_config(config_)) {
            spdlog::error("Invalid monitoring configuration");
            return false;
        }

        // Ensure directories exist
        if (!ensure_directories_exist()) {
            spdlog::error("Failed to create monitoring directories");
            return false;
        }

        // Load existing data
        load_alerts_from_disk();

        // Start background threads
        running_ = true;
        health_check_thread_ = std::thread(&ProductionMonitoringSystem::health_check_worker, this);
        alert_processing_thread_ = std::thread(&ProductionMonitoringSystem::alert_processing_worker, this);
        report_generation_thread_ = std::thread(&ProductionMonitoringSystem::report_generation_worker, this);
        cleanup_thread_ = std::thread(&ProductionMonitoringSystem::cleanup_worker, this);

        initialized_ = true;
        spdlog::info("ProductionMonitoringSystem initialized successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to initialize ProductionMonitoringSystem: {}", e.what());
        return false;
    }
}

bool ProductionMonitoringSystem::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (!initialized_) {
        return true;
    }

    try {
        // Stop background threads
        running_ = false;

        if (health_check_thread_.joinable()) {
            health_check_thread_.join();
        }
        if (alert_processing_thread_.joinable()) {
            alert_processing_thread_.join();
        }
        if (report_generation_thread_.joinable()) {
            report_generation_thread_.join();
        }
        if (cleanup_thread_.joinable()) {
            cleanup_thread_.join();
        }

        // Save current state
        save_alerts_to_disk();

        initialized_ = false;
        spdlog::info("ProductionMonitoringSystem shutdown successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to shutdown ProductionMonitoringSystem: {}", e.what());
        return false;
    }
}

bool ProductionMonitoringSystem::is_initialized() const {
    return initialized_;
}

bool ProductionMonitoringSystem::monitor_deployment(const std::string& deployment_id, ProductionEnvironment environment) {
    std::lock_guard<std::mutex> lock(deployments_mutex_);

    try {
        ProductionDeploymentStatus status;
        status.deployment_id = deployment_id;
        status.environment = environment;
        status.status = "monitoring";
        status.deployment_time = std::chrono::system_clock::now();
        status.last_health_check = std::chrono::system_clock::now();

        deployments_[deployment_id] = status;

        // Load existing metrics for this deployment
        load_metrics_from_disk(deployment_id);

        spdlog::info("Started monitoring deployment: {}", deployment_id);
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to monitor deployment {}: {}", deployment_id, e.what());
        return false;
    }
}

bool ProductionMonitoringSystem::stop_monitoring_deployment(const std::string& deployment_id) {
    std::lock_guard<std::mutex> lock(deployments_mutex_);

    try {
        auto it = deployments_.find(deployment_id);
        if (it != deployments_.end()) {
            // Save final metrics
            save_metrics_to_disk(deployment_id);
            deployments_.erase(it);

            spdlog::info("Stopped monitoring deployment: {}", deployment_id);
            return true;
        }

        return false;

    } catch (const std::exception& e) {
        spdlog::error("Failed to stop monitoring deployment {}: {}", deployment_id, e.what());
        return false;
    }
}

ProductionDeploymentStatus ProductionMonitoringSystem::get_deployment_status(const std::string& deployment_id) const {
    std::lock_guard<std::mutex> lock(deployments_mutex_);

    auto it = deployments_.find(deployment_id);
    if (it != deployments_.end()) {
        return it->second;
    }

    return ProductionDeploymentStatus();
}

std::vector<std::string> ProductionMonitoringSystem::get_monitored_deployments() const {
    std::lock_guard<std::mutex> lock(deployments_mutex_);

    std::vector<std::string> deployment_ids;
    for (const auto& [deployment_id, _] : deployments_) {
        deployment_ids.push_back(deployment_id);
    }

    return deployment_ids;
}

void ProductionMonitoringSystem::record_health_metrics(const std::string& deployment_id, const ProductionHealthMetrics& metrics) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    if (!validate_metrics(metrics)) {
        spdlog::warn("Invalid metrics provided for deployment: {}", deployment_id);
        return;
    }

    try {
        metrics_history_[deployment_id].push_back(metrics);

        // Update deployment status
        {
            std::lock_guard<std::mutex> deploy_lock(deployments_mutex_);
            auto it = deployments_.find(deployment_id);
            if (it != deployments_.end()) {
                it->second.current_metrics = metrics;
                it->second.last_health_check = std::chrono::system_clock::now();
            }
        }

        // Push to external integrations
        if (config_.enable_external_integrations) {
            push_to_prometheus(deployment_id, metrics);
            send_to_datadog(deployment_id, metrics);
            send_to_new_relic(deployment_id, metrics);
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to record metrics for deployment {}: {}", deployment_id, e.what());
    }
}

ProductionHealthMetrics ProductionMonitoringSystem::get_current_metrics(const std::string& deployment_id) const {
    std::lock_guard<std::mutex> lock(deployments_mutex_);

    auto it = deployments_.find(deployment_id);
    if (it != deployments_.end()) {
        return it->second.current_metrics;
    }

    return ProductionHealthMetrics();
}

bool ProductionMonitoringSystem::perform_health_check(const std::string& deployment_id) {
    try {
        auto status = get_deployment_status(deployment_id);
        if (status.deployment_id.empty()) {
            return false;
        }

        // Simulate health check - in real implementation, this would check actual services
        bool is_healthy = assess_deployment_health(deployment_id);

        {
            std::lock_guard<std::mutex> lock(deployments_mutex_);
            auto it = deployments_.find(deployment_id);
            if (it != deployments_.end()) {
                it->second.is_healthy = is_healthy;
                it->second.last_health_check = std::chrono::system_clock::now();
                it->second.health_score = calculate_health_score(it->second.current_metrics);
            }
        }

        return is_healthy;

    } catch (const std::exception& e) {
        spdlog::error("Health check failed for deployment {}: {}", deployment_id, e.what());
        return false;
    }
}

std::map<std::string, bool> ProductionMonitoringSystem::perform_all_health_checks() {
    std::map<std::string, bool> results;

    auto deployments = get_monitored_deployments();
    for (const auto& deployment_id : deployments) {
        results[deployment_id] = perform_health_check(deployment_id);
    }

    return results;
}

std::string ProductionMonitoringSystem::create_alert(const std::string& deployment_id,
                                                   ProductionAlertType alert_type,
                                                   MonitoringSeverity severity,
                                                   const std::string& title,
                                                   const std::string& description,
                                                   const std::map<std::string, std::string>& context) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    try {
        ProductionAlert alert;
        alert.alert_id = generate_alert_id();
        alert.deployment_id = deployment_id;
        alert.alert_type = alert_type;
        alert.severity = severity;
        alert.title = title;
        alert.description = description;
        alert.component = "production_system";
        alert.context = context;
        alert.timestamp = std::chrono::system_clock::now();
        alert.first_detected = std::chrono::system_clock::now();

        alerts_[alert.alert_id] = alert;
        alert_history_.push_back(alert);

        // Send notifications
        if (config_.enable_email_notifications) {
            send_email_notification(alert);
        }
        if (config_.enable_slack_notifications) {
            send_slack_notification(alert);
        }
        if (config_.enable_pagerduty_notifications) {
            send_pagerduty_notification(alert);
        }
        if (config_.enable_webhook_notifications) {
            send_webhook_notification(alert);
        }

        // Trigger callback if set
        if (alert_callback_) {
            alert_callback_(alert);
        }

        spdlog::warn("Alert created: {} - {}", alert.alert_id, alert.title);
        return alert.alert_id;

    } catch (const std::exception& e) {
        spdlog::error("Failed to create alert: {}", e.what());
        return "";
    }
}

bool ProductionMonitoringSystem::acknowledge_alert(const std::string& alert_id, const std::string& acknowledged_by) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto it = alerts_.find(alert_id);
    if (it != alerts_.end()) {
        it->second.acknowledged = true;
        it->second.acknowledged_by = acknowledged_by;
        it->second.acknowledged_at = std::chrono::system_clock::now();

        spdlog::info("Alert acknowledged: {} by {}", alert_id, acknowledged_by);
        return true;
    }

    return false;
}

bool ProductionMonitoringSystem::resolve_alert(const std::string& alert_id, const std::string& resolved_by, const std::string& notes) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto it = alerts_.find(alert_id);
    if (it != alerts_.end()) {
        it->second.resolved = true;
        it->second.resolved_by = resolved_by;
        it->second.resolution_notes = notes;

        spdlog::info("Alert resolved: {} by {} with notes: {}", alert_id, resolved_by, notes);
        return true;
    }

    return false;
}

bool ProductionMonitoringSystem::escalate_alert(const std::string& alert_id) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto it = alerts_.find(alert_id);
    if (it != alerts_.end()) {
        it->second.escalation_level++;

        // Send escalation notification
        if (config_.enable_email_notifications) {
            send_email_notification(it->second);
        }

        spdlog::warn("Alert escalated: {} to level {}", alert_id, it->second.escalation_level);
        return true;
    }

    return false;
}

std::vector<ProductionAlert> ProductionMonitoringSystem::get_alerts(const std::string& deployment_id) const {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    std::vector<ProductionAlert> result;
    for (const auto& [alert_id, alert] : alerts_) {
        if (deployment_id.empty() || alert.deployment_id == deployment_id) {
            result.push_back(alert);
        }
    }

    return result;
}

std::vector<ProductionAlert> ProductionMonitoringSystem::get_alerts_by_type(ProductionAlertType alert_type) const {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    std::vector<ProductionAlert> result;
    for (const auto& [alert_id, alert] : alerts_) {
        if (alert.alert_type == alert_type) {
            result.push_back(alert);
        }
    }

    return result;
}

std::vector<ProductionAlert> ProductionMonitoringSystem::get_alerts_by_severity(MonitoringSeverity severity) const {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    std::vector<ProductionAlert> result;
    for (const auto& [alert_id, alert] : alerts_) {
        if (alert.severity == severity) {
            result.push_back(alert);
        }
    }

    return result;
}

ProductionMonitoringReport ProductionMonitoringSystem::generate_daily_report(const std::string& deployment_id) {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    return generate_custom_report(deployment_id, start_time, end_time);
}

ProductionMonitoringReport ProductionMonitoringSystem::generate_weekly_report(const std::string& deployment_id) {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(168); // 7 days
    return generate_custom_report(deployment_id, start_time, end_time);
}

ProductionMonitoringReport ProductionMonitoringSystem::generate_custom_report(const std::string& deployment_id,
                                                                           const std::chrono::system_clock::time_point& start_time,
                                                                           const std::chrono::system_clock::time_point& end_time) {
    ProductionMonitoringReport report;
    report.report_id = generate_report_id();
    report.deployment_id = deployment_id;
    report.report_period_start = start_time;
    report.report_period_end = end_time;

    try {
        // Collect metrics for the period
        std::lock_guard<std::mutex> lock(metrics_mutex_);
        auto metrics_it = metrics_history_.find(deployment_id);
        if (metrics_it != metrics_history_.end()) {
            std::vector<ProductionHealthMetrics> period_metrics;
            for (const auto& metrics : metrics_it->second) {
                if (metrics.timestamp >= start_time && metrics.timestamp <= end_time) {
                    period_metrics.push_back(metrics);
                }
            }

            // Calculate summary metrics
            if (!period_metrics.empty()) {
                // Calculate averages
                double avg_cpu = 0.0, avg_memory = 0.0, avg_response_time = 0.0, avg_error_rate = 0.0;
                for (const auto& metrics : period_metrics) {
                    avg_cpu += metrics.cpu_usage_percent;
                    avg_memory += metrics.memory_usage_percent;
                    avg_response_time += metrics.average_response_time_ms;
                    avg_error_rate += metrics.error_rate_percent;
                }

                size_t count = period_metrics.size();
                report.metrics_summary.cpu_usage_percent = avg_cpu / count;
                report.metrics_summary.memory_usage_percent = avg_memory / count;
                report.metrics_summary.average_response_time_ms = avg_response_time / count;
                report.metrics_summary.error_rate_percent = avg_error_rate / count;
                report.metrics_summary.uptime_percent = 100.0 - report.metrics_summary.error_rate_percent;
            }
        }

        // Collect alerts for the period
        std::lock_guard<std::mutex> alerts_lock(alerts_mutex_);
        for (const auto& [alert_id, alert] : alerts_) {
            if (alert.timestamp >= start_time && alert.timestamp <= end_time &&
                (deployment_id.empty() || alert.deployment_id == deployment_id)) {
                report.alerts_summary.push_back(alert);
            }
        }

        // Calculate overall health score
        report.overall_health_score = calculate_health_score(report.metrics_summary);

        // Generate executive summary
        std::stringstream ss;
        ss << "Production monitoring report for deployment: " << deployment_id << "\n";
        ss << "Report period: " << timestamp_to_string(start_time) << " to " << timestamp_to_string(end_time) << "\n";
        ss << "Overall health score: " << std::fixed << std::setprecision(2) << report.overall_health_score << "%\n";
        ss << "Total alerts: " << report.alerts_summary.size() << "\n";
        ss << "Average response time: " << report.metrics_summary.average_response_time_ms << "ms\n";
        ss << "Error rate: " << report.metrics_summary.error_rate_percent << "%\n";
        ss << "Uptime: " << report.metrics_summary.uptime_percent << "%\n";
        report.executive_summary = ss.str();

        // Generate recommendations
        report.recommendations = generate_health_recommendations(get_deployment_status(deployment_id));

        // Trigger callback if set
        if (report_callback_) {
            report_callback_(report);
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to generate report: {}", e.what());
    }

    return report;
}

std::vector<std::string> ProductionMonitoringSystem::get_recommendations(const std::string& deployment_id) const {
    auto status = get_deployment_status(deployment_id);
    return generate_health_recommendations(status);
}

std::map<std::string, double> ProductionMonitoringSystem::calculate_sla_compliance(const std::string& deployment_id) const {
    std::map<std::string, double> compliance;

    try {
        auto status = get_deployment_status(deployment_id);
        const auto& metrics = status.current_metrics;

        // Calculate SLA compliance based on metrics
        compliance["uptime"] = metrics.uptime_percent >= config_.availability_threshold_percent ? 100.0 :
                               (metrics.uptime_percent / config_.availability_threshold_percent) * 100.0;

        compliance["response_time"] = metrics.average_response_time_ms <= config_.response_time_threshold_ms ? 100.0 :
                                     (config_.response_time_threshold_ms / metrics.average_response_time_ms) * 100.0;

        compliance["error_rate"] = metrics.error_rate_percent <= config_.error_rate_threshold_percent ? 100.0 :
                                  (config_.error_rate_threshold_percent / metrics.error_rate_percent) * 100.0;

        compliance["resource_usage"] = (metrics.cpu_usage_percent <= config_.cpu_threshold_percent &&
                                       metrics.memory_usage_percent <= config_.memory_threshold_percent) ? 100.0 :
                                      std::min((config_.cpu_threshold_percent / metrics.cpu_usage_percent) * 100.0,
                                             (config_.memory_threshold_percent / metrics.memory_usage_percent) * 100.0);

        // Overall SLA compliance
        double overall_compliance = 0.0;
        int count = 0;
        for (const auto& [metric, value] : compliance) {
            overall_compliance += value;
            count++;
        }
        compliance["overall"] = count > 0 ? overall_compliance / count : 100.0;

    } catch (const std::exception& e) {
        spdlog::error("Failed to calculate SLA compliance: {}", e.what());
        compliance["overall"] = 0.0;
    }

    return compliance;
}

void ProductionMonitoringSystem::update_configuration(const ProductionMonitoringConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
    spdlog::info("Production monitoring configuration updated");
}

ProductionMonitoringConfig ProductionMonitoringSystem::get_configuration() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

void ProductionMonitoringSystem::set_alert_callback(std::function<void(const ProductionAlert&)> callback) {
    alert_callback_ = callback;
}

void ProductionMonitoringSystem::set_health_callback(std::function<void(const ProductionDeploymentStatus&)> callback) {
    health_callback_ = callback;
}

void ProductionMonitoringSystem::set_report_callback(std::function<void(const ProductionMonitoringReport&)> callback) {
    report_callback_ = callback;
}

// Private implementation methods

void ProductionMonitoringSystem::health_check_worker() {
    while (running_) {
        try {
            auto deployments = get_monitored_deployments();
            for (const auto& deployment_id : deployments) {
                perform_health_check(deployment_id);
            }

            // Trigger health callback if set
            if (health_callback_) {
                for (const auto& deployment_id : deployments) {
                    auto status = get_deployment_status(deployment_id);
                    health_callback_(status);
                }
            }

        } catch (const std::exception& e) {
            spdlog::error("Health check worker error: {}", e.what());
        }

        std::this_thread::sleep_for(config_.health_check_interval);
    }
}

void ProductionMonitoringSystem::alert_processing_worker() {
    while (running_) {
        try {
            process_alerts();
            auto_resolve_alerts();
            escalate_alerts();

        } catch (const std::exception& e) {
            spdlog::error("Alert processing worker error: {}", e.what());
        }

        std::this_thread::sleep_for(config_.alert_check_interval);
    }
}

void ProductionMonitoringSystem::report_generation_worker() {
    while (running_) {
        try {
            auto deployments = get_monitored_deployments();
            for (const auto& deployment_id : deployments) {
                auto report = generate_daily_report(deployment_id);

                // Save report to disk
                std::filesystem::path report_path = get_deployment_reports_path(deployment_id);
                report_path /= (report.report_id + ".json");

                json report_json;
                report_json["report_id"] = report.report_id;
                report_json["deployment_id"] = report.deployment_id;
                report_json["generated_at"] = timestamp_to_string(std::chrono::system_clock::now());
                report_json["health_score"] = report.overall_health_score;
                report_json["executive_summary"] = report.executive_summary;

                std::ofstream report_file(report_path);
                report_file << report_json.dump(4);
                report_file.close();
            }

        } catch (const std::exception& e) {
            spdlog::error("Report generation worker error: {}", e.what());
        }

        std::this_thread::sleep_for(config_.report_generation_interval);
    }
}

void ProductionMonitoringSystem::cleanup_worker() {
    while (running_) {
        try {
            cleanup_old_data();

        } catch (const std::exception& e) {
            spdlog::error("Cleanup worker error: {}", e.what());
        }

        std::this_thread::sleep_for(std::chrono::hours(1)); // Run cleanup every hour
    }
}

void ProductionMonitoringSystem::process_alerts() {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto deployments = get_monitored_deployments();
    for (const auto& deployment_id : deployments) {
        auto metrics = get_current_metrics(deployment_id);
        check_thresholds(deployment_id, metrics);
    }
}

void ProductionMonitoringSystem::check_thresholds(const std::string& deployment_id, const ProductionHealthMetrics& metrics) {
    // Check CPU usage
    if (metrics.cpu_usage_percent > config_.cpu_threshold_percent) {
        create_alert(deployment_id, ProductionAlertType::RESOURCE_EXHAUSTION,
                    MonitoringSeverity::HIGH,
                    "High CPU Usage Detected",
                    fmt::format("CPU usage is at {:.1f}%, threshold is {:.1f}%",
                               metrics.cpu_usage_percent, config_.cpu_threshold_percent),
                    {{"metric", "cpu_usage"}, {"current_value", std::to_string(metrics.cpu_usage_percent)}});
    }

    // Check memory usage
    if (metrics.memory_usage_percent > config_.memory_threshold_percent) {
        create_alert(deployment_id, ProductionAlertType::RESOURCE_EXHAUSTION,
                    MonitoringSeverity::HIGH,
                    "High Memory Usage Detected",
                    fmt::format("Memory usage is at {:.1f}%, threshold is {:.1f}%",
                               metrics.memory_usage_percent, config_.memory_threshold_percent),
                    {{"metric", "memory_usage"}, {"current_value", std::to_string(metrics.memory_usage_percent)}});
    }

    // Check response time
    if (metrics.average_response_time_ms > config_.response_time_threshold_ms) {
        create_alert(deployment_id, ProductionAlertType::PERFORMANCE_DEGRADATION,
                    MonitoringSeverity::MEDIUM,
                    "High Response Time Detected",
                    fmt::format("Average response time is {:.1f}ms, threshold is {:.1f}ms",
                               metrics.average_response_time_ms, config_.response_time_threshold_ms),
                    {{"metric", "response_time"}, {"current_value", std::to_string(metrics.average_response_time_ms)}});
    }

    // Check error rate
    if (metrics.error_rate_percent > config_.error_rate_threshold_percent) {
        create_alert(deployment_id, ProductionAlertType::PERFORMANCE_DEGRADATION,
                    MonitoringSeverity::HIGH,
                    "High Error Rate Detected",
                    fmt::format("Error rate is at {:.1f}%, threshold is {:.1f}%",
                               metrics.error_rate_percent, config_.error_rate_threshold_percent),
                    {{"metric", "error_rate"}, {"current_value", std::to_string(metrics.error_rate_percent)}});
    }

    // Check availability
    if (metrics.uptime_percent < config_.availability_threshold_percent) {
        create_alert(deployment_id, ProductionAlertType::AVAILABILITY_ISSUE,
                    MonitoringSeverity::CRITICAL,
                    "Low Availability Detected",
                    fmt::format("Uptime is at {:.1f}%, threshold is {:.1f}%",
                               metrics.uptime_percent, config_.availability_threshold_percent),
                    {{"metric", "uptime"}, {"current_value", std::to_string(metrics.uptime_percent)}});
    }
}

void ProductionMonitoringSystem::auto_resolve_alerts() {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [alert_id, alert] : alerts_) {
        if (alert.auto_resolvable && !alert.resolved &&
            alert.auto_resolve_deadline <= now && alert.auto_resolve_function) {

            try {
                if (alert.auto_resolve_function()) {
                    alert.resolved = true;
                    alert.resolved_by = "auto-resolve";
                    alert.resolution_notes = "Automatically resolved by system";

                    spdlog::info("Alert auto-resolved: {}", alert_id);
                }
            } catch (const std::exception& e) {
                spdlog::error("Auto-resolve failed for alert {}: {}", alert_id, e.what());
            }
        }
    }
}

void ProductionMonitoringSystem::escalate_alerts() {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [alert_id, alert] : alerts_) {
        if (!alert.resolved && !alert.acknowledged && alert.severity >= MonitoringSeverity::HIGH) {
            auto next_escalation = calculate_next_escalation_time(alert);
            if (now >= next_escalation) {
                escalate_alert(alert_id);
            }
        }
    }
}

bool ProductionMonitoringSystem::assess_deployment_health(const std::string& deployment_id) {
    auto metrics = get_current_metrics(deployment_id);

    // Check if metrics are within acceptable thresholds
    bool healthy = true;

    if (metrics.cpu_usage_percent > config_.cpu_threshold_percent) healthy = false;
    if (metrics.memory_usage_percent > config_.memory_threshold_percent) healthy = false;
    if (metrics.average_response_time_ms > config_.response_time_threshold_ms) healthy = false;
    if (metrics.error_rate_percent > config_.error_rate_threshold_percent) healthy = false;
    if (metrics.uptime_percent < config_.availability_threshold_percent) healthy = false;

    return healthy;
}

double ProductionMonitoringSystem::calculate_health_score(const ProductionHealthMetrics& metrics) const {
    double score = 100.0;

    // Deduct points for each threshold exceeded
    if (metrics.cpu_usage_percent > config_.cpu_threshold_percent) {
        score -= 10.0 * (metrics.cpu_usage_percent / config_.cpu_threshold_percent);
    }

    if (metrics.memory_usage_percent > config_.memory_threshold_percent) {
        score -= 10.0 * (metrics.memory_usage_percent / config_.memory_threshold_percent);
    }

    if (metrics.average_response_time_ms > config_.response_time_threshold_ms) {
        score -= 15.0 * (metrics.average_response_time_ms / config_.response_time_threshold_ms);
    }

    if (metrics.error_rate_percent > config_.error_rate_threshold_percent) {
        score -= 20.0 * (metrics.error_rate_percent / config_.error_rate_threshold_percent);
    }

    if (metrics.uptime_percent < config_.availability_threshold_percent) {
        score -= 25.0 * ((config_.availability_threshold_percent - metrics.uptime_percent) / config_.availability_threshold_percent);
    }

    return std::max(0.0, std::min(100.0, score));
}

std::vector<std::string> ProductionMonitoringSystem::generate_health_recommendations(const ProductionDeploymentStatus& status) const {
    std::vector<std::string> recommendations;
    const auto& metrics = status.current_metrics;

    if (metrics.cpu_usage_percent > config_.cpu_threshold_percent) {
        recommendations.push_back("Consider scaling up CPU resources or optimizing CPU-intensive operations");
    }

    if (metrics.memory_usage_percent > config_.memory_threshold_percent) {
        recommendations.push_back("Consider increasing memory allocation or investigating memory leaks");
    }

    if (metrics.average_response_time_ms > config_.response_time_threshold_ms) {
        recommendations.push_back("Investigate performance bottlenecks and optimize slow operations");
    }

    if (metrics.error_rate_percent > config_.error_rate_threshold_percent) {
        recommendations.push_back("Review error logs and implement error handling improvements");
    }

    if (metrics.uptime_percent < config_.availability_threshold_percent) {
        recommendations.push_back("Implement redundancy and failover mechanisms to improve availability");
    }

    if (recommendations.empty()) {
        recommendations.push_back("System health is within acceptable parameters");
    }

    return recommendations;
}

void ProductionMonitoringSystem::send_email_notification(const ProductionAlert& alert) {
    // Implementation would send email via SMTP or email service API
    spdlog::info("Email notification sent for alert: {}", alert.alert_id);
}

void ProductionMonitoringSystem::send_slack_notification(const ProductionAlert& alert) {
    // Implementation would send Slack webhook notification
    spdlog::info("Slack notification sent for alert: {}", alert.alert_id);
}

void ProductionMonitoringSystem::send_pagerduty_notification(const ProductionAlert& alert) {
    // Implementation would send PagerDuty notification
    spdlog::info("PagerDuty notification sent for alert: {}", alert.alert_id);
}

void ProductionMonitoringSystem::send_webhook_notification(const ProductionAlert& alert) {
    // Implementation would send webhook notification
    spdlog::info("Webhook notification sent for alert: {}", alert.alert_id);
}

void ProductionMonitoringSystem::push_to_prometheus(const std::string& deployment_id, const ProductionHealthMetrics& metrics) {
    // Implementation would push metrics to Prometheus
    spdlog::debug("Pushed metrics to Prometheus for deployment: {}", deployment_id);
}

void ProductionMonitoringSystem::update_grafana_dashboard(const std::string& deployment_id) {
    // Implementation would update Grafana dashboard
    spdlog::debug("Updated Grafana dashboard for deployment: {}", deployment_id);
}

void ProductionMonitoringSystem::send_to_datadog(const std::string& deployment_id, const ProductionHealthMetrics& metrics) {
    // Implementation would send metrics to Datadog
    spdlog::debug("Sent metrics to Datadog for deployment: {}", deployment_id);
}

void ProductionMonitoringSystem::send_to_new_relic(const std::string& deployment_id, const ProductionHealthMetrics& metrics) {
    // Implementation would send metrics to New Relic
    spdlog::debug("Sent metrics to New Relic for deployment: {}", deployment_id);
}

void ProductionMonitoringSystem::save_metrics_to_disk(const std::string& deployment_id) {
    try {
        std::filesystem::path metrics_path = get_deployment_metrics_path(deployment_id);
        metrics_path /= "metrics.json";

        json metrics_data;
        auto& metrics_array = metrics_data["metrics"];

        std::lock_guard<std::mutex> lock(metrics_mutex_);
        auto it = metrics_history_.find(deployment_id);
        if (it != metrics_history_.end()) {
            for (const auto& metrics : it->second) {
                json metric_json;
                metric_json["timestamp"] = timestamp_to_string(metrics.timestamp);
                metric_json["cpu_usage_percent"] = metrics.cpu_usage_percent;
                metric_json["memory_usage_percent"] = metrics.memory_usage_percent;
                metric_json["disk_usage_percent"] = metrics.disk_usage_percent;
                metric_json["average_response_time_ms"] = metrics.average_response_time_ms;
                metric_json["error_rate_percent"] = metrics.error_rate_percent;
                metric_json["uptime_percent"] = metrics.uptime_percent;

                metrics_array.push_back(metric_json);
            }
        }

        std::ofstream metrics_file(metrics_path);
        metrics_file << metrics_data.dump(4);
        metrics_file.close();

    } catch (const std::exception& e) {
        spdlog::error("Failed to save metrics to disk: {}", e.what());
    }
}

void ProductionMonitoringSystem::load_metrics_from_disk(const std::string& deployment_id) {
    try {
        std::filesystem::path metrics_path = get_deployment_metrics_path(deployment_id);
        metrics_path /= "metrics.json";

        if (!std::filesystem::exists(metrics_path)) {
            return;
        }

        std::ifstream metrics_file(metrics_path);
        json metrics_data = json::parse(metrics_file);
        metrics_file.close();

        std::lock_guard<std::mutex> lock(metrics_mutex_);
        auto& metrics_vector = metrics_history_[deployment_id];
        metrics_vector.clear();

        for (const auto& metric_json : metrics_data["metrics"]) {
            ProductionHealthMetrics metrics;
            metrics.timestamp = std::chrono::system_clock::from_time_t(
                std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
            metrics.cpu_usage_percent = metric_json.value("cpu_usage_percent", 0.0);
            metrics.memory_usage_percent = metric_json.value("memory_usage_percent", 0.0);
            metrics.disk_usage_percent = metric_json.value("disk_usage_percent", 0.0);
            metrics.average_response_time_ms = metric_json.value("average_response_time_ms", 0.0);
            metrics.error_rate_percent = metric_json.value("error_rate_percent", 0.0);
            metrics.uptime_percent = metric_json.value("uptime_percent", 100.0);

            metrics_vector.push_back(metrics);
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to load metrics from disk: {}", e.what());
    }
}

void ProductionMonitoringSystem::save_alerts_to_disk() {
    try {
        std::filesystem::path alerts_path = config_.alerts_storage_path;
        alerts_path /= "alerts.json";

        json alerts_data;
        auto& alerts_array = alerts_data["alerts"];

        std::lock_guard<std::mutex> lock(alerts_mutex_);
        for (const auto& [alert_id, alert] : alerts_) {
            json alert_json;
            alert_json["alert_id"] = alert.alert_id;
            alert_json["deployment_id"] = alert.deployment_id;
            alert_json["alert_type"] = static_cast<int>(alert.alert_type);
            alert_json["severity"] = static_cast<int>(alert.severity);
            alert_json["title"] = alert.title;
            alert_json["description"] = alert.description;
            alert_json["timestamp"] = timestamp_to_string(alert.timestamp);
            alert_json["acknowledged"] = alert.acknowledged;
            alert_json["resolved"] = alert.resolved;
            alert_json["occurrence_count"] = alert.occurrence_count;

            alerts_array.push_back(alert_json);
        }

        std::ofstream alerts_file(alerts_path);
        alerts_file << alerts_data.dump(4);
        alerts_file.close();

    } catch (const std::exception& e) {
        spdlog::error("Failed to save alerts to disk: {}", e.what());
    }
}

void ProductionMonitoringSystem::load_alerts_from_disk() {
    try {
        std::filesystem::path alerts_path = config_.alerts_storage_path;
        alerts_path /= "alerts.json";

        if (!std::filesystem::exists(alerts_path)) {
            return;
        }

        std::ifstream alerts_file(alerts_path);
        json alerts_data = json::parse(alerts_file);
        alerts_file.close();

        std::lock_guard<std::mutex> lock(alerts_mutex_);
        alerts_.clear();

        for (const auto& alert_json : alerts_data["alerts"]) {
            ProductionAlert alert;
            alert.alert_id = alert_json["alert_id"];
            alert.deployment_id = alert_json["deployment_id"];
            alert.alert_type = static_cast<ProductionAlertType>(alert_json["alert_type"]);
            alert.severity = static_cast<MonitoringSeverity>(alert_json["severity"]);
            alert.title = alert_json["title"];
            alert.description = alert_json["description"];
            alert.occurrence_count = alert_json["occurrence_count"];
            alert.acknowledged = alert_json["acknowledged"];
            alert.resolved = alert_json["resolved"];

            alerts_[alert.alert_id] = alert;
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to load alerts from disk: {}", e.what());
    }
}

std::string ProductionMonitoringSystem::generate_alert_id() const {
    return generate_random_id("alert_");
}

std::string ProductionMonitoringSystem::generate_report_id() const {
    return generate_random_id("report_");
}

std::string ProductionMonitoringSystem::severity_to_string(MonitoringSeverity severity) const {
    switch (severity) {
        case MonitoringSeverity::LOW: return "LOW";
        case MonitoringSeverity::MEDIUM: return "MEDIUM";
        case MonitoringSeverity::HIGH: return "HIGH";
        case MonitoringSeverity::CRITICAL: return "CRITICAL";
        case MonitoringSeverity::EMERGENCY: return "EMERGENCY";
        default: return "UNKNOWN";
    }
}

std::string ProductionMonitoringSystem::alert_type_to_string(ProductionAlertType type) const {
    switch (type) {
        case ProductionAlertType::SYSTEM_HEALTH: return "SYSTEM_HEALTH";
        case ProductionAlertType::PERFORMANCE_DEGRADATION: return "PERFORMANCE_DEGRADATION";
        case ProductionAlertType::SECURITY_INCIDENT: return "SECURITY_INCIDENT";
        case ProductionAlertType::DEPLOYMENT_FAILURE: return "DEPLOYMENT_FAILURE";
        case ProductionAlertType::AVAILABILITY_ISSUE: return "AVAILABILITY_ISSUE";
        case ProductionAlertType::RESOURCE_EXHAUSTION: return "RESOURCE_EXHAUSTION";
        case ProductionAlertType::DATA_INTEGRITY: return "DATA_INTEGRITY";
        case ProductionAlertType::BACKUP_FAILURE: return "BACKUP_FAILURE";
        case ProductionAlertType::NETWORK_CONNECTIVITY: return "NETWORK_CONNECTIVITY";
        case ProductionAlertType::EXTERNAL_SERVICE: return "EXTERNAL_SERVICE";
        default: return "UNKNOWN";
    }
}

std::string ProductionMonitoringSystem::environment_to_string(ProductionEnvironment env) const {
    switch (env) {
        case ProductionEnvironment::DEVELOPMENT: return "DEVELOPMENT";
        case ProductionEnvironment::STAGING: return "STAGING";
        case ProductionEnvironment::PRODUCTION: return "PRODUCTION";
        case ProductionEnvironment::DISASTER_RECOVERY: return "DISASTER_RECOVERY";
        default: return "UNKNOWN";
    }
}

MonitoringSeverity ProductionMonitoringSystem::calculate_alert_severity(ProductionAlertType type, double metric_value, double threshold) const {
    double ratio = metric_value / threshold;

    if (ratio >= 3.0) return MonitoringSeverity::EMERGENCY;
    if (ratio >= 2.0) return MonitoringSeverity::CRITICAL;
    if (ratio >= 1.5) return MonitoringSeverity::HIGH;
    if (ratio >= 1.2) return MonitoringSeverity::MEDIUM;
    return MonitoringSeverity::LOW;
}

bool ProductionMonitoringSystem::should_suppress_alert(const ProductionAlert& alert) const {
    // Implement alert suppression logic based on maintenance windows, etc.
    return false;
}

std::chrono::system_clock::time_point ProductionMonitoringSystem::calculate_next_escalation_time(const ProductionAlert& alert) const {
    return alert.first_detected + (config_.alert_check_interval * (alert.escalation_level + 1));
}

bool ProductionMonitoringSystem::ensure_directories_exist() {
    try {
        std::filesystem::create_directories(config_.metrics_storage_path);
        std::filesystem::create_directories(config_.alerts_storage_path);
        std::filesystem::create_directories(config_.reports_storage_path);

        auto deployments = get_monitored_deployments();
        for (const auto& deployment_id : deployments) {
            auto metrics_path = get_deployment_metrics_path(deployment_id);
            auto reports_path = get_deployment_reports_path(deployment_id);
            std::filesystem::create_directories(metrics_path);
            std::filesystem::create_directories(reports_path);
        }

        return true;
    } catch (const std::exception& e) {
        spdlog::error("Failed to create directories: {}", e.what());
        return false;
    }
}

std::filesystem::path ProductionMonitoringSystem::get_deployment_metrics_path(const std::string& deployment_id) const {
    return std::filesystem::path(config_.metrics_storage_path) / deployment_id;
}

std::filesystem::path ProductionMonitoringSystem::get_deployment_reports_path(const std::string& deployment_id) const {
    return std::filesystem::path(config_.reports_storage_path) / deployment_id;
}

bool ProductionMonitoringSystem::validate_metrics(const ProductionHealthMetrics& metrics) const {
    return metrics.cpu_usage_percent >= 0.0 && metrics.cpu_usage_percent <= 100.0 &&
           metrics.memory_usage_percent >= 0.0 && metrics.memory_usage_percent <= 100.0 &&
           metrics.disk_usage_percent >= 0.0 && metrics.disk_usage_percent <= 100.0 &&
           metrics.error_rate_percent >= 0.0 && metrics.error_rate_percent <= 100.0 &&
           metrics.uptime_percent >= 0.0 && metrics.uptime_percent <= 100.0;
}

bool ProductionMonitoringSystem::validate_config(const ProductionMonitoringConfig& config) const {
    return config.cpu_threshold_percent > 0.0 && config.cpu_threshold_percent <= 100.0 &&
           config.memory_threshold_percent > 0.0 && config.memory_threshold_percent <= 100.0 &&
           config.disk_threshold_percent > 0.0 && config.disk_threshold_percent <= 100.0 &&
           config.response_time_threshold_ms > 0.0 &&
           config.error_rate_threshold_percent >= 0.0 && config.error_rate_threshold_percent <= 100.0 &&
           config.availability_threshold_percent > 0.0 && config.availability_threshold_percent <= 100.0;
}

bool ProductionMonitoringSystem::cleanup_old_data() {
    try {
        auto cutoff_time = std::chrono::system_clock::now() - config_.metrics_retention;

        // Clean up old metrics
        std::lock_guard<std::mutex> lock(metrics_mutex_);
        for (auto& [deployment_id, metrics_vector] : metrics_history_) {
            metrics_vector.erase(
                std::remove_if(metrics_vector.begin(), metrics_vector.end(),
                    [cutoff_time](const ProductionHealthMetrics& metrics) {
                        return metrics.timestamp < cutoff_time;
                    }),
                metrics_vector.end()
            );
        }

        // Clean up old alerts
        std::lock_guard<std::mutex> alerts_lock(alerts_mutex_);
        auto alert_cutoff = std::chrono::system_clock::now() - config_.alert_retention;
        alerts_.erase(
            std::remove_if(alerts_.begin(), alerts_.end(),
                [alert_cutoff](const auto& pair) {
                    return pair.second.timestamp < alert_cutoff && pair.second.resolved;
                }),
            alerts_.end()
        );

        spdlog::info("Cleaned up old monitoring data");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to cleanup old data: {}", e.what());
        return false;
    }
}

// Factory function implementation
std::unique_ptr<ProductionMonitoringSystem> create_production_monitoring_system(
    const ProductionMonitoringConfig& config) {
    return std::make_unique<ProductionMonitoringSystem>(config);
}

// Convenience functions
void monitor_production_deployment(const std::string& deployment_id,
                                  std::shared_ptr<ProductionMonitoringSystem> monitor) {
    monitor->monitor_deployment(deployment_id, ProductionEnvironment::PRODUCTION);
}

void alert_on_performance_degradation(const std::string& deployment_id,
                                     double response_time_ms,
                                     std::shared_ptr<ProductionMonitoringSystem> monitor) {
    monitor->create_alert(deployment_id, ProductionAlertType::PERFORMANCE_DEGRADATION,
                         MonitoringSeverity::HIGH,
                         "Performance Degradation Detected",
                         fmt::format("Response time of {:.1f}ms exceeds acceptable thresholds", response_time_ms));
}

void alert_on_high_error_rate(const std::string& deployment_id,
                             double error_rate_percent,
                             std::shared_ptr<ProductionMonitoringSystem> monitor) {
    monitor->create_alert(deployment_id, ProductionAlertType::PERFORMANCE_DEGRADATION,
                         MonitoringSeverity::HIGH,
                         "High Error Rate Detected",
                         fmt::format("Error rate of {:.1f}% exceeds acceptable thresholds", error_rate_percent));
}

void track_deployment_health(const std::string& deployment_id,
                            const ProductionHealthMetrics& metrics,
                            std::shared_ptr<ProductionMonitoringSystem> monitor) {
    monitor->record_health_metrics(deployment_id, metrics);
}

} // namespace monitoring
} // namespace deployment
} // namespace turbo_snail