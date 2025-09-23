/**
 * @file plugin_management_ui.cpp
 * @brief Implementation of the plugin management UI
 */

#include "plugin_management_ui.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <chrono>
#include <thread>

namespace turbo_snail {
namespace plugin {
namespace ui {

// PluginManagementUI implementation
PluginManagementUI::PluginManagementUI() {
    // Initialize default configuration
    m_global_config["auto_refresh"] = true;
    m_global_config["refresh_interval"] = 5;
    m_global_config["verify_signatures"] = true;
    m_global_config["check_compatibility"] = true;
    m_global_config["enable_sandboxing"] = true;
    m_global_config["log_level"] = "info";
}

bool PluginManagementUI::initialize(PluginManager* plugin_manager) {
    if (!plugin_manager) {
        return false;
    }

    m_plugin_manager = plugin_manager;

    // Set up logging callback
    m_plugin_manager->setLogCallback([this](const std::string& message) {
        if (m_log_callback) {
            m_log_callback("PluginManager", message);
        }
    });

    // Load configuration
    loadConfiguration();

    // Initialize UI state
    refreshPluginList();

    return true;
}

void PluginManagementUI::shutdown() {
    // Save configuration
    saveConfiguration();

    // Clean up resources
    m_plugin_manager = nullptr;
}

void PluginManagementUI::render() {
    if (!m_ui_state.visible || !m_plugin_manager) {
        return;
    }

    // Handle auto-refresh
    updateAutoRefresh();

    // Begin main window
    ImGui::SetNextWindowSize(m_ui_state.window_size, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(m_ui_state.window_position, ImGuiCond_FirstUseEver);

    std::string window_title = "Plugin Manager###PluginManager";
    if (ImGui::Begin(window_title.c_str(), &m_ui_state.visible, ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoCollapse)) {
        // Store window position and size
        m_ui_state.window_size = ImGui::GetWindowSize();
        m_ui_state.window_position = ImGui::GetWindowPos();

        // Render UI components
        renderMenuBar();
        renderToolbar();
        renderPluginList();
        renderPluginDetails();

        // Render dialogs
        renderDialogs();
    }

    ImGui::End();

    // Render floating windows
    if (m_dialog_states.show_load_dialog) {
        renderLoadPluginDialog();
    }
    if (m_dialog_states.show_settings_dialog) {
        renderPluginSettingsDialog();
    }
    if (m_dialog_states.show_security_warning) {
        renderSecurityWarningDialog();
    }
    if (m_dialog_states.show_about_dialog) {
        renderAboutDialog();
    }
}

void PluginManagementUI::renderMenuBar() {
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Load Plugin...", "Ctrl+L")) {
                m_dialog_states.show_load_dialog = true;
            }
            if (ImGui::MenuItem("Scan for Plugins")) {
                scanForPlugins();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Export Configuration...")) {
                exportPluginConfiguration();
            }
            if (ImGui::MenuItem("Import Configuration...")) {
                // Import configuration
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit")) {
                m_ui_state.visible = false;
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Refresh", "F5")) {
                refreshPluginList();
            }
            if (ImGui::MenuItem("Auto Refresh", "", m_ui_state.auto_refresh)) {
                m_ui_state.auto_refresh = !m_ui_state.auto_refresh;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Show Details", "", m_ui_state.show_details)) {
                m_ui_state.show_details = !m_ui_state.show_details;
            }
            if (ImGui::MenuItem("Show Configuration", "", m_ui_state.show_configuration)) {
                m_ui_state.show_configuration = !m_ui_state.show_configuration;
            }
            if (ImGui::MenuItem("Show Performance", "", m_ui_state.show_performance)) {
                m_ui_state.show_performance = !m_ui_state.show_performance;
            }
            if (ImGui::MenuItem("Show Security", "", m_ui_state.show_security)) {
                m_ui_state.show_security = !m_ui_state.show_security;
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Tools")) {
            if (ImGui::MenuItem("Plugin Browser")) {
                // Show plugin browser
            }
            if (ImGui::MenuItem("Plugin Installer")) {
                // Show plugin installer
            }
            if (ImGui::MenuItem("Status Monitor")) {
                // Show status monitor
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("Documentation")) {
                // Open documentation
            }
            if (ImGui::MenuItem("API Reference")) {
                // Open API reference
            }
            if (ImGui::MenuItem("About")) {
                m_dialog_states.show_about_dialog = true;
            }
            ImGui::EndMenu();
        }

        // Show plugin count in menu bar
        auto loaded_plugins = m_plugin_manager->getLoadedPlugins();
        ImGui::SameLine(ImGui::GetWindowWidth() - 150);
        ImGui::Text("Loaded: %zu plugins", loaded_plugins.size());

        ImGui::EndMenuBar();
    }
}

void PluginManagementUI::renderToolbar() {
    ImGui::BeginChild("Toolbar", ImVec2(0, 40), false, ImGuiWindowFlags_NoScrollbar);

    // Load plugin button
    if (ImGui::Button("Load Plugin")) {
        m_dialog_states.show_load_dialog = true;
    }
    ImGui::SameLine();

    // Refresh button
    if (ImGui::Button("Refresh")) {
        refreshPluginList();
    }
    ImGui::SameLine();

    // Auto-refresh checkbox
    ImGui::Checkbox("Auto Refresh", &m_ui_state.auto_refresh);
    ImGui::SameLine();

    // Filter input
    ImGui::Text("Filter:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    if (ImGui::InputText("##Filter", &m_list_state.search_filter)) {
        applyFilters();
    }
    ImGui::SameLine();

    // Sort method
    ImGui::Text("Sort by:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    if (ImGui::BeginCombo("##SortMethod", m_ui_state.sort_method.c_str())) {
        if (ImGui::Selectable("Name")) {
            m_ui_state.sort_method = "name";
            sortPluginList();
        }
        if (ImGui::Selectable("Status")) {
            m_ui_state.sort_method = "status";
            sortPluginList();
        }
        if (ImGui::Selectable("Type")) {
            m_ui_state.sort_method = "type";
            sortPluginList();
        }
        if (ImGui::Selectable("Date")) {
            m_ui_state.sort_method = "date";
            sortPluginList();
        }
        ImGui::EndCombo();
    }

    ImGui::EndChild();
}

void PluginManagementUI::renderPluginList() {
    ImGui::BeginChild("PluginList", ImVec2(300, 0), true);

    renderPluginListHeader();
    renderPluginListFilters();

    // Plugin list
    ImGui::BeginChild("PluginListItems", ImVec2(0, m_list_state.list_height), false);

    for (size_t i = 0; i < m_list_state.filtered_plugins.size(); ++i) {
        const std::string& plugin_name = m_list_state.filtered_plugins[i];

        // Get plugin metadata
        PluginMetadata metadata;
        try {
            metadata = m_plugin_manager->getPluginMetadata(plugin_name);
        } catch (...) {
            continue;
        }

        // Render plugin list item
        renderPluginListItem(plugin_name, metadata);
    }

    ImGui::EndChild();
    ImGui::EndChild();
    ImGui::SameLine();
}

void PluginManagementUI::renderPluginListItem(const std::string& plugin_name, const PluginMetadata& metadata) {
    ImGui::PushID(plugin_name.c_str());

    // Get plugin status
    bool is_loaded = m_plugin_manager->isPluginLoaded(plugin_name);
    bool is_enabled = is_loaded ? m_plugin_manager->isPluginEnabled(plugin_name) : false;
    IPlugin* plugin = m_plugin_manager->getPlugin(plugin_name);

    // Plugin selection
    bool is_selected = (m_list_state.selected_item == &plugin_name - &m_list_state.filtered_plugins[0]);

    if (ImGui::Selectable(plugin_name.c_str(), is_selected, ImGuiSelectableFlags_AllowDoubleClick)) {
        m_list_state.selected_item = &plugin_name - &m_list_state.filtered_plugins[0];
        m_ui_state.selected_plugin = plugin_name;

        if (ImGui::IsMouseDoubleClicked(0)) {
            m_ui_state.show_details = true;
        }
    }

    // Context menu
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Load")) {
            // Load plugin logic
        }
        if (ImGui::MenuItem("Unload", nullptr, false, is_loaded)) {
            unloadSelectedPlugin();
        }
        if (ImGui::MenuItem("Enable", nullptr, false, is_loaded && !is_enabled)) {
            enableSelectedPlugin();
        }
        if (ImGui::MenuItem("Disable", nullptr, false, is_loaded && is_enabled)) {
            disableSelectedPlugin();
        }
        if (ImGui::MenuItem("Configure", nullptr, false, is_loaded)) {
            configureSelectedPlugin();
        }
        if (ImGui::MenuItem("Details")) {
            m_ui_state.show_details = true;
        }
        ImGui::EndPopup();
    }

    // Status indicator
    ImGui::SameLine(ImGui::GetWindowWidth() - 100);
    if (is_loaded) {
        renderStatusIndicator(is_enabled ? "Enabled" : "Loaded", is_enabled ? m_color_enabled : m_color_info);
    } else {
        renderStatusIndicator("Not Loaded", m_color_disabled);
    }

    // Plugin type badge
    ImGui::SameLine(ImGui::GetWindowWidth() - 60);
    if (!metadata.capabilities.empty()) {
        renderBadge(metadata.capabilities.begin()->first, m_color_info);
    }

    ImGui::PopID();
}

void PluginManagementUI::renderPluginListHeader() {
    ImGui::Text("Loaded Plugins (%zu)", m_list_state.filtered_plugins.size());
    ImGui::Separator();
}

void PluginManagementUI::renderPluginListFilters() {
    ImGui::Text("Filters:");
    ImGui::SameLine();

    if (ImGui::Checkbox("Enabled Only", &m_list_state.show_enabled_only)) {
        applyFilters();
    }
    ImGui::SameLine();

    if (ImGui::Checkbox("Loaded Only", &m_list_state.show_loaded_only)) {
        applyFilters();
    }
    ImGui::SameLine();

    if (ImGui::Checkbox("Disabled Only", &m_list_state.show_disabled_only)) {
        applyFilters();
    }

    ImGui::Separator();
}

void PluginManagementUI::renderPluginDetails() {
    if (!m_ui_state.show_details || m_ui_state.selected_plugin.empty()) {
        return;
    }

    ImGui::BeginChild("PluginDetails", ImVec2(0, 0), true);

    try {
        // Get plugin information
        PluginMetadata metadata = m_plugin_manager->getPluginMetadata(m_ui_state.selected_plugin);
        IPlugin* plugin = m_plugin_manager->getPlugin(m_ui_state.selected_plugin);

        // Plugin name and status
        ImGui::Text("%s", m_ui_state.selected_plugin.c_str());
        ImGui::SameLine();
        renderStatusIndicator(m_plugin_manager->isPluginEnabled(m_ui_state.selected_plugin) ? "Enabled" : "Disabled",
                            m_plugin_manager->isPluginEnabled(m_ui_state.selected_plugin) ? m_color_enabled : m_color_disabled);

        ImGui::Separator();

        // Tabs for different sections
        if (ImGui::BeginTabBar("PluginDetailsTabs")) {
            if (ImGui::BeginTabItem("Information")) {
                renderPluginMetadata(metadata);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Configuration")) {
                renderPluginConfiguration(plugin);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Capabilities")) {
                renderPluginCapabilities(plugin ? plugin->getCapabilities() : std::vector<std::string>());
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Performance")) {
                renderPerformancePanel();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Security")) {
                renderSecurityPanel();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        // Action buttons
        ImGui::Separator();
        if (ImGui::Button("Enable")) {
            enableSelectedPlugin();
        }
        ImGui::SameLine();
        if (ImGui::Button("Disable")) {
            disableSelectedPlugin();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reload")) {
            reloadSelectedPlugin();
        }
        ImGui::SameLine();
        if (ImGui::Button("Unload")) {
            unloadSelectedPlugin();
        }
        ImGui::SameLine();
        if (ImGui::Button("Configure")) {
            configureSelectedPlugin();
        }

    } catch (const std::exception& e) {
        ImGui::TextColored(m_color_error, "Error loading plugin details: %s", e.what());
    }

    ImGui::EndChild();
}

void PluginManagementUI::renderPluginMetadata(const PluginMetadata& metadata) {
    if (ImGui::CollapsingHeader("Basic Information", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Name: %s", metadata.name.c_str());
        ImGui::Text("Description: %s", metadata.description.c_str());
        ImGui::Text("Author: %s", metadata.author.c_str());
        ImGui::Text("Version: %s", metadata.version.c_str());
        ImGui::Text("Minimum TurboSnail Version: %s", metadata.minimum_turbosnail_version.c_str());
    }

    if (ImGui::CollapsingHeader("Dependencies")) {
        if (metadata.dependencies.empty()) {
            ImGui::Text("No dependencies");
        } else {
            for (const auto& dep : metadata.dependencies) {
                ImGui::BulletText("%s", dep.c_str());
            }
        }
    }

    if (ImGui::CollapsingHeader("File Extensions")) {
        if (metadata.supported_file_extensions.empty()) {
            ImGui::Text("No supported file extensions");
        } else {
            for (const auto& ext : metadata.supported_file_extensions) {
                ImGui::BulletText(".%s", ext.c_str());
            }
        }
    }

    if (ImGui::CollapsingHeader("Requirements")) {
        ImGui::Text("Requires GPU: %s", metadata.requires_gpu ? "Yes" : "No");
        ImGui::Text("Requires Network: %s", metadata.requires_network ? "Yes" : "No");
        ImGui::Text("Requires Admin: %s", metadata.requires_admin ? "Yes" : "No");
    }
}

void PluginManagementUI::renderPluginConfiguration(IPlugin* plugin) {
    if (!plugin) {
        ImGui::Text("Plugin not loaded");
        return;
    }

    if (ImGui::CollapsingHeader("Configuration", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Get current configuration
        auto config = plugin->getConfiguration();

        // Render configuration fields
        for (auto& [key, value] : config) {
            ImGui::Text("%s", key.c_str());
            ImGui::SameLine();
            ImGui::Text(": %s", sdk::ConfigHelper::toString(value).c_str());
        }

        if (config.empty()) {
            ImGui::Text("No configuration options available");
        }
    }

    if (ImGui::Button("Save Configuration")) {
        m_plugin_manager->savePluginConfiguration(m_ui_state.selected_plugin);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset to Defaults")) {
        // Reset configuration
    }
}

void PluginManagementUI::renderPluginCapabilities(const std::vector<std::string>& capabilities) {
    if (ImGui::CollapsingHeader("Capabilities", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (capabilities.empty()) {
            ImGui::Text("No special capabilities");
        } else {
            for (const auto& capability : capabilities) {
                ImGui::BulletText("%s", capability.c_str());
            }
        }
    }
}

void PluginManagementUI::renderPerformancePanel() {
    if (ImGui::CollapsingHeader("Performance Metrics", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Plugin performance metrics would be displayed here");
        ImGui::Text("CPU Usage: --");
        ImGui::Text("Memory Usage: --");
        ImGui::Text("Load Time: --");
        ImGui::Text("Last Activity: --");
    }
}

void PluginManagementUI::renderSecurityPanel() {
    if (ImGui::CollapsingHeader("Security Information", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Security status would be displayed here");
        ImGui::Text("Signature Status: --");
        ImGui::Text("Sandbox Status: --");
        ImGui::Text("Permissions: --");
        ImGui::Text("Security Warnings: --");
    }
}

void PluginManagementUI::renderDialogs() {
    // Confirmation dialog
    if (m_dialog_states.show_confirmation_dialog) {
        ImGui::OpenPopup("Confirmation");
        if (ImGui::BeginPopupModal("Confirmation", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("%s", m_dialog_states.confirmation_message.c_str());
            ImGui::Separator();

            if (ImGui::Button("Yes")) {
                if (m_dialog_states.confirmation_callback) {
                    m_dialog_states.confirmation_callback();
                }
                m_dialog_states.show_confirmation_dialog = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("No")) {
                m_dialog_states.show_confirmation_dialog = false;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }
}

void PluginManagementUI::renderLoadPluginDialog() {
    ImGui::SetNextWindowSize(ImVec2(400, 200), ImGuiCond_Appearing);
    if (ImGui::Begin("Load Plugin", &m_dialog_states.show_load_dialog, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Select a plugin file to load:");
        ImGui::Spacing();

        static char plugin_path[256] = "";
        ImGui::InputText("Plugin Path", plugin_path, sizeof(plugin_path));
        ImGui::SameLine();
        if (ImGui::Button("Browse...")) {
            // Open file dialog
            OPENFILENAMEA ofn;
            char szFile[260] = {0};

            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "Plugin Files (*.dll)\0*.dll\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileNameA(&ofn) == TRUE) {
                strncpy_s(plugin_path, szFile, sizeof(plugin_path));
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

        if (ImGui::Button("Load")) {
            if (strlen(plugin_path) > 0) {
                if (m_plugin_manager->loadPlugin(plugin_path)) {
                    m_dialog_states.show_load_dialog = false;
                    refreshPluginList();
                    if (m_plugin_loaded_callback) {
                        m_plugin_loaded_callback(plugin_path);
                    }
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            m_dialog_states.show_load_dialog = false;
        }

        ImGui::End();
    }
}

void PluginManagementUI::renderPluginSettingsDialog() {
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_Appearing);
    if (ImGui::Begin("Plugin Settings", &m_dialog_states.show_settings_dialog, ImGuiWindowFlags_NoCollapse)) {
        if (ImGui::BeginTabBar("SettingsTabs")) {
            if (ImGui::BeginTabItem("General")) {
                renderGlobalSettings();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Security")) {
                renderSecuritySettings();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Advanced")) {
                renderAdvancedSettings();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}

void PluginManagementUI::renderSecurityWarningDialog() {
    ImGui::SetNextWindowSize(ImVec2(400, 200), ImGuiCond_Appearing);
    if (ImGui::Begin("Security Warning", &m_dialog_states.show_security_warning, ImGuiWindowFlags_NoCollapse)) {
        ImGui::TextColored(m_color_warning, "Security Warning");
        ImGui::Separator();
        ImGui::Text("This plugin requires elevated permissions and may pose security risks.");
        ImGui::Text("Are you sure you want to continue?");
        ImGui::Spacing();

        if (ImGui::Button("Continue")) {
            m_dialog_states.show_security_warning = false;
            // Continue with plugin loading
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            m_dialog_states.show_security_warning = false;
        }

        ImGui::End();
    }
}

void PluginManagementUI::renderAboutDialog() {
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_Appearing);
    if (ImGui::Begin("About Plugin Manager", &m_dialog_states.show_about_dialog, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("TurboSnail Plugin Manager");
        ImGui::Text("Version 1.0.0");
        ImGui::Separator();
        ImGui::Text("A comprehensive plugin management system for TurboSnail.");
        ImGui::Text("Features:");
        ImGui::BulletText("Plugin loading and unloading");
        ImGui::BulletText("Configuration management");
        ImGui::BulletText("Security and sandboxing");
        ImGui::BulletText("Performance monitoring");
        ImGui::BulletText("Plugin browser and installer");
        ImGui::Separator();
        ImGui::Text("© 2023 TurboSnail Development Team");

        if (ImGui::Button("Close")) {
            m_dialog_states.show_about_dialog = false;
        }

        ImGui::End();
    }
}

void PluginManagementUI::renderGlobalSettings() {
    ImGui::Text("Global Plugin Settings");
    ImGui::Separator();

    bool auto_refresh = m_ui_state.auto_refresh;
    if (ImGui::Checkbox("Auto Refresh", &auto_refresh)) {
        m_ui_state.auto_refresh = auto_refresh;
    }

    int refresh_interval = m_ui_state.refresh_interval;
    if (ImGui::InputInt("Refresh Interval (seconds)", &refresh_interval)) {
        m_ui_state.refresh_interval = std::max(1, std::min(3600, refresh_interval));
    }

    bool verify_signatures = std::any_cast<bool>(m_global_config["verify_signatures"]);
    if (ImGui::Checkbox("Verify Plugin Signatures", &verify_signatures)) {
        m_global_config["verify_signatures"] = verify_signatures;
    }

    bool check_compatibility = std::any_cast<bool>(m_global_config["check_compatibility"]);
    if (ImGui::Checkbox("Check Compatibility", &check_compatibility)) {
        m_global_config["check_compatibility"] = check_compatibility;
    }

    bool enable_sandboxing = std::any_cast<bool>(m_global_config["enable_sandboxing"]);
    if (ImGui::Checkbox("Enable Sandboxing", &enable_sandboxing)) {
        m_global_config["enable_sandboxing"] = enable_sandboxing;
    }

    if (ImGui::Button("Save Settings")) {
        saveGlobalConfiguration();
    }
}

void PluginManagementUI::renderSecuritySettings() {
    ImGui::Text("Security Settings");
    ImGui::Separator();

    ImGui::Text("Plugin security settings would be configured here.");
    ImGui::Text("Signature verification, sandboxing options, etc.");
}

void PluginManagementUI::renderAdvancedSettings() {
    ImGui::Text("Advanced Settings");
    ImGui::Separator();

    ImGui::Text("Advanced plugin settings would be configured here.");
    ImGui::Text("Debug options, logging levels, etc.");
}

void PluginManagementUI::renderStatusIndicator(const std::string& status, const ImVec4& color) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::Text("%s", status.c_str());
    ImGui::PopStyleColor();
}

void PluginManagementUI::renderProgressBar(float progress, const std::string& label) {
    ImGui::Text("%s", label.c_str());
    ImGui::SameLine();
    ImGui::ProgressBar(progress, ImVec2(-1, 0));
}

void PluginManagementUI::renderBadge(const std::string& text, const ImVec4& color) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::Text("[%s]", text.c_str());
    ImGui::PopStyleColor();
}

void PluginManagementUI::renderIcon(const std::string& icon_name, const ImVec4& color) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::Text("%s", icon_name.c_str());
    ImGui::PopStyleColor();
}

void PluginManagementUI::renderHelpText(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::TextWrapped("%s", text.c_str());
    ImGui::PopStyleColor();
}

// Plugin operations
void PluginManagementUI::loadPluginFromFile() {
    m_dialog_states.show_load_dialog = true;
}

void PluginManagementUI::unloadSelectedPlugin() {
    if (!m_ui_state.selected_plugin.empty()) {
        m_dialog_states.confirmation_message = "Are you sure you want to unload the plugin '" + m_ui_state.selected_plugin + "'?";
        m_dialog_states.confirmation_callback = [this]() {
            if (m_plugin_manager->unloadPlugin(m_ui_state.selected_plugin)) {
                refreshPluginList();
                if (m_plugin_unloaded_callback) {
                    m_plugin_unloaded_callback(m_ui_state.selected_plugin);
                }
            }
        };
        m_dialog_states.show_confirmation_dialog = true;
    }
}

void PluginManagementUI::reloadSelectedPlugin() {
    if (!m_ui_state.selected_plugin.empty()) {
        m_dialog_states.confirmation_message = "Are you sure you want to reload the plugin '" + m_ui_state.selected_plugin + "'?";
        m_dialog_states.confirmation_callback = [this]() {
            if (m_plugin_manager->reloadPlugin(m_ui_state.selected_plugin)) {
                refreshPluginList();
            }
        };
        m_dialog_states.show_confirmation_dialog = true;
    }
}

void PluginManagementUI::enableSelectedPlugin() {
    if (!m_ui_state.selected_plugin.empty()) {
        m_plugin_manager->enablePlugin(m_ui_state.selected_plugin);
        refreshPluginList();
    }
}

void PluginManagementUI::disableSelectedPlugin() {
    if (!m_ui_state.selected_plugin.empty()) {
        m_plugin_manager->disablePlugin(m_ui_state.selected_plugin);
        refreshPluginList();
    }
}

void PluginManagementUI::configureSelectedPlugin() {
    if (!m_ui_state.selected_plugin.empty()) {
        m_dialog_states.show_settings_dialog = true;
    }
}

void PluginManagementUI::showPluginDetails(const std::string& plugin_name) {
    m_ui_state.selected_plugin = plugin_name;
    m_ui_state.show_details = true;
}

void PluginManagementUI::exportPluginConfiguration() {
    // Export configuration logic
}

// Plugin management
void PluginManagementUI::scanForPlugins() {
    // Scan for plugins logic
    refreshPluginList();
}

// UI state management
void PluginManagementUI::setVisible(bool visible) {
    m_ui_state.visible = visible;
}

bool PluginManagementUI::isVisible() const {
    return m_ui_state.visible;
}

void PluginManagementUI::selectPlugin(const std::string& plugin_name) {
    m_ui_state.selected_plugin = plugin_name;
}

std::string PluginManagementUI::getSelectedPlugin() const {
    return m_ui_state.selected_plugin;
}

void PluginManagementUI::clearSelection() {
    m_ui_state.selected_plugin.clear();
    m_list_state.selected_item = -1;
}

void PluginManagementUI::setFilter(const std::string& filter) {
    m_ui_state.filter = filter;
    applyFilters();
}

std::string PluginManagementUI::getFilter() const {
    return m_ui_state.filter;
}

void PluginManagementUI::setSortMethod(const std::string& method) {
    m_ui_state.sort_method = method;
    sortPluginList();
}

std::string PluginManagementUI::getSortMethod() const {
    return m_ui_state.sort_method;
}

void PluginManagementUI::setAutoRefresh(bool enabled) {
    m_ui_state.auto_refresh = enabled;
}

bool PluginManagementUI::getAutoRefresh() const {
    return m_ui_state.auto_refresh;
}

void PluginManagementUI::setRefreshInterval(int interval_seconds) {
    m_ui_state.refresh_interval = std::max(1, interval_seconds);
}

int PluginManagementUI::getRefreshInterval() const {
    return m_ui_state.refresh_interval;
}

void PluginManagementUI::onResize(int width, int height) {
    // Handle window resize
}

bool PluginManagementUI::handleEvent(const std::string& event_type, const std::any& event_data) {
    // Handle UI events
    return false;
}

// Auto-refresh management
void PluginManagementUI::updateAutoRefresh() {
    if (m_ui_state.auto_refresh && shouldRefresh()) {
        refreshPluginList();
        m_last_refresh = std::chrono::steady_clock::now();
    }
}

bool PluginManagementUI::shouldRefresh() const {
    if (!m_ui_state.auto_refresh) return false;

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - m_last_refresh);
    return elapsed.count() >= m_ui_state.refresh_interval;
}

void PluginManagementUI::refreshPluginList() {
    if (!m_plugin_manager) return;

    m_list_state.filtered_plugins = m_plugin_manager->getLoadedPlugins();
    applyFilters();
    sortPluginList();
}

// Filter and sort
void PluginManagementUI::applyFilters() {
    if (!m_plugin_manager) return;

    auto all_plugins = m_plugin_manager->getLoadedPlugins();
    m_list_state.filtered_plugins.clear();

    for (const auto& plugin_name : all_plugins) {
        try {
            auto metadata = m_plugin_manager->getPluginMetadata(plugin_name);

            if (matchesFilter(plugin_name, metadata)) {
                m_list_state.filtered_plugins.push_back(plugin_name);
            }
        } catch (...) {
            continue;
        }
    }

    sortPluginList();
}

void PluginManagementUI::sortPluginList() {
    if (m_ui_state.sort_method == "name") {
        std::sort(m_list_state.filtered_plugins.begin(), m_list_state.filtered_plugins.end());
    } else if (m_ui_state.sort_method == "status") {
        std::sort(m_list_state.filtered_plugins.begin(), m_list_state.filtered_plugins.end(),
            [this](const std::string& a, const std::string& b) {
                bool a_enabled = m_plugin_manager->isPluginEnabled(a);
                bool b_enabled = m_plugin_manager->isPluginEnabled(b);
                return a_enabled > b_enabled;
            });
    }
}

bool PluginManagementUI::matchesFilter(const std::string& plugin_name, const PluginMetadata& metadata) const {
    // Apply search filter
    if (!m_list_state.search_filter.empty()) {
        std::string search_lower = sdk::StringHelper::toLower(m_list_state.search_filter);
        std::string name_lower = sdk::StringHelper::toLower(plugin_name);
        std::string desc_lower = sdk::StringHelper::toLower(metadata.description);

        if (name_lower.find(search_lower) == std::string::npos &&
            desc_lower.find(search_lower) == std::string::npos) {
            return false;
        }
    }

    // Apply status filters
    if (m_list_state.show_enabled_only && !m_plugin_manager->isPluginEnabled(plugin_name)) {
        return false;
    }
    if (m_list_state.show_loaded_only && !m_plugin_manager->isPluginLoaded(plugin_name)) {
        return false;
    }
    if (m_list_state.show_disabled_only && m_plugin_manager->isPluginEnabled(plugin_name)) {
        return false;
    }

    return true;
}

// Configuration persistence
bool PluginManagementUI::loadConfiguration() {
    // Load configuration from file
    return true;
}

bool PluginManagementUI::saveConfiguration() {
    // Save configuration to file
    return true;
}

void PluginManagementUI::saveGlobalConfiguration() {
    // Save global settings
}

void PluginManagementUI::resetConfiguration() {
    // Reset to defaults
}

// UI utilities
std::string PluginManagementUI::formatFileSize(size_t size) const {
    if (size < 1024) return std::to_string(size) + " B";
    if (size < 1024 * 1024) return std::to_string(size / 1024) + " KB";
    if (size < 1024 * 1024 * 1024) return std::to_string(size / (1024 * 1024)) + " MB";
    return std::to_string(size / (1024 * 1024 * 1024)) + " GB";
}

std::string PluginManagementUI::formatDuration(double milliseconds) const {
    if (milliseconds < 1000) return std::to_string(static_cast<int>(milliseconds)) + " ms";
    if (milliseconds < 60000) return std::to_string(static_cast<int>(milliseconds / 1000)) + " s";
    return std::to_string(static_cast<int>(milliseconds / 60000)) + " min";
}

ImVec4 PluginManagementUI::getStatusColor(const std::string& status) const {
    if (status == "Enabled") return m_color_enabled;
    if (status == "Disabled") return m_color_disabled;
    if (status == "Error") return m_color_error;
    if (status == "Warning") return m_color_warning;
    return m_color_info;
}

std::string PluginManagementUI::getPluginIcon(const std::string& plugin_type) const {
    if (plugin_type == "file_format") return "📄";
    if (plugin_type == "tool") return "🔧";
    if (plugin_type == "settings") return "⚙️";
    if (plugin_type == "ui") return "🖥️";
    if (plugin_type == "printer") return "🖨️";
    return "📦";
}

bool PluginManagementUI::isPluginCompatible(const PluginMetadata& metadata) const {
    // Check plugin compatibility
    return true;
}

std::vector<std::string> PluginManagementUI::getPluginIssues(const std::string& plugin_name) const {
    // Get plugin issues and warnings
    return {};
}

// Callback setters
void PluginManagementUI::setOnPluginLoadedCallback(std::function<void(const std::string&)> callback) {
    m_plugin_loaded_callback = callback;
}

void PluginManagementUI::setOnPluginUnloadedCallback(std::function<void(const std::string&)> callback) {
    m_plugin_unloaded_callback = callback;
}

// PluginBrowser implementation
PluginBrowser::PluginBrowser(PluginManager* plugin_manager) : m_plugin_manager(plugin_manager) {}

void PluginBrowser::render() {
    // Plugin browser rendering logic
}

void PluginBrowser::setVisible(bool visible) {
    m_state.visible = visible;
}

bool PluginBrowser::isVisible() const {
    return m_state.visible;
}

void PluginBrowser::setOnPluginSelectedCallback(std::function<void(const std::string&)> callback) {
    m_selected_callback = callback;
}

void PluginBrowser::setOnPluginInstalledCallback(std::function<void(const std::string&)> callback) {
    m_installed_callback = callback;
}

// PluginInstaller implementation
PluginInstaller::PluginInstaller(PluginManager* plugin_manager) : m_plugin_manager(plugin_manager) {}

void PluginInstaller::render() {
    // Plugin installer rendering logic
}

void PluginInstaller::installFromFile(const std::string& filename) {
    // Install plugin from file
}

void PluginInstaller::installFromURL(const std::string& url) {
    // Install plugin from URL
}

void PluginInstaller::setVisible(bool visible) {
    m_state.visible = visible;
}

bool PluginInstaller::isVisible() const {
    return m_state.visible;
}

void PluginInstaller::setOnInstallCompleteCallback(std::function<void(const std::string&, bool)> callback) {
    m_complete_callback = callback;
}

// PluginConfigEditor implementation
PluginConfigEditor::PluginConfigEditor(PluginManager* plugin_manager) : m_plugin_manager(plugin_manager) {}

void PluginConfigEditor::render(const std::string& plugin_name) {
    // Plugin config editor rendering logic
}

void PluginConfigEditor::setVisible(bool visible) {
    m_state.visible = visible;
}

bool PluginConfigEditor::isVisible() const {
    return m_state.visible;
}

void PluginConfigEditor::setOnConfigChangedCallback(std::function<void(const std::string&, const std::unordered_map<std::string, std::any>&)> callback) {
    m_changed_callback = callback;
}

// PluginStatusMonitor implementation
PluginStatusMonitor::PluginStatusMonitor(PluginManager* plugin_manager) : m_plugin_manager(plugin_manager) {}

void PluginStatusMonitor::render() {
    // Plugin status monitor rendering logic
}

void PluginStatusMonitor::setVisible(bool visible) {
    m_state.visible = visible;
}

bool PluginStatusMonitor::isVisible() const {
    return m_state.visible;
}

void PluginStatusMonitor::setAutoRefresh(bool enabled) {
    m_state.auto_refresh = enabled;
}

void PluginStatusMonitor::setRefreshInterval(int seconds) {
    m_state.refresh_interval = seconds;
}

} // namespace ui
} // namespace plugin
} // namespace turbo_snail