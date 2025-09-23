/**
 * @file cloud_management_panel.hpp
 * @brief Cloud Management UI Panel for TurboSnail
 *
 * Provides comprehensive user interface for cloud features including:
 * - Account management and authentication
 * - Sync status and controls
 * - File management and storage
 * - Print history browsing
 * - Analytics and privacy controls
 * - Settings and profile synchronization
 *
 * @author TurboSnail UI Team
 */

#pragma once

#include "../cloud_sync_manager.hpp"
#include "../output/data_collection/privacy_controls.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace TurboSnail {
namespace UI {

// Cloud UI states
enum class CloudUIState {
    DISCONNECTED,     // No cloud connection
    SIGN_IN,         // Sign in dialog
    ACCOUNT_INFO,    // Account information view
    SYNC_STATUS,     // Sync status and controls
    FILE_BROWSER,    // Cloud file browser
    PRINT_HISTORY,   // Print history viewer
    ANALYTICS,       // Analytics and data view
    PRIVACY,         // Privacy and security settings
    SETTINGS,        // Cloud settings configuration
    STORAGE_MANAGEMENT // Storage usage and management
};

// UI event callbacks
using CloudActionCallback = std::function<void(const std::string&, const std::string&)>;
using SignInCallback = std::function<void(const std::string&, const std::string&)>;
using SignOutCallback = std::function<void()>;
using SyncCallback = std::function<void()>;
using FileActionCallback = std::function<void(const std::string&, const std::string&)>;

// UI configuration
struct CloudUIConfig {
    bool show_account_info{true};
    bool show_sync_status{true};
    bool show_file_browser{true};
    bool show_print_history{true};
    bool show_analytics{true};
    bool show_privacy_controls{true};

    // Layout preferences
    float panel_width{400.0f};
    float min_panel_width{300.0f};
    float max_panel_width{600.0f};
    bool collapsible{true};

    // Display options
    bool show_thumbnails{true};
    bool show_file_size{true};
    bool show_upload_date{true};
    int items_per_page{20};

    // Color scheme
    ImVec4 primary_color{ImVec4(0.2f, 0.6f, 1.0f, 1.0f)};      // Blue
    ImVec4 success_color{ImVec4(0.2f, 0.8f, 0.2f, 1.0f)};     // Green
    ImVec4 warning_color{ImVec4(1.0f, 0.8f, 0.2f, 1.0f)};     // Yellow
    ImVec4 error_color{ImVec4(1.0f, 0.3f, 0.3f, 1.0f)};      // Red
    ImVec4 background_color{ImVec4(0.1f, 0.1f, 0.1f, 0.95f)}; // Dark background
};

// File browser item
struct CloudFileItem {
    std::string file_id;
    std::string filename;
    std::string file_path;
    size_t file_size{0};
    std::string content_type;
    std::string upload_date;
    bool is_directory{false};
    bool is_selected{false};

    // Visual representation
    std::string icon_name;
    ImVec4 icon_color{ImVec4(1.0f, 1.0f, 1.0f, 1.0f)};
};

// Print history item for UI display
struct PrintHistoryItem {
    std::string job_id;
    std::string model_name;
    std::string thumbnail_url;
    std::chrono::system_clock::time_point print_date;
    bool completed_successfully{false};
    double print_time_hours{0.0};
    double filament_used_grams{0.0};
    int user_rating{0};
    std::string quality_rating;
    bool is_public{false};

    // Status display
    std::string status_text;
    ImVec4 status_color{ImVec4(1.0f, 1.0f, 1.0f, 1.0f)};
};

/**
 * @brief Cloud Management Panel for ImGui
 *
 * Provides comprehensive cloud functionality UI with:
 * - Authentication and account management
 * - Real-time sync status and controls
 * - File upload/download management
 * - Print history with search and filtering
 * - Analytics dashboard
 * - Privacy controls and settings
 */
class CloudManagementPanel {
public:
    explicit CloudManagementPanel(std::shared_ptr<Cloud::CloudSyncManager> sync_manager,
                                 const CloudUIConfig& config = CloudUIConfig{});
    ~CloudManagementPanel();

    // Main rendering
    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // State management
    void set_ui_state(CloudUIState state) { current_state_ = state; }
    CloudUIState get_ui_state() const { return current_state_; }

    // Configuration
    void set_ui_config(const CloudUIConfig& config) { config_ = config; }
    CloudUIConfig get_ui_config() const { return config_; }

    // Event callbacks
    void set_sign_in_callback(const SignInCallback& callback) { sign_in_callback_ = callback; }
    void set_sign_out_callback(const SignOutCallback& callback) { sign_out_callback_ = callback; }
    void set_sync_callback(const SyncCallback& callback) { sync_callback_ = callback; }
    void set_file_action_callback(const FileActionCallback& callback) { file_action_callback_ = callback; }

    // UI interactions
    void refresh_data();
    void show_sign_in_dialog();
    void show_account_info();
    void show_sync_status();
    void show_file_browser();
    void show_print_history();
    void show_analytics_dashboard();
    void show_privacy_settings();
    void show_settings_dialog();

    // Search and filtering
    void set_search_filter(const std::string& filter) { search_filter_ = filter; }
    void set_file_type_filter(const std::string& type) { file_type_filter_ = type; }
    void set_date_filter(const std::chrono::system_clock::time_point& start,
                        const std::chrono::system_clock::time_point& end);

    // Selection management
    std::vector<std::string> get_selected_files() const;
    void clear_selection();
    void select_all_files();

    // Progress display
    void show_upload_progress(const std::string& filename, double progress);
    void show_download_progress(const std::string& filename, double progress);
    void show_sync_progress(const std::string& operation, double progress);

private:
    // Core components
    std::shared_ptr<Cloud::CloudSyncManager> sync_manager_;
    std::shared_ptr<DataCollection::PrivacyControls> privacy_controls_;

    // UI state
    bool visible_{true};
    CloudUIState current_state_{CloudUIState::DISCONNECTED};
    CloudUIConfig config_;

    // Authentication state
    std::string email_input_;
    std::string password_input_;
    bool remember_me_{false};
    bool show_password_{false};

    // Data display
    std::vector<CloudFileItem> cloud_files_;
    std::vector<PrintHistoryItem> print_history_items_;
    int current_page_{0};
    int total_pages_{0};

    // Search and filtering
    std::string search_filter_;
    std::string file_type_filter_;
    std::chrono::system_clock::time_point date_filter_start_;
    std::chrono::system_clock::time_point date_filter_end_;
    bool use_date_filter_{false};

    // UI state variables
    float panel_width_{400.0f};
    bool resizing_{false};
    ImVec2 last_mouse_pos_;

    // Progress tracking
    std::map<std::string, double> upload_progress_;
    std::map<std::string, double> download_progress_;
    std::string current_operation_;
    double current_progress_{0.0};

    // Error handling
    std::string error_message_;
    std::chrono::system_clock::time_point error_time_;
    bool show_error_{false};

    // Confirmation dialogs
    bool show_delete_confirmation_{false};
    bool show_sign_out_confirmation_{false};
    std::string confirmation_item_;

    // Callbacks
    SignInCallback sign_in_callback_;
    SignOutCallback sign_out_callback_;
    SyncCallback sync_callback_;
    FileActionCallback file_action_callback_;

    // Rendering sections
    void render_header();
    void render_account_section();
    void render_sync_section();
    void render_file_browser();
    void render_print_history();
    void render_analytics_section();
    void render_privacy_section();
    void render_settings_section();
    void render_footer();

    // Authentication UI
    void render_sign_in_form();
    void render_account_info();
    void render_sign_out_confirmation();

    // Sync controls
    void render_sync_controls();
    void render_sync_status_display();
    void render_sync_progress();

    // File management
    void render_file_list();
    void render_file_toolbar();
    void render_file_item(const CloudFileItem& item, int index);
    void render_file_context_menu(const CloudFileItem& item);

    // Print history
    void render_print_history_list();
    void render_print_history_item(const PrintHistoryItem& item, int index);
    void render_print_history_filters();

    // Analytics
    void render_analytics_overview();
    void render_usage_statistics();
    void render_print_quality_chart();
    void render_material_usage_chart();

    // Privacy controls
    void render_privacy_controls();
    void render_data_collection_settings();
    void render_consent_management();

    // Settings
    void render_cloud_settings();
    void render_storage_management();
    void render_network_settings();

    // Utility methods
    void update_cloud_files();
    void update_print_history();
    void update_account_info();

    // File operations
    void upload_files(const std::vector<std::string>& file_paths);
    void download_selected_files();
    void delete_selected_files();
    void share_selected_files();

    // UI helpers
    void render_status_icon(Cloud::SyncState state);
    void render_progress_bar(const std::string& label, double progress, const ImVec4& color);
    void render_storage_usage_bar(size_t used, size_t total);
    void render_rating_stars(int rating, float size);

    // Colors and styling
    ImVec4 get_status_color(Cloud::SyncState state) const;
    ImVec4 get_quality_color(const std::string& quality) const;
    std::string get_file_icon(const std::string& filename) const;
    std::string format_file_size(size_t size) const;
    std::string format_date(const std::chrono::system_clock::time_point& time) const;

    // Input handling
    void handle_mouse_input();
    void handle_keyboard_input();
    void handle_drag_drop();

    // Error management
    void show_error(const std::string& message);
    void clear_error();
    bool should_show_error() const;

    // Layout management
    void begin_panel();
    void end_panel();
    void handle_panel_resize();

    // Data conversion
    CloudFileItem convert_to_file_item(const Cloud::CloudFile& cloud_file);
    PrintHistoryItem convert_to_history_item(const Cloud::PrintJobRecord& job);

    // Animation and effects
    void update_animations();
    float get_animation_value(const std::string& key) const;
    void set_animation_value(const std::string& key, float value);

    // Performance optimization
    void update_visible_items();
    bool is_item_visible(int index) const;
    void recycle_ui_items();

    // Persistence
    void save_ui_state();
    void load_ui_state();
};

/**
 * @brief Cloud Account Dialog for sign-in and account management
 */
class CloudAccountDialog {
public:
    explicit CloudAccountDialog(std::shared_ptr<Cloud::CloudSyncManager> sync_manager);

    void render();
    void show_sign_in();
    void show_create_account();
    void show_forgot_password();
    void show_account_settings();

    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    void set_success_callback(const std::function<void()>& callback) { success_callback_ = callback; }

private:
    std::shared_ptr<Cloud::CloudSyncManager> sync_manager_;
    bool visible_{false};

    // Dialog type
    enum class DialogType {
        SIGN_IN,
        CREATE_ACCOUNT,
        FORGOT_PASSWORD,
        ACCOUNT_SETTINGS
    };
    DialogType current_type_{DialogType::SIGN_IN};

    // Input fields
    std::string email_;
    std::string password_;
    std::string confirm_password_;
    std::string display_name_;

    // UI state
    bool loading_{false};
    std::string error_message_;
    bool show_password_{false};
    bool remember_me_{false};

    // Callbacks
    std::function<void()> success_callback_;

    void render_sign_in_dialog();
    void render_create_account_dialog();
    void render_forgot_password_dialog();
    void render_account_settings_dialog();

    bool validate_sign_in_input() const;
    bool validate_create_account_input() const;

    void handle_sign_in();
    void handle_create_account();
    void handle_forgot_password();
};

/**
 * @brief File Upload Dialog with drag-and-drop support
 */
class FileUploadDialog {
public:
    explicit FileUploadDialog(std::shared_ptr<Cloud::CloudSyncManager> sync_manager);

    void render();
    void show_upload_dialog();

    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    void set_complete_callback(const std::function<void(const std::string&)>& callback) { complete_callback_ = callback; }

private:
    std::shared_ptr<Cloud::CloudSyncManager> sync_manager_;
    bool visible_{false};

    // Selected files
    std::vector<std::string> selected_files_;
    Cloud::StorageType storage_type_{Cloud::StorageType::MODELS};

    // Upload state
    bool uploading_{false};
    double overall_progress_{0.0f};
    std::map<std::string, double> file_progress_;

    // UI state
    bool show_drop_zone_{true};
    std::string error_message_;

    // Callbacks
    std::function<void(const std::string&)> complete_callback_;

    void render_drop_zone();
    void render_file_list();
    void render_upload_progress();
    void render_storage_type_selector();

    void handle_file_selection();
    void start_upload();
    void update_upload_progress(const std::string& filename, double progress);
};

/**
 * @brief Privacy Settings Dialog for data collection controls
 */
class PrivacySettingsDialog {
public:
    explicit PrivacySettingsDialog(std::shared_ptr<DataCollection::PrivacyControls> privacy_controls);

    void render();
    void show_privacy_dialog();

    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

private:
    std::shared_ptr<DataCollection::PrivacyControls> privacy_controls_;
    bool visible_{false};

    // Privacy settings
    DataCollection::PrivacyPreferences preferences_;
    bool settings_changed_{false};

    // UI state
    int current_tab_{0};
    bool show_consent_dialog_{false};
    DataCollection::DataProfile consent_profile_{DataCollection::DataProfile::PRINT_SETTINGS};

    void render_privacy_tabs();
    void render_data_collection_settings();
    void render_consent_management();
    void render_data_viewer();
    void render_export_options();

    void apply_settings();
    void reset_settings();
};

} // namespace UI
} // namespace TurboSnail