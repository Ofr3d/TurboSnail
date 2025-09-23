/**
 * @file advanced_metrics_panel.cpp
 * @brief Implementation of advanced metrics panel
 */

#include "advanced_metrics_panel.hpp"
#include <algorithm>
#include <numeric>
#include <fstream>
#include <nlohmann/json.hpp>
#include <fmt/format.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace metrics {

// ═══════════════════════════════════════════════════════════════════════════
// AdvancedMetricsPanel Implementation
// ═══════════════════════════════════════════════════════════════════════════

AdvancedMetricsPanel::AdvancedMetricsPanel() {
    MetricsStyles::apply_metrics_panel_style();
}

AdvancedMetricsPanel::~AdvancedMetricsPanel() {
    // Cleanup if needed
}

void AdvancedMetricsPanel::render(const turbo_snail::geometry::Mesh& mesh,
                                const turbo_snail::config::PrintConfig& config,
                                bool is_slicing_complete,
                                bool is_slicing_in_progress) {
    // Auto-refresh if enabled
    if (auto_refresh_ &&
        std::chrono::steady_clock::now() - last_refresh_ > refresh_interval_) {
        refresh_metrics();
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Header
    render_header();

    // Summary cards
    render_summary_cards();

    // Charts section
    if (show_advanced_metrics_) {
        render_charts_section();
    }

    // Layer analysis section
    if (is_slicing_complete && !layer_analysis_.empty()) {
        if (ImGui::CollapsingHeader("Layer Analysis", ImGuiTreeNodeFlags_DefaultOpen)) {
            render_layer_analysis_section();
        }
    }

    // Optimization recommendations
    if (is_slicing_complete && !recommendations_.empty()) {
        if (ImGui::CollapsingHeader("Optimization Recommendations", ImGuiTreeNodeFlags_DefaultOpen)) {
            render_optimization_section();
        }
    }

    // Cost analysis
    if (is_slicing_complete) {
        if (ImGui::CollapsingHeader("Cost Analysis", ImGuiTreeNodeFlags_DefaultOpen)) {
            render_cost_analysis_section();
        }
    }

    // Quality indicators
    if (is_slicing_complete) {
        if (ImGui::CollapsingHeader("Quality Indicators", ImGuiTreeNodeFlags_DefaultOpen)) {
            render_quality_indicators();
        }
    }

    // Export section
    if (is_slicing_complete) {
        render_export_section();
    }

    ImGui::PopStyleVar();
}

void AdvancedMetricsPanel::calculate_metrics(const turbo_snail::geometry::Mesh& mesh,
                                            const turbo_snail::config::PrintConfig& config) {
    auto bounds = mesh.get_bounding_box();
    auto size = bounds.size();

    // Basic metrics
    metrics_.total_height = size.z;
    metrics_.total_layers = static_cast<int>(size.z / config.layer_height);
    metrics_.estimated_filament_usage = (size.x * size.y * size.z) * config.infill_density * 0.001f; // cm³
    metrics_.estimated_weight = metrics_.estimated_filament_usage * 1.24f; // PLA density g/cm³

    // Time estimation (simplified)
    float layer_time = config.layer_height / config.print_speed * 60.0f; // minutes per layer
    metrics_.estimated_print_time = metrics_.total_layers * layer_time;
    metrics_.avg_layer_time = layer_time;
    metrics_.max_layer_time = layer_time * 1.5f; // Some layers take longer
    metrics_.min_layer_time = layer_time * 0.5f; // Some layers are faster

    // Distance estimations
    float model_surface_area = 2.0f * (size.x * size.y + size.x * size.z + size.y * size.z);
    metrics_.total_print_distance = model_surface_area * config.infill_density / config.line_width;
    metrics_.total_travel_distance = metrics_.total_print_distance * 0.3f; // 30% travel

    // Material efficiency
    metrics_.material_efficiency = config.infill_density;
    metrics_.infill_ratio = config.infill_density;
    metrics_.support_material_ratio = config.enable_support ? 0.15f : 0.0f;
    metrics_.waste_ratio = 0.05f; // 5% waste estimate

    // Quality scores
    metrics_.surface_quality_score = calculate_surface_quality_score(config);
    metrics_.strength_score = calculate_strength_score(config);
    metrics_.accuracy_score = 95.0f - (config.layer_height * 50.0f); // Smaller layers = better accuracy
    metrics_.overall_quality_score = (metrics_.surface_quality_score + metrics_.strength_score + metrics_.accuracy_score) / 3.0f;

    // Cost analysis
    metrics_.material_cost = metrics_.estimated_weight * 0.025f; // $0.025 per gram PLA
    metrics_.electricity_cost = metrics_.estimated_print_time * 0.1f * 0.12f; // 100W * $0.12/kWh
    metrics_.total_cost = metrics_.material_cost + metrics_.electricity_cost;
    metrics_.cost_per_hour = metrics_.total_cost / (metrics_.estimated_print_time / 60.0f);

    metrics_.calculated_at = std::chrono::system_clock::now();
}

void AdvancedMetricsPanel::analyze_layers(const turbo_snail::geometry::Mesh& mesh,
                                         const turbo_snail::config::PrintConfig& config) {
    layer_analysis_.clear();
    auto bounds = mesh.get_bounding_box();
    int total_layers = static_cast<int>(bounds.size().z / config.layer_height);

    // Generate simplified layer analysis
    for (int i = 0; i < std::min(total_layers, 50); ++i) { // Limit to 50 layers for performance
        LayerAnalysis layer;
        layer.layer_number = i;
        layer.layer_height = config.layer_height;
        layer.print_time = config.layer_height / config.print_speed * 60.0f;
        layer.filament_used = (bounds.size().x * bounds.size().y * config.layer_height) * config.infill_density * 0.001f;
        layer.surface_area = bounds.size().x * bounds.size().y;
        layer.complexity_score = calculate_complexity_score(mesh) * (1.0f - static_cast<float>(i) / total_layers);

        // Time breakdown
        layer.time_breakdown.perimeter_time = layer.print_time * 0.4f;
        layer.time_breakdown.infill_time = layer.print_time * 0.4f;
        layer.time_breakdown.support_time = config.enable_support ? layer.print_time * 0.15f : 0.0f;
        layer.time_breakdown.travel_time = layer.print_time * 0.05f;

        // Geometry breakdown
        layer.geometry_breakdown.perimeter_length = 2.0f * (bounds.size().x + bounds.size().y);
        layer.geometry_breakdown.infill_area = bounds.size().x * bounds.size().y * config.infill_density;
        layer.geometry_breakdown.support_area = config.enable_support ? bounds.size().x * bounds.size().y * 0.15f : 0.0f;

        layer_analysis_.push_back(layer);
    }

    update_charts();
}

void AdvancedMetricsPanel::analyze_optimizations(const turbo_snail::geometry::Mesh& mesh,
                                                 const turbo_snail::config::PrintConfig& config) {
    recommendations_.clear();
    generate_optimization_recommendations(mesh, config);
}

void AdvancedMetricsPanel::render_header() {
    ImGui::Text("📊 Advanced Print Metrics");
    ImGui::Separator();

    // Refresh controls
    ImGui::SameLine();
    if (ImGui::Button("🔄 Refresh")) {
        refresh_metrics();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto-refresh", &auto_refresh_);

    ImGui::SameLine();
    ImGui::Checkbox("Show Advanced", &show_advanced_metrics_);

    ImGui::Spacing();
}

void AdvancedMetricsPanel::render_summary_cards() {
    // 4-column grid for summary cards
    ImGui::Columns(4, false);

    // Time card
    ImGui::BeginChild("TimeCard", ImVec2(0, 80), true);
    ImGui::Text("⏱️ Print Time");
    ImGui::Text("%s", format_time(metrics_.estimated_print_time).c_str());
    ImGui::Text("%.1f hours", metrics_.estimated_print_time / 60.0f);
    ImGui::EndChild();
    ImGui::NextColumn();

    // Material card
    ImGui::BeginChild("MaterialCard", ImVec2(0, 80), true);
    ImGui::Text("🧵 Material");
    ImGui::Text("%.2f cm³", metrics_.estimated_filament_usage);
    ImGui::Text("%.1f g", metrics_.estimated_weight);
    ImGui::EndChild();
    ImGui::NextColumn();

    // Cost card
    ImGui::BeginChild("CostCard", ImVec2(0, 80), true);
    ImGui::Text("💰 Cost");
    ImGui::Text("$%.3f total", metrics_.total_cost);
    ImGui::Text("$%.2f/hour", metrics_.cost_per_hour);
    ImGui::EndChild();
    ImGui::NextColumn();

    // Quality card
    ImGui::BeginChild("QualityCard", ImVec2(0, 80), true);
    ImGui::Text("⭐ Quality");
    ImGui::Text("%.0f%% score", metrics_.overall_quality_score);
    ImGui::Text("%d layers", metrics_.total_layers);
    ImGui::EndChild();
    ImGui::NextColumn();

    ImGui::Columns(1);
    ImGui::Spacing();
}

void AdvancedMetricsPanel::render_charts_section() {
    if (ImGui::CollapsingHeader("Performance Charts", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Layer time chart
        if (show_layer_time_chart_ && !layer_analysis_.empty()) {
            auto chart_data = prepare_layer_time_chart();
            render_line_chart(chart_data, ImVec2(ImGui::GetContentRegionAvail().x, 150));
            ImGui::Spacing();
        }

        // Filament usage chart
        if (show_filament_usage_chart_ && !layer_analysis_.empty()) {
            auto chart_data = prepare_filament_usage_chart();
            render_bar_chart(chart_data, ImVec2(ImGui::GetContentRegionAvail().x, 150));
            ImGui::Spacing();
        }

        // Quality indicators
        if (show_quality_chart_) {
            auto chart_data = prepare_quality_chart();
            render_bar_chart(chart_data, ImVec2(ImGui::GetContentRegionAvail().x, 120));
            ImGui::Spacing();
        }
    }
}

void AdvancedMetricsPanel::render_layer_analysis_section() {
    ImGui::Text("Layer-by-layer analysis:");

    if (ImGui::BeginTable("LayerAnalysis", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Layer");
        ImGui::TableSetupColumn("Height");
        ImGui::TableSetupColumn("Time");
        ImGui::TableSetupColumn("Filament");
        ImGui::TableSetupColumn("Complexity");
        ImGui::TableSetupColumn("Score");
        ImGui::TableHeadersRow();

        for (const auto& layer : layer_analysis_) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%d", layer.layer_number);
            ImGui::TableNextColumn();
            ImGui::Text("%.2f mm", layer.layer_height);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f min", layer.print_time);
            ImGui::TableNextColumn();
            ImGui::Text("%.2f cm³", layer.filament_used);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", layer.complexity_score);
            ImGui::TableNextColumn();
            ImGui::Text("%.0f%%", layer.complexity_score * 100.0f);
        }

        ImGui::EndTable();
    }
}

void AdvancedMetricsPanel::render_optimization_section() {
    ImGui::Text("Recommendations to improve your print:");

    for (const auto& rec : recommendations_) {
        ImGui::PushStyleColor(ImGuiCol_Text, get_priority_color(rec.priority));

        if (ImGui::TreeNode(rec.title.c_str())) {
            ImGui::Text("%s", rec.description.c_str());

            if (rec.potential_time_saving > 0) {
                ImGui::Text("⏱️ Time saving: %s", format_time(rec.potential_time_saving).c_str());
            }

            if (rec.potential_material_saving > 0) {
                ImGui::Text("🧵 Material saving: %.2f cm³", rec.potential_material_saving);
            }

            if (rec.potential_cost_saving > 0) {
                ImGui::Text("💰 Cost saving: $%.3f", rec.potential_cost_saving);
            }

            if (!rec.suggested_changes.empty()) {
                ImGui::Text("Suggested changes:");
                for (const auto& change : rec.suggested_changes) {
                    ImGui::BulletText("%s: %s → %s (%s)",
                                     change.setting_name.c_str(),
                                     change.current_value.c_str(),
                                     change.suggested_value.c_str(),
                                     change.reason.c_str());
                }
            }

            if (ImGui::Button("Apply Recommendation")) {
                if (on_recommendation_accepted_) {
                    on_recommendation_accepted_(rec);
                }
            }

            ImGui::TreePop();
        }

        ImGui::PopStyleColor();
    }
}

void AdvancedMetricsPanel::render_cost_analysis_section() {
    auto cost_data = prepare_cost_breakdown_data();

    ImGui::Columns(2, false);

    // Cost breakdown pie chart
    ImGui::BeginChild("CostBreakdownChart", ImVec2(0, 200), false);
    render_pie_chart(cost_data, ImVec2(180, 180));
    ImGui::EndChild();
    ImGui::NextColumn();

    // Cost details
    ImGui::BeginChild("CostDetails", ImVec2(0, 200), true);
    ImGui::Text("💰 Cost Breakdown");
    ImGui::Separator();
    ImGui::Text("Material: $%.3f (%.1f%%)", metrics_.material_cost,
                (metrics_.material_cost / metrics_.total_cost) * 100.0f);
    ImGui::Text("Electricity: $%.3f (%.1f%%)", metrics_.electricity_cost,
                (metrics_.electricity_cost / metrics_.total_cost) * 100.0f);
    ImGui::Separator();
    ImGui::Text("Total: $%.3f", metrics_.total_cost);
    ImGui::Text("Per hour: $%.2f", metrics_.cost_per_hour);
    ImGui::EndChild();

    ImGui::Columns(1);
}

void AdvancedMetricsPanel::render_quality_indicators() {
    ImGui::Columns(4, false);

    // Surface quality
    ImGui::BeginChild("SurfaceQuality", ImVec2(0, 100), true);
    ImGui::Text("🌊 Surface Quality");
    render_gauge_chart(metrics_.surface_quality_score, 100.0f, "Score", ImVec2(80, 60));
    ImGui::EndChild();
    ImGui::NextColumn();

    // Strength
    ImGui::BeginChild("Strength", ImVec2(0, 100), true);
    ImGui::Text("💪 Strength");
    render_gauge_chart(metrics_.strength_score, 100.0f, "Score", ImVec2(80, 60));
    ImGui::EndChild();
    ImGui::NextColumn();

    // Accuracy
    ImGui::BeginChild("Accuracy", ImVec2(0, 100), true);
    ImGui::Text("🎯 Accuracy");
    render_gauge_chart(metrics_.accuracy_score, 100.0f, "Score", ImVec2(80, 60));
    ImGui::EndChild();
    ImGui::NextColumn();

    // Overall quality
    ImGui::BeginChild("OverallQuality", ImVec2(0, 100), true);
    ImGui::Text("⭐ Overall");
    render_gauge_chart(metrics_.overall_quality_score, 100.0f, "Score", ImVec2(80, 60));
    ImGui::EndChild();

    ImGui::Columns(1);
}

void AdvancedMetricsPanel::render_export_section() {
    ImGui::Text("📤 Export Metrics");
    ImGui::SameLine();
    if (ImGui::Button("Export JSON")) {
        if (on_export_metrics_) {
            on_export_metrics_();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Export Report")) {
        if (on_export_metrics_) {
            on_export_metrics_();
        }
    }
}

void AdvancedMetricsPanel::render_line_chart(const ChartData& data, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

    // Chart background
    draw_list->AddRectFilled(canvas_pos, canvas_pos + size, IM_COL32(40, 40, 40, 255));
    draw_list->AddRect(canvas_pos, canvas_pos + size, IM_COL32(100, 100, 100, 255));

    // Draw grid lines
    if (data.show_grid && !data.x_values.empty()) {
        for (int i = 0; i <= 5; ++i) {
            float y = canvas_pos.y + (size.y * i / 5.0f);
            draw_list->AddLine(ImVec2(canvas_pos.x, y), ImVec2(canvas_pos.x + size.x, y), IM_COL32(60, 60, 60, 255));
        }
    }

    // Draw data line
    if (!data.x_values.empty() && data.y_values.size() == data.x_values.size()) {
        float x_min = *std::min_element(data.x_values.begin(), data.x_values.end());
        float x_max = *std::max_element(data.x_values.begin(), data.x_values.end());
        float y_min = *std::min_element(data.y_values.begin(), data.y_values.end());
        float y_max = *std::max_element(data.y_values.begin(), data.y_values.end());

        std::vector<ImVec2> points;
        for (size_t i = 0; i < data.x_values.size(); ++i) {
            float x = canvas_pos.x + ((data.x_values[i] - x_min) / (x_max - x_min)) * size.x;
            float y = canvas_pos.y + size.y - ((data.y_values[i] - y_min) / (y_max - y_min)) * size.y;
            points.push_back(ImVec2(x, y));
        }

        // Draw line
        for (size_t i = 1; i < points.size(); ++i) {
            draw_list->AddLine(points[i-1], points[i],
                             ImGui::ColorConvertFloat4ToU32(data.color),
                             data.line_thickness);
        }

        // Draw points
        if (data.show_points) {
            for (const auto& point : points) {
                draw_list->AddCircleFilled(point, 3.0f, ImGui::ColorConvertFloat4ToU32(data.color));
            }
        }
    }

    ImGui::Dummy(size);
}

void AdvancedMetricsPanel::render_bar_chart(const ChartData& data, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

    // Chart background
    draw_list->AddRectFilled(canvas_pos, canvas_pos + size, IM_COL32(40, 40, 40, 255));
    draw_list->AddRect(canvas_pos, canvas_pos + size, IM_COL32(100, 100, 100, 255));

    // Draw bars
    if (!data.y_values.empty()) {
        float bar_width = size.x / data.y_values.size();
        float y_max = *std::max_element(data.y_values.begin(), data.y_values.end());

        for (size_t i = 0; i < data.y_values.size(); ++i) {
            float bar_height = (data.y_values[i] / y_max) * size.y;
            ImVec2 bar_min(canvas_pos.x + i * bar_width, canvas_pos.y + size.y - bar_height);
            ImVec2 bar_max(canvas_pos.x + (i + 1) * bar_width - 2, canvas_pos.y + size.y);

            draw_list->AddRectFilled(bar_min, bar_max, ImGui::ColorConvertFloat4ToU32(data.color));
        }
    }

    ImGui::Dummy(size);
}

void AdvancedMetricsPanel::render_pie_chart(const std::vector<std::pair<std::string, float>>& data, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos() + ImVec2(size.x / 2.0f, size.y / 2.0f);
    float radius = std::min(size.x, size.y) / 2.0f - 10.0f;

    float total = 0.0f;
    for (const auto& [label, value] : data) {
        total += value;
    }

    float current_angle = 0.0f;
    ImVec4 colors[] = {
        ImVec4(0.8f, 0.2f, 0.2f, 1.0f),
        ImVec4(0.2f, 0.8f, 0.2f, 1.0f),
        ImVec4(0.2f, 0.2f, 0.8f, 1.0f),
        ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
        ImVec4(0.8f, 0.2f, 0.8f, 1.0f)
    };

    int color_index = 0;
    for (const auto& [label, value] : data) {
        float angle = (value / total) * 2.0f * 3.14159f;

        draw_list->PathArcTo(center, radius, current_angle, current_angle + angle, 32);
        draw_list->PathFillConvex(ImGui::ColorConvertFloat4ToU32(colors[color_index % 5]));

        current_angle += angle;
        color_index++;
    }

    ImGui::Dummy(size);
}

void AdvancedMetricsPanel::render_gauge_chart(float value, float max, const std::string& label, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos() + ImVec2(size.x / 2.0f, size.y / 2.0f);
    float radius = std::min(size.x, size.y) / 2.0f - 5.0f;

    // Background arc
    draw_list->PathArcTo(center, radius, 0.0f, 3.14159f, 32);
    draw_list->PathStroke(IM_COL32(60, 60, 60, 255), false, 8.0f);

    // Value arc
    float value_angle = (value / max) * 3.14159f;
    ImVec4 gauge_color = MetricsStyles::get_quality_color(value / max * 100.0f);
    draw_list->PathArcTo(center, radius, 0.0f, value_angle, 32);
    draw_list->PathStroke(ImGui::ColorConvertFloat4ToU32(gauge_color), false, 8.0f);

    ImGui::Dummy(size);
}

void AdvancedMetricsPanel::update_charts() {
    charts_.clear();

    if (!layer_analysis_.empty()) {
        charts_.push_back(prepare_layer_time_chart());
        charts_.push_back(prepare_filament_usage_chart());
    }

    charts_.push_back(prepare_quality_chart());
}

void AdvancedMetricsPanel::refresh_metrics() {
    last_refresh_ = std::chrono::steady_clock::now();
    // Metrics will be recalculated on next render
}

std::string AdvancedMetricsPanel::format_time(float minutes) {
    if (minutes < 60.0f) {
        return fmt::format("%.0f min", minutes);
    } else {
        float hours = minutes / 60.0f;
        return fmt::format("%.1f hours", hours);
    }
}

std::string AdvancedMetricsPanel::format_currency(float amount) {
    return fmt::format("${:.3f}", amount);
}

std::string AdvancedMetricsPanel::format_percentage(float value) {
    return fmt::format("%.1f%%", value);
}

ImVec4 AdvancedMetricsPanel::get_priority_color(OptimizationRecommendation::Priority priority) {
    switch (priority) {
        case OptimizationRecommendation::Priority::CRITICAL:
            return ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
        case OptimizationRecommendation::Priority::HIGH:
            return ImVec4(1.0f, 0.6f, 0.2f, 1.0f);
        case OptimizationRecommendation::Priority::MEDIUM:
            return ImVec4(1.0f, 1.0f, 0.2f, 1.0f);
        case OptimizationRecommendation::Priority::LOW:
            return ImVec4(0.6f, 1.0f, 0.6f, 1.0f);
        default:
            return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

float AdvancedMetricsPanel::calculate_complexity_score(const turbo_snail::geometry::Mesh& mesh) {
    // Simple complexity calculation based on triangle count
    float triangle_score = std::min(mesh.triangles.size() / 10000.0f, 1.0f);
    return triangle_score * 100.0f;
}

float AdvancedMetricsPanel::calculate_surface_quality_score(const turbo_snail::config::PrintConfig& config) {
    float score = 100.0f;

    // Layer height impact
    score -= (config.layer_height - 0.1f) * 50.0f;

    // Speed impact
    score -= (config.print_speed - 50.0f) * 0.2f;

    // Temperature impact
    score -= std::abs(config.nozzle_temperature - 210.0f) * 0.1f;

    return std::max(0.0f, std::min(100.0f, score));
}

float AdvancedMetricsPanel::calculate_strength_score(const turbo_snail::config::PrintConfig& config) {
    float score = 100.0f;

    // Infill impact
    score += (config.infill_density - 0.15f) * 100.0f;

    // Perimeter count impact
    score += (config.perimeter_count - 2) * 5.0f;

    // Layer height impact
    score -= (config.layer_height - 0.2f) * 20.0f;

    return std::max(0.0f, std::min(100.0f, score));
}

void AdvancedMetricsPanel::generate_optimization_recommendations(const turbo_snail::geometry::Mesh& mesh,
                                                               const turbo_snail::config::PrintConfig& config) {
    // Speed optimization
    if (config.print_speed > 80.0f) {
        OptimizationRecommendation rec;
        rec.category = "Speed";
        rec.title = "Reduce print speed for better quality";
        rec.description = "High print speeds can reduce quality. Consider reducing to 60-70 mm/s for better results.";
        rec.priority = OptimizationRecommendation::Priority::MEDIUM;
        rec.potential_time_saving = 0.0f; // Actually increases time
        rec.potential_material_saving = 0.0f;
        rec.potential_cost_saving = 0.0f;

        OptimizationRecommendation::SettingChange change;
        change.setting_name = "print_speed";
        change.current_value = fmt::format("{:.0f}", config.print_speed);
        change.suggested_value = "60";
        change.reason = "Better surface quality";
        rec.suggested_changes.push_back(change);

        recommendations_.push_back(rec);
    }

    // Infill optimization
    if (config.infill_density > 0.3f) {
        OptimizationRecommendation rec;
        rec.category = "Material";
        rec.title = "Reduce infill density for faster prints";
        rec.description = "High infill density increases print time significantly. Consider 15-25% for most applications.";
        rec.priority = OptimizationRecommendation::Priority::MEDIUM;
        rec.potential_time_saving = config.estimated_print_time * 0.3f;
        rec.potential_material_saving = config.estimated_filament_usage * 0.3f;
        rec.potential_cost_saving = rec.potential_material_saving * 0.025f;

        OptimizationRecommendation::SettingChange change;
        change.setting_name = "infill_density";
        change.current_value = fmt::format("{:.0f}%", config.infill_density * 100.0f);
        change.suggested_value = "20%";
        change.reason = "Good balance of strength and speed";
        rec.suggested_changes.push_back(change);

        recommendations_.push_back(rec);
    }

    // Layer height optimization
    if (config.layer_height < 0.15f) {
        OptimizationRecommendation rec;
        rec.category = "Speed";
        rec.title = "Increase layer height for faster prints";
        rec.description = "Very fine layer heights significantly increase print time. Consider 0.2mm for most applications.";
        rec.priority = OptimizationRecommendation::Priority::LOW;
        rec.potential_time_saving = config.estimated_print_time * 0.25f;
        rec.potential_material_saving = 0.0f;
        rec.potential_cost_saving = rec.potential_time_saving * 0.02f;

        OptimizationRecommendation::SettingChange change;
        change.setting_name = "layer_height";
        change.current_value = fmt::format("{:.2f}", config.layer_height);
        change.suggested_value = "0.20";
        change.reason = "Faster printing with good quality";
        rec.suggested_changes.push_back(change);

        recommendations_.push_back(rec);
    }
}

ChartData AdvancedMetricsPanel::prepare_layer_time_chart() {
    ChartData data;
    data.title = "Layer Time Analysis";
    data.x_label = "Layer";
    data.y_label = "Time (min)";
    data.color = ImVec4(0.2f, 0.8f, 0.8f, 1.0f);

    for (const auto& layer : layer_analysis_) {
        data.x_values.push_back(static_cast<float>(layer.layer_number));
        data.y_values.push_back(layer.print_time);
    }

    return data;
}

ChartData AdvancedMetricsPanel::prepare_filament_usage_chart() {
    ChartData data;
    data.title = "Filament Usage per Layer";
    data.x_label = "Layer";
    data.y_label = "Filament (cm³)";
    data.color = ImVec4(0.8f, 0.4f, 0.2f, 1.0f);

    for (const auto& layer : layer_analysis_) {
        data.x_values.push_back(static_cast<float>(layer.layer_number));
        data.y_values.push_back(layer.filament_used);
    }

    return data;
}

ChartData AdvancedMetricsPanel::prepare_quality_chart() {
    ChartData data;
    data.title = "Quality Indicators";
    data.x_label = "Metric";
    data.y_label = "Score (%)";
    data.color = ImVec4(0.4f, 0.8f, 0.4f, 1.0f);

    data.x_values = {0.0f, 1.0f, 2.0f, 3.0f};
    data.y_values = {
        metrics_.surface_quality_score,
        metrics_.strength_score,
        metrics_.accuracy_score,
        metrics_.overall_quality_score
    };

    return data;
}

std::vector<std::pair<std::string, float>> AdvancedMetricsPanel::prepare_cost_breakdown_data() {
    return {
        {"Material", metrics_.material_cost},
        {"Electricity", metrics_.electricity_cost}
    };
}

// ═══════════════════════════════════════════════════════════════════════════
// MetricsExporter Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool MetricsExporter::export_to_json(const PrintMetrics& metrics,
                                   const std::vector<LayerAnalysis>& layer_analysis,
                                   const std::vector<OptimizationRecommendation>& recommendations,
                                   const std::string& filepath) {
    try {
        json j;

        // Basic metrics
        j["print_time"] = metrics.estimated_print_time;
        j["filament_usage"] = metrics.estimated_filament_usage;
        j["weight"] = metrics.estimated_weight;
        j["total_layers"] = metrics.total_layers;
        j["total_height"] = metrics.total_height;

        // Quality metrics
        j["quality"]["surface"] = metrics.surface_quality_score;
        j["quality"]["strength"] = metrics.strength_score;
        j["quality"]["accuracy"] = metrics.accuracy_score;
        j["quality"]["overall"] = metrics.overall_quality_score;

        // Cost metrics
        j["cost"]["material"] = metrics.material_cost;
        j["cost"]["electricity"] = metrics.electricity_cost;
        j["cost"]["total"] = metrics.total_cost;
        j["cost"]["per_hour"] = metrics.cost_per_hour;

        // Layer analysis
        j["layers"] = json::array();
        for (const auto& layer : layer_analysis) {
            j["layers"].push_back({
                {"number", layer.layer_number},
                {"time", layer.print_time},
                {"filament", layer.filament_used},
                {"complexity", layer.complexity_score}
            });
        }

        // Recommendations
        j["recommendations"] = json::array();
        for (const auto& rec : recommendations) {
            j["recommendations"].push_back({
                {"title", rec.title},
                {"description", rec.description},
                {"priority", static_cast<int>(rec.priority)},
                {"time_saving", rec.potential_time_saving},
                {"material_saving", rec.potential_material_saving},
                {"cost_saving", rec.potential_cost_saving}
            });
        }

        std::ofstream file(filepath);
        file << j.dump(2);
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool MetricsExporter::export_to_csv(const std::vector<LayerAnalysis>& layer_analysis,
                                   const std::string& filepath) {
    try {
        std::ofstream file(filepath);
        file << "Layer,Time,Filament,Complexity\n";

        for (const auto& layer : layer_analysis) {
            file << layer.layer_number << ","
                 << layer.print_time << ","
                 << layer.filament_used << ","
                 << layer.complexity_score << "\n";
        }

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool MetricsExporter::export_summary_report(const PrintMetrics& metrics,
                                            const std::vector<OptimizationRecommendation>& recommendations,
                                            const std::string& filepath) {
    try {
        std::ofstream file(filepath);
        file << "TurboSnail Print Analysis Report\n";
        file << "================================\n\n";

        file << "Print Summary:\n";
        file << "  Estimated Time: " << metrics.estimated_print_time << " minutes\n";
        file << "  Filament Usage: " << metrics.estimated_filament_usage << " cm³\n";
        file << "  Estimated Weight: " << metrics.estimated_weight << " g\n";
        file << "  Total Layers: " << metrics.total_layers << "\n\n";

        file << "Quality Analysis:\n";
        file << "  Surface Quality: " << metrics.surface_quality_score << "%\n";
        file << "  Strength Score: " << metrics.strength_score << "%\n";
        file << "  Accuracy Score: " << metrics.accuracy_score << "%\n";
        file << "  Overall Quality: " << metrics.overall_quality_score << "%\n\n";

        file << "Cost Analysis:\n";
        file << "  Material Cost: $" << metrics.material_cost << "\n";
        file << "  Electricity Cost: $" << metrics.electricity_cost << "\n";
        file << "  Total Cost: $" << metrics.total_cost << "\n";
        file << "  Cost per Hour: $" << metrics.cost_per_hour << "\n\n";

        if (!recommendations.empty()) {
            file << "Optimization Recommendations:\n";
            for (const auto& rec : recommendations) {
                file << "  - " << rec.title << "\n";
                file << "    " << rec.description << "\n";
            }
        }

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// MetricsUpdater Implementation
// ═══════════════════════════════════════════════════════════════════════════

MetricsUpdater::MetricsUpdater(AdvancedMetricsPanel& panel) : panel_(panel) {}

MetricsUpdater::~MetricsUpdater() {
    stop();
}

void MetricsUpdater::start() {
    if (!running_) {
        running_ = true;
        update_thread_ = std::thread(&MetricsUpdater::update_loop, this);
    }
}

void MetricsUpdater::stop() {
    if (running_) {
        running_ = false;
        update_cv_.notify_all();
        if (update_thread_.joinable()) {
            update_thread_.join();
        }
    }
}

void MetricsUpdater::set_update_interval(std::chrono::milliseconds interval) {
    std::lock_guard<std::mutex> lock(update_mutex_);
    update_interval_ = interval;
}

void MetricsUpdater::force_update() {
    update_cv_.notify_all();
}

void MetricsUpdater::update_loop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(update_mutex_);
        if (update_cv_.wait_for(lock, update_interval_, [this]() { return !running_; })) {
            break;
        }

        // Update metrics (in a real implementation, this would trigger recalculation)
        // For now, we'll just mark that an update is needed
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// MetricsStyles Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool MetricsStyles::styles_initialized_ = false;

void MetricsStyles::apply_chart_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Chart-specific styling
    style.Colors[ImGuiCol_PlotLines] = ImVec4(0.4f, 0.8f, 0.4f, 1.0f);
    style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.6f, 1.0f, 0.6f, 1.0f);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.4f, 0.8f, 0.4f, 1.0f);
    style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.6f, 1.0f, 0.6f, 1.0f);
}

void MetricsStyles::apply_metrics_panel_style() {
    if (!styles_initialized_) {
        initialize_styles();
        styles_initialized_ = true;
    }

    ImGuiStyle& style = ImGui::GetStyle();

    // Metrics panel specific colors
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_TableRowBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    style.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
}

void MetricsStyles::apply_quality_indicator_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Quality indicator colors
    style.Colors[ImGuiCol_Header] = ImVec4(0.2f, 0.6f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.3f, 0.7f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.4f, 0.8f, 0.4f, 1.0f);
}

ImVec4 MetricsStyles::get_quality_color(float score) {
    if (score >= 90.0f) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f); // Green
    } else if (score >= 75.0f) {
        return ImVec4(0.8f, 0.8f, 0.2f, 1.0f); // Yellow
    } else if (score >= 60.0f) {
        return ImVec4(0.8f, 0.6f, 0.2f, 1.0f); // Orange
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f); // Red
    }
}

ImVec4 MetricsStyles::get_efficiency_color(float efficiency) {
    if (efficiency >= 0.8f) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else if (efficiency >= 0.6f) {
        return ImVec4(0.8f, 0.8f, 0.2f, 1.0f);
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    }
}

ImVec4 MetricsStyles::get_cost_color(float cost_ratio) {
    if (cost_ratio <= 0.5f) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else if (cost_ratio <= 0.8f) {
        return ImVec4(0.8f, 0.8f, 0.2f, 1.0f);
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    }
}

void MetricsStyles::initialize_styles() {
    // Initialize any custom styles here
}

} // namespace metrics
} // namespace gui
} // namespace turbo_snail