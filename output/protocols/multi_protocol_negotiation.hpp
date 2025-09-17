#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <variant>
#include <queue>
#include <functional>

namespace TurboSnail {

enum class ProtocolType {
    HTTP,
    HTTPS,
    MQTT,
    WEBSOCKET,
    COAP,
    BLE,
    USB,
    SERIAL,
    IPP,
    LPR,
    SNMP,
    FTP,
    SCP,
    CUSTOM
};

enum class NegotiationStrategy {
    PRIORITY_BASED,
    LATENCY_BASED,
    RELIABILITY_BASED,
    BANDWIDTH_BASED,
    ADAPTIVE,
    LOAD_BALANCING,
    FAILOVER
};

struct ProtocolCapability {
    std::string name;
    std::string version;
    std::map<std::string, std::string> features;
    std::map<std::string, double> performance_metrics;
    bool is_secure{false};
    bool is_reliable{false};
    bool supports_compression{false};
    bool supports_encryption{false};
    double bandwidth_requirement{0.0};
    double latency_requirement{0.0};
    double reliability_score{0.0};
};

struct ProtocolMetrics {
    double avg_latency_ms{0.0};
    double bandwidth_mbps{0.0};
    double packet_loss_rate{0.0};
    double connection_success_rate{0.0};
    double error_rate{0.0};
    std::chrono::system_clock::time_point last_updated;
    int active_connections{0};
    double cpu_usage{0.0};
    double memory_usage{0.0};
};

struct NegotiationResult {
    ProtocolType selected_protocol;
    std::string protocol_version;
    double confidence_score{0.0};
    std::string reasoning;
    std::vector<ProtocolType> considered_protocols;
    std::map<ProtocolType, double> scores;
    std::chrono::milliseconds negotiation_time{0};
    bool success{false};
    std::string error_message;
};

struct ProtocolConnection {
    ProtocolType protocol_type;
    std::string connection_id;
    std::string endpoint_address;
    int port;
    bool is_active{false};
    std::chrono::system_clock::time_point established_at;
    ProtocolMetrics current_metrics;
    std::map<std::string, std::string> connection_params;
};

class ProtocolNegotiator {
public:
    ProtocolNegotiator();
    ~ProtocolNegotiator();

    bool initialize();
    bool start_negotiation_service();
    bool stop_negotiation_service();

    void register_protocol(ProtocolType type, const ProtocolCapability& capability);
    void unregister_protocol(ProtocolType type);

    NegotiationResult negotiate_protocol(const std::string& device_id,
                                        const std::map<std::string, std::string>& requirements = {});

    std::vector<ProtocolType> get_available_protocols() const;
    std::vector<ProtocolType> get_supported_protocols(const std::string& device_id) const;

    ProtocolMetrics get_protocol_metrics(ProtocolType type) const;
    void update_protocol_metrics(ProtocolType type, const ProtocolMetrics& metrics);

    std::vector<ProtocolConnection> get_active_connections() const;
    ProtocolConnection establish_connection(const std::string& device_id, ProtocolType protocol);
    bool close_connection(const std::string& connection_id);

    void set_negotiation_strategy(NegotiationStrategy strategy);
    void set_protocol_priority(const std::map<ProtocolType, int>& priorities);

    void enable_adaptive_negotiation(bool enable);
    void enable_load_balancing(bool enable);
    void enable_failover(bool enable);

    std::string generate_negotiation_report() const;
    std::map<std::string, std::string> get_protocol_recommendations(const std::string& device_id);

    void start_performance_monitoring();
    void stop_performance_monitoring();

    std::vector<NegotiationResult> get_negotiation_history(const std::string& device_id = "");
    void clear_negotiation_history();

private:
    struct ProtocolInfo {
        ProtocolCapability capability;
        ProtocolMetrics metrics;
        bool is_available{true};
        std::chrono::system_clock::time_point last_health_check;
        double performance_score{0.0};
        double reliability_score{0.0};
    };

    struct DeviceProfile {
        std::string device_id;
        std::vector<ProtocolType> supported_protocols;
        std::map<ProtocolType, ProtocolMetrics> protocol_performance;
        std::map<std::string, std::string> device_requirements;
        std::chrono::system_clock::time_point last_updated;
    };

    struct NegotiationContext {
        std::string device_id;
        std::map<std::string, std::string> requirements;
        std::vector<ProtocolType> candidate_protocols;
        std::chrono::system_clock::time_point start_time;
        NegotiationStrategy strategy;
    };

    mutable std::shared_mutex negotiation_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread negotiation_thread_;
    std::thread monitoring_thread_;

    std::unordered_map<ProtocolType, ProtocolInfo> protocols_;
    std::unordered_map<std::string, DeviceProfile> device_profiles_;
    std::unordered_map<std::string, ProtocolConnection> active_connections_;
    std::vector<NegotiationResult> negotiation_history_;

    NegotiationStrategy current_strategy_{NegotiationStrategy::ADAPTIVE};
    std::map<ProtocolType, int> protocol_priorities_;
    std::map<ProtocolType, double> protocol_weights_;

    // Performance optimization: Pre-sorted protocols by priority
    std::vector<ProtocolType> sorted_protocols_by_priority_;
    bool priorities_need_update_{true};

    bool adaptive_negotiation_enabled_{true};
    bool load_balancing_enabled_{true};
    bool failover_enabled_{true};

    std::chrono::seconds monitoring_interval_{30};
    std::chrono::seconds negotiation_timeout_{10};
    std::chrono::minutes history_retention_{1440}; // 24 hours

    void negotiation_worker();
    void monitoring_worker();

    NegotiationResult negotiate_priority_based(const NegotiationContext& context);
    NegotiationResult negotiate_latency_based(const NegotiationContext& context);
    NegotiationResult negotiate_reliability_based(const NegotiationContext& context);
    NegotiationResult negotiate_bandwidth_based(const NegotiationContext& context);
    NegotiationResult negotiate_adaptive(const NegotiationContext& context);
    NegotiationResult negotiate_load_balancing(const NegotiationContext& context);
    NegotiationResult negotiate_failover(const NegotiationContext& context);

    std::vector<ProtocolType> filter_protocols_by_requirements(const std::vector<ProtocolType>& protocols,
                                                              const std::map<std::string, std::string>& requirements);

    double calculate_protocol_score(ProtocolType type, const NegotiationContext& context);
    void update_protocol_performance_scores();
    void adapt_negotiation_strategy();

    // Performance optimization: Update sorted priorities
    void update_sorted_priorities();

    bool is_protocol_suitable(ProtocolType type, const std::map<std::string, std::string>& requirements);
    bool test_protocol_availability(ProtocolType type, const std::string& device_id);

    void update_device_profile(const std::string& device_id, ProtocolType protocol, const ProtocolMetrics& metrics);
    void load_device_profiles();
    void save_device_profiles();

    void cleanup_old_connections();
    void cleanup_old_history();

    std::string generate_negotiation_reasoning(const NegotiationResult& result);
    std::map<ProtocolType, double> calculate_protocol_scores(const NegotiationContext& context);

    void perform_protocol_health_check();
    void update_negotiation_weights();

    std::vector<ProtocolType> rank_protocols_by_score(const std::map<ProtocolType, double>& scores);
    std::vector<ProtocolType> get_fallback_protocols(ProtocolType primary_protocol);

    void establish_connection_internal(const std::string& device_id, ProtocolType protocol);
    void monitor_connection_health(const std::string& connection_id);

    bool should_switch_protocol(const std::string& device_id, const ProtocolMetrics& current_metrics);
    ProtocolType select_alternative_protocol(const std::string& device_id, ProtocolType current_protocol);

    void log_negotiation_event(const std::string& event, const std::map<std::string, std::string>& details);
    void analyze_negotiation_patterns();
};

}