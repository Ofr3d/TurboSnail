#pragma once

#include "data_collector.hpp"
#include <functional>
#include <memory>

namespace TurboSnail {

// UI event callbacks for privacy controls
using PrivacyCallback = std::function<void(DataProfile, bool)>;
using ConsentCallback = std::function<void(DataProfile, ConsentStatus)>;
using PrivacyLevelCallback = std::function<void(DataProfile, PrivacyLevel)>;

// Privacy control UI states
enum class PrivacyUIState {
    INITIAL_SETUP,
    NORMAL_OPERATION,
    CONSENT_REQUESTED,
    DATA_EXPORT,
    PRIVACY_AUDIT
};

// UI configuration for privacy controls
struct PrivacyUIConfig {
    bool show_detailed_explanations{true};
    bool show_data_previews{true};
    bool show_compliance_info{true};
    bool show_usage_statistics{true};
    std::string language{"en"};
    std::string theme{"system"};
    bool simplify_ui{false};
};

// Privacy consent dialog options
struct ConsentDialogOptions {
    std::string title;
    std::string message;
    std::string data_summary;
    std::vector<std::string> benefits;
    std::vector<std::string> risks;
    std::vector<std::string> alternatives;
    bool allow_partial_consent{true};
    int default_expiration_days{365};
};

class PrivacyControls {
public:
    PrivacyControls(std::shared_ptr<DataCollector> collector);
    ~PrivacyControls();

    // UI initialization
    bool initialize(const PrivacyUIConfig& config = PrivacyUIConfig{});
    bool show_privacy_dashboard();
    bool hide_privacy_dashboard();

    // Consent management UI
    bool show_consent_dialog(DataProfile profile, const ConsentDialogOptions& options);
    bool show_general_consent_dialog(const ConsentDialogOptions& options);
    bool update_consent_ui(DataProfile profile, ConsentStatus status);

    // Profile control UI
    bool show_profile_controls();
    bool enable_profile_ui(DataProfile profile, bool enabled);
    bool update_privacy_level_ui(DataProfile profile, PrivacyLevel level);

    // Data viewing UI
    bool show_data_viewer(DataProfile profile);
    bool show_anonymized_data_preview(DataProfile profile);
    bool show_privacy_report();

    // Export and deletion UI
    bool show_data_export_dialog(DataProfile profile);
    bool show_data_deletion_dialog();
    bool show_retention_settings();

    // Settings and preferences UI
    bool show_privacy_settings();
    bool show_compliance_info();
    bool show_data_usage_statistics();

    // UI event handlers
    void set_profile_callback(const PrivacyCallback& callback);
    void set_consent_callback(const ConsentCallback& callback);
    void set_privacy_level_callback(const PrivacyLevelCallback& callback);

    // UI state management
    void set_ui_state(PrivacyUIState state);
    PrivacyUIState get_ui_state() const;

    // UI configuration
    void update_ui_config(const PrivacyUIConfig& config);
    PrivacyUIConfig get_ui_config() const;

    // Help and education
    bool show_privacy_help();
    bool show_data_policy();
    bool show_compliance_documentation();

private:
    struct UIState {
        PrivacyUIState current_state{PrivacyUIState::INITIAL_SETUP};
        bool dashboard_visible{false};
        DataProfile active_profile{DataProfile::MACHINE_PROFILE};
        std::map<DataProfile, bool> consent_dialogs_shown;
        std::chrono::system_clock::time_point last_ui_interaction;
    };

    std::shared_ptr<DataCollector> collector_;
    PrivacyUIConfig config_;
    UIState ui_state_;

    // Callbacks
    PrivacyCallback profile_callback_;
    ConsentCallback consent_callback_;
    PrivacyLevelCallback privacy_level_callback_;

    // UI rendering helpers
    std::string generate_consent_dialog_html(DataProfile profile, const ConsentDialogOptions& options);
    std::string generate_profile_controls_html();
    std::string generate_data_viewer_html(DataProfile profile);
    std::string generate_privacy_report_html();
    std::string generate_compliance_info_html();

    // UI interaction handlers
    void handle_profile_toggle(DataProfile profile, bool enabled);
    void handle_consent_change(DataProfile profile, ConsentStatus consent);
    void handle_privacy_level_change(DataProfile profile, PrivacyLevel level);
    void handle_data_export_request(DataProfile profile, const std::string& filepath);
    void handle_data_deletion_request();

    // Validation and checks
    bool validate_ui_config(const PrivacyUIConfig& config) const;
    bool can_show_dialog(DataProfile profile) const;

    // UI persistence
    void save_ui_state();
    void load_ui_state();

    // Localization support
    std::string get_localized_text(const std::string& key) const;
    std::map<std::string, std::string> get_localized_consent_text(DataProfile profile) const;

    // Theme and styling
    std::string get_ui_stylesheet() const;
    std::string get_privacy_icon(const std::string& icon_type) const;
};

}