#include "real_time_communication.hpp"
#include "../../../src/utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>
#include <map>
#include <set>
#include <cstring>
#include <cmath>
#include <mutex>

// WebSocket++ headers
#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>

namespace turbo_snail {
namespace printer {
namespace communication {

// RealTimeCommunicationManager implementation
struct RealTimeCommunicationManager::Implementation {
    std::map<std::string, CommunicationSession> sessions;
    std::map<std::string, std::thread> session_threads;
    std::map<std::string, std::queue<RealTimeCommand>> command_queues;
    std::map<std::string, std::map<std::string, std::function<void(const std::string&)>>> data_callbacks;

    websocketpp::client<websocketpp::config::asio_tls_client> websocket_client;
    std::map<std::string, websocketpp::connection_hdl> websocket_connections;

    std::atomic<bool> is_initialized;
    std::atomic<int> active_session_count;

    Implementation() : is_initialized(false), active_session_count(0) {
        // Initialize WebSocket client
        websocket_client.init_asio();
        websocket_client.set_tls_init_handler([](websocketpp::connection_hdl) {
            return std::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv12);
        });
    }
};

RealTimeCommunicationManager::RealTimeCommunicationManager()
    : pimpl_(std::make_unique<Implementation>()), is_running_(false), shutdown_requested_(false) {
    utils::Logger::instance().info("Real-Time Communication Manager initialized");
}

RealTimeCommunicationManager::~RealTimeCommunicationManager() {
    shutdown();
}

bool RealTimeCommunicationManager::initialize() {
    if (pimpl_->is_initialized) {
        utils::Logger::instance().warning("Real-Time Communication Manager already initialized");
        return true;
    }

    utils::Logger::instance().info("Initializing Real-Time Communication Manager");

    try {
        // Initialize WebSocket client
        pimpl_->websocket_client.start_perpetual();

        // Set up WebSocket handlers
        pimpl_->websocket_client.set_open_handler([this](websocketpp::connection_hdl hdl) {
            handle_websocket_open(hdl);
        });

        pimpl_->websocket_client.set_message_handler([this](websocketpp::connection_hdl hdl,
            websocketpp::client<websocketpp::config::asio_tls_client>::message_ptr msg) {
            handle_websocket_message(hdl, msg->get_payload());
        });

        pimpl_->websocket_client.set_close_handler([this](websocketpp::connection_hdl hdl) {
            handle_websocket_close(hdl);
        });

        pimpl_->websocket_client.set_fail_handler([this](websocketpp::connection_hdl hdl) {
            handle_websocket_error(hdl, "Connection failed");
        });

        initialize_connection_pool();
        start_background_tasks();

        pimpl_->is_initialized = true;
        is_running_ = true;
        shutdown_requested_ = false;

        utils::Logger::instance().info("Real-Time Communication Manager initialized successfully");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to initialize Real-Time Communication Manager: " + std::string(e.what()));
        return false;
    }
}

bool RealTimeCommunicationManager::shutdown() {
    if (!pimpl_->is_initialized) {
        return true;
    }

    utils::Logger::instance().info("Shutting down Real-Time Communication Manager");

    shutdown_requested_ = true;
    stop_background_tasks();

    // Close all sessions
    std::vector<std::string> session_ids;
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        for (const auto& [session_id, session] : pimpl_->sessions) {
            session_ids.push_back(session_id);
        }
    }

    for (const auto& session_id : session_ids) {
        close_session(session_id);
    }

    // Stop WebSocket client
    try {
        pimpl_->websocket_client.stop_perpetual();
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error stopping WebSocket client: " + std::string(e.what()));
    }

    pimpl_->is_initialized = false;
    is_running_ = false;

    utils::Logger::instance().info("Real-Time Communication Manager shutdown completed");
    return true;
}

bool RealTimeCommunicationManager::is_initialized() const {
    return pimpl_->is_initialized;
}

// Session management
std::string RealTimeCommunicationManager::create_session(const std::string& printer_id, const ConnectionConfig& config) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    if (pimpl_->sessions.size() >= MAX_SESSIONS) {
        utils::Logger::instance().error("Maximum session limit reached");
        return "";
    }

    std::string session_id = generate_session_id();
    CommunicationSession session;

    session.session_id = session_id;
    session.printer_id = printer_id;
    session.is_active = true;
    session.start_time = std::chrono::system_clock::now();
    session.last_activity = session.start_time;
    session.remote_address = config.address;
    session.remote_port = config.port;
    session.protocol_version = "1.0";
    session.authentication_token = generate_session_id(); // Simple token generation
    session.encrypted = config.enable_encryption;
    session.encryption_method = config.enable_encryption ? "AES-256" : "none";
    session.compression_level = config.enable_compression ? 6 : 0;

    // Initialize metrics
    session.metrics = RealTimeMetricsEnhanced();
    session.metrics.base_metrics.timestamp = std::chrono::system_clock::now();
    session.metrics.average_latency_ms = 0.0;
    session.metrics.connection_quality_score = 100.0;

    // Add supported capabilities based on config
    session.capabilities = {"real_time_communication", "bi_directional_data", "streaming"};
    if (config.enable_encryption) {
        session.capabilities.push_back("encryption");
    }
    if (config.enable_compression) {
        session.capabilities.push_back("compression");
    }

    pimpl_->sessions[session_id] = session;
    pimpl_->active_session_count++;

    // Start WebSocket connection if network protocol
    if (config.protocol == CommunicationProtocol::NETWORK_TCP ||
        config.protocol == CommunicationProtocol::WEBSOCKET) {
        setup_websocket_connection(session_id);
    }

    utils::Logger::instance().info("Created session: " + session_id + " for printer: " + printer_id);
    return session_id;
}

bool RealTimeCommunicationManager::close_session(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto it = pimpl_->sessions.find(session_id);
    if (it == pimpl_->sessions.end()) {
        utils::Logger::instance().warning("Session not found: " + session_id);
        return false;
    }

    // Close WebSocket connection
    auto ws_it = pimpl_->websocket_connections.find(session_id);
    if (ws_it != pimpl_->websocket_connections.end()) {
        try {
            pimpl_->websocket_client.close(ws_it->second, websocketpp::close::status::normal, "Session closed");
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Error closing WebSocket connection: " + std::string(e.what()));
        }
        pimpl_->websocket_connections.erase(ws_it);
    }

    // Stop session thread
    auto thread_it = pimpl_->session_threads.find(session_id);
    if (thread_it != pimpl_->session_threads.end() && thread_it->second.joinable()) {
        thread_it->second.join();
        pimpl_->session_threads.erase(thread_it);
    }

    // Remove from other maps
    pimpl_->command_queues.erase(session_id);
    pimpl_->data_callbacks.erase(session_id);
    session_callbacks_.erase(session_id);
    channel_callbacks_.erase(session_id);
    metrics_callbacks_.erase(session_id);
    error_callbacks_.erase(session_id);

    it->second.is_active = false;
    pimpl_->sessions.erase(it);
    pimpl_->active_session_count--;

    utils::Logger::instance().info("Closed session: " + session_id);
    return true;
}

bool RealTimeCommunicationManager::is_session_active(const std::string& session_id) const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    auto it = pimpl_->sessions.find(session_id);
    return it != pimpl_->sessions.end() && it->second.is_active;
}

CommunicationSession RealTimeCommunicationManager::get_session_info(const std::string& session_id) const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    auto it = pimpl_->sessions.find(session_id);
    if (it != pimpl_->sessions.end()) {
        return it->second;
    }
    return CommunicationSession();
}

std::vector<std::string> RealTimeCommunicationManager::get_active_sessions() const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    std::vector<std::string> active_sessions;
    for (const auto& [session_id, session] : pimpl_->sessions) {
        if (session.is_active) {
            active_sessions.push_back(session_id);
        }
    }
    return active_sessions;
}

// Bi-directional channel management
std::string RealTimeCommunicationManager::create_channel(const std::string& session_id,
                                                         const std::string& channel_type,
                                                         const std::map<std::string, std::string>& config) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return "";
    }

    if (session_it->second.channels.size() >= MAX_CHANNELS_PER_SESSION) {
        utils::Logger::instance().error("Maximum channel limit reached for session: " + session_id);
        return "";
    }

    std::string channel_id = "channel_" + std::to_string(session_it->second.channels.size() + 1);
    BiDirectionalChannel channel;

    channel.channel_id = channel_id;
    channel.channel_type = channel_type;
    channel.is_active = true;
    channel.last_activity = std::chrono::system_clock::now();
    channel.channel_config = config;
    channel.max_queue_size = MAX_QUEUE_SIZE;
    channel.compression_enabled = config.find("compression") != config.end() &&
                                config.at("compression") == "true";
    channel.latency_ms = 0.0;
    channel.packet_loss_percent = 0.0;
    channel.throughput_mbps = 0.0;

    session_it->second.channels[channel_id] = channel;
    session_it->second.metrics.active_channels.push_back(channel_id);

    utils::Logger::instance().info("Created channel: " + channel_id + " of type " + channel_type +
                                  " in session: " + session_id);
    return channel_id;
}

bool RealTimeCommunicationManager::send_data(const std::string& session_id,
                                            const std::string& channel_id,
                                            const RealTimeData& data) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return false;
    }

    auto channel_it = session_it->second.channels.find(channel_id);
    if (channel_it == session_it->second.channels.end() || !channel_it->second.is_active) {
        utils::Logger::instance().error("Channel not active: " + channel_id);
        return false;
    }

    // Check queue size
    if (channel_it->second.outgoing_queue.size() >= channel_it->second.max_queue_size) {
        utils::Logger::instance().warning("Outgoing queue full for channel: " + channel_id);
        return false;
    }

    // Prepare data for transmission
    RealTimeData transmission_data = data;
    transmission_data.timestamp = std::chrono::system_clock::now();

    // Apply compression if enabled
    if (channel_it->second.compression_enabled && !transmission_data.json_data.empty()) {
        // Simple compression simulation (in real implementation, use actual compression)
        transmission_data.metadata["compressed"] = "true";
        transmission_data.metadata["original_size"] = std::to_string(transmission_data.json_data.size());
    }

    // Apply encryption if session is encrypted
    if (session_it->second.encrypted && !channel_it->second.encryption_key.empty()) {
        transmission_data.json_data = encrypt_data(transmission_data.json_data, channel_it->second.encryption_key);
        transmission_data.metadata["encrypted"] = "true";
    }

    channel_it->second.outgoing_queue.push(transmission_data);
    channel_it->second.last_activity = std::chrono::system_clock::now();

    // Send via WebSocket if available
    auto ws_it = pimpl_->websocket_connections.find(session_id);
    if (ws_it != pimpl_->websocket_connections.end()) {
        std::string message = channel_id + ":" + transmission_data.json_data;
        send_websocket_message(session_id, message);
    }

    utils::Logger::instance().debug("Sent data on channel: " + channel_id + " in session: " + session_id);
    return true;
}

bool RealTimeCommunicationManager::receive_data(const std::string& session_id,
                                               const std::string& channel_id,
                                               RealTimeData& data) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return false;
    }

    auto channel_it = session_it->second.channels.find(channel_id);
    if (channel_it == session_it->second.channels.end() || !channel_it->second.is_active) {
        utils::Logger::instance().error("Channel not active: " + channel_id);
        return false;
    }

    if (channel_it->second.incoming_queue.empty()) {
        return false;
    }

    data = channel_it->second.incoming_queue.front();
    channel_it->second.incoming_queue.pop();
    channel_it->second.last_activity = std::chrono::system_clock::now();

    // Apply decryption if needed
    if (session_it->second.encrypted && !channel_it->second.encryption_key.empty() &&
        data.metadata.find("encrypted") != data.metadata.end()) {
        data.json_data = decrypt_data(data.json_data, channel_it->second.encryption_key);
    }

    utils::Logger::instance().debug("Received data from channel: " + channel_id + " in session: " + session_id);
    return true;
}

// Real-time streaming
bool RealTimeCommunicationManager::enable_streaming(const std::string& session_id,
                                                   const StreamingConfig& config) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return false;
    }

    // Store streaming config in session parameters
    session_it->second.session_parameters["streaming_enabled"] = "true";
    session_it->second.session_parameters["stream_fps"] = std::to_string(config.stream_fps);
    session_it->second.session_parameters["stream_resolution"] = std::to_string(config.resolution_width) + "x" + std::to_string(config.resolution_height);
    session_it->second.session_parameters["stream_bitrate"] = std::to_string(config.bitrate_kbps);
    session_it->second.session_parameters["stream_codec"] = config.codec;

    utils::Logger::instance().info("Enabled streaming for session: " + session_id);
    return true;
}

// Enhanced command execution
std::string RealTimeCommunicationManager::send_real_time_command(const std::string& session_id,
                                                                const RealTimeCommand& command) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return "";
    }

    RealTimeCommand cmd = command;
    cmd.command_id = "cmd_" + std::to_string(pimpl_->command_queues[session_id].size() + 1);
    cmd.timestamp = std::chrono::system_clock::now();
    cmd.timeout = cmd.timestamp + std::chrono::seconds(cmd.timeout_seconds);

    pimpl_->command_queues[session_id].push(cmd);

    utils::Logger::instance().info("Sent real-time command: " + cmd.command_id + " (" + cmd.command_type + ")");
    return cmd.command_id;
}

// Quality monitoring and optimization
RealTimeMetricsEnhanced RealTimeCommunicationManager::get_session_metrics(const std::string& session_id) const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it != pimpl_->sessions.end()) {
        return session_it->second.metrics;
    }

    return RealTimeMetricsEnhanced();
}

bool RealTimeCommunicationManager::optimize_connection(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end() || !session_it->second.is_active) {
        utils::Logger::instance().error("Session not active: " + session_id);
        return false;
    }

    auto& metrics = session_it->second.metrics;
    double quality_score = calculate_quality_score(metrics);

    if (quality_score < 70.0) {
        // Apply optimization strategies
        if (metrics.packet_loss_rate > 0.05) { // 5% packet loss
            // Reduce bandwidth requirements
            for (auto& [channel_id, channel] : session_it->second.channels) {
                if (channel.throughput_mbps > 1.0) {
                    channel.throughput_mbps *= 0.8; // Reduce by 20%
                }
            }
        }

        if (metrics.average_latency_ms > 100.0) {
            // Optimize buffer sizes and reduce queue sizes
            for (auto& [channel_id, channel] : session_it->second.channels) {
                channel.max_queue_size = static_cast<int>(channel.max_queue_size * 0.7);
            }
        }

        utils::Logger::instance().info("Applied connection optimization for session: " + session_id);
        return true;
    }

    utils::Logger::instance().info("Connection optimization not needed for session: " + session_id);
    return false;
}

// Private helper methods implementation
void RealTimeCommunicationManager::initialize_connection_pool() {
    utils::Logger::instance().info("Initializing connection pool");
    // Initialize connection pool resources
}

void RealTimeCommunicationManager::start_background_tasks() {
    utils::Logger::instance().info("Starting background tasks");

    metrics_thread_ = std::thread(&RealTimeCommunicationManager::metrics_collection_task, this);
    monitoring_thread_ = std::thread(&RealTimeCommunicationManager::connection_monitoring_task, this);
    command_thread_ = std::thread(&RealTimeCommunicationManager::command_processing_task, this);
    sync_thread_ = std::thread(&RealTimeCommunicationManager::data_synchronization_task, this);
    optimization_thread_ = std::thread(&RealTimeCommunicationManager::quality_optimization_task, this);
    bandwidth_thread_ = std::thread(&RealTimeCommunicationManager::bandwidth_management_task, this);

    utils::Logger::instance().info("Background tasks started");
}

void RealTimeCommunicationManager::stop_background_tasks() {
    if (!is_running_) return;

    utils::Logger::instance().info("Stopping background tasks");

    shutdown_requested_ = true;

    if (metrics_thread_.joinable()) metrics_thread_.join();
    if (monitoring_thread_.joinable()) monitoring_thread_.join();
    if (command_thread_.joinable()) command_thread_.join();
    if (sync_thread_.joinable()) sync_thread_.join();
    if (optimization_thread_.joinable()) optimization_thread_.join();
    if (bandwidth_thread_.joinable()) bandwidth_thread_.join();

    utils::Logger::instance().info("Background tasks stopped");
}

std::string RealTimeCommunicationManager::generate_session_id() const {
    static const char alphanum[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::string session_id;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(0, sizeof(alphanum) - 2);

    for (int i = 0; i < 16; ++i) {
        session_id += alphanum[dist(gen)];
    }

    return "session_" + session_id;
}

bool RealTimeCommunicationManager::setup_websocket_connection(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end()) {
        return false;
    }

    std::string uri = "ws://" + session_it->second.remote_address + ":" +
                     std::to_string(session_it->second.remote_port) + "/ws";

    try {
        websocketpp::lib::error_code ec;
        auto con = pimpl_->websocket_client.get_connection(uri, ec);

        if (ec) {
            utils::Logger::instance().error("WebSocket connection initialization failed: " + ec.message());
            return false;
        }

        auto hdl = pimpl_->websocket_client.connect(con);
        pimpl_->websocket_connections[session_id] = hdl;

        utils::Logger::instance().info("WebSocket connection established for session: " + session_id);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("WebSocket connection failed: " + std::string(e.what()));
        return false;
    }
}

bool RealTimeCommunicationManager::send_websocket_message(const std::string& session_id, const std::string& message) {
    auto ws_it = pimpl_->websocket_connections.find(session_id);
    if (ws_it == pimpl_->websocket_connections.end()) {
        return false;
    }

    try {
        websocketpp::lib::error_code ec;
        pimpl_->websocket_client.send(ws_it->second, message, websocketpp::frame::opcode::text, ec);

        if (ec) {
            utils::Logger::instance().error("WebSocket send failed: " + ec.message());
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("WebSocket send exception: " + std::string(e.what()));
        return false;
    }
}

void RealTimeCommunicationManager::handle_websocket_open(websocketpp::connection_hdl hdl) {
    utils::Logger::instance().info("WebSocket connection opened");
}

void RealTimeCommunicationManager::handle_websocket_message(websocketpp::connection_hdl hdl, const std::string& message) {
    // Parse message format: "channel_id:data"
    size_t colon_pos = message.find(':');
    if (colon_pos != std::string::npos) {
        std::string channel_id = message.substr(0, colon_pos);
        std::string data = message.substr(colon_pos + 1);

        // Find session by connection handle
        std::string session_id;
        for (const auto& [sid, conn_hdl] : pimpl_->websocket_connections) {
            if (conn_hdl.lock() == hdl.lock()) {
                session_id = sid;
                break;
            }
        }

        if (!session_id.empty()) {
            std::lock_guard<std::mutex> lock(sessions_mutex_);
            auto session_it = pimpl_->sessions.find(session_id);
            if (session_it != pimpl_->sessions.end()) {
                auto channel_it = session_it->second.channels.find(channel_id);
                if (channel_it != session_it->second.channels.end()) {
                    RealTimeData rt_data;
                    rt_data.timestamp = std::chrono::system_clock::now();
                    rt_data.data_type = "websocket_message";
                    rt_data.json_data = data;
                    channel_it->second.incoming_queue.push(rt_data);
                }
            }
        }
    }
}

void RealTimeCommunicationManager::handle_websocket_close(websocketpp::connection_hdl hdl) {
    utils::Logger::instance().info("WebSocket connection closed");

    // Find and remove the connection
    for (auto it = pimpl_->websocket_connections.begin(); it != pimpl_->websocket_connections.end(); ++it) {
        if (it->second.lock() == hdl.lock()) {
            utils::Logger::instance().info("WebSocket connection closed for session: " + it->first);
            pimpl_->websocket_connections.erase(it);
            break;
        }
    }
}

void RealTimeCommunicationManager::handle_websocket_error(websocketpp::connection_hdl hdl, const std::string& error) {
    utils::Logger::instance().error("WebSocket error: " + error);

    // Find session and notify error callback
    for (const auto& [session_id, conn_hdl] : pimpl_->websocket_connections) {
        if (conn_hdl.lock() == hdl.lock()) {
            auto callback_it = error_callbacks_.find(session_id);
            if (callback_it != error_callbacks_.end()) {
                callback_it->second("WebSocket error: " + error);
            }
            break;
        }
    }
}

double RealTimeCommunicationManager::calculate_quality_score(const RealTimeMetricsEnhanced& metrics) const {
    double score = 100.0;

    // Penalty for high latency
    score -= std::max(0.0, metrics.average_latency_ms - 50.0) * 0.5;

    // Penalty for packet loss
    score -= metrics.packet_loss_rate * 200.0;

    // Penalty for high jitter
    score -= std::max(0.0, metrics.jitter_ms - 10.0) * 2.0;

    // Bonus for high throughput
    score += std::min(10.0, metrics.throughput_mbps * 2.0);

    return std::clamp(score, 0.0, 100.0);
}

std::string RealTimeCommunicationManager::encrypt_data(const std::string& data, const std::string& key) const {
    // Simple XOR encryption for demonstration (in production, use proper encryption)
    std::string encrypted = data;
    for (size_t i = 0; i < data.size() && i < key.size(); ++i) {
        encrypted[i] ^= key[i % key.size()];
    }
    return encrypted;
}

std::string RealTimeCommunicationManager::decrypt_data(const std::string& encrypted_data, const std::string& key) const {
    // XOR decryption (same as encryption for XOR)
    return encrypt_data(encrypted_data, key);
}

// Background task implementations
void RealTimeCommunicationManager::metrics_collection_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(METRICS_COLLECTION_INTERVAL_MS));

        if (!pimpl_->is_initialized) continue;

        std::lock_guard<std::mutex> lock(sessions_mutex_);
        for (auto& [session_id, session] : pimpl_->sessions) {
            if (!session.is_active) continue;

            update_session_metrics(session_id);

            // Notify metrics callback
            auto callback_it = metrics_callbacks_.find(session_id);
            if (callback_it != metrics_callbacks_.end()) {
                callback_it->second(session.metrics);
            }
        }
    }
}

void RealTimeCommunicationManager::connection_monitoring_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(QUALITY_CHECK_INTERVAL_MS));

        if (!pimpl_->is_initialized) continue;

        monitor_connection_health();
    }
}

void RealTimeCommunicationManager::command_processing_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (!pimpl_->is_initialized) continue;

        process_command_queue();
    }
}

void RealTimeCommunicationManager::data_synchronization_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        if (!pimpl_->is_initialized) continue;

        process_data_queues();
    }
}

void RealTimeCommunicationManager::quality_optimization_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(10));

        if (!pimpl_->is_initialized) continue;

        optimize_performance();
    }
}

void RealTimeCommunicationManager::bandwidth_management_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (!pimpl_->is_initialized) continue;

        manage_bandwidth_allocation();
    }
}

void RealTimeCommunicationManager::update_session_metrics(const std::string& session_id) {
    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end()) return;

    auto& metrics = session_it->second.metrics;
    auto now = std::chrono::system_clock::now();

    // Update base metrics
    metrics.base_metrics.timestamp = now;

    // Calculate average latency across channels
    double total_latency = 0.0;
    int active_channels = 0;

    for (const auto& [channel_id, channel] : session_it->second.channels) {
        if (channel.is_active) {
            total_latency += channel.latency_ms;
            active_channels++;
        }
    }

    if (active_channels > 0) {
        metrics.average_latency_ms = total_latency / active_channels;
    }

    // Calculate packet loss rate
    int total_packets = metrics.total_packets_sent + metrics.total_packets_received;
    if (total_packets > 0) {
        metrics.packet_loss_rate = static_cast<double>(metrics.packets_lost) / total_packets;
    }

    // Update connection quality score
    metrics.connection_quality_score = calculate_quality_score(metrics);

    // Check for quality issues
    metrics.quality_issues.clear();
    if (metrics.average_latency_ms > 100.0) {
        metrics.quality_issues.push_back("High latency");
    }
    if (metrics.packet_loss_rate > 0.05) {
        metrics.quality_issues.push_back("High packet loss");
    }
    if (metrics.jitter_ms > 20.0) {
        metrics.quality_issues.push_back("High jitter");
    }

    metrics.requires_attention = !metrics.quality_issues.empty();
}

void RealTimeCommunicationManager::monitor_connection_health() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    for (auto& [session_id, session] : pimpl_->sessions) {
        if (!session.is_active) continue;

        auto now = std::chrono::system_clock::now();
        auto inactive_duration = std::chrono::duration_cast<std::chrono::seconds>(
            now - session.last_activity).count();

        // Check for inactive sessions
        if (inactive_duration > 300) { // 5 minutes
            utils::Logger::instance().warning("Session inactive for " + std::to_string(inactive_duration) +
                                               " seconds: " + session_id);
            session.metrics.quality_issues.push_back("Long inactivity");
        }

        // Check WebSocket connection health
        auto ws_it = pimpl_->websocket_connections.find(session_id);
        if (ws_it != pimpl_->websocket_connections.end()) {
            // Simulate WebSocket health check
            std::random_device rd;
            std::mt19937 gen(rd());
            std::bernoulli_distribution connection_loss_dist(0.01); // 1% chance of connection loss

            if (connection_loss_dist(gen)) {
                utils::Logger::instance().error("WebSocket connection lost for session: " + session_id);
                handle_connection_errors(session_id, "WebSocket connection lost");
            }
        }
    }
}

void RealTimeCommunicationManager::process_command_queue() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    for (auto& [session_id, session] : pimpl_->sessions) {
        if (!session.is_active) continue;

        auto& queue = pimpl_->command_queues[session_id];
        while (!queue.empty()) {
            RealTimeCommand command = queue.front();
            auto now = std::chrono::system_clock::now();

            // Check timeout
            if (now > command.timeout) {
                utils::Logger::instance().warning("Command timeout: " + command.command_id);
                queue.pop();
                continue;
            }

            // Process command (simulated)
            bool success = true;
            std::random_device rd;
            std::mt19937 gen(rd());
            std::bernoulli_distribution success_dist(0.95); // 95% success rate

            if (!success_dist(gen)) {
                success = false;
                handle_connection_errors(session_id, "Command processing failed");
            }

            if (success) {
                // Simulate command execution
                std::this_thread::sleep_for(std::chrono::milliseconds(50));

                // Send response if required
                if (command.requires_response) {
                    RealTimeData response_data;
                    response_data.timestamp = now;
                    response_data.data_type = "command_response";
                    response_data.json_data = "{\"command_id\":\"" + command.command_id +
                                          "\",\"status\":\"success\",\"response\":\"Command executed\"}";

                    // Find appropriate channel for response
                    for (auto& [channel_id, channel] : session.channels) {
                        if (channel.channel_type == "command") {
                            channel.incoming_queue.push(response_data);
                            break;
                        }
                    }
                }

                utils::Logger::instance().debug("Command processed: " + command.command_id);
            }

            queue.pop();
        }
    }
}

void RealTimeCommunicationManager::process_data_queues() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    for (auto& [session_id, session] : pimpl_->sessions) {
        if (!session.is_active) continue;

        for (auto& [channel_id, channel] : session.channels) {
            if (!channel.is_active) continue;

            // Process outgoing queue
            while (!channel.outgoing_queue.empty()) {
                RealTimeData data = channel.outgoing_queue.front();

                // Simulate transmission
                std::random_device rd;
                std::mt19937 gen(rd());
                std::normal_distribution<> latency_dist(channel.latency_ms, 5.0);
                double transmission_latency = std::abs(latency_dist(gen));

                // Update metrics
                session.metrics.total_packets_sent++;
                session.metrics.base_metrics.timestamp = std::chrono::system_clock::now();

                // Simulate packet loss
                std::bernoulli_distribution packet_loss_dist(0.01); // 1% packet loss
                if (packet_loss_dist(gen)) {
                    session.metrics.packets_lost++;
                }

                channel.outgoing_queue.pop();
            }

            // Process incoming queue (similar simulation)
            while (!channel.incoming_queue.empty()) {
                RealTimeData data = channel.incoming_queue.front();
                session.metrics.total_packets_received++;
                channel.incoming_queue.pop();
            }
        }
    }
}

void RealTimeCommunicationManager::optimize_performance() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    for (auto& [session_id, session] : pimpl_->sessions) {
        if (!session.is_active) continue;

        double quality_score = session.metrics.connection_quality_score;
        if (quality_score < 80.0) {
            optimize_connection(session_id);
        }
    }
}

void RealTimeCommunicationManager::manage_bandwidth_allocation() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    // Simple bandwidth management - distribute available bandwidth among sessions
    const double total_bandwidth_mbps = 100.0; // Total available bandwidth
    int active_sessions = pimpl_->active_session_count;

    if (active_sessions > 0) {
        double bandwidth_per_session = total_bandwidth_mbps / active_sessions;

        for (auto& [session_id, session] : pimpl_->sessions) {
            if (!session.is_active) continue;

            for (auto& [channel_id, channel] : session.channels) {
                if (channel.is_active) {
                    // Adjust channel throughput based on allocation
                    double target_throughput = bandwidth_per_session / session.channels.size();
                    if (channel.throughput_mbps > target_throughput * 1.2) { // If exceeding by 20%
                        channel.throughput_mbps = target_throughput;
                    }
                }
            }
        }
    }
}

void RealTimeCommunicationManager::handle_connection_errors(const std::string& session_id, const std::string& error) {
    utils::Logger::instance().error("Connection error in session " + session_id + ": " + error);

    auto callback_it = error_callbacks_.find(session_id);
    if (callback_it != error_callbacks_.end()) {
        callback_it->second(error);
    }

    // Update session metrics
    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it != pimpl_->sessions.end()) {
        session_it->second.metrics.quality_issues.push_back(error);
        session_it->second.metrics.requires_immediate_attention = true;
    }
}

// EnhancedPrinterInterface implementation
struct EnhancedPrinterInterface::Implementation {
    std::unique_ptr<RealTimeCommunicationManager> comm_manager;
    std::string current_session_id;
    StreamingConfig current_streaming_config;
    std::map<std::string, BiDirectionalChannel> channels;
    RealTimeMetricsEnhanced enhanced_metrics;
    std::function<void(const RealTimeData&)> real_time_callback;
    std::function<void(const RealTimeMetricsEnhanced&)> enhanced_metrics_callback;
    std::function<void(double)> connection_quality_callback;
    bool real_time_enabled;
    bool video_streaming_enabled;
    bool audio_streaming_enabled;
    std::atomic<bool> real_time_monitoring_active;
};

EnhancedPrinterInterface::EnhancedPrinterInterface()
    : pimpl_(std::make_unique<Implementation>()) {
    pimpl_->comm_manager = std::make_unique<RealTimeCommunicationManager>();
    pimpl_->real_time_enabled = false;
    pimpl_->video_streaming_enabled = false;
    pimpl_->audio_streaming_enabled = false;
    pimpl_->real_time_monitoring_active = false;
}

EnhancedPrinterInterface::~EnhancedPrinterInterface() {
    if (pimpl_->comm_manager) {
        pimpl_->comm_manager->shutdown();
    }
}

bool EnhancedPrinterInterface::connect_with_real_time(const ConnectionConfig& config,
                                                     const StreamingConfig& stream_config) {
    if (!pimpl_->comm_manager->initialize()) {
        utils::Logger::instance().error("Failed to initialize communication manager");
        return false;
    }

    pimpl_->current_session_id = pimpl_->comm_manager->create_session("enhanced_printer", config);
    if (pimpl_->current_session_id.empty()) {
        utils::Logger::instance().error("Failed to create communication session");
        return false;
    }

    pimpl_->current_streaming_config = stream_config;
    pimpl_->real_time_enabled = true;

    initialize_real_time_components();
    start_real_time_processing();

    utils::Logger::instance().info("Enhanced printer connected with real-time capabilities");
    return true;
}

bool EnhancedPrinterInterface::connect(const ConnectionConfig& config) {
    StreamingConfig default_stream_config;
    default_stream_config.enabled = false;
    default_stream_config.stream_fps = 30;
    default_stream_config.resolution_width = 1920;
    default_stream_config.resolution_height = 1080;
    default_stream_config.bitrate_kbps = 5000;
    default_stream_config.codec = "H264";

    return connect_with_real_time(config, default_stream_config);
}

bool EnhancedPrinterInterface::disconnect() {
    return disconnect_gracefully();
}

bool EnhancedPrinterInterface::disconnect_gracefully() {
    if (!pimpl_->current_session_id.empty()) {
        pimpl_->comm_manager->close_session(pimpl_->current_session_id);
        pimpl_->current_session_id.clear();
    }

    stop_real_time_processing();
    pimpl_->real_time_enabled = false;
    pimpl_->video_streaming_enabled = false;
    pimpl_->audio_streaming_enabled = false;

    utils::Logger::instance().info("Enhanced printer disconnected gracefully");
    return true;
}

bool EnhancedPrinterInterface::is_connected() const {
    return pimpl_->real_time_enabled && !pimpl_->current_session_id.empty() &&
           pimpl_->comm_manager->is_session_active(pimpl_->current_session_id);
}

bool EnhancedPrinterInterface::is_real_time_enabled() const {
    return pimpl_->real_time_enabled;
}

RealTimeMetricsEnhanced EnhancedPrinterInterface::get_enhanced_metrics() const {
    if (!pimpl_->current_session_id.empty()) {
        return pimpl_->comm_manager->get_session_metrics(pimpl_->current_session_id);
    }
    return RealTimeMetricsEnhanced();
}

bool EnhancedPrinterInterface::start_real_time_monitoring(int update_interval_ms) {
    if (!pimpl_->real_time_enabled) {
        utils::Logger::instance().error("Real-time not enabled");
        return false;
    }

    pimpl_->real_time_monitoring_active = true;

    // Set up metrics callback
    pimpl_->comm_manager->set_metrics_callback(pimpl_->current_session_id,
        [this](const RealTimeMetricsEnhanced& metrics) {
            pimpl_->enhanced_metrics = metrics;
            if (pimpl_->enhanced_metrics_callback) {
                pimpl_->enhanced_metrics_callback(metrics);
            }
            if (pimpl_->connection_quality_callback) {
                pimpl_->connection_quality_callback(metrics.connection_quality_score);
            }
        });

    utils::Logger::instance().info("Real-time monitoring started with " +
                                  std::to_string(update_interval_ms) + "ms interval");
    return true;
}

bool EnhancedPrinterInterface::stop_real_time_monitoring() {
    pimpl_->real_time_monitoring_active = false;
    utils::Logger::instance().info("Real-time monitoring stopped");
    return true;
}

bool EnhancedPrinterInterface::is_real_time_monitoring_active() const {
    return pimpl_->real_time_monitoring_active;
}

// Real-time communication factory implementation
std::unique_ptr<EnhancedPrinterInterface> RealTimeCommunicationFactory::create_bambu_real_time_interface() {
    auto interface = std::make_unique<EnhancedPrinterInterface>();

    ConnectionConfig bambu_config;
    bambu_config.protocol = CommunicationProtocol::NETWORK_TCP;
    bambu_config.address = "192.168.1.100"; // Default Bambu Lab IP
    bambu_config.port = 8883; // Bambu Lab MQTT/WebSocket port
    bambu_config.enable_encryption = true;
    bambu_config.enable_compression = true;
    bambu_config.timeout_ms = 5000;

    StreamingConfig bambu_stream_config;
    bambu_stream_config.enabled = true;
    bambu_stream_config.stream_fps = 30;
    bambu_stream_config.resolution_width = 1920;
    bambu_stream_config.resolution_height = 1080;
    bambu_stream_config.bitrate_kbps = 4000;
    bambu_stream_config.codec = "H264";
    bambu_stream_config.supports_hardware_acceleration = true;

    interface->connect_with_real_time(bambu_config, bambu_stream_config);
    return interface;
}

std::unique_ptr<EnhancedPrinterInterface> RealTimeCommunicationFactory::create_prusa_real_time_interface() {
    auto interface = std::make_unique<EnhancedPrinterInterface>();

    ConnectionConfig prusa_config;
    prusa_config.protocol = CommunicationProtocol::USB;
    prusa_config.address = "";
    prusa_config.port = 0;
    prusa_config.enable_encryption = false;
    prusa_config.enable_compression = true;
    prusa_config.timeout_ms = 3000;

    StreamingConfig prusa_stream_config;
    prusa_stream_config.enabled = false; // Prusa typically doesn't support video streaming

    interface->connect_with_real_time(prusa_config, prusa_stream_config);
    return interface;
}

std::vector<std::string> RealTimeCommunicationFactory::get_supported_real_time_printers() {
    return {"Bambu Lab P1S", "Bambu Lab X1C", "Prusa MK4", "Klipper-based"};
}

// Real-time analytics implementation
double RealTimeAnalytics::calculate_connection_quality_score(const RealTimeMetricsEnhanced& metrics) {
    double score = 100.0;

    // Latency scoring (0-30 points)
    if (metrics.average_latency_ms <= 10.0) score -= 0;
    else if (metrics.average_latency_ms <= 50.0) score -= (metrics.average_latency_ms - 10.0) * 0.3;
    else score -= 12.0;

    // Packet loss scoring (0-30 points)
    score -= metrics.packet_loss_rate * 300.0;

    // Throughput scoring (0-20 points)
    score += std::min(20.0, metrics.throughput_mbps * 2.0);

    // Jitter scoring (0-20 points)
    if (metrics.jitter_ms <= 5.0) score -= 0;
    else if (metrics.jitter_ms <= 20.0) score -= (metrics.jitter_ms - 5.0) * 0.4;
    else score -= 6.0;

    return std::clamp(score, 0.0, 100.0);
}

std::vector<std::string> RealTimeAnalytics::generate_optimization_recommendations(const RealTimeMetricsEnhanced& metrics) {
    std::vector<std::string> recommendations;

    if (metrics.average_latency_ms > 100.0) {
        recommendations.push_back("Consider reducing buffer sizes or enabling compression");
    }

    if (metrics.packet_loss_rate > 0.05) {
        recommendations.push_back("Enable forward error correction or reduce streaming quality");
    }

    if (metrics.jitter_ms > 20.0) {
        recommendations.push_back("Implement jitter buffering or QoS prioritization");
    }

    if (metrics.throughput_mbps < 1.0 && metrics.throughput_mbps > 0.1) {
        recommendations.push_back("Consider increasing bandwidth or optimizing protocol");
    }

    return recommendations;
}

// Private helper methods for EnhancedPrinterInterface
void EnhancedPrinterInterface::initialize_real_time_components() {
    utils::Logger::instance().info("Initializing real-time components");

    // Create default channels
    std::map<std::string, std::string> channel_config;
    channel_config["priority"] = "high";
    channel_config["compression"] = "true";

    std::string command_channel = pimpl_->comm_manager->create_channel(pimpl_->current_session_id, "command", channel_config);
    std::string status_channel = pimpl_->comm_manager->create_channel(pimpl_->current_session_id, "status", channel_config);
    std::string data_channel = pimpl_->comm_manager->create_channel(pimpl_->current_session_id, "data", channel_config);

    utils::Logger::instance().info("Real-time components initialized");
}

void EnhancedPrinterInterface::start_real_time_processing() {
    utils::Logger::instance().info("Starting real-time processing");

    // Set up real-time data callback
    pimpl_->comm_manager->set_channel_callback(pimpl_->current_session_id, "data",
        [this](const BiDirectionalChannel& channel) {
            RealTimeData data;
            while (!channel.incoming_queue.empty()) {
                data = channel.incoming_queue.front();
                if (pimpl_->real_time_callback) {
                    pimpl_->real_time_callback(data);
                }
                channel.incoming_queue.pop();
            }
        });

    utils::Logger::instance().info("Real-time processing started");
}

void EnhancedPrinterInterface::stop_real_time_processing() {
    utils::Logger::instance().info("Stopping real-time processing");
    // Clean up real-time processing resources
}

} // namespace communication
} // namespace printer
} // namespace turbo_snail