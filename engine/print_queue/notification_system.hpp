/**
 * @file notification_system.hpp
 * @brief NotificationSystem for email/SMS alerts and real-time updates
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Notification Configuration
// =============================================================================

/**
 * @brief Notification system configuration
 */
struct NotificationConfig {
    // General settings
    bool enabled = true;
    std::chrono::seconds quiet_hours_start{22, 0};  // 10 PM
    std::chrono::seconds quiet_hours_end{7, 0};   // 7 AM
    bool respect_quiet_hours = true;
    int max_notifications_per_hour = 10;

    // Email settings
    struct EmailConfig {
        bool enabled = true;
        std::string smtp_server = "smtp.gmail.com";
        int smtp_port = 587;
        std::string username;
        std::string password;
        std::string from_address;
        bool use_ssl = true;
        std::chrono::seconds timeout{30};
    } email;

    // SMS settings
    struct SMSConfig {
        bool enabled = false;
        std::string provider;  // twilio, aws_sns, etc.
        std::string api_key;
        std::string api_secret;
        std::string from_number;
        std::chrono::seconds timeout{30};
    } sms;

    // Push notifications
    struct PushConfig {
        bool enabled = true;
        std::string service_url;
        std::string api_key;
        std::map<std::string, std::string> device_tokens;
    } push;

    // Webhook settings
    struct WebhookConfig {
        bool enabled = true;
        std::string endpoint_url;
        std::string secret_key;
        std::map<std::string, std::string> headers;
        std::chrono::seconds timeout{10};
    } webhook;

    // Desktop notifications
    struct DesktopConfig {
        bool enabled = true;
        std::string app_name = "TurboSnail";
        std::string app_icon;
        bool sound_enabled = true;
    } desktop;
};

// =============================================================================
// Notification Template System
// =============================================================================

/**
 * @brief Notification template
 */
struct NotificationTemplate {
    std::string name;
    std::string subject;
    std::string body;
    std::map<std::string, std::string> default_variables;
    std::string content_type = "text/plain";
};

/**
 * @brief Template variable substitution
 */
class TemplateEngine {
public:
    static std::string render_template(const std::string& template_text,
                                      const std::map<std::string, std::string>& variables);
    static std::map<std::string, std::string> get_job_variables(const PrintJob& job);
    static std::map<std::string, std::string> get_queue_variables(const QueueStatistics& stats);
    static std::map<std::string, std::string> get_system_variables();
};

// =============================================================================
// Notification Classes
// =============================================================================

/**
 * @brief Base notification class
 */
class Notification {
public:
    std::string id;
    std::string type;  // email, sms, push, webhook, desktop
    std::string recipient;
    std::string subject;
    std::string body;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point send_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_sent = false;
    bool is_failed = false;
    std::string failure_reason;
    int retry_count = 0;
    int max_retries = 3;
    std::string job_id;
    NotificationType notification_type = NotificationType::EMAIL;
    std::map<std::string, std::string> metadata;
};

// =============================================================================
// Notification Providers
// =============================================================================

/**
 * @brief Email notification provider
 */
class EmailProvider {
public:
    bool initialize(const NotificationConfig::EmailConfig& config);
    bool send_notification(const Notification& notification);
    bool test_connection();
    std::string get_provider_name() const { return "email"; }

private:
    NotificationConfig::EmailConfig config_;
    bool send_email_smtp(const Notification& notification);
    bool validate_email_address(const std::string& email);
};

/**
 * @brief SMS notification provider
 */
class SMSProvider {
public:
    bool initialize(const NotificationConfig::SMSConfig& config);
    bool send_notification(const Notification& notification);
    bool test_connection();
    std::string get_provider_name() const { return "sms"; }

private:
    NotificationConfig::SMSConfig config_;
    bool send_sms_twilio(const Notification& notification);
    bool send_sms_aws_sns(const Notification& notification);
    bool validate_phone_number(const std::string& phone);
};

/**
 * @brief Push notification provider
 */
class PushProvider {
public:
    bool initialize(const NotificationConfig::PushConfig& config);
    bool send_notification(const Notification& notification);
    bool test_connection();
    std::string get_provider_name() const { return "push"; }

private:
    NotificationConfig::PushConfig config_;
    bool send_push_fcm(const Notification& notification);
    bool send_push_apns(const Notification& notification);
};

/**
 * @brief Webhook notification provider
 */
class WebhookProvider {
public:
    bool initialize(const NotificationConfig::WebhookConfig& config);
    bool send_notification(const Notification& notification);
    bool test_connection();
    std::string get_provider_name() const { return "webhook"; }

private:
    NotificationConfig::WebhookConfig config_;
    bool send_webhook_http(const Notification& notification);
    std::string create_webhook_payload(const Notification& notification);
};

/**
 * @brief Desktop notification provider
 */
class DesktopProvider {
public:
    bool initialize(const NotificationConfig::DesktopConfig& config);
    bool send_notification(const Notification& notification);
    bool test_connection();
    std::string get_provider_name() const { return "desktop"; }

private:
    NotificationConfig::DesktopConfig config_;
    bool show_windows_notification(const Notification& notification);
    bool show_macos_notification(const Notification& notification);
    bool show_linux_notification(const Notification& notification);
};

// =============================================================================
// Main Notification System
// =============================================================================

/**
 * @brief Comprehensive notification system for print queue
 *
 * Features:
 * - Multi-channel notifications (email, SMS, push, webhook, desktop)
 * - Template-based messaging with variable substitution
 * - Quiet hours and rate limiting
 * - Retry logic and failure handling
 * - Real-time delivery tracking
 * - Comprehensive logging and analytics
 */
class NotificationSystem {
public:
    static NotificationSystem& instance();

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    bool initialize(const NotificationConfig& config = NotificationConfig());
    void shutdown();
    bool is_running() const;

    // =============================================================================
    // Notification Management
    // =============================================================================

    /**
     * @brief Send immediate notification
     * @param recipient Target recipient
     * @param subject Notification subject
     * @param body Notification body
     * @param type Notification type
     * @param job_id Associated job ID (optional)
     * @return Notification ID
     */
    std::string send_notification(const std::string& recipient,
                                 const std::string& subject,
                                 const std::string& body,
                                 NotificationType type = NotificationType::EMAIL,
                                 const std::string& job_id = "");

    /**
     * @brief Send notification from template
     * @param template_name Template name
     * @param recipient Target recipient
     * @param variables Template variables
     * @param type Notification type
     * @param job_id Associated job ID (optional)
     * @return Notification ID
     */
    std::string send_templated_notification(const std::string& template_name,
                                           const std::string& recipient,
                                           const std::map<std::string, std::string>& variables,
                                           NotificationType type = NotificationType::EMAIL,
                                           const std::string& job_id = "");

    /**
     * @brief Schedule delayed notification
     * @param notification Notification to schedule
     * @param delay Delay before sending
     * @return Notification ID
     */
    std::string schedule_notification(const Notification& notification,
                                    const std::chrono::seconds& delay);

    /**
     * @brief Send job-related notification
     * @param job Job to send notification for
     * @param event_type Job event type
     * @return List of notification IDs sent
     */
    std::vector<std::string> send_job_notification(const PrintJob& job,
                                                   const std::string& event_type);

    /**
     * @brief Send queue-related notification
     * @param stats Queue statistics
     * @param event_type Queue event type
     * @return List of notification IDs sent
     */
    std::vector<std::string> send_queue_notification(const QueueStatistics& stats,
                                                    const std::string& event_type);

    // =============================================================================
    // Template Management
    // =============================================================================

    /**
     * @brief Add notification template
     * @param template_data Template data
     * @return True if template was added
     */
    bool add_template(const NotificationTemplate& template_data);

    /**
     * @brief Get notification template
     * @param name Template name
     * @return Template (empty if not found)
     */
    NotificationTemplate get_template(const std::string& name) const;

    /**
     * @brief Remove notification template
     * @param name Template name
     * @return True if template was removed
     */
    bool remove_template(const std::string& name);

    /**
     * @brief List all available templates
     */
    std::vector<std::string> list_templates() const;

    // =============================================================================
    // Recipient Management
    // =============================================================================

    /**
     * @brief Add notification recipient
     * @param recipient_id Unique recipient identifier
     * @param email Email address
     * @param phone Phone number (optional)
     * @param preferences Notification preferences
     * @return True if recipient was added
     */
    bool add_recipient(const std::string& recipient_id,
                      const std::string& email,
                      const std::string& phone = "",
                      const std::map<NotificationType, bool>& preferences = {});

    /**
     * @brief Update recipient preferences
     * @param recipient_id Recipient ID
     * @param preferences New preferences
     * @return True if preferences were updated
     */
    bool update_recipient_preferences(const std::string& recipient_id,
                                      const std::map<NotificationType, bool>& preferences);

    /**
     * @brief Remove recipient
     * @param recipient_id Recipient ID
     * @return True if recipient was removed
     */
    bool remove_recipient(const std::string& recipient_id);

    /**
     * @brief Get recipient information
     */
    struct RecipientInfo {
        std::string id;
        std::string email;
        std::string phone;
        std::map<NotificationType, bool> preferences;
        std::chrono::system_clock::time_point created_at;
        bool is_active = true;
    };

    RecipientInfo get_recipient(const std::string& recipient_id) const;

    // =============================================================================
    // Configuration and Monitoring
    // =============================================================================

    void update_config(const NotificationConfig& config);
    NotificationConfig get_config() const;

    struct NotificationStats {
        size_t total_sent = 0;
        size_t total_failed = 0;
        size_t emails_sent = 0;
        size_t sms_sent = 0;
        size_t push_sent = 0;
        size_t webhooks_sent = 0;
        size_t desktop_sent = 0;
        double avg_delivery_time_ms = 0.0;
        std::map<std::string, size_t> template_usage;
        std::chrono::system_clock::time_point last_notification;
    };

    NotificationStats get_statistics() const;

    /**
     * @brief Get notification delivery status
     * @param notification_id Notification ID
     * @return Delivery status and metadata
     */
    std::map<std::string, std::string> get_notification_status(const std::string& notification_id) const;

    /**
     * @brief Get recent notifications
     * @param limit Maximum number to return
     * @return List of recent notifications
     */
    std::vector<Notification> get_recent_notifications(size_t limit = 50) const;

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @brief Test notification delivery
     * @param type Notification type to test
     * @param recipient Test recipient
     * @return Test result
     */
    bool test_notification_delivery(NotificationType type, const std::string& recipient);

    /**
     * @brief Set quiet hours
     * @param start Quiet hours start
     * @param end Quiet hours end
     */
    void set_quiet_hours(const std::chrono::seconds& start,
                         const std::chrono::seconds& end);

    /**
     * @brief Set rate limiting
     * @param max_per_hour Maximum notifications per hour
     */
    void set_rate_limiting(int max_per_hour);

    /**
     * @brief Export notification history
     * @param format Export format ("json", "csv")
     * @param output_path Output file path
     * @return True if export successful
     */
    bool export_history(const std::string& format, const std::string& output_path) const;

private:
    NotificationSystem() = default;
    ~NotificationSystem();

    // Configuration
    NotificationConfig config_;
    std::atomic<bool> running_{false};

    // Providers
    std::unique_ptr<EmailProvider> email_provider_;
    std::unique_ptr<SMSProvider> sms_provider_;
    std::unique_ptr<PushProvider> push_provider_;
    std::unique_ptr<WebhookProvider> webhook_provider_;
    std::unique_ptr<DesktopProvider> desktop_provider_;

    // Templates
    std::map<std::string, NotificationTemplate> templates_;
    mutable std::mutex templates_mutex_;

    // Recipients
    std::map<std::string, RecipientInfo> recipients_;
    mutable std::mutex recipients_mutex_;

    // Notification tracking
    std::map<std::string, Notification> notifications_;
    mutable std::mutex notifications_mutex_;

    // Rate limiting
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> rate_limits_;
    mutable std::mutex rate_limits_mutex_;

    // Statistics
    NotificationStats stats_;
    mutable std::mutex stats_mutex_;

    // Background thread
    std::thread processor_thread_;
    std::atomic<bool> processor_running_{false};

    // Private methods
    void processor_worker();
    bool process_notification(Notification& notification);
    bool send_via_provider(Notification& notification);
    bool can_send_notification(const Notification& notification) const;
    bool check_rate_limit(const std::string& recipient) const;
    void update_rate_limit(const std::string& recipient);
    bool is_quiet_hours() const;
    void retry_failed_notifications();
    void cleanup_old_notifications();
    void update_statistics(const Notification& notification, bool success);
    std::string generate_notification_id() const;
};

// =============================================================================
// Built-in Templates
// =============================================================================

/**
 * @brief Built-in notification templates
 */
class BuiltInTemplates {
public:
    static std::vector<NotificationTemplate> get_default_templates();
    static NotificationTemplate get_job_queued_template();
    static NotificationTemplate get_job_started_template();
    static NotificationTemplate get_job_completed_template();
    static NotificationTemplate get_job_failed_template();
    static NotificationTemplate get_queue_paused_template();
    static NotificationTemplate get_resource_low_template();
    static NotificationTemplate get_printer_offline_template();
};

// =============================================================================
// Notification Utilities
// =============================================================================

/**
 * @brief Notification utilities and helpers
 */
class NotificationUtils {
public:
    static std::string format_duration(const std::chrono::seconds& duration);
    static std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp);
    static std::string format_file_size(size_t bytes);
    static std::string escape_html(const std::string& text);
    static std::string truncate_text(const std::string& text, size_t max_length);
    static bool is_valid_email(const std::string& email);
    static bool is_valid_phone(const std::string& phone);
    static std::string sanitize_text(const std::string& text);
};

} // namespace print_queue
} // namespace turbo_snail