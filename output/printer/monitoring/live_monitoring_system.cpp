#include "live_monitoring_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/config.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <regex>
#include <curl/curl.h>
#include <opencv2/opencv.hpp>

namespace turbo_snail::printer::monitoring {

// Singleton instance
LiveMonitoringSystem& LiveMonitoringSystem::instance() {
    static LiveMonitoringSystem instance;
    return instance;
}

// Initialize the monitoring system
void LiveMonitoringSystem::initialize(const MonitoringConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Initialize libcurl for webcam access
    curl_global_init(CURL_GLOBAL_DEFAULT);

    Logging::get().info("Live monitoring system initialized");
}

// Shutdown the monitoring system
void LiveMonitoringSystem::shutdown() {
    // Stop all monitoring threads
    std::lock_guard<std::mutex> lock(states_mutex_);
    for (auto& [printer_id, state] : monitoring_states_) {
        if (state->active) {
            stop_monitoring(printer_id);
        }
    }

    // Cleanup libcurl
    curl_global_cleanup();

    Logging::get().info("Live monitoring system shutdown complete");
}

// Start monitoring a printer
bool LiveMonitoringSystem::start_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(states_mutex_);

    if (monitoring_states_.find(printer_id) != monitoring_states_.end()) {
        if (monitoring_states_[printer_id]->active) {
            Logging::get().warning("Printer {} is already being monitored", printer_id);
            return true;
        }
    }

    // Create monitoring state
    auto state = std::make_unique<PrinterMonitoringState>();
    state->printer_id = printer_id;
    state->active = true;
    state->running = true;
    state->stats.monitoring_start_time = std::chrono::system_clock::now();

    // Get printer interface from connection manager
    // Note: This would need to be integrated with your existing connection manager
    // state->printer_interface = PrinterConnectionManager::instance().get_printer_interface(printer_id);

    monitoring_states_[printer_id] = std::move(state);

    // Start monitoring threads
    start_monitoring_threads(printer_id);

    Logging::get().info("Started monitoring printer {}", printer_id);
    if (status_callback_) {
        status_callback_(printer_id, "Monitoring started");
    }

    return true;
}

// Stop monitoring a printer
void LiveMonitoringSystem::stop_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(states_mutex_);

    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        auto& state = it->second;

        if (state->active) {
            state->running = false;
            state->active = false;

            // Wait for threads to finish
            if (state->status_thread.joinable()) {
                state->status_thread.join();
            }
            if (state->temperature_thread.joinable()) {
                state->temperature_thread.join();
            }
            if (state->metrics_thread.joinable()) {
                state->metrics_thread.join();
            }
            if (state->webcam_thread.joinable()) {
                state->webcam_thread.join();
            }

            Logging::get().info("Stopped monitoring printer {}", printer_id);
            if (status_callback_) {
                status_callback_(printer_id, "Monitoring stopped");
            }
        }
    }
}

// Check if printer is being monitored
bool LiveMonitoringSystem::is_monitoring(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    return it != monitoring_states_.end() && it->second->active;
}

// Get current temperature data
TemperatureData LiveMonitoringSystem::get_current_temperature(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        return it->second->current_temperature;
    }
    return TemperatureData{};
}

// Get print progress
PrintProgress LiveMonitoringSystem::get_print_progress(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        return it->second->current_progress;
    }
    return PrintProgress{};
}

// Get current metrics
PrinterMetrics LiveMonitoringSystem::get_current_metrics(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        return it->second->current_metrics;
    }
    return PrinterMetrics{};
}

// Get temperature history
std::vector<TemperatureData> LiveMonitoringSystem::get_temperature_history(
    const std::string& printer_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return {};
    }

    std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
    const auto& history = it->second->temperature_history;

    std::vector<TemperatureData> filtered;
    std::copy_if(history.begin(), history.end(), std::back_inserter(filtered),
        [start, end](const TemperatureData& data) {
            return data.timestamp >= start && data.timestamp <= end;
        });

    return filtered;
}

// Enable/disable webcam
bool LiveMonitoringSystem::enable_webcam(const std::string& printer_id, bool enable) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return false;
    }

    // In a real implementation, this would control webcam access
    Logging::get().info("Webcam {} for printer {}", enable ? "enabled" : "disabled", printer_id);
    return true;
}

// Get latest webcam frame
WebcamFrame LiveMonitoringSystem::get_latest_webcam_frame(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return WebcamFrame{};
    }

    // In a real implementation, this would return the latest captured frame
    return WebcamFrame{};
}

// Start timelapse recording
bool LiveMonitoringSystem::start_timelapse(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return false;
    }

    Logging::get().info("Started timelapse recording for printer {}", printer_id);
    return true;
}

// Stop timelapse recording
void LiveMonitoringSystem::stop_timelapse(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        Logging::get().info("Stopped timelapse recording for printer {}", printer_id);
    }
}

// Check if timelapse is recording
bool LiveMonitoringSystem::is_timelapse_recording(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    return it != monitoring_states_.end(); // Simplified for demo
}

// Get active alerts
std::vector<Alert> LiveMonitoringSystem::get_active_alerts(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return {};
    }

    std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
    std::vector<Alert> active_alerts;
    std::copy_if(it->second->alerts.begin(), it->second->alerts.end(),
                 std::back_inserter(active_alerts),
                 [](const Alert& alert) { return !alert.acknowledged; });

    return active_alerts;
}

// Get alert history
std::vector<Alert> LiveMonitoringSystem::get_alert_history(
    const std::string& printer_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return {};
    }

    std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
    const auto& alerts = it->second->alerts;

    std::vector<Alert> filtered;
    std::copy_if(alerts.begin(), alerts.end(), std::back_inserter(filtered),
        [start, end](const Alert& alert) {
            return alert.timestamp >= start && alert.timestamp <= end;
        });

    return filtered;
}

// Acknowledge alert
void LiveMonitoringSystem::acknowledge_alert(const std::string& printer_id, size_t alert_index) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        if (alert_index < it->second->alerts.size()) {
            it->second->alerts[alert_index].acknowledged = true;
        }
    }
}

// Get monitoring statistics
LiveMonitoringSystem::MonitoringStats LiveMonitoringSystem::get_statistics(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        return it->second->stats;
    }
    return MonitoringStats{};
}

// Export temperature data
bool LiveMonitoringSystem::export_temperature_data(const std::string& printer_id,
                                                   const std::string& filename,
                                                   const std::string& format) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return false;
    }

    std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
    const auto& data = it->second->temperature_history;

    if (format == "csv") {
        return export_to_csv(data, filename);
    } else if (format == "json") {
        return export_to_json(data, filename);
    }

    return false;
}

// Run health check
bool LiveMonitoringSystem::run_health_check(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return false;
    }

    // Simplified health check - in real implementation would perform comprehensive tests
    double health_score = calculate_health_score(*it->second);

    Logging::get().info("Health check for printer {}: Score {:.1f}%", printer_id, health_score);
    return health_score >= 70.0; // Pass if score >= 70%
}

// Get health issues
std::vector<std::string> LiveMonitoringSystem::get_health_issues(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it == monitoring_states_.end()) {
        return {};
    }

    std::vector<std::string> issues;
    const auto& metrics = it->second->current_metrics;

    if (metrics.cpu_usage_percent > 80.0) {
        issues.push_back("High CPU usage");
    }
    if (metrics.memory_usage_percent > 80.0) {
        issues.push_back("High memory usage");
    }
    if (metrics.network_latency_ms > 500.0) {
        issues.push_back("High network latency");
    }
    if (metrics.connection_quality < 70) {
        issues.push_back("Poor connection quality");
    }

    return issues;
}

// Get health score
double LiveMonitoringSystem::get_health_score(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        return calculate_health_score(*it->second);
    }
    return 0.0;
}

// Start monitoring threads
void LiveMonitoringSystem::start_monitoring_threads(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];

    // Start status monitoring thread
    state->status_thread = std::thread(&LiveMonitoringSystem::status_monitoring_thread, this, printer_id);

    // Start temperature monitoring thread
    state->temperature_thread = std::thread(&LiveMonitoringSystem::temperature_monitoring_thread, this, printer_id);

    // Start metrics monitoring thread
    state->metrics_thread = std::thread(&LiveMonitoringSystem::metrics_monitoring_thread, this, printer_id);

    // Start webcam thread if enabled
    if (config_.enable_webcam) {
        state->webcam_thread = std::thread(&LiveMonitoringSystem::webcam_monitoring_thread, this, printer_id);
    }
}

// Stop monitoring threads
void LiveMonitoringSystem::stop_monitoring_threads(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];
    state->running = false;

    // Notify all threads to wake up
    // (In real implementation, you'd use condition variables)
}

// Status monitoring thread
void LiveMonitoringSystem::status_monitoring_thread(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];

    while (state->running) {
        try {
            // Get printer status
            if (state->printer_interface && state->printer_interface->is_connected()) {
                auto status = state->printer_interface->get_status();

                // Update progress data
                PrintProgress progress;
                progress.completion_percent = status.print_progress_percent;
                progress.current_layer = status.current_layer;
                progress.total_layers = status.total_layers;
                progress.time_elapsed_seconds = status.print_time_elapsed_seconds;
                progress.time_remaining_seconds = status.print_time_remaining_seconds;
                progress.print_speed_mm_per_s = status.current_speed_mm_per_s;
                progress.flow_rate_percent = status.current_flow_percent;

                update_progress_data(printer_id, progress);

                // Update statistics
                state->stats.total_updates_received++;
                state->stats.last_update_time = std::chrono::system_clock::now();
            }

            std::this_thread::sleep_for(config_.status_update_interval);

        } catch (const std::exception& e) {
            Logging::get().error("Status monitoring error for printer {}: {}", printer_id, e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

// Temperature monitoring thread
void LiveMonitoringSystem::temperature_monitoring_thread(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];

    while (state->running) {
        try {
            // Get temperature data
            if (state->printer_interface && state->printer_interface->is_connected()) {
                auto status = state->printer_interface->get_status();

                TemperatureData temp_data;
                temp_data.nozzle_temp = status.extruder_temperatures[0];
                temp_data.nozzle_target = status.extruder_target_temperatures[0];
                temp_data.bed_temp = status.bed_temperature;
                temp_data.bed_target = status.bed_target_temperature;
                temp_data.chamber_temp = status.chamber_temperature;
                temp_data.timestamp = std::chrono::system_clock::now();

                update_temperature_data(printer_id, temp_data);

                // Check for temperature alerts
                check_temperature_alerts(printer_id, temp_data);
            }

            std::this_thread::sleep_for(config_.temperature_update_interval);

        } catch (const std::exception& e) {
            Logging::get().error("Temperature monitoring error for printer {}: {}", printer_id, e.what());
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
}

// Metrics monitoring thread
void LiveMonitoringSystem::metrics_monitoring_thread(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];

    while (state->running) {
        try {
            // Calculate metrics
            PrinterMetrics metrics;
            metrics.timestamp = std::chrono::system_clock::now();

            // Simulate metrics calculation
            metrics.cpu_usage_percent = 25.0 + (rand() % 30); // 25-55%
            metrics.memory_usage_percent = 40.0 + (rand() % 20); // 40-60%
            metrics.network_latency_ms = 10.0 + (rand() % 50); // 10-60ms
            metrics.command_success_rate = 98.0 + (rand() % 2); // 98-100%
            metrics.connection_quality = 85 + (rand() % 15); // 85-100
            metrics.power_consumption_watts = 150 + (rand() % 100); // 150-250W

            update_metrics_data(printer_id, metrics);

            // Check for metrics alerts
            check_metrics_alerts(printer_id, metrics);

            std::this_thread::sleep_for(config_.metrics_update_interval);

        } catch (const std::exception& e) {
            Logging::get().error("Metrics monitoring error for printer {}: {}", printer_id, e.what());
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
}

// Webcam monitoring thread
void LiveMonitoringSystem::webcam_monitoring_thread(const std::string& printer_id) {
    auto& state = monitoring_states_[printer_id];

    while (state->running) {
        try {
            if (!config_.webcam_url.empty() && is_webcam_url_valid(config_.webcam_url)) {
                // Capture webcam frame
                WebcamFrame frame;
                // In real implementation, this would capture from webcam
                // frame = capture_webcam_frame(config_.webcam_url);

                if (webcam_callback_) {
                    webcam_callback_(printer_id, frame);
                }

                state->stats.webcam_frames_processed++;
            }

            std::this_thread::sleep_for(config_.webcam_update_interval);

        } catch (const std::exception& e) {
            Logging::get().error("Webcam monitoring error for printer {}: {}", printer_id, e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

// Update temperature data
void LiveMonitoringSystem::update_temperature_data(const std::string& printer_id, const TemperatureData& data) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        it->second->current_temperature = data;
        it->second->temperature_history.push_back(data);

        // Cleanup old data
        if (it->second->temperature_history.size() > 10000) { // Limit history size
            it->second->temperature_history.erase(
                it->second->temperature_history.begin(),
                it->second->temperature_history.begin() + 1000
            );
        }

        if (temperature_callback_) {
            temperature_callback_(printer_id, data);
        }
    }
}

// Update progress data
void LiveMonitoringSystem::update_progress_data(const std::string& printer_id, const PrintProgress& progress) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        it->second->current_progress = progress;

        if (progress_callback_) {
            progress_callback_(printer_id, progress);
        }
    }
}

// Update metrics data
void LiveMonitoringSystem::update_metrics_data(const std::string& printer_id, const PrinterMetrics& metrics) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);
        it->second->current_metrics = metrics;
        it->second->metrics_history.push_back(metrics);

        // Cleanup old data
        if (it->second->metrics_history.size() > 1000) { // Limit history size
            it->second->metrics_history.erase(
                it->second->metrics_history.begin(),
                it->second->metrics_history.begin() + 100
            );
        }

        if (metrics_callback_) {
            metrics_callback_(printer_id, metrics);
        }
    }
}

// Check temperature alerts
void LiveMonitoringSystem::check_temperature_alerts(const std::string& printer_id, const TemperatureData& temp) {
    if (temp.nozzle_temp > config_.max_temperature_c) {
        generate_alert(printer_id, Alert::Severity::ERROR, "Temperature",
                      "Nozzle temperature too high", "Check cooling system");
    }
    if (temp.bed_temp > config_.max_temperature_c) {
        generate_alert(printer_id, Alert::Severity::ERROR, "Temperature",
                      "Bed temperature too high", "Check bed heater");
    }
}

// Check metrics alerts
void LiveMonitoringSystem::check_metrics_alerts(const std::string& printer_id, const PrinterMetrics& metrics) {
    if (metrics.cpu_usage_percent > config_.max_cpu_usage_percent) {
        generate_alert(printer_id, Alert::Severity::WARNING, "Performance",
                      "High CPU usage detected", "Check system load");
    }
    if (metrics.network_latency_ms > config_.max_network_latency_ms) {
        generate_alert(printer_id, Alert::Severity::WARNING, "Network",
                      "High network latency", "Check network connection");
    }
}

// Generate alert
void LiveMonitoringSystem::generate_alert(const std::string& printer_id, Alert::Severity severity,
                                        const std::string& category, const std::string& message,
                                        const std::string& suggestion) {
    std::lock_guard<std::mutex> lock(states_mutex_);
    auto it = monitoring_states_.find(printer_id);
    if (it != monitoring_states_.end()) {
        std::lock_guard<std::mutex> state_lock(it->second->state_mutex);

        Alert alert;
        alert.severity = severity;
        alert.category = category;
        alert.message = message;
        alert.suggestion = suggestion;
        alert.timestamp = std::chrono::system_clock::now();

        it->second->alerts.push_back(alert);
        it->second->stats.alerts_generated++;

        // Limit alerts count
        if (it->second->alerts.size() > config_.max_alerts_count) {
            it->second->alerts.erase(
                it->second->alerts.begin(),
                it->second->alerts.begin() + 100
            );
        }

        if (alert_callback_) {
            alert_callback_(printer_id, alert);
        }
    }
}

// Calculate health score
double LiveMonitoringSystem::calculate_health_score(const PrinterMonitoringState& state) const {
    double score = 100.0;

    // Deduct points for various issues
    if (state.current_metrics.cpu_usage_percent > 80.0) {
        score -= 10.0;
    }
    if (state.current_metrics.memory_usage_percent > 80.0) {
        score -= 10.0;
    }
    if (state.current_metrics.network_latency_ms > 500.0) {
        score -= 15.0;
    }
    if (state.current_metrics.command_success_rate < 95.0) {
        score -= 20.0;
    }
    if (state.current_metrics.connection_quality < 70) {
        score -= 25.0;
    }

    return std::max(0.0, std::min(100.0, score));
}

// Format duration
std::string LiveMonitoringSystem::format_duration(std::chrono::seconds seconds) const {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(seconds);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(seconds % std::chrono::hours(1));
    auto secs = seconds % std::chrono::minutes(1);

    std::ostringstream oss;
    if (hours.count() > 0) {
        oss << hours.count() << "h ";
    }
    if (minutes.count() > 0) {
        oss << minutes.count() << "m ";
    }
    oss << secs.count() << "s";

    return oss.str();
}

// Check webcam URL validity
bool LiveMonitoringSystem::is_webcam_url_valid(const std::string& url) const {
    std::regex url_regex(R"(^https?://.+)");
    return std::regex_match(url, url_regex);
}

// Export to CSV
bool LiveMonitoringSystem::export_to_csv(const std::vector<TemperatureData>& data, const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "Timestamp,Nozzle Temp,Nozzle Target,Bed Temp,Bed Target,Chamber Temp\n";

    for (const auto& entry : data) {
        auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
        file << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << ","
             << entry.nozzle_temp << "," << entry.nozzle_target << ","
             << entry.bed_temp << "," << entry.bed_target << ","
             << entry.chamber_temp << "\n";
    }

    file.close();
    return true;
}

// Export to JSON
bool LiveMonitoringSystem::export_to_json(const std::vector<TemperatureData>& data, const std::string& filename) const {
    nlohmann::json json_array = nlohmann::json::array();

    for (const auto& entry : data) {
        auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");

        nlohmann::json json_entry;
        json_entry["timestamp"] = oss.str();
        json_entry["nozzle_temp"] = entry.nozzle_temp;
        json_entry["nozzle_target"] = entry.nozzle_target;
        json_entry["bed_temp"] = entry.bed_temp;
        json_entry["bed_target"] = entry.bed_target;
        json_entry["chamber_temp"] = entry.chamber_temp;

        json_array.push_back(json_entry);
    }

    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << json_array.dump(4);
    file.close();
    return true;
}

// Visualization Data Provider Implementation
VisualizationDataProvider& VisualizationDataProvider::instance() {
    static VisualizationDataProvider instance;
    return instance;
}

// Get temperature graph data
VisualizationDataProvider::GraphData VisualizationDataProvider::get_temperature_graph_data(
    const std::string& printer_id, std::chrono::minutes duration) const {

    GraphData data;
    data.label = "Temperature";
    data.color = "#FF6B6B";
    data.units = "°C";

    // In real implementation, this would query the monitoring system
    // For now, generate sample data
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - duration;

    for (int i = 0; i < 60; ++i) {
        auto time_point = start_time + std::chrono::minutes(i);
        data.x_values.push_back(std::chrono::duration<double>(time_point - start_time).count() / 60.0);
        data.y_values.push_back(200.0 + sin(i * 0.1) * 10.0); // Sinusoidal temperature variation
    }

    return data;
}

// Get progress graph data
VisualizationDataProvider::GraphData VisualizationDataProvider::get_progress_graph_data(
    const std::string& printer_id) const {

    GraphData data;
    data.label = "Print Progress";
    data.color = "#4ECDC4";
    data.units = "%";

    // In real implementation, this would query the monitoring system
    // For now, generate sample data
    for (int i = 0; i <= 100; i += 5) {
        data.x_values.push_back(i);
        data.y_values.push_back(i);
    }

    return data;
}

// Get metrics graph data
std::map<std::string, VisualizationDataProvider::GraphData> VisualizationDataProvider::get_metrics_graph_data(
    const std::string& printer_id, std::chrono::minutes duration) const {

    std::map<std::string, GraphData> metrics;

    // CPU Usage
    GraphData cpu_data;
    cpu_data.label = "CPU Usage";
    cpu_data.color = "#45B7D1";
    cpu_data.units = "%";
    // Generate sample data
    for (int i = 0; i < 60; ++i) {
        cpu_data.x_values.push_back(i);
        cpu_data.y_values.push_back(30.0 + rand() % 20);
    }
    metrics["cpu_usage"] = cpu_data;

    // Memory Usage
    GraphData memory_data;
    memory_data.label = "Memory Usage";
    memory_data.color = "#96CEB4";
    memory_data.units = "%";
    // Generate sample data
    for (int i = 0; i < 60; ++i) {
        memory_data.x_values.push_back(i);
        memory_data.y_values.push_back(45.0 + rand() % 15);
    }
    metrics["memory_usage"] = memory_data;

    return metrics;
}

// Get status display data
std::map<std::string, std::string> VisualizationDataProvider::get_status_display_data(
    const std::string& printer_id) const {

    std::map<std::string, std::string> status_data;

    // In real implementation, this would query the monitoring system
    status_data["printer_name"] = "Bambu P1S";
    status_data["status"] = "Printing";
    status_data["progress"] = "45%";
    status_data["time_remaining"] = "2h 15m";
    status_data["nozzle_temp"] = "220°C / 220°C";
    status_data["bed_temp"] = "60°C / 60°C";
    status_data["print_speed"] = "100%";
    status_data["flow_rate"] = "100%";
    status_data["layer_info"] = "45/100";
    status_data["filament_used"] = "15.2m / 33.8m";
    status_data["estimated_completion"] = "2024-01-15 14:30";

    return status_data;
}

} // namespace turbo_snail::printer::monitoring