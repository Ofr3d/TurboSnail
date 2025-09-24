#include "remote_monitoring_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <regex>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace enterprise {

RemoteMonitoringSystem::RemoteMonitoringSystem(const MonitoringConfig& config)
    : config_(config), initialized_(false) {
}

RemoteMonitoringSystem::~RemoteMonitoringSystem() {
    shutdown();
}

bool RemoteMonitoringSystem::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        utils::logging::get().info("Initializing Remote Monitoring System...");

        // Initialize WebSocket server
        websocket_server_ = std::make_unique<WebSocketServer>();
        websocket_server_->set_access_channels(websocketpp::log::alevel::all);
        websocket_server_->clear_access_channels(websocketpp::log::alevel::frame_payload);

        // Set WebSocket handlers
        websocket_server_->set_open_handler([this](WebSocketConnection hdl) { on_websocket_open(hdl); });
        websocket_server_->set_close_handler([this](WebSocketConnection hdl) { on_websocket_close(hdl); });
        websocket_server_->set_message_handler([this](WebSocketConnection hdl, WebSocketServer::message_ptr msg) { on_websocket_message(hdl, msg); });
        websocket_server_->set_fail_handler([this](WebSocketConnection hdl) { handle_websocket_error(hdl); });

        // Start background threads
        should_stop_ = false;
        monitoring_thread_ = std::thread(&RemoteMonitoringSystem::monitoring_thread_func, this);
        alert_thread_ = std::thread(&RemoteMonitoringSystem::alert_thread_func, this);
        quality_thread_ = std::thread(&RemoteMonitoringSystem::quality_thread_func, this);
        maintenance_thread_ = std::thread(&RemoteMonitoringSystem::maintenance_thread_func, this);
        cleanup_thread_ = std::thread(&RemoteMonitoringSystem::cleanup_thread_func, this);

        initialized_ = true;
        utils::logging::get().info("Remote Monitoring System initialized successfully");
        return true;

    } catch (const std::exception& e) {
        utils::logging::get().error("Failed to initialize Remote Monitoring System: " + std::string(e.what()));
        return false;
    }
}

void RemoteMonitoringSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    utils::logging::get().info("Shutting down Remote Monitoring System...");

    // Signal threads to stop
    should_stop_ = true;
    telemetry_cv_.notify_all();

    // Stop WebSocket server
    stop_websocket_server();

    // Join threads
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    if (alert_thread_.joinable()) {
        alert_thread_.join();
    }
    if (quality_thread_.joinable()) {
        quality_thread_.join();
    }
    if (maintenance_thread_.joinable()) {
        maintenance_thread_.join();
    }
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }

    initialized_ = false;
    utils::logging::get().info("Remote Monitoring System shutdown complete");
}

bool RemoteMonitoringSystem::is_initialized() const {
    return initialized_;
}

// Printer registration and management
bool RemoteMonitoringSystem::register_printer(const std::string& printer_id, const std::string& printer_name, const std::string& tenant_id) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    if (printers_telemetry_.find(printer_id) != printers_telemetry_.end()) {
        utils::logging::get().warning("Printer already registered: " + printer_id);
        return false;
    }

    PrinterTelemetry telemetry;
    telemetry.printer_id = printer_id;
    telemetry.printer_name = printer_name;
    telemetry.tenant_id = tenant_id;
    telemetry.timestamp = get_current_time();
    telemetry.current_status = PrinterTelemetry::Status::OFFLINE;

    printers_telemetry_[printer_id] = telemetry;
    telemetry_history_[printer_id] = std::vector<PrinterTelemetry>();

    utils::logging::get().info("Registered printer: " + printer_name + " (" + printer_id + ")");
    return true;
}

bool RemoteMonitoringSystem::unregister_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return false;
    }

    // Stop monitoring if active
    monitored_printers_.erase(printer_id);
    quality_monitored_printers_.erase(printer_id);

    // Remove from history
    telemetry_history_.erase(printer_id);

    // Remove from telemetry
    printers_telemetry_.erase(it);

    utils::logging::get().info("Unregistered printer: " + printer_id);
    return true;
}

bool RemoteMonitoringSystem::update_printer_status(const std::string& printer_id, const PrinterTelemetry& telemetry) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return false;
    }

    // Update telemetry
    PrinterTelemetry updated_telemetry = telemetry;
    updated_telemetry.timestamp = get_current_time();
    it->second = updated_telemetry;

    // Add to history
    auto& history = telemetry_history_[printer_id];
    history.push_back(updated_telemetry);

    // Limit history size
    if (history.size() > config_.max_telemetry_points) {
        history.erase(history.begin());
    }

    // Analyze data and check for alerts
    analyze_telemetry_data(printer_id);
    check_alert_conditions(updated_telemetry);

    // Broadcast to WebSocket clients
    broadcast_telemetry(updated_telemetry);

    // Trigger callback
    if (telemetry_callback_) {
        telemetry_callback_(updated_telemetry);
    }

    return true;
}

PrinterTelemetry RemoteMonitoringSystem::get_printer_telemetry(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto it = printers_telemetry_.find(printer_id);
    if (it != printers_telemetry_.end()) {
        return it->second;
    }

    return PrinterTelemetry();
}

std::vector<PrinterTelemetry> RemoteMonitoringSystem::get_all_printers_telemetry() const {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    std::vector<PrinterTelemetry> result;
    for (const auto& pair : printers_telemetry_) {
        result.push_back(pair.second);
    }

    return result;
}

// Real-time monitoring
bool RemoteMonitoringSystem::start_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    if (printers_telemetry_.find(printer_id) == printers_telemetry_.end()) {
        return false;
    }

    monitored_printers_.insert(printer_id);
    utils::logging::get().info("Started monitoring printer: " + printer_id);
    return true;
}

bool RemoteMonitoringSystem::stop_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    monitored_printers_.erase(printer_id);
    utils::logging::get().info("Stopped monitoring printer: " + printer_id);
    return true;
}

bool RemoteMonitoringSystem::is_monitoring(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);
    return monitored_printers_.find(printer_id) != monitored_printers_.end();
}

// WebSocket management
bool RemoteMonitoringSystem::start_websocket_server() {
    if (!initialized_) {
        return false;
    }

    try {
        websocket_server_->init_asio();
        websocket_server_->listen(config_.websocket_port);
        websocket_server_->start_accept();

        websocket_thread_ = std::thread(&RemoteMonitoringSystem::websocket_thread_func, this);

        utils::logging::get().info("WebSocket server started on port " + std::to_string(config_.websocket_port));
        return true;

    } catch (const std::exception& e) {
        utils::logging::get().error("Failed to start WebSocket server: " + std::string(e.what()));
        return false;
    }
}

void RemoteMonitoringSystem::stop_websocket_server() {
    if (websocket_server_) {
        websocket_server_->stop_listening();
        websocket_server_->stop();
    }

    if (websocket_thread_.joinable()) {
        websocket_thread_.join();
    }

    utils::logging::get().info("WebSocket server stopped");
}

bool RemoteMonitoringSystem::is_websocket_server_running() const {
    return websocket_server_ && websocket_server_->is_listening();
}

bool RemoteMonitoringSystem::broadcast_telemetry(const PrinterTelemetry& telemetry) {
    std::lock_guard<std::mutex> lock(websocket_mutex_);

    if (!websocket_server_) {
        return false;
    }

    std::string json_data = telemetry_to_json(telemetry);

    // Broadcast to all clients
    for (const auto& client_pair : websocket_clients_) {
        try {
            websocket_server_->send(client_pair.first, json_data, websocketpp::frame::opcode::text);
        } catch (const std::exception& e) {
            utils::logging::get().error("Failed to send telemetry to client: " + std::string(e.what()));
        }
    }

    return true;
}

// Alert management
std::string RemoteMonitoringSystem::create_alert(const MonitoringAlert& alert) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    MonitoringAlert new_alert = alert;
    new_alert.alert_id = generate_alert_id();
    new_alert.created_at = get_current_time();

    alerts_[new_alert.alert_id] = new_alert;

    utils::logging::get().info("Created alert: " + new_alert.title);
    return new_alert.alert_id;
}

bool RemoteMonitoringSystem::acknowledge_alert(const std::string& alert_id, const std::string& user_id) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto it = alerts_.find(alert_id);
    if (it == alerts_.end()) {
        return false;
    }

    it->second.is_acknowledged = true;
    it->second.acknowledged_by = user_id;
    it->second.acknowledged_at = get_current_time();

    utils::logging::get().info("Acknowledged alert: " + alert_id);
    return true;
}

bool RemoteMonitoringSystem::resolve_alert(const std::string& alert_id) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    auto it = alerts_.find(alert_id);
    if (it == alerts_.end()) {
        return false;
    }

    it->second.is_resolved = true;

    utils::logging::get().info("Resolved alert: " + alert_id);
    return true;
}

std::vector<MonitoringAlert> RemoteMonitoringSystem::get_active_alerts() const {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    std::vector<MonitoringAlert> result;
    for (const auto& pair : alerts_) {
        if (!pair.second.is_resolved) {
            result.push_back(pair.second);
        }
    }

    return result;
}

// Quality monitoring
bool RemoteMonitoringSystem::start_quality_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    if (printers_telemetry_.find(printer_id) == printers_telemetry_.end()) {
        return false;
    }

    quality_monitored_printers_.insert(printer_id);
    utils::logging::get().info("Started quality monitoring for printer: " + printer_id);
    return true;
}

bool RemoteMonitoringSystem::stop_quality_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    quality_monitored_printers_.erase(printer_id);
    utils::logging::get().info("Stopped quality monitoring for printer: " + printer_id);
    return true;
}

double RemoteMonitoringSystem::calculate_quality_score(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return 0.0;
    }

    const auto& metrics = it->second.quality_metrics;

    // Calculate weighted quality score
    double score = 100.0;

    // Layer variance penalty
    score -= metrics.layer_variance * 2.0;

    // Extrusion variance penalty
    score -= metrics.extrusion_variance * 1.5;

    // Temperature variance penalty
    score -= metrics.temperature_variance * 1.0;

    // Vibration penalty
    score -= metrics.vibration_level * 0.5;

    // Quality issues penalty
    score -= metrics.quality_issues.size() * 5.0;

    return std::max(0.0, std::min(100.0, score));
}

// Predictive maintenance
bool RemoteMonitoringSystem::enable_predictive_maintenance(const std::string& printer_id) {
    // Implementation for enabling predictive maintenance
    return true;
}

std::chrono::system_clock::time_point RemoteMonitoringSystem::predict_next_maintenance(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return get_current_time();
    }

    const auto& maintenance_data = it->second.maintenance_data;

    // Simple prediction based on usage
    double hours_since_last_maintenance = std::chrono::duration<double>(
        get_current_time() - maintenance_data.last_maintenance).count() / 3600.0;

    double hours_until_next = std::max(0.0, config_.print_hours_threshold - hours_since_last_maintenance);

    return get_current_time() + std::chrono::hours(static_cast<int>(hours_until_next));
}

// Thread functions
void RemoteMonitoringSystem::monitoring_thread_func() {
    while (!should_stop_) {
        try {
            collect_telemetry_data();
            std::this_thread::sleep_for(std::chrono::seconds(config_.monitoring_interval));
        } catch (const std::exception& e) {
            utils::logging::get().error("Monitoring thread error: " + std::string(e.what()));
        }
    }
}

void RemoteMonitoringSystem::alert_thread_func() {
    while (!should_stop_) {
        try {
            process_alert_queue();
            std::this_thread::sleep_for(std::chrono::seconds(10));
        } catch (const std::exception& e) {
            utils::logging::get().error("Alert thread error: " + std::string(e.what()));
        }
    }
}

void RemoteMonitoringSystem::quality_thread_func() {
    while (!should_stop_) {
        try {
            for (const auto& printer_id : quality_monitored_printers_) {
                check_quality_metrics(printer_id);
            }
            std::this_thread::sleep_for(std::chrono::seconds(config_.quality_check_interval));
        } catch (const std::exception& e) {
            utils::logging::get().error("Quality thread error: " + std::string(e.what()));
        }
    }
}

void RemoteMonitoringSystem::maintenance_thread_func() {
    while (!should_stop_) {
        try {
            for (const auto& printer_pair : printers_telemetry_) {
                if (config_.enable_predictive_maintenance) {
                    predict_maintenance_needs(printer_pair.first);
                }
            }
            std::this_thread::sleep_for(std::chrono::minutes(30));
        } catch (const std::exception& e) {
            utils::logging::get().error("Maintenance thread error: " + std::string(e.what()));
        }
    }
}

void RemoteMonitoringSystem::cleanup_thread_func() {
    while (!should_stop_) {
        try {
            cleanup_old_telemetry_data();
            std::this_thread::sleep_for(std::chrono::hours(6));
        } catch (const std::exception& e) {
            utils::logging::get().error("Cleanup thread error: " + std::string(e.what()));
        }
    }
}

void RemoteMonitoringSystem::websocket_thread_func() {
    try {
        if (websocket_server_) {
            websocket_server_->run();
        }
    } catch (const std::exception& e) {
        utils::logging::get().error("WebSocket thread error: " + std::string(e.what()));
    }
}

// WebSocket handlers
void RemoteMonitoringSystem::on_websocket_open(WebSocketConnection hdl) {
    std::string client_id = generate_client_id();

    std::lock_guard<std::mutex> lock(clients_mutex_);
    websocket_clients_[hdl] = client_id;

    utils::logging::get().info("WebSocket client connected: " + client_id);

    if (connection_callback_) {
        connection_callback_(client_id, true);
    }
}

void RemoteMonitoringSystem::on_websocket_close(WebSocketConnection hdl) {
    std::string client_id;

    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        auto it = websocket_clients_.find(hdl);
        if (it != websocket_clients_.end()) {
            client_id = it->second;
            websocket_clients_.erase(it);
        }
    }

    utils::logging::get().info("WebSocket client disconnected: " + client_id);

    if (connection_callback_) {
        connection_callback_(client_id, false);
    }
}

void RemoteMonitoringSystem::on_websocket_message(WebSocketConnection hdl, WebSocketServer::message_ptr msg) {
    try {
        std::string payload = msg->get_payload();

        // Parse message and handle accordingly
        json data = json::parse(payload);

        std::string action = data.value("action", "");
        std::string printer_id = data.value("printer_id", "");

        if (action == "subscribe" && !printer_id.empty()) {
            std::lock_guard<std::mutex> lock(websocket_mutex_);
            printer_subscribers_[printer_id].insert(hdl);

            // Send current telemetry
            auto telemetry = get_printer_telemetry(printer_id);
            std::string telemetry_json = telemetry_to_json(telemetry);
            websocket_server_->send(hdl, telemetry_json, websocketpp::frame::opcode::text);
        }
        else if (action == "unsubscribe" && !printer_id.empty()) {
            std::lock_guard<std::mutex> lock(websocket_mutex_);
            printer_subscribers_[printer_id].erase(hdl);
        }

    } catch (const std::exception& e) {
        utils::logging::get().error("WebSocket message error: " + std::string(e.what()));
    }
}

void RemoteMonitoringSystem::handle_websocket_error(WebSocketConnection hdl) {
    utils::logging::get().error("WebSocket connection error");
}

// Helper functions
void RemoteMonitoringSystem::collect_telemetry_data() {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    for (const auto& printer_id : monitored_printers_) {
        auto it = printers_telemetry_.find(printer_id);
        if (it != printers_telemetry_.end()) {
            // Simulate telemetry collection
            // In real implementation, this would collect actual data from printers
            analyze_telemetry_data(printer_id);
        }
    }
}

void RemoteMonitoringSystem::analyze_telemetry_data(const std::string& printer_id) {
    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return;
    }

    auto& telemetry = it->second;

    // Check for status changes
    static std::map<std::string, PrinterTelemetry::Status> last_status;
    if (last_status[printer_id] != telemetry.current_status) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::STATUS_CHANGE,
                                  MonitoringAlert::Severity::INFO,
                                  "Printer status changed to " + status_to_string(telemetry.current_status));
        last_status[printer_id] = telemetry.current_status;
    }

    // Check temperature deviations
    if (telemetry.temperature_data.hotend_temp > 0) {
        double temp_deviation = std::abs(telemetry.temperature_data.hotend_temp - telemetry.temperature_data.hotend_target);
        if (temp_deviation > config_.temperature_threshold) {
            create_alert_from_telemetry(telemetry, MonitoringAlert::Type::TEMPERATURE_DEVIATION,
                                      MonitoringAlert::Severity::WARNING,
                                      "Temperature deviation detected: " + std::to_string(temp_deviation) + "°C");
        }
    }

    // Check material levels
    if (telemetry.material_data.filament_remaining_mm < config_.material_low_threshold) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::MATERIAL_LOW,
                                  MonitoringAlert::Severity::WARNING,
                                  "Low filament material: " + std::to_string(telemetry.material_data.filament_remaining_mm) + "mm remaining");
    }

    // Check error conditions
    if (telemetry.error_data.has_error) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::ERROR_OCCURRED,
                                  MonitoringAlert::Severity::CRITICAL,
                                  "Printer error: " + telemetry.error_data.error_message);
    }
}

void RemoteMonitoringSystem::check_alert_conditions(const PrinterTelemetry& telemetry) {
    // Additional alert condition checks
    if (telemetry.quality_metrics.quality_score < config_.quality_threshold) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::QUALITY_DEGRADATION,
                                  MonitoringAlert::Severity::WARNING,
                                  "Quality score below threshold: " + std::to_string(telemetry.quality_metrics.quality_score));
    }

    if (telemetry.network_data.packet_loss > config_.packet_loss_threshold) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::NETWORK_ISSUE,
                                  MonitoringAlert::Severity::WARNING,
                                  "High packet loss detected: " + std::to_string(telemetry.network_data.packet_loss) + "%");
    }
}

bool RemoteMonitoringSystem::create_alert_from_telemetry(const PrinterTelemetry& telemetry, MonitoringAlert::Type type,
                                                         MonitoringAlert::Severity severity, const std::string& message) {
    MonitoringAlert alert;
    alert.printer_id = telemetry.printer_id;
    alert.tenant_id = telemetry.tenant_id;
    alert.severity = severity;
    alert.alert_type = type;
    alert.title = alert_type_to_string(type);
    alert.message = message;
    alert.created_at = get_current_time();
    alert.deadline = get_current_time() + std::chrono::hours(24);

    std::string alert_id = create_alert(alert);

    if (alert_callback_) {
        alert_callback_(alert);
    }

    return true;
}

void RemoteMonitoringSystem::check_quality_metrics(const std::string& printer_id) {
    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return;
    }

    auto& telemetry = it->second;

    // Analyze quality metrics
    std::vector<std::string> issues = detect_quality_issues(telemetry.quality_metrics);
    telemetry.quality_metrics.quality_issues = issues;
    telemetry.quality_metrics.quality_score = calculate_quality_score(printer_id);

    // Update telemetry
    telemetry.timestamp = get_current_time();

    // Create quality alerts if needed
    if (telemetry.quality_metrics.quality_score < config_.quality_threshold) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::QUALITY_DEGRADATION,
                                  MonitoringAlert::Severity::WARNING,
                                  "Quality score degraded to " + std::to_string(telemetry.quality_metrics.quality_score));
    }
}

void RemoteMonitoringSystem::predict_maintenance_needs(const std::string& printer_id) {
    auto it = printers_telemetry_.find(printer_id);
    if (it == printers_telemetry_.end()) {
        return;
    }

    auto& telemetry = it->second;
    auto& maintenance_data = telemetry.maintenance_data;

    // Check if maintenance is needed
    double hours_since_last_maintenance = std::chrono::duration<double>(
        get_current_time() - maintenance_data.last_maintenance).count() / 3600.0;

    if (hours_since_last_maintenance > config_.print_hours_threshold) {
        create_alert_from_telemetry(telemetry, MonitoringAlert::Type::MAINTENANCE_REQUIRED,
                                  MonitoringAlert::Severity::WARNING,
                                  "Scheduled maintenance required. " + std::to_string(hours_since_last_maintenance) + " hours since last maintenance.");
    }

    // Update next maintenance prediction
    maintenance_data.next_maintenance = predict_next_maintenance(printer_id);
}

void RemoteMonitoringSystem::cleanup_old_telemetry_data() {
    std::lock_guard<std::mutex> lock(telemetry_mutex_);

    auto cutoff_time = get_current_time() - std::chrono::hours(config_.telemetry_retention_hours);

    for (auto& history_pair : telemetry_history_) {
        auto& history = history_pair.second;
        history.erase(
            std::remove_if(history.begin(), history.end(),
                          [cutoff_time](const PrinterTelemetry& t) { return t.timestamp < cutoff_time; }),
            history.end()
        );
    }

    // Cleanup old alerts
    std::lock_guard<std::mutex> alerts_lock(alerts_mutex_);
    auto alert_cutoff = get_current_time() - std::chrono::hours(24 * 7); // Keep alerts for 7 days
    for (auto it = alerts_.begin(); it != alerts_.end();) {
        if (it->second.created_at < alert_cutoff && it->second.is_resolved) {
            it = alerts_.erase(it);
        } else {
            ++it;
        }
    }
}

void RemoteMonitoringSystem::process_alert_queue() {
    // Process any queued alerts
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    for (auto& alert_pair : alerts_) {
        auto& alert = alert_pair.second;

        // Check if alert needs escalation
        if (!alert.is_acknowledged && !alert.is_resolved) {
            auto time_since_created = get_current_time() - alert.created_at;
            if (time_since_created > std::chrono::hours(1)) {
                escalate_alert(alert.alert_id);
            }
        }
    }
}

void RemoteMonitoringSystem::escalate_alert(const std::string& alert_id) {
    utils::logging::get().warning("Escalating alert: " + alert_id);
    // Implementation for alert escalation (email, SMS, etc.)
}

std::vector<std::string> RemoteMonitoringSystem::detect_quality_issues(const PrinterTelemetry::QualityMetrics& metrics) {
    std::vector<std::string> issues;

    if (metrics.layer_variance > 0.1) {
        issues.push_back("High layer variance detected");
    }
    if (metrics.extrusion_variance > 0.05) {
        issues.push_back("Extrusion inconsistency detected");
    }
    if (metrics.temperature_variance > 5.0) {
        issues.push_back("Temperature instability detected");
    }
    if (metrics.vibration_level > 2.0) {
        issues.push_back("Excessive vibration detected");
    }

    return issues;
}

// Utility functions
std::string RemoteMonitoringSystem::generate_alert_id() const {
    return "alert_" + generate_uuid();
}

std::string RemoteMonitoringSystem::generate_client_id() const {
    return "client_" + generate_uuid();
}

std::string RemoteMonitoringSystem::generate_uuid() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string uuid;
    for (int i = 0; i < 32; ++i) {
        if (i == 8 || i == 12 || i == 16 || i == 20) {
            uuid += '-';
        }
        uuid += hex_chars[dis(gen)];
    }
    return uuid;
}

std::string RemoteMonitoringSystem::telemetry_to_json(const PrinterTelemetry& telemetry) const {
    json j;
    j["printer_id"] = telemetry.printer_id;
    j["printer_name"] = telemetry.printer_name;
    j["tenant_id"] = telemetry.tenant_id;
    j["timestamp"] = std::chrono::system_clock::to_time_t(telemetry.timestamp);
    j["status"] = status_to_string(telemetry.current_status);
    j["current_job_id"] = telemetry.current_job_id;
    j["job_progress"] = telemetry.job_progress;
    j["quality_score"] = telemetry.quality_metrics.quality_score;
    j["hotend_temp"] = telemetry.temperature_data.hotend_temp;
    j["bed_temp"] = telemetry.temperature_data.bed_temp;
    j["filament_remaining"] = telemetry.material_data.filament_remaining_mm;
    j["network_latency"] = telemetry.network_data.network_latency;
    j["is_online"] = telemetry.network_data.is_connected;
    return j.dump();
}

std::chrono::system_clock::time_point RemoteMonitoringSystem::get_current_time() const {
    return std::chrono::system_clock::now();
}

// Helper functions
std::string status_to_string(PrinterTelemetry::Status status) {
    switch (status) {
        case PrinterTelemetry::Status::OFFLINE: return "offline";
        case PrinterTelemetry::Status::IDLE: return "idle";
        case PrinterTelemetry::Status::PRINTING: return "printing";
        case PrinterTelemetry::Status::PAUSED: return "paused";
        case PrinterTelemetry::Status::ERROR: return "error";
        case PrinterTelemetry::Status::MAINTENANCE: return "maintenance";
        case PrinterTelemetry::Status::UPDATING: return "updating";
        case PrinterTelemetry::Status::CALIBRATING: return "calibrating";
        default: return "unknown";
    }
}

PrinterTelemetry::Status string_to_status(const std::string& str) {
    if (str == "offline") return PrinterTelemetry::Status::OFFLINE;
    if (str == "idle") return PrinterTelemetry::Status::IDLE;
    if (str == "printing") return PrinterTelemetry::Status::PRINTING;
    if (str == "paused") return PrinterTelemetry::Status::PAUSED;
    if (str == "error") return PrinterTelemetry::Status::ERROR;
    if (str == "maintenance") return PrinterTelemetry::Status::MAINTENANCE;
    if (str == "updating") return PrinterTelemetry::Status::UPDATING;
    if (str == "calibrating") return PrinterTelemetry::Status::CALIBRATING;
    return PrinterTelemetry::Status::OFFLINE;
}

std::string severity_to_string(MonitoringAlert::Severity severity) {
    switch (severity) {
        case MonitoringAlert::Severity::INFO: return "info";
        case MonitoringAlert::Severity::WARNING: return "warning";
        case MonitoringAlert::Severity::CRITICAL: return "critical";
        case MonitoringAlert::Severity::EMERGENCY: return "emergency";
        default: return "unknown";
    }
}

MonitoringAlert::Severity string_to_severity(const std::string& str) {
    if (str == "info") return MonitoringAlert::Severity::INFO;
    if (str == "warning") return MonitoringAlert::Severity::WARNING;
    if (str == "critical") return MonitoringAlert::Severity::CRITICAL;
    if (str == "emergency") return MonitoringAlert::Severity::EMERGENCY;
    return MonitoringAlert::Severity::INFO;
}

std::string alert_type_to_string(MonitoringAlert::Type type) {
    switch (type) {
        case MonitoringAlert::Type::STATUS_CHANGE: return "status_change";
        case MonitoringAlert::Type::TEMPERATURE_DEVIATION: return "temperature_deviation";
        case MonitoringAlert::Type::MATERIAL_LOW: return "material_low";
        case MonitoringAlert::Type::QUALITY_DEGRADATION: return "quality_degradation";
        case MonitoringAlert::Type::NETWORK_ISSUE: return "network_issue";
        case MonitoringAlert::Type::MAINTENANCE_REQUIRED: return "maintenance_required";
        case MonitoringAlert::Type::ERROR_OCCURRED: return "error_occurred";
        case MonitoringAlert::Type::PERFORMANCE_DEGRADATION: return "performance_degradation";
        default: return "unknown";
    }
}

MonitoringAlert::Type string_to_alert_type(const std::string& str) {
    if (str == "status_change") return MonitoringAlert::Type::STATUS_CHANGE;
    if (str == "temperature_deviation") return MonitoringAlert::Type::TEMPERATURE_DEVIATION;
    if (str == "material_low") return MonitoringAlert::Type::MATERIAL_LOW;
    if (str == "quality_degradation") return MonitoringAlert::Type::QUALITY_DEGRADATION;
    if (str == "network_issue") return MonitoringAlert::Type::NETWORK_ISSUE;
    if (str == "maintenance_required") return MonitoringAlert::Type::MAINTENANCE_REQUIRED;
    if (str == "error_occurred") return MonitoringAlert::Type::ERROR_OCCURRED;
    if (str == "performance_degradation") return MonitoringAlert::Type::PERFORMANCE_DEGRADATION;
    return MonitoringAlert::Type::STATUS_CHANGE;
}

std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp) {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::localtime(&time_t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace enterprise
} // namespace turbo_snail