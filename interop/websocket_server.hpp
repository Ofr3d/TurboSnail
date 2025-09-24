/**
 * @file websocket_server.hpp
 * @brief WebSocket server implementation for real-time communication
 * @author TurboSnail Development Team
 */

#pragma once

#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <map>
#include <atomic>
#include <thread>
#include <mutex>
#include <boost/asio.hpp>
#include <boost/beast.hpp>

namespace turbo_snail {

/**
 * @brief WebSocket session for client connections
 */
class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
private:
    boost::beast::websocket::stream<boost::beast::tcp_stream> ws_;
    boost::asio::strand<boost::asio::io_context::executor_type> strand_;
    std::string session_id_;
    std::function<void(const std::string&, std::shared_ptr<WebSocketSession>)> message_handler_;
    std::function<void(std::shared_ptr<WebSocketSession>)> close_handler_;

public:
    WebSocketSession(boost::asio::ip::tcp::socket socket,
                   std::function<void(const std::string&, std::shared_ptr<WebSocketSession>)> message_handler,
                   std::function<void(std::shared_ptr<WebSocketSession>)> close_handler);

    void start();
    void send(const std::string& message);
    void close();
    const std::string& get_session_id() const { return session_id_; }

private:
    void do_read();
    void do_write(std::string message);
    void on_read(boost::beast::error_code ec, std::size_t bytes_transferred);
    void on_write(boost::beast::error_code ec, std::size_t bytes_transferred);
    void on_close(boost::beast::error_code ec);
};

/**
 * @brief WebSocket message structure
 */
struct WebSocketMessage {
    std::string type;
    std::string data;
    std::string session_id;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief WebSocket server performance statistics
 */
struct WebSocketServerStats {
    size_t total_connections;
    size_t active_connections;
    size_t messages_sent;
    size_t messages_received;
    double average_message_size;
    std::chrono::system_clock::time_point start_time;
};

/**
 * @brief WebSocket server implementation
 */
class WebSocketServer {
private:
    boost::asio::io_context io_context_;
    boost::asio::ip::tcp::acceptor acceptor_;
    std::atomic<bool> running_;
    std::thread io_thread_;
    std::vector<std::shared_ptr<WebSocketSession>> sessions_;
    std::mutex sessions_mutex_;
    std::map<std::string, std::function<void(const WebSocketMessage&)>> handlers_;
    WebSocketServerStats stats_;

public:
    WebSocketServer(unsigned short port);
    ~WebSocketServer();

    bool start();
    void stop();
    bool is_running() const { return running_; }

    void broadcast(const std::string& message);
    void send_to_session(const std::string& session_id, const std::string& message);
    void register_handler(const std::string& message_type,
                         std::function<void(const WebSocketMessage&)> handler);

    WebSocketServerStats get_stats() const;
    size_t get_active_connections() const;

private:
    void do_accept();
    void remove_session(std::shared_ptr<WebSocketSession> session);
    void handle_message(const std::string& message, std::shared_ptr<WebSocketSession> session);
    void update_stats(size_t message_size);
};

/**
 * @brief Progress tracker for real-time updates
 */
class ProgressTracker {
private:
    std::mutex mutex_;
    std::map<std::string, double> file_progress_;
    std::map<std::string, double> slicing_progress_;
    std::map<std::string, std::string> status_messages_;

public:
    void update_file_progress(double progress, const std::string& filename, const std::string& status);
    void update_slicing_progress(double progress, int current_layer, int total_layers, const std::string& estimated_time);
    std::string get_progress_json() const;
    void clear_progress();
};

} // namespace turbo_snail