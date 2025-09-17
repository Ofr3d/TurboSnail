#include "network_topology.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <sstream>
#include <random>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <ifaddrs.h>
#endif

namespace TurboSnail {

NetworkTopologyAnalyzer::NetworkTopologyAnalyzer() = default;
NetworkTopologyAnalyzer::~NetworkTopologyAnalyzer() {
    stop_discovery();
}

bool NetworkTopologyAnalyzer::initialize() {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    // Initialize networking (Windows-specific)
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return false;
    }
#endif

    start_io_context();
    return true;
}

bool NetworkTopologyAnalyzer::start_discovery() {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    if (is_running_) {
        return true;
    }

    is_running_ = true;
    discovery_thread_ = std::thread(&NetworkTopologyAnalyzer::discovery_worker, this);

    return true;
}

bool NetworkTopologyAnalyzer::stop_discovery() {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (discovery_thread_.joinable()) {
        discovery_thread_.join();
    }

    stop_io_context();
    return true;
}

void NetworkTopologyAnalyzer::add_node(const NetworkNode& node) {
    std::unique_lock<std::shared_mutex> lock(topology_mutex_);

    auto vertex = add_vertex(node);
    node_to_vertex_[node.id] = vertex;
    vertex_to_node_[vertex] = node.id;

    // Update indexes for O(1) lookups
    update_device_index(node);
    update_capability_index(node);
    update_ip_index(node);
    update_mac_index(node);
}

void NetworkTopologyAnalyzer::update_node(const std::string& node_id, const NetworkNode& updates) {
    std::unique_lock<std::shared_mutex> lock(topology_mutex_);

    auto it = node_to_vertex_.find(node_id);
    if (it != node_to_vertex_.end()) {
        // Get current node data before update for index cleanup
        auto& current_node = topology_graph_[it->second].node_data;

        // Remove old indexes if key fields are changing
        if (current_node.device_type != updates.device_type) {
            remove_from_device_index(current_node);
        }
        if (current_node.ip_address != updates.ip_address) {
            remove_from_ip_index(current_node);
        }
        if (current_node.mac_address != updates.mac_address) {
            remove_from_mac_index(current_node);
        }
        if (current_node.capabilities != updates.capabilities) {
            remove_from_capability_index(current_node);
        }

        update_vertex(it->second, updates);

        // Get updated node data and rebuild indexes
        auto& updated_node = topology_graph_[it->second].node_data;
        update_device_index(updated_node);
        update_capability_index(updated_node);
        update_ip_index(updated_node);
        update_mac_index(updated_node);
    }
}

void NetworkTopologyAnalyzer::remove_node(const std::string& node_id) {
    std::unique_lock<std::shared_mutex> lock(topology_mutex_);

    auto it = node_to_vertex_.find(node_id);
    if (it != node_to_vertex_.end()) {
        // Get node data for index cleanup
        auto& node = topology_graph_[it->second].node_data;

        // Remove from all indexes
        remove_from_device_index(node);
        remove_from_capability_index(node);
        remove_from_ip_index(node);
        remove_from_mac_index(node);

        remove_vertex(it->second);
        node_to_vertex_.erase(it);
        vertex_to_node_.erase(it->second);
    }
}

void NetworkTopologyAnalyzer::add_edge(const NetworkEdge& edge) {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(edge.source_id);
    auto target_it = node_to_vertex_.find(edge.target_id);

    if (source_it != node_to_vertex_.end() && target_it != node_to_vertex_.end()) {
        add_edge_internal(edge);
    }
}

void NetworkTopologyAnalyzer::update_edge(const std::string& source_id, const std::string& target_id, const NetworkEdge& updates) {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it != node_to_vertex_.end() && target_it != node_to_vertex_.end()) {
        auto edge_pair = boost::edge(source_it->second, target_it->second, topology_graph_);
        if (edge_pair.second) {
            update_edge_internal(edge_pair.first, updates);
        }
    }
}

void NetworkTopologyAnalyzer::remove_edge(const std::string& source_id, const std::string& target_id) {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it != node_to_vertex_.end() && target_it != node_to_vertex_.end()) {
        auto edge_pair = boost::edge(source_it->second, target_it->second, topology_graph_);
        if (edge_pair.second) {
            remove_edge_internal(edge_pair.first);
        }
    }
}

std::vector<NetworkNode> NetworkTopologyAnalyzer::get_all_nodes() const {
    std::shared_lock<std::shared_mutex> lock(topology_mutex_);

    std::vector<NetworkNode> nodes;
    auto vertex_range = boost::vertices(topology_graph_);

    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        nodes.push_back(topology_graph_[*vertex_it].node_data);
    }

    return nodes;
}

std::vector<NetworkEdge> NetworkTopologyAnalyzer::get_all_edges() const {
    std::shared_lock<std::shared_mutex> lock(topology_mutex_);

    std::vector<NetworkEdge> edges;
    auto edge_range = boost::edges(topology_graph_);

    for (auto edge_it = edge_range.first; edge_it != edge_range.second; ++edge_it) {
        edges.push_back(topology_graph_[*edge_it].edge_data);
    }

    return edges;
}

NetworkNode NetworkTopologyAnalyzer::get_node(const std::string& node_id) const {
    std::shared_lock<std::shared_mutex> lock(topology_mutex_);

    auto it = node_to_vertex_.find(node_id);
    if (it != node_to_vertex_.end()) {
        return topology_graph_[it->second].node_data;
    }

    return NetworkNode{};
}

NetworkEdge NetworkTopologyAnalyzer::get_edge(const std::string& source_id, const std::string& target_id) const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it != node_to_vertex_.end() && target_it != node_to_vertex_.end()) {
        auto edge_pair = boost::edge(source_it->second, target_it->second, topology_graph_);
        if (edge_pair.second) {
            return topology_graph_[edge_pair.first].edge_data;
        }
    }

    return NetworkEdge{};
}

std::vector<NetworkPath> NetworkTopologyAnalyzer::find_optimal_paths(const std::string& source_id, const std::string& target_id) {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    return find_paths_dijkstra(source_id, target_id);
}

NetworkPath NetworkTopologyAnalyzer::find_best_path(const std::string& source_id, const std::string& target_id) {
    std::vector<NetworkPath> paths = find_optimal_paths(source_id, target_id);

    if (paths.empty()) {
        return NetworkPath{};
    }

    // Return path with best reliability score
    auto best_path = std::max_element(paths.begin(), paths.end(),
                                     [](const NetworkPath& a, const NetworkPath& b) {
                                         return a.reliability_score < b.reliability_score;
                                     });

    return *best_path;
}

std::vector<NetworkNode> NetworkTopologyAnalyzer::find_printers() const {
    std::shared_lock<std::shared_mutex> lock(topology_mutex_);

    std::vector<NetworkNode> printers;
    auto printer_ids = find_nodes_by_type(DeviceType::PRINTER);
    printers.reserve(printer_ids.size());

    for (const auto& node_id : printer_ids) {
        printers.push_back(get_node(node_id));
    }

    return printers;
}

std::vector<NetworkNode> NetworkTopologyAnalyzer::find_printers_by_capability(const std::string& capability) const {
    std::shared_lock<std::shared_mutex> lock(topology_mutex_);

    std::vector<NetworkNode> printers;
    auto printer_ids = find_nodes_by_capability(capability);
    printers.reserve(printer_ids.size());

    for (const auto& node_id : printer_ids) {
        auto node = get_node(node_id);
        if (node.device_type == DeviceType::PRINTER) {
            printers.push_back(std::move(node));
        }
    }

    return printers;
}

std::vector<std::string> NetworkTopologyAnalyzer::find_shortest_path(const std::string& source_id, const std::string& target_id) {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it == node_to_vertex_.end() || target_it == node_to_vertex_.end()) {
        return {};
    }

    // Use Dijkstra's algorithm to find shortest path
    std::vector<VertexDescriptor> predecessors(boost::num_vertices(topology_graph_));
    std::vector<double> distances(boost::num_vertices(topology_graph_));

    boost::dijkstra_shortest_paths(topology_graph_, source_it->second,
                                  boost::predecessor_map(&predecessors[0])
                                  .distance_map(&distances[0])
                                  .weight_map(boost::get(&GraphEdge::weight, topology_graph_)));

    // Reconstruct path
    std::vector<std::string> path;
    VertexDescriptor current = target_it->second;

    while (current != source_it->second) {
        path.push_back(vertex_to_node_[current]);
        current = predecessors[current];
    }
    path.push_back(source_id);

    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<NetworkNode> NetworkTopologyAnalyzer::get_neighbors(const std::string& node_id) const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    std::vector<NetworkNode> neighbors;
    auto it = node_to_vertex_.find(node_id);

    if (it != node_to_vertex_.end()) {
        auto adjacent_range = boost::adjacent_vertices(it->second, topology_graph_);
        for (auto adj_it = adjacent_range.first; adj_it != adjacent_range.second; ++adj_it) {
            neighbors.push_back(topology_graph_[*adj_it].node_data);
        }
    }

    return neighbors;
}

bool NetworkTopologyAnalyzer::is_reachable(const std::string& source_id, const std::string& target_id) const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it == node_to_vertex_.end() || target_it == node_to_vertex_.end()) {
        return false;
    }

    // Use BFS to check connectivity
    std::vector<VertexDescriptor> predecessors(boost::num_vertices(topology_graph_));
    try {
        boost::breadth_first_search(topology_graph_, source_it->second,
                                   boost::visitor(boost::make_bfs_visitor(
                                       boost::record_predecessors(&predecessors[0], boost::on_tree_edge()))));
        return predecessors[target_it->second] != target_it->second || source_it->second == target_it->second;
    } catch (...) {
        return false;
    }
}

double NetworkTopologyAnalyzer::calculate_network_health() const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    size_t total_nodes = boost::num_vertices(topology_graph_);
    if (total_nodes == 0) {
        return 0.0;
    }

    size_t active_nodes = 0;
    double total_reliability = 0.0;

    auto vertex_range = boost::vertices(topology_graph_);
    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        const auto& node = topology_graph_[*vertex_it].node_data;
        if (node.is_active) {
            active_nodes++;
        }
    }

    auto edge_range = boost::edges(topology_graph_);
    for (auto edge_it = edge_range.first; edge_it != edge_range.second; ++edge_it) {
        const auto& edge = topology_graph_[*edge_it].edge_data;
        if (edge.is_reliable) {
            total_reliability += edge.reliability_score;
        }
    }

    size_t total_edges = boost::num_edges(topology_graph_);
    double edge_reliability = total_edges > 0 ? total_reliability / total_edges : 0.0;
    double node_activity = total_nodes > 0 ? static_cast<double>(active_nodes) / total_nodes : 0.0;

    return (node_activity * 0.6 + edge_reliability * 0.4) * 100.0;
}

std::map<std::string, double> NetworkTopologyAnalyzer::get_node_importance_scores() const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    std::map<std::string, double> importance_scores;
    auto vertex_range = boost::vertices(topology_graph_);

    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        const auto& node = topology_graph_[*vertex_it].node_data;

        // Calculate importance based on degree centrality
        size_t degree = boost::degree(*vertex_it, topology_graph_);
        double degree_score = static_cast<double>(degree) / boost::num_vertices(topology_graph_);

        // Consider device type importance
        double device_importance = 1.0;
        switch (node.device_type) {
            case DeviceType::ROUTER:
            case DeviceType::SWITCH:
                device_importance = 2.0;
                break;
            case DeviceType::PRINTER:
            case DeviceType::SERVER:
                device_importance = 1.5;
                break;
            default:
                device_importance = 1.0;
                break;
        }

        importance_scores[node.id] = degree_score * device_importance;
    }

    return importance_scores;
}

void NetworkTopologyAnalyzer::optimize_topology() {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    // Remove inactive nodes and edges
    cleanup_inactive_nodes();

    // Optimize edge metrics
    update_edge_metrics();

    // Detect and handle network anomalies
    detect_network_anomalies();

    // Balance network load
    topology_optimizer();
}

void NetworkTopologyAnalyzer::detect_network_anomalies() {
    // Detect unusual patterns in the network
    auto vertex_range = boost::vertices(topology_graph_);

    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        const auto& node = topology_graph_[*vertex_it].node_data;

        // Check for isolated nodes
        size_t degree = boost::degree(*vertex_it, topology_graph_);
        if (degree == 0 && node.device_type != DeviceType::WORKSTATION) {
            // Log or handle isolated device
        }

        // Check for nodes with unusually high degree
        if (degree > 10) {
            // Potential network hub - monitor closely
        }
    }
}

std::vector<std::string> NetworkTopologyAnalyzer::find_critical_nodes() const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    std::vector<std::string> critical_nodes;
    auto importance_scores = get_node_importance_scores();

    // Find nodes with high importance scores
    for (const auto& [node_id, score] : importance_scores) {
        if (score > 0.3) { // Threshold for critical nodes
            critical_nodes.push_back(node_id);
        }
    }

    // Sort by importance
    std::sort(critical_nodes.begin(), critical_nodes.end(),
              [&importance_scores](const std::string& a, const std::string& b) {
                  return importance_scores.at(a) > importance_scores.at(b);
              });

    return critical_nodes;
}

std::string NetworkTopologyAnalyzer::generate_topology_visualization() const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    std::stringstream dot;
    dot << "digraph NetworkTopology {\n";
    dot << "  rankdir=TB;\n";
    dot << "  node [shape=box, style=filled];\n";

    // Add nodes
    auto vertex_range = boost::vertices(topology_graph_);
    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        const auto& node = topology_graph_[*vertex_it].node_data;

        std::string color = "lightblue";
        if (!node.is_active) color = "lightgray";
        else if (node.device_type == DeviceType::PRINTER) color = "lightgreen";
        else if (node.device_type == DeviceType::ROUTER) color = "orange";
        else if (node.device_type == DeviceType::SWITCH) color = "yellow";

        dot << "  \"" << node.id << "\" [label=\"" << node.hostname << "\\n" << node.ip_address
            << "\", fillcolor=" << color << "];\n";
    }

    // Add edges
    auto edge_range = boost::edges(topology_graph_);
    for (auto edge_it = edge_range.first; edge_it != edge_range.second; ++edge_it) {
        const auto& edge = topology_graph_[*edge_it].edge_data;

        std::string source = vertex_to_node_.at(boost::source(*edge_it, topology_graph_));
        std::string target = vertex_to_node_.at(boost::target(*edge_it, topology_graph_));

        std::string color = edge.is_reliable ? "black" : "red";
        std::string label = std::to_string(static_cast<int>(edge.bandwidth_mbps)) + "Mbps";

        dot << "  \"" << source << "\" -> \"" << target << "\" [label=\"" << label
            << "\", color=" << color << "];\n";
    }

    dot << "}\n";
    return dot.str();
}

std::string NetworkTopologyAnalyzer::generate_network_report() const {
    std::lock_guard<std::mutex> lock(topology_mutex_);

    std::stringstream report;
    report << "Network Topology Report\n";
    report << "======================\n\n";

    size_t total_nodes = boost::num_vertices(topology_graph_);
    size_t total_edges = boost::num_edges(topology_graph_);
    double health_score = calculate_network_health();

    report << "Summary:\n";
    report << "  Total Nodes: " << total_nodes << "\n";
    report << "  Total Edges: " << total_edges << "\n";
    report << "  Network Health: " << health_score << "%\n\n";

    // Count devices by type
    std::map<DeviceType, int> device_counts;
    auto vertex_range = boost::vertices(topology_graph_);

    for (auto vertex_it = vertex_range.first; vertex_it != vertex_range.second; ++vertex_it) {
        const auto& node = topology_graph_[*vertex_it].node_data;
        device_counts[node.device_type]++;
    }

    report << "Device Distribution:\n";
    for (const auto& [type, count] : device_counts) {
        report << "  " << static_cast<int>(type) << ": " << count << "\n";
    }

    // Critical nodes
    auto critical_nodes = find_critical_nodes();
    report << "\nCritical Nodes (" << critical_nodes.size() << "):\n";
    for (const auto& node_id : critical_nodes) {
        report << "  - " << node_id << "\n";
    }

    return report.str();
}

void NetworkTopologyAnalyzer::discovery_worker() {
    while (is_running_) {
        {
            std::lock_guard<std::mutex> lock(topology_mutex_);
            network_scanner();
            discover_devices();
            discover_connections();
            analyze_network_performance();
        }

        std::this_thread::sleep_for(discovery_interval_);
    }
}

void NetworkTopologyAnalyzer::network_scanner() {
    perform_network_scan();
}

void NetworkTopologyAnalyzer::topology_optimizer() {
    // Periodic topology optimization
    // This could involve load balancing, redundancy optimization, etc.
}

NetworkTopologyAnalyzer::VertexDescriptor NetworkTopologyAnalyzer::add_vertex(const NetworkNode& node) {
    VertexDescriptor vertex = boost::add_vertex(topology_graph_);
    topology_graph_[vertex].id = node.id;
    topology_graph_[vertex].node_data = node;
    return vertex;
}

void NetworkTopologyAnalyzer::update_vertex(VertexDescriptor vertex, const NetworkNode& updates) {
    // Merge updates into existing node data
    auto& existing_node = topology_graph_[vertex].node_data;

    if (!updates.hostname.empty()) existing_node.hostname = updates.hostname;
    if (!updates.ip_address.empty()) existing_node.ip_address = updates.ip_address;
    if (!updates.mac_address.empty()) existing_node.mac_address = updates.mac_address;
    if (updates.device_type != DeviceType::UNKNOWN) existing_node.device_type = updates.device_type;
    if (!updates.manufacturer.empty()) existing_node.manufacturer = updates.manufacturer;
    if (!updates.model.empty()) existing_node.model = updates.model;
    if (!updates.firmware_version.empty()) existing_node.firmware_version = updates.firmware_version;

    existing_node.last_seen = std::chrono::system_clock::now();
    existing_node.is_active = updates.is_active;

    // Merge capabilities and metrics
    for (const auto& [key, value] : updates.capabilities) {
        existing_node.capabilities[key] = value;
    }
    for (const auto& [key, value] : updates.performance_metrics) {
        existing_node.performance_metrics[key] = value;
    }
}

void NetworkTopologyAnalyzer::remove_vertex(VertexDescriptor vertex) {
    boost::clear_vertex(vertex, topology_graph_);
    boost::remove_vertex(vertex, topology_graph_);
}

NetworkTopologyAnalyzer::EdgeDescriptor NetworkTopologyAnalyzer::add_edge_internal(const NetworkEdge& edge) {
    auto source_it = node_to_vertex_.find(edge.source_id);
    auto target_it = node_to_vertex_.find(edge.target_id);

    if (source_it != node_to_vertex_.end() && target_it != node_to_vertex_.end()) {
        auto edge_pair = boost::add_edge(source_it->second, target_it->second, topology_graph_);
        if (edge_pair.second) {
            topology_graph_[edge_pair.first].edge_data = edge;
            topology_graph_[edge_pair.first].weight = calculate_edge_weight(edge);
            return edge_pair.first;
        }
    }

    return EdgeDescriptor{};
}

void NetworkTopologyAnalyzer::update_edge_internal(EdgeDescriptor edge, const NetworkEdge& updates) {
    auto& existing_edge = topology_graph_[edge].edge_data;

    if (updates.connection_type != ConnectionType::ETHERNET) {
        existing_edge.connection_type = updates.connection_type;
    }
    if (updates.bandwidth_mbps > 0) existing_edge.bandwidth_mbps = updates.bandwidth_mbps;
    if (updates.latency_ms > 0) existing_edge.latency_ms = updates.latency_ms;
    if (updates.packet_loss > 0) existing_edge.packet_loss = updates.packet_loss;
    if (updates.signal_strength_dbm != 0) existing_edge.signal_strength_dbm = updates.signal_strength_dbm;

    existing_edge.is_reliable = updates.is_reliable;
    existing_edge.last_update = std::chrono::system_clock::now();

    // Update weight
    topology_graph_[edge].weight = calculate_edge_weight(existing_edge);
}

void NetworkTopologyAnalyzer::remove_edge_internal(EdgeDescriptor edge) {
    boost::remove_edge(edge, topology_graph_);
}

double NetworkTopologyAnalyzer::calculate_edge_weight(const NetworkEdge& edge) const {
    // Weight based on latency, bandwidth, and reliability
    double latency_weight = edge.latency_ms / 100.0; // Normalize latency
    double bandwidth_weight = 100.0 / (edge.bandwidth_mbps + 1.0); // Inverse of bandwidth
    double reliability_weight = edge.is_reliable ? 1.0 : 10.0; // Penalty for unreliable connections
    double packet_loss_weight = edge.packet_loss * 10.0; // Penalty for packet loss

    return latency_weight + bandwidth_weight + reliability_weight + packet_loss_weight;
}

std::vector<NetworkPath> NetworkTopologyAnalyzer::find_paths_dijkstra(const std::string& source_id, const std::string& target_id) {
    std::vector<NetworkPath> paths;

    auto source_it = node_to_vertex_.find(source_id);
    auto target_it = node_to_vertex_.find(target_id);

    if (source_it == node_to_vertex_.end() || target_it == node_to_vertex_.end()) {
        return paths;
    }

    // Find k-shortest paths using Yen's algorithm (simplified version)
    // For now, find the single best path
    std::vector<VertexDescriptor> predecessors(boost::num_vertices(topology_graph_));
    std::vector<double> distances(boost::num_vertices(topology_graph_));

    boost::dijkstra_shortest_paths(topology_graph_, source_it->second,
                                  boost::predecessor_map(&predecessors[0])
                                  .distance_map(&distances[0])
                                  .weight_map(boost::get(&GraphEdge::weight, topology_graph_)));

    // Reconstruct path
    NetworkPath path;
    VertexDescriptor current = target_it->second;

    while (current != source_it->second) {
        path.nodes.push_back(vertex_to_node_[current]);
        current = predecessors[current];
    }
    path.nodes.push_back(source_id);

    std::reverse(path.nodes.begin(), path.nodes.end());

    // Calculate path metrics
    path.total_latency_ms = 0.0;
    path.total_bandwidth_mbps = std::numeric_limits<double>::max();
    path.reliability_score = 1.0;

    for (size_t i = 0; i < path.nodes.size() - 1; ++i) {
        auto edge_pair = boost::edge(node_to_vertex_[path.nodes[i]], node_to_vertex_[path.nodes[i + 1]], topology_graph_);
        if (edge_pair.second) {
            const auto& edge = topology_graph_[edge_pair.first].edge_data;
            path.total_latency_ms += edge.latency_ms;
            path.total_bandwidth_mbps = std::min(path.total_bandwidth_mbps, edge.bandwidth_mbps);
            path.reliability_score *= edge.reliability_score;
            path.connection_types.push_back(edge.connection_type);
        }
    }

    paths.push_back(path);
    return paths;
}

void NetworkTopologyAnalyzer::perform_network_scan() {
    // Scan common network ranges
    std::vector<std::string> common_ranges = {
        "192.168.1.0/24",
        "192.168.0.0/24",
        "10.0.0.0/24",
        "172.16.0.0/24"
    };

    for (const auto& range : common_ranges) {
        auto discovered_ips = scan_network_range(range);
        for (const auto& ip : discovered_ips) {
            // Check if we already have this node
            bool node_exists = false;
            for (const auto& [node_id, vertex] : node_to_vertex_) {
                const auto& node = topology_graph_[vertex].node_data;
                if (node.ip_address == ip) {
                    node_exists = true;
                    // Update last seen time
                    NetworkNode update = node;
                    update.last_seen = std::chrono::system_clock::now();
                    update.is_active = true;
                    update_node(node_id, update);
                    break;
                }
            }

            if (!node_exists) {
                // Create new node
                NetworkNode new_node;
                new_node.id = "node_" + std::to_string(std::hash<std::string>{}(ip));
                new_node.ip_address = ip;
                new_node.hostname = ip; // Will be resolved later
                new_node.device_type = DeviceType::UNKNOWN;
                new_node.last_seen = std::chrono::system_clock::now();
                new_node.is_active = true;

                // Try to get more information
                std::string mac = get_mac_address(ip);
                if (!mac.empty()) {
                    new_node.mac_address = mac;
                    new_node.device_type = classify_device(new_node);
                }

                add_node(new_node);
            }
        }
    }
}

void NetworkTopologyAnalyzer::discover_devices() {
    // Discover devices using various protocols
    // This would include mDNS, UPnP, SNMP, etc.
    // For now, simulate device discovery
}

void NetworkTopologyAnalyzer::discover_connections() {
    // Discover network connections between devices
    // This would involve analyzing routing tables, ARP tables, etc.
    // For now, simulate connection discovery
}

void NetworkTopologyAnalyzer::analyze_network_performance() {
    // Analyze network performance metrics
    // Update edge metrics with current performance data
}

bool NetworkTopologyAnalyzer::ping_device(const std::string& ip_address) {
#ifdef _WIN32
    // Windows implementation
    HANDLE hIcmpFile = IcmpCreateFile();
    if (hIcmpFile == INVALID_HANDLE_VALUE) {
        return false;
    }

    char SendData[32] = "Data Buffer";
    DWORD ReplySize = sizeof(ICMP_ECHO_REPLY) + sizeof(SendData);
    std::vector<BYTE> ReplyBuffer(ReplySize);

    DWORD dwRetVal = IcmpSendEcho(hIcmpFile, inet_addr(ip_address.c_str()),
                                 SendData, sizeof(SendData), NULL,
                                 ReplyBuffer.data(), ReplySize, 1000);

    IcmpCloseHandle(hIcmpFile);

    return dwRetVal != 0;
#else
    // Unix implementation
    std::string command = "ping -c 1 -W 1 " + ip_address + " > /dev/null 2>&1";
    return std::system(command.c_str()) == 0;
#endif
}

std::vector<std::string> NetworkTopologyAnalyzer::scan_network_range(const std::string& network_range) {
    std::vector<std::string> active_ips;

    // Simple implementation - in production, use proper network scanning
    // Parse CIDR notation
    size_t slash_pos = network_range.find('/');
    if (slash_pos == std::string::npos) {
        return active_ips;
    }

    std::string base_ip = network_range.substr(0, slash_pos);
    int prefix_length = std::stoi(network_range.substr(slash_pos + 1));

    // Generate IPs in range (simplified)
    for (int i = 1; i <= 254; ++i) {
        std::string ip = base_ip.substr(0, base_ip.find_last_of('.') + 1) + std::to_string(i);
        if (ping_device(ip)) {
            active_ips.push_back(ip);
        }
    }

    return active_ips;
}

std::string NetworkTopologyAnalyzer::get_mac_address(const std::string& ip_address) {
#ifdef _WIN32
    // Windows ARP table lookup
    PMIB_IPNETTABLE pIpNetTable = NULL;
    DWORD dwSize = 0;

    // Get required buffer size
    if (GetIpNetTable(NULL, &dwSize, 0) == ERROR_INSUFFICIENT_BUFFER) {
        pIpNetTable = (PMIB_IPNETTABLE)malloc(dwSize);
        if (GetIpNetTable(pIpNetTable, &dwSize, 0) == NO_ERROR) {
            for (DWORD i = 0; i < pIpNetTable->dwNumEntries; i++) {
                if (pIpNetTable->table[i].dwType == MIB_IPNET_TYPE_DYNAMIC) {
                    char ip_str[16];
                    sprintf_s(ip_str, "%d.%d.%d.%d",
                             pIpNetTable->table[i].dwAddr & 0xFF,
                             (pIpNetTable->table[i].dwAddr >> 8) & 0xFF,
                             (pIpNetTable->table[i].dwAddr >> 16) & 0xFF,
                             (pIpNetTable->table[i].dwAddr >> 24) & 0xFF);

                    if (ip_str == ip_address) {
                        char mac_str[18];
                        sprintf_s(mac_str, "%02X:%02X:%02X:%02X:%02X:%02X",
                                pIpNetTable->table[i].bPhysAddr[0],
                                pIpNetTable->table[i].bPhysAddr[1],
                                pIpNetTable->table[i].bPhysAddr[2],
                                pIpNetTable->table[i].bPhysAddr[3],
                                pIpNetTable->table[i].bPhysAddr[4],
                                pIpNetTable->table[i].bPhysAddr[5]);

                        free(pIpNetTable);
                        return mac_str;
                    }
                }
            }
        }
        free(pIpNetTable);
    }
#else
    // Unix ARP table lookup
    std::string command = "arp -n " + ip_address + " | grep -oE '([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}'";
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe) {
        char buffer[128];
        if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            pclose(pipe);
            return std::string(buffer);
        }
        pclose(pipe);
    }
#endif

    return "";
}

DeviceType NetworkTopologyAnalyzer::classify_device(const NetworkNode& node) {
    // Simple classification based on MAC address OUI and other heuristics
    std::string mac = node.mac_address;
    if (mac.empty()) {
        return DeviceType::UNKNOWN;
    }

    // Extract OUI (first 3 bytes of MAC)
    std::string oui = mac.substr(0, 8);

    // Common printer manufacturer OUIs (simplified)
    std::vector<std::string> printer_ouis = {
        "00:1B:44", // HP
        "00:00:DB", // Xerox
        "08:00:37", // Canon
        "00:04:5A"  // Epson
    };

    if (std::find(printer_ouis.begin(), printer_ouis.end(), oui) != printer_ouis.end()) {
        return DeviceType::PRINTER;
    }

    // Additional classification logic would go here
    return DeviceType::WORKSTATION;
}

void NetworkTopologyAnalyzer::cleanup_inactive_nodes() {
    auto cutoff_time = std::chrono::system_clock::now() - node_timeout_;

    std::vector<std::string> nodes_to_remove;
    for (const auto& [node_id, vertex] : node_to_vertex_) {
        const auto& node = topology_graph_[vertex].node_data;
        if (node.last_seen < cutoff_time) {
            nodes_to_remove.push_back(node_id);
        }
    }

    for (const auto& node_id : nodes_to_remove) {
        remove_node(node_id);
    }
}

void NetworkTopologyAnalyzer::update_edge_metrics() {
    // Update edge metrics with current network performance data
    auto edge_range = boost::edges(topology_graph_);

    for (auto edge_it = edge_range.first; edge_it != edge_range.second; ++edge_it) {
        auto& edge = topology_graph_[*edge_it].edge_data;

        // Simulate metric updates
        edge.last_update = std::chrono::system_clock::now();

        // Update weight
        topology_graph_[*edge_it].weight = calculate_edge_weight(edge);
    }
}

void NetworkTopologyAnalyzer::start_io_context() {
    work_ = std::make_unique<boost::asio::io_context::work>(io_context_);

    // Start IO threads
    unsigned int num_threads = std::thread::hardware_concurrency();
    for (unsigned int i = 0; i < num_threads; ++i) {
        io_threads_.emplace_back([this]() {
            io_context_.run();
        });
    }
}

void NetworkTopologyAnalyzer::stop_io_context() {
    if (work_) {
        work_.reset();
    }

    io_context_.stop();

    for (auto& thread : io_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    io_threads_.clear();
}

// Performance optimization: O(1) indexed lookup methods
std::vector<std::string> NetworkTopologyAnalyzer::find_nodes_by_type(DeviceType type) const {
    auto it = device_index_.find(type);
    return it != device_index_.end() ? it->second : std::vector<std::string>{};
}

std::vector<std::string> NetworkTopologyAnalyzer::find_nodes_by_capability(const std::string& capability) const {
    auto it = capability_index_.find(capability);
    return it != capability_index_.end() ? it->second : std::vector<std::string>{};
}

std::vector<std::string> NetworkTopologyAnalyzer::find_nodes_by_ip(const std::string& ip_address) const {
    auto it = ip_index_.find(ip_address);
    return it != ip_index_.end() ? it->second : std::vector<std::string>{};
}

std::vector<std::string> NetworkTopologyAnalyzer::find_nodes_by_mac(const std::string& mac_address) const {
    auto it = mac_index_.find(mac_address);
    return it != mac_index_.end() ? it->second : std::vector<std::string>{};
}

// Performance optimization: Index maintenance methods
void NetworkTopologyAnalyzer::update_device_index(const NetworkNode& node) {
    device_index_[node.device_type].push_back(node.id);
}

void NetworkTopologyAnalyzer::remove_from_device_index(const NetworkNode& node) {
    auto it = device_index_.find(node.device_type);
    if (it != device_index_.end()) {
        auto& nodes = it->second;
        nodes.erase(std::remove(nodes.begin(), nodes.end(), node.id), nodes.end());
    }
}

void NetworkTopologyAnalyzer::update_capability_index(const NetworkNode& node) {
    for (const auto& [capability, _] : node.capabilities) {
        capability_index_[capability].push_back(node.id);
    }
}

void NetworkTopologyAnalyzer::remove_from_capability_index(const NetworkNode& node) {
    for (const auto& [capability, _] : node.capabilities) {
        auto it = capability_index_.find(capability);
        if (it != capability_index_.end()) {
            auto& nodes = it->second;
            nodes.erase(std::remove(nodes.begin(), nodes.end(), node.id), nodes.end());
        }
    }
}

void NetworkTopologyAnalyzer::update_ip_index(const NetworkNode& node) {
    if (!node.ip_address.empty()) {
        ip_index_[node.ip_address].push_back(node.id);
    }
}

void NetworkTopologyAnalyzer::remove_from_ip_index(const NetworkNode& node) {
    if (!node.ip_address.empty()) {
        auto it = ip_index_.find(node.ip_address);
        if (it != ip_index_.end()) {
            auto& nodes = it->second;
            nodes.erase(std::remove(nodes.begin(), nodes.end(), node.id), nodes.end());
        }
    }
}

void NetworkTopologyAnalyzer::update_mac_index(const NetworkNode& node) {
    if (!node.mac_address.empty()) {
        mac_index_[node.mac_address].push_back(node.id);
    }
}

void NetworkTopologyAnalyzer::remove_from_mac_index(const NetworkNode& node) {
    if (!node.mac_address.empty()) {
        auto it = mac_index_.find(node.mac_address);
        if (it != mac_index_.end()) {
            auto& nodes = it->second;
            nodes.erase(std::remove(nodes.begin(), nodes.end(), node.id), nodes.end());
        }
    }
}

}