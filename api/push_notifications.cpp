#include "push_notifications.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <nlohmann/json.hpp>
#include <random>
#include <chrono>
#include <thread>
#include <curl/curl.h>

using json = nlohmann::json;

namespace TurboSnail {
namespace API {

// Global instance
std::unique_ptr<PushNotificationSystem> g_push_notifications;

PushNotificationSystem::PushNotificationSystem()
    : running_(false)
    , batching_enabled_(true)
    , batch_interval_(DEFAULT_BATCH_INTERVAL)
    , batch_size_(DEFAULT_BATCH_SIZE)
    , delivery_handler_(nullptr)
    , error_handler_(nullptr) {

    // Initialize statistics
    stats_.total_sent = 0;
    stats_.total_delivered = 0;
    stats_.total_failed = 0;
    stats_.total_opened = 0;
    stats_.total_dismissed = 0;
    stats_.avg_delivery_time = 0.0;
    stats_.start_time = std::chrono::system_clock::now();

    // Initialize libcurl
    curl_global_init(CURL_GLOBAL_ALL);

    Logging::get().info("PushNotificationSystem initialized");
}

PushNotificationSystem::~PushNotificationSystem() {
    shutdown();
    curl_global_cleanup();
    Logging::get().info("PushNotificationSystem destroyed");
}

bool PushNotificationSystem::initialize() {
    running_ = true;

    // Start background threads
    sender_thread_ = std::thread(&PushNotificationSystem::sender_loop, this);
    scheduler_thread_ = std::thread(&PushNotificationSystem::scheduler_loop, this);
    cleanup_thread_ = std::thread(&PushNotificationSystem::cleanup_loop, this);

    Logging::get().info("PushNotificationSystem started");
    return true;
}

void PushNotificationSystem::shutdown() {
    if (running_) {
        running_ = false;

        if (sender_thread_.joinable()) {
            sender_thread_.join();
        }
        if (scheduler_thread_.joinable()) {
            scheduler_thread_.join();
        }
        if (cleanup_thread_.joinable()) {
            cleanup_thread_.join();
        }

        Logging::get().info("PushNotificationSystem shutdown complete");
    }
}

void PushNotificationSystem::add_provider(const PushProvider& provider) {
    std::lock_guard<std::mutex> lock(providers_mutex_);
    providers_[provider.name] = provider;
    Logging::get().info("Added push provider: {}", provider.name);
}

void PushNotificationSystem::remove_provider(const std::string& provider_name) {
    std::lock_guard<std::mutex> lock(providers_mutex_);
    providers_.erase(provider_name);
    Logging::get().info("Removed push provider: {}", provider_name);
}

void PushNotificationSystem::enable_provider(const std::string& provider_name, bool enabled) {
    std::lock_guard<std::mutex> lock(providers_mutex_);
    auto it = providers_.find(provider_name);
    if (it != providers_.end()) {
        it->second.is_enabled = enabled;
        Logging::get().info("Push provider {} {}", provider_name, enabled ? "enabled" : "disabled");
    }
}

PushNotificationSystem::PushProvider PushNotificationSystem::get_provider(const std::string& provider_name) const {
    std::lock_guard<std::mutex> lock(providers_mutex_);
    auto it = providers_.find(provider_name);
    if (it != providers_.end()) {
        return it->second;
    }
    return PushProvider{};
}

std::vector<PushNotificationSystem::PushProvider> PushNotificationSystem::get_providers() const {
    std::lock_guard<std::mutex> lock(providers_mutex_);
    std::vector<PushProvider> providers;
    for (const auto& [name, provider] : providers_) {
        providers.push_back(provider);
    }
    return providers;
}

std::string PushNotificationSystem::send_message(const PushMessage& message) {
    std::string message_id = generate_message_id();

    // Create a copy of the message with the generated ID
    PushMessage msg = message;
    msg.id = message_id;
    msg.created_at = std::chrono::system_clock::now();

    // Set default expiration if not set
    if (msg.expires_at == std::chrono::system_clock::time_point{}) {
        msg.expires_at = msg.created_at + std::chrono::seconds(msg.ttl > 0 ? msg.ttl : DEFAULT_TTL);
    }

    // Store the message
    {
        std::lock_guard<std::mutex> lock(messages_mutex_);
        pending_messages_[message_id] = msg;
        user_messages_[msg.user_id].push_back(message_id);
    }

    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_sent++;
        stats_.type_counts[msg.type]++;
    }

    Logging::get().info("Queued push message: {} for user: {}", message_id, msg.user_id);
    return message_id;
}

void PushNotificationSystem::send_to_user(const std::string& user_id, const PushMessage& message) {
    PushMessage msg = message;
    msg.user_id = user_id;
    send_message(msg);
}

void PushNotificationSystem::send_to_device(const std::string& device_id, const PushMessage& message) {
    PushMessage msg = message;
    msg.device_id = device_id;
    send_message(msg);
}

void PushNotificationSystem::send_to_topic(const std::string& topic, const PushMessage& message) {
    PushMessage msg = message;
    msg.data["topic"] = topic;
    send_message(msg);
}

void PushNotificationSystem::broadcast(const PushMessage& message) {
    PushMessage msg = message;
    msg.data["broadcast"] = "true";
    send_message(msg);
}

// Print-specific Notifications
void PushNotificationSystem::send_print_job_started(const std::string& user_id, const std::string& job_id, const std::string& model_name) {
    PushMessage message;
    message.title = "Print Job Started";
    message.body = "Started printing: " + model_name;
    message.type = NotificationTypes::PRINT_JOB_STARTED;
    message.category = "print_job";
    message.user_id = user_id;
    message.priority = "normal";
    message.sound = "default";
    message.data = {
        {"job_id", job_id},
        {"model_name", model_name},
        {"status", "printing"}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_print_job_completed(const std::string& user_id, const std::string& job_id, const std::string& model_name) {
    PushMessage message;
    message.title = "Print Job Completed";
    message.body = "Successfully completed printing: " + model_name;
    message.type = NotificationTypes::PRINT_JOB_COMPLETED;
    message.category = "print_job";
    message.user_id = user_id;
    message.priority = "normal";
    message.sound = "default";
    message.data = {
        {"job_id", job_id},
        {"model_name", model_name},
        {"status", "completed"}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_print_job_failed(const std::string& user_id, const std::string& job_id, const std::string& error_message) {
    PushMessage message;
    message.title = "Print Job Failed";
    message.body = "Print job failed: " + error_message;
    message.type = NotificationTypes::PRINT_JOB_FAILED;
    message.category = "print_job";
    message.user_id = user_id;
    message.priority = "high";
    message.sound = "default";
    message.data = {
        {"job_id", job_id},
        {"error", error_message},
        {"status", "failed"}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_print_job_paused(const std::string& user_id, const std::string& job_id, const std::string& reason) {
    PushMessage message;
    message.title = "Print Job Paused";
    message.body = "Print job paused: " + reason;
    message.type = NotificationTypes::PRINT_JOB_PAUSED;
    message.category = "print_job";
    message.user_id = user_id;
    message.priority = "normal";
    message.sound = "default";
    message.data = {
        {"job_id", job_id},
        {"reason", reason},
        {"status", "paused"}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_print_progress_update(const std::string& user_id, const std::string& job_id, double progress, const std::string& status) {
    // Only send progress updates at significant intervals to avoid spam
    if (fmod(progress, 10.0) < 1.0 || progress >= 100.0) { // Every 10% or at completion
        PushMessage message;
        message.title = "Print Progress";
        message.body = "Progress: " + std::to_string(static_cast<int>(progress)) + "% - " + status;
        message.type = NotificationTypes::PRINT_PROGRESS;
        message.category = "print_job";
        message.user_id = user_id;
        message.priority = "low";
        message.is_silent = true;
        message.data = {
            {"job_id", job_id},
            {"progress", std::to_string(progress)},
            {"status", status}
        };

        send_to_user(user_id, message);
    }
}

void PushNotificationSystem::send_printer_error(const std::string& user_id, const std::string& printer_id, const std::string& error) {
    PushMessage message;
    message.title = "Printer Error";
    message.body = "Printer error: " + error;
    message.type = NotificationTypes::PRINTER_ERROR;
    message.category = "printer";
    message.user_id = user_id;
    message.priority = "high";
    message.sound = "default";
    message.data = {
        {"printer_id", printer_id},
        {"error", error}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_printer_offline(const std::string& user_id, const std::string& printer_id) {
    PushMessage message;
    message.title = "Printer Offline";
    message.body = "Printer has gone offline";
    message.type = NotificationTypes::PRINTER_OFFLINE;
    message.category = "printer";
    message.user_id = user_id;
    message.priority = "normal";
    message.sound = "default";
    message.data = {
        {"printer_id", printer_id},
        {"status", "offline"}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_low_filament_warning(const std::string& user_id, const std::string& printer_id, double remaining_percent) {
    PushMessage message;
    message.title = "Low Filament Warning";
    message.body = "Filament running low: " + std::to_string(static_cast<int>(remaining_percent)) + "% remaining";
    message.type = NotificationTypes::LOW_FILAMENT;
    message.category = "printer";
    message.user_id = user_id;
    message.priority = "normal";
    message.sound = "default";
    message.data = {
        {"printer_id", printer_id},
        {"remaining_percent", std::to_string(remaining_percent)}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_print_time_estimate(const std::string& user_id, const std::string& job_id, double estimated_time) {
    int hours = static_cast<int>(estimated_time / 3600);
    int minutes = static_cast<int>((estimated_time - hours * 3600) / 60);

    std::string time_str;
    if (hours > 0) {
        time_str = std::to_string(hours) + "h " + std::to_string(minutes) + "m";
    } else {
        time_str = std::to_string(minutes) + "m";
    }

    PushMessage message;
    message.title = "Print Time Estimate";
    message.body = "Estimated print time: " + time_str;
    message.type = NotificationTypes::PRINT_TIME_ESTIMATE;
    message.category = "print_job";
    message.user_id = user_id;
    message.priority = "low";
    message.is_silent = true;
    message.data = {
        {"job_id", job_id},
        {"estimated_time", std::to_string(estimated_time)},
        {"formatted_time", time_str}
    };

    send_to_user(user_id, message);
}

// System Notifications
void PushNotificationSystem::send_system_update_available(const std::string& user_id, const std::string& version, const std::string& changelog) {
    PushMessage message;
    message.title = "Update Available";
    message.body = "TurboSnail " + version + " is now available";
    message.type = NotificationTypes::SYSTEM_UPDATE;
    message.category = "system";
    message.user_id = user_id;
    message.priority = "normal";
    message.data = {
        {"version", version},
        {"changelog", changelog}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_maintenance_reminder(const std::string& user_id, const std::string& printer_id, const std::string& maintenance_type) {
    PushMessage message;
    message.title = "Maintenance Reminder";
    message.body = "Time for " + maintenance_type + " maintenance on your printer";
    message.type = NotificationTypes::MAINTENANCE_REMINDER;
    message.category = "printer";
    message.user_id = user_id;
    message.priority = "normal";
    message.data = {
        {"printer_id", printer_id},
        {"maintenance_type", maintenance_type}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_backup_completed(const std::string& user_id, const std::string& backup_location) {
    PushMessage message;
    message.title = "Backup Completed";
    message.body = "Settings backup completed successfully";
    message.type = NotificationTypes::BACKUP_COMPLETED;
    message.category = "system";
    message.user_id = user_id;
    message.priority = "low";
    message.is_silent = true;
    message.data = {
        {"backup_location", backup_location}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::send_storage_warning(const std::string& user_id, double storage_used, double storage_total) {
    double percentage = (storage_used / storage_total) * 100;
    PushMessage message;
    message.title = "Storage Warning";
    message.body = "Storage usage: " + std::to_string(static_cast<int>(percentage)) + "%";
    message.type = NotificationTypes::STORAGE_WARNING;
    message.category = "system";
    message.user_id = user_id;
    message.priority = "normal";
    message.data = {
        {"storage_used", std::to_string(storage_used)},
        {"storage_total", std::to_string(storage_total)},
        {"percentage", std::to_string(percentage)}
    };

    send_to_user(user_id, message);
}

void PushNotificationSystem::sender_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        std::vector<PushMessage> messages_to_send;
        {
            std::lock_guard<std::mutex> lock(messages_mutex_);
            auto now = std::chrono::system_clock::now();

            // Collect messages to send
            for (auto it = pending_messages_.begin(); it != pending_messages_.end();) {
                if (is_message_expired(it->second)) {
                    // Remove expired messages
                    Logging::get().debug("Removing expired message: {}", it->first);
                    it = pending_messages_.erase(it);
                } else {
                    messages_to_send.push_back(it->second);
                    ++it;
                }
            }
        }

        // Process messages
        for (const auto& message : messages_to_send) {
            process_message(message);
        }
    }
}

void PushNotificationSystem::scheduler_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(SCHEDULER_CHECK_INTERVAL));

        auto now = std::chrono::system_clock::now();
        std::vector<PushMessage> messages_to_send;

        {
            std::lock_guard<std::mutex> lock(messages_mutex_);
            for (auto it = scheduled_messages_.begin(); it != scheduled_messages_.end();) {
                if (it->second.created_at <= now) {
                    messages_to_send.push_back(it->second);
                    pending_messages_[it->first] = it->second;
                    it = scheduled_messages_.erase(it);
                } else {
                    ++it;
                }
            }
        }

        for (const auto& message : messages_to_send) {
            Logging::get().info("Sending scheduled message: {}", message.id);
        }
    }
}

void PushNotificationSystem::cleanup_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(CLEANUP_INTERVAL));

        auto now = std::chrono::system_clock::now();

        // Clean up expired messages and old delivery receipts
        {
            std::lock_guard<std::mutex> lock(messages_mutex_);
            auto cutoff = now - std::chrono::hours(24); // Keep 24 hours of history

            // Clean expired pending messages
            for (auto it = pending_messages_.begin(); it != pending_messages_.end();) {
                if (is_message_expired(it->second)) {
                    it = pending_messages_.erase(it);
                } else {
                    ++it;
                }
            }

            // Clean old delivery receipts
            for (auto it = delivery_receipts_.begin(); it != delivery_receipts_.end();) {
                if (!it->second.empty() && it->second.back().delivered_at < cutoff) {
                    it = delivery_receipts_.erase(it);
                } else {
                    ++it;
                }
            }
        }
    }
}

void PushNotificationSystem::process_message(const PushMessage& message) {
    // Check if user has disabled notifications
    if (!should_send_notification(message.user_id, message)) {
        Logging::get().debug("Notification disabled for user: {}", message.user_id);
        return;
    }

    // Check Do Not Disturb
    if (is_dnd_active(message.user_id)) {
        Logging::get().debug("Do Not Disturb active for user: {}", message.user_id);
        return;
    }

    // Get available providers
    auto providers = get_providers();

    // Send via appropriate providers
    bool sent = false;
    for (const auto& provider : providers) {
        if (provider.is_enabled) {
            std::string target = message.device_id.empty() ? message.user_id : message.device_id;
            send_via_provider(provider, message, target);
            sent = true;
        }
    }

    if (!sent) {
        Logging::get().warning("No enabled providers for message: {}", message.id);
        handle_error(message, "No enabled push providers");
    }

    // Remove from pending messages
    {
        std::lock_guard<std::mutex> lock(messages_mutex_);
        pending_messages_.erase(message.id);
    }
}

void PushNotificationSystem::send_via_provider(const PushProvider& provider, const PushMessage& message, const std::string& target) {
    auto start_time = std::chrono::system_clock::now();

    bool success = false;
    std::string error_message;

    try {
        if (provider.type == "fcm") {
            success = send_via_fcm(provider, message, target);
        } else if (provider.type == "apns") {
            success = send_via_apns(provider, message, target);
        } else if (provider.type == "web") {
            success = send_via_web(provider, message, target);
        } else {
            error_message = "Unknown provider type: " + provider.type;
        }
    } catch (const std::exception& e) {
        error_message = "Provider exception: " + std::string(e.what());
    }

    auto end_time = std::chrono::system_clock::now();
    auto delivery_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    DeliveryReceipt receipt;
    receipt.message_id = message.id;
    receipt.device_id = message.device_id;
    receipt.status = success ? "delivered" : "failed";
    receipt.error_message = error_message;
    receipt.delivered_at = end_time;
    receipt.delivery_method = provider.name;

    // Record delivery receipt
    {
        std::lock_guard<std::mutex> lock(messages_mutex_);
        delivery_receipts_[message.id].push_back(receipt);
    }

    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        if (success) {
            stats_.total_delivered++;
        } else {
            stats_.total_failed++;
        }

        // Update average delivery time
        double current_avg = stats_.avg_delivery_time;
        int total_delivered = stats_.total_delivered;
        if (total_delivered > 0) {
            stats_.avg_delivery_time = (current_avg * (total_delivered - 1) + delivery_time.count()) / total_delivered;
        }
    }

    // Notify handlers
    if (success) {
        handle_delivery_receipt(message, receipt);
    } else {
        handle_error(message, error_message);
    }

    Logging::get().debug("Sent message {} via {} in {} ms: {}",
                        message.id, provider.name, delivery_time.count(), success ? "success" : "failed");
}

bool PushNotificationSystem::send_via_fcm(const PushProvider& provider, const PushMessage& message, const std::string& target) {
    json fcm_message = {
        {"message", {
            {"token", target},
            {"notification", {
                {"title", message.title},
                {"body", message.body}
            }},
            {"data", message.data},
            {"android", {
                {"priority", message.priority == "high" ? "high" : "normal"},
                {"notification", {
                    {"sound", message.sound},
                    {"default_sound", !message.sound.empty()},
                    {"default_vibrate_timings", true}
                }}
            }},
            {"apns", {
                {"payload", {
                    {"aps", {
                        {"sound", message.sound},
                        {"content-available", 1}
                    }}
                }}
            }}
        }}
    };

    std::string url = provider.endpoint_url + "?key=" + provider.api_key;
    std::map<std::string, std::string> headers = {
        {"Content-Type", "application/json"},
        {"Authorization", "Bearer " + provider.auth_token}
    };

    std::string response = send_http_request(url, "POST", headers, fcm_message.dump());
    return !response.empty() && response.find("error") == std::string::npos;
}

bool PushNotificationSystem::send_via_apns(const PushProvider& provider, const PushMessage& message, const std::string& target) {
    json apns_message = {
        {"aps", {
            {"alert", {
                {"title", message.title},
                {"body", message.body}
            }},
            {"sound", message.sound},
            {"badge", message.badge},
            {"content-available", 1}
        }},
        {"data", message.data}
    };

    std::map<std::string, std::string> headers = {
        {"Content-Type", "application/json"},
        {"authorization", "bearer " + provider.auth_token},
        {"apns-topic", "com.turbosnail.mobile"},
        {"apns-priority", message.priority == "high" ? "10" : "5"}
    };

    std::string url = provider.endpoint_url + "/3/device/" + target;
    std::string response = send_http_request(url, "POST", headers, apns_message.dump());
    return !response.empty() && response.find("error") == std::string::npos;
}

bool PushNotificationSystem::send_via_web(const PushProvider& provider, const PushMessage& message, const std::string& target) {
    json web_message = {
        {"title", message.title},
        {"body", message.body},
        {"icon", message.icon},
        {"image", message.image_url},
        {"data", message.data},
        {"requireInteraction", message.priority == "high"},
        {"silent", message.is_silent}
    };

    std::map<std::string, std::string> headers = {
        {"Content-Type", "application/json"},
        {"Authorization", "Bearer " + provider.auth_token}
    };

    std::string url = provider.endpoint_url + "/send/" + target;
    std::string response = send_http_request(url, "POST", headers, web_message.dump());
    return !response.empty() && response.find("error") == std::string::npos;
}

std::string PushNotificationSystem::send_http_request(const std::string& url, const std::string& method, const std::map<std::string, std::string>& headers, const std::string& body) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return "";
    }

    std::string response_string;
    std::string header_string;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());

    // Set headers
    struct curl_slist* chunk = NULL;
    for (const auto& [key, value] : headers) {
        std::string header = key + ": " + value;
        chunk = curl_slist_append(chunk, header.c_str());
    }
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, chunk);

    // Set body
    if (!body.empty()) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    }

    // Set response handlers
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, void* userp) -> size_t {
        size_t realsize = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), realsize);
        return realsize;
    });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);

    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, +[](void* contents, size_t size, size_t nmemb, void* userp) -> size_t {
        size_t realsize = size * nmemb;
        std::string* header = static_cast<std::string*>(userp);
        header->append(static_cast<char*>(contents), realsize);
        return realsize;
    });
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &header_string);

    // Enable verbose mode for debugging
    curl_easy_setopt(curl, CURLOPT_VERBOSE, 0L);

    // Perform request
    CURLcode res = curl_easy_perform(curl);

    // Clean up
    curl_slist_free_all(chunk);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        Logging::get().warning("CURL request failed: {}", curl_easy_strerror(res));
        return "";
    }

    return response_string;
}

void PushNotificationSystem::handle_delivery_receipt(const PushMessage& message, const DeliveryReceipt& receipt) {
    if (delivery_handler_) {
        delivery_handler_(message, receipt);
    }
    Logging::get().debug("Delivery receipt for message {}: {}", message.id, receipt.status);
}

void PushNotificationSystem::handle_error(const PushMessage& message, const std::string& error) {
    if (error_handler_) {
        error_handler_(message, error);
    }
    Logging::get().warning("Push notification error for message {}: {}", message.id, error);
}

std::string PushNotificationSystem::generate_message_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "push_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string PushNotificationSystem::get_current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

bool PushNotificationSystem::is_message_expired(const PushMessage& message) const {
    auto now = std::chrono::system_clock::now();
    return now > message.expires_at;
}

bool PushNotificationSystem::should_send_notification(const std::string& user_id, const PushMessage& message) const {
    // Check user preferences
    auto prefs = get_default_user_preferences(); // Default preferences
    {
        std::lock_guard<std::string> lock(user_mutex_);
        auto it = user_preferences_.find(user_id);
        if (it != user_preferences_.end()) {
            auto pref_it = it->second.find(message.type);
            if (pref_it != it->second.end()) {
                return pref_it->second;
            }
        }
    }

    // Check default preference for this type
    auto pref_it = prefs.find(message.type);
    if (pref_it != prefs.end()) {
        return pref_it->second;
    }

    // Default to allowing notifications
    return true;
}

std::map<std::string, std::string> PushNotificationSystem::get_default_user_preferences() const {
    return {
        {NotificationTypes::PRINT_JOB_STARTED, "true"},
        {NotificationTypes::PRINT_JOB_COMPLETED, "true"},
        {NotificationTypes::PRINT_JOB_FAILED, "true"},
        {NotificationTypes::PRINT_JOB_PAUSED, "true"},
        {NotificationTypes::PRINT_PROGRESS, "false"},
        {NotificationTypes::PRINTER_ERROR, "true"},
        {NotificationTypes::PRINTER_OFFLINE, "true"},
        {NotificationTypes::LOW_FILAMENT, "true"},
        {NotificationTypes::PRINT_TIME_ESTIMATE, "false"},
        {NotificationTypes::SYSTEM_UPDATE, "true"},
        {NotificationTypes::MAINTENANCE_REMINDER, "true"},
        {NotificationTypes::BACKUP_COMPLETED, "false"},
        {NotificationTypes::STORAGE_WARNING, "true"}
    };
}

} // namespace API
} // namespace TurboSnail