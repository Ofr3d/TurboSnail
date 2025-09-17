#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <functional>
#include <variant>
#include <deque>
#include <cmath>

namespace TurboSnail {

enum class HealthStatus {
    HEALTHY,
    WARNING,
    CRITICAL,
    UNKNOWN
};

enum class MetricType {
    COUNTER,
    GAUGE,
    HISTOGRAM,
    PERCENTILE
};

enum class AlertLevel {
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

struct HealthMetric {
    std::string name;
    double value;
    MetricType type;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> tags;
    std::string unit;
};

struct HealthThreshold {
    double warning_threshold{0.0};
    double critical_threshold{0.0};
    std::chrono::duration<double> evaluation_window{std::chrono::minutes(5)};
    int min_samples{3};
};

struct HealthAlert {
    std::string id;
    std::string metric_name;
    AlertLevel level;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> context;
    bool acknowledged{false};
    std::chrono::system_clock::time_point acknowledged_at;
};

struct PredictionResult {
    std::string metric_name;
    std::vector<double> predicted_values;
    std::vector<std::chrono::system_clock::time_point> prediction_timestamps;
    double confidence_score{0.0};
    std::string algorithm_used;
};

struct HealthReport {
    std::string component_id;
    HealthStatus overall_status;
    std::map<std::string, HealthStatus> metric_statuses;
    std::vector<HealthAlert> active_alerts;
    std::map<std::string, double> current_metrics;
    std::chrono::system_clock::time_point generated_at;
    double health_score{0.0};
};

class HealthMonitor {
public:
    HealthMonitor();
    ~HealthMonitor();

    bool initialize();
    bool start_monitoring();
    bool stop_monitoring();

    void add_metric(const HealthMetric& metric);
    void add_metric(const std::string& name, double value, MetricType type,
                   const std::map<std::string, std::string>& tags = {});

    void set_threshold(const std::string& metric_name, const HealthThreshold& threshold);
    void remove_threshold(const std::string& metric_name);

    HealthReport generate_health_report(const std::string& component_id);
    std::vector<HealthReport> generate_all_reports();

    PredictionResult predict_metric(const std::string& metric_name,
                                  std::chrono::system_clock::time_point until_time,
                                  const std::map<std::string, std::string>& tags = {});

    std::vector<HealthAlert> get_active_alerts(const std::string& component_id = "");
    void acknowledge_alert(const std::string& alert_id);
    void dismiss_alert(const std::string& alert_id);

    void set_alert_callback(std::function<void(const HealthAlert&)> callback);
    void set_health_callback(std::function<void(const HealthReport&)> callback);

    std::map<std::string, double> get_current_metrics(const std::string& component_id = "");
    std::vector<HealthMetric> get_metric_history(const std::string& metric_name,
                                                std::chrono::system_clock::time_point start_time,
                                                std::chrono::system_clock::time_point end_time,
                                                const std::map<std::string, std::string>& tags = {});

    void start_predictive_monitoring(const std::string& metric_name);
    void stop_predictive_monitoring(const std::string& metric_name);

    std::vector<std::string> get_monitored_components() const;
    HealthStatus get_component_health(const std::string& component_id) const;

    std::string generate_diagnostics_report(const std::string& component_id);
    std::map<std::string, std::string> get_recommendations(const std::string& component_id);

private:
    struct MetricHistory {
        std::deque<HealthMetric> values;
        HealthThreshold threshold;
        mutable std::shared_mutex mutex;
    };

    struct ComponentData {
        std::map<std::string, std::shared_ptr<MetricHistory>> metrics;
        HealthStatus current_status{HealthStatus::UNKNOWN};
        std::chrono::system_clock::time_point last_update;
        double health_score{0.0};
        mutable std::shared_mutex mutex;
    };

    struct PredictionModel {
        std::string algorithm{"linear_regression"};
        std::vector<double> coefficients;
        double learning_rate{0.01};
        int training_window_size{100};
        double confidence_threshold{0.7};
        bool is_trained{false};
    };

    mutable std::shared_mutex monitor_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread monitoring_thread_;
    std::thread prediction_thread_;

    std::unordered_map<std::string, std::shared_ptr<ComponentData>> components_;
    std::unordered_map<std::string, PredictionModel> prediction_models_;
    std::vector<HealthAlert> alerts_;
    std::map<std::string, std::chrono::system_clock::time_point> alert_suppression_;

    std::function<void(const HealthAlert&)> alert_callback_;
    std::function<void(const HealthReport&)> health_callback_;

    std::chrono::seconds monitoring_interval_{10};
    std::chrono::seconds prediction_interval_{60};
    std::chrono::minutes history_retention_{1440}; // 24 hours
    std::size_t max_history_size_{10000};

    void monitoring_worker();
    void prediction_worker();
    void alert_processor();

    void process_metrics();
    void evaluate_health_status();
    void update_predictions();

    void evaluate_threshold(const std::string& component_id, const std::string& metric_name);
    HealthStatus evaluate_metric_status(const MetricHistory& history);

    PredictionResult predict_linear_regression(const std::string& metric_name,
                                              const std::map<std::string, std::string>& tags,
                                              std::chrono::system_clock::time_point until_time);

    PredictionResult predict_moving_average(const std::string& metric_name,
                                          const std::map<std::string, std::string>& tags,
                                          std::chrono::system_clock::time_point until_time);

    PredictionResult predict_exponential_smoothing(const std::string& metric_name,
                                                  const std::map<std::string, std::string>& tags,
                                                  std::chrono::system_clock::time_point until_time);

    std::vector<double> extract_metric_values(const std::deque<HealthMetric>& metrics);
    double calculate_trend(const std::vector<double>& values);
    double calculate_seasonality(const std::vector<double>& values);
    double calculate_anomaly_score(const std::vector<double>& values, double current_value);

    void train_prediction_model(const std::string& metric_name);
    void cleanup_old_data();
    void cleanup_old_alerts();

    HealthStatus calculate_overall_status(const std::map<std::string, HealthStatus>& metric_statuses);
    double calculate_health_score(const std::map<std::string, HealthStatus>& metric_statuses);

    std::string generate_alert_message(const std::string& metric_name, HealthStatus status, double value);
    std::map<std::string, std::string> generate_alert_context(const std::string& component_id,
                                                              const std::string& metric_name,
                                                              const HealthMetric& metric);

    std::vector<std::string> generate_recommendations_internal(const std::string& component_id);
    std::string identify_root_cause(const std::string& component_id, const HealthAlert& alert);

    bool is_alert_suppressed(const std::string& alert_key);
    void suppress_alert(const std::string& alert_key, std::chrono::seconds duration);

    void load_configuration();
    void save_configuration();
};

}