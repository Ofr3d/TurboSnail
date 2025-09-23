/**
 * @file ml_optimization_panel.hpp
 * @brief ImGui GUI components for ML optimization system
 */

#pragma once

#include "../../engine/ml/ml_optimization_system.hpp"
#include "../../engine/ml/ml_integration.hpp"
#include <memory>
#include <vector>
#include <string>

namespace turbo_snail {
namespace ui {

/**
 * @brief Main ML optimization panel for the GUI
 */
class MLOptimizationPanel {
public:
    MLOptimizationPanel();
    ~MLOptimizationPanel();

    // Main render method
    void render();

    // Set ML system reference
    void set_ml_system(std::shared_ptr<ml::MLOptimizationSystem> ml_system) {
        ml_system_ = ml_system;
    }

    // Set ML slicing engine reference
    void set_ml_slicing_engine(std::shared_ptr<ml::MLSlicingEngine> engine) {
        slicing_engine_ = engine;
    }

    // Configuration
    void set_enabled(bool enabled) { enabled_ = enabled; }
    bool is_enabled() const { return enabled_; }

private:
    std::shared_ptr<ml::MLOptimizationSystem> ml_system_;
    std::shared_ptr<ml::MLSlicingEngine> slicing_engine_;
    bool enabled_ = true;

    // UI state
    enum class ActiveTab {
        OVERVIEW,
        QUALITY_PREDICTION,
        PARAMETER_OPTIMIZATION,
        PRINT_MONITORING,
        MODEL_TRAINING,
        SETTINGS
    };

    ActiveTab active_tab_ = ActiveTab::OVERVIEW;

    // Overview tab state
    bool show_system_status_ = true;
    bool show_performance_metrics_ = true;
    bool show_recent_predictions_ = true;

    // Quality prediction tab state
    bool real_time_analysis_ = true;
    bool show_quality_breakdown_ = true;
    bool show_failure_risks_ = true;
    std::vector<double> quality_history_;
    int max_quality_history_size_ = 100;

    // Parameter optimization tab state
    bool auto_optimization_ = true;
    bool show_parameter_confidence_ = true;
    bool show_optimization_comparison_ = true;
    std::vector<std::string> optimization_history_;

    // Print monitoring tab state
    bool real_time_monitoring_ = true;
    bool show_alerts_ = true;
    bool show_recommendations_ = true;
    bool show_performance_charts_ = true;

    // Model training tab state
    bool auto_training_ = false;
    int training_batch_size_ = 100;
    double training_confidence_threshold_ = 0.8;
    bool show_training_progress_ = true;

    // Settings tab state
    double ml_confidence_threshold_ = 0.7;
    bool real_time_adaptation_ = true;
    bool auto_learning_enabled_ = true;
    bool verbose_logging_ = false;

    // Rendering methods for each tab
    void render_overview_tab();
    void render_quality_prediction_tab();
    void render_parameter_optimization_tab();
    void render_print_monitoring_tab();
    void render_model_training_tab();
    void render_settings_tab();

    // Helper rendering methods
    void render_system_status_panel();
    void render_quality_metrics_panel();
    void render_parameter_optimization_panel();
    void render_monitoring_panel();
    void render_training_panel();

    // Chart rendering
    void render_quality_chart();
    void render_parameter_comparison_chart();
    void render_performance_timeline();

    // UI components
    void render_ml_enabled_toggle();
    void render_confidence_indicator(double confidence, const std::string& label);
    void render_parameter_slider(const std::string& name, double& value,
                                double min_val, double max_val, const std::string& unit = "");
    void render_prediction_card(const ml::QualityPrediction& prediction);
    void render_optimization_card(const ml::OptimizedParameters& params);
    void render_alert_item(const std::string& alert, double severity);

    // Data management
    void update_quality_history(double quality_score);
    void add_optimization_to_history(const std::string& description);
    void load_ui_settings();
    void save_ui_settings() const;
};

/**
 * @brief Real-time ML monitoring widget for ongoing prints
 */
class MLRealTimeMonitor {
public:
    struct MonitoringData {
        std::string print_id;
        double progress = 0.0;
        double health_score = 1.0;
        double estimated_time_remaining = 0.0;
        std::vector<std::string> active_alerts;
        std::vector<std::string> recommendations;
        ml::QualityPrediction current_prediction;
        bool is_active = false;
    };

    MLRealTimeMonitor();
    ~MLRealTimeMonitor();

    // Main render method
    void render();

    // Update monitoring data
    void update_monitoring_data(const MonitoringData& data);

    // Configuration
    void set_compact_mode(bool compact) { compact_mode_ = compact; }
    void set_show_charts(bool show_charts) { show_charts_ = show_charts; }
    void set_update_interval_ms(int interval_ms) { update_interval_ms_ = interval_ms; }

private:
    bool compact_mode_ = false;
    bool show_charts_ = true;
    int update_interval_ms_ = 1000;

    MonitoringData current_data_;
    std::vector<MonitoringData> history_data_;
    int max_history_size_ = 60; // Keep last 60 data points

    // Rendering methods
    void render_compact_view();
    void render_detailed_view();
    void render_progress_bar();
    void render_health_indicator();
    void render_alerts_panel();
    void render_recommendations_panel();
    void render_mini_charts();
};

/**
 * @brief ML model training interface
 */
class MLTrainingInterface {
public:
    struct TrainingJob {
        std::string job_id;
        std::string name;
        std::string description;
        int total_samples = 0;
        int processed_samples = 0;
        double current_loss = 0.0;
        double accuracy = 0.0;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point estimated_completion;
        bool is_running = false;
        bool is_completed = false;
        bool is_cancelled = false;
    };

    MLTrainingInterface();
    ~MLTrainingInterface();

    // Main render method
    void render();

    // Job management
    void add_training_job(const TrainingJob& job);
    void update_training_job(const std::string& job_id, int processed_samples,
                           double current_loss, double accuracy);
    void complete_training_job(const std::string& job_id);
    void cancel_training_job(const std::string& job_id);

    // Set ML system reference
    void set_ml_system(std::shared_ptr<ml::MLOptimizationSystem> ml_system) {
        ml_system_ = ml_system;
    }

private:
    std::shared_ptr<ml::MLOptimizationSystem> ml_system_;
    std::map<std::string, TrainingJob> training_jobs_;
    std::string selected_job_id_;

    // UI state
    bool show_completed_jobs_ = false;
    bool show_job_details_ = true;
    bool auto_refresh_ = true;
    int refresh_interval_seconds_ = 5;

    // Rendering methods
    void render_active_jobs_panel();
    void render_job_details_panel();
    void render_training_controls();
    void render_performance_metrics();
    void render_job_queue();

    // Helper methods
    TrainingJob* get_selected_job();
    void render_job_status(const TrainingJob& job);
    void render_progress_bar(const TrainingJob& job);
    void render_accuracy_chart(const TrainingJob& job);
    void render_loss_chart(const TrainingJob& job);
};

/**
 * @brief ML parameter optimization wizard
 */
class MLOptimizationWizard {
public:
    enum class WizardStep {
        INTRODUCTION,
        MESH_ANALYSIS,
        MATERIAL_SELECTION,
        PRINTER_SELECTION,
        OPTIMIZATION_GOALS,
        PARAMETER_PREVIEW,
        EXECUTION
    };

    struct OptimizationRequest {
        std::string mesh_path;
        std::string material_type;
        std::string printer_model;
        std::vector<std::string> optimization_goals;
        double quality_weight = 0.4;
        double speed_weight = 0.3;
        double material_weight = 0.3;
        bool allow_adaptation = true;
    };

    MLOptimizationWizard();
    ~MLOptimizationWizard();

    // Main render method
    void render();

    // Check if wizard is active
    bool is_active() const { return is_active_; }

    // Activate/deactivate wizard
    void start_wizard();
    void stop_wizard();

    // Get optimization request when completed
    const OptimizationRequest& get_optimization_request() const { return current_request_; }
    bool has_completed_request() const { return has_completed_request_; }

    // Set ML system reference
    void set_ml_system(std::shared_ptr<ml::MLOptimizationSystem> ml_system) {
        ml_system_ = ml_system;
    }

private:
    std::shared_ptr<ml::MLOptimizationSystem> ml_system_;
    bool is_active_ = false;
    WizardStep current_step_ = WizardStep::INTRODUCTION;
    bool has_completed_request_ = false;
    OptimizationRequest current_request_;

    // UI state
    bool show_progress_indicators_ = true;
    bool show_detailed_explanations_ = true;
    bool allow_step_navigation_ = true;

    // Step-specific data
    std::vector<std::string> available_materials_ = {"PLA", "ABS", "PETG", "TPU", "Nylon"};
    std::vector<std::string> available_printers_ = {"Ender 3", "Prusa i3", "CR-10", "Anycubic", "Custom"};
    std::vector<std::string> optimization_goals_ = {
        "Quality", "Speed", "Material Efficiency", "Surface Finish", "Strength"
    };

    // Rendering methods for each step
    void render_introduction_step();
    void render_mesh_analysis_step();
    void render_material_selection_step();
    void render_printer_selection_step();
    void render_optimization_goals_step();
    void render_parameter_preview_step();
    void render_execution_step();

    // Navigation methods
    void render_navigation_buttons();
    void next_step();
    void previous_step();
    void complete_wizard();

    // Helper methods
    void render_goal_weight_sliders();
    void render_parameter_preview_table();
    void render_execution_summary();
    std::string get_step_title(WizardStep step) const;
    std::string get_step_description(WizardStep step) const;
};

/**
 * @brief ML analytics and reporting dashboard
 */
class MLAnalyticsDashboard {
public:
    struct AnalyticsData {
        int total_prints_analyzed = 0;
        double average_quality_score = 0.0;
        double average_success_rate = 0.0;
        int total_failures_prevented = 0;
        std::map<std::string, int> material_usage;
        std::map<std::string, int> printer_usage;
        std::vector<double> quality_trend;
        std::vector<std::string> top_issues;
        std::chrono::system_clock::time_point last_update;
    };

    MLAnalyticsDashboard();
    ~MLAnalyticsDashboard();

    // Main render method
    void render();

    // Update analytics data
    void update_analytics(const AnalyticsData& data);

    // Set ML system reference
    void set_ml_system(std::shared_ptr<ml::MLOptimizationSystem> ml_system) {
        ml_system_ = ml_system;
    }

private:
    std::shared_ptr<ml::MLOptimizationSystem> ml_system_;
    AnalyticsData analytics_data_;

    // UI state
    bool show_quality_trends_ = true;
    bool show_usage_statistics_ = true;
    bool show_performance_metrics_ = true;
    bool show_issue_analysis_ = true;
    int time_range_days_ = 30;

    // Rendering methods
    void render_overview_panel();
    void render_quality_trends_panel();
    void render_usage_statistics_panel();
    void render_performance_metrics_panel();
    void render_issue_analysis_panel();

    // Chart rendering
    void render_quality_trend_chart();
    void render_usage_pie_chart(const std::map<std::string, int>& data, const std::string& title);
    void render_performance_bar_chart();
    void render_issue_distribution_chart();

    // Data export
    void render_export_controls();
    void export_analytics_report(const std::string& format);
};

} // namespace ui
} // namespace turbo_snail