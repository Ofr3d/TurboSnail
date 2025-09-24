/**
 * @file right_metrics_panel.cpp
 * @brief Implementation of right metrics panel
 */

#include "right_metrics_panel.hpp"
#include <algorithm>
#include <numeric>
#include <fmt/format.h>

namespace turbo_snail {
namespace gui {
namespace metrics {

// ═══════════════════════════════════════════════════════════════════════════
// RightMetricsPanel Implementation
// ═══════════════════════════════════════════════════════════════════════════

RightMetricsPanel::RightMetricsPanel() {
    RightPanelStyles::apply_right_panel_style();
}

RightMetricsPanel::~RightMetricsPanel() {
    // Cleanup if needed
}

void RightMetricsPanel::render(const turbo_snail::geometry::Mesh& mesh,
                              const turbo_snail::config::PrintConfig& config,
                              bool is_slicing_complete,
                              bool is_slicing_in_progress) {
    // Auto-update if enabled and needed
    if (auto_update_ && needs_update()) {
        calculate_metrics(mesh, config);
        mark_updated();
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Main panel container
    if (ImGui::BeginChild("RightMetricsPanel", ImVec2(panel_width_, 0), false,
                         ImGuiWindowFlags_AlwaysVerticalScrollbar)) {

        // Header section
        render_header();

        // Time estimation section
        render_time_section();
        ImGui::Spacing();

        // Material usage section
        render_material_section();
        ImGui::Spacing();

        // Quality indicators section
        render_quality_section();
        ImGui::Spacing();

        // Cost analysis section
        render_cost_section();
        ImGui::Spacing();

        // Status indicators
        render_status_indicators();
        ImGui::Spacing();

        // Action buttons
        render_action_buttons();

    }
    ImGui::EndChild();

    ImGui::PopStyleVar();
}

void RightMetricsPanel::calculate_metrics(const turbo_snail::geometry::Mesh& mesh,
                                         const turbo_snail::config::PrintConfig& config) {
    // Calculate all metrics
    metrics_.estimated_print_time = calculate_print_time(mesh, config);
    metrics_.estimated_slice_time = 0.5f; // Placeholder - would be calculated during slicing

    metrics_.estimated_filament_usage = calculate_material_usage(mesh, config);
    metrics_.estimated_weight = metrics_.estimated_filament_usage * 1.24f; // PLA density
    metrics_.estimated_length = metrics_.estimated_filament_usage * 0.001f / (3.14159f * 0.085f * 0.085f); // 1.75mm filament

    auto bounds = mesh.get_bounding_box();
    metrics_.total_height = bounds.size().z;
    metrics_.total_layers = static_cast<int>(bounds.size().z / config.layer_height);
    metrics_.layer_height = config.layer_height;

    metrics_.overall_quality_score = calculate_quality_score(mesh, config);
    metrics_.surface_quality_score = std::min(metrics_.overall_quality_score + 5.0f, 100.0f);
    metrics_.strength_score = std::min(metrics_.overall_quality_score - 2.0f, 100.0f);
    metrics_.accuracy_score = std::min(metrics_.overall_quality_score + 3.0f, 100.0f);

    float total_cost = calculate_cost_estimation(mesh, config);
    metrics_.material_cost = total_cost * 0.8f; // 80% material cost
    metrics_.electricity_cost = total_cost * 0.2f; // 20% electricity cost
    metrics_.total_cost = total_cost;

    metrics_.is_model_loaded = !mesh.triangles.empty();
    metrics_.is_slicing_complete = is_slicing_complete;
    metrics_.is_slicing_in_progress = is_slicing_in_progress;
    metrics_.calculated_at = std::chrono::system_clock::now();
}

void RightMetricsPanel::render_header() {
    ImGui::Text("📊 Print Metrics");
    ImGui::Separator();
    ImGui::Spacing();
}

void RightMetricsPanel::render_time_section() {
    if (ImGui::CollapsingHeader("⏱️ Time Estimation", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));

        // Print time card
        render_metric_card(
            "Print Time",
            format_time(metrics_.estimated_print_time),
            fmt::format("{:.1f} hours", metrics_.estimated_print_time / 60.0f),
            RightPanelStyles::get_primary_accent_color()
        );

        ImGui::SameLine();

        // Layers card
        render_metric_card(
            "Layers",
            fmt::format("{}", metrics_.total_layers),
            fmt::format("{:.2f} mm", metrics_.total_height),
            RightPanelStyles::get_secondary_accent_color()
        );

        ImGui::PopStyleVar();
    }
}

void RightMetricsPanel::render_material_section() {
    if (ImGui::CollapsingHeader("🧵 Material Usage", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));

        // Weight card
        render_metric_card(
            "Weight",
            format_weight(metrics_.estimated_weight),
            fmt::format("{:.1f} cm³", metrics_.estimated_filament_usage),
            RightPanelStyles::get_primary_accent_color()
        );

        ImGui::SameLine();

        // Length card
        render_metric_card(
            "Length",
            format_length(metrics_.estimated_length),
            fmt::format("1.75mm filament"),
            RightPanelStyles::get_secondary_accent_color()
        );

        ImGui::PopStyleVar();
    }
}

void RightMetricsPanel::render_quality_section() {
    if (ImGui::CollapsingHeader("⭐ Quality Analysis", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));

        // Overall quality gauge
        render_quality_gauge(metrics_.overall_quality_score, "Overall Quality");

        // Detailed scores
        if (ImGui::BeginTable("QualityScores", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Metric");
            ImGui::TableSetupColumn("Score");
            ImGui::TableSetupColumn("Status");
            ImGui::TableHeadersRow();

            // Surface quality
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("Surface");
            ImGui::TableNextColumn();
            ImGui::Text("%.0f%%", metrics_.surface_quality_score);
            ImGui::TableNextColumn();
            ImGui::TextColored(get_quality_color(metrics_.surface_quality_score),
                              metrics_.surface_quality_score >= 80.0f ? "Good" : "Fair");

            // Strength
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("Strength");
            ImGui::TableNextColumn();
            ImGui::Text("%.0f%%", metrics_.strength_score);
            ImGui::TableNextColumn();
            ImGui::TextColored(get_quality_color(metrics_.strength_score),
                              metrics_.strength_score >= 80.0f ? "Good" : "Fair");

            // Accuracy
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("Accuracy");
            ImGui::TableNextColumn();
            ImGui::Text("%.0f%%", metrics_.accuracy_score);
            ImGui::TableNextColumn();
            ImGui::TextColored(get_quality_color(metrics_.accuracy_score),
                              metrics_.accuracy_score >= 80.0f ? "Good" : "Fair");

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
    }
}

void RightMetricsPanel::render_cost_section() {
    if (ImGui::CollapsingHeader("💰 Cost Analysis", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));

        // Total cost card
        render_metric_card(
            "Total Cost",
            format_currency(metrics_.total_cost),
            fmt::format("${:.2f}/hour", metrics_.total_cost / (metrics_.estimated_print_time / 60.0f)),
            RightPanelStyles::get_primary_accent_color()
        );

        ImGui::SameLine();

        // Material cost card
        render_metric_card(
            "Material",
            format_currency(metrics_.material_cost),
            fmt::format("{:.1f}%", (metrics_.material_cost / metrics_.total_cost) * 100.0f),
            RightPanelStyles::get_secondary_accent_color()
        );

        ImGui::PopStyleVar();
    }
}

void RightMetricsPanel::render_status_indicators() {
    if (ImGui::CollapsingHeader("📡 Status", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Model status
        ImVec4 model_status_color = metrics_.is_model_loaded ?
                                   RightPanelStyles::get_success_color() :
                                   RightPanelStyles::get_warning_color();
        ImGui::TextColored(model_status_color, "%s Model: %s",
                          metrics_.is_model_loaded ? "✓" : "⚠",
                          metrics_.is_model_loaded ? "Loaded" : "Not loaded");

        // Slicing status
        ImVec4 slice_status_color = metrics_.is_slicing_complete ?
                                   RightPanelStyles::get_success_color() :
                                   metrics_.is_slicing_in_progress ?
                                   RightPanelStyles::get_warning_color() :
                                   RightPanelStyles::get_secondary_accent_color();

        const char* slice_status = metrics_.is_slicing_complete ? "Complete" :
                                 metrics_.is_slicing_in_progress ? "In progress" : "Not started";

        ImGui::TextColored(slice_status_color, "%s Slicing: %s",
                          metrics_.is_slicing_complete ? "✓" :
                          metrics_.is_slicing_in_progress ? "🔄" : "○",
                          slice_status);

        // Progress bar if slicing
        if (metrics_.is_slicing_in_progress) {
            ImGui::Spacing();
            render_progress_bar(0.5f, "Slicing progress"); // Placeholder progress
        }
    }
}

void RightMetricsPanel::render_action_buttons() {
    // Settings button
    if (ImGui::Button("⚙️ Settings")) {
        if (on_settings_requested_) {
            on_settings_requested_();
        }
    }

    ImGui::SameLine();

    // Export button (enabled when slicing is complete)
    ImGui::BeginDisabled(!metrics_.is_slicing_complete);
    if (ImGui::Button("📤 Export G-Code")) {
        if (on_export_requested_) {
            on_export_requested_();
        }
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    // Refresh button
    if (ImGui::Button("🔄 Refresh")) {
        // Force recalculation on next render
        last_update_ = std::chrono::steady_clock::now() - update_interval_;
    }
}

void RightMetricsPanel::render_metric_card(const std::string& title,
                                         const std::string& value,
                                         const std::string& subtitle,
                                         const ImVec4& accent_color) {
    ImVec2 card_size = ImVec2((panel_width_ - 32.0f) / 2.0f - 4.0f, 60.0f);

    ImGui::BeginChild(("Card_" + title).c_str(), card_size, true,
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    // Title with accent color
    ImGui::PushStyleColor(ImGuiCol_Text, accent_color);
    ImGui::Text("%s", title.c_str());
    ImGui::PopStyleColor();

    // Main value (larger)
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 2.0f));
    ImGui::SetWindowFontScale(1.2f);
    ImGui::Text("%s", value.c_str());
    ImGui::SetWindowFontScale(1.0f);

    // Subtitle (smaller, dimmed)
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::Text("%s", subtitle.c_str());
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    ImGui::EndChild();
}

void RightMetricsPanel::render_quality_gauge(float score, const std::string& label) {
    ImVec2 gauge_size = ImVec2(panel_width_ - 32.0f, 80.0f);

    ImGui::BeginChild(("QualityGauge_" + label).c_str(), gauge_size, false);

    // Label
    ImGui::Text("%s", label.c_str());

    // Gauge background
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImVec2(gauge_size.x - 20.0f, 20.0f);

    // Background arc
    draw_list->PathArcTo(canvas_pos + ImVec2(canvas_size.x / 2.0f, canvas_size.y / 2.0f + 10.0f),
                        canvas_size.x / 2.0f - 5.0f, 0.0f, 3.14159f, 32);
    draw_list->PathStroke(IM_COL32(60, 60, 60, 255), false, 8.0f);

    // Value arc
    float value_angle = (score / 100.0f) * 3.14159f;
    ImVec4 gauge_color = get_quality_color(score);
    draw_list->PathArcTo(canvas_pos + ImVec2(canvas_size.x / 2.0f, canvas_size.y / 2.0f + 10.0f),
                        canvas_size.x / 2.0f - 5.0f, 0.0f, value_angle, 32);
    draw_list->PathStroke(ImGui::ColorConvertFloat4ToU32(gauge_color), false, 8.0f);

    // Center text
    ImGui::SetCursorPosX(canvas_pos.x + canvas_size.x / 2.0f - 20.0f);
    ImGui::SetCursorPosY(canvas_pos.y + canvas_size.y / 2.0f - 5.0f);
    ImGui::Text("%.0f%%", score);

    ImGui::EndChild();
}

void RightMetricsPanel::render_progress_bar(float progress, const std::string& label) {
    ImGui::Text("%s", label.c_str());
    ImGui::ProgressBar(progress, ImVec2(panel_width_ - 32.0f, 20.0f), "");
}

float RightMetricsPanel::calculate_print_time(const turbo_snail::geometry::Mesh& mesh,
                                            const turbo_snail::config::PrintConfig& config) {
    auto bounds = mesh.get_bounding_box();
    auto size = bounds.size();

    int total_layers = static_cast<int>(size.z / config.layer_height);

    // Simplified time calculation based on layer count and print speed
    float base_time_per_layer = config.layer_height / config.print_speed * 60.0f; // minutes per layer
    float total_time = total_layers * base_time_per_layer;

    // Add overhead for travel moves, retractions, etc.
    total_time *= 1.2f; // 20% overhead

    return std::max(total_time, 1.0f); // Minimum 1 minute
}

float RightMetricsPanel::calculate_material_usage(const turbo_snail::geometry::Mesh& mesh,
                                                const turbo_snail::config::PrintConfig& config) {
    auto bounds = mesh.get_bounding_box();
    auto size = bounds.size();

    // Volume calculation
    float model_volume = size.x * size.y * size.z; // mm³
    float filament_volume = model_volume * config.infill_density; // cm³

    return std::max(filament_volume * 0.001f, 0.1f); // Minimum 0.1 cm³
}

float RightMetricsPanel::calculate_quality_score(const turbo_snail::geometry::Mesh& mesh,
                                                const turbo_snail::config::PrintConfig& config) {
    float score = 100.0f;

    // Layer height impact (smaller is better)
    score -= (config.layer_height - 0.1f) * 50.0f;

    // Print speed impact (slower is better for quality)
    score -= (config.print_speed - 50.0f) * 0.2f;

    // Infill density impact
    score += (config.infill_density - 0.2f) * 10.0f;

    // Temperature impact
    score -= std::abs(config.nozzle_temperature - 200.0f) * 0.1f;

    return std::max(0.0f, std::min(100.0f, score));
}

float RightMetricsPanel::calculate_cost_estimation(const turbo_snail::geometry::Mesh& mesh,
                                                 const turbo_snail::config::PrintConfig& config) {
    float material_cost = calculate_material_usage(mesh, config) * 0.025f; // $0.025 per cm³
    float electricity_cost = calculate_print_time(mesh, config) * 0.1f * 0.12f; // 100W * $0.12/kWh

    return material_cost + electricity_cost;
}

std::string RightMetricsPanel::format_time(float minutes) {
    if (minutes < 60.0f) {
        return fmt::format("%.0f min", minutes);
    } else {
        float hours = minutes / 60.0f;
        return fmt::format("%.1f h", hours);
    }
}

std::string RightMetricsPanel::format_weight(float grams) {
    if (grams < 1000.0f) {
        return fmt::format("%.0f g", grams);
    } else {
        return fmt::format("%.1f kg", grams / 1000.0f);
    }
}

std::string RightMetricsPanel::format_length(float meters) {
    if (meters < 1.0f) {
        return fmt::format("%.0f cm", meters * 100.0f);
    } else {
        return fmt::format("%.1f m", meters);
    }
}

std::string RightMetricsPanel::format_currency(float amount) {
    return fmt::format("${:.3f}", amount);
}

std::string RightMetricsPanel::format_percentage(float value) {
    return fmt::format("%.0f%%", value);
}

ImVec4 RightMetricsPanel::get_quality_color(float score) {
    if (score >= 90.0f) {
        return RightPanelStyles::get_success_color();
    } else if (score >= 75.0f) {
        return RightPanelStyles::get_warning_color();
    } else {
        return RightPanelStyles::get_error_color();
    }
}

ImVec4 RightMetricsPanel::get_status_color(bool is_good) {
    return is_good ? RightPanelStyles::get_success_color() : RightPanelStyles::get_error_color();
}

ImVec4 RightMetricsPanel::get_metric_card_color() {
    return ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
}

bool RightMetricsPanel::needs_update() const {
    auto now = std::chrono::steady_clock::now();
    return (now - last_update_) > update_interval_;
}

void RightMetricsPanel::mark_updated() {
    last_update_ = std::chrono::steady_clock::now();
}

// ═══════════════════════════════════════════════════════════════════════════
// RightMetricsUpdater Implementation
// ═══════════════════════════════════════════════════════════════════════════

RightMetricsUpdater::RightMetricsUpdater(RightMetricsPanel& panel) : panel_(panel) {}

RightMetricsUpdater::~RightMetricsUpdater() {
    stop();
}

void RightMetricsUpdater::start() {
    if (!running_) {
        running_ = true;
        update_thread_ = std::thread(&RightMetricsUpdater::update_loop, this);
    }
}

void RightMetricsUpdater::stop() {
    if (running_) {
        running_ = false;
        update_cv_.notify_all();
        if (update_thread_.joinable()) {
            update_thread_.join();
        }
    }
}

void RightMetricsUpdater::set_update_interval(std::chrono::milliseconds interval) {
    std::lock_guard<std::mutex> lock(update_mutex_);
    update_interval_ = interval;
}

void RightMetricsUpdater::force_update() {
    update_cv_.notify_all();
}

void RightMetricsUpdater::update_loop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(update_mutex_);
        if (update_cv_.wait_for(lock, update_interval_, [this]() { return !running_; })) {
            break;
        }

        // Update logic would go here
        // For now, we just maintain the thread
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// RightPanelStyles Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool RightPanelStyles::styles_initialized_ = false;

void RightPanelStyles::apply_right_panel_style() {
    if (!styles_initialized_) {
        initialize_styles();
        styles_initialized_ = true;
    }

    ImGuiStyle& style = ImGui::GetStyle();

    // Right panel specific colors
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
}

void RightPanelStyles::apply_metric_card_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.FramePadding = ImVec2(8.0f, 6.0f);
    style.FrameRounding = 4.0f;
    style.FrameBorderSize = 1.0f;
}

void RightPanelStyles::apply_quality_indicator_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
}

ImVec4 RightPanelStyles::get_primary_accent_color() {
    return ImVec4(0.3f, 0.7f, 0.9f, 1.0f); // Blue accent
}

ImVec4 RightPanelStyles::get_secondary_accent_color() {
    return ImVec4(0.6f, 0.6f, 0.9f, 1.0f); // Purple accent
}

ImVec4 RightPanelStyles::get_success_color() {
    return ImVec4(0.3f, 0.8f, 0.3f, 1.0f); // Green
}

ImVec4 RightPanelStyles::get_warning_color() {
    return ImVec4(0.9f, 0.7f, 0.2f, 1.0f); // Yellow/Orange
}

ImVec4 RightPanelStyles::get_error_color() {
    return ImVec4(0.9f, 0.3f, 0.3f, 1.0f); // Red
}

void RightPanelStyles::initialize_styles() {
    // Initialize custom styles here
}

} // namespace metrics
} // namespace gui
} // namespace turbo_snail