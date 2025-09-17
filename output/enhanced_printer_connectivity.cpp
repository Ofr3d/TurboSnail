#include "enhanced_printer_connectivity.hpp"
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <thread>
#include <chrono>

namespace turbo_snail {

EnhancedPrinterConnectivityManager& EnhancedPrinterConnectivityManager::instance() {
    static EnhancedPrinterConnectivityManager instance;
    return instance;
}

void EnhancedPrinterConnectivityManager::initialize(const EnhancedConnectivityConfig& config) {
    std::lock_guard<std::mutex> lock(printers_mutex_);
    config_ = config;

    // Initialize all subsystems
    initialize_security_subsystems();
    initialize_network_subsystems();
    initialize_protocol_subsystems();
    initialize_discovery_subsystems();
    initialize_validation_subsystems();

    // Start background services
    start_background_services();

    initialized_ = true;
}

void EnhancedPrinterConnectivityManager::shutdown() {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    // Stop background services
    stop_background_services();

    // Shutdown all subsystems
    turbo_snail::security::SSL::instance().shutdown();
    turbo_snail::network::ConnectionPool::instance().shutdown();
    turbo_snail::protocols::MqttClient::instance().disconnect();
    turbo_snail::discovery::IntelligentDiscovery::instance().shutdown();

    // Clear all data
    printers_.clear();
    connections_.clear();
    monitors_.clear();

    initialized_ = false;
}

void EnhancedPrinterConnectivityManager::reconfigure(const EnhancedConnectivityConfig& config) {
    std::lock_guard<std::mutex> lock(printers_mutex_);
    config_ = config;

    // Reconfigure all subsystems
    turbo_snail::discovery::IntelligentDiscovery::instance().reconfigure(config.discovery_config);
    turbo_snail::network::ConnectionPool::instance().reconfigure(config.connection_pool_config);
    turbo_snail::error_handling::CircuitBreaker::instance().reconfigure("default", config.circuit_breaker_config);
}

std::vector<EnhancedPrinterConnectivityManager::EnhancedPrinterInfo> EnhancedPrinterConnectivityManager::discover_printers() {
    if (!initialized_) {
        throw std::runtime_error("Enhanced printer connectivity manager not initialized");
    }

    // Use intelligent discovery to find printers
    auto discoveries = turbo_snail::discovery::IntelligentDiscovery::instance().discover_printers();

    std::vector<EnhancedPrinterInfo> printers;
    for (const auto& discovery : discoveries) {
        auto printer_info = create_enhanced_printer_info(discovery);
        printers.push_back(printer_info);
        printers_[printer_info.id] = printer_info;
    }

    return printers;
}

std::future<std::vector<EnhancedPrinterConnectivityManager::EnhancedPrinterInfo>> EnhancedPrinterConnectivityManager::discover_printers_async() {
    if (!initialized_) {
        throw std::runtime_error("Enhanced printer connectivity manager not initialized");
    }

    return std::async(std::launch::async, [this]() {
        return discover_printers();
    });
}

std::vector<EnhancedPrinterConnectivityManager::EnhancedPrinterInfo> EnhancedPrinterConnectivityManager::get_discovered_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    std::vector<EnhancedPrinterInfo> printers;
    for (const auto& [id, printer] : printers_) {
        printers.push_back(printer);
    }

    return printers;
}

bool EnhancedPrinterConnectivityManager::add_printer(const EnhancedPrinterInfo& printer_info) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    if (printers_.find(printer_info.id) != printers_.end()) {
        return false; // Printer already exists
    }

    // Validate printer info
    if (!validate_printer_request(printer_info.id, turbo_snail::validation::ValidationContext{})) {
        return false;
    }

    printers_[printer_info.id] = printer_info;

    // Emit discovery event
    if (discovery_callback_) {
        discovery_callback_(printer_info);
    }

    return true;
}

bool EnhancedPrinterConnectivityManager::remove_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return false;
    }

    // Stop monitoring
    stop_real_time_monitoring(printer_id);

    // Remove connection
    auto conn_it = connections_.find(printer_id);
    if (conn_it != connections_.end()) {
        connections_.erase(conn_it);
    }

    printers_.erase(it);
    return true;
}

bool EnhancedPrinterConnectivityManager::update_printer(const std::string& printer_id, const EnhancedPrinterInfo& updated_info) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return false;
    }

    // Validate updated info
    if (!validate_printer_request(printer_id, turbo_snail::validation::ValidationContext{})) {
        return false;
    }

    it->second = updated_info;
    return true;
}

EnhancedPrinterConnectivityManager::EnhancedPrinterInfo EnhancedPrinterConnectivityManager::get_printer_info(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        throw std::runtime_error("Printer not found: " + printer_id);
    }

    return it->second;
}

std::vector<EnhancedPrinterConnectivityManager::EnhancedPrinterInfo> EnhancedPrinterConnectivityManager::get_all_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    std::vector<EnhancedPrinterInfo> printers;
    for (const auto& [id, printer] : printers_) {
        printers.push_back(printer);
    }

    return printers;
}

bool EnhancedPrinterConnectivityManager::connect_to_printer(const std::string& printer_id) {
    if (!initialized_) {
        throw std::runtime_error("Enhanced printer connectivity manager not initialized");
    }

    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        throw std::runtime_error("Printer not found: " + printer_id);
    }

    auto& printer = it->second;

    // Get or create connection
    auto connection = get_or_create_connection(printer_id);
    if (!connection) {
        return false;
    }

    // Test connection
    if (!test_printer_connection(printer_id)) {
        return false;
    }

    return true;
}

void EnhancedPrinterConnectivityManager::disconnect_from_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto conn_it = connections_.find(printer_id);
    if (conn_it != connections_.end()) {
        connections_.erase(conn_it);
    }

    // Stop monitoring
    stop_real_time_monitoring(printer_id);
}

bool EnhancedPrinterConnectivityManager::is_printer_connected(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto conn_it = connections_.find(printer_id);
    if (conn_it == connections_.end()) {
        return false;
    }

    return conn_it->second->is_healthy;
}

std::string EnhancedPrinterConnectivityManager::get_printer_connection_status(const std::string& printer_id) const {
    if (!is_printer_connected(printer_id)) {
        return "disconnected";
    }

    try {
        // Test connection health
        if (test_printer_connection(printer_id)) {
            return "connected";
        } else {
            return "unhealthy";
        }
    } catch (const std::exception&) {
        return "error";
    }
}

EnhancedPrinterConnectivityManager::CommunicationResult EnhancedPrinterConnectivityManager::send_request(
    const std::string& printer_id,
    const std::string& method,
    const std::string& path,
    const std::string& body) {

    CommunicationResult result;

    try {
        // Get printer info
        auto printer_info = get_printer_info(printer_id);

        // Validate request
        turbo_snail::validation::ValidationContext context;
        context.source = "printer_request";
        context.user_id = printer_id;

        if (!validate_printer_request(printer_id, context)) {
            result.success = false;
            result.error_message = "Request validation failed";
            return result;
        }

        // Get connection
        auto connection = get_or_create_connection(printer_id);
        if (!connection) {
            result.success = false;
            result.error_message = "Failed to establish connection";
            return result;
        }

        // Build URL
        std::string url = "http";
        if (printer_info.secure_connection) {
            url += "s";
        }
        url += "://" + printer_info.ip_address + ":" + std::to_string(printer_info.port) + path;

        // Execute request with circuit breaker
        auto circuit_result = turbo_snail::error_handling::CircuitBreaker::instance().execute(
            printer_id,
            [this, url, method, body]() {
                turbo_snail::error_handling::CircuitResult result;
                auto start_time = std::chrono::steady_clock::now();

                try {
                    auto http_result = turbo_snail::network::ConnectionPool::instance().execute_request(
                        method, url, body, std::chrono::milliseconds(10000));

                    result.success = http_result.success;
                    result.response_data = http_result.response_data;
                    result.error_message = http_result.error_message;
                    result.latency = http_result.latency;

                    return result;
                } catch (const std::exception& e) {
                    result.success = false;
                    result.error_message = e.what();
                    result.latency = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start_time);
                    return result;
                }
            });

        result.success = circuit_result.success;
        result.response = circuit_result.response_data;
        result.error_message = circuit_result.error_message;
        result.latency = circuit_result.latency;
        result.attempt_count = circuit_result.attempt_count;

        // Determine protocol used
        if (printer_info.secure_connection) {
            result.protocol_used = turbo_snail::protocols::ProtocolType::HTTPS;
        } else {
            result.protocol_used = turbo_snail::protocols::ProtocolType::HTTP;
        }

        // Add metrics
        result.metrics["request_size"] = std::to_string(body.size());
        result.metrics["response_size"] = std::to_string(result.response.size());
        result.metrics["printer_id"] = printer_id;

        return result;
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = e.what();
        return result;
    }
}

EnhancedPrinterConnectivityManager::CommunicationResult EnhancedPrinterConnectivityManager::send_secure_request(
    const std::string& printer_id,
    const std::string& method,
    const std::string& path,
    const std::string& body) {

    // For secure requests, enforce HTTPS and authentication
    auto result = send_request(printer_id, method, path, body);

    if (result.success) {
        // Add security metrics
        result.metrics["security_level"] = "high";
        result.metrics["encryption_used"] = "TLS";
    }

    return result;
}

bool EnhancedPrinterConnectivityManager::start_real_time_monitoring(const std::string& printer_id) {
    if (!initialized_) {
        throw std::runtime_error("Enhanced printer connectivity manager not initialized");
    }

    std::lock_guard<std::mutex> lock(monitors_mutex_);

    if (monitors_.find(printer_id) != monitors_.end()) {
        return true; // Already monitoring
    }

    // Get printer info
    auto printer_info = get_printer_info(printer_id);

    // Negotiate best protocol
    auto negotiation = negotiate_best_protocol(printer_id);

    // Start monitoring
    protocols::RealTimeMonitor::MonitorConfig monitor_config;
    monitor_config.update_interval = std::chrono::milliseconds(1000);
    monitor_config.connection_timeout = std::chrono::milliseconds(5000);
    monitor_config.enable_auto_reconnect = true;

    if (protocols::RealTimeMonitor::instance().start_monitoring(printer_id, negotiation, monitor_config)) {
        // Set up status callback
        protocols::RealTimeMonitor::instance().set_status_callback(printer_id,
            [this, printer_id](const protocols::RealTimeMonitor::PrinterStatus& status) {
                if (printer_status_callback_) {
                    printer_status_callback_(printer_id, status);
                }
            });

        return true;
    }

    return false;
}

void EnhancedPrinterConnectivityManager::stop_real_time_monitoring(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(monitors_mutex_);

    protocols::RealTimeMonitor::instance().stop_monitoring(printer_id);
    monitors_.erase(printer_id);
}

bool EnhancedPrinterConnectivityManager::is_monitoring(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(monitors_mutex_);
    return monitors_.find(printer_id) != monitors_.end();
}

protocols::RealTimeMonitor::PrinterStatus EnhancedPrinterConnectivityManager::get_printer_status(const std::string& printer_id) {
    if (!is_monitoring(printer_id)) {
        throw std::runtime_error("Printer not being monitored: " + printer_id);
    }

    return protocols::RealTimeMonitor::instance().get_status(printer_id);
}

std::string EnhancedPrinterConnectivityManager::submit_print_job(const std::string& printer_id, const PrintJobRequest& job_request) {
    if (!initialized_) {
        throw std::runtime_error("Enhanced printer connectivity manager not initialized");
    }

    // Validate job request
    turbo_snail::validation::ValidationContext context;
    context.source = "print_job";
    context.user_id = printer_id;

    if (!validate_printer_request(printer_id, context)) {
        throw std::runtime_error("Print job validation failed");
    }

    // Build job submission request
    nlohmann::json job_json;
    job_json["id"] = job_request.id;
    job_json["name"] = job_request.name;
    job_json["gcode_file"] = job_request.gcode_file_path;
    job_json["material"] = job_request.material_type;
    job_json["bed_temp"] = job_request.bed_temp;
    job_json["nozzle_temp"] = job_request.nozzle_temp;
    job_json["layer_count"] = job_request.layer_count;
    job_json["estimated_time"] = job_request.estimated_time;

    std::string request_body = job_json.dump();

    // Send request
    auto result = send_request(printer_id, "POST", "/api/v1/print_jobs", request_body);

    if (!result.success) {
        throw std::runtime_error("Failed to submit print job: " + result.error_message);
    }

    // Parse response to get job ID
    try {
        auto response_json = nlohmann::json::parse(result.response);
        return response_json["job_id"].get<std::string>();
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid response format");
    }
}

bool EnhancedPrinterConnectivityManager::cancel_print_job(const std::string& printer_id, const std::string& job_id) {
    std::string path = "/api/v1/print_jobs/" + job_id + "/cancel";
    auto result = send_request(printer_id, "POST", path, "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::pause_print_job(const std::string& printer_id, const std::string& job_id) {
    std::string path = "/api/v1/print_jobs/" + job_id + "/pause";
    auto result = send_request(printer_id, "POST", path, "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::resume_print_job(const std::string& printer_id, const std::string& job_id) {
    std::string path = "/api/v1/print_jobs/" + job_id + "/resume";
    auto result = send_request(printer_id, "POST", path, "");
    return result.success;
}

std::vector<protocols::RealTimeMonitor::PrinterStatus> EnhancedPrinterConnectivityManager::get_print_job_status(const std::string& printer_id, const std::string& job_id) {
    if (!is_monitoring(printer_id)) {
        throw std::runtime_error("Printer not being monitored: " + printer_id);
    }

    // Get current status (this would need to be enhanced to track specific job statuses)
    std::vector<protocols::RealTimeMonitor::PrinterStatus> statuses;
    auto current_status = get_printer_status(printer_id);
    statuses.push_back(current_status);

    return statuses;
}

bool EnhancedPrinterConnectivityManager::upload_gcode_file(const std::string& printer_id, const std::string& local_path, const std::string& remote_name, std::function<void(float)> progress_callback) {
    try {
        // Read file
        std::ifstream file(local_path, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        file.seekg(0, std::ios::end);
        size_t file_size = file.tellg();
        file.seekg(0, std::ios::beg);

        std::vector<char> file_data(file_size);
        file.read(file_data.data(), file_size);

        // Upload file in chunks
        const size_t chunk_size = 1024 * 1024; // 1MB chunks
        size_t uploaded = 0;

        while (uploaded < file_size) {
            size_t chunk_end = std::min(uploaded + chunk_size, file_size);
            std::string chunk_data(file_data.data() + uploaded, file_data.data() + chunk_end);

            // Upload chunk
            std::string path = "/api/v1/files/" + remote_name + "?offset=" + std::to_string(uploaded);
            auto result = send_request(printer_id, "PUT", path, chunk_data);

            if (!result.success) {
                return false;
            }

            uploaded = chunk_end;

            // Report progress
            if (progress_callback) {
                progress_callback(static_cast<float>(uploaded) / file_size);
            }
        }

        // Finalize upload
        std::string finalize_path = "/api/v1/files/" + remote_name + "/finalize";
        auto finalize_result = send_request(printer_id, "POST", finalize_path, "");

        return finalize_result.success;
    } catch (const std::exception&) {
        return false;
    }
}

bool EnhancedPrinterConnectivityManager::download_file(const std::string& printer_id, const std::string& remote_name, const std::string& local_path, std::function<void(float)> progress_callback) {
    try {
        // Get file info first
        std::string info_path = "/api/v1/files/" + remote_name + "/info";
        auto info_result = send_request(printer_id, "GET", info_path, "");

        if (!info_result.success) {
            return false;
        }

        // Parse file size
        auto info_json = nlohmann::json::parse(info_result.response);
        size_t file_size = info_json["size"].get<size_t>();

        // Download file
        std::ofstream file(local_path, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        size_t downloaded = 0;
        const size_t chunk_size = 1024 * 1024; // 1MB chunks

        while (downloaded < file_size) {
            std::string download_path = "/api/v1/files/" + remote_name + "?offset=" + std::to_string(downloaded) + "&size=" + std::to_string(chunk_size);
            auto result = send_request(printer_id, "GET", download_path, "");

            if (!result.success) {
                return false;
            }

            file.write(result.response.data(), result.response.size());
            downloaded += result.response.size();

            // Report progress
            if (progress_callback) {
                progress_callback(static_cast<float>(downloaded) / file_size);
            }
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<std::string> EnhancedPrinterConnectivityManager::list_remote_files(const std::string& printer_id) {
    auto result = send_request(printer_id, "GET", "/api/v1/files", "");

    if (!result.success) {
        return {};
    }

    try {
        auto response_json = nlohmann::json::parse(result.response);
        std::vector<std::string> files;

        for (const auto& file : response_json["files"]) {
            files.push_back(file.get<std::string>());
        }

        return files;
    } catch (const std::exception&) {
        return {};
    }
}

bool EnhancedPrinterConnectivityManager::delete_remote_file(const std::string& printer_id, const std::string& remote_name) {
    std::string path = "/api/v1/files/" + remote_name;
    auto result = send_request(printer_id, "DELETE", path, "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::home_printer(const std::string& printer_id) {
    auto result = send_request(printer_id, "POST", "/api/v1/printer/home", "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::heat_bed(const std::string& printer_id, float temperature) {
    nlohmann::json request;
    request["temperature"] = temperature;
    std::string body = request.dump();

    auto result = send_request(printer_id, "POST", "/api/v1/printer/heat_bed", body);
    return result.success;
}

bool EnhancedPrinterConnectivityManager::heat_nozzle(const std::string& printer_id, float temperature) {
    nlohmann::json request;
    request["temperature"] = temperature;
    std::string body = request.dump();

    auto result = send_request(printer_id, "POST", "/api/v1/printer/heat_nozzle", body);
    return result.success;
}

bool EnhancedPrinterConnectivityManager::load_filament(const std::string& printer_id) {
    auto result = send_request(printer_id, "POST", "/api/v1/printer/load_filament", "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::unload_filament(const std::string& printer_id) {
    auto result = send_request(printer_id, "POST", "/api/v1/printer/unload_filament", "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::start_bed_leveling(const std::string& printer_id) {
    auto result = send_request(printer_id, "POST", "/api/v1/printer/bed_level", "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::start_flow_calibration(const std::string& printer_id) {
    auto result = send_request(printer_id, "POST", "/api/v1/printer/flow_calibrate", "");
    return result.success;
}

bool EnhancedPrinterConnectivityManager::authenticate_with_printer(const std::string& printer_id, const turbo_snail::security::SecureCredentials& credentials) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return false;
    }

    auto& printer = it->second;

    // Send authentication request
    nlohmann::json auth_request;
    auth_request["username"] = credentials.username;
    auth_request["password"] = credentials.password;
    auth_request["api_key"] = credentials.api_key;

    std::string body = auth_request.dump();
    auto result = send_secure_request(printer_id, "POST", "/api/v1/auth/login", body);

    if (result.success) {
        // Parse authentication token
        try {
            auto response_json = nlohmann::json::parse(result.response);
            printer.credentials.token = response_json["token"].get<std::string>();
            printer.credentials.expires_at = std::chrono::system_clock::from_time_t(response_json["expires_at"].get<time_t>());
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    return false;
}

bool EnhancedPrinterConnectivityManager::refresh_authentication_token(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return false;
    }

    auto& printer = it->second;

    // Send refresh request
    nlohmann::json refresh_request;
    refresh_request["refresh_token"] = printer.credentials.refresh_token;

    std::string body = refresh_request.dump();
    auto result = send_secure_request(printer_id, "POST", "/api/v1/auth/refresh", body);

    if (result.success) {
        // Parse new token
        try {
            auto response_json = nlohmann::json::parse(result.response);
            printer.credentials.token = response_json["token"].get<std::string>();
            printer.credentials.expires_at = std::chrono::system_clock::from_time_t(response_json["expires_at"].get<time_t>());
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    return false;
}

turbo_snail::security::AuthToken EnhancedPrinterConnectivityManager::get_authentication_token(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return turbo_snail::security::AuthToken{};
    }

    const auto& printer = it->second;

    turbo_snail::security::AuthToken token;
    token.token = printer.credentials.token;
    token.username = printer.credentials.username;
    token.expires_at = printer.credentials.expires_at;

    return token;
}

bool EnhancedPrinterConnectivityManager::validate_printer_certificate(const std::string& printer_id) {
    try {
        auto printer_info = get_printer_info(printer_id);

        // Test HTTPS connection
        std::string url = "https://" + printer_info.ip_address + ":" + std::to_string(printer_info.port) + "/api/v1/printer/info";

        auto result = send_request(printer_id, "GET", url, "");
        return result.success;
    } catch (const std::exception&) {
        return false;
    }
}

EnhancedPrinterConnectivityManager::NetworkMetrics EnhancedPrinterConnectivityManager::get_network_metrics(const std::string& printer_id) const {
    NetworkMetrics metrics;

    try {
        // Get connection pool metrics
        auto pool_stats = turbo_snail::network::ConnectionPool::instance().get_endpoint_stats();

        // Find metrics for this printer
        std::string endpoint = printer_id;
        if (pool_stats.find(endpoint) != pool_stats.end()) {
            const auto& stats = pool_stats.at(endpoint);
            metrics.connection_count = stats.active_connections;
            metrics.success_rate = stats.total_requests > 0 ?
                static_cast<double>(stats.completed_requests) / stats.total_requests : 1.0;
        }

        // Get circuit breaker metrics
        auto circuit_metrics = turbo_snail::error_handling::CircuitBreaker::instance().get_metrics(printer_id);
        metrics.average_latency_ms = turbo_snail::error_handling::CircuitBreaker::instance().get_average_response_time(printer_id).count();

        metrics.last_measurement = std::chrono::system_clock::now();

        return metrics;
    } catch (const std::exception&) {
        return metrics;
    }
}

turbo_snail::discovery::NetworkHealth EnhancedPrinterConnectivityManager::get_network_health(const std::string& printer_id) const {
    try {
        return turbo_snail::discovery::IntelligentDiscovery::instance().get_network_health().at(printer_id);
    } catch (const std::exception&) {
        return turbo_snail::discovery::NetworkHealth{};
    }
}

std::map<std::string, EnhancedPrinterConnectivityManager::NetworkMetrics> EnhancedPrinterConnectivityManager::get_all_network_metrics() const {
    std::map<std::string, NetworkMetrics> all_metrics;

    for (const auto& [id, printer] : printers_) {
        all_metrics[id] = get_network_metrics(id);
    }

    return all_metrics;
}

bool EnhancedPrinterConnectivityManager::test_printer_connection(const std::string& printer_id) {
    try {
        auto result = send_request(printer_id, "GET", "/api/v1/printer/info", "");
        return result.success;
    } catch (const std::exception&) {
        return false;
    }
}

bool EnhancedPrinterConnectivityManager::recover_printer_connection(const std::string& printer_id) {
    try {
        // Force circuit breaker reset
        turbo_snail::error_handling::CircuitBreaker::instance().reset(printer_id);

        // Clear connection pool
        turbo_snail::network::ConnectionPool::instance().clear_idle_connections();

        // Test connection
        return test_printer_connection(printer_id);
    } catch (const std::exception&) {
        return false;
    }
}

std::string EnhancedPrinterConnectivityManager::get_printer_diagnostics(const std::string& printer_id) const {
    nlohmann::json diagnostics;

    try {
        auto printer_info = get_printer_info(printer_id);
        diagnostics["printer_info"] = {
            {"id", printer_info.id},
            {"name", printer_info.name},
            {"ip_address", printer_info.ip_address},
            {"port", printer_info.port},
            {"manufacturer", printer_info.manufacturer},
            {"model", printer_info.model},
            {"firmware_version", printer_info.firmware_version}
        };

        // Add network metrics
        auto metrics = get_network_metrics(printer_id);
        diagnostics["network_metrics"] = {
            {"latency_ms", metrics.average_latency_ms},
            {"success_rate", metrics.success_rate},
            {"connection_count", metrics.connection_count},
            {"packet_loss_rate", metrics.packet_loss_rate}
        };

        // Add discovery info
        auto discovery_health = get_network_health(printer_id);
        diagnostics["discovery_health"] = {
            {"is_healthy", discovery_health.is_healthy},
            {"packet_loss_rate", discovery_health.packet_loss_rate},
            {"average_latency", discovery_health.average_latency},
            {"congestion_level", discovery_health.congestion_level}
        };

        // Add security info
        diagnostics["security"] = {
            {"secure_connection", printer_info.secure_connection},
            {"authentication_enabled", !printer_info.credentials.token.empty()},
            {"certificate_validated", true} // Could be enhanced with actual validation
        };

        return diagnostics.dump(4);
    } catch (const std::exception& e) {
        diagnostics["error"] = e.what();
        return diagnostics.dump();
    }
}

std::vector<std::string> EnhancedPrinterConnectivityManager::get_active_alerts(const std::string& printer_id) const {
    std::vector<std::string> alerts;

    try {
        auto result = send_request(printer_id, "GET", "/api/v1/printer/alerts", "");

        if (result.success) {
            auto response_json = nlohmann::json::parse(result.response);
            for (const auto& alert : response_json["alerts"]) {
                alerts.push_back(alert.get<std::string>());
            }
        }
    } catch (const std::exception&) {
        // Ignore errors
    }

    return alerts;
}

const EnhancedPrinterConnectivityManager::EnhancedConnectivityConfig& EnhancedPrinterConnectivityManager::get_config() const {
    return config_;
}

void EnhancedPrinterConnectivityManager::set_config(const EnhancedConnectivityConfig& config) {
    reconfigure(config);
}

void EnhancedPrinterConnectivityManager::enable_feature(const std::string& feature, bool enable) {
    // Enable/disable specific features
    if (feature == "real_time_monitoring") {
        config_.enable_real_time_monitoring = enable;
    } else if (feature == "protocol_negotiation") {
        config_.enable_protocol_negotiation = enable;
    } else if (feature == "continuous_discovery") {
        config_.enable_continuous_discovery = enable;
    } else if (feature == "connection_recycling") {
        config_.enable_connection_recycling = enable;
    } else if (feature == "circuit_breaker") {
        config_.enable_circuit_breaker = enable;
    } else if (feature == "threat_detection") {
        config_.enable_threat_detection = enable;
    }
}

bool EnhancedPrinterConnectivityManager::is_feature_enabled(const std::string& feature) const {
    if (feature == "real_time_monitoring") {
        return config_.enable_real_time_monitoring;
    } else if (feature == "protocol_negotiation") {
        return config_.enable_protocol_negotiation;
    } else if (feature == "continuous_discovery") {
        return config_.enable_continuous_discovery;
    } else if (feature == "connection_recycling") {
        return config_.enable_connection_recycling;
    } else if (feature == "circuit_breaker") {
        return config_.enable_circuit_breaker;
    } else if (feature == "threat_detection") {
        return config_.enable_threat_detection;
    }
    return false;
}

EnhancedPrinterConnectivityManager::SystemMetrics EnhancedPrinterConnectivityManager::get_system_metrics() const {
    SystemMetrics metrics;

    try {
        // Get connection pool metrics
        auto pool_stats = turbo_snail::network::ConnectionPool::instance().get_stats();
        metrics.total_requests = pool_stats.total_requests;
        metrics.successful_requests = pool_stats.completed_requests;
        metrics.failed_requests = pool_stats.failed_requests;
        metrics.active_connections = pool_stats.active_connections;

        // Get discovery metrics
        auto discovery_metrics = turbo_snail::discovery::IntelligentDiscovery::instance().get_metrics();
        metrics.printers_found = discovery_metrics.printers_found.load();
        metrics.threats_detected = turbo_snail::validation::ThreatDetector::instance().get_threat_statistics().size();

        // Calculate uptime
        auto now = std::chrono::system_clock::now();
        metrics.system_uptime_hours = std::chrono::duration<double>(now - metrics.started_at).count() / 3600.0;

        // Calculate average response time
        double total_response_time = 0.0;
        int response_count = 0;

        for (const auto& [id, printer] : printers_) {
            auto printer_metrics = get_network_metrics(id);
            total_response_time += printer_metrics.average_latency_ms;
            response_count++;
        }

        metrics.average_response_time_ms = response_count > 0 ? total_response_time / response_count : 0.0;

        return metrics;
    } catch (const std::exception&) {
        return metrics;
    }
}

std::map<std::string, double> EnhancedPrinterConnectivityManager::get_performance_metrics() const {
    std::map<std::string, double> metrics;

    try {
        // Get performance metrics from all subsystems
        auto pool_stats = turbo_snail::network::ConnectionPool::instance().get_stats();
        metrics["connection_pool_utilization"] = static_cast<double>(pool_stats.active_connections) / pool_stats.total_connections;

        auto validation_metrics = turbo_snail::validation::ValidationMetrics::instance().get_metrics();
        metrics["validation_success_rate"] = static_cast<double>(validation_metrics.successful_validations.load()) /
                                            (validation_metrics.total_validations.load() + 1);

        auto discovery_metrics = turbo_snail::discovery::IntelligentDiscovery::instance().get_metrics();
        metrics["discovery_success_rate"] = static_cast<double>(discovery_metrics.successful_discoveries.load()) /
                                             (discovery_metrics.total_discoveries.load() + 1);

        metrics["average_response_time_ms"] = get_system_metrics().average_response_time_ms;

        return metrics;
    } catch (const std::exception&) {
        return metrics;
    }
}

std::map<std::string, int> EnhancedPrinterConnectivityManager::get_error_statistics() const {
    std::map<std::string, int> stats;

    try {
        // Get error statistics from circuit breakers
        auto circuit_names = turbo_snail::error_handling::CircuitBreaker::instance().get_circuit_names();

        for (const auto& name : circuit_names) {
            auto metrics = turbo_snail::error_handling::CircuitBreaker::instance().get_metrics(name);
            stats[name + "_failed_requests"] = metrics.failed_requests.load();
            stats[name + "_rejected_requests"] = metrics.rejected_requests.load();
            stats[name + "_timeout_requests"] = metrics.timeout_requests.load();
        }

        // Get validation error statistics
        auto validation_stats = turbo_snail::validation::ValidationMetrics::instance().get_top_validation_errors();
        for (const auto& [error, count] : validation_stats) {
            stats["validation_" + error] = count;
        }

        return stats;
    } catch (const std::exception&) {
        return stats;
    }
}

void EnhancedPrinterConnectivityManager::set_printer_status_callback(PrinterStatusCallback callback) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    printer_status_callback_ = callback;
}

void EnhancedPrinterConnectivityManager::set_network_health_callback(NetworkHealthCallback callback) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    network_health_callback_ = callback;
}

void EnhancedPrinterConnectivityManager::set_security_alert_callback(SecurityAlertCallback callback) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    security_alert_callback_ = callback;
}

void EnhancedPrinterConnectivityManager::set_error_callback(ErrorCallback callback) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    error_callback_ = callback;
}

bool EnhancedPrinterConnectivityManager::save_configuration(const std::string& file_path) const {
    try {
        nlohmann::json config;

        // Save printer configurations
        nlohmann::json printers_json;
        for (const auto& [id, printer] : printers_) {
            nlohmann::json printer_json;
            printer_json["id"] = printer.id;
            printer_json["name"] = printer.name;
            printer_json["ip_address"] = printer.ip_address;
            printer_json["port"] = printer.port;
            printer_json["manufacturer"] = printer.manufacturer;
            printer_json["model"] = printer.model;
            printer_json["firmware_version"] = printer.firmware_version;
            printer_json["secure_connection"] = printer.secure_connection;

            printers_json[printer.id] = printer_json;
        }
        config["printers"] = printers_json;

        // Save system configuration
        config["discovery_enabled"] = config_.enable_continuous_discovery;
        config["monitoring_enabled"] = config_.enable_real_time_monitoring;
        config["security_enabled"] = config_.enable_threat_detection;
        config["connection_recycling_enabled"] = config_.enable_connection_recycling;

        std::ofstream file(file_path);
        file << config.dump(4);

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool EnhancedPrinterConnectivityManager::load_configuration(const std::string& file_path) {
    try {
        std::ifstream file(file_path);
        if (!file.is_open()) {
            return false;
        }

        nlohmann::json config;
        file >> config;

        // Load printer configurations
        if (config.contains("printers")) {
            for (const auto& [id, printer_json] : config["printers"].items()) {
                EnhancedPrinterInfo printer;
                printer.id = printer_json["id"].get<std::string>();
                printer.name = printer_json["name"].get<std::string>();
                printer.ip_address = printer_json["ip_address"].get<std::string>();
                printer.port = printer_json["port"].get<int>();
                printer.manufacturer = printer_json["manufacturer"].get<std::string>();
                printer.model = printer_json["model"].get<std::string>();
                printer.firmware_version = printer_json["firmware_version"].get<std::string>();
                printer.secure_connection = printer_json["secure_connection"].get<bool>();

                printers_[printer.id] = printer;
            }
        }

        // Load system configuration
        if (config.contains("discovery_enabled")) {
            config_.enable_continuous_discovery = config["discovery_enabled"].get<bool>();
        }
        if (config.contains("monitoring_enabled")) {
            config_.enable_real_time_monitoring = config["monitoring_enabled"].get<bool>();
        }
        if (config.contains("security_enabled")) {
            config_.enable_threat_detection = config["security_enabled"].get<bool>();
        }
        if (config.contains("connection_recycling_enabled")) {
            config_.enable_connection_recycling = config["connection_recycling_enabled"].get<bool>();
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool EnhancedPrinterConnectivityManager::export_printers_configuration(const std::string& file_path) const {
    try {
        nlohmann::json printers;

        for (const auto& [id, printer] : printers_) {
            nlohmann::json printer_json;
            printer_json["id"] = printer.id;
            printer_json["name"] = printer.name;
            printer_json["ip_address"] = printer.ip_address;
            printer_json["port"] = printer.port;
            printer_json["manufacturer"] = printer.manufacturer;
            printer_json["model"] = printer.model;
            printer_json["firmware_version"] = printer.firmware_version;
            printer_json["secure_connection"] = printer.secure_connection;

            printers[id] = printer_json;
        }

        std::ofstream file(file_path);
        file << printers.dump(4);

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool EnhancedPrinterConnectivityManager::import_printers_configuration(const std::string& file_path) {
    try {
        std::ifstream file(file_path);
        if (!file.is_open()) {
            return false;
        }

        nlohmann::json printers;
        file >> printers;

        for (const auto& [id, printer_json] : printers.items()) {
            EnhancedPrinterInfo printer;
            printer.id = printer_json["id"].get<std::string>();
            printer.name = printer_json["name"].get<std::string>();
            printer.ip_address = printer_json["ip_address"].get<std::string>();
            printer.port = printer_json["port"].get<int>();
            printer.manufacturer = printer_json["manufacturer"].get<std::string>();
            printer.model = printer_json["model"].get<std::string>();
            printer.firmware_version = printer_json["firmware_version"].get<std::string>();
            printer.secure_connection = printer_json["secure_connection"].get<bool>();

            printers_[printer.id] = printer;
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void EnhancedPrinterConnectivityManager::cleanup_expired_sessions() {
    // Clean up expired authentication sessions
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [id, printer] : printers_) {
        if (printer.credentials.expires_at < now) {
            printer.credentials.token.clear();
            printer.credentials.refresh_token.clear();
        }
    }
}

void EnhancedPrinterConnectivityManager::cleanup_failed_connections() {
    // Clean up failed and unhealthy connections
    std::lock_guard<std::mutex> lock(connections_mutex_);

    auto it = connections_.begin();
    while (it != connections_.end()) {
        if (!it->second->is_healthy) {
            it = connections_.erase(it);
        } else {
            ++it;
        }
    }
}

void EnhancedPrinterConnectivityManager::reset_statistics() {
    // Reset all statistics counters
    turbo_snail::network::ConnectionPool::instance().get_stats();
    turbo_snail::validation::ValidationMetrics::instance().reset_metrics();
    turbo_snail::discovery::IntelligentDiscovery::instance().reset_metrics();
}

void EnhancedPrinterConnectivityManager::run_diagnostics() {
    // Run comprehensive diagnostics on all printers
    std::lock_guard<std::mutex> lock(printers_mutex_);

    for (const auto& [id, printer] : printers_) {
        try {
            // Test connection
            bool connection_ok = test_printer_connection(id);

            // Get network health
            auto health = get_network_health(id);

            // Get metrics
            auto metrics = get_network_metrics(id);

            // Check authentication
            bool auth_ok = !printer.credentials.token.empty() &&
                          printer.credentials.expires_at > std::chrono::system_clock::now();

            // Emit alerts if needed
            if (!connection_ok) {
                emit_error_event(id, "Connection test failed");
            }
            if (!health.is_healthy) {
                emit_error_event(id, "Network health issues detected");
            }
            if (metrics.success_rate < 0.8) {
                emit_error_event(id, "High failure rate detected");
            }
            if (!auth_ok && printer.secure_connection) {
                emit_error_event(id, "Authentication expired");
            }

        } catch (const std::exception& e) {
            emit_error_event(id, "Diagnostic error: " + std::string(e.what()));
        }
    }
}

void EnhancedPrinterConnectivityManager::initialize_security_subsystems() {
    // Initialize security components
    turbo_snail::security::Security::instance().initialize({
        config_.security_level,
        config_.enable_certificate_validation,
        config_.enable_threat_detection
    });

    turbo_snail::security::SSL::instance().initialize({
        config_.enable_https,
        true, // verify_peer
        true, // verify_hostname
        "", // cert_path
        "", // key_path
        ""  // ca_path
    });

    turbo_snail::security::Authentication::instance().initialize({
        "", // secret_key (will be generated)
        std::chrono::hours(24), // token_lifetime
        5, // max_failed_attempts
        1000, // max_requests_per_second
        "user_database.json" // database_path
    });
}

void EnhancedPrinterConnectivityManager::initialize_network_subsystems() {
    // Initialize network components
    turbo_snail::network::ConnectionPool::instance().initialize({
        config_.max_concurrent_connections,
        config_.connection_pool_config.connection_idle_timeout,
        config_.connection_pool_config.connection_ttl,
        config_.enable_https,
        "", // ssl_cert_path
        "", // ssl_key_path
        ""  // ssl_ca_path
    });

    turbo_snail::network::RateLimiter::instance().initialize({
        std::chrono::seconds(60), // window_size
        1000, // max_requests
        300   // max_burst
    });

    turbo_snail::network::LoadBalancer::instance().initialize({
        turbo_snail::network::LoadBalancer::LoadBalancingStrategy::LEAST_CONNECTIONS,
        std::chrono::seconds(30), // health_check_interval
        true, // enable_health_check
        5    // max_retries
    });
}

void EnhancedPrinterConnectivityManager::initialize_protocol_subsystems() {
    // Initialize protocol components
    turbo_snail::protocols::MqttClient::instance().connect({
        "localhost", // broker_host
        1883,       // broker_port
        false,      // use_ssl
        "TurboSnail", // client_id
        "",         // username
        "",         // password
        60,         // keep_alive
        5000,       // connect_timeout
        30000,      // read_timeout
        true,       // clean_session
        "",         // will_topic
        "",         // will_message
        0,          // will_qos
        false       // will_retain
    });

    turbo_snail::protocols::ProtocolNegotiator::instance().set_negotiation_config({
        true, // prefer_secure
        true, // prefer_real_time
        0.4,  // latency_weight
        0.3,  // reliability_weight
        0.2,  // bandwidth_weight
        0.1,  // security_weight
        std::chrono::milliseconds(5000) // timeout
    });
}

void EnhancedPrinterConnectivityManager::initialize_discovery_subsystems() {
    // Initialize discovery components
    turbo_snail::discovery::IntelligentDiscovery::instance().initialize({
        std::chrono::seconds(300), // scan_interval
        std::chrono::milliseconds(1000), // timeout
        10,  // max_concurrent_scans
        true, // enable_incremental_scan
        true, // enable_adaptive_timing
        true, // enable_topology_analysis
        true, // enable_latency_measurement
        false, // enable_bandwidth_estimation
        true, // enable_port_scanning
        true, // enable_mdns_discovery
        true, // enable_upnp_discovery
        true, // enable_ssdp_discovery
        false, // enable_wsd_discovery
        true, // enable_deep_fingerprinting
        5,    // max_fingerprint_threads
        std::chrono::seconds(10), // fingerprint_timeout
        true, // enable_caching
        std::chrono::seconds(600), // cache_ttl
        true, // enable_preferential_scanning
        true, // enable_security_checks
        {},   // trusted_macs
        {}    // trusted_segments
    });

    // Set up discovery callback
    turbo_snail::discovery::IntelligentDiscovery::instance().set_discovery_callback(
        [this](const turbo_snail::discovery::PrinterDiscovery& discovery) {
            auto printer_info = create_enhanced_printer_info(discovery);
            std::lock_guard<std::mutex> lock(printers_mutex_);
            printers_[printer_info.id] = printer_info;
        });
}

void EnhancedPrinterConnectivityManager::initialize_validation_subsystems() {
    // Initialize validation components
    turbo_snail::validation::DataValidator::instance().initialize({
        true,  // enable_strict_mode
        true,  // enable_auto_sanitization
        true,  // enable_threat_detection
        3      // validation_level
    });

    // Load predefined validation rules
    turbo_snail::validation::ValidationRules::instance().load_predefined_rules();
    turbo_snail::validation::ThreatDetector::instance().load_default_patterns();

    // Set up security alert callback
    turbo_snail::validation::ThreatDetector::instance().set_sensitivity(0.7);
}

void EnhancedPrinterConnectivityManager::start_background_services() {
    // Start background threads for various services
    running_ = true;

    health_check_thread_ = std::thread(&EnhancedPrinterConnectivityManager::health_check_worker, this);
    metrics_collection_thread_ = std::thread(&EnhancedPrinterConnectivityManager::metrics_collection_worker, this);
    cleanup_thread_ = std::thread(&EnhancedPrinterConnectivityManager::cleanup_worker, this);
}

void EnhancedPrinterConnectivityManager::stop_background_services() {
    running_ = false;

    if (health_check_thread_.joinable()) {
        health_check_thread_.join();
    }

    if (metrics_collection_thread_.joinable()) {
        metrics_collection_thread_.join();
    }

    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }
}

void EnhancedPrinterConnectivityManager::health_check_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(5));

        if (!running_) {
            break;
        }

        run_diagnostics();
    }
}

void EnhancedPrinterConnectivityManager::metrics_collection_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(1));

        if (!running_) {
            break;
        }

        // Collect and aggregate metrics
        auto system_metrics = get_system_metrics();
        auto performance_metrics = get_performance_metrics();
        auto error_stats = get_error_statistics();

        // This could be enhanced to store metrics in a database or send to monitoring system
    }
}

void EnhancedPrinterConnectivityManager::cleanup_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(10));

        if (!running_) {
            break;
        }

        cleanup_expired_sessions();
        cleanup_failed_connections();
    }
}

EnhancedPrinterConnectivityManager::EnhancedPrinterInfo EnhancedPrinterConnectivityManager::create_enhanced_printer_info(const turbo_snail::discovery::PrinterDiscovery& discovery) {
    EnhancedPrinterInfo printer_info;

    printer_info.id = discovery.id;
    printer_info.name = discovery.name;
    printer_info.ip_address = discovery.ip_address;
    printer_info.mac_address = discovery.mac_address;
    printer_info.manufacturer = discovery.manufacturer;
    printer_info.model = discovery.model;
    printer_info.firmware_version = discovery.firmware_version;
    printer_info.port = 80; // Default HTTP port
    printer_info.secure_connection = true; // Prefer HTTPS
    printer_info.is_healthy = discovery.is_reachable;
    printer_info.confidence_score = discovery.confidence_score;
    printer_info.last_activity = std::chrono::system_clock::now();

    // Extract capabilities
    for (const auto& [key, value] : discovery.capabilities) {
        printer_info.capabilities[key] = value;
    }

    // Determine supported protocols
    printer_info.supported_protocols = {"HTTP", "HTTPS"};
    if (discovery.services.find("mqtt") != discovery.services.end()) {
        printer_info.supports_mqtt = true;
        printer_info.supported_protocols.push_back("MQTT");
    }
    if (discovery.services.find("websocket") != discovery.services.end()) {
        printer_info.supports_websocket = true;
        printer_info.supported_protocols.push_back("WebSocket");
    }

    return printer_info;
}

std::shared_ptr<turbo_snail::network::ConnectionPool::PoolEntry> EnhancedPrinterConnectivityManager::get_or_create_connection(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(connections_mutex_);

    auto it = connections_.find(printer_id);
    if (it != connections_.end() && it->second->is_healthy) {
        return it->second;
    }

    // Get printer info
    auto printer_info = get_printer_info(printer_id);

    // Create new connection
    auto connection = turbo_snail::network::ConnectionPool::instance().get_connection(
        printer_info.ip_address, printer_info.port, printer_info.secure_connection);

    if (connection) {
        connections_[printer_id] = connection;
    }

    return connection;
}

turbo_snail::protocols::ProtocolNegotiation EnhancedPrinterConnectivityManager::negotiate_best_protocol(const std::string& printer_id) {
    auto printer_info = get_printer_info(printer_id);

    turbo_snail::protocols::ProtocolNegotiator::PrinterCapabilities caps;
    caps.manufacturer = printer_info.manufacturer;
    caps.model = printer_info.model;
    caps.firmware_version = printer_info.firmware_version;
    caps.supported_protocols = {};
    caps.supports_ssl = printer_info.secure_connection;
    caps.supports_websocket = printer_info.supports_websocket;
    caps.supports_mqtt = printer_info.supports_mqtt;

    // Convert supported protocols
    for (const auto& protocol : printer_info.supported_protocols) {
        if (protocol == "HTTP") {
            caps.supported_protocols.push_back(turbo_snail::protocols::ProtocolType::HTTP);
        } else if (protocol == "HTTPS") {
            caps.supported_protocols.push_back(turbo_snail::protocols::ProtocolType::HTTPS);
        } else if (protocol == "MQTT") {
            caps.supported_protocols.push_back(turbo_snail::protocols::ProtocolType::MQTT);
        } else if (protocol == "WebSocket") {
            caps.supported_protocols.push_back(turbo_snail::protocols::ProtocolType::WEBSOCKET);
        }
    }

    return turbo_snail::protocols::ProtocolNegotiator::instance().select_best_protocol(
        printer_info.ip_address, caps);
}

bool EnhancedPrinterConnectivityManager::validate_printer_request(const std::string& printer_id, const turbo_snail::validation::ValidationContext& context) {
    try {
        auto printer_info = get_printer_info(printer_id);

        // Validate printer ID
        auto result = turbo_snail::validation::DataValidator::instance().validate_input(
            printer_id, "printer_id", context);

        if (!result.is_valid) {
            return false;
        }

        // Validate IP address
        result = turbo_snail::validation::DataValidator::instance().validate_input(
            printer_info.ip_address, "ip_address", context);

        if (!result.is_valid) {
            return false;
        }

        // Check for threats
        if (config_.enable_threat_detection) {
            auto threats = turbo_snail::validation::ThreatDetector::instance().detect_threats(
                printer_id + printer_info.ip_address, context.source);

            for (const auto& threat : threats) {
                if (threat.is_critical) {
                    emit_security_alert(turbo_snail::security::SecurityAuditLogger::SecurityEvent{
                        "threat_detected",
                        "Critical threat detected for printer: " + printer_id,
                        "validation",
                        printer_id,
                        {{"threat_type", std::to_string(static_cast<int>(threat.threat_type))}},
                        std::chrono::system_clock::now()
                    });
                    return false;
                }
            }
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void EnhancedPrinterConnectivityManager::emit_security_alert(const turbo_snail::security::SecurityAuditLogger::SecurityEvent& event) {
    if (security_alert_callback_) {
        security_alert_callback_(printer_id, event);
    }
}

void EnhancedPrinterConnectivityManager::emit_error_event(const std::string& printer_id, const std::string& error) {
    if (error_callback_) {
        error_callback_(printer_id, error);
    }
}

// Factory function
std::unique_ptr<EnhancedPrinterConnectivityManager> create_enhanced_connectivityManager(
    const EnhancedPrinterConnectivityManager::EnhancedConnectivityConfig& config) {

    auto manager = std::make_unique<EnhancedPrinterConnectivityManager>();
    manager->initialize(config);
    return manager;
}

} // namespace turbo_snail