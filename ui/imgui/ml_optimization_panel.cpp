/**
 * @file ml_optimization_panel.cpp
 * @brief Implementation of ML optimization GUI components
 */

#include "ml_optimization_panel.hpp"
#include "../../utils/logging.hpp"
#include <imgui.h>
#include <algorithm>
#include <chrono>

namespace turbo_snail {
namespace ui {

// =============================================================================
// MLOptimizationPanel Implementation
// =============================================================================

MLOptimizationPanel::MLOptimizationPanel() {
    load_ui_settings();
    LOG_INFO("ML optimization panel initialized");
}

MLOptimizationPanel::~MLOptimizationPanel() {
    save_ui_settings();
}

void MLOptimizationPanel::render() {
    if (!enabled_ || !ml_system_) {
        return;
    }

    ImGui::Begin("ML Optimization System", &enabled_);

    // Render ML enabled toggle
    render_ml_enabled_toggle();

    // Tab bar
    if (ImGui::BeginTabBar("MLTabs")) {
        if (ImGui::BeginTabItem("Overview")) {
            active_tab_ = ActiveTab::OVERVIEW;
            render_overview_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Quality Prediction")) {
            active_tab_ = ActiveTab::QUALITY_PREDICTION;
            render_quality_prediction_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Parameter Optimization")) {
            active_tab_ = ActiveTab::PARAMETER_OPTIMIZATION;
            render_parameter_optimization_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Print Monitoring")) {
            active_tab_ = ActiveTab::PRINT_MONITORING;
            render_print_monitoring_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Model Training")) {
            active_tab_ = ActiveTab::MODEL_TRAINING;
            render_model_training_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Settings")) {
            active_tab_ = ActiveTab::SETTINGS;
            render_settings_tab();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

void MLOptimizationPanel::render_overview_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // System status panel
    if (show_system_status_) {
        render_system_status_panel();
        ImGui::Separator();
        ImGui::Spacing();
    }

    // Performance metrics panel
    if (show_performance_metrics_) {
        render_quality_metrics_panel();
        ImGui::Separator();
        ImGui::Spacing();
    }

    // Recent predictions panel
    if (show_recent_predictions_) {
        ImGui::Text("Recent Predictions");
        ImGui::SameLine();
        ImGui::Checkbox("##ShowRecentPredictions", &show_recent_predictions_);

        if (ImGui::BeginChild("RecentPredictions", ImVec2(0, 200), true)) {
            // Simulated recent predictions
            std::vector<std::pair<std::string, double>> recent_predictions = {
                {"Benchy.stl", 0.92},
                {"Calibration_cube.stl", 0.87},
                {"Mechanical_part.stl", 0.78},
                {"Artistic_model.stl", 0.85}
            };

            for (const auto& [name, score] : recent_predictions) {
                ImGui::Text("%s", name.c_str());
                ImGui::SameLine();
                render_confidence_indicator(score, "Quality");
                ImGui::SameLine();
                ImGui::Text("%.0f%%", score * 100);
            }
        }
        ImGui::EndChild();
    }

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_quality_prediction_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // Real-time analysis controls
    ImGui::Text("Real-time Analysis");
    ImGui::SameLine();
    ImGui::Checkbox("##RealTimeAnalysis", &real_time_analysis_);
    ImGui::SameLine();
    ImGui::HelpMarker("Enable real-time quality analysis during slicing");

    // Analysis options
    ImGui::Checkbox("Show Quality Breakdown", &show_quality_breakdown_);
    ImGui::SameLine();
    ImGui::Checkbox("Show Failure Risks", &show_failure_risks_);

    ImGui::Separator();
    ImGui::Spacing();

    // Quality prediction results
    if (ml_system_) {
        auto system_confidence = ml_system_->get_system_confidence();
        render_confidence_indicator(system_confidence, "System Confidence");

        if (ImGui::Button("Analyze Current Mesh")) {
            // Trigger analysis of current mesh
            LOG_INFO("Manual mesh analysis requested");
        }

        ImGui::Spacing();

        // Quality history chart
        if (!quality_history_.empty()) {
            ImGui::Text("Quality History");
            render_quality_chart();
        }
    }

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_parameter_optimization_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // Auto-optimization controls
    ImGui::Text("Auto-optimization");
    ImGui::SameLine();
    ImGui::Checkbox("##AutoOptimization", &auto_optimization_);
    ImGui::SameLine();
    ImGui::HelpMarker("Automatically optimize print parameters using ML");

    ImGui::Checkbox("Show Parameter Confidence", &show_parameter_confidence_);
    ImGui::Checkbox("Show Optimization Comparison", &show_optimization_comparison_);

    ImGui::Separator();
    ImGui::Spacing();

    // Optimization controls
    if (ImGui::Button("Optimize Current Parameters")) {
        if (slicing_engine_) {
            LOG_INFO("Parameter optimization requested");
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Reset to Defaults")) {
        LOG_INFO("Parameter reset requested");
    }

    ImGui::Spacing();

    // Parameter optimization panel
    render_parameter_optimization_panel();

    ImGui::Spacing();

    // Optimization history
    if (!optimization_history_.empty()) {
        ImGui::Text("Recent Optimizations");
        if (ImGui::BeginListBox("##OptimizationHistory", ImVec2(-1, 150))) {
            for (const auto& item : optimization_history_) {
                ImGui::Text("%s", item.c_str());
            }
            ImGui::EndListBox();
        }
    }

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_print_monitoring_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // Monitoring controls
    ImGui::Text("Real-time Monitoring");
    ImGui::SameLine();
    ImGui::Checkbox("##RealTimeMonitoring", &real_time_monitoring_);
    ImGui::SameLine();
    ImGui::HelpMarker("Monitor prints in real-time and detect issues");

    ImGui::Checkbox("Show Alerts", &show_alerts_);
    ImGui::SameLine();
    ImGui::Checkbox("Show Recommendations", &show_recommendations_);
    ImGui::SameLine();
    ImGui::Checkbox("Show Performance Charts", &show_performance_charts_);

    ImGui::Separator();
    ImGui::Spacing();

    // Monitoring panel
    render_monitoring_panel();

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_model_training_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // Training controls
    ImGui::Text("Auto-training");
    ImGui::SameLine();
    ImGui::Checkbox("##AutoTraining", &auto_training_);
    ImGui::SameLine();
    ImGui::HelpMarker("Automatically train models with new print data");

    ImGui::Text("Training Configuration");
    ImGui::SameLine();
    if (ImGui::Button("Configure")) {
        // Open training configuration dialog
    }

    ImGui::Separator();
    ImGui::Spacing();

    // Training panel
    render_training_panel();

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_settings_tab() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));

    // ML System Settings
    ImGui::Text("ML System Configuration");
    ImGui::Spacing();

    render_parameter_slider("Confidence Threshold", ml_confidence_threshold_, 0.1, 1.0, "");
    ImGui::SameLine();
    ImGui::HelpMarker("Minimum confidence required for ML recommendations");

    ImGui::Checkbox("Real-time Adaptation", &real_time_adaptation_);
    ImGui::SameLine();
    ImGui::HelpMarker("Enable real-time parameter adaptation during printing");

    ImGui::Checkbox("Auto-learning Enabled", &auto_learning_enabled_);
    ImGui::SameLine();
    ImGui::HelpMarker("Allow ML system to learn from print results");

    ImGui::Checkbox("Verbose Logging", &verbose_logging_);
    ImGui::SameLine();
    ImGui::HelpMarker("Enable detailed ML system logging");

    ImGui::Separator();
    ImGui::Spacing();

    // UI Settings
    ImGui::Text("Interface Settings");
    ImGui::Spacing();

    ImGui::Checkbox("Show System Status", &show_system_status_);
    ImGui::Checkbox("Show Performance Metrics", &show_performance_metrics_);
    ImGui::Checkbox("Show Recent Predictions", &show_recent_predictions_);

    ImGui::Separator();
    ImGui::Spacing();

    // Action buttons
    if (ImGui::Button("Reset to Defaults")) {
        // Reset all settings to defaults
        ml_confidence_threshold_ = 0.7;
        real_time_adaptation_ = true;
        auto_learning_enabled_ = true;
        verbose_logging_ = false;
    }

    ImGui::SameLine();
    if (ImGui::Button("Save Settings")) {
        save_ui_settings();
    }

    ImGui::SameLine();
    if (ImGui::Button("Load Settings")) {
        load_ui_settings();
    }

    ImGui::PopStyleVar();
}

void MLOptimizationPanel::render_system_status_panel() {
    if (!ml_system_) return;

    ImGui::Text("System Status");
    if (ImGui::BeginChild("SystemStatus", ImVec2(0, 100), true)) {
        auto status = ml_system_->get_system_status();
        auto confidence = ml_system_->get_system_confidence();

        // System confidence
        render_confidence_indicator(confidence, "Overall Confidence");

        // Initialization status
        ImGui::Text("Initialized: %s", ml_system_->is_initialized() ? "Yes" : "No");

        // Auto-learning status
        ImGui::Text("Auto-learning: %s", auto_learning_enabled_ ? "Enabled" : "Disabled");

        // Real-time adaptation
        ImGui::Text("Real-time adaptation: %s", real_time_adaptation_ ? "Enabled" : "Disabled");

        // Training buffer size
        ImGui::Text("Training samples: %d", 100); // Placeholder
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_quality_metrics_panel() {
    if (!ml_system_) return;

    ImGui::Text("Performance Metrics");
    if (ImGui::BeginChild("QualityMetrics", ImVec2(0, 150), true)) {
        // Placeholder metrics
        std::vector<std::pair<std::string, double>> metrics = {
            {"Average Quality", 0.87},
            {"Success Rate", 0.92},
            {"Failure Prevention", 15},
            {"Parameters Optimized", 243}
        };

        for (const auto& [name, value] : metrics) {
            ImGui::Text("%s:", name.c_str());
            ImGui::SameLine();
            if (name.find("Rate") != std::string::npos || name.find("Quality") != std::string::npos) {
                ImGui::Text("%.1f%%", value * 100);
            } else {
                ImGui::Text("%d", static_cast<int>(value));
            }
        }
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_parameter_optimization_panel() {
    if (!ml_system_) return;

    ImGui::Text("Parameter Optimization");
    if (ImGui::BeginChild("ParameterOptimization", ImVec2(0, 200), true)) {
        // Simulated optimized parameters
        std::vector<std::tuple<std::string, double, double, std::string>> params = {
            {"Layer Height", 0.15, 0.05, "mm"},
            {"Nozzle Temperature", 205.0, 180.0, "°C"},
            {"Print Speed", 45.0, 20.0, "mm/s"},
            {"Fan Speed", 85.0, 0.0, "%"}
        };

        for (auto& [name, value, min_val, unit] : params) {
            ImGui::Text("%s:", name.c_str());
            ImGui::SameLine();
            ImGui::PushItemWidth(150);
            ImGui::SliderFloat(("##" + name).c_str(), &value, min_val, min_val * 4.0, unit.c_str());
            ImGui::PopItemWidth();
        }
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_monitoring_panel() {
    ImGui::Text("Active Print Monitoring");
    if (ImGui::BeginChild("PrintMonitoring", ImVec2(0, 300), true)) {
        // Simulated monitoring data
        ImGui::Text("Print ID: PRINT_001");
        ImGui::Text("Progress: 45%");
        ImGui::Text("Health Score: 92%");
        ImGui::Text("Time Remaining: 2h 15m");

        ImGui::Separator();
        ImGui::Text("Active Alerts:");
        ImGui::Text("- No active alerts");

        ImGui::Separator();
        ImGui::Text("Recommendations:");
        ImGui::Text("- Current parameters optimal");
        ImGui::Text("- No adjustments needed");
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_training_panel() {
    ImGui::Text("Model Training Status");
    if (ImGui::BeginChild("ModelTraining", ImVec2(0, 200), true)) {
        ImGui::Text("Neural Network: Trained");
        ImGui::Text("RL Agent: Training in progress");
        ImGui::Text("Computer Vision: Ready");
        ImGui::Text("Time Series: Ready");
        ImGui::Text("Transfer Learning: Ready");

        ImGui::Separator();
        ImGui::Text("Training Progress:");

        // Progress bar for RL agent
        float progress = 0.65f; // 65% complete
        ImGui::ProgressBar(progress, ImVec2(-1, 0), "65%");

        ImGui::Text("Loss: 0.0234");
        ImGui::Text("Accuracy: 87.3%");

        ImGui::Separator();
        if (ImGui::Button("Start Training")) {
            LOG_INFO("Manual training requested");
        }
        ImGui::SameLine();
        if (ImGui::Button("Stop Training")) {
            LOG_INFO("Training stop requested");
        }
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_quality_chart() {
    // Simple quality trend visualization
    ImGui::Text("Quality Trend");
    ImVec2 canvas_size = ImVec2(-1, 100);

    if (ImGui::BeginChild("QualityChart", canvas_size, false)) {
        // Simple bar chart using ImGui
        float max_quality = 1.0f;
        float chart_width = ImGui::GetContentRegionAvail().x;
        float bar_width = chart_width / quality_history_.size();

        for (size_t i = 0; i < quality_history_.size(); ++i) {
            float quality = static_cast<float>(quality_history_[i]);
            float bar_height = quality * 100.0f; // Scale to 100px max

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(quality * 0.3f, 0.8f, 0.8f));
            ImGui::Button(("##q" + std::to_string(i)).c_str(), ImVec2(bar_width - 2, bar_height));
            ImGui::PopStyleColor();

            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Quality: %.1f%%", quality * 100);
            }
        }
    }
    ImGui::EndChild();
}

void MLOptimizationPanel::render_ml_enabled_toggle() {
    ImGui::Text("ML Optimization");
    ImGui::SameLine();
    ImGui::Checkbox("##MLEnabled", &enabled_);
    ImGui::SameLine();
    ImGui::HelpMarker("Enable/disable machine learning optimization system");

    if (ImGui::IsItemClicked()) {
        if (enabled_) {
            LOG_INFO("ML optimization system enabled");
        } else {
            LOG_INFO("ML optimization system disabled");
        }
    }
}

void MLOptimizationPanel::render_confidence_indicator(double confidence, const std::string& label) {
    ImColor color;
    if (confidence >= 0.8) {
        color = ImColor(0.2f, 0.8f, 0.2f); // Green
    } else if (confidence >= 0.6) {
        color = ImColor(1.0f, 0.8f, 0.2f); // Yellow
    } else {
        color = ImColor(0.8f, 0.2f, 0.2f); // Red
    }

    ImGui::Text("%s:", label.c_str());
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, color.Value);
    ImGui::Text("%.1f%%", confidence * 100);
    ImGui::PopStyleColor();

    // Confidence bar
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (ImVec4)ImColor(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::ProgressBar(static_cast<float>(confidence), ImVec2(100, 0));
    ImGui::PopStyleColor();
}

void MLOptimizationPanel::render_parameter_slider(const std::string& name, double& value,
                                                 double min_val, double max_val, const std::string& unit) {
    ImGui::Text("%s:", name.c_str());
    ImGui::SameLine();
    ImGui::PushItemWidth(150);
    ImGui::SliderDouble(("##" + name).c_str(), &value, min_val, max_val, unit.c_str());
    ImGui::PopItemWidth();
}

void MLOptimizationPanel::update_quality_history(double quality_score) {
    quality_history_.push_back(quality_score);
    if (quality_history_.size() > max_quality_history_size_) {
        quality_history_.erase(quality_history_.begin());
    }
}

void MLOptimizationPanel::add_optimization_to_history(const std::string& description) {
    optimization_history_.push_back(description);
    if (optimization_history_.size() > 20) {
        optimization_history_.erase(optimization_history_.begin());
    }
}

void MLOptimizationPanel::load_ui_settings() {
    // In a real implementation, this would load from a settings file
    LOG_DEBUG("Loading ML panel UI settings");
}

void MLOptimizationPanel::save_ui_settings() const {
    // In a real implementation, this would save to a settings file
    LOG_DEBUG("Saving ML panel UI settings");
}

// =============================================================================
// MLRealTimeMonitor Implementation
// =============================================================================

MLRealTimeMonitor::MLRealTimeMonitor() {
    LOG_INFO("ML real-time monitor initialized");
}

MLRealTimeMonitor::~MLRealTimeMonitor() {
    LOG_INFO("ML real-time monitor destroyed");
}

void MLRealTimeMonitor::render() {
    if (compact_mode_) {
        render_compact_view();
    } else {
        render_detailed_view();
    }
}

void MLRealTimeMonitor::update_monitoring_data(const MonitoringData& data) {
    current_data_ = data;
    history_data_.push_back(data);

    if (history_data_.size() > max_history_size_) {
        history_data_.erase(history_data_.begin());
    }
}

void MLRealTimeMonitor::render_compact_view() {
    if (ImGui::BeginChild("MLCompactMonitor", ImVec2(300, 100), true)) {
        ImGui::Text("ML Monitor: %s", current_data_.print_id.c_str());
        render_progress_bar();
        ImGui::SameLine();
        render_health_indicator();
    }
    ImGui::EndChild();
}

void MLRealTimeMonitor::render_detailed_view() {
    if (ImGui::Begin("ML Real-time Monitor")) {
        // Header with print information
        ImGui::Text("Print ID: %s", current_data_.print_id.c_str());
        ImGui::Text("Status: %s", current_data_.is_active ? "Active" : "Inactive");

        ImGui::Separator();

        // Progress section
        render_progress_bar();

        // Health indicator
        render_health_indicator();

        // Time remaining
        ImGui::Text("Time Remaining: %.1fh", current_data_.estimated_time_remaining);

        ImGui::Separator();

        // Alerts and recommendations
        if (show_charts_) {
            render_mini_charts();
        }

        render_alerts_panel();
        render_recommendations_panel();
    }
    ImGui::End();
}

void MLRealTimeMonitor::render_progress_bar() {
    ImGui::Text("Progress:");
    ImGui::SameLine();
    ImGui::ProgressBar(static_cast<float>(current_data_.progress), ImVec2(150, 0));
    ImGui::SameLine();
    ImGui::Text("%.1f%%", current_data_.progress * 100);
}

void MLRealTimeMonitor::render_health_indicator() {
    ImColor health_color;
    if (current_data_.health_score >= 0.8) {
        health_color = ImColor(0.2f, 0.8f, 0.2f);
    } else if (current_data_.health_score >= 0.6) {
        health_color = ImColor(1.0f, 0.8f, 0.2f);
    } else {
        health_color = ImColor(0.8f, 0.2f, 0.2f);
    }

    ImGui::Text("Health:");
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, health_color.Value);
    ImGui::Text("%.0f%%", current_data_.health_score * 100);
    ImGui::PopStyleColor();
}

void MLRealTimeMonitor::render_alerts_panel() {
    if (!current_data_.active_alerts.empty()) {
        ImGui::Text("Alerts:");
        ImGui::BeginChild("Alerts", ImVec2(0, 60), true);
        for (const auto& alert : current_data_.active_alerts) {
            render_alert_item(alert, 0.8); // Default severity
        }
        ImGui::EndChild();
    }
}

void MLRealTimeMonitor::render_recommendations_panel() {
    if (!current_data_.recommendations.empty()) {
        ImGui::Text("Recommendations:");
        ImGui::BeginChild("Recommendations", ImVec2(0, 60), true);
        for (const auto& recommendation : current_data_.recommendations) {
            ImGui::Text("• %s", recommendation.c_str());
        }
        ImGui::EndChild();
    }
}

void MLRealTimeMonitor::render_mini_charts() {
    if (history_data_.size() < 2) return;

    ImGui::Text("Mini Charts");
    if (ImGui::BeginChild("MiniCharts", ImVec2(0, 80), false)) {
        // Simple health trend visualization
        float chart_width = ImGui::GetContentRegionAvail().x;
        float point_spacing = chart_width / std::min((int)history_data_.size(), 20);

        ImGui::PushStyleColor(ImGuiCol_PlotLines, (ImVec4)ImColor(0.2f, 0.8f, 0.2f));
        ImGui::PlotLines("##HealthTrend", [](void* data, int idx) {
            auto* history = static_cast<std::vector<MonitoringData>*>(data);
            int start_idx = std::max(0, (int)history->size() - 20);
            return static_cast<float>((*history)[start_idx + idx].health_score);
        }, &history_data_, std::min((int)history_data_.size(), 20), 0, 0.0f, 1.0f, ImVec2(chart_width, 40));
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
}

// =============================================================================
// MLTrainingInterface Implementation
// =============================================================================

MLTrainingInterface::MLTrainingInterface() {
    LOG_INFO("ML training interface initialized");
}

MLTrainingInterface::~MLTrainingInterface() {
    LOG_INFO("ML training interface destroyed");
}

void MLTrainingInterface::render() {
    if (ImGui::Begin("ML Model Training")) {
        // Training controls
        render_training_controls();

        ImGui::Separator();

        // Active jobs panel
        render_active_jobs_panel();

        ImGui::Separator();

        // Job details
        if (get_selected_job()) {
            render_job_details_panel();
        }

        ImGui::Separator();

        // Performance metrics
        render_performance_metrics();
    }
    ImGui::End();
}

void MLTrainingInterface::add_training_job(const TrainingJob& job) {
    training_jobs_[job.job_id] = job;
    LOG_INFO("Added training job: " + job.name);
}

void MLTrainingInterface::update_training_job(const std::string& job_id, int processed_samples,
                                             double current_loss, double accuracy) {
    auto it = training_jobs_.find(job_id);
    if (it != training_jobs_.end()) {
        it->second.processed_samples = processed_samples;
        it->second.current_loss = current_loss;
        it->second.accuracy = accuracy;

        // Update estimated completion
        auto elapsed = std::chrono::system_clock::now() - it->second.start_time;
        double progress = static_cast<double>(processed_samples) / it->second.total_samples;
        auto total_estimated = elapsed / progress;
        it->second.estimated_completion = it->second.start_time + total_estimated;
    }
}

void MLTrainingInterface::complete_training_job(const std::string& job_id) {
    auto it = training_jobs_.find(job_id);
    if (it != training_jobs_.end()) {
        it->second.is_completed = true;
        it->second.is_running = false;
        LOG_INFO("Training job completed: " + it->second.name);
    }
}

void MLTrainingInterface::cancel_training_job(const std::string& job_id) {
    auto it = training_jobs_.find(job_id);
    if (it != training_jobs_.end()) {
        it->second.is_cancelled = true;
        it->second.is_running = false;
        LOG_INFO("Training job cancelled: " + it->second.name);
    }
}

void MLTrainingInterface::render_training_controls() {
    ImGui::Text("Training Configuration");
    ImGui::SameLine();
    if (ImGui::Button("Start New Job")) {
        // Open new job dialog
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto-refresh", &auto_refresh_);
    ImGui::SameLine();
    ImGui::Text("Interval: %ds", refresh_interval_seconds_);

    ImGui::SameLine();
    if (ImGui::Button("Refresh All")) {
        // Refresh all job statuses
    }
}

void MLTrainingInterface::render_active_jobs_panel() {
    ImGui::Text("Active Training Jobs");

    if (ImGui::BeginListBox("##ActiveJobs", ImVec2(-1, 150))) {
        for (const auto& [job_id, job] : training_jobs_) {
            if (job.is_running || (!job.is_completed && !job.is_cancelled)) {
                std::string label = job.name + " (" + job_id + ")";
                bool selected = (selected_job_id_ == job_id);

                if (ImGui::Selectable(label.c_str(), selected)) {
                    selected_job_id_ = job_id;
                }
            }
        }
        ImGui::EndListBox();
    }

    if (show_completed_jobs_) {
        ImGui::Checkbox("Show Completed Jobs", &show_completed_jobs_);
        if (show_completed_jobs_) {
            render_job_queue();
        }
    }
}

void MLTrainingInterface::render_job_details_panel() {
    auto* job = get_selected_job();
    if (!job) return;

    ImGui::Text("Job Details: %s", job->name.c_str());
    ImGui::Text("Description: %s", job->description.c_str());

    render_progress_bar(*job);

    ImGui::Text("Loss: %.4f", job->current_loss);
    ImGui::Text("Accuracy: %.2f%%", job->accuracy * 100);

    if (job->is_running) {
        ImGui::Text("Status: Running");
    } else if (job->is_completed) {
        ImGui::Text("Status: Completed");
    } else if (job->is_cancelled) {
        ImGui::Text("Status: Cancelled");
    } else {
        ImGui::Text("Status: Pending");
    }

    if (job->is_running) {
        ImGui::SameLine();
        if (ImGui::Button("Cancel Job")) {
            cancel_training_job(job->job_id);
        }
    }
}

void MLTrainingInterface::render_performance_metrics() {
    ImGui::Text("Performance Metrics");

    auto* job = get_selected_job();
    if (job) {
        if (show_job_details_) {
            render_accuracy_chart(*job);
            render_loss_chart(*job);
        }
    }
}

MLTrainingInterface::TrainingJob* MLTrainingInterface::get_selected_job() {
    auto it = training_jobs_.find(selected_job_id_);
    return it != training_jobs_.end() ? &it->second : nullptr;
}

void MLTrainingInterface::render_progress_bar(const TrainingJob& job) {
    ImGui::Text("Progress:");
    ImGui::SameLine();
    float progress = job.total_samples > 0 ? static_cast<float>(job.processed_samples) / job.total_samples : 0.0f;
    ImGui::ProgressBar(progress, ImVec2(200, 0));
    ImGui::SameLine();
    ImGui::Text("%d/%d samples", job.processed_samples, job.total_samples);
}

void MLTrainingInterface::render_accuracy_chart(const TrainingJob& job) {
    ImGui::Text("Accuracy Trend");
    // Placeholder for accuracy chart
    ImGui::Text("%.2f%%", job->accuracy * 100);
}

void MLTrainingInterface::render_loss_chart(const TrainingJob& job) {
    ImGui::Text("Loss Trend");
    // Placeholder for loss chart
    ImGui::Text("%.4f", job->current_loss);
}

void MLTrainingInterface::render_job_queue() {
    ImGui::Text("Completed Jobs");
    if (ImGui::BeginListBox("##CompletedJobs", ImVec2(-1, 100))) {
        for (const auto& [job_id, job] : training_jobs_) {
            if (job.is_completed || job.is_cancelled) {
                std::string label = job.name + " (" + job_id + ")";
                if (ImGui::Selectable(label.c_str(), (selected_job_id_ == job_id))) {
                    selected_job_id_ = job_id;
                }
            }
        }
        ImGui::EndListBox();
    }
}

// =============================================================================
// MLOptimizationWizard Implementation
// =============================================================================

MLOptimizationWizard::MLOptimizationWizard() {
    LOG_INFO("ML optimization wizard initialized");
}

MLOptimizationWizard::~MLOptimizationWizard() {
    LOG_INFO("ML optimization wizard destroyed");
}

void MLOptimizationWizard::render() {
    if (!is_active_) return;

    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("ML Optimization Wizard", &is_active_)) {
        // Wizard header
        ImGui::Text("Step %d/%d: %s",
                   static_cast<int>(current_step_) + 1,
                   static_cast<int>(WizardStep::EXECUTION) + 1,
                   get_step_title(current_step_).c_str());

        ImGui::Text("%s", get_step_description(current_step_).c_str());
        ImGui::Separator();
        ImGui::Spacing();

        // Render current step
        switch (current_step_) {
            case WizardStep::INTRODUCTION:
                render_introduction_step();
                break;
            case WizardStep::MESH_ANALYSIS:
                render_mesh_analysis_step();
                break;
            case WizardStep::MATERIAL_SELECTION:
                render_material_selection_step();
                break;
            case WizardStep::PRINTER_SELECTION:
                render_printer_selection_step();
                break;
            case WizardStep::OPTIMIZATION_GOALS:
                render_optimization_goals_step();
                break;
            case WizardStep::PARAMETER_PREVIEW:
                render_parameter_preview_step();
                break;
            case WizardStep::EXECUTION:
                render_execution_step();
                break;
        }

        ImGui::Separator();
        ImGui::Spacing();

        // Navigation buttons
        render_navigation_buttons();
    }
    ImGui::End();
}

void MLOptimizationWizard::start_wizard() {
    is_active_ = true;
    current_step_ = WizardStep::INTRODUCTION;
    has_completed_request_ = false;
    current_request_ = OptimizationRequest{};
    LOG_INFO("ML optimization wizard started");
}

void MLOptimizationWizard::stop_wizard() {
    is_active_ = false;
    LOG_INFO("ML optimization wizard stopped");
}

void MLOptimizationWizard::render_introduction_step() {
    ImGui::Text("Welcome to the ML Optimization Wizard!");
    ImGui::Text("This wizard will guide you through optimizing your 3D print");
    ImGui::Text("parameters using machine learning for the best results.");

    ImGui::Spacing();
    ImGui::Text("The wizard will:");
    ImGui::BulletText("Analyze your 3D model geometry");
    ImGui::BulletText("Consider material properties");
    ImGui::BulletText("Account for printer capabilities");
    ImGui::BulletText("Optimize for your specific goals");
    ImGui::BulletText("Generate optimal print parameters");

    ImGui::Spacing();
    if (ImGui::Button("Get Started")) {
        next_step();
    }
}

void MLOptimizationWizard::render_mesh_analysis_step() {
    ImGui::Text("Mesh Analysis");
    ImGui::Text("Please provide the path to your 3D model file:");

    static char mesh_path[256] = "";
    ImGui::InputText("##MeshPath", mesh_path, sizeof(mesh_path));
    ImGui::SameLine();
    if (ImGui::Button("Browse")) {
        // Open file browser
    }

    ImGui::Spacing();
    ImGui::Text("Analysis Results:");

    // Simulated analysis results
    ImGui::Text("• Model complexity: Medium");
    ImGui::Text("• Estimated print time: 3.5 hours");
    ImGui::Text("• Material usage: 85g");
    ImGui::Text("• Support required: Yes (15% of volume)");

    current_request_.mesh_path = mesh_path;
}

void MLOptimizationWizard::render_material_selection_step() {
    ImGui::Text("Material Selection");
    ImGui::Text("Select the material you'll be using for this print:");

    if (ImGui::BeginListBox("##MaterialSelection", ImVec2(-1, 150))) {
        for (const auto& material : available_materials_) {
            bool selected = (current_request_.material_type == material);
            if (ImGui::Selectable(material.c_str(), selected)) {
                current_request_.material_type = material;
            }
        }
        ImGui::EndListBox();
    }

    ImGui::Spacing();
    ImGui::Text("Selected: %s", current_request_.material_type.c_str());
}

void MLOptimizationWizard::render_printer_selection_step() {
    ImGui::Text("Printer Selection");
    ImGui::Text("Select your printer model:");

    if (ImGui::BeginListBox("##PrinterSelection", ImVec2(-1, 150))) {
        for (const auto& printer : available_printers_) {
            bool selected = (current_request_.printer_model == printer);
            if (ImGui::Selectable(printer.c_str(), selected)) {
                current_request_.printer_model = printer;
            }
        }
        ImGui::EndListBox();
    }

    ImGui::Spacing();
    ImGui::Text("Selected: %s", current_request_.printer_model.c_str());
}

void MLOptimizationWizard::render_optimization_goals_step() {
    ImGui::Text("Optimization Goals");
    ImGui::Text("What are your primary goals for this print?");

    ImGui::Spacing();
    render_goal_weight_sliders();

    ImGui::Spacing();
    ImGui::Text("Specific Goals:");
    for (const auto& goal : optimization_goals_) {
        bool selected = std::find(current_request_.optimization_goals.begin(),
                                current_request_.optimization_goals.end(), goal) !=
                       current_request_.optimization_goals.end();

        if (ImGui::Checkbox(goal.c_str(), &selected)) {
            if (selected) {
                current_request_.optimization_goals.push_back(goal);
            } else {
                auto it = std::find(current_request_.optimization_goals.begin(),
                                  current_request_.optimization_goals.end(), goal);
                if (it != current_request_.optimization_goals.end()) {
                    current_request_.optimization_goals.erase(it);
                }
            }
        }
    }

    ImGui::Spacing();
    ImGui::Checkbox("Allow adaptive optimization during print", &current_request_.allow_adaptation);
}

void MLOptimizationWizard::render_parameter_preview_step() {
    ImGui::Text("Optimized Parameters Preview");
    ImGui::Text("Based on your settings, here are the recommended parameters:");

    ImGui::Spacing();
    render_parameter_preview_table();

    ImGui::Spacing();
    ImGui::Text("These parameters are optimized for:");
    ImGui::BulletText("Print quality and success rate");
    ImGui::BulletText("Material compatibility");
    ImGui::BulletText("Printer capabilities");
    ImGui::BulletText("Your specified goals");
}

void MLOptimizationWizard::render_execution_step() {
    ImGui::Text("Ready to Optimize!");
    ImGui::Text("Review your optimization request:");

    ImGui::Spacing();
    render_execution_summary();

    ImGui::Spacing();
    ImGui::Text("Click 'Start Optimization' to begin the ML-powered optimization process.");

    ImGui::Spacing();
    if (ImGui::Button("Start Optimization")) {
        complete_wizard();
    }
    ImGui::SameLine();
    if (ImGui::Button("Back")) {
        previous_step();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        stop_wizard();
    }
}

void MLOptimizationWizard::render_navigation_buttons() {
    if (current_step_ > WizardStep::INTRODUCTION) {
        if (ImGui::Button("Previous")) {
            previous_step();
        }
        ImGui::SameLine();
    }

    if (current_step_ < WizardStep::EXECUTION) {
        if (ImGui::Button("Next")) {
            next_step();
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        stop_wizard();
    }
}

void MLOptimizationWizard::next_step() {
    if (current_step_ < WizardStep::EXECUTION) {
        current_step_ = static_cast<WizardStep>(static_cast<int>(current_step_) + 1);
    }
}

void MLOptimizationWizard::previous_step() {
    if (current_step_ > WizardStep::INTRODUCTION) {
        current_step_ = static_cast<WizardStep>(static_cast<int>(current_step_) - 1);
    }
}

void MLOptimizationWizard::complete_wizard() {
    has_completed_request_ = true;
    stop_wizard();
    LOG_INFO("ML optimization wizard completed");
}

void MLOptimizationWizard::render_goal_weight_sliders() {
    ImGui::Text("Optimization Weights:");

    ImGui::Text("Quality:");
    ImGui::SameLine();
    ImGui::SliderFloat("##QualityWeight", &current_request_.quality_weight, 0.0f, 1.0f, "%.2f");

    ImGui::Text("Speed:");
    ImGui::SameLine();
    ImGui::SliderFloat("##SpeedWeight", &current_request_.speed_weight, 0.0f, 1.0f, "%.2f");

    ImGui::Text("Material Efficiency:");
    ImGui::SameLine();
    ImGui::SliderFloat("##MaterialWeight", &current_request_.material_weight, 0.0f, 1.0f, "%.2f");

    // Normalize weights
    double total = current_request_.quality_weight + current_request_.speed_weight + current_request_.material_weight;
    if (total > 0) {
        current_request_.quality_weight /= total;
        current_request_.speed_weight /= total;
        current_request_.material_weight /= total;
    }
}

void MLOptimizationWizard::render_parameter_preview_table() {
    // Simulated optimized parameters
    std::vector<std::tuple<std::string, std::string, std::string>> params = {
        {"Layer Height", "0.15 mm", "Optimal for detail"},
        {"Nozzle Temperature", "205°C", "Material-specific"},
        {"Bed Temperature", "60°C", "Good adhesion"},
        {"Print Speed", "45 mm/s", "Balanced speed"},
        {"Support Density", "15%", "Minimal supports"},
        {"Infill Pattern", "Gyroid", "Strength optimized"}
    };

    if (ImGui::BeginTable("##ParameterTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Parameter");
        ImGui::TableSetupColumn("Value");
        ImGui::TableSetupColumn("Note");
        ImGui::TableHeadersRow();

        for (const auto& [param, value, note] : params) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%s", param.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%s", value.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%s", note.c_str());
        }

        ImGui::EndTable();
    }
}

void MLOptimizationWizard::render_execution_summary() {
    ImGui::Text("• Model: %s", current_request_.mesh_path.c_str());
    ImGui::Text("• Material: %s", current_request_.material_type.c_str());
    ImGui::Text("• Printer: %s", current_request_.printer_model.c_str());
    ImGui::Text("• Goals: %s", current_request_.optimization_goals.empty() ? "Balanced" : current_request_.optimization_goals[0].c_str());
    ImGui::Text("• Adaptive Optimization: %s", current_request_.allow_adaptation ? "Enabled" : "Disabled");
}

std::string MLOptimizationWizard::get_step_title(WizardStep step) const {
    switch (step) {
        case WizardStep::INTRODUCTION: return "Introduction";
        case WizardStep::MESH_ANALYSIS: return "Mesh Analysis";
        case WizardStep::MATERIAL_SELECTION: return "Material Selection";
        case WizardStep::PRINTER_SELECTION: return "Printer Selection";
        case WizardStep::OPTIMIZATION_GOALS: return "Optimization Goals";
        case WizardStep::PARAMETER_PREVIEW: return "Parameter Preview";
        case WizardStep::EXECUTION: return "Execution";
        default: return "Unknown";
    }
}

std::string MLOptimizationWizard::get_step_description(WizardStep step) const {
    switch (step) {
        case WizardStep::INTRODUCTION:
            return "Learn how ML optimization can improve your prints";
        case WizardStep::MESH_ANALYSIS:
            return "Analyze your 3D model for optimization opportunities";
        case WizardStep::MATERIAL_SELECTION:
            return "Choose the printing material for optimal results";
        case WizardStep::PRINTER_SELECTION:
            return "Select your printer model for compatibility";
        case WizardStep::OPTIMIZATION_GOALS:
            return "Define what matters most for this print";
        case WizardStep::PARAMETER_PREVIEW:
            return "Review the ML-optimized print parameters";
        case WizardStep::EXECUTION:
            return "Apply the optimized parameters to your print";
        default:
            return "";
    }
}

// =============================================================================
// MLAnalyticsDashboard Implementation
// =============================================================================

MLAnalyticsDashboard::MLAnalyticsDashboard() {
    LOG_INFO("ML analytics dashboard initialized");
}

MLAnalyticsDashboard::~MLAnalyticsDashboard() {
    LOG_INFO("ML analytics dashboard destroyed");
}

void MLAnalyticsDashboard::render() {
    if (ImGui::Begin("ML Analytics Dashboard")) {
        // Time range selector
        ImGui::Text("Time Range:");
        ImGui::SameLine();
        const char* time_ranges[] = {"7 days", "30 days", "90 days", "1 year"};
        static int current_time_range = 1; // 30 days
        if (ImGui::Combo("##TimeRange", &current_time_range, time_ranges, IM_ARRAYSIZE(time_ranges))) {
            time_range_days_ = 7 * static_cast<int>(std::pow(3, current_time_range));
        }

        ImGui::SameLine();
        if (ImGui::Button("Refresh")) {
            // Refresh analytics data
        }

        ImGui::Separator();
        ImGui::Spacing();

        // Overview panel
        render_overview_panel();

        ImGui::Separator();
        ImGui::Spacing();

        // Charts and statistics
        if (show_quality_trends_) {
            render_quality_trends_panel();
        }

        if (show_usage_statistics_) {
            render_usage_statistics_panel();
        }

        if (show_performance_metrics_) {
            render_performance_metrics_panel();
        }

        if (show_issue_analysis_) {
            render_issue_analysis_panel();
        }

        ImGui::Separator();
        ImGui::Spacing();

        // Export controls
        render_export_controls();
    }
    ImGui::End();
}

void MLAnalyticsDashboard::update_analytics(const AnalyticsData& data) {
    analytics_data_ = data;
    analytics_data_.last_update = std::chrono::system_clock::now();
}

void MLAnalyticsDashboard::render_overview_panel() {
    ImGui::Text("Overview");
    if (ImGui::BeginChild("Overview", ImVec2(0, 100), true)) {
        ImGui::Columns(4, "OverviewColumns", false);

        ImGui::Text("Total Prints");
        ImGui::Text("%d", analytics_data_.total_prints_analyzed);
        ImGui::NextColumn();

        ImGui::Text("Avg Quality");
        ImGui::Text("%.1f%%", analytics_data_.average_quality_score * 100);
        ImGui::NextColumn();

        ImGui::Text("Success Rate");
        ImGui::Text("%.1f%%", analytics_data_.average_success_rate * 100);
        ImGui::NextColumn();

        ImGui::Text("Failures Prevented");
        ImGui::Text("%d", analytics_data_.total_failures_prevented);
        ImGui::Columns();
    }
    ImGui::EndChild();
}

void MLAnalyticsDashboard::render_quality_trends_panel() {
    ImGui::Text("Quality Trends");
    if (ImGui::BeginChild("QualityTrends", ImVec2(0, 200), true)) {
        render_quality_trend_chart();
    }
    ImGui::EndChild();
}

void MLAnalyticsDashboard::render_usage_statistics_panel() {
    ImGui::Text("Usage Statistics");
    if (ImGui::BeginChild("UsageStats", ImVec2(0, 200), true)) {
        ImGui::Columns(2, "UsageColumns", false);

        render_usage_pie_chart(analytics_data_.material_usage, "Materials");
        ImGui::NextColumn();

        render_usage_pie_chart(analytics_data_.printer_usage, "Printers");
        ImGui::Columns();
    }
    ImGui::EndChild();
}

void MLAnalyticsDashboard::render_performance_metrics_panel() {
    ImGui::Text("Performance Metrics");
    if (ImGui::BeginChild("PerformanceMetrics", ImVec2(0, 150), true)) {
        render_performance_bar_chart();
    }
    ImGui::EndChild();
}

void MLAnalyticsDashboard::render_issue_analysis_panel() {
    ImGui::Text("Issue Analysis");
    if (ImGui::BeginChild("IssueAnalysis", ImVec2(0, 150), true)) {
        render_issue_distribution_chart();
    }
    ImGui::EndChild();
}

void MLAnalyticsDashboard::render_quality_trend_chart() {
    if (analytics_data_.quality_trend.empty()) {
        ImGui::Text("No quality trend data available");
        return;
    }

    // Simple line chart for quality trends
    float chart_width = ImGui::GetContentRegionAvail().x;
    float chart_height = 150.0f;

    ImGui::PushStyleColor(ImGuiCol_PlotLines, (ImVec4)ImColor(0.2f, 0.8f, 0.2f));
    ImGui::PlotLines("##QualityTrend",
                     [](void* data, int idx) {
                         auto* trend = static_cast<std::vector<double>*>(data);
                         return static_cast<float>((*trend)[idx]);
                     },
                     &analytics_data_.quality_trend,
                     analytics_data_.quality_trend.size(),
                     0, NULL, 0.0f, 1.0f, ImVec2(chart_width, chart_height));
    ImGui::PopStyleColor();
}

void MLAnalyticsDashboard::render_usage_pie_chart(const std::map<std::string, int>& data, const std::string& title) {
    ImGui::Text("%s", title.c_str());

    if (data.empty()) {
        ImGui::Text("No data available");
        return;
    }

    // Simple bar chart instead of pie chart (easier with ImGui)
    int total = 0;
    for (const auto& [key, value] : data) {
        total += value;
    }

    float max_bar_width = 100.0f;
    for (const auto& [key, value] : data) {
        float percentage = static_cast<float>(value) / total;
        float bar_width = percentage * max_bar_width;

        ImGui::Text("%s", key.c_str());
        ImGui::SameLine();
        ImGui::ProgressBar(percentage, ImVec2(bar_width, 0));
        ImGui::SameLine();
        ImGui::Text("%.1f%%", percentage * 100);
    }
}

void MLAnalyticsDashboard::render_performance_bar_chart() {
    // Simulated performance metrics
    std::vector<std::pair<std::string, double>> metrics = {
        {"Quality Score", analytics_data_.average_quality_score},
        {"Success Rate", analytics_data_.average_success_rate},
        {"Parameter Optimization", 0.85},
        {"Failure Detection", 0.78}
    };

    for (const auto& [name, value] : metrics) {
        ImGui::Text("%s:", name.c_str());
        ImGui::SameLine();
        ImGui::ProgressBar(static_cast<float>(value), ImVec2(150, 0));
        ImGui::SameLine();
        ImGui::Text("%.1f%%", value * 100);
    }
}

void MLAnalyticsDashboard::render_issue_distribution_chart() {
    ImGui::Text("Top Issues:");
    for (size_t i = 0; i < analytics_data_.top_issues.size() && i < 5; ++i) {
        ImGui::BulletText("%s", analytics_data_.top_issues[i].c_str());
    }
}

void MLAnalyticsDashboard::render_export_controls() {
    ImGui::Text("Export Analytics");
    ImGui::SameLine();
    if (ImGui::Button("Export CSV")) {
        export_analytics_report("csv");
    }
    ImGui::SameLine();
    if (ImGui::Button("Export JSON")) {
        export_analytics_report("json");
    }
    ImGui::SameLine();
    if (ImGui::Button("Export PDF")) {
        export_analytics_report("pdf");
    }
}

void MLAnalyticsDashboard::export_analytics_report(const std::string& format) {
    LOG_INFO("Exporting analytics report in " + format + " format");
    // In a real implementation, this would generate and save the report
}

void MLRealTimeMonitor::render_alert_item(const std::string& alert, double severity) {
    ImColor alert_color;
    if (severity >= 0.8) {
        alert_color = ImColor(0.8f, 0.2f, 0.2f); // Red
    } else if (severity >= 0.6) {
        alert_color = ImColor(1.0f, 0.8f, 0.2f); // Yellow
    } else {
        alert_color = ImColor(0.2f, 0.8f, 0.2f); // Green
    }

    ImGui::PushStyleColor(ImGuiCol_Text, alert_color.Value);
    ImGui::Text("• %s", alert.c_str());
    ImGui::PopStyleColor();
}

} // namespace ui
} // namespace turbo_snail