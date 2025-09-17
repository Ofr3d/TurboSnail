#include "multi_protocol_negotiation.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <sstream>
#include <random>
#include <thread>

namespace TurboSnail {

ProtocolNegotiator::ProtocolNegotiator() = default;
ProtocolNegotiator::~ProtocolNegotiator() {
    stop_negotiation_service();
}

bool ProtocolNegotiator::initialize() {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    // Register default protocols
    register_protocol(ProtocolType::HTTP, ProtocolCapability{
        "HTTP", "1.1",
        {{"GET", "POST", "PUT", "DELETE"}},
        {{"latency_ms", 50.0}, {"bandwidth_mbps", 100.0}, {"reliability", 0.95}},
        false, true, true, false, 1.0, 50.0, 0.95
    });

    register_protocol(ProtocolType::HTTPS, ProtocolCapability{
        "HTTPS", "1.1",
        {{"GET", "POST", "PUT", "DELETE"}},
        {{"latency_ms", 60.0}, {"bandwidth_mbps", 95.0}, {"reliability", 0.98}},
        true, true, true, true, 1.5, 60.0, 0.98
    });

    register_protocol(ProtocolType::MQTT, ProtocolCapability{
        "MQTT", "3.1.1",
        {{"publish", "subscribe", "qos"}},
        {{"latency_ms", 20.0}, {"bandwidth_mbps", 10.0}, {"reliability", 0.99}},
        true, true, true, true, 0.5, 20.0, 0.99
    });

    register_protocol(ProtocolType::WEBSOCKET, ProtocolCapability{
        "WebSocket", "13",
        {{"full_duplex", "low_latency"}},
        {{"latency_ms", 30.0}, {"bandwidth_mbps", 50.0}, {"reliability", 0.97}},
        false, true, true, true, 0.8, 30.0, 0.97
    });

    // Set default priorities
    protocol_priorities_ = {
        {ProtocolType::HTTPS, 1},
        {ProtocolType::HTTP, 2},
        {ProtocolType::MQTT, 3},
        {ProtocolType::WEBSOCKET, 4}
    };

    // Performance optimization: Initialize sorted priorities
    update_sorted_priorities();

    load_device_profiles();
    return true;
}

bool ProtocolNegotiator::start_negotiation_service() {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    if (is_running_) {
        return true;
    }

    is_running_ = true;
    negotiation_thread_ = std::thread(&ProtocolNegotiator::negotiation_worker, this);
    monitoring_thread_ = std::thread(&ProtocolNegotiator::monitoring_worker, this);

    return true;
}

bool ProtocolNegotiator::stop_negotiation_service() {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (negotiation_thread_.joinable()) {
        negotiation_thread_.join();
    }
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }

    save_device_profiles();
    return true;
}

void ProtocolNegotiator::register_protocol(ProtocolType type, const ProtocolCapability& capability) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    ProtocolInfo info;
    info.capability = capability;
    info.is_available = true;
    info.last_health_check = std::chrono::system_clock::now();

    protocols_[type] = info;
}

void ProtocolNegotiator::unregister_protocol(ProtocolType type) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    protocols_.erase(type);
}

NegotiationResult ProtocolNegotiator::negotiate_protocol(
    const std::string& device_id,
    const std::map<std::string, std::string>& requirements) {

    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    NegotiationContext context;
    context.device_id = device_id;
    context.requirements = requirements;
    context.start_time = std::chrono::system_clock::now();
    context.strategy = current_strategy_;

    // Get available protocols for this device
    context.candidate_protocols = filter_protocols_by_requirements(get_available_protocols(), requirements);

    if (context.candidate_protocols.empty()) {
        NegotiationResult result;
        result.success = false;
        result.error_message = "No suitable protocols available for device";
        result.negotiation_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now() - context.start_time);
        return result;
    }

    // Perform negotiation based on strategy
    NegotiationResult result;
    switch (context.strategy) {
        case NegotiationStrategy::PRIORITY_BASED:
            result = negotiate_priority_based(context);
            break;
        case NegotiationStrategy::LATENCY_BASED:
            result = negotiate_latency_based(context);
            break;
        case NegotiationStrategy::RELIABILITY_BASED:
            result = negotiate_reliability_based(context);
            break;
        case NegotiationStrategy::BANDWIDTH_BASED:
            result = negotiate_bandwidth_based(context);
            break;
        case NegotiationStrategy::ADAPTIVE:
            result = negotiate_adaptive(context);
            break;
        case NegotiationStrategy::LOAD_BALANCING:
            result = negotiate_load_balancing(context);
            break;
        case NegotiationStrategy::FAILOVER:
            result = negotiate_failover(context);
            break;
    }

    result.considered_protocols = context.candidate_protocols;
    result.negotiation_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now() - context.start_time);

    // Store negotiation result in history
    negotiation_history_.push_back(result);

    // Update device profile
    if (result.success) {
        update_device_profile(device_id, result.selected_protocol, protocols_[result.selected_protocol].metrics);
    }

    return result;
}

std::vector<ProtocolType> ProtocolNegotiator::get_available_protocols() const {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    std::vector<ProtocolType> available;
    for (const auto& [type, info] : protocols_) {
        if (info.is_available) {
            available.push_back(type);
        }
    }

    return available;
}

std::vector<ProtocolType> ProtocolNegotiator::get_supported_protocols(const std::string& device_id) const {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    auto it = device_profiles_.find(device_id);
    if (it == device_profiles_.end()) {
        return {};
    }

    return it->second.supported_protocols;
}

ProtocolMetrics ProtocolNegotiator::get_protocol_metrics(ProtocolType type) const {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    auto it = protocols_.find(type);
    if (it == protocols_.end()) {
        return ProtocolMetrics{};
    }

    return it->second.metrics;
}

void ProtocolNegotiator::update_protocol_metrics(ProtocolType type, const ProtocolMetrics& metrics) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    auto it = protocols_.find(type);
    if (it != protocols_.end()) {
        it->second.metrics = metrics;
        it->second.last_health_check = std::chrono::system_clock::now();
    }
}

std::vector<ProtocolConnection> ProtocolNegotiator::get_active_connections() const {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    std::vector<ProtocolConnection> connections;
    for (const auto& [id, connection] : active_connections_) {
        if (connection.is_active) {
            connections.push_back(connection);
        }
    }

    return connections;
}

ProtocolConnection ProtocolNegotiator::establish_connection(const std::string& device_id, ProtocolType protocol) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    std::string connection_id = device_id + "_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());

    ProtocolConnection connection;
    connection.connection_id = connection_id;
    connection.protocol_type = protocol;
    connection.device_id = device_id;
    connection.established_at = std::chrono::system_clock::now();
    connection.is_active = true;

    // Set endpoint based on protocol
    switch (protocol) {
        case ProtocolType::HTTP:
            connection.endpoint_address = "http://" + device_id;
            connection.port = 80;
            break;
        case ProtocolType::HTTPS:
            connection.endpoint_address = "https://" + device_id;
            connection.port = 443;
            break;
        case ProtocolType::MQTT:
            connection.endpoint_address = "mqtt://" + device_id;
            connection.port = 1883;
            break;
        case ProtocolType::WEBSOCKET:
            connection.endpoint_address = "ws://" + device_id;
            connection.port = 80;
            break;
        default:
            connection.endpoint_address = device_id;
            connection.port = 0;
            break;
    }

    active_connections_[connection_id] = connection;
    return connection;
}

bool ProtocolNegotiator::close_connection(const std::string& connection_id) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    auto it = active_connections_.find(connection_id);
    if (it != active_connections_.end()) {
        it->second.is_active = false;
        return true;
    }

    return false;
}

void ProtocolNegotiator::set_negotiation_strategy(NegotiationStrategy strategy) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    current_strategy_ = strategy;
}

void ProtocolNegotiator::set_protocol_priority(const std::map<ProtocolType, int>& priorities) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    protocol_priorities_ = priorities;
    priorities_need_update_ = true;
}

void ProtocolNegotiator::enable_adaptive_negotiation(bool enable) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    adaptive_negotiation_enabled_ = enable;
}

void ProtocolNegotiator::enable_load_balancing(bool enable) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    load_balancing_enabled_ = enable;
}

void ProtocolNegotiator::enable_failover(bool enable) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    failover_enabled_ = enable;
}

std::string ProtocolNegotiator::generate_negotiation_report() const {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    std::stringstream report;
    report << "Protocol Negotiation Report\n";
    report << "===========================\n\n";

    report << "Current Strategy: " << static_cast<int>(current_strategy_) << "\n";
    report << "Available Protocols: " << protocols_.size() << "\n";
    report << "Active Connections: " << active_connections_.size() << "\n";
    report << "Negotiation History Size: " << negotiation_history_.size() << "\n\n";

    report << "Protocol Status:\n";
    for (const auto& [type, info] : protocols_) {
        report << "  " << static_cast<int>(type) << ": "
               << (info.is_available ? "Available" : "Unavailable")
               << " (Latency: " << info.metrics.avg_latency_ms << "ms, "
               << "Bandwidth: " << info.metrics.bandwidth_mbps << "Mbps)\n";
    }

    return report.str();
}

std::map<std::string, std::string> ProtocolNegotiator::get_protocol_recommendations(const std::string& device_id) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    std::map<std::string, std::string> recommendations;

    // Analyze recent negotiation history for this device
    std::vector<NegotiationResult> device_history;
    for (const auto& result : negotiation_history_) {
        // This would need device_id in NegotiationResult
        // For now, use general recommendations
    }

    // General recommendations based on protocol performance
    for (const auto& [type, info] : protocols_) {
        if (info.metrics.avg_latency_ms > 100) {
            recommendations[std::to_string(static_cast<int>(type))] = "High latency detected, consider alternative protocols";
        }
        if (info.metrics.error_rate > 0.05) {
            recommendations[std::to_string(static_cast<int>(type))] = "High error rate detected, investigate connection issues";
        }
    }

    return recommendations;
}

void ProtocolNegotiator::start_performance_monitoring() {
    // Performance monitoring is handled by the monitoring worker
}

void ProtocolNegotiator::stop_performance_monitoring() {
    // Monitoring is stopped with the negotiation service
}

std::vector<NegotiationResult> ProtocolNegotiator::get_negotiation_history(const std::string& device_id) {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);

    if (device_id.empty()) {
        return negotiation_history_;
    }

    // Filter history by device_id (this would need device_id in NegotiationResult)
    return negotiation_history_;
}

void ProtocolNegotiator::clear_negotiation_history() {
    std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
    negotiation_history_.clear();
}

void ProtocolNegotiator::negotiation_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
            adapt_negotiation_strategy();
            update_protocol_performance_scores();
            cleanup_old_connections();
            cleanup_old_history();
        }

        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
}

void ProtocolNegotiator::monitoring_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(negotiation_mutex_);
            perform_protocol_health_check();
            update_negotiation_weights();
            monitor_active_connections();
        }

        std::this_thread::sleep_for(monitoring_interval_);
    }
}

NegotiationResult ProtocolNegotiator::negotiate_priority_based(const NegotiationContext& context) {
    NegotiationResult result;

    // Performance optimization: Use pre-sorted protocols when available
    if (priorities_need_update_) {
        update_sorted_priorities();
    }

    // Find first available protocol from pre-sorted list
    for (ProtocolType protocol : sorted_protocols_by_priority_) {
        if (std::find(context.candidate_protocols.begin(), context.candidate_protocols.end(), protocol) !=
            context.candidate_protocols.end()) {
            result.selected_protocol = protocol;
            result.success = true;
            result.confidence_score = 0.8;
            result.reasoning = "Selected based on priority configuration";
            break;
        }
    }

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_latency_based(const NegotiationContext& context) {
    NegotiationResult result;

    ProtocolType best_protocol = ProtocolType::HTTP; // Default
    double best_latency = std::numeric_limits<double>::max();

    for (ProtocolType protocol : context.candidate_protocols) {
        auto it = protocols_.find(protocol);
        if (it != protocols_.end()) {
            double latency = it->second.metrics.avg_latency_ms;
            if (latency < best_latency) {
                best_latency = latency;
                best_protocol = protocol;
            }
        }
    }

    result.selected_protocol = best_protocol;
    result.success = true;
    result.confidence_score = 0.9;
    result.reasoning = "Selected protocol with lowest latency (" + std::to_string(best_latency) + "ms)";

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_reliability_based(const NegotiationContext& context) {
    NegotiationResult result;

    ProtocolType best_protocol = ProtocolType::HTTP; // Default
    double best_reliability = 0.0;

    for (ProtocolType protocol : context.candidate_protocols) {
        auto it = protocols_.find(protocol);
        if (it != protocols_.end()) {
            double reliability = it->second.metrics.connection_success_rate;
            if (reliability > best_reliability) {
                best_reliability = reliability;
                best_protocol = protocol;
            }
        }
    }

    result.selected_protocol = best_protocol;
    result.success = true;
    result.confidence_score = 0.85;
    result.reasoning = "Selected protocol with highest reliability (" + std::to_string(best_reliability * 100) + "%)";

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_bandwidth_based(const NegotiationContext& context) {
    NegotiationResult result;

    ProtocolType best_protocol = ProtocolType::HTTP; // Default
    double best_bandwidth = 0.0;

    for (ProtocolType protocol : context.candidate_protocols) {
        auto it = protocols_.find(protocol);
        if (it != protocols_.end()) {
            double bandwidth = it->second.metrics.bandwidth_mbps;
            if (bandwidth > best_bandwidth) {
                best_bandwidth = bandwidth;
                best_protocol = protocol;
            }
        }
    }

    result.selected_protocol = best_protocol;
    result.success = true;
    result.confidence_score = 0.8;
    result.reasoning = "Selected protocol with highest bandwidth (" + std::to_string(best_bandwidth) + "Mbps)";

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_adaptive(const NegotiationContext& context) {
    NegotiationResult result;

    // Calculate scores for each protocol
    std::map<ProtocolType, double> scores = calculate_protocol_scores(context);

    if (!scores.empty()) {
        auto best_it = std::max_element(scores.begin(), scores.end(),
                                      [](const auto& a, const auto& b) {
                                          return a.second < b.second;
                                      });

        result.selected_protocol = best_it->first;
        result.scores = scores;
        result.success = true;
        result.confidence_score = best_it->second;
        result.reasoning = "Selected based on adaptive scoring algorithm";
    }

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_load_balancing(const NegotiationContext& context) {
    NegotiationResult result;

    // Count active connections per protocol
    std::map<ProtocolType, int> connection_counts;
    for (const auto& [id, connection] : active_connections_) {
        if (connection.is_active) {
            connection_counts[connection.protocol_type]++;
        }
    }

    // Select protocol with fewest active connections
    ProtocolType best_protocol = ProtocolType::HTTP; // Default
    int min_connections = std::numeric_limits<int>::max();

    for (ProtocolType protocol : context.candidate_protocols) {
        int count = connection_counts[protocol];
        if (count < min_connections) {
            min_connections = count;
            best_protocol = protocol;
        }
    }

    result.selected_protocol = best_protocol;
    result.success = true;
    result.confidence_score = 0.7;
    result.reasoning = "Selected protocol with load balancing (" + std::to_string(min_connections) + " active connections)";

    return result;
}

NegotiationResult ProtocolNegotiator::negotiate_failover(const NegotiationContext& context) {
    NegotiationResult result;

    // Start with preferred protocols and fall back to alternatives
    std::vector<ProtocolType> preferred_protocols = {
        ProtocolType::HTTPS, ProtocolType::HTTP, ProtocolType::MQTT, ProtocolType::WEBSOCKET
    };

    for (ProtocolType protocol : preferred_protocols) {
        if (std::find(context.candidate_protocols.begin(), context.candidate_protocols.end(), protocol) !=
            context.candidate_protocols.end()) {

            auto it = protocols_.find(protocol);
            if (it != protocols_.end() && it->second.is_available) {
                result.selected_protocol = protocol;
                result.success = true;
                result.confidence_score = 0.6;
                result.reasoning = "Selected using failover strategy";
                break;
            }
        }
    }

    return result;
}

std::vector<ProtocolType> ProtocolNegotiator::filter_protocols_by_requirements(
    const std::vector<ProtocolType>& protocols,
    const std::map<std::string, std::string>& requirements) {

    std::vector<ProtocolType> filtered;

    for (ProtocolType protocol : protocols) {
        if (is_protocol_suitable(protocol, requirements)) {
            filtered.push_back(protocol);
        }
    }

    return filtered;
}

double ProtocolNegotiator::calculate_protocol_score(ProtocolType type, const NegotiationContext& context) {
    auto it = protocols_.find(type);
    if (it == protocols_.end()) {
        return 0.0;
    }

    const auto& info = it->second;
    const auto& metrics = info.metrics;

    // Calculate score based on multiple factors
    double latency_score = 1.0 - std::min(metrics.avg_latency_ms / 1000.0, 1.0);
    double bandwidth_score = std::min(metrics.bandwidth_mbps / 100.0, 1.0);
    double reliability_score = metrics.connection_success_rate;
    double error_score = 1.0 - std::min(metrics.error_rate, 1.0);

    // Weight the scores
    double total_score = (latency_score * 0.3 + bandwidth_score * 0.3 +
                        reliability_score * 0.3 + error_score * 0.1);

    // Apply priority bonus
    if (protocol_priorities_.count(type)) {
        total_score += (1.0 / protocol_priorities_.at(type)) * 0.1;
    }

    return total_score;
}

void ProtocolNegotiator::update_protocol_performance_scores() {
    for (auto& [type, info] : protocols_) {
        // Calculate performance score based on metrics
        const auto& metrics = info.metrics;
        info.performance_score = (1.0 - std::min(metrics.avg_latency_ms / 1000.0, 1.0)) * 0.4 +
                                std::min(metrics.bandwidth_mbps / 100.0, 1.0) * 0.3 +
                                metrics.connection_success_rate * 0.3;
    }
}

void ProtocolNegotiator::adapt_negotiation_strategy() {
    if (!adaptive_negotiation_enabled_) {
        return;
    }

    // Analyze recent negotiation results and adapt strategy
    if (negotiation_history_.size() > 10) {
        // Count successful negotiations by strategy
        std::map<NegotiationStrategy, int> strategy_successes;
        std::map<NegotiationStrategy, int> strategy_attempts;

        for (const auto& result : negotiation_history_) {
            // This would need strategy info in NegotiationResult
            // For now, keep current strategy
        }

        // Switch to best performing strategy if needed
    }
}

bool ProtocolNegotiator::is_protocol_suitable(ProtocolType type, const std::map<std::string, std::string>& requirements) {
    auto it = protocols_.find(type);
    if (it == protocols_.end() || !it->second.is_available) {
        return false;
    }

    const auto& capability = it->second.capability;

    // Check security requirements
    if (requirements.count("secure") && requirements.at("secure") == "true") {
        if (!capability.is_secure) {
            return false;
        }
    }

    // Check bandwidth requirements
    if (requirements.count("min_bandwidth")) {
        double min_bandwidth = std::stod(requirements.at("min_bandwidth"));
        if (capability.bandwidth_requirement > min_bandwidth) {
            return false;
        }
    }

    // Check latency requirements
    if (requirements.count("max_latency")) {
        double max_latency = std::stod(requirements.at("max_latency"));
        if (capability.latency_requirement > max_latency) {
            return false;
        }
    }

    return true;
}

void ProtocolNegotiator::update_device_profile(const std::string& device_id, ProtocolType protocol, const ProtocolMetrics& metrics) {
    auto& profile = device_profiles_[device_id];
    profile.device_id = device_id;
    profile.last_updated = std::chrono::system_clock::now();

    // Add to supported protocols if not already present
    if (std::find(profile.supported_protocols.begin(), profile.supported_protocols.end(), protocol) ==
        profile.supported_protocols.end()) {
        profile.supported_protocols.push_back(protocol);
    }

    // Update protocol performance
    profile.protocol_performance[protocol] = metrics;
}

void ProtocolNegotiator::load_device_profiles() {
    // Implementation would load from persistent storage
}

void ProtocolNegotiator::save_device_profiles() {
    // Implementation would save to persistent storage
}

void ProtocolNegotiator::cleanup_old_connections() {
    auto cutoff_time = std::chrono::system_clock::now() - std::chrono::hours(1);

    auto it = active_connections_.begin();
    while (it != active_connections_.end()) {
        if (!it->second.is_active || it->second.established_at < cutoff_time) {
            it = active_connections_.erase(it);
        } else {
            ++it;
        }
    }
}

void ProtocolNegotiator::cleanup_old_history() {
    auto cutoff_time = std::chrono::system_clock::now() - history_retention_;

    negotiation_history_.erase(
        std::remove_if(negotiation_history_.begin(), negotiation_history_.end(),
                      [cutoff_time](const NegotiationResult& result) {
                          // This would need timestamp in NegotiationResult
                          return false;
                      }),
        negotiation_history_.end());
}

void ProtocolNegotiator::perform_protocol_health_check() {
    for (auto& [type, info] : protocols_) {
        // Simulate health check - in real implementation, this would test actual connectivity
        bool is_healthy = (info.metrics.error_rate < 0.1 &&
                          info.metrics.connection_success_rate > 0.8);

        info.is_available = is_healthy;
        info.last_health_check = std::chrono::system_clock::now();
    }
}

void ProtocolNegotiator::update_negotiation_weights() {
    // Update protocol weights based on performance
    for (auto& [type, info] : protocols_) {
        protocol_weights_[type] = info.performance_score;
    }
}

void ProtocolNegotiator::monitor_active_connections() {
    for (auto& [id, connection] : active_connections_) {
        if (connection.is_active) {
            // Simulate monitoring - update metrics
            connection.current_metrics.active_connections++;
        }
    }
}

std::map<ProtocolType, double> ProtocolNegotiator::calculate_protocol_scores(const NegotiationContext& context) {
    std::map<ProtocolType, double> scores;

    for (ProtocolType protocol : context.candidate_protocols) {
        scores[protocol] = calculate_protocol_score(protocol, context);
    }

    return scores;
}

void ProtocolNegotiator::update_sorted_priorities() {
    // Performance optimization: Pre-sort protocols by priority for O(1) access
    sorted_protocols_by_priority_.clear();
    sorted_protocols_by_priority_.reserve(protocols_.size());

    // Create vector of protocols and sort by priority once
    std::vector<ProtocolType> protocols;
    protocols.reserve(protocols_.size());

    for (const auto& [type, info] : protocols_) {
        if (info.is_available) {
            protocols.push_back(type);
        }
    }

    std::sort(protocols.begin(), protocols.end(),
              [this](ProtocolType a, ProtocolType b) {
                  auto priority_a = protocol_priorities_.count(a) ? protocol_priorities_.at(a) : 999;
                  auto priority_b = protocol_priorities_.count(b) ? protocol_priorities_.at(b) : 999;
                  return priority_a < priority_b;
              });

    sorted_protocols_by_priority_ = std::move(protocols);
    priorities_need_update_ = false;
}

}