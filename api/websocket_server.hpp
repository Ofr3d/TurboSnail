/**
 * @file websocket_server.hpp
 * @brief Real-time WebSocket server for React UI integration
 * @author TurboSnail Real-time Integration Specialist
 */

#pragma once

#include <memory>
#include <string>
#include <functional>
#include <unordered_map>
#include <queue>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/json.hpp>

namespace turbo_snail {

/**
 * @brief WebSocket message types for real-time communication
 */
enum class MessageType {
    FILE_PROGRESS,           // File loading progress updates
    SLICING_PROGRESS,        // Real-time slicing progress  
    MODEL_UPDATE,            // 3D model manipulation updates
    SETTINGS_VALIDATE,       // Parameter validation results
    PRINTER_STATUS,          // Live printer monitoring
    PARAMETER_UPDATE,        // Dynamic parameter changes
    ERROR_NOTIFICATION,      // Error messages
    SUCCESS_NOTIFICATION,    // Success confirmations
    PING,                    // Heartbeat/keepalive
    PONG                     // Heartbeat response
};

/**
 * @brief WebSocket message structure for JSON serialization
 */
struct WebSocketMessage {
    MessageType type;
    boost::json::object data;
    std::chrono::system_clock::time_point timestamp;
    std::string id;  // For request/response correlation
    
    WebSocketMessage(MessageType msg_type, boost::json::object msg_data = {}, 
                     const std::string& msg_id = "")
        : type(msg_type), data(std::move(msg_data)), 
          timestamp(std::chrono::system_clock::now()), id(msg_id) {}
    
    boost::json::object to_json() const;
    static std::optional<WebSocketMessage> from_json(const std::string& json_str);
};

/**
 * @brief WebSocket session for individual client connections
 */
class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
private:
    boost::beast::websocket::stream<boost::beast::tcp_stream> ws_;
    boost::beast::flat_buffer buffer_;
    std::queue<std::string> write_queue_;
    std::mutex write_mutex_;
    std::string session_id_;
    std::atomic<bool> is_connected_{true};
    
    std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> message_handler_;
    std::function<void(const std::string&)> disconnect_handler_;
    
public:
    explicit WebSocketSession(boost::asio::ip::tcp::socket&& socket);
    
    void run();
    void send_message(const WebSocketMessage& message);
    void send_json(const std::string& json_str);
    void close();
    
    const std::string& get_session_id() const { return session_id_; }
    bool is_connected() const { return is_connected_.load(); }
    
    void set_message_handler(std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> handler) {
        message_handler_ = std::move(handler);
    }
    
    void set_disconnect_handler(std::function<void(const std::string&)> handler) {
        disconnect_handler_ = std::move(handler);
    }

private:
    void on_accept(boost::beast::error_code ec);
    void do_read();
    void on_read(boost::beast::error_code ec, std::size_t bytes_transferred);
    void do_write();
    void on_write(boost::beast::error_code ec, std::size_t bytes_transferred);
    
    std::string generate_session_id();
};

/**
 * @brief High-performance WebSocket server for real-time updates
 * 
 * Features:
 * - <50ms latency for parameter updates
 * - Real-time progress streaming at 10Hz
 * - Automatic reconnection handling
 * - Memory-efficient message queuing
 * - Thread-safe multi-client support
 */
class WebSocketServer {
private:
    boost::asio::io_context ioc_;
    boost::asio::ip::tcp::acceptor acceptor_;
    std::unordered_map<std::string, std::shared_ptr<WebSocketSession>> sessions_;
    std::mutex sessions_mutex_;
    std::thread server_thread_;
    std::atomic<bool> running_{false};
    
    // Performance monitoring
    std::atomic<uint64_t> messages_sent_{0};
    std::atomic<uint64_t> messages_received_{0};
    std::chrono::steady_clock::time_point start_time_;
    
    // Message handlers
    std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> message_handler_;
    
public:
    explicit WebSocketServer(uint16_t port = 8080);
    ~WebSocketServer();
    
    // Server lifecycle
    bool start();
    void stop();
    bool is_running() const { return running_.load(); }
    
    // Message broadcasting
    void broadcast_message(const WebSocketMessage& message);
    void send_to_session(const std::string& session_id, const WebSocketMessage& message);
    
    // Progress updates (optimized for real-time)
    void send_file_progress(double progress, const std::string& filename, const std::string& status);
    void send_slicing_progress(double progress, int current_layer, int total_layers, 
                              const std::string& estimated_time);
    void send_model_update(const boost::json::object& model_data);
    void send_settings_validation(const boost::json::object& validation_result);
    void send_printer_status(const boost::json::object& printer_data);
    
    // Performance monitoring
    struct PerformanceStats {
        uint64_t messages_sent;
        uint64_t messages_received;
        size_t active_sessions;
        std::chrono::milliseconds uptime;
        double messages_per_second;
    };
    
    PerformanceStats get_performance_stats() const;
    
    // Event handlers
    void set_message_handler(std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> handler) {
        message_handler_ = std::move(handler);
    }
    
private:
    void do_accept();
    void on_accept(boost::beast::error_code ec, boost::asio::ip::tcp::socket socket);
    void on_session_disconnect(const std::string& session_id);
    void cleanup_disconnected_sessions();
    
    // Message handlers
    void handle_incoming_message(const WebSocketMessage& message, std::shared_ptr<WebSocketSession> session);
    
    // Performance optimization
    void start_heartbeat_timer();
    void send_heartbeat();
};

/**
 * @brief Real-time progress tracker with automatic batching
 * 
 * Optimizes performance by batching frequent updates and maintaining
 * smooth progress indication for the UI.
 */
class ProgressTracker {
private:
    std::shared_ptr<WebSocketServer> server_;
    std::mutex progress_mutex_;
    
    struct ProgressState {
        double progress = 0.0;
        std::string operation;
        std::string details;
        std::chrono::steady_clock::time_point last_update;
        bool dirty = false;
    };
    
    ProgressState file_progress_;
    ProgressState slicing_progress_;
    
    std::thread update_thread_;
    std::atomic<bool> running_{false};
    
    // Performance tuning
    static constexpr std::chrono::milliseconds UPDATE_INTERVAL{100}; // 10Hz update rate
    static constexpr std::chrono::milliseconds MIN_UPDATE_INTERVAL{20}; // Max 50Hz for critical updates
    
public:
    explicit ProgressTracker(std::shared_ptr<WebSocketServer> server);
    ~ProgressTracker();
    
    void start();
    void stop();
    
    // File loading progress
    void update_file_progress(double progress, const std::string& filename, const std::string& status = "");
    
    // Slicing progress  
    void update_slicing_progress(double progress, int current_layer, int total_layers, 
                                const std::string& estimated_time = "");
    
    // Immediate updates (for critical changes)
    void send_immediate_update(const WebSocketMessage& message);
    
private:
    void update_loop();
    void send_pending_updates();
};

} // namespace turbo_snail