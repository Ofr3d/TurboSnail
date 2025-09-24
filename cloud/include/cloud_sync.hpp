#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <filesystem>

namespace TurboSnail {
namespace Cloud {

/**
 * @brief Cloud Sync System for cross-device synchronization
 *
 * Provides cloud-based profile storage, settings synchronization,
 * collaborative printing, and print history analytics.
 */
class CloudSyncSystem {
public:
    struct CloudProfile {
        std::string profile_id;
        std::string user_id;
        std::string profile_name;
        std::string profile_type; // "printer", "material", "quality", "user"
        std::map<std::string, std::string> settings;
        std::string description;
        std::vector<std::string> tags;
        bool is_public = false;
        bool is_shared = false;
        std::vector<std::string> shared_with;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point updated_at;
        std::chrono::system_clock::time_point last_synced;
        std::string version;
        int download_count = 0;
        double rating = 0.0;
        int rating_count = 0;
        std::string author_name;
        std::string thumbnail_url;
    };

    struct SyncOperation {
        enum class Type {
            UPLOAD,
            DOWNLOAD,
            UPDATE,
            DELETE,
            CONFLICT_RESOLVE
        };

        std::string operation_id;
        Type type;
        std::string resource_type; // "profile", "settings", "print_history"
        std::string resource_id;
        std::string local_path;
        std::string cloud_path;
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point completed_at;
        bool is_successful = false;
        std::string error_message;
        int progress_percentage = 0;
        int64_t bytes_transferred = 0;
        int64_t total_bytes = 0;
    };

    struct PrintHistory {
        std::string print_id;
        std::string user_id;
        std::string model_filename;
        std::string gcode_filename;
        std::map<std::string, std::string> settings_used;
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point completed_at;
        double print_duration_hours = 0.0;
        bool is_successful = false;
        std::string failure_reason;
        double material_used_mm = 0.0;
        double estimated_cost = 0.0;
        std::string printer_used;
        std::string quality_rating;
        std::vector<std::string> tags;
        std::map<std::string, double> metrics;
        std::string thumbnail_url;
        bool is_shared = false;
        std::vector<std::string> comments;
    };

    struct CollaborativeSession {
        std::string session_id;
        std::string session_name;
        std::string owner_id;
        std::string model_file;
        std::map<std::string, std::string> shared_settings;
        std::vector<std::string> participants;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point last_activity;
        bool is_active = true;
        bool allow_edits = true;
        int max_participants = 10;
        std::string status;
        std::vector<std::string> pending_invitations;
    };

    struct CloudConfig {
        // Connection settings
        std::string api_endpoint = "https://api.turbosnail.cloud/v1";
        std::string auth_token;
        std::string refresh_token;
        std::chrono::seconds timeout = std::chrono::seconds(30);
        int max_retries = 3;
        bool enable_compression = true;
        bool enable_encryption = true;

        // Sync settings
        bool auto_sync = true;
        std::chrono::seconds sync_interval = std::chrono::minutes(5);
        bool sync_on_startup = true;
        bool sync_on_change = true;
        bool conflict_resolution_auto = false;
        bool keep_local_backups = true;
        int max_backup_count = 5;

        // Profile settings
        bool share_profiles_anonymously = false;
        bool auto_download_community_profiles = true;
        std::vector<std::string> preferred_profile_categories;
        double min_profile_rating = 3.0;

        // Privacy settings
        bool analytics_enabled = true;
        bool crash_reports_enabled = true;
        bool usage_statistics_enabled = true;
        bool print_history_sharing_enabled = false;
        bool anonymous_data_collection = true;

        // Bandwidth settings
        int max_upload_speed_mbps = 10;
        int max_download_speed_mbps = 50;
        bool sync_only_on_wifi = true;
        bool pause_sync_when_metered = true;

        // Security settings
        bool two_factor_auth = false;
        bool session_timeout_enabled = true;
        std::chrono::minutes session_timeout = std::chrono::minutes(30);
        bool require_device_approval = true;
    };

    CloudSyncSystem(const CloudConfig& config = CloudConfig());
    ~CloudSyncSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;
    bool is_connected() const;

    // Authentication
    bool authenticate(const std::string& username, const std::string& password);
    bool authenticate_with_token(const std::string& auth_token);
    bool refresh_authentication();
    void logout();
    bool is_authenticated() const;
    std::string get_user_id() const;
    std::string get_user_email() const;

    // Cloud profile management
    std::string upload_profile(const CloudProfile& profile);
    bool download_profile(const std::string& profile_id, CloudProfile& profile);
    bool update_profile(const std::string& profile_id, const CloudProfile& updates);
    bool delete_profile(const std::string& profile_id);
    std::vector<CloudProfile> search_profiles(const std::string& query, const std::vector<std::string>& categories);
    std::vector<CloudProfile> get_user_profiles();
    std::vector<CloudProfile> get_community_profiles(int limit = 50, int offset = 0);
    bool rate_profile(const std::string& profile_id, double rating, const std::string& comment = "");

    // Profile synchronization
    bool sync_profile(const std::string& profile_id);
    bool sync_all_profiles();
    std::vector<std::string> get_out_of_sync_profiles();
    bool resolve_profile_conflict(const std::string& profile_id, const std::string& resolution_strategy);

    // Print history management
    std::string upload_print_history(const PrintHistory& history);
    std::vector<PrintHistory> get_print_history(int limit = 100, int offset = 0);
    bool delete_print_history(const std::string& print_id);
    std::map<std::string, double> get_print_analytics(const std::chrono::system_clock::time_point& start_date,
                                                      const std::chrono::system_clock::time_point& end_date);
    std::vector<PrintHistory> get_shared_prints(const std::string& user_id, int limit = 50);

    // Collaborative printing
    std::string create_collaborative_session(const CollaborativeSession& session);
    bool join_collaborative_session(const std::string& session_id, const std::string& user_id);
    bool leave_collaborative_session(const std::string& session_id);
    bool update_session_settings(const std::string& session_id, const std::map<std::string, std::string>& settings);
    bool invite_to_session(const std::string& session_id, const std::string& user_email);
    std::vector<CollaborativeSession> get_user_sessions();
    std::vector<CollaborativeSession> get_public_sessions();
    bool send_session_message(const std::string& session_id, const std::string& message);
    bool broadcast_session_change(const std::string& session_id, const std::string& change_type, const std::string& data);

    // Sync operations
    std::vector<SyncOperation> get_sync_history(int limit = 100);
    bool cancel_sync_operation(const std::string& operation_id);
    SyncOperation get_sync_operation_status(const std::string& operation_id);
    void pause_syncing();
    void resume_syncing();
    bool is_syncing() const;
    void force_sync();

    // Cloud storage
    std::string upload_file(const std::string& local_path, const std::string& cloud_folder = "");
    bool download_file(const std::string& cloud_path, const std::string& local_path);
    bool delete_cloud_file(const std::string& cloud_path);
    std::vector<std::string> list_cloud_files(const std::string& folder = "");
    int64_t get_cloud_storage_usage();
    int64_t get_cloud_storage_limit();

    // Configuration management
    void update_config(const CloudConfig& config);
    CloudConfig get_config() const;
    bool save_config_to_file(const std::string& filepath);
    bool load_config_from_file(const std::string& filepath);

    // Event handling and callbacks
    void set_sync_callback(std::function<void(const SyncOperation&)> callback);
    void set_auth_callback(std::function<void(bool)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);
    void set_progress_callback(std::function<void(const std::string&, int)> callback);

    // Status and information
    std::string get_status() const;
    std::string get_last_error() const;
    std::map<std::string, std::string> get_connection_info() const;
    std::chrono::system_clock::time_point get_last_sync_time() const;

    // Utility functions
    bool test_connection();
    bool validate_auth_token();
    std::string generate_unique_id();
    std::string compress_data(const std::string& data);
    std::string decompress_data(const std::string& compressed_data);
    std::string encrypt_data(const std::string& data);
    std::string decrypt_data(const std::string& encrypted_data);

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Core state
    CloudConfig config_;
    bool initialized_;
    bool connected_;
    bool authenticated_;
    std::string user_id_;
    std::string user_email_;
    std::string auth_token_;
    std::string refresh_token_;
    std::chrono::system_clock::time_point token_expiry_;
    std::string last_error_;
    std::string status_;

    // Sync state
    std::atomic<bool> syncing_;
    std::atomic<bool> sync_paused_;
    std::vector<SyncOperation> sync_operations_;
    mutable std::mutex sync_mutex_;
    std::chrono::system_clock::time_point last_sync_time_;

    // Event callbacks
    std::function<void(const SyncOperation&)> sync_callback_;
    std::function<void(bool)> auth_callback_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(const std::string&, int)> progress_callback_;

    // Background sync thread
    std::thread sync_thread_;
    std::atomic<bool> should_stop_;
    std::condition_variable sync_cv_;
    mutable std::mutex sync_thread_mutex_;

    // Cache and local storage
    std::map<std::string, CloudProfile> profile_cache_;
    std::map<std::string, PrintHistory> print_history_cache_;
    std::map<std::string, CollaborativeSession> session_cache_;
    mutable std::mutex cache_mutex_;

    // Private helper functions
    void sync_thread_func();
    void perform_sync_operations();
    bool sync_profile_internal(const std::string& profile_id);
    bool sync_print_history_internal();
    bool sync_collaborative_sessions_internal();

    // HTTP operations
    bool send_http_request(const std::string& method, const std::string& endpoint,
                         const std::map<std::string, std::string>& headers,
                         const std::string& body, std::string& response);
    bool handle_http_response(int status_code, const std::string& response);
    bool refresh_token_if_needed();

    // Data serialization
    std::string serialize_profile(const CloudProfile& profile);
    CloudProfile deserialize_profile(const std::string& json_data);
    std::string serialize_print_history(const PrintHistory& history);
    PrintHistory deserialize_print_history(const std::string& json_data);
    std::string serialize_session(const CollaborativeSession& session);
    CollaborativeSession deserialize_session(const std::string& json_data);

    // Conflict resolution
    bool detect_profile_conflict(const std::string& profile_id);
    bool auto_resolve_conflict(const std::string& profile_id);
    std::vector<std::string> get_conflict_resolution_options(const std::string& profile_id);

    // Cache management
    void update_profile_cache(const CloudProfile& profile);
    void update_print_history_cache(const PrintHistory& history);
    void update_session_cache(const CollaborativeSession& session);
    void clear_cache();
    void cleanup_expired_cache();

    // Backup and restore
    bool create_local_backup(const std::string& resource_id, const std::string& resource_type);
    bool restore_from_backup(const std::string& resource_id, const std::string& resource_type);
    void cleanup_old_backups();

    // Security and validation
    bool validate_profile_data(const CloudProfile& profile);
    bool validate_print_history_data(const PrintHistory& history);
    bool validate_session_data(const CollaborativeSession& session);
    std::string hash_data(const std::string& data);

    // Error handling
    void set_error(const std::string& error);
    void clear_error();
    void log_operation(const std::string& operation, bool success);

    // Rate limiting
    bool check_rate_limit(const std::string& operation);
    void update_rate_limit(const std::string& operation);

    // Performance monitoring
    void update_performance_metrics(const std::string& operation, double duration);
    std::map<std::string, double> get_performance_metrics() const;
};

// Global cloud sync instance
extern std::unique_ptr<CloudSyncSystem> g_cloud_sync;

// Utility functions
std::string sync_operation_type_to_string(CloudSyncSystem::SyncOperation::Type type);
CloudSyncSystem::SyncOperation::Type string_to_sync_operation_type(const std::string& str);
std::string profile_type_to_string(const std::string& type);
std::string format_file_size(int64_t bytes);
std::string format_duration(const std::chrono::system_clock::duration& duration);

} // namespace Cloud
} // namespace TurboSnail