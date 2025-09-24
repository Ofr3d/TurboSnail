#include "mobile_endpoints.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <nlohmann/json.hpp>
#include <random>
#include <chrono>
#include <regex>

using json = nlohmann::json;

namespace TurboSnail {
namespace API {

MobileEndpoints::MobileEndpoints(std::shared_ptr<RestAPIFramework> rest_api, std::shared_ptr<RealtimeSyncSystem> sync_system)
    : rest_api_(rest_api)
    , sync_system_(sync_system) {

    Logging::get().info("MobileEndpoints initialized");
    register_device_endpoints();
    register_push_endpoints();
    register_mobile_print_endpoints();
    register_network_endpoints();
    register_mobile_features_endpoints();
}

MobileEndpoints::~MobileEndpoints() {
    Logging::get().info("MobileEndpoints destroyed");
}

void MobileEndpoints::register_device_endpoints() {
    rest_api_->register_route("POST", "/api/mobile/devices/register",
        [this](const APIRequest& req) { return handle_register_device(req); });
    rest_api_->register_route("PUT", "/api/mobile/devices/{device_id}",
        [this](const APIRequest& req) { return handle_update_device(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}",
        [this](const APIRequest& req) { return handle_get_device(req); });
    rest_api_->register_route("DELETE", "/api/mobile/devices/{device_id}",
        [this](const APIRequest& req) { return handle_unregister_device(req); });

    sync_system_->set_message_handler([this](const WebSocketClient& client, const SyncMessage& message) {
        handle_mobile_websocket_connection(client.id, message.data);
    });
}

void MobileEndpoints::register_push_endpoints() {
    rest_api_->register_route("POST", "/api/mobile/devices/{device_id}/push-token",
        [this](const APIRequest& req) { return handle_register_push_token(req); });
    rest_api_->register_route("PUT", "/api/mobile/devices/{device_id}/status",
        [this](const APIRequest& req) { return handle_update_device_status(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}/status",
        [this](const APIRequest& req) { return handle_get_device_status(req); });
}

void MobileEndpoints::register_mobile_print_endpoints() {
    rest_api_->register_route("POST", "/api/mobile/print-jobs",
        [this](const APIRequest& req) { return handle_create_mobile_print_job(req); });
    rest_api_->register_route("GET", "/api/mobile/print-jobs",
        [this](const APIRequest& req) { return handle_get_mobile_print_jobs(req); });
    rest_api_->register_route("GET", "/api/mobile/print-jobs/{job_id}",
        [this](const APIRequest& req) { return handle_get_mobile_print_job(req); });
    rest_api_->register_route("DELETE", "/api/mobile/print-jobs/{job_id}",
        [this](const APIRequest& req) { return handle_cancel_mobile_print_job(req); });
}

void MobileEndpoints::register_network_endpoints() {
    rest_api_->register_route("PUT", "/api/mobile/devices/{device_id}/network",
        [this](const APIRequest& req) { return handle_update_network_condition(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}/network",
        [this](const APIRequest& req) { return handle_get_network_condition(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}/optimization",
        [this](const APIRequest& req) { return handle_get_optimization_settings(req); });
}

void MobileEndpoints::register_mobile_features_endpoints() {
    rest_api_->register_route("PUT", "/api/mobile/devices/{device_id}/settings",
        [this](const APIRequest& req) { return handle_sync_mobile_settings(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}/settings",
        [this](const APIRequest& req) { return handle_get_mobile_settings(req); });
    rest_api_->register_route("PUT", "/api/mobile/devices/{device_id}/preferences",
        [this](const APIRequest& req) { return handle_set_device_preference(req); });
    rest_api_->register_route("GET", "/api/mobile/devices/{device_id}/preferences/{key}",
        [this](const APIRequest& req) { return handle_get_device_preference(req); });

    rest_api_->register_route("GET", "/api/mobile/notifications",
        [this](const APIRequest& req) { return handle_get_mobile_notifications(req); });
    rest_api_->register_route("PUT", "/api/mobile/notifications/{notification_id}/read",
        [this](const APIRequest& req) { return handle_mark_notification_read(req); });
    rest_api_->register_route("DELETE", "/api/mobile/notifications/{notification_id}",
        [this](const APIRequest& req) { return handle_dismiss_notification(req); });
}

bool MobileEndpoints::register_device(const MobileDevice& device) {
    std::lock_guard<std::mutex> lock(devices_mutex_);

    // Check if user already has too many devices
    auto user_it = user_devices_.find(device.user_id);
    if (user_it != user_devices_.end() && user_it->second.size() >= MAX_DEVICES_PER_USER) {
        Logging::get().warning("User {} already has maximum devices", device.user_id);
        return false;
    }

    // Add device
    devices_[device.id] = device;
    user_devices_[device.user_id].push_back(device.id);

    Logging::get().info("Registered mobile device: {} ({})", device.id, device.device_type);
    return true;
}

void MobileEndpoints::update_device(const std::string& device_id, const MobileDevice& updates) {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        // Update device fields
        if (!updates.device_model.empty()) it->second.device_model = updates.device_model;
        if (!updates.os_version.empty()) it->second.os_version = updates.os_version;
        if (!updates.app_version.empty()) it->second.app_version = updates.app_version;
        if (!updates.push_token.empty()) it->second.push_token = updates.push_token;
        if (!updates.locale.empty()) it->second.locale = updates.locale;
        if (!updates.timezone.empty()) it->second.timezone = updates.timezone;
        if (updates.battery_level >= 0) it->second.battery_level = updates.battery_level;
        if (!updates.network_type.empty()) it->second.network_type = updates.network_type;
        if (updates.signal_strength >= 0) it->second.signal_strength = updates.signal_strength;
        if (updates.is_enabled != it->second.is_enabled) it->second.is_enabled = updates.is_enabled;
        if (updates.is_background != it->second.is_background) it->second.is_background = updates.is_background;

        // Merge capabilities and preferences
        for (const auto& [key, value] : updates.capabilities) {
            it->second.capabilities[key] = value;
        }
        for (const auto& [key, value] : updates.preferences) {
            it->second.preferences[key] = value;
        }

        it->second.last_active = std::chrono::system_clock::now();
        Logging::get().debug("Updated mobile device: {}", device_id);
    }
}

void MobileEndpoints::unregister_device(const std::string& device_id) {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        std::string user_id = it->second.user_id;

        // Remove from user devices
        auto user_it = user_devices_.find(user_id);
        if (user_it != user_devices_.end()) {
            user_it->second.erase(std::remove(user_it->second.begin(), user_it->second.end(), device_id), user_it->second.end());
            if (user_it->second.empty()) {
                user_devices_.erase(user_it);
            }
        }

        devices_.erase(it);
        Logging::get().info("Unregistered mobile device: {}", device_id);
    }
}

MobileEndpoints::MobileDevice MobileEndpoints::get_device(const std::string& device_id) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        return it->second;
    }
    return MobileDevice{};
}

std::vector<MobileEndpoints::MobileDevice> MobileEndpoints::get_user_devices(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    std::vector<MobileDevice> user_devices;
    auto it = user_devices_.find(user_id);
    if (it != user_devices_.end()) {
        for (const auto& device_id : it->second) {
            auto device_it = devices_.find(device_id);
            if (device_it != devices_.end()) {
                user_devices.push_back(device_it->second);
            }
        }
    }
    return user_devices;
}

void MobileEndpoints::update_push_token(const std::string& device_id, const std::string& push_token) {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        it->second.push_token = push_token;
        it->second.last_active = std::chrono::system_clock::now();
        Logging::get().debug("Updated push token for device: {}", device_id);
    }
}

void MobileEndpoints::update_device_status(const std::string& device_id, bool is_background, double battery_level, const NetworkCondition& network) {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        it->second.is_background = is_background;
        it->second.battery_level = battery_level;
        it->second.network_type = network.type;
        it->second.signal_strength = network.signal_strength;
        it->second.last_active = std::chrono::system_clock::now();

        // Also update network condition
        {
            std::lock_guard<std::mutex> network_lock(network_mutex_);
            network_conditions_[device_id] = network;
        }

        Logging::get().debug("Updated status for device: {} (battery: {}%, network: {})",
                           device_id, battery_level, network.type);
    }
}

std::string MobileEndpoints::create_mobile_print_job(const MobilePrintJob& job) {
    std::lock_guard<std::mutex> lock(print_jobs_mutex_);

    // Check if user has too many active jobs
    auto user_it = user_print_jobs_.find(job.user_id);
    if (user_it != user_print_jobs_.end()) {
        int active_jobs = 0;
        for (const auto& job_id : user_it->second) {
            auto job_it = mobile_print_jobs_.find(job_id);
            if (job_it != mobile_print_jobs_.end() &&
                (job_it->second.status == "pending" || job_it->second.status == "printing")) {
                active_jobs++;
            }
        }
        if (active_jobs >= MAX_MOBILE_PRINT_JOBS) {
            Logging::get().warning("User {} already has maximum mobile print jobs", job.user_id);
            return "";
        }
    }

    // Add print job
    mobile_print_jobs_[job.id] = job;
    user_print_jobs_[job.user_id].push_back(job.id);

    Logging::get().info("Created mobile print job: {} for user: {}", job.id, job.user_id);
    return job.id;
}

void MobileEndpoints::update_mobile_print_job(const std::string& job_id, const MobilePrintJob& updates) {
    std::lock_guard<std::mutex> lock(print_jobs_mutex_);
    auto it = mobile_print_jobs_.find(job_id);
    if (it != mobile_print_jobs_.end()) {
        // Update job fields
        if (!updates.status.empty()) it->second.status = updates.status;
        if (updates.progress >= 0) it->second.progress = updates.progress;
        if (!updates.error_message.empty()) it->second.error_message = updates.error_message;
        if (updates.is_prioritized != it->second.is_prioritized) it->second.is_prioritized = updates.is_prioritized;
        if (updates.is_background != it->second.is_background) it->second.is_background = updates.is_background;

        // Update timestamps
        if (updates.status == "printing" && it->second.status != "printing") {
            it->second.started_at = std::chrono::system_clock::now();
        } else if ((updates.status == "completed" || updates.status == "cancelled") &&
                  it->second.status != updates.status) {
            it->second.completed_at = std::chrono::system_clock::now();
        }

        Logging::get().debug("Updated mobile print job: {}", job_id);
    }
}

void MobileEndpoints::cancel_mobile_print_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(print_jobs_mutex_);
    auto it = mobile_print_jobs_.find(job_id);
    if (it != mobile_print_jobs_.end()) {
        it->second.status = "cancelled";
        it->second.completed_at = std::chrono::system_clock::now();
        Logging::get().info("Cancelled mobile print job: {}", job_id);
    }
}

MobileEndpoints::MobilePrintJob MobileEndpoints::get_mobile_print_job(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(print_jobs_mutex_);
    auto it = mobile_print_jobs_.find(job_id);
    if (it != mobile_print_jobs_.end()) {
        return it->second;
    }
    return MobilePrintJob{};
}

std::vector<MobileEndpoints::MobilePrintJob> MobileEndpoints::get_user_mobile_print_jobs(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(print_jobs_mutex_);
    std::vector<MobilePrintJob> user_jobs;
    auto it = user_print_jobs_.find(user_id);
    if (it != user_print_jobs_.end()) {
        for (const auto& job_id : it->second) {
            auto job_it = mobile_print_jobs_.find(job_id);
            if (job_it != mobile_print_jobs_.end()) {
                user_jobs.push_back(job_it->second);
            }
        }
    }
    return user_jobs;
}

void MobileEndpoints::send_mobile_notification(const MobileNotification& notification) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);

    // Add notification
    mobile_notifications_[notification.id] = notification;
    user_notifications_[notification.user_id].push_back(notification.id);

    // Send push notification if device is available
    auto device_it = devices_.find(notification.device_id);
    if (device_it != devices_.end()) {
        send_device_push_notification(device_it->second, notification.title, notification.message, notification.type);
    }

    Logging::get().info("Sent mobile notification: {} to device: {}", notification.id, notification.device_id);
}

void MobileEndpoints::mark_notification_read(const std::string& notification_id) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    auto it = mobile_notifications_.find(notification_id);
    if (it != mobile_notifications_.end()) {
        it->second.read_at = std::chrono::system_clock::now();
        Logging::get().debug("Marked notification as read: {}", notification_id);
    }
}

void MobileEndpoints::dismiss_notification(const std::string& notification_id) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    auto it = mobile_notifications_.find(notification_id);
    if (it != mobile_notifications_.end()) {
        std::string user_id = it->second.user_id;

        // Remove from user notifications
        auto user_it = user_notifications_.find(user_id);
        if (user_it != user_notifications_.end()) {
            user_it->second.erase(std::remove(user_it->second.begin(), user_it->second.end(), notification_id), user_it->second.end());
            if (user_it->second.empty()) {
                user_notifications_.erase(user_it);
            }
        }

        mobile_notifications_.erase(it);
        Logging::get().debug("Dismissed notification: {}", notification_id);
    }
}

std::vector<MobileEndpoints::MobileNotification> MobileEndpoints::get_user_notifications(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    std::vector<MobileNotification> user_notifications;
    auto it = user_notifications_.find(user_id);
    if (it != user_notifications_.end()) {
        for (const auto& notification_id : it->second) {
            auto notification_it = mobile_notifications_.find(notification_id);
            if (notification_it != mobile_notifications_.end()) {
                user_notifications.push_back(notification_it->second);
            }
        }
    }
    return user_notifications;
}

void MobileEndpoints::update_network_condition(const std::string& device_id, const NetworkCondition& condition) {
    std::lock_guard<std::mutex> lock(network_mutex_);
    network_conditions_[device_id] = condition;
    Logging::get().debug("Updated network condition for device: {} ({}: {} Mbps, {} ms)",
                       device_id, condition.type, condition.bandwidth_mbps, condition.latency_ms);
}

MobileEndpoints::NetworkCondition MobileEndpoints::get_network_condition(const std::string& device_id) const {
    std::lock_guard<std::mutex> lock(network_mutex_);
    auto it = network_conditions_.find(device_id);
    if (it != network_conditions_.end()) {
        return it->second;
    }
    return NetworkCondition{};
}

bool MobileEndpoints::should_use_compressed_data(const std::string& device_id) const {
    auto condition = get_network_condition(device_id);
    return condition.bandwidth_mbps < LOW_BANDWIDTH_THRESHOLD || condition.is_metered;
}

bool MobileEndpoints::should_reduce_quality(const std::string& device_id) const {
    auto device = get_device(device_id);
    auto condition = get_network_condition(device_id);

    return device.battery_level < LOW_BATTERY_THRESHOLD ||
           condition.bandwidth_mbps < LOW_BANDWIDTH_THRESHOLD ||
           condition.latency_ms > HIGH_LATENCY_THRESHOLD;
}

void MobileEndpoints::sync_mobile_settings(const std::string& device_id, const std::map<std::string, std::string>& settings) {
    std::lock_guard<std::mutex> lock(settings_mutex_);
    mobile_settings_[device_id] = settings;
    Logging::get().debug("Synced mobile settings for device: {}", device_id);
}

std::map<std::string, std::string> MobileEndpoints::get_mobile_settings(const std::string& device_id) const {
    std::lock_guard<std::mutex> lock(settings_mutex_);
    auto it = mobile_settings_.find(device_id);
    if (it != mobile_settings_.end()) {
        return it->second;
    }
    return get_default_mobile_settings();
}

void MobileEndpoints::set_device_preference(const std::string& device_id, const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        it->second.preferences[key] = value;
        it->second.last_active = std::chrono::system_clock::now();
        Logging::get().debug("Set device preference: {} = {} for device: {}", key, value, device_id);
    }
}

std::string MobileEndpoints::get_device_preference(const std::string& device_id, const std::string& key) const {
    std::lock_guard<std::mutex> lock(devices_mutex_);
    auto it = devices_.find(device_id);
    if (it != devices_.end()) {
        auto pref_it = it->second.preferences.find(key);
        if (pref_it != it->second.preferences.end()) {
            return pref_it->second;
        }
    }
    return "";
}

// Route Handler Implementations
APIResponse MobileEndpoints::handle_register_device(const APIRequest& request) {
    try {
        json data = json::parse(request.body);

        MobileDevice device;
        device.id = generate_device_id();
        device.user_id = data["user_id"];
        device.device_type = data["device_type"];
        device.device_model = data.value("device_model", "");
        device.os_version = data.value("os_version", "");
        device.app_version = data.value("app_version", "");
        device.locale = data.value("locale", "en");
        device.timezone = data.value("timezone", "UTC");
        device.registered_at = std::chrono::system_clock::now();
        device.last_active = device.registered_at;
        device.is_enabled = true;
        device.is_background = false;
        device.battery_level = data.value("battery_level", 100.0);
        device.network_type = data.value("network_type", "wifi");
        device.signal_strength = data.value("signal_strength", 100);

        // Parse capabilities and preferences
        if (data.contains("capabilities")) {
            for (auto& [key, value] : data["capabilities"].items()) {
                device.capabilities[key] = value.get<std::string>();
            }
        }
        if (data.contains("preferences")) {
            for (auto& [key, value] : data["preferences"].items()) {
                device.preferences[key] = value.get<std::string>();
            }
        }

        if (!is_valid_device_type(device.device_type)) {
            return rest_api_->create_error_response(400, "Invalid device type");
        }

        if (register_device(device)) {
            json response = {
                {"device_id", device.id},
                {"status", "registered"},
                {"timestamp", get_current_timestamp()}
            };
            return rest_api_->create_json_response(201, response.dump());
        } else {
            return rest_api_->create_error_response(400, "Maximum devices reached for user");
        }
    } catch (const json::exception& e) {
        return rest_api_->create_error_response(400, "Invalid JSON: " + std::string(e.what()));
    }
}

APIResponse MobileEndpoints::handle_update_device(const APIRequest& request) {
    try {
        json data = json::parse(request.body);
        std::string device_id = request.path.substr(request.path.find_last_of('/') + 1);

        MobileDevice updates;
        if (data.contains("device_model")) updates.device_model = data["device_model"];
        if (data.contains("os_version")) updates.os_version = data["os_version"];
        if (data.contains("app_version")) updates.app_version = data["app_version"];
        if (data.contains("push_token")) updates.push_token = data["push_token"];
        if (data.contains("locale")) updates.locale = data["locale"];
        if (data.contains("timezone")) updates.timezone = data["timezone"];
        if (data.contains("battery_level")) updates.battery_level = data["battery_level"];
        if (data.contains("network_type")) updates.network_type = data["network_type"];
        if (data.contains("signal_strength")) updates.signal_strength = data["signal_strength"];
        if (data.contains("is_enabled")) updates.is_enabled = data["is_enabled"];
        if (data.contains("is_background")) updates.is_background = data["is_background"];

        if (data.contains("capabilities")) {
            for (auto& [key, value] : data["capabilities"].items()) {
                updates.capabilities[key] = value.get<std::string>();
            }
        }
        if (data.contains("preferences")) {
            for (auto& [key, value] : data["preferences"].items()) {
                updates.preferences[key] = value.get<std::string>();
            }
        }

        update_device(device_id, updates);

        json response = {
            {"device_id", device_id},
            {"status", "updated"},
            {"timestamp", get_current_timestamp()}
        };
        return rest_api_->create_json_response(200, response.dump());
    } catch (const json::exception& e) {
        return rest_api_->create_error_response(400, "Invalid JSON: " + std::string(e.what()));
    }
}

APIResponse MobileEndpoints::handle_get_device(const APIRequest& request) {
    std::string device_id = request.path.substr(request.path.find_last_of('/') + 1);
    auto device = get_device(device_id);

    if (device.id.empty()) {
        return rest_api_->create_error_response(404, "Device not found");
    }

    json device_json = {
        {"id", device.id},
        {"user_id", device.user_id},
        {"device_type", device.device_type},
        {"device_model", device.device_model},
        {"os_version", device.os_version},
        {"app_version", device.app_version},
        {"locale", device.locale},
        {"timezone", device.timezone},
        {"registered_at", std::chrono::system_clock::to_time_t(device.registered_at)},
        {"last_active", std::chrono::system_clock::to_time_t(device.last_active)},
        {"is_enabled", device.is_enabled},
        {"is_background", device.is_background},
        {"battery_level", device.battery_level},
        {"network_type", device.network_type},
        {"signal_strength", device.signal_strength},
        {"capabilities", device.capabilities},
        {"preferences", device.preferences}
    };

    return rest_api_->create_json_response(200, device_json.dump());
}

APIResponse MobileEndpoints::handle_unregister_device(const APIRequest& request) {
    std::string device_id = request.path.substr(request.path.find_last_of('/') + 1);
    unregister_device(device_id);

    json response = {
        {"device_id", device_id},
        {"status", "unregistered"},
        {"timestamp", get_current_timestamp()}
    };
    return rest_api_->create_json_response(200, response.dump());
}

APIResponse MobileEndpoints::handle_register_push_token(const APIRequest& request) {
    try {
        json data = json::parse(request.body);
        std::string device_id = request.path.substr(request.path.find_last_of('/') + 1);
        std::string push_token = data["push_token"];

        update_push_token(device_id, push_token);

        json response = {
            {"device_id", device_id},
            {"status", "token_updated"},
            {"timestamp", get_current_timestamp()}
        };
        return rest_api_->create_json_response(200, response.dump());
    } catch (const json::exception& e) {
        return rest_api_->create_error_response(400, "Invalid JSON: " + std::string(e.what()));
    }
}

// Additional handler implementations would follow the same pattern...

// Helper Method Implementations
std::string MobileEndpoints::generate_device_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "mobile_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string MobileEndpoints::generate_notification_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "notif_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string MobileEndpoints::get_current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

bool MobileEndpoints::is_valid_device_type(const std::string& device_type) const {
    return device_type == "ios" || device_type == "android";
}

bool MobileEndpoints::is_valid_network_type(const std::string& network_type) const {
    return network_type == "wifi" || network_type == "cellular" || network_type == "none";
}

std::map<std::string, std::string> MobileEndpoints::get_default_mobile_settings() const {
    return {
        {"auto_optimize", "true"},
        {"background_sync", "true"},
        {"battery_optimization", "true"},
        {"low_data_mode", "false"},
        {"high_quality_previews", "true"},
        {"push_notifications", "true"},
        {"sound_notifications", "true"},
        {"vibration_notifications", "true"},
        {"auto_update", "true"},
        {"offline_mode", "false"}
    };
}

void MobileEndpoints::send_device_push_notification(const MobileDevice& device, const std::string& title, const std::string& message, const std::string& type) {
    if (device.push_token.empty()) {
        Logging::get().warning("No push token for device: {}", device.id);
        return;
    }

    // In a real implementation, this would integrate with:
    // - Firebase Cloud Messaging (FCM) for Android
    // - Apple Push Notification Service (APNS) for iOS
    Logging::get().info("Sending push notification to device {}: {} - {}", device.id, title, message);
}

} // namespace API
} // namespace TurboSnail