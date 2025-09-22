/**
 * @file performance_monitoring.hpp
 * @brief Real-time performance monitoring and UI optimization for TurboSnail
 *
 * This module provides comprehensive performance monitoring, UI optimization,
 * and real-time feedback systems for the TurboSnail interface.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <imgui.h>
#include "../threading/parallel_processing.hpp"
#include "../gpu/gpu_acceleration.hpp"

namespace turbo_snail {
namespace ui {

/**
 * @brief Performance monitoring categories
 */
enum class PerformanceCategory {
    MESH_PROCESSING,
    SLICING,
    GCODE_GENERATION,
    GPU_RENDERING,
    MEMORY_USAGE,
    DISK_IO,
    NETWORK_IO,
    UI_RESPONSIVENESS,
    OVERALL
};

/**
 * @brief Performance metric types
 */
enum class MetricType {
    COUNTER,        // Monotonically increasing counter
    GAUGE,          // Current value
    HISTOGRAM,      // Distribution of values
    TIMER,          // Time duration
    PERCENTAGE,     // Percentage value
    THROUGHPUT      // Operations per time unit
};

/**
 * @brief Performance alert levels
 */
enum class AlertLevel {
    INFO,           // Informational
    WARNING,        // Warning threshold exceeded
    CRITICAL,       // Critical threshold exceeded
    ERROR           // Error condition
};

/**
 * @brief Performance metric definition
 */
struct PerformanceMetric {
    std::string name;
    std::string description;
    PerformanceCategory category;
    MetricType type;
    std::string unit;
    float min_value;
    float max_value;
    float warning_threshold;
    float critical_threshold;
    bool enabled;

    PerformanceMetric() : category(PerformanceCategory::OVERALL), type(MetricType::GAUGE),
                         min_value(0.0f), max_value(100.0f), warning_threshold(80.0f),
                         critical_threshold(95.0f), enabled(true) {}
};

/**
 * @brief Performance alert
 */
struct PerformanceAlert {
    AlertLevel level;
    std::string message;
    std::string metric_name;
    float current_value;
    float threshold_value;
    std::chrono::steady_clock::time_point timestamp;
    std::string recommendation;

    PerformanceAlert() : level(AlertLevel::INFO), current_value(0.0f), threshold_value(0.0f) {}
};

/**
 * @brief UI optimization settings
 */
struct UIOptimizationSettings {
    bool enable_animations;
    bool enable_transitions;
    bool enable_effects;
    float animation_speed;
    float transition_speed;
    bool enable_vsync;
    bool enable_triple_buffering;
    int target_fps;
    bool enable_adaptive_quality;
    bool enable_memory_efficient_mode;

    UIOptimizationSettings() : enable_animations(true), enable_transitions(true),
                              enable_effects(true), animation_speed(1.0f), transition_speed(1.0f),
                              enable_vsync(true), enable_triple_buffering(true),
                              target_fps(60), enable_adaptive_quality(true),
                              enable_memory_efficient_mode(false) {}
};

/**
 * @brief Performance monitoring system
 */
class PerformanceMonitor {
public:
    PerformanceMonitor();
    ~PerformanceMonitor();

    // Metric management
    void register_metric(const PerformanceMetric& metric);
    void unregister_metric(const std::string& metric_name);
    void update_metric(const std::string& metric_name, float value);
    void increment_metric(const std::string& metric_name, float increment = 1.0f);
    void start_timer(const std::string& timer_name);
    void end_timer(const std::string& timer_name);

    // Performance monitoring
    float get_metric_value(const std::string& metric_name) const;
    std::vector<PerformanceMetric> get_metrics_by_category(PerformanceCategory category) const;
    std::vector<PerformanceAlert> get_active_alerts() const;
    std::vector<PerformanceAlert> get_alert_history() const;

    // Threshold management
    void set_warning_threshold(const std::string& metric_name, float threshold);
    void set_critical_threshold(const std::string& metric_name, float threshold);
    void enable_metric(const std::string& metric_name, bool enable);

    // Performance analysis
    std::string generate_performance_report() const;
    std::vector<std::string> get_optimization_recommendations() const;
    float get_overall_performance_score() const;

    // Real-time monitoring
    void start_real_time_monitoring();
    void stop_real_time_monitoring();
    void set_monitoring_interval(std::chrono::milliseconds interval);

private:
    // Metric storage
    std::unordered_map<std::string, PerformanceMetric> metrics_;
    std::unordered_map<std::string, float> metric_values_;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> timers_;
    std::unordered_map<std::string, std::chrono::microseconds> timer_durations_;

    // Alert management
    std::vector<PerformanceAlert> active_alerts_;
    std::vector<PerformanceAlert> alert_history_;
    std::unordered_map<std::string, AlertLevel> alert_states_;

    // Monitoring configuration
    bool real_time_monitoring_active_;
    std::chrono::milliseconds monitoring_interval_;
    std::thread monitoring_thread_;
    std::atomic<bool> stop_monitoring_;

    // Performance analysis
    mutable std::mutex metrics_mutex_;
    mutable std::mutex alerts_mutex_;

    // Internal functions
    void monitoring_loop();
    void check_thresholds();
    void generate_alert(const std::string& metric_name, AlertLevel level, float current_value, float threshold);
    void clear_alert(const std::string& metric_name);
    void update_performance_score();
    void analyze_performance_trends();

    // Alert recommendations
    std::string get_recommendation_for_alert(const PerformanceAlert& alert) const;
    void categorize_alerts();
    void prioritize_alerts();
};

/**
 * @brief Performance widget for ImGui
 */
class PerformanceWidget {
public:
    PerformanceWidget(PerformanceMonitor& monitor);
    ~PerformanceWidget();

    // Rendering
    void render_performance_overview();
    void render_metrics_dashboard();
    void render_alerts_panel();
    void render_optimization_panel();
    void render_historical_data();

    // Configuration
    void set_widget_position(ImVec2 position);
    void set_widget_size(ImVec2 size);
    void set_visible(bool visible);
    void set_update_interval(std::chrono::milliseconds interval);

    // Interactivity
    void handle_user_input();
    void handle_metric_selection(const std::string& metric_name);
    void handle_alert_dismissal(const std::string& alert_id);

private:
    PerformanceMonitor& monitor_;

    // Widget state
    ImVec2 position_;
    ImVec2 size_;
    bool visible_;
    std::chrono::milliseconds update_interval_;
    std::string selected_metric_;

    // Display options
    bool show_performance_overview_;
    bool show_metrics_dashboard_;
    bool show_alerts_panel_;
    bool show_optimization_panel_;
    bool show_historical_data_;

    // Performance rendering
    void render_performance_gauge(const std::string& metric_name, float value, float max_value);
    void render_performance_chart(const std::string& metric_name, const std::vector<float>& values);
    void render_alert_list(const std::vector<PerformanceAlert>& alerts);
    void render_optimization_controls();

    // Chart data
    std::unordered_map<std::string, std::vector<float>> chart_data_;
    std::unordered_map<std::string, size_t> chart_max_points_;

    // Chart rendering
    void update_chart_data();
    void render_line_chart(const std::string& metric_name);
    void render_bar_chart(const std::string& metric_name);
    void render_area_chart(const std::string& metric_name);

    // User interaction
    void handle_chart_interaction(const std::string& metric_name);
    void handle_metric_configuration(const std::string& metric_name);
    void handle_alert_configuration();
};

/**
 * @brief UI optimization system
 */
class UIOptimizer {
public:
    UIOptimizer();
    ~UIOptimizer();

    // Optimization settings
    void set_optimization_settings(const UIOptimizationSettings& settings);
    UIOptimizationSettings get_optimization_settings() const;

    // Performance optimization
    void optimize_for_performance();
    void optimize_for_memory();
    void optimize_for_quality();
    void optimize_for_battery();

    // Real-time adaptation
    void adapt_to_system_load();
    void respond_to_user_interaction();
    void optimize_for_current_workload();

    // UI rendering optimization
    void optimize_rendering_pipeline();
    void optimize_texture_usage();
    void optimize_font_rendering();
    void optimize_window_management();

    // Memory optimization
    void optimize_memory_usage();
    void implement_memory_pooling();
    void optimize_texture_caching();
    void optimize_resource_management();

    // Monitoring and feedback
    void start_ui_performance_monitoring();
    void stop_ui_performance_monitoring();
    float get_ui_performance_score() const;
    std::vector<std::string> get_ui_optimization_suggestions() const;

private:
    // Optimization settings
    UIOptimizationSettings settings_;
    threading::ThreadPool* thread_pool_;

    // Performance tracking
    std::chrono::steady_clock::time_point last_optimization_time_;
    std::unordered_map<std::string, float> ui_performance_metrics_;

    // Optimization state
    bool performance_monitoring_active_;
    std::atomic<bool> optimization_running_;
    std::thread optimization_thread_;

    // Resource management
    std::unordered_map<std::string, size_t> resource_usage_;
    std::vector<std::string> loaded_resources_;

    // Optimization algorithms
    void analyze_ui_performance();
    void implement_adaptive_optimizations();
    void optimize_based_on_metrics();
    void balance_quality_and_performance();

    // Memory management
    void implement_memory_optimizations();
    void optimize_resource_loading();
    void implement_intelligent_caching();
    void manage_resource_lifetimes();

    // Rendering optimization
    void optimize_draw_calls();
    void implement_batch_rendering();
    void optimize_shader_usage();
    void manage_render_targets();

    // Adaptive optimization
    void adaptive_quality_adjustment();
    void dynamic_resolution_scaling();
    void intelligent_culling();
    void predictive_loading();

    // Monitoring
    void ui_optimization_loop();
    void collect_ui_metrics();
    void generate_optimization_report();
    void implement_user_feedback();
};

/**
 * @brief Real-time performance dashboard
 */
class PerformanceDashboard {
public:
    PerformanceDashboard(PerformanceMonitor& monitor, UIOptimizer& optimizer);
    ~PerformanceDashboard();

    // Dashboard rendering
    void render_dashboard();
    void render_main_overview();
    void render_detailed_metrics();
    void render_performance_charts();
    void render_system_info();

    // Configuration
    void set_dashboard_theme(const std::string& theme);
    void set_update_frequency(float frequency_hz);
    void set_visible_panels(const std::vector<std::string>& panels);

    // Interactivity
    void handle_dashboard_interaction();
    void export_performance_data();
    void import_performance_data();

private:
    PerformanceMonitor& monitor_;
    UIOptimizer& optimizer_;

    // Dashboard state
    std::string current_theme_;
    float update_frequency_;
    std::vector<std::string> visible_panels_;

    // Panel visibility
    bool show_overview_panel_;
    bool show_metrics_panel_;
    bool show_charts_panel_;
    bool show_system_panel_;
    bool show_alerts_panel_;

    // Chart data management
    std::unordered_map<std::string, std::vector<float>> historical_data_;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> last_updates_;

    // Panel rendering
    void render_overview_panel();
    void render_metrics_panel();
    void render_charts_panel();
    void render_system_panel();
    void render_alerts_panel();

    // Chart rendering utilities
    void render_performance_gauge(float value, float max, const std::string& label);
    void render_line_chart(const std::vector<float>& data, const std::string& label);
    void render_bar_chart(const std::vector<std::pair<std::string, float>>& data, const std::string& label);
    void render_area_chart(const std::vector<float>& data, const std::string& label);

    // Data management
    void update_historical_data();
    void trim_historical_data(size_t max_points);
    void smooth_chart_data(std::vector<float>& data, int window_size);

    // Export/import
    std::string export_performance_data_json() const;
    bool import_performance_data_json(const std::string& json_data);
    void save_performance_data_to_file(const std::string& filename) const;
    bool load_performance_data_from_file(const std::string& filename);
};

/**
 * @brief User experience optimizer
 */
class UserExperienceOptimizer {
public:
    UserExperienceOptimizer();
    ~UserExperienceOptimizer();

    // UX optimization
    void optimize_user_interface();
    void optimize_user_workflow();
    void optimize_user_feedback();
    void optimize_user_learning();

    // Responsiveness optimization
    void optimize_click_response();
    void optimize_drag_operations();
    void optimize_scroll_performance();
    void optimize_input_handling();

    // Visual optimization
    void optimize_visual_feedback();
    void optimize_animations();
    void optimize_transitions();
    void optimize_color_schemes();

    // Accessibility optimization
    void optimize_for_accessibility();
    void optimize_screen_reader_support();
    void optimize_keyboard_navigation();
    void optimize_high_contrast_mode();

    // Learning and adaptation
    void learn_from_user_behavior();
    void adapt_to_user_preferences();
    void optimize_for_user_skill_level();
    void personalize_user_experience();

private:
    // User behavior tracking
    std::unordered_map<std::string, std::vector<std::chrono::steady_clock::time_point>> user_actions_;
    std::unordered_map<std::string, float> user_preferences_;
    std::unordered_map<std::string, float> user_skill_scores_;

    // UX metrics
    std::unordered_map<std::string, float> ux_metrics_;
    std::unordered_map<std::string, float> responsiveness_metrics_;
    std::unordered_map<std::string, float> visual_metrics_;

    // Adaptation system
    bool learning_enabled_;
    bool adaptation_enabled_;
    std::chrono::steady_clock::time_point last_learning_update_;

    // User behavior analysis
    void analyze_user_patterns();
    void identify_user_preferences();
    void assess_user_skill_level();
    void predict_user_needs();

    // UX optimization
    void optimize_interface_layout();
    void optimize_workflow_efficiency();
    void optimize_feedback_timing();
    void optimize_learning_curve();

    // Responsiveness optimization
    void optimize_input_latency();
    void optimize_rendering_latency();
    void optimize_processing_latency();
    void optimize_network_latency();

    // Visual optimization
    void optimize_animation_smoothness();
    void optimize_visual_hierarchy();
    void optimize_color_accessibility();
    void optimize_font_readability();

    // Personalization
    void personalize_interface_layout();
    void personalize_workflow_shortcuts();
    void personalize_visual_theme();
    void personalize_feature_prioritization();
};

/**
 * @brief Global performance monitoring instance
 */
extern PerformanceMonitor g_performance_monitor;
extern PerformanceWidget g_performance_widget;
extern UIOptimizer g_ui_optimizer;
extern PerformanceDashboard g_performance_dashboard;
extern UserExperienceOptimizer g_ux_optimizer;

/**
 * @brief Initialization and convenience functions
 */
bool initialize_performance_monitoring();
void shutdown_performance_monitoring();

// Convenience functions for performance monitoring
void update_ui_performance_metric(const std::string& metric_name, float value);
void start_ui_performance_timer(const std::string& timer_name);
void end_ui_performance_timer(const std::string& timer_name);
std::vector<PerformanceAlert> get_active_performance_alerts();

} // namespace ui
} // namespace turbo_snail