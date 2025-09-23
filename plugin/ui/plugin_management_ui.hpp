/**
 * @file plugin_management_ui.hpp
 * @brief Plugin management UI for TurboSnail
 *
 * This file implements the user interface for managing plugins,
 * including loading, configuring, and monitoring plugins.
 */

#ifndef TURBOSNAIL_PLUGIN_MANAGEMENT_UI_HPP
#define TURBOSNAIL_PLUGIN_MANAGEMENT_UI_HPP

#include "../plugin_manager.hpp"
#include "../sdk/plugin_sdk.hpp"
#include "../formats/file_format_plugin.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace plugin {
namespace ui {

/**
 * @brief Plugin management UI class
 *
 * Provides a comprehensive interface for managing all aspects of plugins
 * including loading, configuration, monitoring, and security.
 */
class PluginManagementUI {
public:
    PluginManagementUI();
    virtual ~PluginManagementUI() = default;

    // UI lifecycle
    bool initialize(PluginManager* plugin_manager);
    void shutdown();
    void render();
    void setVisible(bool visible);
    bool isVisible() const;

    // UI events
    void onResize(int width, int height);
    bool handleEvent(const std::string& event_type, const std::any& event_data);

    // Plugin selection
    void selectPlugin(const std::string& plugin_name);
    std::string getSelectedPlugin() const;
    void clearSelection();

    // UI state management
    void setFilter(const std::string& filter);
    std::string getFilter() const;
    void setSortMethod(const std::string& method);
    std::string getSortMethod() const;

    // Configuration
    void setAutoRefresh(bool enabled);
    bool getAutoRefresh() const;
    void setRefreshInterval(int interval_seconds);
    int getRefreshInterval() const;

private:
    // UI rendering methods
    void renderMenuBar();
    void renderToolbar();
    void renderPluginList();
    void renderPluginDetails();
    void renderConfigurationPanel();
    void renderPerformancePanel();
    void renderSecurityPanel();
    void renderDialogs();

    // Plugin list rendering
    void renderPluginListItem(const std::string& plugin_name, const PluginMetadata& metadata);
    void renderPluginListHeader();
    void renderPluginListFilters();
    void renderPluginListContextMenu();

    // Plugin details rendering
    void renderPluginMetadata(const PluginMetadata& metadata);
    void renderPluginStatus(IPlugin* plugin);
    void renderPluginCapabilities(const std::vector<std::string>& capabilities);
    void renderPluginConfiguration(IPlugin* plugin);
    void renderPluginLogs(IPlugin* plugin);

    // Configuration panel
    void renderGlobalSettings();
    void renderPluginSettings();
    void renderSecuritySettings();

    // Performance panel
    void renderPerformanceMetrics();
    void renderResourceUsage();
    void renderTimingInformation();

    // Security panel
    void renderSecurityStatus();
    void renderPermissionSettings();
    void renderSandboxInformation();

    // Dialog rendering
    void renderLoadPluginDialog();
    void renderPluginSettingsDialog();
    void renderSecurityWarningDialog();
    void renderAboutDialog();

    // UI helpers
    void renderStatusIndicator(const std::string& status, const ImVec4& color);
    void renderProgressBar(float progress, const std::string& label);
    void renderBadge(const std::string& text, const ImVec4& color);
    void renderIcon(const std::string& icon_name, const ImVec4& color = ImVec4(1, 1, 1, 1));
    void renderHelpText(const std::string& text);

    // Plugin operations
    void loadPluginFromFile();
    void unloadSelectedPlugin();
    void reloadSelectedPlugin();
    void enableSelectedPlugin();
    void disableSelectedPlugin();
    void configureSelectedPlugin();
    void showPluginDetails(const std::string& plugin_name);
    void exportPluginConfiguration();

    // Plugin management
    void scanForPlugins();
    void installPluginFromURL(const std::string& url);
    void updatePlugin(const std::string& plugin_name);
    void removePlugin(const std::string& plugin_name);

    // Configuration management
    void saveGlobalConfiguration();
    void loadGlobalConfiguration();
    void resetToDefaults();

    // Security management
    void verifyPluginSignature(const std::string& plugin_name);
    void setPluginPermissions(const std::string& plugin_name, const std::vector<std::string>& permissions);
    void sandboxPlugin(const std::string& plugin_name);

    // UI state
    struct UIState {
        bool visible = true;
        bool auto_refresh = true;
        int refresh_interval = 5; // seconds
        std::string filter;
        std::string sort_method = "name";
        std::string selected_plugin;
        bool show_details = false;
        bool show_configuration = false;
        bool show_performance = false;
        bool show_security = false;
        ImVec2 window_size = ImVec2(800, 600);
        ImVec2 window_position = ImVec2(100, 100);
        bool window_docked = false;
    };

    // Dialog states
    struct DialogStates {
        bool show_load_dialog = false;
        bool show_settings_dialog = false;
        bool show_security_warning = false;
        bool show_about_dialog = false;
        bool show_confirmation_dialog = false;
        std::string confirmation_message;
        std::function<void()> confirmation_callback;
    };

    // Plugin list state
    struct PluginListState {
        std::vector<std::string> filtered_plugins;
        bool show_enabled_only = false;
        bool show_loaded_only = false;
        bool show_disabled_only = false;
        std::string search_filter;
        float list_height = 300.0f;
        int selected_item = -1;
        bool context_menu_open = false;
        ImVec2 context_menu_position;
    };

    // Plugin details state
    struct PluginDetailsState {
        bool show_capabilities = true;
        bool show_configuration = true;
        bool show_logs = true;
        bool show_metadata = true;
        float details_height = 400.0f;
        int current_tab = 0;
    };

    // UI state variables
    UIState m_ui_state;
    DialogStates m_dialog_states;
    PluginListState m_list_state;
    PluginDetailsState m_details_state;

    // Plugin manager reference
    PluginManager* m_plugin_manager = nullptr;

    // UI theme and style
    ImVec4 m_color_enabled = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    ImVec4 m_color_disabled = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    ImVec4 m_color_warning = ImVec4(0.9f, 0.6f, 0.2f, 1.0f);
    ImVec4 m_color_info = ImVec4(0.2f, 0.6f, 0.9f, 1.0f);
    ImVec4 m_color_success = ImVec4(0.2f, 0.9f, 0.3f, 1.0f);
    ImVec4 m_color_error = ImVec4(0.9f, 0.2f, 0.2f, 1.0f);

    // Configuration
    std::string m_config_path;
    std::unordered_map<std::string, std::any> m_global_config;

    // Callbacks
    std::function<void(const std::string&, const std::string&)> m_log_callback;
    std::function<void(const std::string&)> m_plugin_loaded_callback;
    std::function<void(const std::string&)> m_plugin_unloaded_callback;

    // Performance tracking
    std::chrono::steady_clock::time_point m_last_refresh;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> m_operation_times;

    // UI utilities
    std::string formatFileSize(size_t size) const;
    std::string formatDuration(double milliseconds) const;
    ImVec4 getStatusColor(const std::string& status) const;
    std::string getPluginIcon(const std::string& plugin_type) const;
    bool isPluginCompatible(const PluginMetadata& metadata) const;
    std::vector<std::string> getPluginIssues(const std::string& plugin_name) const;

    // Auto-refresh management
    void updateAutoRefresh();
    bool shouldRefresh() const;
    void refreshPluginList();

    // Filter and sort
    void applyFilters();
    void sortPluginList();
    bool matchesFilter(const std::string& plugin_name, const PluginMetadata& metadata) const;

    // Configuration persistence
    bool loadConfiguration();
    bool saveConfiguration();
    void resetConfiguration();
};

/**
 * @brief Plugin browser component
 */
class PluginBrowser {
public:
    PluginBrowser(PluginManager* plugin_manager);
    virtual ~PluginBrowser() = default;

    void render();
    void setVisible(bool visible);
    bool isVisible() const;

    void setOnPluginSelectedCallback(std::function<void(const std::string&)> callback);
    void setOnPluginInstalledCallback(std::function<void(const std::string&)> callback);

private:
    void renderBrowserHeader();
    void renderSearchBar();
    void renderCategories();
    void renderPluginGrid();
    void renderPluginCard(const std::string& plugin_name, const PluginMetadata& metadata);
    void renderFilters();
    void renderPagination();

    struct BrowserState {
        bool visible = false;
        std::string search_query;
        std::string selected_category;
        std::string selected_plugin;
        int current_page = 0;
        int items_per_page = 12;
        bool show_installed_only = false;
        bool show_compatible_only = true;
        std::vector<std::string> available_plugins;
    };

    BrowserState m_state;
    PluginManager* m_plugin_manager;
    std::function<void(const std::string&)> m_selected_callback;
    std::function<void(const std::string&)> m_installed_callback;
};

/**
 * @brief Plugin installer component
 */
class PluginInstaller {
public:
    PluginInstaller(PluginManager* plugin_manager);
    virtual ~PluginInstaller() = default;

    void render();
    void installFromFile(const std::string& filename);
    void installFromURL(const std::string& url);
    void setVisible(bool visible);
    bool isVisible() const;

    void setOnInstallCompleteCallback(std::function<void(const std::string&, bool)> callback);

private:
    void renderInstallDialog();
    void renderProgress();
    void renderInstallOptions();
    void renderSecurityChecks();

    struct InstallState {
        bool visible = false;
        bool installing = false;
        float progress = 0.0f;
        std::string current_step;
        std::string install_source;
        std::string plugin_name;
        std::string error_message;
        bool verify_signature = true;
        bool check_compatibility = true;
        bool create_backup = true;
        std::vector<std::string> warnings;
    };

    InstallState m_state;
    PluginManager* m_plugin_manager;
    std::function<void(const std::string&, bool)> m_complete_callback;
};

/**
 * @brief Plugin configuration editor
 */
class PluginConfigEditor {
public:
    PluginConfigEditor(PluginManager* plugin_manager);
    virtual ~PluginConfigEditor() = default;

    void render(const std::string& plugin_name);
    void setVisible(bool visible);
    bool isVisible() const;

    void setOnConfigChangedCallback(std::function<void(const std::string&, const std::unordered_map<std::string, std::any>&)> callback);

private:
    void renderConfigHeader();
    void renderConfigSections();
    void renderGeneralSettings();
    void renderAdvancedSettings();
    void renderSecuritySettings();
    void renderResetOptions();

    struct EditorState {
        bool visible = false;
        std::string current_plugin;
        int current_section = 0;
        bool show_advanced = false;
        bool show_defaults = false;
        std::unordered_map<std::string, std::any> temp_config;
        bool has_unsaved_changes = false;
    };

    EditorState m_state;
    PluginManager* m_plugin_manager;
    std::function<void(const std::string&, const std::unordered_map<std::string, std::any>&)> m_changed_callback;
};

/**
 * @brief Plugin status monitor
 */
class PluginStatusMonitor {
public:
    PluginStatusMonitor(PluginManager* plugin_manager);
    virtual ~PluginStatusMonitor() = default;

    void render();
    void setVisible(bool visible);
    bool isVisible() const;

    void setAutoRefresh(bool enabled);
    void setRefreshInterval(int seconds);

private:
    void renderStatusOverview();
    void renderSystemResources();
    void renderPluginActivity();
    void renderErrorLog();
    void renderPerformanceCharts();

    struct MonitorState {
        bool visible = false;
        bool auto_refresh = true;
        int refresh_interval = 2;
        std::vector<std::string> error_messages;
        std::unordered_map<std::string, std::string> plugin_status;
        float cpu_usage = 0.0f;
        float memory_usage = 0.0f;
        int active_plugins = 0;
        int total_plugins = 0;
    };

    MonitorState m_state;
    PluginManager* m_plugin_manager;
    std::chrono::steady_clock::time_point m_last_update;
};

} // namespace ui
} // namespace plugin
} // namespace turbo_snail

#endif // TURBOSNAIL_PLUGIN_MANAGEMENT_UI_HPP