#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <fstream>
#include "realtime_monitoring.hpp"

namespace turbo_snail {
namespace ai {

/**
 * Predictive analytics system for 3D print failure prediction and maintenance forecasting
 * Uses machine learning to analyze print patterns and predict potential issues
 */
class PredictiveAnalytics {
public:
    struct AnalyticsConfig {
        // Model configuration
        std::string model_path = "models/predictive_model.onnx";
        bool enable_gpu_acceleration = true;

        // Prediction settings
        double failure_threshold = 0.7;
        double confidence_threshold = 0.8;
        std::chrono::minutes prediction_horizon = std::chrono::minutes(30);

        // Data collection
        std::chrono::seconds data_collection_interval = std::chrono::seconds(10);
        size_t max_history_size = 10000;

        // Training settings
        bool enable_online_learning = true;
        double learning_rate = 0.01;
        size_t batch_size = 32;
    };

    struct PrintPrediction {
        enum class Outcome {
            SUCCESS,
            FAILURE,
            WARNING,
            UNKNOWN
        };

        Outcome predicted_outcome;
        double confidence;
        std::chrono::system_clock::time_point prediction_time;
        std::chrono::system_clock::time_point expected_completion;
        std::vector<std::string> risk_factors;
        std::vector<std::string> recommendations;
        std::string explanation;
    };

    struct MaintenanceForecast {
        enum class Component {
            NOZZLE,
            BED,
            EXTRUDER,
            BELTS,
            BEARINGS,
            ELECTRONICS,
            UNKNOWN
        };

        Component component;
        double remaining_life_percentage; // 0.0 to 1.0
        std::chrono::system_clock::time_point predicted_failure;
        double confidence;
        std::string maintenance_action;
        std::string description;
    };

    struct PrintMetrics {
        std::chrono::system_clock::time_point timestamp;

        // Temperature metrics
        double nozzle_temperature;
        double bed_temperature;
        double ambient_temperature;

        // Motion metrics
        double print_speed;
        double acceleration;
        double jerk;

        // Extrusion metrics
        double extrusion_rate;
        double retraction_distance;
        double flow_rate;

        // Quality metrics (from monitoring)
        double quality_score;
        size_t defect_count;

        // Printer status
        bool is_printing;
        bool has_errors;
        std::vector<std::string> error_messages;
    };

    struct TrainingData {
        std::vector<PrintMetrics> metrics_history;
        PrintPrediction actual_outcome;
        std::string print_id;
        std::chrono::system_clock::time_point print_start;
        std::chrono::system_clock::time_point print_end;
    };

    PredictiveAnalytics(const AnalyticsConfig& config = AnalyticsConfig());
    ~PredictiveAnalytics();

    // Core analytics functions
    bool initialize();
    void start_monitoring();
    void stop_monitoring();
    bool is_monitoring() const;

    // Prediction functions
    PrintPrediction predict_print_outcome(const std::vector<PrintMetrics>& recent_metrics);
    std::vector<MaintenanceForecast> predict_maintenance_needs();
    double calculate_failure_probability(const PrintMetrics& current_metrics);

    // Data management
    void add_metrics(const PrintMetrics& metrics);
    void add_training_data(const TrainingData& data);
    std::vector<PrintMetrics> get_metrics_history(size_t limit = 0) const;

    // Model management
    bool load_model(const std::string& model_path);
    bool save_model(const std::string& model_path) const;
    bool train_model(const std::vector<TrainingData>& training_data);
    bool update_model_online(const TrainingData& new_data);

    // Configuration
    void update_config(const AnalyticsConfig& config);
    AnalyticsConfig get_config() const;

    // Callback system
    void set_prediction_callback(std::function<void(const PrintPrediction&)> callback);
    void set_maintenance_callback(std::function<void(const MaintenanceForecast&)> callback);

    // Export/Import
    bool export_training_data(const std::string& filepath) const;
    bool import_training_data(const std::string& filepath);
    bool export_predictions(const std::string& filepath) const;

    // Statistics
    struct Statistics {
        size_t total_predictions = 0;
        size_t accurate_predictions = 0;
        double average_confidence = 0.0;
        std::chrono::system_clock::time_point monitoring_start;
        std::chrono::system_clock::time_point last_prediction;
        std::map<PrintPrediction::Outcome, size_t> outcome_distribution;
    };

    Statistics get_statistics() const;

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    AnalyticsConfig config_;

    // Threading
    std::atomic<bool> monitoring_active_;
    std::thread monitoring_thread_;

    // Data storage
    std::vector<PrintMetrics> metrics_history_;
    std::vector<TrainingData> training_data_;

    // Synchronization
    mutable std::mutex data_mutex_;
    mutable std::mutex model_mutex_;

    // Callbacks
    std::function<void(const PrintPrediction&)> prediction_callback_;
    std::function<void(const MaintenanceForecast&)> maintenance_callback_;

    // Statistics
    Statistics statistics_;
    mutable std::mutex stats_mutex_;

    // Internal helper functions
    void monitoring_thread_func();
    PrintPrediction analyze_current_trends();
    std::vector<MaintenanceForecast> analyze_component_degradation();
    void update_statistics(const PrintPrediction& prediction, bool was_accurate);

    // Feature extraction
    std::vector<double> extract_features(const std::vector<PrintMetrics>& metrics) const;
    std::vector<double> extract_maintenance_features(const std::vector<PrintMetrics>& metrics) const;

    // Risk assessment
    std::vector<std::string> identify_risk_factors(const std::vector<PrintMetrics>& metrics) const;
    std::vector<std::string> generate_recommendations(const PrintPrediction& prediction) const;

    // Model utilities
    bool validate_model() const;
    void preprocess_input(std::vector<double>& features) const;
    std::vector<double> run_model_inference(const std::vector<double>& features) const;
};

// Helper functions
std::string outcome_to_string(PredictiveAnalytics::PrintPrediction::Outcome outcome);
PredictiveAnalytics::PrintPrediction::Outcome string_to_outcome(const std::string& str);
std::string component_to_string(PredictiveAnalytics::MaintenanceForecast::Component component);
PredictiveAnalytics::MaintenanceForecast::Component string_to_component(const std::string& str);

// Serialization helpers
std::ostream& operator<<(std::ostream& os, const PredictiveAnalytics::PrintMetrics& metrics);
std::istream& operator>>(std::istream& is, PredictiveAnalytics::PrintMetrics& metrics);
std::ostream& operator<<(std::ostream& os, const PredictiveAnalytics::TrainingData& data);
std::istream& operator>>(std::istream& is, PredictiveAnalytics::TrainingData& data);

} // namespace ai
} // namespace turbo_snail