/**
 * @file advanced_metrics_panel.hpp
 * @brief Advanced metrics panel with real-time charts and visualizations
 *
 * Provides comprehensive print analysis, performance metrics, and optimization
 * recommendations with interactive charts and visual feedback.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <chrono>
#include "../../config/gcode/print_config.hpp"
#include "../../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {
namespace metrics {

/**
 * @brief Print analysis metrics
 */
struct PrintMetrics {
    // Basic metrics
    float estimated_print_time = 0.0f;
    float estimated_filament_usage = 0.0f;
    float estimated_weight = 0.0f;
    int total_layers = 0;
    float total_height = 0.0f;

    // Performance metrics
    float avg_layer_time = 0.0f;
    float max_layer_time = 0.0f;
    float min_layer_time = 0.0f;
    float total_travel_distance = 0.0f;
    float total_print_distance = 0.0f;

    // Material efficiency
    float material_efficiency = 0.0f;
    float support_material_ratio = 0.0f;
    float infill_ratio = 0.0f;
    float waste_ratio = 0.0f;

    // Quality indicators
    float surface_quality_score = 0.0f;
    float strength_score = 0.0f;
    float accuracy_score = 0.0f;
    float overall_quality_score = 0.0f;

    // Cost analysis
    float material_cost = 0.0f;
    float electricity_cost = 0.0f;
    float total_cost = 0.0f;
    float cost_per_hour = 0.0f;

    // Timestamp
    std::chrono::system_clock::time_point calculated_at;
};

/**
 * @brief Layer-by-layer analysis for charts
 */
struct LayerAnalysis {
    int layer_number;
    float layer_height;
    float print_time;
    float filament_used;
    float surface_area;
    float complexity_score;

    // Per-layer metrics
    struct {
        float perimeter_time;
        float infill_time;
        float support_time;
        float travel_time;
    } time_breakdown;

    struct {
        float perimeter_length;
        float infill_area;
        float support_area;
    } geometry_breakdown;
};

/**
 * @brief Optimization recommendation
 */
struct OptimizationRecommendation {
    enum class Priority {
        LOW,
        MEDIUM,
        HIGH,
        CRITICAL
    };

    std::string category;
    std::string title;
    std::string description;
    Priority priority;
    float potential_time_saving = 0.0f;
    float potential_material_saving = 0.0f;
    float potential_cost_saving = 0.0f;

    // Suggested setting changes
    struct SettingChange {
        std::string setting_name;
        std::string current_value;
        std::string suggested_value;
        std::string reason;
    };
    std::vector<SettingChange> suggested_changes;
};

/**
 * @brief Chart data structure
 */
struct ChartData {
    std::string title;
    std::string x_label;
    std::string y_label;
    std::vector<float> x_values;
    std::vector<float> y_values;
    ImVec4 color;
    bool show_grid = true;
    bool show_points = true;
    float line_thickness = 2.0f;
};

/**
 * @brief Advanced metrics panel
 */
class AdvancedMetricsPanel {
public:
    AdvancedMetricsPanel();
    ~AdvancedMetricsPanel();

    // Main rendering
    void render(const turbo_snail::geometry::Mesh& mesh,
               const turbo_snail::config::PrintConfig& config,
               bool is_slicing_complete,
               bool is_slicing_in_progress);

    // Metrics calculation
    void calculate_metrics(const turbo_snail::geometry::Mesh& mesh,
                          const turbo_snail::config::PrintConfig& config);

    // Layer analysis
    void analyze_layers(const turbo_snail::geometry::Mesh& mesh,
                       const turbo_snail::config::PrintConfig& config);

    // Optimization analysis
    void analyze_optimizations(const turbo_snail::geometry::Mesh& mesh,
                              const turbo_snail::config::PrintConfig& config);

    // Data access
    const PrintMetrics& get_metrics() const { return metrics_; }
    const std::vector<LayerAnalysis>& get_layer_analysis() const { return layer_analysis_; }
    const std::vector<OptimizationRecommendation>& get_recommendations() const { return recommendations_; }

    // Configuration
    void set_refresh_interval(std::chrono::milliseconds interval) { refresh_interval_ = interval; }
    void set_auto_refresh(bool enabled) { auto_refresh_ = enabled; }
    void set_show_advanced_metrics(bool show) { show_advanced_metrics_ = show; }

    // Callbacks
    void set_on_recommendation_accepted(std::function<void(const OptimizationRecommendation&)> callback) {
        on_recommendation_accepted_ = callback;
    }

    void set_on_export_metrics(std::function<void()> callback) {
        on_export_metrics_ = callback;
    }

private:
    // Core data
    PrintMetrics metrics_;
    std::vector<LayerAnalysis> layer_analysis_;
    std::vector<OptimizationRecommendation> recommendations_;
    std::vector<ChartData> charts_;

    // UI state
    bool show_advanced_metrics_ = true;
    bool auto_refresh_ = true;
    std::chrono::milliseconds refresh_interval_{1000};
    std::chrono::steady_clock::time_point last_refresh_;

    // Chart rendering state
    bool show_layer_time_chart_ = true;
    bool show_filament_usage_chart_ = true;
    bool show_quality_chart_ = true;
    bool show_cost_breakdown_ = true;

    // Callbacks
    std::function<void(const OptimizationRecommendation&)> on_recommendation_accepted_;
    std::function<void()> on_export_metrics_;

    // Rendering methods
    void render_header();
    void render_summary_cards();
    void render_charts_section();
    void render_layer_analysis_section();
    void render_optimization_section();
    void render_cost_analysis_section();
    void render_quality_indicators();
    void render_export_section();

    // Chart rendering
    void render_line_chart(const ChartData& data, const ImVec2& size);
    void render_bar_chart(const ChartData& data, const ImVec2& size);
    void render_pie_chart(const std::vector<std::pair<std::string, float>>& data, const ImVec2& size);
    void render_gauge_chart(float value, float max, const std::string& label, const ImVec2& size);

    // Helper methods
    void update_charts();
    void refresh_metrics();
    std::string format_time(float minutes);
    std::string format_currency(float amount);
    std::string format_percentage(float value);
    ImVec4 get_priority_color(OptimizationRecommendation::Priority priority);
    float calculate_complexity_score(const turbo_snail::geometry::Mesh& mesh);
    float calculate_surface_quality_score(const turbo_snail::config::PrintConfig& config);
    float calculate_strength_score(const turbo_snail::config::PrintConfig& config);
    void generate_optimization_recommendations(const turbo_snail::geometry::Mesh& mesh,
                                               const turbo_snail::config::PrintConfig& config);

    // Chart data preparation
    ChartData prepare_layer_time_chart();
    ChartData prepare_filament_usage_chart();
    ChartData prepare_quality_chart();
    std::vector<std::pair<std::string, float>> prepare_cost_breakdown_data();
};

/**
 * @brief Metrics export utility
 */
class MetricsExporter {
public:
    static bool export_to_json(const PrintMetrics& metrics,
                              const std::vector<LayerAnalysis>& layer_analysis,
                              const std::vector<OptimizationRecommendation>& recommendations,
                              const std::string& filepath);

    static bool export_to_csv(const std::vector<LayerAnalysis>& layer_analysis,
                             const std::string& filepath);

    static bool export_summary_report(const PrintMetrics& metrics,
                                     const std::vector<OptimizationRecommendation>& recommendations,
                                     const std::string& filepath);
};

/**
 * @brief Real-time metrics updater
 */
class MetricsUpdater {
public:
    MetricsUpdater(AdvancedMetricsPanel& panel);
    ~MetricsUpdater();

    void start();
    void stop();
    void set_update_interval(std::chrono::milliseconds interval);
    void force_update();

private:
    AdvancedMetricsPanel& panel_;
    std::chrono::milliseconds update_interval_{1000};
    bool running_ = false;
    std::thread update_thread_;
    std::mutex update_mutex_;
    std::condition_variable update_cv_;

    void update_loop();
};

/**
 * @brief Metrics visualization styles
 */
class MetricsStyles {
public:
    static void apply_chart_style();
    static void apply_metrics_panel_style();
    static void apply_quality_indicator_style();

    // Color schemes
    static ImVec4 get_quality_color(float score);
    static ImVec4 get_efficiency_color(float efficiency);
    static ImVec4 get_cost_color(float cost_ratio);

private:
    static bool styles_initialized_;
    static void initialize_styles();
};

} // namespace metrics
} // namespace gui
} // namespace turbo_snail