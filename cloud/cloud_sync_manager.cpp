/**
 * @file cloud_sync_manager.cpp
 * @brief Implementation of Cloud Synchronization Manager
 */

#include "cloud_sync_manager.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <curl/curl.h>

using json = nlohmann::json;

namespace TurboSnail {
namespace Cloud {

// Constants
const std::string AUTH_HEADER = "Authorization";
const std::string BEARER_PREFIX = "Bearer ";
const std::string CONTENT_TYPE_HEADER = "Content-Type";
const std::string JSON_CONTENT_TYPE = "application/json";
const std::string API_VERSION_HEADER = "X-API-Version";
const std::string API_VERSION = "v1";

// Rate limiting constants
const int MAX_REQUESTS_PER_MINUTE = 60;
const std::chrono::minutes RATE_LIMIT_WINDOW{1};

CloudSyncManager::CloudSyncManager(const CloudSyncConfig& config)
    : config_(config), data_collector_(std::make_shared<DataCollection::DataCollector>()),
      privacy_controls_(std::make_shared<DataCollection::PrivacyControls>(data_collector_)) {

    sync_state_ = SyncState::DISCONNECTED;
    last_sync_time_ = std::chrono::system_clock::time_point{};
}

CloudSyncManager::~CloudSyncManager() {
    shutdown();
}

bool CloudSyncManager::initialize() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    // Initialize data collector
    if (!data_collector_->initialize()) {
        return false;
    }

    // Initialize privacy controls
    if (!privacy_controls_->initialize()) {
        return false;
    }

    // Create API and storage clients
    api_client_ = std::make_unique<CloudApiClient>(config_.api_endpoint);
    storage_client_ = std::make_unique<CloudStorageClient>(config_.storage_endpoint);

    // Load cached account info if available
    load_cached_account();

    // Start background threads
    running_ = true;
    sync_thread_ = std::thread(&CloudSyncManager::sync_worker, this);
    network_monitor_thread_ = std::thread(&CloudSyncManager::network_monitor_worker, this);

    // Start worker threads for parallel operations
    int worker_count = std::min(config_.max_concurrent_uploads + config_.max_concurrent_downloads, 8);
    for (int i = 0; i < worker_count; ++i) {
        worker_threads_.emplace_back([this]() {
            while (running_) {
                process_pending_operations();
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });
    }

    sync_state_ = SyncState::CONNECTING;
    return true;
}

bool CloudSyncManager::shutdown() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (!running_) {
        return true;
    }

    running_ = false;

    // Stop background threads
    if (sync_thread_.joinable()) {
        sync_thread_.join();
    }
    if (network_monitor_thread_.joinable()) {
        network_monitor_thread_.join();
    }

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    // Sync on shutdown if enabled
    if (config_.sync_on_shutdown && sync_state_ == SyncState::CONNECTED) {
        sync_all();
    }

    sync_state_ = SyncState::DISCONNECTED;
    return true;
}

bool CloudSyncManager::sign_in(const std::string& email, const std::string& password) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (sync_state_ == SyncState::CONNECTED) {
        return true; // Already signed in
    }

    try {
        // Attempt authentication
        CloudApiClient::ApiResponse response = api_client_->authenticate(email, password);

        if (response.success && response.status_code == 200) {
            // Parse response to get account info and auth token
            json response_json = json::parse(response.body);

            current_account_.user_id = response_json["user_id"].get<std::string>();
            current_account_.email = email;
            current_account_.display_name = response_json["display_name"].get<std::string>();
            current_account_.account_type = response_json["account_type"].get<std::string>();
            current_account_.storage_limit_mb = response_json["storage_limit"].get<size_t>();
            current_account_.is_premium = response_json["is_premium"].get<bool>();

            // Set auth token for API client
            std::string auth_token = response_json["access_token"].get<std::string>();
            api_client_->set_auth_token(auth_token);
            storage_client_->set_auth_token(auth_token);

            sync_state_ = SyncState::CONNECTED;

            // Load account-specific settings and perform initial sync
            if (config_.sync_on_startup) {
                sync_all();
            }

            if (account_callback_) {
                account_callback_(current_account_);
            }

            return true;
        } else {
            sync_state_ = SyncState::ERROR;
            return false;
        }
    } catch (const std::exception& e) {
        sync_state_ = SyncState::ERROR;
        return false;
    }
}

bool CloudSyncManager::sign_out() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    // Clear local data
    current_account_ = CloudAccount{};
    api_client_->set_auth_token("");
    storage_client_->set_auth_token("");

    // Clear cache
    settings_cache_.clear();
    file_cache_.clear();

    sync_state_ = SyncState::DISCONNECTED;

    // Notify callback
    if (account_callback_) {
        account_callback_(current_account_);
    }

    return true;
}

SyncResult CloudSyncManager::sync_all() {
    SyncResult overall_result;
    overall_result.operation_id = generate_request_id();
    overall_result.timestamp = std::chrono::system_clock::now();

    std::vector<std::future<SyncResult>> sync_results;

    // Perform all sync operations in parallel
    sync_results.emplace_back(std::async(&CloudSyncManager::sync_settings, this));
    sync_results.emplace_back(std::async(&CloudSyncManager::sync_profiles, this));
    sync_results.emplace_back(std::async(&CloudSyncManager::sync_print_history, this));

    // Wait for all operations to complete
    for (auto& future : sync_results) {
        try {
            SyncResult result = future.get();
            overall_result.items_uploaded += result.items_uploaded;
            overall_result.items_downloaded += result.items_downloaded;
            overall_result.conflicts_resolved += result.conflicts_resolved;

            if (!result.success) {
                overall_result.success = false;
                overall_result.error_messages.insert(overall_result.error_messages.end(),
                    result.error_messages.begin(), result.error_messages.end());
            }
        } catch (const std::exception& e) {
            overall_result.success = false;
            overall_result.error_messages.push_back(e.what());
        }
    }

    overall_result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now() - overall_result.timestamp);

    last_sync_time_ = std::chrono::system_clock::now();

    if (sync_callback_) {
        sync_callback_(overall_result);
    }

    return overall_result;
}

SyncResult CloudSyncManager::sync_settings() {
    return perform_sync_operation("sync_settings", [this]() -> SyncResult {
        SyncResult result;
        result.operation_id = generate_request_id();
        result.timestamp = std::chrono::system_clock::now();

        try {
            // Download latest settings from cloud
            CloudApiClient::ApiResponse response = api_client_->download_data("/settings/latest");

            if (response.success && response.status_code == 200) {
                auto cloud_settings = deserialize_settings(response.body);

                // Check for conflicts with local settings
                if (has_local_settings_changes()) {
                    result.conflicts_resolved = resolve_conflicts_automatically().size();
                }

                // Apply cloud settings
                apply_cloud_settings(cloud_settings);
                result.items_downloaded = 1;
            }

            // Upload local settings if they're newer
            if (has_local_settings_changes()) {
                PrintConfig local_settings = get_local_settings();
                std::string serialized = serialize_settings(local_settings);

                auto upload_response = api_client_->upload_data("/settings", serialized);
                if (upload_response.success) {
                    result.items_uploaded = 1;
                    mark_settings_synced();
                }
            }

            result.success = true;
        } catch (const std::exception& e) {
            result.success = false;
            result.error_messages.push_back("Settings sync failed: " + std::string(e.what()));
        }

        return result;
    });
}

SyncResult CloudSyncManager::sync_profiles() {
    return perform_sync_operation("sync_profiles", [this]() -> SyncResult {
        SyncResult result;
        result.operation_id = generate_request_id();
        result.timestamp = std::chrono::system_clock::now();

        try {
            // Sync printer profiles
            auto printer_result = sync_printer_profiles();
            result.items_uploaded += printer_result.items_uploaded;
            result.items_downloaded += printer_result.items_downloaded;
            result.conflicts_resolved += printer_result.conflicts_resolved;

            // Sync material profiles
            auto material_result = sync_material_profiles();
            result.items_uploaded += material_result.items_uploaded;
            result.items_downloaded += material_result.items_downloaded;
            result.conflicts_resolved += material_result.conflicts_resolved;

            // Sync quality presets
            auto preset_result = sync_quality_presets();
            result.items_uploaded += preset_result.items_uploaded;
            result.items_downloaded += preset_result.items_downloaded;
            result.conflicts_resolved += preset_result.conflicts_resolved;

            result.success = true;
        } catch (const std::exception& e) {
            result.success = false;
            result.error_messages.push_back("Profiles sync failed: " + std::string(e.what()));
        }

        return result;
    });
}

SyncResult CloudSyncManager::sync_print_history() {
    return perform_sync_operation("sync_print_history", [this]() -> SyncResult {
        SyncResult result;
        result.operation_id = generate_request_id();
        result.timestamp = std::chrono::system_clock::now();

        try {
            // Upload offline print jobs
            if (!offline_print_jobs_.empty()) {
                for (const auto& job : offline_print_jobs_) {
                    std::string serialized = serialize_print_job(job);
                    auto response = api_client_->upload_data("/print-jobs", serialized);
                    if (response.success) {
                        result.items_uploaded++;
                    }
                }
                offline_print_jobs_.clear();
            }

            // Download recent print history
            CloudApiClient::ApiResponse response = api_client_->download_data("/print-jobs/recent?limit=50");
            if (response.success && response.status_code == 200) {
                json jobs_json = json::parse(response.body);
                for (const auto& job_json : jobs_json["jobs"]) {
                    PrintJobRecord job = deserialize_print_job(job_json.dump());
                    // Store in local database
                    store_print_job_locally(job);
                }
                result.items_downloaded = jobs_json["jobs"].size();
            }

            result.success = true;
        } catch (const std::exception& e) {
            result.success = false;
            result.error_messages.push_back("Print history sync failed: " + std::string(e.what()));
        }

        return result;
    });
}

bool CloudSyncManager::upload_print_job(const PrintJobRecord& job) {
    if (sync_state_ != SyncState::CONNECTED) {
        // Store offline for later sync
        offline_print_jobs_.push_back(job);
        return true;
    }

    try {
        std::string serialized = serialize_print_job(job);
        auto response = api_client_->upload_data("/print-jobs", serialized);
        return response.success;
    } catch (const std::exception& e) {
        return false;
    }
}

std::vector<PrintJobRecord> CloudSyncManager::get_print_history(int limit, int offset) {
    std::vector<PrintJobRecord> jobs;

    if (sync_state_ == SyncState::CONNECTED) {
        try {
            std::string url = "/print-jobs?limit=" + std::to_string(limit) + "&offset=" + std::to_string(offset);
            auto response = api_client_->download_data(url);

            if (response.success && response.status_code == 200) {
                json jobs_json = json::parse(response.body);
                for (const auto& job_json : jobs_json["jobs"]) {
                    jobs.push_back(deserialize_print_job(job_json.dump()));
                }
            }
        } catch (const std::exception& e) {
            // Fall back to local storage
        }
    }

    // Add local print jobs if online fetch failed or we're offline
    if (jobs.empty()) {
        jobs = get_local_print_history(limit, offset);
    }

    return jobs;
}

std::string CloudSyncManager::upload_file(const std::string& local_path, StorageType type, const ProgressCallback& progress) {
    if (sync_state_ != SyncState::CONNECTED) {
        return ""; // Cannot upload when disconnected
    }

    try {
        std::string remote_path = get_storage_path(type) + "/" + std::filesystem::path(local_path).filename().string();
        std::string file_id = storage_client_->upload_file(local_path, remote_path, progress);

        if (!file_id.empty()) {
            // Update account storage usage
            update_storage_usage();
        }

        return file_id;
    } catch (const std::exception& e) {
        return "";
    }
}

bool CloudSyncManager::enable_analytics(bool enabled) {
    return data_collector_->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, enabled);
}

bool CloudSyncManager::is_analytics_enabled() const {
    return data_collector_->is_profile_enabled(DataCollection::DataProfile::PRINT_SETTINGS);
}

bool CloudSyncManager::upload_analytics_data(const std::vector<DataCollection::AnonymizedDataRecord>& data) {
    if (!is_analytics_enabled() || sync_state_ != SyncState::CONNECTED) {
        return false;
    }

    try {
        json analytics_json = json::array();
        for (const auto& record : data) {
            json record_json;
            record_json["data_id"] = record.data_id;
            record_json["profile_type"] = record.profile_type;
            record_json["collected_at"] = std::chrono::system_clock::to_time_t(record.collected_at);
            record_json["anonymized_at"] = std::chrono::system_clock::to_time_t(record.anonymized_at);

            for (const auto& [key, value] : record.parameters) {
                if (std::holds_alternative<double>(value)) {
                    record_json[key] = std::get<double>(value);
                } else if (std::holds_alternative<int>(value)) {
                    record_json[key] = std::get<int>(value);
                } else if (std::holds_alternative<bool>(value)) {
                    record_json[key] = std::get<bool>(value);
                } else if (std::holds_alternative<std::string>(value)) {
                    record_json[key] = std::get<std::string>(value);
                }
            }

            analytics_json.push_back(record_json);
        }

        auto response = api_client_->upload_data("/analytics", analytics_json.dump());
        return response.success;
    } catch (const std::exception& e) {
        return false;
    }
}

CloudSyncManager::SyncStatus CloudSyncManager::get_sync_status() const {
    std::lock_guard<std::mutex> lock(state_mutex_);

    SyncStatus status;
    status.state = sync_state_;
    status.account = current_account_;
    status.last_sync = last_sync_time_;
    status.current_operation = get_current_operation();
    status.current_progress = get_current_progress();

    // Count pending operations
    std::lock_guard<std::mutex> pending_lock(pending_mutex_);
    status.pending_uploads = std::count_if(pending_operations_.begin(), pending_operations_.end(),
        [](const auto& op) { return true; }); // Simplified count
    status.pending_downloads = status.pending_uploads; // Simplified
    status.conflicts_count = conflicts_.size();

    return status;
}

// Background workers
void CloudSyncManager::sync_worker() {
    while (running_) {
        if (config_.auto_sync && sync_state_ == SyncState::CONNECTED) {
            auto time_since_last_sync = std::chrono::system_clock::now() - last_sync_time_;
            if (time_since_last_sync >= config_.sync_interval) {
                sync_all();
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(30));
    }
}

void CloudSyncManager::network_monitor_worker() {
    bool last_online_status = true;

    while (running_) {
        bool currently_online = test_connection();

        if (currently_online != last_online_status) {
            if (currently_online) {
                // Just came back online
                if (config_.enable_offline_mode) {
                    sync_state_ = SyncState::SYNCING;
                    // Process pending syncs with delay
                    std::this_thread::sleep_for(config_.offline_sync_delay);
                    sync_all();
                }
            } else {
                // Just went offline
                sync_state_ = SyncState::OFFLINE;
            }
            last_online_status = currently_online;
        }

        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
}

// Private helper methods
void CloudSyncManager::process_pending_operations() {
    std::function<SyncResult()> operation;

    {
        std::lock_guard<std::mutex> lock(pending_mutex_);
        if (pending_operations_.empty()) {
            return;
        }
        operation = pending_operations_.back();
        pending_operations_.pop_back();
    }

    try {
        SyncResult result = operation();
        if (sync_callback_) {
            sync_callback_(result);
        }
    } catch (const std::exception& e) {
        // Log error
    }
}

std::string CloudSyncManager::serialize_settings(const PrintConfig& config) const {
    json config_json;

    // Serialize all PrintConfig fields
    config_json["layer_height"] = config.layer_height;
    config_json["first_layer_height"] = config.first_layer_height;
    config_json["line_width"] = config.line_width;
    config_json["nozzle_diameter"] = config.nozzle_diameter;
    config_json["print_speed"] = config.print_speed;
    config_json["travel_speed"] = config.travel_speed;
    config_json["nozzle_temperature"] = config.nozzle_temperature;
    config_json["bed_temperature"] = config.bed_temperature;
    config_json["perimeter_count"] = config.perimeter_count;
    config_json["infill_density_percent"] = config.infill_density_percent;
    // Add more fields as needed

    config_json["timestamp"] = std::chrono::system_clock::now().time_since_epoch().count();
    config_json["device_id"] = get_device_id();

    return config_json.dump();
}

PrintConfig CloudSyncManager::deserialize_settings(const std::string& data) const {
    PrintConfig config;

    try {
        json config_json = json::parse(data);

        // Deserialize fields
        config.layer_height = config_json.value("layer_height", 0.2);
        config.first_layer_height = config_json.value("first_layer_height", 0.3);
        config.line_width = config_json.value("line_width", 0.4);
        config.nozzle_diameter = config_json.value("nozzle_diameter", 0.4);
        config.print_speed = config_json.value("print_speed", 50.0);
        config.travel_speed = config_json.value("travel_speed", 150.0);
        config.nozzle_temperature = config_json.value("nozzle_temperature", 210.0);
        config.bed_temperature = config_json.value("bed_temperature", 60.0);
        config.perimeter_count = config_json.value("perimeter_count", 2);
        config.infill_density_percent = config_json.value("infill_density_percent", 20.0);
        // Add more fields as needed

    } catch (const std::exception& e) {
        // Return default config on error
    }

    return config;
}

std::string CloudSyncManager::serialize_print_job(const PrintJobRecord& job) const {
    json job_json;

    job_json["job_id"] = job.job_id;
    job_json["model_name"] = job.model_name;
    job_json["model_file_id"] = job.model_file_id;
    job_json["gcode_file_id"] = job.gcode_file_id;
    job_json["printer_profile_name"] = job.printer_profile_name;
    job_json["material_profile_name"] = job.material_profile_name;
    job_json["start_time"] = std::chrono::system_clock::to_time_t(job.start_time);
    job_json["end_time"] = std::chrono::system_clock::to_time_t(job.end_time);
    job_json["completed_successfully"] = job.completed_successfully;
    job_json["print_time_hours"] = job.print_time_hours;
    job_json["filament_used_grams"] = job.filament_used_grams;
    job_json["quality_rating"] = job.quality_rating;
    job_json["user_notes"] = job.user_notes;
    job_json["user_rating"] = job.user_rating;
    job_json["device_id"] = job.device_id;
    job_json["is_public"] = job.is_public;
    job_json["tags"] = job.tags;

    // Serialize config (simplified)
    json config_json;
    config_json["layer_height"] = job.config.layer_height;
    config_json["nozzle_temperature"] = job.config.nozzle_temperature;
    config_json["bed_temperature"] = job.config.bed_temperature;
    job_json["config"] = config_json;

    return job_json.dump();
}

PrintJobRecord CloudSyncManager::deserialize_print_job(const std::string& data) const {
    PrintJobRecord job;

    try {
        json job_json = json::parse(data);

        job.job_id = job_json.value("job_id", "");
        job.model_name = job_json.value("model_name", "");
        job.model_file_id = job_json.value("model_file_id", "");
        job.gcode_file_id = job_json.value("gcode_file_id", "");
        job.printer_profile_name = job_json.value("printer_profile_name", "");
        job.material_profile_name = job_json.value("material_profile_name", "");
        job.start_time = std::chrono::system_clock::from_time_t(job_json.value("start_time", 0));
        job.end_time = std::chrono::system_clock::from_time_t(job_json.value("end_time", 0));
        job.completed_successfully = job_json.value("completed_successfully", false);
        job.print_time_hours = job_json.value("print_time_hours", 0.0);
        job.filament_used_grams = job_json.value("filament_used_grams", 0.0);
        job.quality_rating = job_json.value("quality_rating", "");
        job.user_notes = job_json.value("user_notes", "");
        job.user_rating = job_json.value("user_rating", 0);
        job.device_id = job_json.value("device_id", "");
        job.is_public = job_json.value("is_public", false);
        job.tags = job_json.value("tags", std::vector<std::string>{});

        // Deserialize config (simplified)
        if (job_json.contains("config")) {
            auto config_json = job_json["config"];
            job.config.layer_height = config_json.value("layer_height", 0.2);
            job.config.nozzle_temperature = config_json.value("nozzle_temperature", 210.0);
            job.config.bed_temperature = config_json.value("bed_temperature", 60.0);
        }

    } catch (const std::exception& e) {
        // Return empty job on error
    }

    return job;
}

std::string CloudSyncManager::generate_request_id() const {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dist(1, UINT64_MAX);

    std::stringstream ss;
    ss << "req_" << std::hex << dist(gen) << "_" << std::chrono::system_clock::now().time_since_epoch().count();
    return ss.str();
}

bool CloudSyncManager::test_connection() {
    try {
        auto response = api_client_->download_data("/health");
        return response.success && response.status_code == 200;
    } catch (const std::exception& e) {
        return false;
    }
}

SyncResult CloudSyncManager::perform_sync_operation(const std::string& operation, const std::function<SyncResult()>& func) {
    sync_state_ = SyncState::SYNCING;

    try {
        SyncResult result = func();
        if (result.success) {
            sync_state_ = SyncState::SYNCED;
        } else {
            sync_state_ = SyncState::ERROR;
        }
        return result;
    } catch (const std::exception& e) {
        sync_state_ = SyncState::ERROR;
        SyncResult error_result;
        error_result.success = false;
        error_result.error_messages.push_back(e.what());
        return error_result;
    }
}

std::string CloudSyncManager::get_storage_path(StorageType type) const {
    switch (type) {
        case StorageType::SETTINGS:
            return "/settings";
        case StorageType::PROFILES:
            return "/profiles";
        case StorageType::PRINT_HISTORY:
            return "/print-history";
        case StorageType::MODELS:
            return "/models";
        case StorageType::GCODE:
            return "/gcode";
        case StorageType::ANALYTICS:
            return "/analytics";
        case StorageType::BACKUP:
            return "/backup";
        default:
            return "/unknown";
    }
}

// Placeholder implementations for various helper methods
bool CloudSyncManager::has_local_settings_changes() const { return true; }
PrintConfig CloudSyncManager::get_local_settings() const { return PrintConfig{}; }
void CloudSyncManager::apply_cloud_settings(const PrintConfig& config) {}
void CloudSyncManager::mark_settings_synced() {}
SyncResult CloudSyncManager::sync_printer_profiles() { return SyncResult{}; }
SyncResult CloudSyncManager::sync_material_profiles() { return SyncResult{}; }
SyncResult CloudSyncManager::sync_quality_presets() { return SyncResult{}; }
std::vector<std::string> CloudSyncManager::resolve_conflicts_automatically() { return {}; }
void CloudSyncManager::store_print_job_locally(const PrintJobRecord& job) {}
std::vector<PrintJobRecord> CloudSyncManager::get_local_print_history(int limit, int offset) { return {}; }
void CloudSyncManager::update_storage_usage() {}
std::string CloudSyncManager::get_current_operation() const { return ""; }
double CloudSyncManager::get_current_progress() const { return 0.0; }
std::string CloudSyncManager::get_device_id() const { return "default_device"; }
void CloudSyncManager::load_cached_account() {}

// CloudApiClient implementation
CloudApiClient::CloudApiClient(const std::string& base_url, const std::string& auth_token)
    : base_url_(base_url), auth_token_(auth_token), timeout_seconds_(30) {

    // Initialize HTTP client (using libcurl)
    curl_global_init(CURL_GLOBAL_DEFAULT);
    http_client_ = curl_easy_init();
}

CloudApiClient::~CloudApiClient() {
    if (http_client_) {
        curl_easy_cleanup(http_client_);
    }
    curl_global_cleanup();
}

CloudApiClient::ApiResponse CloudApiClient::authenticate(const std::string& email, const std::string& password) {
    json auth_data = {
        {"email", email},
        {"password", password}
    };

    return make_request("POST", "/auth/login", auth_data.dump());
}

CloudApiClient::ApiResponse CloudApiClient::download_data(const std::string& endpoint) {
    return make_request("GET", endpoint);
}

CloudApiClient::ApiResponse CloudApiClient::upload_data(const std::string& endpoint, const std::string& data, const std::map<std::string, std::string>& headers) {
    auto all_headers = get_default_headers();
    all_headers.insert(headers.begin(), headers.end());

    return make_request("POST", endpoint, data, all_headers);
}

CloudApiClient::ApiResponse CloudApiClient::make_request(const std::string& method, const std::string& endpoint, const std::string& body, const std::map<std::string, std::string>& headers) {
    ApiResponse response;
    response.success = false;

    if (!http_client_) {
        response.error_message = "HTTP client not initialized";
        return response;
    }

    std::string url = build_url(endpoint);

    // Set up curl options
    curl_easy_setopt(http_client_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(http_client_, CURLOPT_TIMEOUT, timeout_seconds_);

    // Set HTTP method
    if (method == "POST") {
        curl_easy_setopt(http_client_, CURLOPT_POST, 1L);
        if (!body.empty()) {
            curl_easy_setopt(http_client_, CURLOPT_POSTFIELDS, body.c_str());
            curl_easy_setopt(http_client_, CURLOPT_POSTFIELDSIZE, body.length());
        }
    } else if (method == "GET") {
        curl_easy_setopt(http_client_, CURLOPT_HTTPGET, 1L);
    }

    // Set headers
    struct curl_slist* headers_list = nullptr;
    auto default_headers = get_default_headers();

    for (const auto& [key, value] : default_headers) {
        std::string header = key + ": " + value;
        headers_list = curl_slist_append(headers_list, header.c_str());
    }

    for (const auto& [key, value] : headers) {
        std::string header = key + ": " + value;
        headers_list = curl_slist_append(headers_list, header.c_str());
    }

    curl_easy_setopt(http_client_, CURLOPT_HTTPHEADER, headers_list);

    // Set response callback
    std::string response_body;
    curl_easy_setopt(http_client_, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, void* userp) -> size_t {
        size_t total_size = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), total_size);
        return total_size;
    });
    curl_easy_setopt(http_client_, CURLOPT_WRITEDATA, &response_body);

    // Perform the request
    CURLcode res = curl_easy_perform(http_client_);

    if (res == CURLE_OK) {
        long status_code;
        curl_easy_getinfo(http_client_, CURLINFO_RESPONSE_CODE, &status_code);

        response.status_code = static_cast<int>(status_code);
        response.body = response_body;
        response.success = (status_code >= 200 && status_code < 300);

        if (status_code == 401) {
            response.error_message = "Authentication failed";
        } else if (status_code >= 400 && status_code < 500) {
            response.error_message = "Client error: " + std::to_string(status_code);
        } else if (status_code >= 500) {
            response.error_message = "Server error: " + std::to_string(status_code);
        }
    } else {
        response.error_message = curl_easy_strerror(res);
    }

    curl_slist_free_all(headers_list);

    return response;
}

std::string CloudApiClient::build_url(const std::string& endpoint) const {
    return base_url_ + endpoint;
}

std::map<std::string, std::string> CloudApiClient::get_default_headers() const {
    std::map<std::string, std::string> headers;

    headers[CONTENT_TYPE_HEADER] = JSON_CONTENT_TYPE;
    headers[API_VERSION_HEADER] = API_VERSION;
    headers["User-Agent"] = "TurboSnail/1.0";

    if (!auth_token_.empty()) {
        headers[AUTH_HEADER] = BEARER_PREFIX + auth_token_;
    }

    return headers;
}

// CloudStorageClient implementation
CloudStorageClient::CloudStorageClient(const std::string& storage_url, const std::string& auth_token)
    : storage_url_(storage_url), auth_token_(auth_token), chunk_size_(5 * 1024 * 1024), max_concurrent_transfers_(3) {
}

CloudStorageClient::~CloudStorageClient() = default;

std::string CloudStorageClient::upload_file(const std::string& local_path, const std::string& remote_path, const ProgressCallback& progress) {
    // This would implement chunked file upload to cloud storage
    // For now, return a placeholder file ID
    return "file_" + std::to_string(std::hash<std::string>{}(local_path));
}

bool CloudStorageClient::download_file(const std::string& remote_path, const std::string& local_path, const ProgressCallback& progress) {
    // This would implement chunked file download from cloud storage
    // For now, return false
    return false;
}

} // namespace Cloud
} // namespace TurboSnail