#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <chrono>
#include "rest_api_framework.hpp"

namespace TurboSnail {
namespace API {

/**
 * @brief Real-time synchronization system for mobile ecosystem
 *
 * Provides WebSocket-based real-time communication between:
 * - Desktop TurboSnail application
 * - Mobile apps
 * - Multiple clients
 * - Printer status updates
 * - Print job progress
 * - Settings synchronization
 */
class RealtimeSyncSystem {
public:
    struct WebSocketClient {
        std::string id;
        std::string client_type; // "mobile", "desktop", "web"
        std::string user_id;
        std::string device_id;
        std::chrono::system_clock::time_point connected_at;
        std::chrono::system_clock::time_point last_activity;
        std::map<std::string, std::string> subscriptions;
        bool is_authenticated;
        std::string auth_token;
    };

    struct SyncMessage {
        std::string id;
        std::string type;
        std::string subtype;
        std::string target; // "broadcast", "user", "device", "client"
        std::string target_id;
        std::string data;
        std::string sender_id;
        std::chrono::system_clock::time_point timestamp;
        int priority; // 0=low, 1=normal, 2=high, 3=critical
        bool requires_ack;
        std::string correlation_id;
    };

    struct SyncStats {
        size_t total_connections;
        size_t mobile_connections;
        size_t desktop_connections;
        size_t messages_sent;
        size_t messages_received;
        size_t errors;
        double avg_response_time;
        std::chrono::system_clock::time_point start_time;
    };

    struct PushNotification {
        std::string id;
        std::string user_id;
        std::string device_id;
        std::string title;
        std::string message;
        std::string type; // "print_status", "error", "warning", "info"
        std::string data;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point expires_at;
        bool is_sent;
        bool is_delivered;
        int retry_count;
    };

    using MessageHandler = std::function<void(const WebSocketClient&, const SyncMessage&)>;
    using ConnectionHandler = std::function<void(const WebSocketClient&)>;
    using DisconnectHandler = std::function<void(const WebSocketClient&)>;
    using AuthHandler = std::function<bool(const WebSocketClient&, const std::string&)>;

    RealtimeSyncSystem();
    ~RealtimeSyncSystem();

    // System Management
    bool initialize(int port = 8081);
    void shutdown();
    bool is_running() const { return running_; }

    // Connection Management
    std::string add_client(const WebSocketClient& client);
    void remove_client(const std::string& client_id);
    void update_client_activity(const std::string& client_id);
    std::vector<WebSocketClient> get_connected_clients() const;
    WebSocketClient get_client(const std::string& client_id) const;

    // Authentication
    void set_auth_handler(AuthHandler handler) { auth_handler_ = handler; }
    void authenticate_client(const std::string& client_id, const std::string& token);
    bool is_client_authenticated(const std::string& client_id) const;

    // Subscription Management
    void subscribe(const std::string& client_id, const std::string& channel);
    void unsubscribe(const std::string& client_id, const std::string& channel);
    void unsubscribe_all(const std::string& client_id);
    std::vector<std::string> get_subscriptions(const std::string& client_id) const;
    std::vector<std::string> get_subscribers(const std::string& channel) const;

    // Message Sending
    bool send_message(const std::string& client_id, const SyncMessage& message);
    bool broadcast(const SyncMessage& message);
    bool send_to_channel(const std::string& channel, const SyncMessage& message);
    bool send_to_user(const std::string& user_id, const SyncMessage& message);
    bool send_to_device(const std::string& device_id, const SyncMessage& message);

    // Real-time Data Updates
    void update_printer_status(const std::string& printer_id, const RestAPIFramework::PrinterStatus& status);
    void update_print_progress(const std::string& job_id, double progress, const std::string& status);
    void send_print_notification(const std::string& user_id, const std::string& type, const std::string& message);
    void sync_settings(const std::string& user_id, const std::map<std::string, std::string>& settings);

    // Push Notifications
    void send_push_notification(const PushNotification& notification);
    void send_push_to_user(const std::string& user_id, const std::string& title, const std::string& message, const std::string& type = "info");
    void send_push_to_device(const std::string& device_id, const std::string& title, const std::string& message, const std::string& type = "info");
    std::vector<PushNotification> get_pending_notifications() const;

    // Event Handlers
    void set_message_handler(MessageHandler handler) { message_handler_ = handler; }
    void set_connection_handler(ConnectionHandler handler) { connection_handler_ = handler; }
    void set_disconnect_handler(DisconnectHandler handler) { disconnect_handler_ = handler; }

    // Statistics and Monitoring
    SyncStats get_stats() const;
    void reset_stats();
    std::vector<std::string> get_active_channels() const;

    // Message Queue Management
    void process_message_queue();
    void queue_message(const SyncMessage& message);
    void clear_queue();

    // Device Synchronization
    void sync_device_state(const std::string& device_id, const std::map<std::string, std::string>& state);
    void request_device_sync(const std::string& device_id);
    std::map<std::string, std::string> get_device_state(const std::string& device_id) const;

    // Cross-device Communication
    void forward_message(const std::string& from_client, const std::string& to_client, const SyncMessage& message);
    void create_group(const std::string& group_id, const std::vector<std::string>& client_ids);
    void send_to_group(const std::string& group_id, const SyncMessage& message);
    void remove_from_group(const std::string& group_id, const std::string& client_id);

    // Persistence and Recovery
    void save_state(const std::string& filename);
    void load_state(const std::string& filename);
    void backup_connections();

private:
    // Core System
    std::atomic<bool> running_;
    int port_;
    std::thread server_thread_;
    std::thread message_processor_thread_;
    std::thread cleanup_thread_;

    // Client Management
    std::map<std::string, WebSocketClient> clients_;
    mutable std::mutex clients_mutex_;

    // Channel Management
    std::map<std::string, std::vector<std::string>> channels_;
    mutable std::mutex channels_mutex_;

    // Message Queue
    std::queue<SyncMessage> message_queue_;
    mutable std::mutex queue_mutex_;
    std::condition_variable queue_condition_;

    // Push Notifications
    std::vector<PushNotification> push_notifications_;
    mutable std::mutex push_mutex_;

    // Device State
    std::map<std::string, std::map<std::string, std::string>> device_states_;
    mutable std::mutex device_mutex_;

    // Groups
    std::map<std::string, std::vector<std::string>> groups_;
    mutable std::mutex groups_mutex_;

    // Statistics
    mutable std::mutex stats_mutex_;
    SyncStats stats_;

    // Event Handlers
    MessageHandler message_handler_;
    ConnectionHandler connection_handler_;
    DisconnectHandler disconnect_handler_;
    AuthHandler auth_handler_;

    // Server Management
    void server_loop();
    void message_processor_loop();
    void cleanup_loop();

    // Message Processing
    void process_message(const WebSocketClient& client, const SyncMessage& message);
    void handle_client_message(const WebSocketClient& client, const std::string& raw_message);
    void handle_subscription_request(const WebSocketClient& client, const std::string& channel, bool subscribe);
    void handle_sync_request(const WebSocketClient& client, const std::string& data_type);
    void handle_device_state_update(const WebSocketClient& client, const std::map<std::string, std::string>& state);

    // Utility Functions
    std::string generate_client_id() const;
    std::string generate_message_id() const;
    std::string generate_notification_id() const;
    std::string get_current_timestamp() const;
    bool is_client_connected(const std::string& client_id) const;
    void cleanup_inactive_clients();
    void retry_failed_notifications();

    // Message Serialization
    std::string serialize_message(const SyncMessage& message) const;
    SyncMessage deserialize_message(const std::string& raw_message) const;
    std::string serialize_client(const WebSocketClient& client) const;
    std::string serialize_notification(const PushNotification& notification) const;

    // Configuration
    static const int MAX_CLIENTS = 1000;
    static const int MAX_MESSAGE_SIZE = 1024 * 1024; // 1MB
    static const int MAX_QUEUE_SIZE = 10000;
    static const int CLIENT_TIMEOUT = 300; // 5 minutes
    static const int CLEANUP_INTERVAL = 60; // 1 minute
    static const int MAX_RETRY_ATTEMPTS = 3;
    static const int PING_INTERVAL = 30; // 30 seconds
};

// Message Types
namespace MessageTypes {
    static const std::string PRINTER_STATUS = "printer_status";
    static const std::string PRINT_PROGRESS = "print_progress";
    static const std::string PRINT_NOTIFICATION = "print_notification";
    static const std::string SETTINGS_SYNC = "settings_sync";
    static const std::string DEVICE_STATE = "device_state";
    static const std::string USER_MESSAGE = "user_message";
    static const std::string SYSTEM_MESSAGE = "system_message";
    static const std::string ERROR_MESSAGE = "error_message";
    static const std::string ACKNOWLEDGMENT = "acknowledgment";
    static const std::string PING = "ping";
    static const std::string PONG = "pong";
}

// Channels
namespace Channels {
    static const std::string PRINTER_UPDATES = "printer_updates";
    static const std::string PRINT_JOBS = "print_jobs";
    static const std::string SETTINGS = "settings";
    static const std::string NOTIFICATIONS = "notifications";
    static const std::string DEVICE_SYNC = "device_sync";
    static const std::string SYSTEM = "system";
}

// Global instance
extern std::unique_ptr<RealtimeSyncSystem> g_realtime_sync;

} // namespace API
} // namespace TurboSnail