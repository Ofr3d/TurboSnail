#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <set>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <future>
#include <functional>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>

#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"
#include "../discovery/intelligent_discovery.hpp"

namespace turbo_snail::printer::discovery {

// Discovery method types
enum class DiscoveryMethod {
    AUTOMATIC_NETWORK,
    MANUAL_IP,
    USB_SERIAL,
    CLOUD_SERVICE,
    MDNS_BONJOUR,
    UPNP,
    ZEROCONF
};

// Printer discovery result
struct DiscoveredPrinter {
    std::string id;
    std::string name;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;

    // Connection details
    std::string ip_address;
    int port = 80;
    std::string serial_port;
    std::string connection_type; // "network", "usb", "cloud"

    // Capabilities
    std::map<std::string, bool> capabilities;
    std::vector<std::string> supported_materials;

    // Status
    bool is_online = false;
    bool is_configured = false;
    double confidence_score = 0.0;
    std::chrono::system_clock::time_point discovered_at;
    std::chrono::system_clock::time_point last_seen;

    // Cloud service info
    std::string cloud_service;
    std::string cloud_device_id;

    // Convert to PrinterInfo
    PrinterInfo to_printer_info() const;
};

// Discovery progress
struct DiscoveryProgress {
    int total_steps = 0;
    int current_step = 0;
    std::string current_stage;
    double progress = 0.0;
    std::string status_message;
    std::vector<std::string> discovered_printers;
    std::vector<std::string> errors;
};

// Discovery configuration
struct DiscoveryConfig {
    // Network discovery
    bool enable_network_scan = true;
    std::vector<std::string> network_ranges = {"192.168.1.0/24", "10.0.0.0/8"};
    std::chrono::seconds network_timeout{30};
    int max_concurrent_scans = 10;

    // USB discovery
    bool enable_usb_scan = true;
    std::vector<std::string> usb_vendor_ids = {"2BC5", "2C99", "0483"}; // Bambu, Prusa, Creality
    std::vector<int> baud_rates = {115200, 250000};

    // Cloud services
    bool enable_cloud_discovery = true;
    bool enable_bambu_cloud = true;
    bool enable_prusa_connect = true;
    bool enable_octoprint = true;

    // Service discovery
    bool enable_mdns = true;
    bool enable_upnp = true;
    bool enable_zeroconf = true;

    // Performance
    bool enable_caching = true;
    std::chrono::seconds cache_ttl{600}; // 10 minutes
    bool enable_background_discovery = true;
    std::chrono::seconds background_interval{300}; // 5 minutes
};

// Main printer discovery manager
class PrinterDiscoveryManager {
public:
    static PrinterDiscoveryManager& instance();

    // Initialization
    void initialize(const DiscoveryConfig& config = DiscoveryConfig{});
    void shutdown();

    // Discovery methods
    void start_discovery(DiscoveryMethod method);
    void stop_discovery();
    bool is_discovering() const;

    // Manual discovery
    std::vector<DiscoveredPrinter> discover_by_ip(const std::string& ip_address, int port = 80);
    std::vector<DiscoveredPrinter> discover_by_hostname(const std::string& hostname);
    std::vector<DiscoveredPrinter> discover_by_serial(const std::string& serial_port);
    std::vector<DiscoveredPrinter> discover_usb_printers();

    // Cloud discovery
    std::vector<DiscoveredPrinter> discover_bambu_cloud_printers(const std::string& auth_token);
    std::vector<DiscoveredPrinter> discover_prusa_connect_printers(const std::string& api_key);
    std::vector<DiscoveredPrinter> discover_octoprint_printers(const std::string& api_key);

    // Service discovery
    std::vector<DiscoveredPrinter> discover_mdns_printers();
    std::vector<DiscoveredPrinter> discover_upnp_printers();
    std::vector<DiscoveredPrinter> discover_zeroconf_printers();

    // Discovery results
    std::vector<DiscoveredPrinter> get_discovered_printers() const;
    DiscoveredPrinter get_printer_by_id(const std::string& id) const;
    std::vector<DiscoveredPrinter> get_printers_by_manufacturer(const std::string& manufacturer) const;

    // Printer management
    bool save_printer(const DiscoveredPrinter& printer);
    bool remove_printer(const std::string& printer_id);
    std::vector<DiscoveredPrinter> get_saved_printers() const;
    bool configure_printer(const std::string& printer_id, const std::map<std::string, std::string>& config);

    // Printer testing
    bool test_printer_connection(const std::string& printer_id);
    bool validate_printer_capabilities(const std::string& printer_id);
    std::map<std::string, bool> get_printer_status(const std::string& printer_id);

    // Progress monitoring
    DiscoveryProgress get_discovery_progress() const;
    void set_progress_callback(std::function<void(const DiscoveryProgress&)> callback);

    // Configuration
    const DiscoveryConfig& get_config() const;
    void set_config(const DiscoveryConfig& config);

    // Background discovery
    void start_background_discovery();
    void stop_background_discovery();
    bool is_background_discovery_enabled() const;

    // Event callbacks
    using PrinterDiscoveredCallback = std::function<void(const DiscoveredPrinter&)>;
    using PrinterLostCallback = std::function<void(const std::string&)>;
    using DiscoveryCompleteCallback = std::function<void(const std::vector<DiscoveredPrinter>&)>;

    void set_printer_discovered_callback(PrinterDiscoveredCallback callback);
    void set_printer_lost_callback(PrinterLostCallback callback);
    void set_discovery_complete_callback(DiscoveryCompleteCallback callback);

private:
    PrinterDiscoveryManager() = default;
    ~PrinterDiscoveryManager();

    // Configuration
    DiscoveryConfig config_;
    mutable std::mutex config_mutex_;

    // Discovery state
    std::atomic<bool> discovering_{false};
    std::atomic<bool> background_discovering_{false};
    DiscoveryMethod current_method_{DiscoveryMethod::AUTOMATIC_NETWORK};

    // Discovery results
    std::vector<DiscoveredPrinter> discovered_printers_;
    std::vector<DiscoveredPrinter> saved_printers_;
    mutable std::mutex printers_mutex_;

    // Progress tracking
    DiscoveryProgress progress_;
    mutable std::mutex progress_mutex_;

    // Event callbacks
    std::function<void(const DiscoveryProgress&)> progress_callback_;
    PrinterDiscoveredCallback printer_discovered_callback_;
    PrinterLostCallback printer_lost_callback_;
    DiscoveryCompleteCallback discovery_complete_callback_;

    // Background threads
    std::thread discovery_thread_;
    std::thread background_discovery_thread_;
    std::atomic<bool> running_{false};

    // Caching
    std::map<std::string, DiscoveredPrinter> printer_cache_;
    std::chrono::system_clock::time_point last_cache_update_;

    // Discovery engines
    std::unique_ptr<turbo_snail::discovery::IntelligentDiscovery> intelligent_discovery_;

    // Private methods
    void discovery_worker();
    void background_discovery_worker();

    // Discovery implementations
    std::vector<DiscoveredPrinter> perform_network_discovery();
    std::vector<DiscoveredPrinter> perform_usb_discovery();
    std::vector<DiscoveredPrinter> perform_cloud_discovery();
    std::vector<DiscoveredPrinter> perform_service_discovery();

    // Helper methods
    void update_progress(int step, const std::string& stage, const std::string& message);
    void emit_discovery_event(const DiscoveredPrinter& printer);
    void emit_lost_event(const std::string& printer_id);

    // Validation and testing
    bool validate_discovered_printer(const DiscoveredPrinter& printer) const;
    DiscoveredPrinter enhance_printer_info(const DiscoveredPrinter& printer) const;

    // Persistence
    void load_saved_printers();
    void save_saved_printers();
    void update_printer_cache();

    // Utility methods
    std::string generate_printer_id() const;
    bool is_printer_reachable(const DiscoveredPrinter& printer) const;
    std::map<std::string, bool> query_printer_capabilities(const DiscoveredPrinter& printer) const;
};

// Printer setup wizard
class PrinterSetupWizard {
public:
    struct SetupStep {
        int step_number;
        std::string title;
        std::string description;
        std::string icon;
        bool is_required = true;
        std::chrono::seconds estimated_time{0};
    };

    struct SetupResult {
        bool success = false;
        std::string printer_id;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        std::map<std::string, std::string> configuration;
    };

    static PrinterSetupWizard& instance();

    // Wizard management
    void start_wizard(const DiscoveredPrinter& printer);
    void cancel_wizard();
    bool is_wizard_active() const;

    // Wizard steps
    std::vector<SetupStep> get_setup_steps() const;
    bool execute_step(int step_number);
    SetupResult complete_setup();

    // Progress tracking
    int get_current_step() const;
    double get_progress() const;
    std::string get_current_status() const;

    // Configuration
    void set_auto_configure(bool auto_configure);
    void set_skip_optional_steps(bool skip_optional);

    // Event callbacks
    using StepCompletedCallback = std::function<void(int, bool)>;
    using SetupCompletedCallback = std::function<void(const SetupResult&)>;

    void set_step_completed_callback(StepCompletedCallback callback);
    void set_setup_completed_callback(SetupCompletedCallback callback);

private:
    PrinterSetupWizard() = default;

    // Wizard state
    bool wizard_active_ = false;
    DiscoveredPrinter current_printer_;
    int current_step_ = 0;
    bool auto_configure_ = true;
    bool skip_optional_ = false;

    // Setup steps
    std::vector<SetupStep> setup_steps_;
    SetupResult setup_result_;

    // Event callbacks
    StepCompletedCallback step_completed_callback_;
    SetupCompletedCallback setup_completed_callback_;

    // Step implementations
    bool execute_connection_test();
    bool execute_capability_detection();
    bool execute_profile_matching();
    bool execute_configuration_sync();
    bool execute_calibration_setup();
    bool execute_test_print();

    // Helper methods
    void initialize_setup_steps();
    bool validate_step_result(int step_number, bool success);
    void update_setup_result(bool success, const std::string& message);
};

} // namespace turbo_snail::printer::discovery