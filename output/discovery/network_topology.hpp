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
#include <boost/asio.hpp>
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/properties.hpp>
#include <boost/property_map/property_map.hpp>

namespace TurboSnail {

enum class DeviceType {
    UNKNOWN,
    PRINTER,
    ROUTER,
    SWITCH,
    BRIDGE,
    ACCESS_POINT,
    SERVER,
    WORKSTATION,
    MOBILE_DEVICE,
    IOT_DEVICE
};

enum class ConnectionType {
    ETHERNET,
    WIFI,
    BLUETOOTH,
    USB,
    SERIAL,
    FIBER,
    CELLULAR,
    SATELLITE
};

struct NetworkNode {
    std::string id;
    std::string hostname;
    std::string ip_address;
    std::string mac_address;
    DeviceType device_type;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;
    std::chrono::system_clock::time_point last_seen;
    bool is_active;
    std::map<std::string, std::string> capabilities;
    std::map<std::string, double> performance_metrics;
};

struct NetworkEdge {
    std::string source_id;
    std::string target_id;
    ConnectionType connection_type;
    double bandwidth_mbps;
    double latency_ms;
    double packet_loss;
    int signal_strength_dbm;
    bool is_reliable;
    std::chrono::system_clock::time_point last_update;
};

struct NetworkPath {
    std::vector<std::string> nodes;
    double total_latency_ms;
    double total_bandwidth_mbps;
    double reliability_score;
    std::vector<ConnectionType> connection_types;
};

class NetworkTopologyAnalyzer {
public:
    NetworkTopologyAnalyzer();
    ~NetworkTopologyAnalyzer();

    bool initialize();
    bool start_discovery();
    bool stop_discovery();

    void add_node(const NetworkNode& node);
    void update_node(const std::string& node_id, const NetworkNode& updates);
    void remove_node(const std::string& node_id);

    void add_edge(const NetworkEdge& edge);
    void update_edge(const std::string& source_id, const std::string& target_id, const NetworkEdge& updates);
    void remove_edge(const std::string& source_id, const std::string& target_id);

    std::vector<NetworkNode> get_all_nodes() const;
    std::vector<NetworkEdge> get_all_edges() const;
    NetworkNode get_node(const std::string& node_id) const;
    NetworkEdge get_edge(const std::string& source_id, const std::string& target_id) const;

    std::vector<NetworkPath> find_optimal_paths(const std::string& source_id, const std::string& target_id);
    NetworkPath find_best_path(const std::string& source_id, const std::string& target_id);

    std::vector<NetworkNode> find_printers() const;
    std::vector<NetworkNode> find_printers_by_capability(const std::string& capability) const;

    // Performance optimization: Direct indexed lookups
    std::vector<std::string> find_nodes_by_type(DeviceType type) const;
    std::vector<std::string> find_nodes_by_capability(const std::string& capability) const;
    std::vector<std::string> find_nodes_by_ip(const std::string& ip_address) const;
    std::vector<std::string> find_nodes_by_mac(const std::string& mac_address) const;

    std::vector<std::string> find_shortest_path(const std::string& source_id, const std::string& target_id);
    std::vector<NetworkNode> get_neighbors(const std::string& node_id) const;

    bool is_reachable(const std::string& source_id, const std::string& target_id) const;
    double calculate_network_health() const;
    std::map<std::string, double> get_node_importance_scores() const;

    void optimize_topology();
    void detect_network_anomalies();
    std::vector<std::string> find_critical_nodes() const;

    std::string generate_topology_visualization() const;
    std::string generate_network_report() const;

private:
    struct GraphNode {
        std::string id;
        NetworkNode node_data;
    };

    struct GraphEdge {
        NetworkEdge edge_data;
        double weight;
    };

    using Graph = boost::adjacency_list<
        boost::vecS,
        boost::vecS,
        boost::undirectedS,
        GraphNode,
        GraphEdge,
        boost::no_property
    >;

    using VertexDescriptor = boost::graph_traits<Graph>::vertex_descriptor;
    using EdgeDescriptor = boost::graph_traits<Graph>::edge_descriptor;

    Graph topology_graph_;
    std::unordered_map<std::string, VertexDescriptor> node_to_vertex_;
    std::unordered_map<VertexDescriptor, std::string> vertex_to_node_;

    // Performance optimization: Indexes for O(1) lookups
    std::unordered_map<DeviceType, std::vector<std::string>> device_index_;
    std::unordered_map<std::string, std::vector<std::string>> capability_index_;
    std::unordered_map<std::string, std::vector<std::string>> ip_index_;
    std::unordered_map<std::string, std::vector<std::string>> mac_index_;

    mutable std::shared_mutex topology_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread discovery_thread_;
    std::condition_variable discovery_cv_;

    boost::asio::io_context io_context_;
    std::unique_ptr<boost::asio::io_context::work> work_;
    std::vector<std::thread> io_threads_;

    std::chrono::milliseconds discovery_interval_{5000};
    std::chrono::milliseconds node_timeout_{30000};

    void discovery_worker();
    void network_scanner();
    void topology_optimizer();

    VertexDescriptor add_vertex(const NetworkNode& node);
    void update_vertex(VertexDescriptor vertex, const NetworkNode& updates);
    void remove_vertex(VertexDescriptor vertex);

    EdgeDescriptor add_edge_internal(const NetworkEdge& edge);
    void update_edge_internal(EdgeDescriptor edge, const NetworkEdge& updates);
    void remove_edge_internal(EdgeDescriptor edge);

    double calculate_edge_weight(const NetworkEdge& edge) const;
    std::vector<NetworkPath> find_paths_dijkstra(const std::string& source_id, const std::string& target_id);

    void perform_network_scan();
    void discover_devices();
    void discover_connections();
    void analyze_network_performance();

    bool ping_device(const std::string& ip_address);
    std::vector<std::string> scan_network_range(const std::string& network_range);
    std::string get_mac_address(const std::string& ip_address);
    DeviceType classify_device(const NetworkNode& node);

    void cleanup_inactive_nodes();
    void update_edge_metrics();
    void detect_loops_and_redundancy();

    // Performance optimization: Index maintenance methods
    void update_device_index(const NetworkNode& node);
    void remove_from_device_index(const NetworkNode& node);
    void update_capability_index(const NetworkNode& node);
    void remove_from_capability_index(const NetworkNode& node);
    void update_ip_index(const NetworkNode& node);
    void remove_from_ip_index(const NetworkNode& node);
    void update_mac_index(const NetworkNode& node);
    void remove_from_mac_index(const NetworkNode& node);

    void start_io_context();
    void stop_io_context();
};

}