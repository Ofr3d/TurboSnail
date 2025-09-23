/**
 * @file cloud_sync_manager.hpp
 * @brief Cloud Synchronization Manager for TurboSnail
 *
 * Provides comprehensive cloud synchronization capabilities including:
 * - User authentication and account management
 * - Settings and profile synchronization
 * - Print history and job tracking
 * - Cloud storage for models and G-code
 * - Data collection with privacy controls
 * - Offline support and conflict resolution
 *
 * @author TurboSnail Cloud Integration Team
 */

#pragma once

#include <string>
#include <memory>
#include <vector>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <optional>
#include <variant>

#include "../output/data_collection/data_collector.hpp"
#include "../output/data_collection/privacy_controls.hpp"
#include "../config/gcode/print_config.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"
#include "../config/presets/quality_preset.hpp"

namespace TurboSnail {
namespace Cloud {

// Cloud synchronization states
enum class SyncState {
    DISCONNECTED,    // No cloud connection
    CONNECTING,      // Establishing connection
    CONNECTED,       // Connected to cloud
    SYNCING,         // Synchronizing data
    SYNCED,          // All data synchronized
    CONFLICT,        // Sync conflict detected
    ERROR,           // Sync error occurred
    OFFLINE          // Working offline
};

// Cloud storage types
enum class StorageType {
    SETTINGS,        // User settings and preferences
    PROFILES,        // Printer and material profiles
    PRINT_HISTORY,   // Print job history
    MODELS,          // 3D model files
    GCODE,           // Generated G-code files
    ANALYTICS,       // Collected analytics data
    BACKUP           // Complete backup data
};

// User account information
struct CloudAccount {
    std::string user_id;
    std::string email;
    std::string display_name;
    std::string account_type;  // free, premium, enterprise
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_login;

    // Account limits
    size_t storage_limit_mb = 1000;     // Default 1GB for free tier
    size_t storage_used_mb = 0;
    int max_sync_devices = 3;
    int current_sync_devices = 1;

    // Subscription status
    bool is_premium = false;
    std::chrono::system_clock::time_point subscription_expires;

    // Privacy settings
    bool share_analytics = false;
    bool enable_cloud_sync = true;
    bool auto_backup = true;
};

// Sync conflict resolution strategies
enum class ConflictResolution {
    LOCAL_WINS,      // Use local version
    CLOUD_WINS,      // Use cloud version
    MERGE,           // Attempt to merge changes
    MANUAL           // Require user intervention
};

// Sync operation result
struct SyncResult {
    bool success = false;
    std::string message;
    std::string operation_id;
    std::chrono::system_clock::time_point timestamp;
    size_t items_uploaded = 0;
    size_t items_downloaded = 0;
    size_t conflicts_resolved = 0;
    std::vector<std::string> error_messages;

    // Performance metrics
    std::chrono::milliseconds duration{0};
    size_t bytes_transferred = 0;
};

// Cloud file metadata
struct CloudFile {
    std::string file_id;
    std::string filename;
    std::string file_path;
    size_t file_size = 0;
    std::string content_type;
    std::string checksum;  // SHA-256 hash
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::string owner_id;
    bool is_shared = false;
    std::map<std::string, std::string> metadata;
};

// Print job record for cloud storage
struct PrintJobRecord {
    std::string job_id;
    std::string model_name;
    std::string model_file_id;  // Cloud file ID
    std::string gcode_file_id;  // Cloud file ID

    // Print configuration
    PrintConfig config;
    std::string printer_profile_name;
    std::string material_profile_name;

    // Print results
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    bool completed_successfully = false;
    double print_time_hours = 0.0;
    double filament_used_grams = 0.0;

    // Quality metrics
    std::string quality_rating;  // excellent, good, fair, poor
    std::vector<std::string> issues_encountered;

    // User feedback
    std::string user_notes;
    int user_rating = 0;  // 1-5 stars

    // Cloud metadata
    std::string device_id;
    std::string location;
    bool is_public = false;
    std::vector<std::string> tags;
};

// Cloud synchronization configuration
struct CloudSyncConfig {
    // Connection settings
    std::string api_endpoint = "https://api.turbosnail.cloud";
    std::string storage_endpoint = "https://storage.turbosnail.cloud";
    int timeout_seconds = 30;
    int max_retries = 3;

    // Sync behavior
    bool auto_sync = true;
    std::chrono::seconds sync_interval{300};  // 5 minutes
    bool sync_on_startup = true;
    bool sync_on_shutdown = true;

    // Conflict resolution
    ConflictResolution default_conflict_resolution = ConflictResolution::MERGE;
    bool notify_on_conflict = true;

    // Bandwidth and performance
    size_t max_concurrent_uploads = 2;
    size_t max_concurrent_downloads = 3;
    size_t chunk_size_mb = 5;  // For large file transfers

    // Privacy and security
    bool encrypt_data = true;
    bool compress_data = true;
    std::string encryption_key;  // Derived from user password

    // Offline support
    bool enable_offline_mode = true;
    std::chrono::hours offline_sync_delay{1};  // Sync when back online
};

// Cloud sync event callbacks
using SyncCallback = std::function<void(const SyncResult&)>;
using ConflictCallback = std::function<void(const std::string&, ConflictResolution)>;
using AccountCallback = std::function<void(const CloudAccount&)>;
using ProgressCallback = std::function<void(double, const std::string&)>;

/**
 * @brief Main Cloud Synchronization Manager
 *
 * Handles all cloud operations including authentication, data synchronization,
 * file storage, print history, and analytics collection with privacy controls.
 */
class CloudSyncManager {
public:
    explicit CloudSyncManager(const CloudSyncConfig& config = CloudSyncConfig{});
    ~CloudSyncManager();

    // Lifecycle management
    bool initialize();
    bool shutdown();
    bool is_connected() const { return sync_state_ == SyncState::CONNECTED; }
    SyncState get_sync_state() const { return sync_state_; }

    // Authentication and account management
    bool sign_in(const std::string& email, const std::string& password);
    bool sign_out();
    bool create_account(const std::string& email, const std::string& password, const std::string& display_name);
    bool reset_password(const std::string& email);
    CloudAccount get_account_info() const;
    bool update_account_info(const CloudAccount& account);

    // Cloud synchronization control
    SyncResult sync_all();
    SyncResult sync_settings();
    SyncResult sync_profiles();
    SyncResult sync_print_history();
    SyncResult sync_files(StorageType type);
    void start_auto_sync();
    void stop_auto_sync();

    // Settings and profile synchronization
    bool upload_settings(const PrintConfig& config);
    std::optional<PrintConfig> download_settings();
    bool upload_printer_profile(const std::string& name, const config::PrinterProfile& profile);
    std::optional<config::PrinterProfile> download_printer_profile(const std::string& name);
    bool upload_material_profile(const std::string& name, const config::MaterialProfile& profile);
    std::optional<config::MaterialProfile> download_material_profile(const std::string& name);
    bool upload_quality_preset(const std::string& name, const config::QualityPreset& preset);
    std::optional<config::QualityPreset> download_quality_preset(const std::string& name);

    // File storage operations
    std::string upload_file(const std::string& local_path, StorageType type, const ProgressCallback& progress = nullptr);
    bool download_file(const std::string& file_id, const std::string& local_path, const ProgressCallback& progress = nullptr);
    bool delete_file(const std::string& file_id);
    std::vector<CloudFile> list_files(StorageType type, const std::string& search_pattern = "");
    CloudFile get_file_info(const std::string& file_id);

    // Print history management
    bool upload_print_job(const PrintJobRecord& job);
    std::vector<PrintJobRecord> get_print_history(int limit = 50, int offset = 0);
    std::optional<PrintJobRecord> get_print_job(const std::string& job_id);
    bool delete_print_job(const std::string& job_id);
    std::vector<PrintJobRecord> get_public_prints(int limit = 20);

    // Analytics and data collection
    bool enable_analytics(bool enabled);
    bool is_analytics_enabled() const;
    bool upload_analytics_data(const std::vector<DataCollection::AnonymizedDataRecord>& data);
    std::vector<std::map<std::string, std::variant<double, int, bool, std::string>>> get_aggregated_analytics(
        const std::string& metric_type,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time);

    // Offline support
    bool is_offline_mode() const;
    void set_offline_mode(bool offline);
    std::vector<SyncResult> get_pending_syncs();
    bool resolve_conflict(const std::string& item_id, ConflictResolution resolution);

    // Configuration and callbacks
    void set_config(const CloudSyncConfig& config);
    CloudSyncConfig get_config() const;
    void set_sync_callback(const SyncCallback& callback);
    void set_conflict_callback(const ConflictCallback& callback);
    void set_account_callback(const AccountCallback& callback);
    void set_progress_callback(const ProgressCallback& callback);

    // Status and diagnostics
    struct SyncStatus {
        SyncState state;
        CloudAccount account;
        std::chrono::system_clock::time_point last_sync;
        size_t pending_uploads = 0;
        size_t pending_downloads = 0;
        size_t conflicts_count = 0;
        std::string current_operation;
        double current_progress = 0.0;
    };

    SyncStatus get_sync_status() const;
    std::vector<SyncResult> get_recent_syncs(int limit = 10) const;
    bool test_connection();

    // Privacy and security
    bool export_user_data(const std::string& export_path);
    bool request_data_deletion();
    bool update_privacy_settings(const DataCollection::PrivacyPreferences& preferences);
    DataCollection::PrivacyPreferences get_privacy_settings() const;

private:
    // Core components
    CloudSyncConfig config_;
    std::unique_ptr<class CloudApiClient> api_client_;
    std::unique_ptr<class CloudStorageClient> storage_client_;
    std::shared_ptr<DataCollection::DataCollector> data_collector_;
    std::shared_ptr<DataCollection::PrivacyControls> privacy_controls_;

    // State management
    mutable std::mutex state_mutex_;
    std::atomic<SyncState> sync_state_{SyncState::DISCONNECTED};
    CloudAccount current_account_;
    std::chrono::system_clock::time_point last_sync_time_;

    // Background operations
    std::atomic<bool> running_{false};
    std::thread sync_thread_;
    std::thread network_monitor_thread_;
    std::vector<std::thread> worker_threads_;

    // Pending operations
    std::vector<std::function<SyncResult()>> pending_operations_;
    mutable std::mutex pending_mutex_;

    // Conflict management
    std::map<std::string, std::pair<std::string, std::string>> conflicts_; // item_id -> local_version, cloud_version

    // Callbacks
    SyncCallback sync_callback_;
    ConflictCallback conflict_callback_;
    AccountCallback account_callback_;
    ProgressCallback progress_callback_;

    // Cache and offline storage
    std::unordered_map<std::string, std::string> settings_cache_;
    std::unordered_map<std::string, CloudFile> file_cache_;
    std::vector<PrintJobRecord> offline_print_jobs_;

    // Rate limiting and performance
    std::chrono::system_clock::time_point last_api_call_;
    std::map<std::string, std::chrono::system_clock::time_point> rate_limits_;

    // Private methods
    void sync_worker();
    void network_monitor_worker();
    void process_pending_operations();

    // Cloud API operations
    bool authenticate(const std::string& email, const std::string& password);
    bool refresh_authentication();
    SyncResult perform_sync_operation(const std::string& operation, const std::function<SyncResult()>& func);

    // Data serialization and deserialization
    std::string serialize_settings(const PrintConfig& config) const;
    PrintConfig deserialize_settings(const std::string& data) const;
    std::string serialize_print_job(const PrintJobRecord& job) const;
    PrintJobRecord deserialize_print_job(const std::string& data) const;

    // Conflict resolution
    bool detect_conflicts();
    std::vector<std::string> resolve_conflicts_automatically();

    // Cache management
    void update_cache(const std::string& key, const std::string& value);
    std::optional<std::string> get_from_cache(const std::string& key) const;
    void clear_expired_cache();

    // Error handling and retry logic
    bool should_retry(const std::string& error_type) const;
    std::chrono::milliseconds get_backoff_delay(int attempt) const;
    void handle_api_error(const std::string& operation, const std::string& error);

    // Security and encryption
    std::string encrypt_data(const std::string& data) const;
    std::string decrypt_data(const std::string& encrypted_data) const;
    std::string generate_checksum(const std::string& data) const;

    // Utility methods
    std::string generate_request_id() const;
    bool is_rate_limited(const std::string& operation) const;
    void update_rate_limit(const std::string& operation);
    std::string get_storage_path(StorageType type) const;

    // Compliance and privacy
    void log_data_access(const std::string& operation, const std::string& data_type);
    bool ensure_data_compliance(const std::string& data) const;
};

/**
 * @brief Cloud API Client for HTTP communication
 */
class CloudApiClient {
public:
    struct ApiResponse {
        int status_code = 0;
        std::string body;
        std::map<std::string, std::string> headers;
        bool success = false;
        std::string error_message;
    };

    explicit CloudApiClient(const std::string& base_url, const std::string& auth_token = "");
    ~CloudApiClient();

    // Authentication
    ApiResponse authenticate(const std::string& email, const std::string& password);
    ApiResponse refresh_token(const std::string& refresh_token);

    // Account management
    ApiResponse get_account_info();
    ApiResponse update_account_info(const std::string& account_data);

    // Data operations
    ApiResponse upload_data(const std::string& endpoint, const std::string& data, const std::map<std::string, std::string>& headers = {});
    ApiResponse download_data(const std::string& endpoint);
    ApiResponse delete_data(const std::string& endpoint);

    // Configuration
    void set_timeout(int seconds);
    void set_auth_token(const std::string& token);
    void set_user_agent(const std::string& agent);

private:
    std::string base_url_;
    std::string auth_token_;
    std::string user_agent_;
    int timeout_seconds_;

    // HTTP client implementation
    class HttpClient* http_client_;

    // Private methods
    ApiResponse make_request(const std::string& method, const std::string& endpoint,
                            const std::string& body = "", const std::map<std::string, std::string>& headers = {});
    std::string build_url(const std::string& endpoint) const;
    std::map<std::string, std::string> get_default_headers() const;
};

/**
 * @brief Cloud Storage Client for file operations
 */
class CloudStorageClient {
public:
    explicit CloudStorageClient(const std::string& storage_url, const std::string& auth_token = "");
    ~CloudStorageClient();

    // File operations
    std::string upload_file(const std::string& local_path, const std::string& remote_path,
                           const ProgressCallback& progress = nullptr);
    bool download_file(const std::string& remote_path, const std::string& local_path,
                       const ProgressCallback& progress = nullptr);
    bool delete_file(const std::string& file_id);
    std::vector<CloudFile> list_files(const std::string& prefix = "");
    CloudFile get_file_info(const std::string& file_id);

    // Configuration
    void set_chunk_size(size_t size_mb);
    void set_max_concurrent_transfers(int count);

private:
    std::string storage_url_;
    std::string auth_token_;
    size_t chunk_size_;
    int max_concurrent_transfers_;

    // Storage client implementation
    class StorageClientImpl* storage_client_;

    // Private methods
    std::string initiate_upload(const std::string& filename, size_t file_size);
    bool upload_chunk(const std::string& upload_id, const std::string& chunk_data, int chunk_number);
    bool complete_upload(const std::string& upload_id);
    bool download_in_chunks(const std::string& file_id, const std::string& local_path,
                           const ProgressCallback& progress);
};

} // namespace Cloud
} // namespace TurboSnail