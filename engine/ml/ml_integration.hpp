/**
 * @file ml_integration.hpp
 * @brief Integration of ML optimization system with TurboSnail slicing pipeline
 */

#pragma once

#include "ml_optimization_system.hpp"
#include "../slice_engine.hpp"
#include "../config/gcode/print_config.hpp"
#include <memory>
#include <functional>

namespace turbo_snail {
namespace ml {

/**
 * @brief ML-enhanced slicing engine that integrates with existing pipeline
 */
class MLSlicingEngine : public SliceEngine {
public:
    MLSlicingEngine();
    ~MLSlicingEngine() override;

    // Override core slicing methods with ML enhancements
    SlicingResult slice_mesh(const geometry::Mesh& mesh, const config::PrintConfig& config) override;

    // ML-specific functionality
    void enable_ml_optimization(bool enable) { ml_optimization_enabled_ = enable; }
    void set_ml_confidence_threshold(double threshold) { ml_confidence_threshold_ = threshold; }
    void enable_real_time_adaptation(bool enable) { real_time_adaptation_enabled_ = enable; }

    // Get ML analysis results
    const QualityPrediction& get_quality_prediction() const { return quality_prediction_; }
    const OptimizedParameters& get_optimized_parameters() const { return optimized_parameters_; }
    const FailurePrediction& get_failure_prediction() const { return failure_prediction_; }

    // ML system access
    MLOptimizationSystem& get_ml_system() { return *ml_system_; }

    // Progress tracking with ML insights
    struct MLProgressInfo {
        double overall_progress = 0.0;
        std::string current_stage;
        double stage_progress = 0.0;
        QualityPrediction live_quality_prediction;
        std::vector<std::string> ml_recommendations;
        double adaptation_score = 0.0;
    };

    using ProgressCallback = std::function<void(const MLProgressInfo&)>;
    void set_progress_callback(ProgressCallback callback) { progress_callback_ = callback; }

private:
    std::unique_ptr<MLOptimizationSystem> ml_system_;
    bool ml_optimization_enabled_ = true;
    double ml_confidence_threshold_ = 0.7;
    bool real_time_adaptation_enabled_ = true;

    // ML analysis results
    QualityPrediction quality_prediction_;
    OptimizedParameters optimized_parameters_;
    FailurePrediction failure_prediction_;

    ProgressCallback progress_callback_;

    // Internal ML-enhanced slicing methods
    config::PrintConfig create_optimized_config(const config::PrintConfig& base_config,
                                              const OptimizedParameters& ml_params);
    void analyze_mesh_and_optimize(const geometry::Mesh& mesh);
    void adapt_during_slicing(const SlicingResult& intermediate_result);
    void update_progress(const std::string& stage, double progress, const SlicingResult& result);

    // Real-time optimization callbacks
    void on_layer_completed(int layer_num, const Layer& layer_data);
    void on_parameter_adaptation(const OptimizedParameters& new_params);
};

/**
 * @brief ML-enhanced print configuration manager
 */
class MLConfigManager {
public:
    struct MLProfile {
        std::string name;
        OptimizedParameters parameters;
        QualityPrediction expected_quality;
        FailurePrediction failure_risk;
        double confidence_score = 0.0;
        int usage_count = 0;
        std::chrono::system_clock::time_point last_used;
        std::vector<std::string> material_compatibility;
        std::vector<std::string> printer_compatibility;
    };

    MLConfigManager();
    ~MLConfigManager();

    // Profile management
    void create_ml_profile(const std::string& name,
                          const geometry::Mesh& sample_mesh,
                          const std::string& material_type,
                          const std::string& printer_model);

    MLProfile get_ml_profile(const std::string& name) const;
    std::vector<std::string> get_available_profiles() const;

    // Profile optimization
    void optimize_profile(const std::string& profile_name,
                         const std::vector<TrainingSample>& feedback_data);

    // Profile recommendation
    std::vector<std::string> recommend_profiles(const geometry::Mesh& mesh,
                                               const std::string& material_type,
                                               const std::string& printer_model) const;

    // Profile export/import
    void export_profile(const std::string& profile_name, const std::string& filepath);
    void import_profile(const std::string& filepath);

    // Profile analytics
    struct ProfileAnalytics {
        int total_profiles = 0;
        double average_confidence = 0.0;
        std::map<std::string, int> usage_statistics;
        std::vector<std::string> top_performing_profiles;
        std::vector<std::string> underperforming_profiles;
    };

    ProfileAnalytics get_profile_analytics() const;

private:
    std::map<std::string, MLProfile> profiles_;
    std::unique_ptr<MLOptimizationSystem> ml_system_;

    void load_profiles();
    void save_profiles() const;
    void cleanup_unused_profiles();
};

/**
 * @brief Real-time ML monitoring system for ongoing prints
 */
class MLPrintMonitor {
public:
    struct MonitoringConfig {
        bool enabled = true;
        double anomaly_threshold = 0.7;
        int monitoring_interval_seconds = 30;
        bool auto_correction = true;
        bool early_failure_detection = true;
    };

    MLPrintMonitor();
    ~MLPrintMonitor();

    // Start/stop monitoring
    void start_monitoring(const std::string& print_id,
                         const geometry::Mesh& mesh,
                         const OptimizedParameters& initial_params);
    void stop_monitoring(const std::string& print_id);

    // Real-time data input
    void add_sensor_data(const std::string& print_id,
                        const TimeSeriesAnalyzer::PerformanceMetrics& metrics);

    void add_image_analysis(const std::string& print_id,
                           const ComputerVisionAnalyzer::ImageAnalysisResult& analysis);

    void add_layer_progress(const std::string& print_id,
                           int layer_number,
                           double layer_time,
                           const Layer& layer_data);

    // Monitoring results
    struct PrintStatus {
        bool is_active = false;
        double overall_health_score = 0.0;
        double completion_percentage = 0.0;
        double estimated_time_remaining = 0.0;
        std::vector<std::string> active_alerts;
        std::vector<std::string> recommendations;
        FailurePrediction current_failure_risk;
        std::chrono::system_clock::time_point last_update;
    };

    PrintStatus get_print_status(const std::string& print_id) const;

    // Alert system
    using AlertCallback = std::function<void(const std::string& print_id, const std::string& alert, double severity)>;
    void set_alert_callback(AlertCallback callback) { alert_callback_ = callback; }

    // Configuration
    void set_config(const MonitoringConfig& config) { config_ = config; }
    const MonitoringConfig& get_config() const { return config_; }

    // Analytics and reporting
    struct PrintReport {
        std::string print_id;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        double total_print_time = 0.0;
        QualityPrediction final_quality_assessment;
        std::vector<std::string> anomalies_detected;
        std::vector<std::string> corrections_applied;
        double success_score = 0.0;
    };

    PrintReport generate_print_report(const std::string& print_id) const;
    std::vector<PrintReport> get_historical_reports() const;

private:
    struct MonitoredPrint {
        std::string print_id;
        geometry::Mesh mesh;
        OptimizedParameters initial_params;
        std::chrono::system_clock::time_point start_time;
        std::vector<TimeSeriesAnalyzer::PerformanceMetrics> sensor_history;
        std::vector<ComputerVisionAnalyzer::ImageAnalysisResult> image_history;
        std::map<int, double> layer_times;
        std::vector<std::string> alerts;
        bool is_active = false;
    };

    std::map<std::string, MonitoredPrint> active_prints_;
    std::vector<PrintReport> completed_reports_;
    std::unique_ptr<MLOptimizationSystem> ml_system_;
    MonitoringConfig config_;
    AlertCallback alert_callback_;

    // Internal monitoring methods
    void analyze_print_health(const std::string& print_id);
    void detect_anomalies(const std::string& print_id);
    void generate_recommendations(const std::string& print_id);
    void apply_auto_corrections(const std::string& print_id);
    void cleanup_inactive_prints();

    // Background monitoring thread
    void start_background_monitoring();
    void stop_background_monitoring();
    bool monitoring_active_ = false;
    std::thread monitoring_thread_;
    mutable std::mutex monitoring_mutex_;
};

} // namespace ml
} // namespace turbo_snail