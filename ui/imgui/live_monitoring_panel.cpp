#include "live_monitoring_panel.hpp"
#include "../application/application_manager.hpp"
#include "../../utils/logging.hpp"

#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace turbo_snail::ui {

// Singleton instance
LiveMonitoringPanel& LiveMonitoringPanel::instance() {
    static LiveMonitoringPanel instance;
    return instance;
}

// Initialize the monitoring panel
void LiveMonitoringPanel::initialize(const MonitoringPanelConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Load saved configuration
    load_configuration();

    // Set up monitoring callbacks
    auto& monitoring = monitoring::LiveMonitoringSystem::instance();
    monitoring.set_temperature_update_callback([this](const std::string& printer_id, const monitoring::TemperatureData& data) {
        std::lock_guard<std::mutex> lock(config_mutex_);
        current_temperatures_[printer_id] = data;
    });

    monitoring.set_progress_update_callback([this](const std::string& printer_id, const monitoring::PrintProgress& progress) {
        std::lock_guard<std::mutex> lock(config_mutex_);
        current_progress_[printer_id] = progress;
    });

    monitoring.set_metrics_update_callback([this](const std::string& printer_id, const monitoring::PrinterMetrics& metrics) {
        std::lock_guard<std::mutex> lock(config_mutex_);
        current_metrics_[printer_id] = metrics;
    });

    monitoring.set_alert_callback([this](const std::string& printer_id, const monitoring::Alert& alert) {
        std::lock_guard<std::mutex> lock(config_mutex_);
        active_alerts_[printer_id].push_back(alert);

        // Keep only recent alerts
        if (active_alerts_[printer_id].size() > 10) {
            active_alerts_[printer_id].erase(active_alerts_[printer_id].begin());
        }
    });

    Logging::get().info("Live monitoring panel initialized");
}

// Shutdown the monitoring panel
void LiveMonitoringPanel::shutdown() {
    // Save configuration
    save_configuration();

    Logging::get().info("Live monitoring panel shutdown");
}

// Main rendering function
void LiveMonitoringPanel::render() {
    if (is_docked_) {
        render_docked();
    } else {
        render_window();
    }
}

// Render as docked panel
void LiveMonitoringPanel::render_docked() {
    if (!ImGui::Begin("Live Monitoring", &is_visible_)) {
        ImGui::End();
        return;
    }

    update_monitoring_data();
    render_content();
    ImGui::End();
}

// Render as separate window
void LiveMonitoringPanel::render_window() {
    ImGui::SetNextWindowSize(ImVec2(config_.panel_width, config_.panel_height), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Live Monitoring", &is_visible_, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    update_monitoring_data();
    render_content();
    ImGui::End();
}

// Main content rendering
void LiveMonitoringPanel::render_content() {
    render_header();
    render_printer_selector();

    if (!current_printer_id_.empty()) {
        render_status_overview();

        if (config_.show_temperature_graphs) {
            render_temperature_graphs();
        }

        if (config_.show_progress_indicators) {
            render_progress_section();
        }

        if (config_.show_webcam_feed) {
            render_webcam_feed();
        }

        if (config_.show_metrics_dashboard) {
            render_metrics_dashboard();
        }

        if (config_.show_alerts_panel) {
            render_alerts_panel();
        }

        render_control_panel();

        if (config_.show_queue_status) {
            render_queue_status();
        }
    } else {
        ImGui::Text("Select a printer to monitor");
    }

    // Store window size and position
    last_window_size_ = ImGui::GetWindowSize();
    last_window_pos_ = ImGui::GetWindowPos();
}

// Render header
void LiveMonitoringPanel::render_header() {
    if (ImGui::Button("Settings")) {
        MonitoringDialogs::show_monitoring_settings();
    }
    ImGui::SameLine();
    if (ImGui::Button("Export")) {
        if (!current_printer_id_.empty()) {
            MonitoringDialogs::show_export_dialog(current_printer_id_);
        }
    }
    ImGui::SameLine();
    ImGui::Text("Live Monitoring System");
    ImGui::Separator();
}

// Render printer selector
void LiveMonitoringPanel::render_printer_selector() {
    begin_section("Printer Selection");

    // Get available printers
    auto& queue_manager = queue::PrintQueueManager::instance();
    auto available_printers = queue_manager.get_all_printers();

    if (available_printers.empty()) {
        ImGui::Text("No printers available");
        end_section();
        return;
    }

    // Current printer dropdown
    std::vector<const char*> printer_names;
    std::string current_printer_name = "None";

    for (const auto& printer : available_printers) {
        printer_names.push_back(printer.printer_name.c_str());
        if (printer.printer_id == current_printer_id_) {
            current_printer_name = printer.printer_name;
        }
    }

    if (ImGui::BeginCombo("Current Printer", current_printer_name.c_str())) {
        for (size_t i = 0; i < available_printers.size(); ++i) {
            bool is_selected = (available_printers[i].printer_id == current_printer_id_);
            if (ImGui::Selectable(printer_names[i], is_selected)) {
                set_current_printer(available_printers[i].printer_id);
                if (printer_selected_callback_) {
                    printer_selected_callback_(current_printer_id_);
                }
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    // Quick access buttons for monitored printers
    if (!monitored_printers_.empty()) {
        ImGui::Text("Quick Access:");
        for (size_t i = 0; i < monitored_printers_.size(); ++i) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::SmallButton(monitored_printers_[i].c_str())) {
                set_current_printer(monitored_printers_[i]);
            }
        }
    }

    end_section();
}

// Render status overview
void LiveMonitoringPanel::render_status_overview() {
    begin_section("Status Overview");

    auto progress_it = current_progress_.find(current_printer_id_);
    auto metrics_it = current_metrics_.find(current_printer_id_);

    if (progress_it != current_progress_.end()) {
        const auto& progress = progress_it->second;

        // Progress bar
        render_progress_bar(progress.completion_percent, "Print Progress", ImVec2(-1, 30));

        // Status information
        ImGui::Columns(3, "StatusColumns", false);
        ImGui::Text("Current Layer:"); ImGui::NextColumn();
        ImGui::Text("%d / %d", progress.current_layer, progress.total_layers); ImGui::NextColumn();
        ImGui::NextColumn();

        ImGui::Text("Time Elapsed:"); ImGui::NextColumn();
        ImGui::Text("%s", format_duration(std::chrono::seconds(static_cast<int>(progress.time_elapsed_seconds))).c_str()); ImGui::NextColumn();
        ImGui::NextColumn();

        ImGui::Text("Time Remaining:"); ImGui::NextColumn();
        ImGui::Text("%s", format_duration(std::chrono::seconds(static_cast<int>(progress.time_remaining_seconds))).c_str()); ImGui::NextColumn();
        ImGui::NextColumn();

        ImGui::Text("Print Speed:"); ImGui::NextColumn();
        ImGui::Text("%.1f mm/s", progress.print_speed_mm_per_s); ImGui::NextColumn();
        ImGui::NextColumn();

        ImGui::Text("Flow Rate:"); ImGui::NextColumn();
        ImGui::Text("%.0f%%", progress.flow_rate_percent); ImGui::NextColumn();
        ImGui::NextColumn();

        ImGui::Columns(1);
    }

    if (metrics_it != current_metrics_.end()) {
        const auto& metrics = metrics_it->second;

        // Connection quality indicator
        float quality = metrics.connection_quality / 100.0f;
        render_circular_progress(quality, 20.0f, get_status_color("connected"));
        ImGui::SameLine();
        ImGui::Text("Connection Quality: %.0f%%", metrics.connection_quality);

        // System health
        float health = metrics.cpu_usage_percent < 90.0f && metrics.memory_usage_percent < 90.0f ? 1.0f : 0.3f;
        render_circular_progress(health, 20.0f, health > 0.5f ? config_.success_color : config_.warning_color);
        ImGui::SameLine();
        ImGui::Text("System Health: %s", health > 0.5f ? "Good" : "Warning");
    }

    end_section();
}

// Render temperature graphs
void LiveMonitoringPanel::render_temperature_graphs() {
    begin_section("Temperature Monitoring");

    auto temp_it = current_temperatures_.find(current_printer_id_);
    if (temp_it != current_temperatures_.end()) {
        const auto& temp = temp_it->second;

        // Current temperature readings
        ImGui::Columns(3, "TempColumns", false);

        ImGui::Text("Nozzle:"); ImGui::SameLine();
        ImGui::TextColored(config_.temp_nozzle_color, "%s°C", format_temperature(temp.nozzle_temp).c_str());
        ImGui::SameLine();
        ImGui::Text("/ %s°C", format_temperature(temp.nozzle_target).c_str());
        ImGui::NextColumn();

        ImGui::Text("Bed:"); ImGui::SameLine();
        ImGui::TextColored(config_.temp_bed_color, "%s°C", format_temperature(temp.bed_temp).c_str());
        ImGui::SameLine();
        ImGui::Text("/ %s°C", format_temperature(temp.bed_target).c_str());
        ImGui::NextColumn();

        ImGui::Text("Chamber:"); ImGui::SameLine();
        ImGui::TextColored(config_.temp_chamber_color, "%s°C", format_temperature(temp.chamber_temp).c_str());
        ImGui::NextColumn();

        ImGui::Columns(1);

        // Temperature graph
        render_temperature_graph(current_printer_id_);
    }

    // Temperature control buttons
    if (ImGui::Button("Preheat PLA")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, "preheat_pla");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Preheat ABS")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, "preheat_abs");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cool Down")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, "cool_down");
        }
    }

    end_section();
}

// Render progress section
void LiveMonitoringPanel::render_progress_section() {
    begin_section("Print Progress");

    auto progress_it = current_progress_.find(current_printer_id_);
    if (progress_it != current_progress_.end()) {
        const auto& progress = progress_it->second;

        // Main progress with circular indicator
        ImGui::Columns(2, "ProgressColumns", false);

        // Circular progress
        float radius = 60.0f;
        ImVec2 center = ImGui::GetCursorScreenPos();
        center.x += radius;
        center.y += radius;
        render_circular_progress(progress.completion_percent / 100.0f, radius, config_.progress_color);

        ImGui::NextColumn();

        // Progress details
        ImGui::Text("Print Progress");
        ImGui::Text("%.1f%% Complete", progress.completion_percent);
        ImGui::Text("Layer %d of %d", progress.current_layer, progress.total_layers);

        if (progress.estimated_completion != std::chrono::system_clock::time_point{}) {
            auto now = std::chrono::system_clock::now();
            auto remaining = std::chrono::duration_cast<std::chrono::minutes>(
                progress.estimated_completion - now);
            if (remaining.count() > 0) {
                ImGui::Text("ETA: %dh %dm",
                           static_cast<int>(remaining.count() / 60),
                           static_cast<int>(remaining.count() % 60));
            }
        }

        ImGui::Columns(1);

        // Material usage
        ImGui::Text("Material Usage:");
        ImGui::SameLine();
        ImGui::Text("%.1fg / %.1fg", progress.filament_used_grams, progress.filament_used_grams * (100.0 / progress.completion_percent));
    }

    end_section();
}

// Render webcam feed
void LiveMonitoringPanel::render_webcam_feed() {
    begin_section("Webcam Feed");

    if (config_.show_webcam_feed) {
        ImVec2 webcam_size(config_.webcam_width, config_.webcam_height);

        if (webcam_loaded_ && webcam_texture_id_) {
            ImGui::Image(webcam_texture_id_, webcam_size);
        } else {
            render_webcam_placeholder();
        }

        if (config_.enable_webcam_controls) {
            render_webcam_controls();
        }
    }

    end_section();
}

// Render metrics dashboard
void LiveMonitoringPanel::render_metrics_dashboard() {
    begin_section("System Metrics");

    auto metrics_it = current_metrics_.find(current_printer_id_);
    if (metrics_it != current_metrics_.end()) {
        const auto& metrics = metrics_it->second;

        // Performance metrics
        ImGui::Text("Performance Metrics:");
        ImGui::Columns(2, "MetricsColumns", false);

        ImGui::Text("CPU Usage:"); ImGui::NextColumn();
        ImGui::ProgressBar(metrics.cpu_usage_percent / 100.0f, ImVec2(-1, 0),
                          format_percentage(metrics.cpu_usage_percent).c_str());
        ImGui::NextColumn();

        ImGui::Text("Memory Usage:"); ImGui::NextColumn();
        ImGui::ProgressBar(metrics.memory_usage_percent / 100.0f, ImVec2(-1, 0),
                          format_percentage(metrics.memory_usage_percent).c_str());
        ImGui::NextColumn();

        ImGui::Text("Network Latency:"); ImGui::NextColumn();
        ImGui::Text("%.1f ms", metrics.network_latency_ms); ImGui::NextColumn();

        ImGui::Text("Command Success:"); ImGui::NextColumn();
        ImGui::Text("%.1f%%", metrics.command_success_rate); ImGui::NextColumn();

        ImGui::Columns(1);

        // Power and thermal metrics
        ImGui::Separator();
        ImGui::Text("Power & Thermal:");

        ImGui::Columns(2, "PowerColumns", false);

        ImGui::Text("Power Consumption:"); ImGui::NextColumn();
        ImGui::Text("%.0f W", metrics.power_consumption_watts); ImGui::NextColumn();

        ImGui::Text("Mainboard Temp:"); ImGui::NextColumn();
        ImGui::Text("%.1f°C", metrics.mainboard_temp_c); ImGui::NextColumn();

        ImGui::Text("Motor Vibration:"); ImGui::NextColumn();
        ImGui::Text("%.2f g", metrics.vibration_level); ImGui::NextColumn();

        ImGui::Columns(1);
    }

    end_section();
}

// Render alerts panel
void LiveMonitoringPanel::render_alerts_panel() {
    begin_section("Alerts & Notifications");

    auto alerts_it = active_alerts_.find(current_printer_id_);
    if (alerts_it != active_alerts_.end() && !alerts_it->second.empty()) {
        for (size_t i = 0; i < alerts_it->second.size(); ++i) {
            render_alert_item(alerts_it->second[i], static_cast<int>(i));
        }
    } else {
        ImGui::Text("No active alerts");
    }

    // Alert settings button
    if (ImGui::Button("Alert Settings")) {
        MonitoringDialogs::show_monitoring_settings();
    }

    end_section();
}

// Render control panel
void LiveMonitoringPanel::render_control_panel() {
    begin_section("Printer Controls");

    // Print controls
    ImGui::Text("Print Controls:");
    ImGui::Columns(3, "ControlColumns", false);

    render_control_button("Start", "start_print", ImVec2(80, 30));
    ImGui::NextColumn();
    render_control_button("Pause", "pause_print", ImVec2(80, 30));
    ImGui::NextColumn();
    render_control_button("Stop", "stop_print", ImVec2(80, 30));
    ImGui::NextColumn();

    ImGui::Columns(1);

    // Emergency stop
    if (ImGui::Button("EMERGENCY STOP", ImVec2(-1, 40))) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, "emergency_stop");
        }
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.0f, 0.0f, 1.0f));
        ImGui::PopStyleColor();
    }

    // Temperature controls
    ImGui::Separator();
    ImGui::Text("Temperature Controls:");

    auto temp_it = current_temperatures_.find(current_printer_id_);
    if (temp_it != current_temperatures_.end()) {
        const auto& temp = temp_it->second;

        ImGui::Columns(2, "TempControlColumns", false);
        render_temperature_control("Nozzle", temp.nozzle_temp, temp.nozzle_target, "nozzle_temp");
        ImGui::NextColumn();
        render_temperature_control("Bed", temp.bed_temp, temp.bed_target, "bed_temp");
        ImGui::NextColumn();
        ImGui::Columns(1);
    }

    // Speed controls
    ImGui::Separator();
    ImGui::Text("Speed Controls:");

    auto progress_it = current_progress_.find(current_printer_id_);
    if (progress_it != current_progress_.end()) {
        const auto& progress = progress_it->second;
        ImGui::Columns(2, "SpeedControlColumns", false);
        render_speed_control("Print Speed", progress.print_speed_mm_per_s, "print_speed");
        ImGui::NextColumn();
        render_speed_control("Flow Rate", progress.flow_rate_percent, "flow_rate");
        ImGui::NextColumn();
        ImGui::Columns(1);
    }

    // Advanced controls
    ImGui::Separator();
    if (ImGui::Button("Calibration")) {
        MonitoringDialogs::show_calibration_wizard(current_printer_id_);
    }
    ImGui::SameLine();
    if (ImGui::Button("Advanced")) {
        MonitoringDialogs::show_printer_details(current_printer_id_);
    }

    end_section();
}

// Render queue status
void LiveMonitoringPanel::render_queue_status() {
    begin_section("Print Queue Status");

    auto& queue_manager = queue::PrintQueueManager::instance();
    auto stats = queue_manager.get_statistics();
    auto queue_jobs = queue_manager.get_ordered_queue();

    // Queue statistics
    ImGui::Text("Queue Statistics:");
    ImGui::Columns(2, "QueueStatsColumns", false);

    ImGui::Text("Total Jobs:"); ImGui::NextColumn();
    ImGui::Text("%zu", stats.total_jobs); ImGui::NextColumn();

    ImGui::Text("Queued Jobs:"); ImGui::NextColumn();
    ImGui::Text("%zu", stats.queued_jobs); ImGui::NextColumn();

    ImGui::Text("Printing Jobs:"); ImGui::NextColumn();
    ImGui::Text("%zu", stats.printing_jobs); ImGui::NextColumn();

    ImGui::Text("Success Rate:"); ImGui::NextColumn();
    ImGui::Text("%.1f%%", stats.success_rate_percent); ImGui::NextColumn();

    ImGui::Columns(1);

    // Current queue
    ImGui::Separator();
    ImGui::Text("Current Queue (showing first 5):");

    int display_count = std::min(5, static_cast<int>(queue_jobs.size()));
    for (int i = 0; i < display_count; ++i) {
        const auto& job = queue_jobs[i];
        bool is_current = job.assigned_printer_id == current_printer_id_;

        if (is_current) {
            ImGui::PushStyleColor(ImGuiCol_Text, config_.success_color.Value);
        }

        ImGui::Text("%d. %s", i + 1, job.name.c_str());
        ImGui::SameLine();
        ImGui::Text("(%.1f%%)", job.progress_percent);

        if (is_current) {
            ImGui::PopStyleColor();
        }
    }

    if (queue_jobs.size() > 5) {
        ImGui::Text("... and %zu more jobs", queue_jobs.size() - 5);
    }

    end_section();
}

// Render temperature graph
void LiveMonitoringPanel::render_temperature_graph(const std::string& printer_id) {
    // Get temperature history
    auto& monitoring = monitoring::LiveMonitoringSystem::instance();
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(config_.temperature_history_hours);

    auto history = monitoring.get_temperature_history(printer_id, start_time, end_time);

    if (history.size() < 2) {
        ImGui::Text("Insufficient data for temperature graph");
        return;
    }

    // Prepare data for graph
    std::vector<float> nozzle_temps, bed_temps, chamber_temps;
    std::vector<float> time_points;

    for (const auto& data : history) {
        nozzle_temps.push_back(static_cast<float>(data.nozzle_temp));
        bed_temps.push_back(static_cast<float>(data.bed_temp));
        chamber_temps.push_back(static_cast<float>(data.chamber_temp));
        time_points.push_back(static_cast<float>(time_points.size()));
    }

    // Graph configuration
    ImVec2 graph_size = get_content_region_available();
    graph_size.y = 150.0f;

    // Render multi-line graph
    std::map<std::string, std::vector<float>> data_sets = {
        {"Nozzle", nozzle_temps},
        {"Bed", bed_temps},
        {"Chamber", chamber_temps}
    };

    std::map<std::string, ImColor> colors = {
        {"Nozzle", config_.temp_nozzle_color},
        {"Bed", config_.temp_bed_color},
        {"Chamber", config_.temp_chamber_color}
    };

    RealTimeGraphRenderer::GraphConfig graph_config;
    graph_config.max_data_points = history.size();
    graph_config.show_grid = config_.show_grid_lines;
    graph_config.show_legend = config_.show_legend;
    graph_config.auto_scale = true;

    RealTimeGraphRenderer::render_multi_line_graph(data_sets, colors, graph_config, graph_size);
}

// Render mini graph
void LiveMonitoringPanel::render_mini_graph(const std::vector<float>& data, const ImColor& color, const std::string& label) {
    if (data.empty()) return;

    ImVec2 size = ImVec2(100, 30);
    RealTimeGraphRenderer::GraphConfig config;
    config.max_data_points = data.size();
    config.line_color = color;
    config.line_thickness = 1.0f;
    config.show_points = false;
    config.show_grid = false;

    RealTimeGraphRenderer::render_line_graph(data, config, size);
}

// Render progress bar
void LiveMonitoringPanel::render_progress_bar(float progress, const std::string& label, const ImVec2& size) {
    ImGui::Text("%s", label.c_str());
    ImGui::ProgressBar(progress / 100.0f, size);
    ImGui::SameLine();
    ImGui::Text("%.1f%%", progress);
}

// Render circular progress
void LiveMonitoringPanel::render_circular_progress(float progress, float radius, const ImColor& color) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos();
    center.x += radius;
    center.y += radius;

    // Background circle
    draw_list->AddCircle(center, radius, ImColor(100, 100, 100), 0, 3.0f);

    // Progress arc
    float angle_start = -IM_PI / 2.0f;
    float angle_end = angle_start + (progress * 2.0f * IM_PI);

    int segments = 32;
    for (int i = 0; i < segments; ++i) {
        float t1 = static_cast<float>(i) / segments;
        float t2 = static_cast<float>(i + 1) / segments;
        float angle1 = angle_start + (angle_end - angle_start) * t1;
        float angle2 = angle_start + (angle_end - angle_start) * t2;

        ImVec2 p1(center.x + cos(angle1) * radius, center.y + sin(angle1) * radius);
        ImVec2 p2(center.x + cos(angle2) * radius, center.y + sin(angle2) * radius);

        draw_list->AddLine(p1, p2, color, 3.0f);
    }

    // Progress text
    ImGui::SetCursorScreenPos(ImVec2(center.x - 20, center.y - 10));
    ImGui::Text("%.0f%%", progress * 100.0f);

    ImGui::SetCursorScreenPos(ImVec2(center.x + radius + 10, center.y - radius));
}

// Render control button
void LiveMonitoringPanel::render_control_button(const std::string& label, const std::string& command,
                                               const ImVec2& size, bool enabled) {
    if (!enabled) {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
    }

    if (ImGui::Button(label.c_str(), size) && enabled) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, command);
        }
    }

    if (!enabled) {
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
    }
}

// Render temperature control
void LiveMonitoringPanel::render_temperature_control(const std::string& label, double current_temp, double target_temp,
                                                    const std::string& command_prefix) {
    ImGui::Text("%s:", label.c_str());
    ImGui::SameLine();
    ImGui::Text("%s°C", format_temperature(current_temp).c_str());
    ImGui::SameLine();
    ImGui::Text("/");
    ImGui::SameLine();
    ImGui::Text("%s°C", format_temperature(target_temp).c_str());

    // Quick adjustment buttons
    ImGui::PushID(label.c_str());
    if (ImGui::SmallButton("-5")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, command_prefix + "_decrease_5");
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("+5")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, command_prefix + "_increase_5");
        }
    }
    ImGui::PopID();
}

// Render speed control
void LiveMonitoringPanel::render_speed_control(const std::string& label, double current_value, const std::string& command) {
    ImGui::Text("%s:", label.c_str());
    ImGui::SameLine();
    ImGui::Text("%.0f", current_value);

    ImGui::PushID(label.c_str());
    if (ImGui::SmallButton("-10%")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, command + "_decrease_10");
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("+10%")) {
        if (control_command_callback_) {
            control_command_callback_(current_printer_id_, command + "_increase_10");
        }
    }
    ImGui::PopID();
}

// Render alert item
void LiveMonitoringPanel::render_alert_item(const monitoring::Alert& alert, int index) {
    ImColor alert_color = get_alert_color(alert.severity);
    std::string alert_icon = get_alert_icon(alert.severity);

    ImGui::PushID(index);

    // Alert header
    ImGui::TextColored(alert_color, "%s %s", alert_icon.c_str(), alert.category.c_str());
    ImGui::SameLine();
    ImGui::Text("%s", alert.message.c_str());

    if (!alert.suggestion.empty()) {
        ImGui::SameLine();
        if (ImGui::SmallButton("?")) {
            ImGui::OpenTooltip("alert_suggestion_tooltip");
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", alert.suggestion.c_str());
            }
        }
    }

    // Acknowledge button
    if (!alert.acknowledged) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Acknowledge")) {
            if (alert_action_callback_) {
                alert_action_callback_(current_printer_id_, index);
            }
        }
    }

    // Timestamp
    auto time_t = std::chrono::system_clock::to_time_t(alert.timestamp);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%H:%M:%S");
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", oss.str().c_str());

    ImGui::PopID();
}

// Render webcam controls
void LiveMonitoringPanel::render_webcam_controls() {
    if (ImGui::Button("Snapshot")) {
        // Implement snapshot functionality
    }
    ImGui::SameLine();
    if (ImGui::Button("Settings")) {
        MonitoringDialogs::show_webcam_settings(current_printer_id_);
    }
}

// Render webcam placeholder
void LiveMonitoringPanel::render_webcam_placeholder() {
    ImVec2 size(config_.webcam_width, config_.webcam_height);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    // Background
    draw_list->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), ImColor(50, 50, 50));

    // Placeholder text
    const char* text = "Webcam Feed";
    ImVec2 text_size = ImGui::CalcTextSize(text);
    ImVec2 text_pos(pos.x + (size.x - text_size.x) / 2, pos.y + (size.y - text_size.y) / 2);
    draw_list->AddText(text_pos, ImColor(200, 200, 200), text);

    ImGui::Dummy(size);
}

// Update monitoring data
void LiveMonitoringPanel::update_monitoring_data() {
    auto now = std::chrono::steady_clock::now();

    // Update status data
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_status_update_).count() >=
        config_.status_refresh_rate * 1000) {
        // Status data is updated via callbacks
        last_status_update_ = now;
    }

    // Update webcam texture
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_webcam_update_).count() >=
        config_.webcam_refresh_rate * 1000) {
        update_webcam_texture();
        last_webcam_update_ = now;
    }

    // Cleanup old data periodically
    static std::chrono::steady_clock::time_point last_cleanup;
    if (std::chrono::duration_cast<std::chrono::minutes>(now - last_cleanup).count() >= 5) {
        cleanup_old_data();
        last_cleanup = now;
    }
}

// Update webcam texture
void LiveMonitoringPanel::update_webcam_texture() {
    // In a real implementation, this would capture webcam feed and update texture
    // For now, just set a flag
    webcam_loaded_ = false;
}

// Set current printer
void LiveMonitoringPanel::set_current_printer(const std::string& printer_id) {
    if (printer_id != current_printer_id_) {
        current_printer_id_ = printer_id;

        // Start monitoring this printer
        auto& monitoring = monitoring::LiveMonitoringSystem::instance();
        if (!monitoring.is_monitoring(printer_id)) {
            monitoring.start_monitoring(printer_id);
        }

        // Add to monitored printers if not already there
        if (std::find(monitored_printers_.begin(), monitored_printers_.end(), printer_id) == monitored_printers_.end()) {
            monitored_printers_.push_back(printer_id);
        }
    }
}

// Add monitoring printer
void LiveMonitoringPanel::add_monitoring_printer(const std::string& printer_id) {
    if (std::find(monitored_printers_.begin(), monitored_printers_.end(), printer_id) == monitored_printers_.end()) {
        monitored_printers_.push_back(printer_id);
    }
}

// Remove monitoring printer
void LiveMonitoringPanel::remove_monitoring_printer(const std::string& printer_id) {
    auto it = std::find(monitored_printers_.begin(), monitored_printers_.end(), printer_id);
    if (it != monitored_printers_.end()) {
        monitored_printers_.erase(it);
    }
}

// Get monitored printers
std::vector<std::string> LiveMonitoringPanel::get_monitored_printers() const {
    return monitored_printers_;
}

// Get configuration
const MonitoringPanelConfig& LiveMonitoringPanel::get_config() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

// Set configuration
void LiveMonitoringPanel::set_config(const MonitoringPanelConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
}

// Get status color
ImColor LiveMonitoringPanel::get_status_color(const std::string& status) const {
    if (status == "connected" || status == "printing") {
        return config_.success_color;
    } else if (status == "idle") {
        return ImColor(255, 193, 7); // Amber
    } else if (status == "error" || status == "offline") {
        return config_.error_color;
    }
    return ImColor(150, 150, 150); // Gray
}

// Format duration
std::string LiveMonitoringPanel::format_duration(std::chrono::seconds duration) const {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration % std::chrono::hours(1));
    auto seconds = duration % std::chrono::minutes(1);

    std::ostringstream oss;
    if (hours.count() > 0) {
        oss << hours.count() << "h ";
    }
    if (minutes.count() > 0) {
        oss << minutes.count() << "m ";
    }
    oss << seconds.count() << "s";

    return oss.str();
}

// Format temperature
std::string LiveMonitoringPanel::format_temperature(double temp) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << temp;
    return oss.str();
}

// Format percentage
std::string LiveMonitoringPanel::format_percentage(double value) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value << "%";
    return oss.str();
}

// Get alert color
ImColor LiveMonitoringPanel::get_alert_color(monitoring::Alert::Severity severity) const {
    switch (severity) {
        case monitoring::Alert::Severity::INFO:
            return ImColor(33, 150, 243); // Blue
        case monitoring::Alert::Severity::WARNING:
            return config_.warning_color;
        case monitoring::Alert::Severity::ERROR:
            return config_.error_color;
        case monitoring::Alert::Severity::CRITICAL:
            return ImColor(244, 67, 54); // Red
        default:
            return ImColor(150, 150, 150); // Gray
    }
}

// Get alert icon
std::string LiveMonitoringPanel::get_alert_icon(monitoring::Alert::Severity severity) const {
    switch (severity) {
        case monitoring::Alert::Severity::INFO:
            return "ℹ";
        case monitoring::Alert::Severity::WARNING:
            return "⚠";
        case monitoring::Alert::Severity::ERROR:
            return "❌";
        case monitoring::Alert::Severity::CRITICAL:
            return "🚨";
        default:
            return "📢";
    }
}

// Begin section
void LiveMonitoringPanel::begin_section(const std::string& title) {
    if (!title.empty()) {
        ImGui::Text("%s", title.c_str());
        ImGui::Separator();
    }
}

// End section
void LiveMonitoringPanel::end_section() {
    ImGui::Spacing();
    ImGui::Spacing();
}

// Get content region available
ImVec2 LiveMonitoringPanel::get_content_region_available() const {
    return ImGui::GetContentRegionAvail();
}

// Check if horizontal layout is floating
bool LiveMonitoringPanel::is_horizontal_layout_floating() const {
    return ImGui::GetContentRegionAvail().x > 300.0f;
}

// Cleanup old data
void LiveMonitoringPanel::cleanup_old_data() {
    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);

    // Clean up old temperature history
    for (auto& [printer_id, history] : temperature_history_) {
        history.erase(
            std::remove_if(history.begin(), history.end(),
                [cutoff](const monitoring::TemperatureData& data) {
                    return data.timestamp < cutoff;
                }),
            history.end()
        );
    }
}

// Load configuration
void LiveMonitoringPanel::load_configuration() {
    // In a real implementation, this would load from a configuration file
    // For now, use defaults
}

// Save configuration
void LiveMonitoringPanel::save_configuration() const {
    // In a real implementation, this would save to a configuration file
}

// RealTimeGraphRenderer implementation
void RealTimeGraphRenderer::render_line_graph(const std::vector<float>& data, const GraphConfig& config, const ImVec2& size) {
    if (data.empty()) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = size;

    // Background
    draw_list->AddRectFilled(canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                            ImColor(40, 40, 40));

    // Grid
    if (config.show_grid) {
        draw_grid_lines(canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), 5);
    }

    // Scale data
    float y_min = config.y_min;
    float y_max = config.y_max;
    if (config.auto_scale) {
        calculate_scale(data, y_min, y_max);
    }

    float x_scale = canvas_size.x / (config.max_data_points - 1);
    float y_scale = canvas_size.y / (y_max - y_min);

    // Draw line
    std::vector<ImVec2> points;
    for (size_t i = 0; i < data.size(); ++i) {
        float x = canvas_pos.x + i * x_scale;
        float y = canvas_pos.y + canvas_size.y - ((data[i] - y_min) * y_scale);
        points.push_back(ImVec2(x, y));
    }

    for (size_t i = 1; i < points.size(); ++i) {
        draw_list->AddLine(points[i-1], points[i], config.line_color, config.line_thickness);
    }

    // Draw points
    if (config.show_points) {
        for (const auto& point : points) {
            draw_list->AddCircleFilled(point, 3.0f, config.line_color);
        }
    }

    ImGui::Dummy(size);
}

void RealTimeGraphRenderer::render_multi_line_graph(const std::map<std::string, std::vector<float>>& data_sets,
                                                      const std::map<std::string, ImColor>& colors,
                                                      const GraphConfig& config, const ImVec2& size) {
    if (data_sets.empty()) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = size;

    // Background
    draw_list->AddRectFilled(canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                            ImColor(40, 40, 40));

    // Grid
    if (config.show_grid) {
        draw_grid_lines(canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), 5);
    }

    // Find global scale
    float y_min = config.y_min;
    float y_max = config.y_max;
    if (config.auto_scale) {
        y_min = FLT_MAX;
        y_max = FLT_MIN;

        for (const auto& [label, data] : data_sets) {
            float data_min, data_max;
            calculate_scale(data, data_min, data_max);
            y_min = std::min(y_min, data_min);
            y_max = std::max(y_max, data_max);
        }
    }

    float x_scale = canvas_size.x / (config.max_data_points - 1);
    float y_scale = canvas_size.y / (y_max - y_min);

    // Draw each line
    for (const auto& [label, data] : data_sets) {
        auto color_it = colors.find(label);
        ImColor color = (color_it != colors.end()) ? color_it->second : ImColor(255, 255, 255);

        std::vector<ImVec2> points;
        for (size_t i = 0; i < data.size() && i < config.max_data_points; ++i) {
            float x = canvas_pos.x + i * x_scale;
            float y = canvas_pos.y + canvas_size.y - ((data[i] - y_min) * y_scale);
            points.push_back(ImVec2(x, y));
        }

        for (size_t i = 1; i < points.size(); ++i) {
            draw_list->AddLine(points[i-1], points[i], color, config.line_thickness);
        }
    }

    // Legend
    if (config.show_legend) {
        float legend_x = canvas_pos.x + 10;
        float legend_y = canvas_pos.y + 10;

        for (const auto& [label, data] : data_sets) {
            auto color_it = colors.find(label);
            ImColor color = (color_it != colors.end()) ? color_it->second : ImColor(255, 255, 255);

            draw_list->AddLine(ImVec2(legend_x, legend_y), ImVec2(legend_x + 20, legend_y), color, 2.0f);
            draw_list->AddText(ImVec2(legend_x + 25, legend_y - 8), color, label.c_str());
            legend_y += 20;
        }
    }

    ImGui::Dummy(size);
}

void RealTimeGraphRenderer::render_gauge_chart(float value, float min, float max, const std::string& label,
                                             const ImVec2& size, const ImColor& color) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos();
    center.x += size.x / 2;
    center.y += size.y / 2;
    float radius = std::min(size.x, size.y) / 2 - 10;

    // Background arc
    draw_list->AddCircle(center, radius, ImColor(60, 60, 60), 0, 8.0f);

    // Value arc
    float normalized_value = (value - min) / (max - min);
    normalized_value = std::max(0.0f, std::min(1.0f, normalized_value));

    float start_angle = IM_PI * 0.75f; // Start at top-left
    float end_angle = start_angle + (normalized_value * IM_PI * 1.5f); // 270 degree arc

    int segments = 32;
    for (int i = 0; i < segments; ++i) {
        float t1 = static_cast<float>(i) / segments;
        float t2 = static_cast<float>(i + 1) / segments;
        float angle1 = start_angle + (end_angle - start_angle) * t1;
        float angle2 = start_angle + (end_angle - start_angle) * t2;

        ImVec2 p1(center.x + cos(angle1) * radius, center.y + sin(angle1) * radius);
        ImVec2 p2(center.x + cos(angle2) * radius, center.y + sin(angle2) * radius);

        draw_list->AddLine(p1, p2, color, 8.0f);
    }

    // Value text
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value;
    std::string value_text = oss.str();

    ImVec2 text_size = ImGui::CalcTextSize(value_text.c_str());
    ImVec2 text_pos(center.x - text_size.x / 2, center.y - text_size.y / 2);
    draw_list->AddText(text_pos, ImColor(255, 255, 255), value_text.c_str());

    // Label
    if (!label.empty()) {
        text_size = ImGui::CalcTextSize(label.c_str());
        text_pos = ImVec2(center.x - text_size.x / 2, center.y + radius - 20);
        draw_list->AddText(text_pos, ImColor(200, 200, 200), label.c_str());
    }

    ImGui::Dummy(size);
}

void RealTimeGraphRenderer::draw_grid_lines(const ImVec2& min, const ImVec2& max, int divisions) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImColor grid_color(60, 60, 60);

    // Vertical lines
    for (int i = 0; i <= divisions; ++i) {
        float x = min.x + (max.x - min.x) * i / divisions;
        draw_list->AddLine(ImVec2(x, min.y), ImVec2(x, max.y), grid_color);
    }

    // Horizontal lines
    for (int i = 0; i <= divisions; ++i) {
        float y = min.y + (max.y - min.y) * i / divisions;
        draw_list->AddLine(ImVec2(min.x, y), ImVec2(max.x, y), grid_color);
    }
}

float RealTimeGraphRenderer::calculate_scale(const std::vector<float>& data, float& y_min, float& y_max) {
    if (data.empty()) {
        y_min = 0.0f;
        y_max = 100.0f;
        return 100.0f;
    }

    y_min = *std::min_element(data.begin(), data.end());
    y_max = *std::max_element(data.begin(), data.end());

    // Add some padding
    float range = y_max - y_min;
    y_min -= range * 0.1f;
    y_max += range * 0.1f;

    // Ensure minimum range
    if (y_max - y_min < 1.0f) {
        y_min -= 0.5f;
        y_max += 0.5f;
    }

    return y_max - y_min;
}

// MonitoringDialogs implementation
void MonitoringDialogs::show_printer_details(const std::string& printer_id) {
    // This would show a detailed printer information dialog
    ImGui::OpenPopup("Printer Details");
}

void MonitoringDialogs::show_alert_details(const monitoring::Alert& alert) {
    // This would show detailed alert information
}

void MonitoringDialogs::show_temperature_settings(const std::string& printer_id) {
    // This would show temperature configuration dialog
    ImGui::OpenPopup("Temperature Settings");
}

void MonitoringDialogs::show_webcam_settings(const std::string& printer_id) {
    // This would show webcam configuration dialog
    ImGui::OpenPopup("Webcam Settings");
}

void MonitoringDialogs::show_monitoring_settings() {
    // This would show monitoring configuration dialog
    ImGui::OpenPopup("Monitoring Settings");
}

void MonitoringDialogs::show_export_dialog(const std::string& printer_id) {
    // This would show data export dialog
    ImGui::OpenPopup("Export Data");
}

void MonitoringDialogs::show_calibration_wizard(const std::string& printer_id) {
    // This would show calibration wizard dialog
    ImGui::OpenPopup("Calibration Wizard");
}

} // namespace turbo_snail::ui