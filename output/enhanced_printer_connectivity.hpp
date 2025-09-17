#pragma once

/**
 * @file enhanced_printer_connectivity.hpp
 * @brief Enhanced Printer Connectivity System for TurboSnail
 *
 * This header integrates all the advanced printer connectivity features:
 * - Security and authentication (HTTPS/TLS, token management, input validation)
 * - Connection pooling and performance optimization
 * - Circuit breaker and error recovery mechanisms
 * - MQTT/WebSocket protocol support for real-time communication
 * - Intelligent network discovery algorithms
 * - Data validation and security improvements
 */

#include "security/printer_security.hpp"
#include "network/connection_pool.hpp"
#include "error_handling/circuit_breaker.hpp"
#include "protocols/mqtt_websocket_support.hpp"
#include "discovery/intelligent_discovery.hpp"
#include "validation/data_validator.hpp"

namespace turbo_snail {

// Enhanced printer connectivity manager that combines all improvements
class EnhancedPrinterConnectivityManager {
public:
    // Enhanced printer information with security and protocol support
    struct EnhancedPrinterInfo {
        std::string id;
        std::string name;
        std::string manufacturer;
        std::string model;
        std::string firmware_version;

        // Connection details
        std::string ip_address;
        int port = 80;
        std::vector<std::string> supported_protocols;
        std::string preferred_protocol;
        bool secure_connection = true;

        // Security
        security::SecureCredentials credentials;
        security::SecurityLevel security_level = security::SecurityLevel::STANDARD;
        std::string certificate_fingerprint;

        // Capabilities
        bool supports_real_time = false;
        bool supports_mqtt = false;
        bool supports_websocket = false;
        bool supports_https = true;
        std::map<std::string, std::string> capabilities;

        // Network info
        std::string mac_address;
        std::string network_segment;
        std::chrono::milliseconds average_latency{0};
        double network_reliability = 1.0;

        // Health and status
        bool is_healthy = true;
        std::chrono::system_clock::time_point last_health_check;
        std::chrono::system_clock::time_point last_activity;
    };

    // Configuration for enhanced connectivity
    struct EnhancedConnectivityConfig {
        // Security configuration
        security::SecurityLevel security_level = security::SecurityLevel::STANDARD;
        bool enforce_https = true;
        bool enable_certificate_validation = true;

        // Performance configuration
        network::ConnectionPoolConfig connection_pool_config;
        int max_concurrent_connections = 10;
        bool enable_connection_recycling = true;

        // Error handling configuration
        error_handling::CircuitBreakerConfig circuit_breaker_config;
        error_handling::RetryPolicy::RetryConfig retry_config;
        bool enable_circuit_breaker = true;
        bool enable_retry_mechanism = true;

        // Protocol configuration
        protocols::ProtocolType preferred_protocol = protocols::ProtocolType::HTTPS;
        bool enable_protocol_negotiation = true;
        bool enable_real_time_monitoring = true;

        // Discovery configuration
        discovery::DiscoveryConfig discovery_config;
        bool enable_continuous_discovery = true;
        bool enable_intelligent_scanning = true;

        // Validation configuration
        validation::ValidationContext validation_context;
        bool enable_input_validation = true;
        bool enable_threat_detection = true;

        // Monitoring configuration
        bool enable_metrics_collection = true;
        bool enable_health_monitoring = true;
        std::chrono::seconds health_check_interval{30};
    };

    static EnhancedPrinterConnectivityManager& instance();

    // Initialization and configuration
    void initialize(const EnhancedConnectivityConfig& config = EnhancedConnectivityConfig{});
    void shutdown();
    void reconfigure(const EnhancedConnectivityConfig& config);

    // Enhanced printer discovery
    std::vector<EnhancedPrinterInfo> discover_printers();
    std::future<std::vector<EnhancedPrinterInfo>> discover_printers_async();
    std::vector<EnhancedPrinterInfo> get_discovered_printers() const;

    // Printer management
    bool add_printer(const EnhancedPrinterInfo& printer_info);
    bool remove_printer(const std::string& printer_id);
    bool update_printer(const std::string& printer_id, const EnhancedPrinterInfo& updated_info);
    EnhancedPrinterInfo get_printer_info(const std::string& printer_id) const;
    std::vector<EnhancedPrinterInfo> get_all_printers() const;

    // Connection management with enhanced features
    bool connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer(const std::string& printer_id);
    bool is_printer_connected(const std::string& printer_id) const;
    std::string get_printer_connection_status(const std::string& printer_id) const;

    // Enhanced communication with automatic protocol selection
    struct CommunicationResult {
        bool success = false;
        std::string response;
        std::string error_message;
        protocols::ProtocolType protocol_used;
        std::chrono::milliseconds latency{0};
        int attempt_count = 0;
        std::map<std::string, std::string> metrics;
    };

    CommunicationResult send_request(const std::string& printer_id, const std::string& method,
                                  const std::string& path, const std::string& body = "");
    CommunicationResult send_secure_request(const std::string& printer_id, const std::string& method,
                                           const std::string& path, const std::string& body = "");

    // Real-time monitoring and control
    bool start_real_time_monitoring(const std::string& printer_id);
    void stop_real_time_monitoring(const std::string& printer_id);
    bool is_monitoring(const std::string& printer_id) const;
    protocols::RealTimeMonitor::PrinterStatus get_printer_status(const std::string& printer_id);

    // Print job management with enhanced reliability
    struct PrintJobRequest {
        std::string id;
        std::string name;
        std::string gcode_file_path;
        std::string material_type;
        std::string bed_type;
        float nozzle_temp = 220.0f;
        float bed_temp = 60.0f;
        int layer_count = 0;
        float estimated_time = 0.0f;
        float filament_used = 0.0f;

        // Enhanced features
        bool enable_real_time_updates = true;
        int priority = 0;
        std::map<std::string, std::string> custom_parameters;
    };

    std::string submit_print_job(const std::string& printer_id, const PrintJobRequest& job_request);
    bool cancel_print_job(const std::string& printer_id, const std::string& job_id);
    bool pause_print_job(const std::string& printer_id, const std::string& job_id);
    bool resume_print_job(const std::string& printer_id, const std::string& job_id);
    std::vector<protocols::RealTimeMonitor::PrinterStatus> get_print_job_status(const std::string& printer_id, const std::string& job_id);

    // File operations with enhanced security
    bool upload_gcode_file(const std::string& printer_id, const std::string& local_path,
                          const std::string& remote_name, std::function<void(float)> progress_callback = nullptr);
    bool download_file(const std::string& printer_id, const std::string& remote_name,
                       const std::string& local_path, std::function<void(float)> progress_callback = nullptr);
    std::vector<std::string> list_remote_files(const std::string& printer_id);
    bool delete_remote_file(const std::string& printer_id, const std::string& remote_name);

    // Printer control with enhanced reliability
    bool home_printer(const std::string& printer_id);
    bool heat_bed(const std::string& printer_id, float temperature);
    bool heat_nozzle(const std::string& printer_id, float temperature);
    bool load_filament(const std::string& printer_id);
    bool unload_filament(const std::string& printer_id);
    bool start_bed_leveling(const std::string& printer_id);
    bool start_flow_calibration(const std::string& printer_id);

    // Security and authentication
    bool authenticate_with_printer(const std::string& printer_id, const security::SecureCredentials& credentials);
    bool refresh_authentication_token(const std::string& printer_id);
    security::AuthToken get_authentication_token(const std::string& printer_id) const;
    bool validate_printer_certificate(const std::string& printer_id);

    // Network and performance monitoring
    struct NetworkMetrics {
        double latency_ms = 0.0;
        double packet_loss_rate = 0.0;
        double bandwidth_mbps = 0.0;
        int connection_count = 0;
        double success_rate = 1.0;
        std::chrono::system_clock::time_point last_measurement;
    };

    NetworkMetrics get_network_metrics(const std::string& printer_id) const;
    discovery::NetworkHealth get_network_health(const std::string& printer_id) const;
    std::map<std::string, NetworkMetrics> get_all_network_metrics() const;

    // Error handling and recovery
    bool test_printer_connection(const std::string& printer_id);
    bool recover_printer_connection(const std::string& printer_id);
    std::string get_printer_diagnostics(const std::string& printer_id) const;
    std::vector<std::string> get_active_alerts(const std::string& printer_id) const;

    // Configuration and settings
    const EnhancedConnectivityConfig& get_config() const;
    void set_config(const EnhancedConnectivityConfig& config);
    void enable_feature(const std::string& feature, bool enable);
    bool is_feature_enabled(const std::string& feature) const;

    // Metrics and analytics
    struct SystemMetrics {
        uint64_t total_requests = 0;
        uint64_t successful_requests = 0;
        uint64_t failed_requests = 0;
        uint64_t active_connections = 0;
        uint64_t monitored_printers = 0;
        uint64_t threats_detected = 0;
        double average_response_time_ms = 0.0;
        double system_uptime_hours = 0.0;
        std::chrono::system_clock::time_point started_at;
    };

    SystemMetrics get_system_metrics() const;
    std::map<std::string, double> get_performance_metrics() const;
    std::map<std::string, int> get_error_statistics() const;

    // Event handling
    using PrinterStatusCallback = std::function<void(const std::string&, const protocols::RealTimeMonitor::PrinterStatus&)>;
    using NetworkHealthCallback = std::function<void(const std::string&, const discovery::NetworkHealth&)>;
    using SecurityAlertCallback = std::function<void(const std::string&, const security::SecurityAuditLogger::SecurityEvent&)>;
    using ErrorCallback = std::function<void(const std::string&, const std::string&)>;

    void set_printer_status_callback(PrinterStatusCallback callback);
    void set_network_health_callback(NetworkHealthCallback callback);
    void set_security_alert_callback(SecurityAlertCallback callback);
    void set_error_callback(ErrorCallback callback);

    // Persistence and backup
    bool save_configuration(const std::string& file_path) const;
    bool load_configuration(const std::string& file_path);
    bool export_printers_configuration(const std::string& file_path) const;
    bool import_printers_configuration(const std::string& file_path);

    // Maintenance and cleanup
    void cleanup_expired_sessions();
    void cleanup_failed_connections();
    void reset_statistics();
    void run_diagnostics();

private:
    EnhancedPrinterConnectivityManager() = default;
    ~EnhancedPrinterConnectivityManager();

    EnhancedConnectivityConfig config_;
    std::map<std::string, EnhancedPrinterInfo> printers_;
    std::map<std::string, std::shared_ptr<network::ConnectionPool::PoolEntry>> connections_;
    std::map<std::string, std::unique_ptr<protocols::RealTimeMonitor>> monitors_;

    // Event callbacks
    PrinterStatusCallback printer_status_callback_;
    NetworkHealthCallback network_health_callback_;
    SecurityAlertCallback security_alert_callback_;
    ErrorCallback error_callback_;

    // Threading and synchronization
    mutable std::mutex printers_mutex_;
    mutable std::mutex connections_mutex_;
    mutable std::mutex monitors_mutex_;
    std::atomic<bool> initialized_{false};

    // Background services
    std::thread health_check_thread_;
    std::thread metrics_collection_thread_;
    std::thread cleanup_thread_;
    std::atomic<bool> running_{false};

    // Private methods
    void initialize_security_subsystems();
    void initialize_network_subsystems();
    void initialize_protocol_subsystems();
    void initialize_discovery_subsystems();
    void initialize_validation_subsystems();

    void start_background_services();
    void stop_background_services();

    void health_check_worker();
    void metrics_collection_worker();
    void cleanup_worker();

    EnhancedPrinterInfo create_enhanced_printer_info(const discovery::PrinterDiscovery& discovery);
    std::shared_ptr<network::ConnectionPool::PoolEntry> get_or_create_connection(const std::string& printer_id);
    protocols::ProtocolNegotiation negotiate_best_protocol(const std::string& printer_id);
    bool validate_printer_request(const std::string& printer_id, const validation::ValidationContext& context);
    void emit_security_alert(const security::SecurityAuditLogger::SecurityEvent& event);
    void emit_error_event(const std::string& printer_id, const std::string& error);
};

// Factory function for easy initialization
std::unique_ptr<EnhancedPrinterConnectivityManager> create_enhanced_connectivityManager(
    const EnhancedPrinterConnectivityManager::EnhancedConnectivityConfig& config = EnhancedPrinterConnectivityManager::EnhancedConnectivityConfig{});

} // namespace turbo_snail