#include "health_monitoring.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>

namespace TurboSnail {

HealthMonitor::HealthMonitor() = default;
HealthMonitor::~HealthMonitor() {
    stop_monitoring();
}

bool HealthMonitor::initialize() {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    // Initialize default thresholds for common metrics
    set_threshold("cpu_usage", {70.0, 90.0, std::chrono::minutes(5), 3});
    set_threshold("memory_usage", {80.0, 95.0, std::chrono::minutes(5), 3});
    set_threshold("response_time", {1000.0, 5000.0, std::chrono::minutes(5), 3});
    set_threshold("error_rate", {1.0, 5.0, std::chrono::minutes(5), 3});
    set_threshold("packet_loss", {1.0, 5.0, std::chrono::minutes(5), 3});

    load_configuration();
    return true;
}

bool HealthMonitor::start_monitoring() {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    if (is_running_) {
        return true;
    }

    is_running_ = true;
    monitoring_thread_ = std::thread(&HealthMonitor::monitoring_worker, this);
    prediction_thread_ = std::thread(&HealthMonitor::prediction_worker, this);

    return true;
}

bool HealthMonitor::stop_monitoring() {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    if (prediction_thread_.joinable()) {
        prediction_thread_.join();
    }

    save_configuration();
    return true;
}

void HealthMonitor::add_metric(const HealthMetric& metric) {
    std::string component_id = metric.tags.count("component") ? metric.tags.at("component") : "default";

    // Get or create component data and metric history under monitor lock
    std::shared_ptr<ComponentData> component;
    std::shared_ptr<MetricHistory> history;
    {
        std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

        // Create component data if it doesn't exist
        if (components_.find(component_id) == components_.end()) {
            components_[component_id] = std::make_shared<ComponentData>();
        }

        component = components_[component_id];

        // Create metric history if it doesn't exist
        std::string metric_key = metric.name + "_" + component_id;
        if (component->metrics.find(metric.name) == component->metrics.end()) {
            auto metric_history = std::make_shared<MetricHistory>();
            metric_history->threshold = HealthThreshold{0.0, 0.0, std::chrono::minutes(5), 3}; // Default
            component->metrics[metric.name] = metric_history;
        }

        history = component->metrics[metric.name];
        component->last_update = std::chrono::system_clock::now();
    }

    // Add metric to history without holding monitor_mutex_
    {
        std::lock_guard<std::mutex> history_lock(history->mutex);
        history->values.push_back(metric);

        // Limit history size
        if (history->values.size() > max_history_size_) {
            history->values.pop_front();
        }
    }
}

void HealthMonitor::add_metric(const std::string& name, double value, MetricType type,
                              const std::map<std::string, std::string>& tags) {
    HealthMetric metric;
    metric.name = name;
    metric.value = value;
    metric.type = type;
    metric.timestamp = std::chrono::system_clock::now();
    metric.tags = tags;
    add_metric(metric);
}

void HealthMonitor::set_threshold(const std::string& metric_name, const HealthThreshold& threshold) {
    // Performance optimization: Collect metric mutexes first to avoid nested locking
    std::vector<std::pair<std::string, std::mutex*>> metric_mutexes;

    {
        std::shared_lock<std::shared_mutex> lock(monitor_mutex_);

        // Find all components that have this metric
        for (auto& [component_id, component] : components_) {
            auto metric_it = component->metrics.find(metric_name);
            if (metric_it != component->metrics.end()) {
                metric_mutexes.emplace_back(component_id, &metric_it->second->mutex);
            }
        }
    }

    // Update thresholds without holding monitor_mutex_
    for (auto& [component_id, metric_mutex] : metric_mutexes) {
        std::lock_guard<std::mutex> metric_lock(*metric_mutex);
        // Need to find the metric again since we released the monitor lock
        std::shared_lock<std::shared_mutex> monitor_lock(monitor_mutex_);
        auto component_it = components_.find(component_id);
        if (component_it != components_.end()) {
            auto metric_it = component_it->second->metrics.find(metric_name);
            if (metric_it != component_it->second->metrics.end()) {
                metric_it->second->threshold = threshold;
            }
        }
    }
}

void HealthMonitor::remove_threshold(const std::string& metric_name) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    // Remove threshold from all components
    for (auto& [component_id, component] : components_) {
        auto metric_it = component->metrics.find(metric_name);
        if (metric_it != component->metrics.end()) {
            std::lock_guard<std::mutex> metric_lock(metric_it->second->mutex);
            metric_it->second->threshold = HealthThreshold{0.0, 0.0, std::chrono::minutes(5), 3};
        }
    }
}

HealthReport HealthMonitor::generate_health_report(const std::string& component_id) {
    std::shared_lock<std::shared_mutex> read_lock(monitor_mutex_);

    HealthReport report;
    report.component_id = component_id;
    report.generated_at = std::chrono::system_clock::now();

    // Quick component lookup under read lock
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) {
        report.overall_status = HealthStatus::UNKNOWN;
        report.health_score = 0.0;
        return report;
    }

    // Copy component data to minimize lock scope
    std::shared_ptr<ComponentData> component_copy;
    {
        std::shared_lock<std::shared_mutex> component_lock(component_it->second->mutex);
        component_copy = std::make_shared<ComponentData>(*component_it->second);
    }

    read_lock.unlock();

    // Process without holding global lock
    std::map<std::string, HealthStatus> metric_statuses;

    // Evaluate each metric with minimal lock scope
    for (const auto& [metric_name, metric_history] : component_copy->metrics) {
        std::shared_lock<std::shared_mutex> metric_lock(metric_history->mutex);

        if (!metric_history->values.empty()) {
            HealthStatus status = evaluate_metric_status(*metric_history);
            metric_statuses[metric_name] = status;
            report.current_metrics[metric_name] = metric_history->values.back().value;
        }
    }

    report.metric_statuses = metric_statuses;
    report.overall_status = calculate_overall_status(metric_statuses);
    report.health_score = calculate_health_score(metric_statuses);

    // Get alerts under brief lock
    {
        std::shared_lock<std::shared_mutex> alerts_lock(monitor_mutex_);
        for (const auto& alert : alerts_) {
            if (alert.context.count("component") && alert.context.at("component") == component_id) {
                report.active_alerts.push_back(alert);
            }
        }
    }

    return report;
}

std::vector<HealthReport> HealthMonitor::generate_all_reports() {
    std::shared_lock<std::shared_mutex> read_lock(monitor_mutex_);

    std::vector<HealthReport> reports;
    std::vector<std::string> component_ids;

    // Quick copy of component IDs under read lock
    component_ids.reserve(components_.size());
    for (const auto& [component_id, _] : components_) {
        component_ids.push_back(component_id);
    }

    read_lock.unlock();

    // Generate reports without holding global lock
    reports.reserve(component_ids.size());
    for (const auto& component_id : component_ids) {
        reports.push_back(generate_health_report(component_id));
    }

    return reports;
}

PredictionResult HealthMonitor::predict_metric(
    const std::string& metric_name,
    std::chrono::system_clock::time_point until_time,
    const std::map<std::string, std::string>& tags) {

    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    std::string component_id = tags.count("component") ? tags.at("component") : "default";
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) {
        return PredictionResult{};
    }

    auto& component = component_it->second;
    auto metric_it = component->metrics.find(metric_name);
    if (metric_it == component->metrics.end()) {
        return PredictionResult{};
    }

    std::lock_guard<std::mutex> metric_lock(metric_it->second->mutex);
    if (metric_it->second->values.size() < 10) {
        return PredictionResult{}; // Not enough data for prediction
    }

    // Use different prediction algorithms based on data characteristics
    auto values = extract_metric_values(metric_it->second->values);
    double trend = calculate_trend(values);

    if (std::abs(trend) < 0.1) {
        // Stable data - use moving average
        return predict_moving_average(metric_name, tags, until_time);
    } else if (std::abs(trend) > 0.5) {
        // Strong trend - use linear regression
        return predict_linear_regression(metric_name, tags, until_time);
    } else {
        // Moderate trend - use exponential smoothing
        return predict_exponential_smoothing(metric_name, tags, until_time);
    }
}

std::vector<HealthAlert> HealthMonitor::get_active_alerts(const std::string& component_id) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    if (component_id.empty()) {
        return alerts_;
    }

    std::vector<HealthAlert> component_alerts;
    for (const auto& alert : alerts_) {
        if (alert.context.count("component") && alert.context.at("component") == component_id) {
            component_alerts.push_back(alert);
        }
    }

    return component_alerts;
}

void HealthMonitor::acknowledge_alert(const std::string& alert_id) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    for (auto& alert : alerts_) {
        if (alert.id == alert_id) {
            alert.acknowledged = true;
            alert.acknowledged_at = std::chrono::system_clock::now();
            break;
        }
    }
}

void HealthMonitor::dismiss_alert(const std::string& alert_id) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);

    alerts_.erase(
        std::remove_if(alerts_.begin(), alerts_.end(),
                      [&alert_id](const HealthAlert& alert) {
                          return alert.id == alert_id;
                      }),
        alerts_.end());
}

void HealthMonitor::set_alert_callback(std::function<void(const HealthAlert&)> callback) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);
    alert_callback_ = callback;
}

void HealthMonitor::set_health_callback(std::function<void(const HealthReport&)> callback) {
    std::unique_lock<std::shared_mutex> lock(monitor_mutex_);
    health_callback_ = callback;
}

void HealthMonitor::monitoring_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(monitor_mutex_);
            process_metrics();
            evaluate_health_status();
            cleanup_old_data();
            cleanup_old_alerts();
        }

        std::this_thread::sleep_for(monitoring_interval_);
    }
}

void HealthMonitor::prediction_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(monitor_mutex_);
            update_predictions();
        }

        std::this_thread::sleep_for(prediction_interval_);
    }
}

void HealthMonitor::process_metrics() {
    // Process all metrics across all components
    for (auto& [component_id, component] : components_) {
        std::lock_guard<std::mutex> component_lock(component->mutex);

        for (auto& [metric_name, metric_history] : component->metrics) {
            std::lock_guard<std::mutex> metric_lock(metric_history->mutex);
            evaluate_threshold(component_id, metric_name);
        }
    }
}

void HealthMonitor::evaluate_health_status() {
    // Generate health reports and trigger callbacks
    for (const auto& [component_id, _] : components_) {
        HealthReport report = generate_health_report(component_id);

        if (health_callback_) {
            health_callback_(report);
        }
    }
}

void HealthMonitor::update_predictions() {
    // Update prediction models for all metrics
    for (const auto& [component_id, component] : components_) {
        for (const auto& [metric_name, metric_history] : component->metrics) {
            std::lock_guard<std::mutex> metric_lock(metric_history->mutex);

            if (metric_history->values.size() >= 50) {
                train_prediction_model(metric_name);
            }
        }
    }
}

void HealthMonitor::evaluate_threshold(const std::string& component_id, const std::string& metric_name) {
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) return;

    auto& component = component_it->second;
    auto metric_it = component->metrics.find(metric_name);
    if (metric_it == component->metrics.end()) return;

    auto& history = metric_it->second;
    if (history->values.empty()) return;

    const HealthThreshold& threshold = history->threshold;
    if (threshold.warning_threshold == 0.0 && threshold.critical_threshold == 0.0) {
        return; // No threshold set
    }

    // Get recent values within evaluation window
    auto now = std::chrono::system_clock::now();
    std::vector<HealthMetric> recent_values;

    for (auto rit = history->values.rbegin(); rit != history->values.rend(); ++rit) {
        if (now - rit->timestamp <= threshold.evaluation_window) {
            recent_values.push_back(*rit);
        } else {
            break;
        }
    }

    if (recent_values.size() < static_cast<size_t>(threshold.min_samples)) {
        return; // Not enough samples
    }

    // Calculate average of recent values
    double avg_value = 0.0;
    for (const auto& metric : recent_values) {
        avg_value += metric.value;
    }
    avg_value /= recent_values.size();

    // Check thresholds and create alerts
    HealthStatus status = HealthStatus::HEALTHY;
    AlertLevel level = AlertLevel::INFO;

    if (avg_value >= threshold.critical_threshold) {
        status = HealthStatus::CRITICAL;
        level = AlertLevel::CRITICAL;
    } else if (avg_value >= threshold.warning_threshold) {
        status = HealthStatus::WARNING;
        level = AlertLevel::WARNING;
    }

    if (status != HealthStatus::HEALTHY) {
        std::string alert_key = component_id + "_" + metric_name + "_" + std::to_string(static_cast<int>(level));

        if (!is_alert_suppressed(alert_key)) {
            HealthAlert alert;
            alert.id = alert_key + "_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
            alert.metric_name = metric_name;
            alert.level = level;
            alert.message = generate_alert_message(metric_name, status, avg_value);
            alert.timestamp = now;
            alert.context = generate_alert_context(component_id, metric_name, recent_values.back());

            alerts_.push_back(alert);

            if (alert_callback_) {
                alert_callback_(alert);
            }

            // Suppress similar alerts for a period
            suppress_alert(alert_key, std::chrono::minutes(5));
        }
    }
}

HealthStatus HealthMonitor::evaluate_metric_status(const MetricHistory& history) {
    if (history.values.empty()) {
        return HealthStatus::UNKNOWN;
    }

    const HealthThreshold& threshold = history.threshold;
    if (threshold.warning_threshold == 0.0 && threshold.critical_threshold == 0.0) {
        return HealthStatus::HEALTHY; // No threshold set
    }

    // Check recent values
    auto now = std::chrono::system_clock::now();
    std::vector<double> recent_values;

    for (auto rit = history.values.rbegin(); rit != history.values.rend(); ++rit) {
        if (now - rit->timestamp <= threshold.evaluation_window) {
            recent_values.push_back(rit->value);
        } else {
            break;
        }
    }

    if (recent_values.size() < static_cast<size_t>(threshold.min_samples)) {
        return HealthStatus::UNKNOWN;
    }

    double avg_value = std::accumulate(recent_values.begin(), recent_values.end(), 0.0) / recent_values.size();

    if (avg_value >= threshold.critical_threshold) {
        return HealthStatus::CRITICAL;
    } else if (avg_value >= threshold.warning_threshold) {
        return HealthStatus::WARNING;
    } else {
        return HealthStatus::HEALTHY;
    }
}

PredictionResult HealthMonitor::predict_linear_regression(
    const std::string& metric_name,
    const std::map<std::string, std::string>& tags,
    std::chrono::system_clock::time_point until_time) {

    std::string component_id = tags.count("component") ? tags.at("component") : "default";
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) return PredictionResult{};

    auto metric_it = component_it->second->metrics.find(metric_name);
    if (metric_it == component_it->second->metrics.end()) return PredictionResult{};

    std::lock_guard<std::mutex> metric_lock(metric_it->second->mutex);
    auto values = extract_metric_values(metric_it->second->values);

    if (values.size() < 10) return PredictionResult{};

    // Simple linear regression
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;
    int n = values.size();

    for (int i = 0; i < n; ++i) {
        sum_x += i;
        sum_y += values[i];
        sum_xy += i * values[i];
        sum_x2 += i * i;
    }

    double slope = (n * sum_xy - sum_x * sum_y) / (n * sum_x2 - sum_x * sum_x);
    double intercept = (sum_y - slope * sum_x) / n;

    // Generate predictions
    PredictionResult result;
    result.metric_name = metric_name;
    result.algorithm_used = "linear_regression";

    auto now = std::chrono::system_clock::now();
    auto time_diff = until_time - now;
    int steps_to_predict = std::chrono::duration_cast<std::chrono::minutes>(time_diff).count();

    for (int i = 1; i <= steps_to_predict; ++i) {
        double predicted = intercept + slope * (n + i - 1);
        result.predicted_values.push_back(predicted);
        result.prediction_timestamps.push_back(now + std::chrono::minutes(i));
    }

    // Calculate confidence based on R²
    double mean_y = sum_y / n;
    double ss_total = 0.0, ss_residual = 0.0;

    for (int i = 0; i < n; ++i) {
        double predicted = intercept + slope * i;
        ss_total += (values[i] - mean_y) * (values[i] - mean_y);
        ss_residual += (values[i] - predicted) * (values[i] - predicted);
    }

    double r_squared = 1.0 - (ss_residual / ss_total);
    result.confidence_score = std::max(0.0, std::min(1.0, r_squared));

    return result;
}

PredictionResult HealthMonitor::predict_moving_average(
    const std::string& metric_name,
    const std::map<std::string, std::string>& tags,
    std::chrono::system_clock::time_point until_time) {

    std::string component_id = tags.count("component") ? tags.at("component") : "default";
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) return PredictionResult{};

    auto metric_it = component_it->second->metrics.find(metric_name);
    if (metric_it == component_it->second->metrics.end()) return PredictionResult{};

    std::lock_guard<std::mutex> metric_lock(metric_it->second->mutex);
    auto values = extract_metric_values(metric_it->second->values);

    if (values.size() < 5) return PredictionResult{};

    // Calculate moving average of last 5 values
    double recent_avg = 0.0;
    int window_size = std::min(5, static_cast<int>(values.size()));

    for (int i = values.size() - window_size; i < values.size(); ++i) {
        recent_avg += values[i];
    }
    recent_avg /= window_size;

    PredictionResult result;
    result.metric_name = metric_name;
    result.algorithm_used = "moving_average";

    auto now = std::chrono::system_clock::now();
    auto time_diff = until_time - now;
    int steps_to_predict = std::chrono::duration_cast<std::chrono::minutes>(time_diff).count();

    // Simple prediction: use recent average
    for (int i = 1; i <= steps_to_predict; ++i) {
        result.predicted_values.push_back(recent_avg);
        result.prediction_timestamps.push_back(now + std::chrono::minutes(i));
    }

    // Calculate confidence based on variance
    double variance = 0.0;
    for (int i = values.size() - window_size; i < values.size(); ++i) {
        variance += (values[i] - recent_avg) * (values[i] - recent_avg);
    }
    variance /= window_size;

    result.confidence_score = std::max(0.0, 1.0 - (variance / (recent_avg * recent_avg + 1e-6)));

    return result;
}

PredictionResult HealthMonitor::predict_exponential_smoothing(
    const std::string& metric_name,
    const std::map<std::string, std::string>& tags,
    std::chrono::system_clock::time_point until_time) {

    std::string component_id = tags.count("component") ? tags.at("component") : "default";
    auto component_it = components_.find(component_id);
    if (component_it == components_.end()) return PredictionResult{};

    auto metric_it = component_it->second->metrics.find(metric_name);
    if (metric_it == component_it->second->metrics.end()) return PredictionResult{};

    std::lock_guard<std::mutex> metric_lock(metric_it->second->mutex);
    auto values = extract_metric_values(metric_it->second->values);

    if (values.size() < 10) return PredictionResult{};

    // Exponential smoothing
    double alpha = 0.3; // Smoothing factor
    double smoothed = values[0];

    for (size_t i = 1; i < values.size(); ++i) {
        smoothed = alpha * values[i] + (1 - alpha) * smoothed;
    }

    PredictionResult result;
    result.metric_name = metric_name;
    result.algorithm_used = "exponential_smoothing";

    auto now = std::chrono::system_clock::now();
    auto time_diff = until_time - now;
    int steps_to_predict = std::chrono::duration_cast<std::chrono::minutes>(time_diff).count();

    // Simple prediction: continue with smoothed value
    for (int i = 1; i <= steps_to_predict; ++i) {
        result.predicted_values.push_back(smoothed);
        result.prediction_timestamps.push_back(now + std::chrono::minutes(i));
    }

    // Calculate confidence based on recent prediction accuracy
    double mae = 0.0;
    if (values.size() > 5) {
        double test_smoothed = values[values.size() - 6];
        for (size_t i = values.size() - 5; i < values.size(); ++i) {
            test_smoothed = alpha * values[i] + (1 - alpha) * test_smoothed;
            mae += std::abs(values[i] - test_smoothed);
        }
        mae /= 5.0;
    }

    result.confidence_score = std::max(0.0, 1.0 - (mae / (smoothed + 1e-6)));

    return result;
}

std::vector<double> HealthMonitor::extract_metric_values(const std::deque<HealthMetric>& metrics) {
    std::vector<double> values;
    values.reserve(metrics.size());

    for (const auto& metric : metrics) {
        values.push_back(metric.value);
    }

    return values;
}

double HealthMonitor::calculate_trend(const std::vector<double>& values) {
    if (values.size() < 2) return 0.0;

    // Simple trend calculation using first and last values
    double diff = values.back() - values.front();
    double avg = std::accumulate(values.begin(), values.end(), 0.0) / values.size();

    return diff / (avg + 1e-6); // Normalize by average
}

HealthStatus HealthMonitor::calculate_overall_status(const std::map<std::string, HealthStatus>& metric_statuses) {
    if (metric_statuses.empty()) {
        return HealthStatus::UNKNOWN;
    }

    int critical_count = 0;
    int warning_count = 0;
    int healthy_count = 0;
    int unknown_count = 0;

    for (const auto& [_, status] : metric_statuses) {
        switch (status) {
            case HealthStatus::CRITICAL: critical_count++; break;
            case HealthStatus::WARNING: warning_count++; break;
            case HealthStatus::HEALTHY: healthy_count++; break;
            case HealthStatus::UNKNOWN: unknown_count++; break;
        }
    }

    // Overall status is the worst status among metrics
    if (critical_count > 0) {
        return HealthStatus::CRITICAL;
    } else if (warning_count > 0) {
        return HealthStatus::WARNING;
    } else if (healthy_count > 0) {
        return HealthStatus::HEALTHY;
    } else {
        return HealthStatus::UNKNOWN;
    }
}

double HealthMonitor::calculate_health_score(const std::map<std::string, HealthStatus>& metric_statuses) {
    if (metric_statuses.empty()) {
        return 0.0;
    }

    double total_score = 0.0;
    int count = 0;

    for (const auto& [_, status] : metric_statuses) {
        double score = 0.0;
        switch (status) {
            case HealthStatus::HEALTHY: score = 100.0; break;
            case HealthStatus::WARNING: score = 70.0; break;
            case HealthStatus::CRITICAL: score = 30.0; break;
            case HealthStatus::UNKNOWN: score = 50.0; break;
        }
        total_score += score;
        count++;
    }

    return total_score / count;
}

std::string HealthMonitor::generate_alert_message(const std::string& metric_name, HealthStatus status, double value) {
    std::stringstream message;

    message << metric_name << " is ";

    switch (status) {
        case HealthStatus::WARNING:
            message << "above warning threshold";
            break;
        case HealthStatus::CRITICAL:
            message << "above critical threshold";
            break;
        default:
            message << "unhealthy";
            break;
    }

    message << " (current value: " << std::fixed << std::setprecision(2) << value << ")";

    return message.str();
}

std::map<std::string, std::string> HealthMonitor::generate_alert_context(
    const std::string& component_id,
    const std::string& metric_name,
    const HealthMetric& metric) {

    std::map<std::string, std::string> context = metric.tags;
    context["component"] = component_id;
    context["metric"] = metric_name;
    context["unit"] = metric.unit;
    context["timestamp"] = std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
        metric.timestamp.time_since_epoch()).count());

    return context;
}

void HealthMonitor::cleanup_old_data() {
    auto cutoff_time = std::chrono::system_clock::now() - history_retention_;

    for (auto& [component_id, component] : components_) {
        std::lock_guard<std::mutex> component_lock(component->mutex);

        for (auto& [metric_name, metric_history] : component->metrics) {
            std::lock_guard<std::mutex> metric_lock(metric_history->mutex);

            // Remove old metrics
            while (!metric_history->values.empty() &&
                   metric_history->values.front().timestamp < cutoff_time) {
                metric_history->values.pop_front();
            }
        }
    }
}

void HealthMonitor::cleanup_old_alerts() {
    auto cutoff_time = std::chrono::system_clock::now() - history_retention_;

    alerts_.erase(
        std::remove_if(alerts_.begin(), alerts_.end(),
                      [cutoff_time](const HealthAlert& alert) {
                          return alert.timestamp < cutoff_time;
                      }),
        alerts_.end());
}

bool HealthMonitor::is_alert_suppressed(const std::string& alert_key) {
    auto it = alert_suppression_.find(alert_key);
    if (it == alert_suppression_.end()) {
        return false;
    }

    return std::chrono::system_clock::now() < it->second;
}

void HealthMonitor::suppress_alert(const std::string& alert_key, std::chrono::seconds duration) {
    alert_suppression_[alert_key] = std::chrono::system_clock::now() + duration;
}

void HealthMonitor::load_configuration() {
    // Implementation would load from persistent storage
}

void HealthMonitor::save_configuration() {
    // Implementation would save to persistent storage
}

}