#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <future>
#include <functional>

#include <boost/asio.hpp>
#include <boost/asio/ip/network_v4.hpp>
#include <nlohmann/json.hpp>

namespace turbo_snail::discovery {

// Network segment representation
struct NetworkSegment {
    boost::asio::ip::network_v4 network;
    std::string description;
    bool is_trusted = false;
    std::chrono::system_clock::time_point last_scanned;
    int device_count = 0;
    double scan_priority = 1.0;

    std::string to_string() const {
        return network.to_string() + " (" + description + ")";
    }
};

// Device fingerprint for printer identification
struct DeviceFingerprint {
    std::string mac_address;
    std::string hostname;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;
    std::vector<std::string> open_ports;
    std::map<std::string, std::string> http_headers;
    std::map<std::string, std::string> mdns_records;
    std::map<std::string, std::string> upnp_info;
    std::vector<std::string> ssdp_services;
    double confidence_score = 0.0;
    std::chrono::system_clock::time_point last_seen;
};

// Printer detection result
struct PrinterDiscovery {
    std::string id;
    std::string ip_address;
    std::string mac_address;
    std::string manufacturer;
    std::string model;
    std::string name;
    std::string firmware_version;
    std::vector<int> ports;
    std::map<std::string, std::string> capabilities;
    std::map<std::string, std::string> services;
    DeviceFingerprint fingerprint;
    std::chrono::system_clock::time_point discovered_at;
    bool is_reachable = true;
    double confidence_score = 0.0;
};

// Network topology information
struct NetworkTopology {
    std::vector<NetworkSegment> segments;
    std::map<std::string, std::vector<std::string>> device_locations; // ip -> segment
    std::map<std::string, std::set<std::string>> network_paths;      // device -> connected devices
    std::map<std::string, int> network_hops;                        // device -> hop count
    std::map<std::string, double> network_latencies;               // device -> latency in ms
    std::chrono::system_clock::time_point last_analysis;
};

// Discovery metrics
struct DiscoveryMetrics {
    std::atomic<uint64_t> total_discoveries{0};
    std::atomic<uint64_t> successful_discoveries{0};
    std::atomic<uint64_t> failed_discoveries{0};
    std::atomic<uint64_t> networks_scanned{0};
    std::atomic<uint64_t> devices_fingerprinted{0};
    std::atomic<uint64_t> printers_found{0};

    std::chrono::milliseconds average_scan_time{0};
    std::chrono::milliseconds average_fingerprint_time{0};
    double success_rate = 0.0;
    std::chrono::system_clock::time_point last_discovery;
};

// Discovery configuration
struct DiscoveryConfig {
    // Scanning configuration
    std::chrono::seconds scan_interval{300};              // 5 minutes
    std::chrono::milliseconds timeout{1000};             // 1 second per device
    int max_concurrent_scans = 10;                       // Parallel scan limit
    bool enable_incremental_scan = true;                 // Only scan new segments
    bool enable_adaptive_timing = true;                  // Adjust timing based on network size

    // Network analysis
    bool enable_topology_analysis = true;                 // Analyze network topology
    bool enable_latency_measurement = true;              // Measure network latencies
    bool enable_bandwidth_estimation = false;            // Estimate bandwidth (can be intrusive)
    bool enable_port_scanning = true;                     // Scan for open ports

    // Service discovery
    bool enable_mdns_discovery = true;                   // mDNS/Bonjour discovery
    bool enable_upnp_discovery = true;                   // UPnP device discovery
    bool enable_ssdp_discovery = true;                   // SSDP discovery
    bool enable_wsd_discovery = false;                   // Web Services Discovery

    // Fingerprinting
    bool enable_deep_fingerprinting = true;               // Deep device analysis
    int max_fingerprint_threads = 5;                     // Concurrent fingerprinting
    std::chrono::seconds fingerprint_timeout{10};        // Fingerprint timeout

    // Performance optimization
    bool enable_caching = true;                          // Cache discovery results
    std::chrono::seconds cache_ttl{600};                // Cache TTL (10 minutes)
    bool enable_preferential_scanning = true;           // Prioritize likely segments

    // Security
    bool enable_security_checks = true;                  // Check for rogue devices
    std::vector<std::string> trusted_macs;              // Trusted MAC addresses
    std::vector<std::string> trusted_segments;          // Trusted network segments
};

// Service discovery protocols
class ServiceDiscovery {
public:
    struct ServiceInfo {
        std::string service_type;
        std::string service_name;
        std::string hostname;
        std::string ip_address;
        int port;
        std::map<std::string, std::string> properties;
        std::chrono::system_clock::time_point last_seen;
        int ttl = 300;
    };

    static ServiceDiscovery& instance();

    // mDNS/Bonjour discovery
    std::vector<ServiceInfo> discover_mdns_services(const std::string& service_type = "_ipp._tcp");
    bool listen_for_mdns_services(std::function<void(const ServiceInfo&)> callback);

    // UPnP discovery
    std::vector<ServiceInfo> discover_upnp_devices();
    std::map<std::string, std::string> get_upnp_device_description(const std::string& location_url);

    // SSDP discovery
    std::vector<ServiceInfo> discover_ssdp_services(const std::string& search_target = "upnp:rootdevice");
    bool listen_for_ssdp_notifications(std::function<void(const ServiceInfo&)> callback);

    // Web Services Discovery
    std::vector<ServiceInfo> discover_wsd_services();

    // Configuration
    void set_discovery_interfaces(const std::vector<std::string>& interfaces);
    void enable_protocol(const std::string& protocol, bool enable);

private:
    ServiceDiscovery() = default;

    std::vector<std::string> discovery_interfaces_;
    std::map<std::string, bool> enabled_protocols_;

    // Service discovery workers
    std::thread mdns_listener_;
    std::thread ssdp_listener_;
    std::atomic<bool> running_{false};

    void mdns_listener_worker();
    void ssdp_listener_worker();
};

// Intelligent network analyzer
class NetworkAnalyzer {
public:
    static NetworkAnalyzer& instance();

    // Network analysis
    NetworkTopology analyze_network_topology();
    std::vector<NetworkSegment> discover_network_segments();
    std::map<std::string, double> measure_network_latencies(const std::vector<std::string>& targets);
    std::map<std::string, int> trace_network_hops(const std::string& target);

    // Network health assessment
    struct NetworkHealth {
        double packet_loss_rate = 0.0;
        double average_latency = 0.0;
        double bandwidth_utilization = 0.0;
        int congestion_level = 0;  // 0-5 scale
        bool is_healthy = true;
        std::vector<std::string> issues;
    };

    NetworkHealth assess_network_health(const std::string& network_segment);
    std::map<std::string, NetworkHealth> assess_all_segments();

    // Network optimization
    std::vector<NetworkSegment> prioritize_scan_segments();
    std::chrono::milliseconds calculate_optimal_timeout(const NetworkSegment& segment);
    double estimate_scan_completion_time(const std::vector<NetworkSegment>& segments);

    // Configuration
    void set_network_interfaces(const std::vector<std::string>& interfaces);
    void enable_bandwidth_estimation(bool enable);

private:
    NetworkAnalyzer() = default;

    std::vector<std::string> network_interfaces_;
    bool bandwidth_estimation_enabled_ = false;

    // Analysis workers
    std::thread topology_analysis_thread_;
    std::thread health_monitoring_thread_;
    std::atomic<bool> running_{false};

    void topology_analysis_worker();
    void health_monitoring_worker();
};

// Device fingerprinting engine
class DeviceFingerprinter {
public:
    static DeviceFingerprinter& instance();

    // Device fingerprinting
    DeviceFingerprint fingerprint_device(const std::string& ip_address);
    bool is_printer(const DeviceFingerprint& fingerprint);
    std::string identify_printer_manufacturer(const DeviceFingerprint& fingerprint);
    std::string identify_printer_model(const DeviceFingerprint& fingerprint);

    // Fingerprint validation
    double calculate_confidence_score(const DeviceFingerprint& fingerprint);
    bool validate_fingerprint(const DeviceFingerprint& fingerprint);
    DeviceFingerprint merge_fingerprints(const DeviceFingerprint& f1, const DeviceFingerprint& f2);

    // Printer-specific detection
    std::map<std::string, std::string> detect_printer_capabilities(const DeviceFingerprint& fingerprint);
    std::vector<std::string> detect_supported_protocols(const DeviceFingerprint& fingerprint);
    bool is_bambu_printer(const DeviceFingerprint& fingerprint);
    bool is_prusa_printer(const DeviceFingerprint& fingerprint);
    bool is_creality_printer(const DeviceFingerprint& fingerprint);

    // Fingerprint database
    void load_fingerprint_database(const std::string& database_path);
    void save_fingerprint_database(const std::string& database_path);
    void add_fingerprint_template(const std::string& manufacturer, const std::string& model, const DeviceFingerprint& template_fp);

private:
    DeviceFingerprinter() = default;

    // Fingerprint templates for known printers
    std::map<std::pair<std::string, std::string>, DeviceFingerprint> fingerprint_templates_;
    std::mutex templates_mutex_;

    // HTTP fingerprinting
    DeviceFingerprint http_fingerprint(const std::string& ip_address);
    DeviceFingerprint https_fingerprint(const std::string& ip_address);

    // Port-based fingerprinting
    DeviceFingerprint port_fingerprint(const std::string& ip_address);
    std::vector<int> scan_ports(const std::string& ip_address, const std::vector<int>& ports);

    // Service discovery fingerprinting
    DeviceFingerprint mdns_fingerprint(const std::string& ip_address);
    DeviceFingerprint upnp_fingerprint(const std::string& ip_address);
    DeviceFingerprint ssdp_fingerprint(const std::string& ip_address);

    // MAC address analysis
    std::string get_manufacturer_from_mac(const std::string& mac_address);
};

// Intelligent printer discovery system
class IntelligentDiscovery {
public:
    static IntelligentDiscovery& instance();

    // Discovery management
    void initialize(const DiscoveryConfig& config = DiscoveryConfig{});
    void shutdown();
    void reconfigure(const DiscoveryConfig& config);

    // Discovery operations
    std::vector<PrinterDiscovery> discover_printers(const std::vector<std::string>& networks = {});
    std::vector<PrinterDiscovery> discover_printers_async(const std::vector<std::string>& networks = {});
    std::future<std::vector<PrinterDiscovery>> discover_printers_future(const std::vector<std::string>& networks = {});

    // Continuous discovery
    void start_continuous_discovery();
    void stop_continuous_discovery();
    bool is_discovering() const;

    // Discovery results
    std::vector<PrinterDiscovery> get_discovered_printers() const;
    std::vector<PrinterDiscovery> get_printers_by_manufacturer(const std::string& manufacturer) const;
    std::vector<PrinterDiscovery> get_printers_by_model(const std::string& model) const;
    PrinterDiscovery get_printer_by_id(const std::string& id) const;

    // Network information
    NetworkTopology get_network_topology() const;
    std::vector<NetworkSegment> get_network_segments() const;
    std::map<std::string, NetworkHealth> get_network_health() const;

    // Event handling
    using DiscoveryCallback = std::function<void(const PrinterDiscovery&)>;
    using NetworkHealthCallback = std::function<void(const std::string&, const NetworkHealth&)>;

    void set_discovery_callback(DiscoveryCallback callback);
    void set_network_health_callback(NetworkHealthCallback callback);

    // Metrics and monitoring
    DiscoveryMetrics get_metrics() const;
    void reset_metrics();

    // Configuration
    const DiscoveryConfig& get_config() const;
    void set_config(const DiscoveryConfig& config);

    // Cache management
    void clear_cache();
    void update_cache(const PrinterDiscovery& discovery);
    std::vector<PrinterDiscovery> get_cached_printers() const;

private:
    IntelligentDiscovery() = default;
    ~IntelligentDiscovery();

    DiscoveryConfig config_;
    DiscoveryMetrics metrics_;
    std::atomic<bool> running_{false};

    // Discovery state
    std::vector<PrinterDiscovery> discovered_printers_;
    std::map<std::string, PrinterDiscovery> printer_cache_;
    NetworkTopology network_topology_;
    std::map<std::string, NetworkHealth> network_health_;

    // Event callbacks
    DiscoveryCallback discovery_callback_;
    NetworkHealthCallback network_health_callback_;

    // Background threads
    std::thread continuous_discovery_thread_;
    std::thread topology_analysis_thread_;
    std::thread health_monitoring_thread_;

    // Synchronization
    mutable std::mutex discovery_mutex_;
    mutable std::mutex cache_mutex_;
    mutable std::mutex topology_mutex_;
    mutable std::mutex metrics_mutex_;

    // Discovery workers
    std::vector<std::thread> discovery_workers_;
    std::queue<std::string> discovery_queue_;
    std::condition_variable queue_condition_;

    // Private methods
    void continuous_discovery_worker();
    void topology_analysis_worker();
    void health_monitoring_worker();
    void discovery_worker();

    // Core discovery algorithms
    std::vector<PrinterDiscovery> scan_network_segment(const NetworkSegment& segment);
    std::vector<PrinterDiscovery> fingerprint_network_devices(const std::vector<std::string>& ips);
    std::vector<PrinterDiscovery> analyze_service_discoveries();

    // Network analysis
    void update_network_topology();
    void update_network_health();
    std::vector<NetworkSegment> prioritize_scan_targets();

    // Caching and persistence
    void load_cached_discoveries();
    void save_cached_discoveries();
    void cleanup_expired_cache_entries();

    // Helper methods
    bool should_scan_device(const std::string& ip);
    bool is_printer_discovery(const DeviceFingerprint& fingerprint);
    PrinterDiscovery create_printer_discovery(const DeviceFingerprint& fingerprint, const std::string& ip);
    void emit_discovery_event(const PrinterDiscovery& discovery);
};

// Adaptive discovery timing controller
class AdaptiveTimingController {
public:
    struct TimingProfile {
        std::chrono::milliseconds base_timeout{1000};
        std::chrono::milliseconds max_timeout{5000};
        double backoff_multiplier = 2.0;
        double success_threshold = 0.8;
        double failure_threshold = 0.3;
        int consecutive_failures = 0;
        int consecutive_successes = 0;
        std::chrono::milliseconds current_timeout{1000};
    };

    static AdaptiveTimingController& instance();

    // Timing control
    std::chrono::milliseconds get_timeout(const std::string& device_ip);
    void record_success(const std::string& device_ip, std::chrono::milliseconds latency);
    void record_failure(const std::string& device_ip);
    void reset_timing(const std::string& device_ip);

    // Network-wide timing
    std::chrono::milliseconds get_network_timeout();
    void update_network_performance(double success_rate, double average_latency);

    // Configuration
    void set_default_timing(const TimingProfile& profile);
    void enable_adaptive_timing(bool enable);

private:
    AdaptiveTimingController() = default;

    TimingProfile default_profile_;
    std::map<std::string, TimingProfile> device_profiles_;
    std::mutex profiles_mutex_;

    bool adaptive_enabled_ = true;
    double network_success_rate_ = 0.8;
    double network_average_latency_ = 1000.0;

    void adjust_timeout(TimingProfile& profile);
    std::chrono::milliseconds calculate_adaptive_timeout(const TimingProfile& profile);
};

// Discovery scheduler for optimization
class DiscoveryScheduler {
public:
    struct ScheduledTask {
        std::string id;
        std::string target;
        std::chrono::system_clock::time_point scheduled_time;
        std::function<void()> task;
        int priority = 0;
        bool recurring = false;
        std::chrono::seconds interval;
    };

    static DiscoveryScheduler& instance();

    // Task scheduling
    std::string schedule_task(const ScheduledTask& task);
    void cancel_task(const std::string& task_id);
    void execute_task_now(const std::string& task_id);

    // Scheduler management
    void start_scheduler();
    void stop_scheduler();
    bool is_running() const;

    // Task queries
    std::vector<ScheduledTask> get_scheduled_tasks() const;
    std::vector<ScheduledTask> get_pending_tasks() const;

private:
    DiscoveryScheduler() = default;
    ~DiscoveryScheduler();

    std::map<std::string, ScheduledTask> scheduled_tasks_;
    std::thread scheduler_thread_;
    std::atomic<bool> running_{false};
    mutable std::mutex tasks_mutex_;

    void scheduler_worker();
    void execute_task(const ScheduledTask& task);
    void schedule_next_run(ScheduledTask& task);
};

} // namespace turbo_snail::discovery