/**
 * @file cloud_management_panel.cpp
 * @brief Implementation of Cloud Management Panel
 */

#include "cloud_management_panel.hpp"
#include "../cloud_sync_manager.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace TurboSnail {
namespace UI {

CloudManagementPanel::CloudManagementPanel(std::shared_ptr<Cloud::CloudSyncManager> sync_manager,
                                           const CloudUIConfig& config)
    : sync_manager_(std::move(sync_manager)),
      privacy_controls_(std::make_shared<DataCollection::PrivacyControls>(sync_manager_->get_data_collector())),
      config_(config) {

    // Initialize UI state
    current_state_ = CloudUIState::DISCONNECTED;
    current_page_ = 0;
    date_filter_start_ = std::chrono::system_clock::now() - std::chrono::hours(24 * 30); // 30 days ago
    date_filter_end_ = std::chrono::system_clock::now();

    // Load persisted UI state
    load_ui_state();

    // Set up callbacks
    sync_manager_->set_sync_callback([this](const Cloud::SyncResult& result) {
        // Update sync status in UI
        refresh_data();
    });

    sync_manager_->set_account_callback([this](const Cloud::CloudAccount& account) {
        // Update account display
        update_account_info();
    });
}

CloudManagementPanel::~CloudManagementPanel() {
    save_ui_state();
}

void CloudManagementPanel::render() {
    if (!visible_) {
        return;
    }

    // Set up window
    ImGui::SetNextWindowSizeConstraints(
        ImVec2(config_.min_panel_width, 400),
        ImVec2(config_.max_panel_width, FLT_MAX)
    );

    begin_panel();

    // Render header with title and sync status
    render_header();

    // Render content based on current state
    switch (current_state_) {
        case CloudUIState::DISCONNECTED:
        case CloudUIState::SIGN_IN:
            render_sign_in_form();
            break;
        case CloudUIState::ACCOUNT_INFO:
            render_account_info();
            break;
        case CloudUIState::SYNC_STATUS:
            render_sync_section();
            break;
        case CloudUIState::FILE_BROWSER:
            render_file_browser();
            break;
        case CloudUIState::PRINT_HISTORY:
            render_print_history();
            break;
        case CloudUIState::ANALYTICS:
            render_analytics_section();
            break;
        case CloudUIState::PRIVACY:
            render_privacy_section();
            break;
        case CloudUIState::SETTINGS:
            render_settings_section();
            break;
        case CloudUIState::STORAGE_MANAGEMENT:
            render_storage_management();
            break;
    }

    // Render footer with action buttons
    render_footer();

    // Handle error display
    if (should_show_error()) {
        render_error_dialog();
    }

    // Handle confirmation dialogs
    if (show_sign_out_confirmation_) {
        render_sign_out_confirmation();
    }
    if (show_delete_confirmation_) {
        render_delete_confirmation();
    }

    end_panel();
}

void CloudManagementPanel::begin_panel() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, config_.background_color);

    std::string window_title = "Cloud Management";
    if (sync_manager_->get_sync_state() == Cloud::SyncState::CONNECTED) {
        auto account = sync_manager_->get_account_info();
        window_title += " - " + account.display_name;
    }

    ImGui::Begin(window_title.c_str(), &visible_, ImGuiWindowFlags_NoCollapse);
}

void CloudManagementPanel::end_panel() {
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void CloudManagementPanel::render_header() {
    auto sync_state = sync_manager_->get_sync_state();

    // Header with sync status and user info
    ImGui::BeginGroup();

    // Sync status indicator
    render_status_icon(sync_state);

    ImGui::SameLine();

    // Title and status text
    ImGui::SetWindowFontScale(1.1f);
    ImGui::TextUnformatted("TurboSnail Cloud");
    ImGui::SetWindowFontScale(1.0f);

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);

    // Connection status
    const char* status_text = "Disconnected";
    ImVec4 status_color = config_.error_color;

    switch (sync_state) {
        case Cloud::SyncState::CONNECTED:
        case Cloud::SyncState::SYNCED:
            status_text = "Connected";
            status_color = config_.success_color;
            break;
        case Cloud::SyncState::SYNCING:
            status_text = "Syncing...";
            status_color = config_.warning_color;
            break;
        case Cloud::SyncState::OFFLINE:
            status_text = "Offline";
            status_color = config_.warning_color;
            break;
        case Cloud::SyncState::ERROR:
            status_text = "Error";
            status_color = config_.error_color;
            break;
        default:
            break;
    }

    ImGui::TextColored(status_color, "%s", status_text);
    ImGui::EndGroup();

    ImGui::Separator();
    ImGui::Spacing();
}

void CloudManagementPanel::render_status_icon(Cloud::SyncState state) {
    ImVec4 color = get_status_color(state);
    const char* icon = "🔴"; // Red circle for disconnected

    switch (state) {
        case Cloud::SyncState::CONNECTED:
        case Cloud::SyncState::SYNCED:
            icon = "🟢"; // Green circle
            break;
        case Cloud::SyncState::SYNCING:
            icon = "🟡"; // Yellow circle
            break;
        case Cloud::SyncState::OFFLINE:
            icon = "🟠"; // Orange circle
            break;
        case Cloud::SyncState::ERROR:
            icon = "🔴"; // Red circle
            break;
        default:
            break;
    }

    ImGui::TextColored(color, "%s", icon);
}

void CloudManagementPanel::render_sign_in_form() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x / 2 - 100);
    ImGui::TextUnformatted("Sign In to TurboSnail Cloud");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Email input
    ImGui::TextUnformatted("Email:");
    ImGui::SameLine();
    ImGui::TextColored(config_.error_color, "*");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputText("##email", &email_input_);

    // Password input
    ImGui::TextUnformatted("Password:");
    ImGui::SameLine();
    ImGui::TextColored(config_.error_color, "*");
    ImGui::SetNextItemWidth(-1);

    if (show_password_) {
        ImGui::InputText("##password", &password_input_);
    } else {
        ImGui::InputText("##password", &password_input_, ImGuiInputTextFlags_Password);
    }

    ImGui::SameLine();
    if (ImGui::Checkbox("Show", &show_password_)) {
        // Toggle password visibility
    }

    // Remember me checkbox
    ImGui::Checkbox("Remember me", &remember_me_);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Sign in button
    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x / 2 - 60);
    if (ImGui::Button("Sign In", ImVec2(120, 35))) {
        if (validate_sign_in_input()) {
            if (sync_manager_->sign_in(email_input_, password_input_)) {
                // Sign in successful
                current_state_ = CloudUIState::SYNC_STATUS;
                clear_error();
            } else {
                show_error("Sign in failed. Please check your credentials.");
            }
        }
    }

    // Create account link
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x - 120);
    if (ImGui::Button("Create Account", ImVec2(120, 35))) {
        // Show create account dialog
        show_create_account_dialog();
    }

    // Forgot password link
    ImGui::Spacing();
    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x - 140);
    if (ImGui::Button("Forgot Password?", ImVec2(140, 25))) {
        // Show forgot password dialog
        show_forgot_password_dialog();
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_account_info() {
    auto account = sync_manager_->get_account_info();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Account header
    ImGui::TextUnformatted("Account Information");
    ImGui::Separator();
    ImGui::Spacing();

    // Account details
    ImGui::Text("Display Name: %s", account.display_name.c_str());
    ImGui::Text("Email: %s", account.email.c_str());
    ImGui::Text("Account Type: %s", account.account_type.c_str());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Storage usage
    ImGui::TextUnformatted("Storage Usage:");
    render_storage_usage_bar(account.storage_used_mb, account.storage_limit_mb);

    ImGui::Spacing();

    // Device sync info
    ImGui::Text("Synced Devices: %d/%d", account.current_sync_devices, account.max_sync_devices);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Subscription status
    if (account.is_premium) {
        ImGui::TextColored(config_.success_color, "Premium Account");
        auto expiry_time = std::chrono::system_clock::to_time_t(account.subscription_expires);
        ImGui::Text("Expires: %s", std::ctime(&expiry_time));
    } else {
        ImGui::TextColored(config_.warning_color, "Free Account");
        ImGui::SameLine();
        if (ImGui::Button("Upgrade to Premium")) {
            // Show upgrade dialog
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Action buttons
    if (ImGui::Button("Change Password")) {
        // Show change password dialog
    }

    ImGui::SameLine();
    if (ImGui::Button("Privacy Settings")) {
        current_state_ = CloudUIState::PRIVACY;
    }

    ImGui::SameLine();
    if (ImGui::Button("Sign Out")) {
        show_sign_out_confirmation_ = true;
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_sync_section() {
    auto sync_status = sync_manager_->get_sync_status();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Sync controls header
    ImGui::TextUnformatted("Synchronization");
    ImGui::Separator();
    ImGui::Spacing();

    // Sync status display
    render_sync_status_display();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Manual sync controls
    render_sync_controls();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Recent sync history
    ImGui::TextUnformatted("Recent Sync Activity");
    auto recent_syncs = sync_manager_->get_recent_syncs(5);

    if (recent_syncs.empty()) {
        ImGui::TextDisabled("No recent sync activity");
    } else {
        for (const auto& sync : recent_syncs) {
            ImGui::Text("• %s: %d uploaded, %d downloaded",
                       format_date(sync.timestamp).c_str(),
                       sync.items_uploaded, sync.items_downloaded);
        }
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_sync_status_display() {
    auto sync_status = sync_manager_->get_sync_status();

    // Status indicator
    ImVec4 status_color = get_status_color(sync_status.state);
    ImGui::TextColored(status_color, "Status: %s", get_sync_status_text(sync_status.state).c_str());

    // Last sync time
    if (sync_status.last_sync != std::chrono::system_clock::time_point{}) {
        ImGui::Text("Last Sync: %s", format_date(sync_status.last_sync).c_str());
    }

    // Current operation
    if (!sync_status.current_operation.empty()) {
        ImGui::Text("Current: %s", sync_status.current_operation.c_str());
        if (sync_status.current_progress > 0.0) {
            render_progress_bar("Progress", sync_status.current_progress, status_color);
        }
    }

    // Pending operations
    if (sync_status.pending_uploads > 0 || sync_status.pending_downloads > 0) {
        ImGui::Text("Pending: %d uploads, %d downloads",
                   sync_status.pending_uploads, sync_status.pending_downloads);
    }

    // Conflicts
    if (sync_status.conflicts_count > 0) {
        ImGui::TextColored(config_.warning_color, "Conflicts: %d", sync_status.conflicts_count);
        ImGui::SameLine();
        if (ImGui::Button("Resolve Conflicts")) {
            // Show conflict resolution dialog
        }
    }
}

void CloudManagementPanel::render_sync_controls() {
    // Manual sync button
    if (ImGui::Button("Sync Now", ImVec2(120, 30))) {
        auto result = sync_manager_->sync_all();
        // Show result feedback
    }

    ImGui::SameLine();

    // Auto-sync toggle
    bool auto_sync = sync_manager_->get_config().auto_sync;
    if (ImGui::Checkbox("Auto Sync", &auto_sync)) {
        auto config = sync_manager_->get_config();
        config.auto_sync = auto_sync;
        sync_manager_->set_config(config);
    }

    // Sync interval (if auto-sync enabled)
    if (auto_sync) {
        ImGui::SameLine();
        ImGui::Text("Every:");
        ImGui::SameLine();
        int interval_minutes = static_cast<int>(sync_manager_->get_config().sync_interval.count() / 60);
        if (ImGui::InputInt("##sync_interval", &interval_minutes, 1, 5)) {
            auto config = sync_manager_->get_config();
            config.sync_interval = std::chrono::minutes(interval_minutes);
            sync_manager_->set_config(config);
        }
        ImGui::SameLine();
        ImGui::Text("minutes");
    }

    // Selective sync buttons
    ImGui::Spacing();
    ImGui::TextUnformatted("Selective Sync:");

    if (ImGui::Button("Settings", ImVec2(80, 25))) {
        sync_manager_->sync_settings();
    }

    ImGui::SameLine();
    if (ImGui::Button("Profiles", ImVec2(80, 25))) {
        sync_manager_->sync_profiles();
    }

    ImGui::SameLine();
    if (ImGui::Button("Print History", ImVec2(100, 25))) {
        sync_manager_->sync_print_history();
    }
}

void CloudManagementPanel::render_file_browser() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // File browser header
    ImGui::TextUnformatted("Cloud Files");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 120);

    // Upload button
    if (ImGui::Button("Upload Files", ImVec2(120, 25))) {
        // Show file upload dialog
        show_upload_dialog();
    }

    ImGui::Separator();
    ImGui::Spacing();

    // File toolbar with filters and search
    render_file_toolbar();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // File list
    render_file_list();

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_file_toolbar() {
    // Search bar
    ImGui::TextUnformatted("Search:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    ImGui::InputText("##search", &search_filter_);

    ImGui::SameLine();

    // File type filter
    const char* file_types[] = {"All Files", "Models", "G-code", "Settings", "Profiles"};
    static int current_file_type = 0;
    ImGui::SetNextItemWidth(150);
    if (ImGui::Combo("##file_type", &current_file_type, file_types, IM_ARRAYSIZE(file_types))) {
        file_type_filter_ = file_types[current_file_type];
    }

    ImGui::SameLine();

    // Sort options
    const char* sort_options[] = {"Name", "Date", "Size", "Type"};
    static int current_sort = 1; // Default to date
    ImGui::SetNextItemWidth(100);
    ImGui::Combo("##sort", &current_sort, sort_options, IM_ARRAYSIZE(sort_options));

    ImGui::SameLine();

    // View options
    const char* view_options[] = {"List", "Grid", "Details"};
    static int current_view = 0;
    ImGui::Combo("##view", &current_view, view_options, IM_ARRAYSIZE(view_options));
}

void CloudManagementPanel::render_file_list() {
    if (cloud_files_.empty()) {
        ImGui::TextDisabled("No files found");
        return;
    }

    // Calculate visible items based on available space
    float available_height = ImGui::GetContentRegionAvail().y - 50; // Leave space for pagination
    int items_per_page = static_cast<int>(available_height / 30); // 30px per item

    int start_idx = current_page_ * items_per_page;
    int end_idx = std::min(start_idx + items_per_page, static_cast<int>(cloud_files_.size()));

    // File list with selection and context menu
    for (int i = start_idx; i < end_idx; ++i) {
        render_file_item(cloud_files_[i], i);
    }

    // Pagination
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    render_pagination(cloud_files_.size(), items_per_page);
}

void CloudManagementPanel::render_file_item(const CloudFileItem& item, int index) {
    ImGui::PushID(index);

    // File selection checkbox
    bool selected = item.is_selected;
    if (ImGui::Checkbox("##select", &selected)) {
        item.is_selected = selected;
    }

    ImGui::SameLine();

    // File icon
    ImGui::Text("%s", get_file_icon(item.filename).c_str());
    ImGui::SameLine();

    // File name and details
    ImGui::TextUnformatted(item.filename.c_str());

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 200);

    // File size
    if (config_.show_file_size) {
        ImGui::Text("%s", format_file_size(item.file_size).c_str());
    }

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);

    // Upload date
    if (config_.show_upload_date) {
        ImGui::TextUnformatted(item.upload_date.c_str());
    }

    // Context menu on right-click
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        ImGui::OpenPopup("file_context_menu");
    }

    // Render context menu
    if (ImGui::BeginPopup("file_context_menu")) {
        render_file_context_menu(item);
        ImGui::EndPopup();
    }

    ImGui::PopID();
}

void CloudManagementPanel::render_file_context_menu(const CloudFileItem& item) {
    if (ImGui::MenuItem("Download")) {
        download_selected_files();
    }

    if (ImGui::MenuItem("Delete")) {
        delete_selected_files();
    }

    if (ImGui::MenuItem("Share")) {
        share_selected_files();
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Copy Link")) {
        // Copy file link to clipboard
    }

    if (ImGui::MenuItem("View Details")) {
        // Show file details dialog
    }
}

void CloudManagementPanel::render_print_history() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Print history header
    ImGui::TextUnformatted("Print History");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 120);

    // Refresh button
    if (ImGui::Button("Refresh", ImVec2(80, 25))) {
        update_print_history();
    }

    ImGui::SameLine();
    if (ImGui::Button("Filter", ImVec2(80, 25))) {
        // Show filter dialog
    }

    ImGui::Separator();
    ImGui::Spacing();

    // Print history filters
    render_print_history_filters();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Print history list
    render_print_history_list();

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_print_history_filters() {
    // Date range filter
    ImGui::TextUnformatted("Date Range:");
    ImGui::SameLine();

    // Start date
    // (Date picker implementation would go here)
    ImGui::SameLine();
    ImGui::Text("to");
    ImGui::SameLine();
    // (End date picker would go here)

    ImGui::SameLine();

    // Status filter
    const char* status_options[] = {"All", "Successful", "Failed", "In Progress"};
    static int current_status = 0;
    ImGui::Combo("##status_filter", &current_status, status_options, IM_ARRAYSIZE(status_options));

    ImGui::SameLine();

    // Quality filter
    const char* quality_options[] = {"All", "Excellent", "Good", "Fair", "Poor"};
    static int current_quality = 0;
    ImGui::Combo("##quality_filter", &current_quality, quality_options, IM_ARRAYSIZE(quality_options));
}

void CloudManagementPanel::render_print_history_list() {
    if (print_history_items_.empty()) {
        ImGui::TextDisabled("No print history found");
        return;
    }

    // Calculate visible items
    float available_height = ImGui::GetContentRegionAvail().y - 50;
    int items_per_page = static_cast<int>(available_height / 80); // 80px per item

    int start_idx = current_page_ * items_per_page;
    int end_idx = std::min(start_idx + items_per_page, static_cast<int>(print_history_items_.size()));

    // Print history items
    for (int i = start_idx; i < end_idx; ++i) {
        render_print_history_item(print_history_items_[i], i);
    }

    // Pagination
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    render_pagination(print_history_items_.size(), items_per_page);
}

void CloudManagementPanel::render_print_history_item(const PrintHistoryItem& item, int index) {
    ImGui::PushID(index);

    // Item background
    ImVec2 item_size = ImVec2(ImGui::GetContentRegionAvail().x, 75);
    ImVec2 cursor_pos = ImGui::GetCursorScreenPos();

    // Background color based on success status
    ImVec4 bg_color = item.completed_successfully ?
        ImVec4(0.1f, 0.3f, 0.1f, 0.3f) : ImVec4(0.3f, 0.1f, 0.1f, 0.3f);
    ImGui::GetWindowDrawList()->AddRectFilled(
        cursor_pos, ImVec2(cursor_pos.x + item_size.x, cursor_pos.y + item_size.y),
        ImGui::ColorConvertFloat4ToU32(bg_color), 4.0f
    );

    // Item content
    ImGui::BeginGroup();

    // Model name and date
    ImGui::TextUnformatted(item.model_name.c_str());
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 150);
    ImGui::TextUnformatted(format_date(item.print_date).c_str());

    // Status and quality
    ImGui::TextColored(item.status_color, "%s", item.status_text.c_str());
    ImGui::SameLine();
    ImGui::Text("Quality: %s", item.quality_rating.c_str());

    // Print metrics
    ImGui::Text("Time: %.1f hours | Filament: %.1f grams", item.print_time_hours, item.filament_used_grams);

    // User rating
    if (item.user_rating > 0) {
        ImGui::SameLine();
        render_rating_stars(item.user_rating, 16.0f);
    }

    // Public indicator
    if (item.is_public) {
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 20);
        ImGui::Text("🌐");
    }

    ImGui::EndGroup();

    // Click handler for details
    if (ImGui::IsItemClicked()) {
        // Show print job details dialog
    }

    ImGui::PopID();
    ImGui::Spacing();
}

void CloudManagementPanel::render_analytics_section() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Analytics header
    ImGui::TextUnformatted("Analytics Dashboard");
    ImGui::Separator();
    ImGui::Spacing();

    // Analytics tabs
    const char* analytics_tabs[] = {"Overview", "Usage", "Quality", "Materials"};
    static int current_tab = 0;
    if (ImGui::BeginTabBar("analytics_tabs")) {
        for (int i = 0; i < IM_ARRAYSIZE(analytics_tabs); i++) {
            if (ImGui::TabItemButton(analytics_tabs[i])) {
                current_tab = i;
            }
        }
        ImGui::EndTabBar();
    }

    ImGui::Spacing();

    // Render selected tab content
    switch (current_tab) {
        case 0:
            render_analytics_overview();
            break;
        case 1:
            render_usage_statistics();
            break;
        case 2:
            render_print_quality_chart();
            break;
        case 3:
            render_material_usage_chart();
            break;
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_analytics_overview() {
    // Total prints
    ImGui::TextUnformatted("Total Prints:");
    ImGui::SameLine();
    ImGui::Text("%zu", print_history_items_.size());

    // Success rate
    int successful_prints = std::count_if(print_history_items_.begin(), print_history_items_.end(),
        [](const auto& item) { return item.completed_successfully; });
    float success_rate = print_history_items_.empty() ? 0.0f :
        static_cast<float>(successful_prints) / print_history_items_.size() * 100.0f;

    ImGui::Text("Success Rate: %.1f%%", success_rate);
    render_progress_bar("Success", success_rate / 100.0f, config_.success_color);

    // Total print time
    double total_time = std::accumulate(print_history_items_.begin(), print_history_items_.end(), 0.0,
        [](double sum, const auto& item) { return sum + item.print_time_hours; });
    ImGui::Text("Total Print Time: %.1f hours", total_time);

    // Total filament used
    double total_filament = std::accumulate(print_history_items_.begin(), print_history_items_.end(), 0.0,
        [](double sum, const auto& item) { return sum + item.filament_used_grams; });
    ImGui::Text("Total Filament Used: %.1f grams", total_filament);
}

void CloudManagementPanel::render_usage_statistics() {
    // This would render usage charts and statistics
    ImGui::TextUnformatted("Print usage statistics will be displayed here");
    ImGui::TextUnformatted("(Chart rendering implementation would go here)");
}

void CloudManagementPanel::render_print_quality_chart() {
    // This would render quality distribution charts
    ImGui::TextUnformatted("Print quality analysis will be displayed here");
    ImGui::TextUnformatted("(Quality chart implementation would go here)");
}

void CloudManagementPanel::render_material_usage_chart() {
    // This would render material usage charts
    ImGui::TextUnformatted("Material usage analysis will be displayed here");
    ImGui::TextUnformatted("(Material chart implementation would go here)");
}

void CloudManagementPanel::render_privacy_section() {
    auto preferences = privacy_controls_->get_privacy_preferences();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Privacy header
    ImGui::TextUnformatted("Privacy & Data Collection");
    ImGui::Separator();
    ImGui::Spacing();

    // Data collection toggle
    bool data_collection_enabled = preferences.data_collection_enabled;
    if (ImGui::Checkbox("Enable Data Collection", &data_collection_enabled)) {
        preferences.data_collection_enabled = data_collection_enabled;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    ImGui::Spacing();

    // Data sharing options
    bool share_anonymously = preferences.share_anonymously;
    if (ImGui::Checkbox("Share Data Anonymously", &share_anonymously)) {
        preferences.share_anonymously = share_anonymously;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    bool allow_research = preferences.allow_research_use;
    if (ImGui::Checkbox("Allow Research Use", &allow_research)) {
        preferences.allow_research_use = allow_research;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    bool allow_commercial = preferences.allow_commercial_use;
    if (ImGui::Checkbox("Allow Commercial Use", &allow_commercial)) {
        preferences.allow_commercial_use = allow_commercial;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Data retention settings
    ImGui::TextUnformatted("Data Retention:");
    int retention_days = static_cast<int>(preferences.retention_period.count());
    if (ImGui::InputInt("##retention_days", &retention_days, 30, 365)) {
        if (retention_days > 0) {
            preferences.retention_period = std::chrono::days(retention_days);
            privacy_controls_->set_privacy_preferences(preferences);
        }
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("days");

    ImGui::Spacing();

    bool auto_delete = preferences.auto_delete_expired;
    if (ImGui::Checkbox("Auto-delete expired data", &auto_delete)) {
        preferences.auto_delete_expired = auto_delete;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Profile-specific settings
    ImGui::TextUnformatted("Profile Data Collection:");

    bool machine_profile = preferences.profile_enabled[DataCollection::DataProfile::MACHINE_PROFILE];
    if (ImGui::Checkbox("Machine Profile", &machine_profile)) {
        preferences.profile_enabled[DataCollection::DataProfile::MACHINE_PROFILE] = machine_profile;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    bool filament_profile = preferences.profile_enabled[DataCollection::DataProfile::FILAMENT_PROFILE];
    if (ImGui::Checkbox("Filament Profile", &filament_profile)) {
        preferences.profile_enabled[DataCollection::DataProfile::FILAMENT_PROFILE] = filament_profile;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    bool print_settings = preferences.profile_enabled[DataCollection::DataProfile::PRINT_SETTINGS];
    if (ImGui::Checkbox("Print Settings", &print_settings)) {
        preferences.profile_enabled[DataCollection::DataProfile::PRINT_SETTINGS] = print_settings;
        privacy_controls_->set_privacy_preferences(preferences);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Action buttons
    if (ImGui::Button("View Collected Data")) {
        // Show data viewer dialog
    }

    ImGui::SameLine();
    if (ImGui::Button("Export Data")) {
        // Show data export dialog
    }

    ImGui::SameLine();
    if (ImGui::Button("Delete All Data")) {
        // Show data deletion confirmation
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_settings_section() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Settings header
    ImGui::TextUnformatted("Cloud Settings");
    ImGui::Separator();
    ImGui::Spacing();

    // Render cloud settings
    render_cloud_settings();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Render network settings
    render_network_settings();

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_cloud_settings() {
    auto config = sync_manager_->get_config();

    // Auto-sync settings
    bool auto_sync = config.auto_sync;
    if (ImGui::Checkbox("Auto-sync on startup", &auto_sync)) {
        config.auto_sync = auto_sync;
        sync_manager_->set_config(config);
    }

    ImGui::SameLine();
    bool sync_on_shutdown = config.sync_on_shutdown;
    if (ImGui::Checkbox("Sync on shutdown", &sync_on_shutdown)) {
        config.sync_on_shutdown = sync_on_shutdown;
        sync_manager_->set_config(config);
    }

    ImGui::Spacing();

    // Sync interval
    ImGui::TextUnformatted("Sync Interval:");
    ImGui::SameLine();
    int interval_minutes = static_cast<int>(config.sync_interval.count() / 60);
    if (ImGui::InputInt("##sync_interval", &interval_minutes, 1, 5)) {
        if (interval_minutes > 0) {
            config.sync_interval = std::chrono::minutes(interval_minutes);
            sync_manager_->set_config(config);
        }
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("minutes");

    ImGui::Spacing();

    // Conflict resolution
    ImGui::TextUnformatted("Default Conflict Resolution:");
    ImGui::SameLine();
    const char* conflict_options[] = {"Local Wins", "Cloud Wins", "Merge", "Manual"};
    static int current_conflict = static_cast<int>(config.default_conflict_resolution);
    if (ImGui::Combo("##conflict_resolution", &current_conflict, conflict_options, IM_ARRAYSIZE(conflict_options))) {
        config.default_conflict_resolution = static_cast<Cloud::ConflictResolution>(current_conflict);
        sync_manager_->set_config(config);
    }

    ImGui::Spacing();

    // Offline mode
    bool offline_mode = config.enable_offline_mode;
    if (ImGui::Checkbox("Enable Offline Mode", &offline_mode)) {
        config.enable_offline_mode = offline_mode;
        sync_manager_->set_config(config);
    }
}

void CloudManagementPanel::render_network_settings() {
    auto config = sync_manager_->get_config();

    // Timeout settings
    ImGui::TextUnformatted("Network Timeout (seconds):");
    ImGui::SameLine();
    int timeout = config.timeout_seconds;
    if (ImGui::InputInt("##timeout", &timeout, 5, 30)) {
        if (timeout > 0) {
            config.timeout_seconds = timeout;
            sync_manager_->set_config(config);
        }
    }

    ImGui::Spacing();

    // Retry settings
    ImGui::TextUnformatted("Max Retries:");
    ImGui::SameLine();
    int max_retries = config.max_retries;
    if (ImGui::InputInt("##max_retries", &max_retries, 1, 3)) {
        if (max_retries >= 0) {
            config.max_retries = max_retries;
            sync_manager_->set_config(config);
        }
    }

    ImGui::Spacing();

    // Chunk size for file transfers
    ImGui::TextUnformatted("Upload Chunk Size (MB):");
    ImGui::SameLine();
    int chunk_size = static_cast<int>(config.chunk_size_mb);
    if (ImGui::InputInt("##chunk_size", &chunk_size, 1, 5)) {
        if (chunk_size > 0 && chunk_size <= 100) {
            config.chunk_size_mb = static_cast<size_t>(chunk_size);
            sync_manager_->set_config(config);
        }
    }
}

void CloudManagementPanel::render_storage_management() {
    auto account = sync_manager_->get_account_info();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    // Storage management header
    ImGui::TextUnformatted("Storage Management");
    ImGui::Separator();
    ImGui::Spacing();

    // Storage usage overview
    render_storage_usage_bar(account.storage_used_mb, account.storage_limit_mb);

    ImGui::Spacing();

    // Storage breakdown by type
    ImGui::TextUnformatted("Storage by Type:");
    ImGui::Text("Models: %.1f MB", get_storage_usage_by_type(Cloud::StorageType::MODELS));
    ImGui::Text("G-code: %.1f MB", get_storage_usage_by_type(Cloud::StorageType::GCODE));
    ImGui::Text("Settings: %.1f MB", get_storage_usage_by_type(Cloud::StorageType::SETTINGS));
    ImGui::Text("Profiles: %.1f MB", get_storage_usage_by_type(Cloud::StorageType::PROFILES));

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Storage cleanup options
    if (ImGui::Button("Clean Up Old Files")) {
        // Show cleanup dialog
    }

    ImGui::SameLine();
    if (ImGui::Button("Compress Files")) {
        // Show compression dialog
    }

    ImGui::SameLine();
    if (ImGui::Button("Upgrade Storage")) {
        // Show upgrade dialog
    }

    ImGui::PopStyleVar();
}

void CloudManagementPanel::render_footer() {
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Navigation buttons
    ImGui::BeginGroup();

    // Sync status button
    if (current_state_ != CloudUIState::SYNC_STATUS) {
        if (ImGui::Button("Sync Status", ImVec2(100, 30))) {
            current_state_ = CloudUIState::SYNC_STATUS;
        }
        ImGui::SameLine();
    }

    // File browser button
    if (current_state_ != CloudUIState::FILE_BROWSER) {
        if (ImGui::Button("Files", ImVec2(80, 30))) {
            current_state_ = CloudUIState::FILE_BROWSER;
            update_cloud_files();
        }
        ImGui::SameLine();
    }

    // Print history button
    if (current_state_ != CloudUIState::PRINT_HISTORY) {
        if (ImGui::Button("History", ImVec2(80, 30))) {
            current_state_ = CloudUIState::PRINT_HISTORY;
            update_print_history();
        }
        ImGui::SameLine();
    }

    // Analytics button
    if (current_state_ != CloudUIState::ANALYTICS) {
        if (ImGui::Button("Analytics", ImVec2(80, 30))) {
            current_state_ = CloudUIState::ANALYTICS;
        }
        ImGui::SameLine();
    }

    // Privacy button
    if (current_state_ != CloudUIState::PRIVACY) {
        if (ImGui::Button("Privacy", ImVec2(80, 30))) {
            current_state_ = CloudUIState::PRIVACY;
        }
        ImGui::SameLine();
    }

    // Settings button
    if (current_state_ != CloudUIState::SETTINGS) {
        if (ImGui::Button("Settings", ImVec2(80, 30))) {
            current_state_ = CloudUIState::SETTINGS;
        }
    }

    ImGui::EndGroup();

    // Account info on the right
    if (sync_manager_->get_sync_state() == Cloud::SyncState::CONNECTED) {
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
        if (ImGui::Button("Account", ImVec2(80, 30))) {
            current_state_ = CloudUIState::ACCOUNT_INFO;
        }
        ImGui::SameLine();
        if (ImGui::Button("Sign Out", ImVec2(80, 30))) {
            show_sign_out_confirmation_ = true;
        }
    }
}

// Helper methods implementation

void CloudManagementPanel::render_progress_bar(const std::string& label, double progress, const ImVec4& color) {
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
    ImGui::ProgressBar(static_cast<float>(progress), ImVec2(-1, 20), ("").c_str());
    ImGui::PopStyleColor();
}

void CloudManagementPanel::render_storage_usage_bar(size_t used, size_t total) {
    if (total == 0) return;

    float percentage = static_cast<float>(used) / static_cast<float>(total);

    ImGui::Text("%.1f MB / %.1f MB (%.1f%%)", static_cast<double>(used), static_cast<double>(total), percentage * 100.0);
    render_progress_bar("Storage", percentage, config_.primary_color);
}

void CloudManagementPanel::render_rating_stars(int rating, float size) {
    for (int i = 1; i <= 5; ++i) {
        ImGui::Text("%s", i <= rating ? "★" : "☆");
        ImGui::SameLine();
    }
}

void CloudManagementPanel::render_pagination(size_t total_items, int items_per_page) {
    if (total_items <= static_cast<size_t>(items_per_page)) {
        return;
    }

    int total_pages = static_cast<int>((total_items + items_per_page - 1) / items_per_page);

    ImGui::BeginGroup();

    // Previous button
    if (current_page_ > 0) {
        if (ImGui::Button("◀ Previous")) {
            current_page_--;
        }
        ImGui::SameLine();
    }

    // Page info
    ImGui::Text("Page %d of %d (%zu items)", current_page_ + 1, total_pages, total_items);
    ImGui::SameLine();

    // Next button
    if (current_page_ < total_pages - 1) {
        if (ImGui::Button("Next ▶")) {
            current_page_++;
        }
    }

    ImGui::EndGroup();
}

void CloudManagementPanel::render_error_dialog() {
    if (ImGui::Begin("Error", &show_error_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(config_.error_color, "%s", error_message_.c_str());
        ImGui::Spacing();
        if (ImGui::Button("OK", ImVec2(120, 30))) {
            clear_error();
        }
    }
    ImGui::End();
}

void CloudManagementPanel::render_sign_out_confirmation() {
    if (ImGui::Begin("Confirm Sign Out", &show_sign_out_confirmation_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Are you sure you want to sign out?");
        ImGui::Spacing();
        ImGui::TextDisabled("Any unsynced changes will be stored locally until your next sign in.");
        ImGui::Spacing();

        if (ImGui::Button("Sign Out", ImVec2(120, 30))) {
            sync_manager_->sign_out();
            current_state_ = CloudUIState::DISCONNECTED;
            show_sign_out_confirmation_ = false;
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 30))) {
            show_sign_out_confirmation_ = false;
        }
    }
    ImGui::End();
}

void CloudManagementPanel::render_delete_confirmation() {
    if (ImGui::Begin("Confirm Delete", &show_delete_confirmation_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Are you sure you want to delete the selected items?");
        ImGui::Text("This action cannot be undone.");
        ImGui::Spacing();

        if (ImGui::Button("Delete", ImVec2(120, 30))) {
            // Delete selected items
            delete_selected_files();
            show_delete_confirmation_ = false;
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 30))) {
            show_delete_confirmation_ = false;
        }
    }
    ImGui::End();
}

// Data update methods
void CloudManagementPanel::refresh_data() {
    update_account_info();
    update_cloud_files();
    update_print_history();
}

void CloudManagementPanel::update_cloud_files() {
    if (sync_manager_->get_sync_state() != Cloud::SyncState::CONNECTED) {
        cloud_files_.clear();
        return;
    }

    try {
        auto files = sync_manager_->list_files(Cloud::StorageType::MODELS);
        cloud_files_.clear();
        for (const auto& file : files) {
            cloud_files_.push_back(convert_to_file_item(file));
        }
    } catch (const std::exception& e) {
        show_error("Failed to load cloud files: " + std::string(e.what()));
    }
}

void CloudManagementPanel::update_print_history() {
    if (sync_manager_->get_sync_state() != Cloud::SyncState::CONNECTED) {
        print_history_items_.clear();
        return;
    }

    try {
        auto jobs = sync_manager_->get_print_history(50);
        print_history_items_.clear();
        for (const auto& job : jobs) {
            print_history_items_.push_back(convert_to_history_item(job));
        }
    } catch (const std::exception& e) {
        show_error("Failed to load print history: " + std::string(e.what()));
    }
}

void CloudManagementPanel::update_account_info() {
    // Account info is updated via callback
}

// UI interaction methods
void CloudManagementPanel::upload_files(const std::vector<std::string>& file_paths) {
    for (const auto& file_path : file_paths) {
        upload_progress_[file_path] = 0.0;

        // Start async upload
        std::thread([this, file_path]() {
            try {
                auto file_id = sync_manager_->upload_file(file_path, Cloud::StorageType::MODELS,
                    [this, file_path](double progress, const std::string& status) {
                        upload_progress_[file_path] = progress;
                    });

                if (!file_id.empty()) {
                    // Upload successful
                    update_cloud_files();
                }
            } catch (const std::exception& e) {
                show_error("Upload failed: " + std::string(e.what()));
            }

            upload_progress_.erase(file_path);
        }).detach();
    }
}

void CloudManagementPanel::download_selected_files() {
    auto selected = get_selected_files();
    for (const auto& file_id : selected) {
        download_selected_files();
    }
}

void CloudManagementPanel::delete_selected_files() {
    auto selected = get_selected_files();
    for (const auto& file_id : selected) {
        if (sync_manager_->delete_file(file_id)) {
            update_cloud_files();
        }
    }
    clear_selection();
}

void CloudManagementPanel::share_selected_files() {
    auto selected = get_selected_files();
    // Implement sharing functionality
}

std::vector<std::string> CloudManagementPanel::get_selected_files() const {
    std::vector<std::string> selected;
    for (const auto& file : cloud_files_) {
        if (file.is_selected) {
            selected.push_back(file.file_id);
        }
    }
    return selected;
}

void CloudManagementPanel::clear_selection() {
    for (auto& file : cloud_files_) {
        file.is_selected = false;
    }
}

void CloudManagementPanel::select_all_files() {
    for (auto& file : cloud_files_) {
        file.is_selected = true;
    }
}

// Color and formatting helpers
ImVec4 CloudManagementPanel::get_status_color(Cloud::SyncState state) const {
    switch (state) {
        case Cloud::SyncState::CONNECTED:
        case Cloud::SyncState::SYNCED:
            return config_.success_color;
        case Cloud::SyncState::SYNCING:
            return config_.warning_color;
        case Cloud::SyncState::OFFLINE:
            return ImVec4(1.0f, 0.5f, 0.0f, 1.0f); // Orange
        case Cloud::SyncState::ERROR:
            return config_.error_color;
        default:
            return ImVec4(0.5f, 0.5f, 0.5f, 1.0f); // Gray
    }
}

ImVec4 CloudManagementPanel::get_quality_color(const std::string& quality) const {
    if (quality == "excellent") return config_.success_color;
    if (quality == "good") return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    if (quality == "fair") return config_.warning_color;
    if (quality == "poor") return config_.error_color;
    return ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
}

std::string CloudManagementPanel::get_file_icon(const std::string& filename) const {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".stl") return "🔷";
    if (ext == ".obj") return "🔶";
    if (ext == ".3mf") return "📦";
    if (ext == ".gcode" || ext == ".gco") return "📄";
    if (ext == ".json" || ext == ".config") return "⚙️";
    return "📄";
}

std::string CloudManagementPanel::format_file_size(size_t size) const {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_index = 0;
    double size_d = static_cast<double>(size);

    while (size_d >= 1024.0 && unit_index < 4) {
        size_d /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << size_d << " " << units[unit_index];
    return oss.str();
}

std::string CloudManagementPanel::format_date(const std::chrono::system_clock::time_point& time) const {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M");
    return oss.str();
}

std::string CloudManagementPanel::get_sync_status_text(Cloud::SyncState state) const {
    switch (state) {
        case Cloud::SyncState::DISCONNECTED: return "Disconnected";
        case Cloud::SyncState::CONNECTING: return "Connecting...";
        case Cloud::SyncState::CONNECTED: return "Connected";
        case Cloud::SyncState::SYNCING: return "Syncing...";
        case Cloud::SyncState::SYNCED: return "Synced";
        case Cloud::SyncState::CONFLICT: return "Conflict Detected";
        case Cloud::SyncState::ERROR: return "Error";
        case Cloud::SyncState::OFFLINE: return "Offline";
        default: return "Unknown";
    }
}

// Error handling
void CloudManagementPanel::show_error(const std::string& message) {
    error_message_ = message;
    error_time_ = std::chrono::system_clock::now();
    show_error_ = true;
}

void CloudManagementPanel::clear_error() {
    error_message_.clear();
    show_error_ = false;
}

bool CloudManagementPanel::should_show_error() const {
    if (!show_error_) return false;

    // Auto-hide error after 5 seconds
    auto elapsed = std::chrono::system_clock::now() - error_time_;
    return elapsed < std::chrono::seconds(5);
}

// Data conversion helpers
CloudFileItem CloudManagementPanel::convert_to_file_item(const Cloud::CloudFile& cloud_file) {
    CloudFileItem item;
    item.file_id = cloud_file.file_id;
    item.filename = cloud_file.filename;
    item.file_path = cloud_file.file_path;
    item.file_size = cloud_file.file_size;
    item.content_type = cloud_file.content_type;
    item.upload_date = format_date(cloud_file.modified_at);
    item.is_directory = false;
    item.is_selected = false;
    item.icon_name = get_file_icon(cloud_file.filename);
    return item;
}

PrintHistoryItem CloudManagementPanel::convert_to_history_item(const Cloud::PrintJobRecord& job) {
    PrintHistoryItem item;
    item.job_id = job.job_id;
    item.model_name = job.model_name;
    item.print_date = job.start_time;
    item.completed_successfully = job.completed_successfully;
    item.print_time_hours = job.print_time_hours;
    item.filament_used_grams = job.filament_used_grams;
    item.user_rating = job.user_rating;
    item.quality_rating = job.quality_rating;
    item.is_public = job.is_public;

    // Set status text and color
    if (job.completed_successfully) {
        item.status_text = "Completed";
        item.status_color = config_.success_color;
    } else {
        item.status_text = "Failed";
        item.status_color = config_.error_color;
    }

    return item;
}

// Placeholder implementations for various methods
bool CloudManagementPanel::validate_sign_in_input() const {
    return !email_input_.empty() && !password_input_.empty();
}

void CloudManagementPanel::show_create_account_dialog() {
    // Implementation for create account dialog
}

void CloudManagementPanel::show_forgot_password_dialog() {
    // Implementation for forgot password dialog
}

void CloudManagementPanel::show_upload_dialog() {
    // Implementation for file upload dialog
}

double CloudManagementPanel::get_storage_usage_by_type(Cloud::StorageType type) const {
    // Implementation to get storage usage by type
    return 0.0;
}

void CloudManagementPanel::save_ui_state() {
    // Implementation to save UI state to persistent storage
}

void CloudManagementPanel::load_ui_state() {
    // Implementation to load UI state from persistent storage
}

} // namespace UI
} // namespace TurboSnail