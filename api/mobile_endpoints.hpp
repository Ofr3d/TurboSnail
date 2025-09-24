#pragma once

#include "rest_api_framework.hpp"
#include "realtime_sync.hpp"
#include <memory>
#include <map>
#include <vector>
#include <chrono>

namespace TurboSnail {
namespace API {

/**
 * @brief Mobile-specific API endpoints for TurboSnail ecosystem
 *
 * Provides specialized endpoints for mobile app integration:
 * - Mobile device management
 * - Push notification registration
 * - Mobile-optimized data transfer
 * - Battery-aware operations
 * - Network condition handling
 */
class MobileEndpoints {
public:
    struct MobileDevice {
        std::string id;
        std::string user_id;
        std::string device_type; // "ios", "android"
        std::string device_model;
        std::string os_version;
        std::string app_version;
        std::string push_token;
        std::string locale;
        std::string timezone;
        std::chrono::system_clock::time_point registered_at;
        std::chrono::system_clock::time_point last_active;
        bool is_enabled;
        bool is_background;
        double battery_level;
        std::string network_type; // "wifi", "cellular", "none"
        int signal_strength;
        std::map<std::string, std::string> capabilities;
        std::map<std::string, std::string> preferences;
    };

    struct MobilePrintJob {
        std::string id;
        std::string user_id;
        std::string device_id;
        std::string model_file;
        std::string printer_id;
        std::map<std::string, std::string> settings;
        std::string status;
        double progress;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point completed_at;
        std::string error_message;
        bool is_prioritized;
        bool is_background;
    };

    struct MobileNotification {
        std::string id;
        std::string user_id;
        std::string device_id;
        std::string type;
        std::string title;
        std::string message;
        std::string data;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point delivered_at;
        std::chrono::system_clock::time_point read_at;
        bool is_silent;
        bool is_background;
        int priority;
        std::map<std::string, std::string> actions;
    };

    struct NetworkCondition {
        std::string type; // "wifi", "cellular", "none"
        int signal_strength; // 0-100
        double bandwidth_mbps;
        int latency_ms;
        bool is_metered;
        bool is_roaming;
        std::string carrier;
    };

    MobileEndpoints(std::shared_ptr<RestAPIFramework> rest_api, std::shared_ptr<RealtimeSyncSystem> sync_system);
    ~MobileEndpoints();

    // Mobile Device Management
    void register_device_endpoints();

    // Push Notification Management
    void register_push_endpoints();

    // Mobile Print Jobs
    void register_mobile_print_endpoints();

    // Network-Aware Operations
    void register_network_endpoints();

    // Mobile-Specific Features
    void register_mobile_features_endpoints();

    // Device Operations
    bool register_device(const MobileDevice& device);
    void update_device(const std::string& device_id, const MobileDevice& updates);
    void unregister_device(const std::string& device_id);
    MobileDevice get_device(const std::string& device_id) const;
    std::vector<MobileDevice> get_user_devices(const std::string& user_id) const;

    // Push Token Management
    void update_push_token(const std::string& device_id, const std::string& push_token);
    void update_device_status(const std::string& device_id, bool is_background, double battery_level, const NetworkCondition& network);

    // Mobile Print Jobs
    std::string create_mobile_print_job(const MobilePrintJob& job);
    void update_mobile_print_job(const std::string& job_id, const MobilePrintJob& updates);
    void cancel_mobile_print_job(const std::string& job_id);
    MobilePrintJob get_mobile_print_job(const std::string& job_id) const;
    std::vector<MobilePrintJob> get_user_mobile_print_jobs(const std::string& user_id) const;

    // Mobile Notifications
    void send_mobile_notification(const MobileNotification& notification);
    void mark_notification_read(const std::string& notification_id);
    void dismiss_notification(const std::string& notification_id);
    std::vector<MobileNotification> get_user_notifications(const std::string& user_id) const;

    // Network-Aware Operations
    void update_network_condition(const std::string& device_id, const NetworkCondition& condition);
    NetworkCondition get_network_condition(const std::string& device_id) const;
    bool should_use_compressed_data(const std::string& device_id) const;
    bool should_reduce_quality(const std::string& device_id) const;

    // Mobile-Specific Features
    void sync_mobile_settings(const std::string& device_id, const std::map<std::string, std::string>& settings);
    std::map<std::string, std::string> get_mobile_settings(const std::string& device_id) const;
    void set_device_preference(const std::string& device_id, const std::string& key, const std::string& value);
    std::string get_device_preference(const std::string& device_id, const std::string& key) const;

    // Battery and Resource Management
    void set_battery_optimization(const std::string& device_id, bool enabled);
    void set_background_sync(const std::string& device_id, bool enabled);
    bool is_battery_optimization_enabled(const std::string& device_id) const;
    bool is_background_sync_enabled(const std::string& device_id) const;

private:
    std::shared_ptr<RestAPIFramework> rest_api_;
    std::shared_ptr<RealtimeSyncSystem> sync_system_;

    // Device Storage
    std::map<std::string, MobileDevice> devices_;
    std::map<std::string, std::vector<std::string>> user_devices_;
    mutable std::mutex devices_mutex_;

    // Print Jobs
    std::map<std::string, MobilePrintJob> mobile_print_jobs_;
    std::map<std::string, std::vector<std::string>> user_print_jobs_;
    mutable std::mutex print_jobs_mutex_;

    // Notifications
    std::map<std::string, MobileNotification> mobile_notifications_;
    std::map<std::string, std::vector<std::string>> user_notifications_;
    mutable std::mutex notifications_mutex_;

    // Network Conditions
    std::map<std::string, NetworkCondition> network_conditions_;
    mutable std::mutex network_mutex_;

    // Mobile Settings
    std::map<std::string, std::map<std::string, std::string>> mobile_settings_;
    mutable std::mutex settings_mutex_;

    // Route Handler Methods
    APIResponse handle_register_device(const APIRequest& request);
    APIResponse handle_update_device(const APIRequest& request);
    APIResponse handle_get_device(const APIRequest& request);
    APIResponse handle_unregister_device(const APIRequest& request);

    APIResponse handle_register_push_token(const APIRequest& request);
    APIResponse handle_update_device_status(const APIRequest& request);
    APIResponse handle_get_device_status(const APIRequest& request);

    APIResponse handle_create_mobile_print_job(const APIRequest& request);
    APIResponse handle_get_mobile_print_jobs(const APIRequest& request);
    APIResponse handle_get_mobile_print_job(const APIRequest& request);
    APIResponse handle_cancel_mobile_print_job(const APIRequest& request);

    APIResponse handle_update_network_condition(const APIRequest& request);
    APIResponse handle_get_network_condition(const APIRequest& request);
    APIResponse handle_get_optimization_settings(const APIRequest& request);

    APIResponse handle_sync_mobile_settings(const APIRequest& request);
    APIResponse handle_get_mobile_settings(const APIRequest& request);
    APIResponse handle_set_device_preference(const APIRequest& request);
    APIResponse handle_get_device_preference(const APIRequest& request);

    APIResponse handle_get_mobile_notifications(const APIRequest& request);
    APIResponse handle_mark_notification_read(const APIRequest& request);
    APIResponse handle_dismiss_notification(const APIRequest& request);

    // Helper Methods
    std::string generate_device_id() const;
    std::string generate_notification_id() const;
    std::string get_current_timestamp() const;
    bool is_valid_device_type(const std::string& device_type) const;
    bool is_valid_network_type(const std::string& network_type) const;
    std::map<std::string, std::string> get_default_mobile_settings() const;
    std::map<std::string, std::string> get_optimized_settings_for_network(const NetworkCondition& condition) const;
    std::string compress_data_for_mobile(const std::string& data, const NetworkCondition& condition) const;
    void send_device_push_notification(const MobileDevice& device, const std::string& title, const std::string& message, const std::string& type);

    // WebSocket Handlers
    void handle_mobile_websocket_connection(const std::string& device_id, const std::string& message);
    void handle_mobile_status_update(const std::string& device_id, const std::string& message);
    void handle_mobile_print_command(const std::string& device_id, const std::string& message);

    // Configuration
    static const int MAX_DEVICES_PER_USER = 5;
    static const int MAX_MOBILE_PRINT_JOBS = 10;
    static const int MAX_MOBILE_NOTIFICATIONS = 100;
    static const int DEVICE_TIMEOUT = 300; // 5 minutes
    static constexpr double LOW_BANDWIDTH_THRESHOLD = 1.0; // 1 Mbps
    static constexpr double HIGH_LATENCY_THRESHOLD = 500; // 500 ms
    static constexpr double LOW_BATTERY_THRESHOLD = 20.0; // 20%
};

// Mobile-specific data structures
namespace MobileData {

    struct MobileModelPreview {
        std::string model_id;
        std::string thumbnail_url;
        int thumbnail_width;
        int thumbnail_height;
        int triangle_count;
        double volume;
        std::vector<std::string> supported_materials;
        double estimated_print_time;
        double estimated_filament_usage;
    };

    struct MobilePrintSettings {
        std::string quality_preset;
        double layer_height;
        double infill_density;
        double print_speed;
        double support_density;
        std::string material_type;
        std::string color;
        bool use_raft;
        bool use_supports;
        std::map<std::string, double> advanced_settings;
    };

    struct MobilePrintStatus {
        std::string job_id;
        std::string status;
        double progress;
        int current_layer;
        int total_layers;
        double time_remaining;
        double temperature_bed;
        double temperature_extruder;
        std::string current_operation;
        std::string error_message;
        bool is_paused;
        bool is_cancelled;
        std::chrono::system_clock::time_point last_update;
    };

    struct MobileCameraFeed {
        std::string printer_id;
        std::string stream_url;
        int resolution_width;
        int resolution_height;
        int fps;
        bool is_h264;
        bool is_audio_enabled;
    };

} // namespace MobileData

} // namespace API
} // namespace TurboSnail