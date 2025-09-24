/**
 * @file right_metrics_panel.hpp
 * @brief Right metrics panel for print time, material usage, and quality analysis
 *
 * Provides a streamlined right panel displaying essential print metrics and quality
 * indicators for quick assessment during the slicing workflow.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <memory>
#include <string>
#include <chrono>
#include "../../config/gcode/print_config.hpp"
#include "../../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {
namespace metrics {

/**
 * @brief Core print metrics for right panel display
 */
struct RightPanelMetrics {
    // Time estimation
    float estimated_print_time = 0.0f;       // Minutes
    float estimated_slice_time = 0.0f;      // Seconds

    // Material usage
    float estimated_filament_usage = 0.0f; // cm³
    float estimated_weight = 0.0f;         // Grams
    float estimated_length = 0.0f;          // Meters

    // Print statistics
    int total_layers = 0;
    float total_height = 0.0f;              // mm
    float layer_height = 0.0f;              // mm

    // Quality indicators
    float surface_quality_score = 0.0f;     // 0-100%
    float strength_score = 0.0f;            // 0-100%
    float accuracy_score = 0.0f;            // 0-100%
    float overall_quality_score = 0.0f;      // 0-100%

    // Cost analysis
    float material_cost = 0.0f;             // USD
    float electricity_cost = 0.0f;          // USD
    float total_cost = 0.0f;                // USD

    // Status indicators
    bool is_model_loaded = false;
    bool is_slicing_complete = false;
    bool is_slicing_in_progress = false;
    std::string status_message = "Ready";

    // Timestamp
    std::chrono::system_clock::time_point calculated_at;
};

/**
 * @brief Right metrics panel for essential print information
 */
class RightMetricsPanel {
public:
    RightMetricsPanel();
    ~RightMetricsPanel();

    // Main rendering
    void render(const turbo_snail::geometry::Mesh& mesh,
               const turbo_snail::config::PrintConfig& config,
               bool is_slicing_complete,
               bool is_slicing_in_progress);

    // Metrics calculation
    void calculate_metrics(const turbo_snail::geometry::Mesh& mesh,
                          const turbo_snail::config::PrintConfig& config);

    // Data access
    const RightPanelMetrics& get_metrics() const { return metrics_; }

    // Configuration
    void set_panel_width(float width) { panel_width_ = width; }
    void set_auto_update(bool enabled) { auto_update_ = enabled; }
    void set_update_interval(std::chrono::milliseconds interval) { update_interval_ = interval; }

    // Callbacks
    void set_on_settings_requested(std::function<void()> callback) {
        on_settings_requested_ = callback;
    }

    void set_on_export_requested(std::function<void()> callback) {
        on_export_requested_ = callback;
    }

private:
    // Core data
    RightPanelMetrics metrics_;

    // UI configuration
    float panel_width_ = 300.0f;
    bool auto_update_ = true;
    std::chrono::milliseconds update_interval_{1000};
    std::chrono::steady_clock::time_point last_update_;

    // Callbacks
    std::function<void()> on_settings_requested_;
    std::function<void()> on_export_requested_;

    // Rendering methods
    void render_header();
    void render_time_section();
    void render_material_section();
    void render_quality_section();
    void render_cost_section();
    void render_action_buttons();
    void render_status_indicators();

    // Section helpers
    void render_metric_card(const std::string& title, const std::string& value,
                          const std::string& subtitle, const ImVec4& accent_color);
    void render_quality_gauge(float score, const std::string& label);
    void render_progress_bar(float progress, const std::string& label);

    // Calculation helpers
    float calculate_print_time(const turbo_snail::geometry::Mesh& mesh,
                             const turbo_snail::config::PrintConfig& config);
    float calculate_material_usage(const turbo_snail::geometry::Mesh& mesh,
                                  const turbo_snail::config::PrintConfig& config);
    float calculate_quality_score(const turbo_snail::geometry::Mesh& mesh,
                                const turbo_snail::config::PrintConfig& config);
    float calculate_cost_estimation(const turbo_snail::geometry::Mesh& mesh,
                                   const turbo_snail::config::PrintConfig& config);

    // Format helpers
    std::string format_time(float minutes);
    std::string format_weight(float grams);
    std::string format_length(float meters);
    std::string format_currency(float amount);
    std::string format_percentage(float value);

    // Color helpers
    ImVec4 get_quality_color(float score);
    ImVec4 get_status_color(bool is_good);
    ImVec4 get_metric_card_color();

    // Update management
    bool needs_update() const;
    void mark_updated();
};

/**
 * @brief Simple metrics updater for right panel
 */
class RightMetricsUpdater {
public:
    RightMetricsUpdater(RightMetricsPanel& panel);
    ~RightMetricsUpdater();

    void start();
    void stop();
    void set_update_interval(std::chrono::milliseconds interval);
    void force_update();

private:
    RightMetricsPanel& panel_;
    std::chrono::milliseconds update_interval_{1000};
    bool running_ = false;
    std::thread update_thread_;
    std::mutex update_mutex_;
    std::condition_variable update_cv_;

    void update_loop();
};

/**
 * @brief Right panel styling utilities
 */
class RightPanelStyles {
public:
    static void apply_right_panel_style();
    static void apply_metric_card_style();
    static void apply_quality_indicator_style();

    // Color helpers
    static ImVec4 get_primary_accent_color();
    static ImVec4 get_secondary_accent_color();
    static ImVec4 get_success_color();
    static ImVec4 get_warning_color();
    static ImVec4 get_error_color();

private:
    static bool styles_initialized_;
    static void initialize_styles();
};

} // namespace metrics
} // namespace gui
} // namespace turbo_snail