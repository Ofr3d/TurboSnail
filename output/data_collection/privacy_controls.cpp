#include "privacy_controls.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <ctime>

namespace TurboSnail {

PrivacyControls::PrivacyControls(std::shared_ptr<DataCollector> collector)
    : collector_(collector) {
}

PrivacyControls::~PrivacyControls() {
    save_ui_state();
}

bool PrivacyControls::initialize(const PrivacyUIConfig& config) {
    if (!validate_ui_config(config)) {
        return false;
    }

    config_ = config;
    load_ui_state();

    // Initialize UI with current collector state
    auto preferences = collector_->get_privacy_preferences();

    // Set up initial UI state based on consent status
    if (preferences.general_consent == ConsentStatus::NOT_ASKED) {
        ui_state_.current_state = PrivacyUIState::INITIAL_SETUP;
    } else {
        ui_state_.current_state = PrivacyUIState::NORMAL_OPERATION;
    }

    return true;
}

bool PrivacyControls::show_privacy_dashboard() {
    ui_state_.dashboard_visible = true;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();

    // Generate and show the dashboard HTML
    std::string dashboard_html = generate_dashboard_html();

    // In a real implementation, this would render in a web view or native UI
    // For now, we'll simulate the UI interaction

    save_ui_state();
    return true;
}

bool PrivacyControls::hide_privacy_dashboard() {
    ui_state_.dashboard_visible = false;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_consent_dialog(DataProfile profile, const ConsentDialogOptions& options) {
    if (!can_show_dialog(profile)) {
        return false;
    }

    ui_state_.active_profile = profile;
    ui_state_.consent_dialogs_shown[profile] = true;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();

    // Generate consent dialog HTML
    std::string dialog_html = generate_consent_dialog_html(profile, options);

    // In a real implementation, this would show a modal dialog
    // For now, we'll simulate the interaction

    save_ui_state();
    return true;
}

bool PrivacyControls::show_general_consent_dialog(const ConsentDialogOptions& options) {
    return show_consent_dialog(DataProfile::MACHINE_PROFILE, options); // Use any profile for general consent
}

bool PrivacyControls::update_consent_ui(DataProfile profile, ConsentStatus status) {
    handle_consent_change(profile, status);
    return true;
}

bool PrivacyControls::show_profile_controls() {
    std::string controls_html = generate_profile_controls_html();

    // In a real implementation, this would render the profile control UI
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::enable_profile_ui(DataProfile profile, bool enabled) {
    handle_profile_toggle(profile, enabled);
    return true;
}

bool PrivacyControls::update_privacy_level_ui(DataProfile profile, PrivacyLevel level) {
    handle_privacy_level_change(profile, level);
    return true;
}

bool PrivacyControls::show_data_viewer(DataProfile profile) {
    std::string viewer_html = generate_data_viewer_html(profile);

    // In a real implementation, this would show a data viewer interface
    ui_state_.active_profile = profile;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_anonymized_data_preview(DataProfile profile) {
    auto anonymized_data = collector_->get_anonymized_data(profile);

    // In a real implementation, this would show a preview of anonymized data
    ui_state_.active_profile = profile;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_privacy_report() {
    std::string report_html = generate_privacy_report_html();

    // In a real implementation, this would show the privacy report
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_data_export_dialog(DataProfile profile) {
    // In a real implementation, this would show a file picker dialog
    std::string default_path = "turbo_snail_data_export_" + std::to_string(static_cast<int>(profile)) + ".json";
    handle_data_export_request(profile, default_path);
    return true;
}

bool PrivacyControls::show_data_deletion_dialog() {
    // In a real implementation, this would show a confirmation dialog
    handle_data_deletion_request();
    return true;
}

bool PrivacyControls::show_retention_settings() {
    // In a real implementation, this would show retention settings UI
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_privacy_settings() {
    // In a real implementation, this would show comprehensive privacy settings
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_compliance_info() {
    std::string compliance_html = generate_compliance_info_html();

    // In a real implementation, this would show compliance information
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_data_usage_statistics() {
    auto stats = collector_->get_statistics();

    // In a real implementation, this would show usage statistics
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

// UI event handlers
void PrivacyControls::set_profile_callback(const PrivacyCallback& callback) {
    profile_callback_ = callback;
}

void PrivacyControls::set_consent_callback(const ConsentCallback& callback) {
    consent_callback_ = callback;
}

void PrivacyControls::set_privacy_level_callback(const PrivacyLevelCallback& callback) {
    privacy_level_callback_ = callback;
}

// UI state management
void PrivacyControls::set_ui_state(PrivacyUIState state) {
    ui_state_.current_state = state;
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
}

PrivacyUIState PrivacyControls::get_ui_state() const {
    return ui_state_.current_state;
}

// UI configuration
void PrivacyControls::update_ui_config(const PrivacyUIConfig& config) {
    if (validate_ui_config(config)) {
        config_ = config;
        save_ui_state();
    }
}

PrivacyUIConfig PrivacyControls::get_ui_config() const {
    return config_;
}

// Help and education
bool PrivacyControls::show_privacy_help() {
    // In a real implementation, this would show privacy help documentation
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_data_policy() {
    // In a real implementation, this would show the data policy
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

bool PrivacyControls::show_compliance_documentation() {
    // In a real implementation, this would show compliance documentation
    ui_state_.last_ui_interaction = std::chrono::system_clock::now();
    save_ui_state();
    return true;
}

// Private implementation methods

std::string PrivacyControls::generate_dashboard_html() {
    std::stringstream html;

    html << R"(
<!DOCTYPE html>
<html>
<head>
    <title>TurboSnail Privacy Dashboard</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f5f5f5; }
        .container { max-width: 1200px; margin: 0 auto; background-color: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        .header { text-align: center; margin-bottom: 30px; }
        .section { margin-bottom: 30px; padding: 20px; border: 1px solid #ddd; border-radius: 5px; }
        .profile-card { display: inline-block; margin: 10px; padding: 15px; border: 1px solid #ccc; border-radius: 5px; min-width: 250px; }
        .profile-card.enabled { border-color: #4CAF50; background-color: #f9f9f9; }
        .profile-card.disabled { border-color: #f44336; background-color: #fff5f5; }
        .toggle { position: relative; display: inline-block; width: 60px; height: 34px; }
        .toggle input { opacity: 0; width: 0; height: 0; }
        .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #ccc; transition: .4s; border-radius: 34px; }
        .slider:before { position: absolute; content: ""; height: 26px; width: 26px; left: 4px; bottom: 4px; background-color: white; transition: .4s; border-radius: 50%; }
        input:checked + .slider { background-color: #4CAF50; }
        input:checked + .slider:before { transform: translateX(26px); }
        .btn { background-color: #4CAF50; color: white; padding: 10px 20px; border: none; border-radius: 4px; cursor: pointer; margin: 5px; }
        .btn-secondary { background-color: #757575; }
        .btn-danger { background-color: #f44336; }
        .status { padding: 5px 10px; border-radius: 3px; font-size: 12px; font-weight: bold; }
        .status.enabled { background-color: #4CAF50; color: white; }
        .status.disabled { background-color: #f44336; color: white; }
        .status.partial { background-color: #ff9800; color: white; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🔒 TurboSnail Privacy Dashboard</h1>
            <p>Manage your data collection preferences with complete control</p>
        </div>

        <div class="section">
            <h2>📊 Data Collection Overview</h2>
            <div id="overview-content">
                <!-- Overview content will be populated by JavaScript -->
            </div>
        </div>

        <div class="section">
            <h2>⚙️ Profile Controls</h2>
            <div id="profile-controls">
                <!-- Profile controls will be populated by JavaScript -->
            </div>
        </div>

        <div class="section">
            <h2>📈 Data Statistics</h2>
            <div id="statistics-content">
                <!-- Statistics will be populated by JavaScript -->
            </div>
        </div>

        <div class="section">
            <h2>🔧 Quick Actions</h2>
            <button class="btn" onclick="showPrivacyReport()">View Privacy Report</button>
            <button class="btn btn-secondary" onclick="exportData()">Export My Data</button>
            <button class="btn btn-secondary" onclick="showRetentionSettings()">Retention Settings</button>
            <button class="btn btn-danger" onclick="deleteData()">Delete All Data</button>
        </div>

        <div class="section">
            <h2>📚 Learn More</h2>
            <button class="btn btn-secondary" onclick="showPrivacyHelp()">Privacy Help</button>
            <button class="btn btn-secondary" onclick="showDataPolicy()">Data Policy</button>
            <button class="btn btn-secondary" onclick="showComplianceInfo()">Compliance Info</button>
        </div>
    </div>

    <script>
        // Simulate dynamic content loading
        function loadOverview() {
            const overview = document.getElementById('overview-content');
            overview.innerHTML = `
                <p><strong>Data Collection:</strong> <span class="status enabled">ENABLED</span></p>
                <p><strong>General Consent:</strong> <span class="status enabled">GRANTED</span></p>
                <p><strong>Sharing Method:</strong> Anonymous</p>
                <p><strong>Data Retention:</strong> 365 days</p>
            `;
        }

        function loadProfileControls() {
            const controls = document.getElementById('profile-controls');
            controls.innerHTML = `
                <div class="profile-card enabled">
                    <h3>🖨️ Machine Profile</h3>
                    <p>Collect printer specifications and capabilities</p>
                    <label class="toggle">
                        <input type="checkbox" checked onchange="toggleProfile('machine', this.checked)">
                        <span class="slider"></span>
                    </label>
                    <p><small>Privacy Level: Standard</small></p>
                </div>
                <div class="profile-card disabled">
                    <h3>🧵 Filament Profile</h3>
                    <p>Collect material properties and specifications</p>
                    <label class="toggle">
                        <input type="checkbox" onchange="toggleProfile('filament', this.checked)">
                        <span class="slider"></span>
                    </label>
                    <p><small>Privacy Level: Minimal</small></p>
                </div>
                <div class="profile-card disabled">
                    <h3>⚙️ Print Settings</h3>
                    <p>Collect print configuration and quality settings</p>
                    <label class="toggle">
                        <input type="checkbox" onchange="toggleProfile('settings', this.checked)">
                        <span class="slider"></span>
                    </label>
                    <p><small>Privacy Level: Minimal</small></p>
                </div>
            `;
        }

        function loadStatistics() {
            const stats = document.getElementById('statistics-content');
            stats.innerHTML = `
                <p><strong>Records Collected:</strong> 0</p>
                <p><strong>Records Shared:</strong> 0</p>
                <p><strong>Machine Profiles:</strong> 0</p>
                <p><strong>Filament Profiles:</strong> 0</p>
                <p><strong>Print Settings:</strong> 0</p>
            `;
        }

        // Initialize page
        document.addEventListener('DOMContentLoaded', function() {
            loadOverview();
            loadProfileControls();
            loadStatistics();
        });

        // Placeholder functions for UI interactions
        function toggleProfile(profile, enabled) {
            console.log('Toggling profile:', profile, enabled);
            // In real implementation, this would call back to the PrivacyControls class
        }

        function showPrivacyReport() {
            console.log('Showing privacy report');
        }

        function exportData() {
            console.log('Exporting data');
        }

        function showRetentionSettings() {
            console.log('Showing retention settings');
        }

        function deleteData() {
            if (confirm('Are you sure you want to delete all your data? This action cannot be undone.')) {
                console.log('Deleting all data');
            }
        }

        function showPrivacyHelp() {
            console.log('Showing privacy help');
        }

        function showDataPolicy() {
            console.log('Showing data policy');
        }

        function showComplianceInfo() {
            console.log('Showing compliance info');
        }
    </script>
</body>
</html>
)";

    return html.str();
}

std::string PrivacyControls::generate_consent_dialog_html(DataProfile profile, const ConsentDialogOptions& options) {
    std::stringstream html;

    std::string profile_name = "Unknown";
    switch (profile) {
        case DataProfile::MACHINE_PROFILE: profile_name = "Machine Profile"; break;
        case DataProfile::FILAMENT_PROFILE: profile_name = "Filament Profile"; break;
        case DataProfile::PRINT_SETTINGS: profile_name = "Print Settings"; break;
    }

    html << R"(
<!DOCTYPE html>
<html>
<head>
    <title>Data Collection Consent - )" << profile_name << R"(</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f5f5f5; }
        .dialog { max-width: 600px; margin: 50px auto; background-color: white; padding: 30px; border-radius: 8px; box-shadow: 0 4px 20px rgba(0,0,0,0.15); }
        .header { text-align: center; margin-bottom: 25px; }
        .benefits { background-color: #e8f5e8; padding: 15px; border-radius: 5px; margin: 15px 0; }
        .risks { background-color: #fff3f3; padding: 15px; border-radius: 5px; margin: 15px 0; }
        .data-preview { background-color: #f5f5f5; padding: 15px; border-radius: 5px; margin: 15px 0; font-family: monospace; font-size: 12px; }
        .buttons { text-align: center; margin-top: 25px; }
        .btn { background-color: #4CAF50; color: white; padding: 12px 24px; border: none; border-radius: 4px; cursor: pointer; margin: 5px; font-size: 16px; }
        .btn-secondary { background-color: #757575; }
        .btn-danger { background-color: #f44336; }
        .btn-large { padding: 15px 30px; font-size: 18px; }
    </style>
</head>
<body>
    <div class="dialog">
        <div class="header">
            <h1>🔒 Data Collection Consent</h1>
            <h2>)" << profile_name << R"(</h2>
        </div>

        <div class="content">
            <p><strong>)" << options.message << R"(</strong></p>

            <div class="data-preview">
                <strong>📊 Data to be collected:</strong><br>
)" << options.data_summary << R"(
            </div>

            <div class="benefits">
                <strong>✅ Benefits of sharing:</strong><br>
                <ul>)";

                for (const auto& benefit : options.benefits) {
                    html << "<li>" << benefit << "</li>";
                }

                html << R"(</ul>
            </div>

            <div class="risks">
                <strong>⚠️ Privacy considerations:</strong><br>
                <ul>)";

                for (const auto& risk : options.risks) {
                    html << "<li>" << risk << "</li>";
                }

                html << R"(</ul>
            </div>

            <p><strong>🔒 Your privacy controls:</strong></p>
            <ul>
                <li>You can disable data collection at any time</li>
                <li>You can choose different privacy levels</li>
                <li>All data is anonymized before sharing</li>
                <li>You can request complete data deletion</li>
                <li>Data is automatically deleted after )" << options.default_expiration_days << R"( days</li>
            </ul>
        </div>

        <div class="buttons">
            <button class="btn btn-large" onclick="grantConsent()">✅ Allow Collection</button>
            <button class="btn btn-secondary btn-large" onclick="partialConsent()">⚠️ Partial Consent</button>
            <button class="btn btn-danger btn-large" onclick="denyConsent()">❌ Deny Collection</button>
        </div>

        <div class="buttons">
            <button class="btn btn-secondary" onclick="learnMore()">📚 Learn More</button>
            <button class="btn btn-secondary" onclick="showAlternatives()">🔄 Alternatives</button>
            <button class="btn btn-secondary" onclick="remindLater()">⏰ Remind Later</button>
        </div>
    </div>

    <script>
        function grantConsent() {
            console.log('Consent granted for profile: )" << static_cast<int>(profile) << R"(');
            // In real implementation, this would call back to the PrivacyControls class
            window.close(); // or hide dialog
        }

        function partialConsent() {
            console.log('Partial consent requested for profile: )" << static_cast<int>(profile) << R"(');
            // Show privacy level selection dialog
        }

        function denyConsent() {
            console.log('Consent denied for profile: )" << static_cast<int>(profile) << R"(');
            // In real implementation, this would call back to the PrivacyControls class
            window.close(); // or hide dialog
        }

        function learnMore() {
            console.log('Show more information');
            // Open help documentation
        }

        function showAlternatives() {
            console.log('Show alternatives');
            // Show alternative options
        }

        function remindLater() {
            console.log('Remind user later');
            // Schedule reminder
        }
    </script>
</body>
</html>
)";

    return html.str();
}

std::string PrivacyControls::generate_profile_controls_html() {
    std::stringstream html;

    html << R"(
<div class="profile-controls">
    <h3>Profile Management</h3>
    <div class="profile-list">
        <div class="profile-item">
            <div class="profile-header">
                <h4>🖨️ Machine Profile</h4>
                <label class="toggle">
                    <input type="checkbox" id="machine-toggle">
                    <span class="slider"></span>
                </label>
            </div>
            <div class="privacy-level">
                <label>Privacy Level:</label>
                <select id="machine-privacy">
                    <option value="0">None</option>
                    <option value="1">Minimal</option>
                    <option value="2" selected>Standard</option>
                    <option value="3">Detailed</option>
                </select>
            </div>
            <div class="profile-actions">
                <button onclick="viewData('machine')">View Data</button>
                <button onclick="exportData('machine')">Export</button>
            </div>
        </div>

        <div class="profile-item">
            <div class="profile-header">
                <h4>🧵 Filament Profile</h4>
                <label class="toggle">
                    <input type="checkbox" id="filament-toggle">
                    <span class="slider"></span>
                </label>
            </div>
            <div class="privacy-level">
                <label>Privacy Level:</label>
                <select id="filament-privacy">
                    <option value="0">None</option>
                    <option value="1" selected>Minimal</option>
                    <option value="2">Standard</option>
                    <option value="3">Detailed</option>
                </select>
            </div>
            <div class="profile-actions">
                <button onclick="viewData('filament')">View Data</button>
                <button onclick="exportData('filament')">Export</button>
            </div>
        </div>

        <div class="profile-item">
            <div class="profile-header">
                <h4>⚙️ Print Settings</h4>
                <label class="toggle">
                    <input type="checkbox" id="settings-toggle">
                    <span class="slider"></span>
                </label>
            </div>
            <div class="privacy-level">
                <label>Privacy Level:</label>
                <select id="settings-privacy">
                    <option value="0">None</option>
                    <option value="1" selected>Minimal</option>
                    <option value="2">Standard</option>
                    <option value="3">Detailed</option>
                </select>
            </div>
            <div class="profile-actions">
                <button onclick="viewData('settings')">View Data</button>
                <button onclick="exportData('settings')">Export</button>
            </div>
        </div>
    </div>
</div>

<script>
    function viewData(profile) {
        console.log('Viewing data for:', profile);
    }

    function exportData(profile) {
        console.log('Exporting data for:', profile);
    }
</script>
)";

    return html.str();
}

std::string PrivacyControls::generate_data_viewer_html(DataProfile profile) {
    std::stringstream html;

    std::string profile_name = "Unknown";
    switch (profile) {
        case DataProfile::MACHINE_PROFILE: profile_name = "Machine"; break;
        case DataProfile::FILAMENT_PROFILE: profile_name = "Filament"; break;
        case DataProfile::PRINT_SETTINGS: profile_name = "Print Settings"; break;
    }

    html << R"(
<div class="data-viewer">
    <h3>📊 )" << profile_name << R"( Data Viewer</h3>
    <div class="viewer-controls">
        <button onclick="refreshData()">🔄 Refresh</button>
        <button onclick="exportData()">💾 Export</button>
        <button onclick="showAnonymized()">👁️ Show Anonymized</button>
        <button onclick="clearData()">🗑️ Clear Data</button>
    </div>
    <div class="data-content">
        <div class="data-stats">
            <p><strong>Total Records:</strong> <span id="total-records">0</span></p>
            <p><strong>Latest Entry:</strong> <span id="latest-entry">None</span></p>
            <p><strong>Data Size:</strong> <span id="data-size">0 KB</span></p>
        </div>
        <div class="data-table-container">
            <table class="data-table">
                <thead>
                    <tr>
                        <th>ID</th>
                        <th>Key Parameters</th>
                        <th>Collected</th>
                        <th>Actions</th>
                    </tr>
                </thead>
                <tbody id="data-tbody">
                    <!-- Data rows will be populated dynamically -->
                </tbody>
            </table>
        </div>
    </div>
</div>

<script>
    function refreshData() {
        console.log('Refreshing data for profile: )" << static_cast<int>(profile) << R"(');
        // Reload data from collector
    }

    function exportData() {
        console.log('Exporting data for profile: )" << static_cast<int>(profile) << R"(');
        // Show export dialog
    }

    function showAnonymized() {
        console.log('Showing anonymized data for profile: )" << static_cast<int>(profile) << R"(');
        // Show anonymized preview
    }

    function clearData() {
        if (confirm('Are you sure you want to delete all data for this profile?')) {
            console.log('Clearing data for profile: )" << static_cast<int>(profile) << R"(');
        }
    }

    // Initialize data viewer
    document.addEventListener('DOMContentLoaded', function() {
        refreshData();
    });
</script>
)";

    return html.str();
}

std::string PrivacyControls::generate_privacy_report_html() {
    auto report = collector_->generate_privacy_report();
    auto preferences = collector_->get_privacy_preferences();
    auto stats = collector_->get_statistics();

    std::stringstream html;

    html << R"(
<div class="privacy-report">
    <h3>🔒 Privacy Report</h3>
    <div class="report-content">
        <pre style="background-color: #f5f5f5; padding: 15px; border-radius: 5px; overflow-x: auto;">)" << report << R"(</pre>
    </div>
    <div class="report-actions">
        <button onclick="downloadReport()">📥 Download Report</button>
        <button onclick="shareReport()">📤 Share Report</button>
        <button onclick="scheduleReport()">⏰ Schedule Reports</button>
    </div>
</div>

<script>
    function downloadReport() {
        console.log('Downloading privacy report');
    }

    function shareReport() {
        console.log('Sharing privacy report');
    }

    function scheduleReport() {
        console.log('Scheduling privacy reports');
    }
</script>
)";

    return html.str();
}

std::string PrivacyControls::generate_compliance_info_html() {
    auto policies = collector_->get_data_policies();
    bool gdpr_compliant = collector_->is_gdpr_compliant();
    bool ccpa_compliant = collector_->is_ccpa_compliant();

    std::stringstream html;

    html << R"(
<div class="compliance-info">
    <h3>📋 Compliance Information</h3>

    <div class="compliance-status">
        <div class="compliance-item">
            <h4>GDPR Compliance</h4>
            <div class="status )" << (gdpr_compliant ? "compliant" : "non-compliant") << R"(">
                )" << (gdpr_compliant ? "✅ Compliant" : "❌ Non-Compliant") << R"(
            </div>
        </div>

        <div class="compliance-item">
            <h4>CCPA Compliance</h4>
            <div class="status )" << (ccpa_compliant ? "compliant" : "non-compliant") << R"(">
                )" << (ccpa_compliant ? "✅ Compliant" : "❌ Non-Compliant") << R"(
            </div>
        </div>
    </div>

    <div class="data-policies">
        <h4>Data Collection Policies</h4>
        <ul>)";

        for (const auto& policy : policies) {
            html << "<li>" << policy << "</li>";
        }

        html << R"(</ul>
    </div>

    <div class="user-rights">
        <h4>Your Rights</h4>
        <ul>
            <li>Right to know what data is collected</li>
            <li>Right to access your data</li>
            <li>Right to correct inaccurate data</li>
            <li>Right to delete your data</li>
            <li>Right to opt-out of data collection</li>
            <li>Right to data portability</li>
        </ul>
    </div>

    <div class="contact-info">
        <h4>Data Protection Contact</h4>
        <p>For privacy concerns or data requests, please contact:</p>
        <p>Email: privacy@turbosnail.com</p>
        <p>Address: Privacy Department, TurboSnail Inc.</p>
    </div>
</div>
)";

    return html.str();
}

// UI interaction handlers
void PrivacyControls::handle_profile_toggle(DataProfile profile, bool enabled) {
    if (profile_callback_) {
        profile_callback_(profile, enabled);
    }

    collector_->enable_profile(profile, enabled);
}

void PrivacyControls::handle_consent_change(DataProfile profile, ConsentStatus consent) {
    if (consent_callback_) {
        consent_callback_(profile, consent);
    }

    collector_->set_consent(profile, consent);
}

void PrivacyControls::handle_privacy_level_change(DataProfile profile, PrivacyLevel level) {
    if (privacy_level_callback_) {
        privacy_level_callback_(profile, level);
    }

    collector_->set_privacy_level(profile, level);
}

void PrivacyControls::handle_data_export_request(DataProfile profile, const std::string& filepath) {
    collector_->export_data(filepath, profile);
}

void PrivacyControls::handle_data_deletion_request() {
    collector_->request_data_deletion();
}

// Validation and checks
bool PrivacyControls::validate_ui_config(const PrivacyUIConfig& config) const {
    if (config.language.empty()) return false;
    if (config.theme.empty()) return false;
    return true;
}

bool PrivacyControls::can_show_dialog(DataProfile profile) const {
    return !ui_state_.consent_dialogs_shown[profile];
}

// UI persistence
void PrivacyControls::save_ui_state() {
    // In a real implementation, this would save to persistent storage
}

void PrivacyControls::load_ui_state() {
    // In a real implementation, this would load from persistent storage
}

// Localization support
std::string PrivacyControls::get_localized_text(const std::string& key) const {
    // Simplified localization - in production, this would use proper localization system
    static std::map<std::string, std::string> translations = {
        {"privacy_dashboard", "Privacy Dashboard"},
        {"consent_dialog", "Data Collection Consent"},
        {"enable_collection", "Enable Data Collection"},
        {"privacy_level", "Privacy Level"},
        {"export_data", "Export Data"},
        {"delete_data", "Delete Data"}
    };

    auto it = translations.find(key);
    return it != translations.end() ? it->second : key;
}

std::map<std::string, std::string> PrivacyControls::get_localized_consent_text(DataProfile profile) const {
    std::map<std::string, std::string> text;

    switch (profile) {
        case DataProfile::MACHINE_PROFILE:
            text = {
                {"title", "Machine Profile Data Collection"},
                {"description", "Collect printer specifications and capabilities"},
                {"benefits", "Help improve printer compatibility and performance"},
                {"risks", "Shares technical specifications about your printer"}
            };
            break;
        case DataProfile::FILAMENT_PROFILE:
            text = {
                {"title", "Filament Profile Data Collection"},
                {"description", "Collect material properties and specifications"},
                {"benefits", "Improve material profiles and print quality predictions"},
                {"risks", "Shares information about materials you use"}
            };
            break;
        case DataProfile::PRINT_SETTINGS:
            text = {
                {"title", "Print Settings Data Collection"},
                {"description", "Collect print configuration and quality settings"},
                {"benefits", "Help optimize print settings and share successful configurations"},
                {"risks", "Shares your print preferences and techniques"}
            };
            break;
    }

    return text;
}

// Theme and styling
std::string PrivacyControls::get_ui_stylesheet() const {
    // Return CSS based on theme
    if (config_.theme == "dark") {
        return R"(
            body { background-color: #2d2d2d; color: #ffffff; }
            .container { background-color: #3d3d3d; }
        )";
    } else {
        return R"(
            body { background-color: #f5f5f5; color: #333333; }
            .container { background-color: #ffffff; }
        )";
    }
}

std::string PrivacyControls::get_privacy_icon(const std::string& icon_type) const {
    static std::map<std::string, std::string> icons = {
        {"shield", "🛡️"},
        {"lock", "🔒"},
        {"eye", "👁️"},
        {"settings", "⚙️"},
        {"data", "📊"},
        {"delete", "🗑️"},
        {"export", "💾"},
        {"check", "✅"},
        {"warning", "⚠️"},
        {"help", "❓"}
    };

    auto it = icons.find(icon_type);
    return it != icons.end() ? it->second : "❓";
}

}