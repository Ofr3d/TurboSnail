#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <queue>
#include <chrono>
#include "mobile_endpoints.hpp"

namespace TurboSnail {
namespace API {

/**
 * @brief Push notification system for TurboSnail mobile ecosystem
 *
 * Provides comprehensive push notification capabilities:
 * - Cross-platform support (iOS, Android)
 * - Print status alerts and updates
 * - Error notifications and warnings
 * - System and maintenance notifications
 * - Battery and network-aware delivery
 * - Notification grouping and batching
 */
class PushNotificationSystem {
public:
    struct PushMessage {
        std::string id;
        std::string title;
        std::string body;
        std::string type; // "print_status", "error", "warning", "info", "maintenance"
        std::string category; // "print_job", "printer", "system", "update"
        std::string user_id;
        std::string device_id;
        std::map<std::string, std::string> data;
        std::string sound;
        std::string badge;
        std::string priority; // "high", "normal", "low"
        std::string icon;
        std::string image_url;
        std::map<std::string, std::string> actions;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point expires_at;
        int ttl; // Time to live in seconds
        bool is_silent;
        bool is_background;
        bool requires_ack;
        std::string correlation_id;
    };

    struct PushProvider {
        std::string name;
        std::string type; // "fcm", "apns", "web"
        bool is_enabled;
        std::string api_key;
        std::string auth_token;
        std::string endpoint_url;
        std::map<std::string, std::string> config;
        std::chrono::system_clock::time_point last_used;
        int success_count;
        int failure_count;
    };

    struct PushStats {
        int total_sent;
        int total_delivered;
        int total_failed;
        int total_opened;
        int total_dismissed;
        double avg_delivery_time;
        std::chrono::system_clock::time_point start_time;
        std::map<std::string, int> type_counts;
        std::map<std::string, int> device_counts;
    };

    struct DeliveryReceipt {
        std::string message_id;
        std::string device_id;
        std::string status; // "delivered", "failed", "opened", "dismissed"
        std::string error_message;
        std::chrono::system_clock::time_point delivered_at;
        std::chrono::system_clock::time_point opened_at;
        std::string delivery_method;
    };

    using DeliveryHandler = std::function<void(const PushMessage&, const DeliveryReceipt&)>;
    using ErrorHandler = std::function<void(const PushMessage&, const std::string&)>;

    PushNotificationSystem();
    ~PushNotificationSystem();

    // System Management
    bool initialize();
    void shutdown();
    bool is_running() const { return running_; }

    // Provider Management
    void add_provider(const PushProvider& provider);
    void remove_provider(const std::string& provider_name);
    void enable_provider(const std::string& provider_name, bool enabled);
    PushProvider get_provider(const std::string& provider_name) const;
    std::vector<PushProvider> get_providers() const;

    // Push Message Operations
    std::string send_message(const PushMessage& message);
    void send_to_user(const std::string& user_id, const PushMessage& message);
    void send_to_device(const std::string& device_id, const PushMessage& message);
    void send_to_topic(const std::string& topic, const PushMessage& message);
    void broadcast(const PushMessage& message);

    // Print-specific Notifications
    void send_print_job_started(const std::string& user_id, const std::string& job_id, const std::string& model_name);
    void send_print_job_completed(const std::string& user_id, const std::string& job_id, const std::string& model_name);
    void send_print_job_failed(const std::string& user_id, const std::string& job_id, const std::string& error_message);
    void send_print_job_paused(const std::string& user_id, const std::string& job_id, const std::string& reason);
    void send_print_progress_update(const std::string& user_id, const std::string& job_id, double progress, const std::string& status);
    void send_printer_error(const std::string& user_id, const std::string& printer_id, const std::string& error);
    void send_printer_offline(const std::string& user_id, const std::string& printer_id);
    void send_low_filament_warning(const std::string& user_id, const std::string& printer_id, double remaining_percent);
    void send_print_time_estimate(const std::string& user_id, const std::string& job_id, double estimated_time);

    // System Notifications
    void send_system_update_available(const std::string& user_id, const std::string& version, const std::string& changelog);
    void send_maintenance_reminder(const std::string& user_id, const std::string& printer_id, const std::string& maintenance_type);
    void send_backup_completed(const std::string& user_id, const std::string& backup_location);
    void send_storage_warning(const std::string& user_id, double storage_used, double storage_total);

    // Notification Management
    void cancel_message(const std::string& message_id);
    void cancel_user_messages(const std::string& user_id);
    void cancel_device_messages(const std::string& device_id);
    std::vector<PushMessage> get_pending_messages(const std::string& user_id) const;
    std::vector<PushMessage> get_message_history(const std::string& user_id, int limit = 50) const;

    // Delivery Tracking
    void mark_delivered(const DeliveryReceipt& receipt);
    void mark_opened(const DeliveryReceipt& receipt);
    void mark_failed(const DeliveryReceipt& receipt);
    std::vector<DeliveryReceipt> get_delivery_receipts(const std::string& message_id) const;
    double get_delivery_rate(const std::string& user_id) const;
    double get_open_rate(const std::string& user_id) const;

    // Statistics and Monitoring
    PushStats get_stats() const;
    void reset_stats();
    std::map<std::string, int> get_type_counts() const;
    std::map<std::string, int> get_device_counts() const;
    std::vector<std::string> get_active_topics() const;

    // Event Handlers
    void set_delivery_handler(DeliveryHandler handler) { delivery_handler_ = handler; }
    void set_error_handler(ErrorHandler handler) { error_handler_ = handler; }

    // Topic Management
    void subscribe_to_topic(const std::string& user_id, const std::string& topic);
    void unsubscribe_from_topic(const std::string& user_id, const std::string& topic);
    std::vector<std::string> get_user_topics(const std::string& user_id) const;
    std::vector<std::string> get_topic_subscribers(const std::string& topic) const;

    // Message Scheduling
    void schedule_message(const PushMessage& message, const std::chrono::system_clock::time_point& send_time);
    void cancel_scheduled_message(const std::string& message_id);
    std::vector<PushMessage> get_scheduled_messages() const;

    // Message Batching
    void enable_batching(bool enabled);
    void set_batch_interval(int interval_seconds);
    void set_batch_size(int max_size);

    // Notification Preferences
    void set_user_preferences(const std::string& user_id, const std::map<std::string, bool>& preferences);
    bool get_user_preference(const std::string& user_id, const std::string& preference_key) const;
    bool should_send_notification(const std::string& user_id, const PushMessage& message) const;

    // Do Not Disturb
    void set_dnd_schedule(const std::string& user_id, const std::string& start_time, const std::string& end_time);
    bool is_dnd_active(const std::string& user_id) const;

private:
    // Core System
    std::atomic<bool> running_;
    std::thread sender_thread_;
    std::thread scheduler_thread_;
    std::thread cleanup_thread_;

    // Providers
    std::map<std::string, PushProvider> providers_;
    mutable std::mutex providers_mutex_;

    // Message Storage
    std::map<std::string, PushMessage> pending_messages_;
    std::map<std::string, PushMessage> scheduled_messages_;
    std::map<std::string, std::vector<DeliveryReceipt>> delivery_receipts_;
    mutable std::mutex messages_mutex_;

    // User Data
    std::map<std::string, std::vector<std::string>> user_messages_;
    std::map<std::string, std::map<std::string, bool>> user_preferences_;
    std::map<std::string, std::vector<std::string>> user_topics_;
    std::map<std::string, std::pair<std::string, std::string>> user_dnd_schedule_;
    mutable std::mutex user_mutex_;

    // Topics
    std::map<std::string, std::vector<std::string>> topic_subscribers_;
    mutable std::mutex topics_mutex_;

    // Statistics
    mutable std::mutex stats_mutex_;
    PushStats stats_;

    // Configuration
    bool batching_enabled_;
    int batch_interval_;
    int batch_size_;
    mutable std::mutex config_mutex_;

    // Event Handlers
    DeliveryHandler delivery_handler_;
    ErrorHandler error_handler_;

    // Thread Management
    void sender_loop();
    void scheduler_loop();
    void cleanup_loop();

    // Message Processing
    void process_message(const PushMessage& message);
    void send_via_provider(const PushProvider& provider, const PushMessage& message, const std::string& target);
    void handle_delivery_receipt(const PushMessage& message, const DeliveryReceipt& receipt);
    void handle_error(const PushMessage& message, const std::string& error);

    // Provider-specific Implementation
    bool send_via_fcm(const PushProvider& provider, const PushMessage& message, const std::string& target);
    bool send_via_apns(const PushProvider& provider, const PushMessage& message, const std::string& target);
    bool send_via_web(const PushProvider& provider, const PushMessage& message, const std::string& target);

    // Utility Functions
    std::string generate_message_id() const;
    std::string get_current_timestamp() const;
    bool is_message_expired(const PushMessage& message) const;
    bool should_batch_message(const PushMessage& message) const;
    std::vector<PushMessage> batch_messages(const std::vector<PushMessage>& messages) const;
    std::string format_message_for_platform(const PushMessage& message, const std::string& platform) const;
    std::map<std::string, std::string> get_default_user_preferences() const;
    bool is_time_in_range(const std::string& time_str, const std::string& start_time, const std::string& end_time) const;

    // HTTP Operations
    std::string send_http_request(const std::string& url, const std::string& method, const std::map<std::string, std::string>& headers, const std::string& body);
    std::map<std::string, std::string> parse_http_response(const std::string& response) const;

    // Configuration
    static const int MAX_RETRY_ATTEMPTS = 3;
    static const int DEFAULT_TTL = 24 * 60 * 60; // 24 hours
    static const int CLEANUP_INTERVAL = 300; // 5 minutes
    static const int SCHEDULER_CHECK_INTERVAL = 60; // 1 minute
    static const int DEFAULT_BATCH_INTERVAL = 30; // 30 seconds
    static const int DEFAULT_BATCH_SIZE = 10;
};

// Predefined notification types
namespace NotificationTypes {
    static const std::string PRINT_JOB_STARTED = "print_job_started";
    static const std::string PRINT_JOB_COMPLETED = "print_job_completed";
    static const std::string PRINT_JOB_FAILED = "print_job_failed";
    static const std::string PRINT_JOB_PAUSED = "print_job_paused";
    static const std::string PRINT_PROGRESS = "print_progress";
    static const std::string PRINTER_ERROR = "printer_error";
    static const std::string PRINTER_OFFLINE = "printer_offline";
    static const std::string LOW_FILAMENT = "low_filament";
    static const std::string PRINT_TIME_ESTIMATE = "print_time_estimate";
    static const std::string SYSTEM_UPDATE = "system_update";
    static const std::string MAINTENANCE_REMINDER = "maintenance_reminder";
    static const std::string BACKUP_COMPLETED = "backup_completed";
    static const std::string STORAGE_WARNING = "storage_warning";
}

// Global instance
extern std::unique_ptr<PushNotificationSystem> g_push_notifications;

} // namespace API
} // namespace TurboSnail