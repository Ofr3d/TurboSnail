#pragma once

#include "../calibration_system.hpp"
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <functional>

// Forward declarations for ImGui
struct ImFont;
struct ImGuiIO;

namespace turbo_snail::calibration::ui {

// GUI Theme styles
enum class GUITheme {
    LIGHT,           // Light theme
    DARK,            // Dark theme
    TURBOSNAIL,      // TurboSnail branded theme
    HIGH_CONTRAST,   // High contrast for accessibility
    CUSTOM           // User-defined theme
};

// GUI Layout modes
enum class GUILayout {
    SINGLE_PANEL,     // Single panel layout
    DUAL_PANEL,      // Two-panel layout
    WIZARD,          // Wizard-style layout
    TABBED,          // Tabbed interface
    CUSTOM           // Custom layout
};

// GUI Panel types
enum class GUIPanel {
    MAIN_CONTROL,    // Main control panel
    WIZARD_STEPS,    // Wizard step navigation
    PROGRESS,        // Progress and status
    RESULTS,         // Results display
    VISUALIZATION,   // Data visualization
    SETTINGS,        // Configuration settings
    HISTORY,         // Historical data
    RECOMMENDATIONS, // ML recommendations
    DIAGNOSTICS      // System diagnostics
};

// Calibration GUI interface
class ICalibrationGUI {
public:
    virtual ~ICalibrationGUI() = default;

    // Window management
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void render() = 0;
    virtual void handle_events() = 0;
    virtual bool should_close() const = 0;

    // Theme and layout
    virtual bool set_theme(GUITheme theme) = 0;
    virtual GUITheme get_theme() const = 0;
    virtual bool set_layout(GUILayout layout) = 0;
    virtual GUILayout get_layout() const = 0;

    // Panel visibility
    virtual bool show_panel(GUIPanel panel, bool show) = 0;
    virtual bool is_panel_visible(GUIPanel panel) const = 0;
    virtual bool toggle_panel(GUIPanel panel) = 0;

    // Content updates
    virtual void update_calibration_status(const std::string& calibration_id,
                                          CalibrationStatus status,
                                          int progress,
                                          const std::string& step_description) = 0;

    virtual void update_calibration_result(const CalibrationResult& result) = 0;
    virtual void add_log_message(const std::string& level, const std::string& message) = 0;
    virtual void show_error_dialog(const std::string& title, const std::string& message) = 0;

    // User interaction
    virtual void set_calibration_start_callback(
        std::function<void(const CalibrationParameters&)> callback) = 0;
    virtual void set_calibration_control_callback(
        std::function<void(const std::string&, const std::string&)> callback) = 0;
    virtual void set_wizard_navigation_callback(
        std::function<void(const std::string&, int)> callback) = 0;

    // Data visualization
    virtual void plot_calibration_data(const std::string& plot_id,
                                     const std::vector<double>& x_data,
                                     const std::vector<double>& y_data,
                                     const std::string& title,
                                     const std::string& x_label,
                                     const std::string& y_label) = 0;

    virtual void show_bed_leveling_visualization(const std::vector<std::vector<double>>& mesh_data) = 0;
    virtual void show_extruder_calibration_chart(const std::vector<ExtruderMeasurement>& measurements) = 0;

    // Settings management
    virtual void load_gui_settings() = 0;
    virtual void save_gui_settings() const = 0;
    virtual void reset_gui_settings() = 0;
};

// ImGui-based calibration GUI implementation
class ImGuiCalibrationGUI : public ICalibrationGUI {
public:
    ImGuiCalibrationGUI();
    virtual ~ImGuiCalibrationGUI() = default;

    // ICalibrationGUI interface implementation
    bool initialize() override;
    void shutdown() override;
    void render() override;
    void handle_events() override;
    bool should_close() const override;

    bool set_theme(GUITheme theme) override;
    GUITheme get_theme() const override;
    bool set_layout(GUILayout layout) override;
    GUILayout get_layout() const override;

    bool show_panel(GUIPanel panel, bool show) override;
    bool is_panel_visible(GUIPanel panel) const override;
    bool toggle_panel(GUIPanel panel) override;

    void update_calibration_status(const std::string& calibration_id,
                                  CalibrationStatus status,
                                  int progress,
                                  const std::string& step_description) override;

    void update_calibration_result(const CalibrationResult& result) override;
    void add_log_message(const std::string& level, const std::string& message) override;
    void show_error_dialog(const std::string& title, const std::string& message) override;

    void set_calibration_start_callback(
        std::function<void(const CalibrationParameters&)> callback) override;
    void set_calibration_control_callback(
        std::function<void(const std::string&, const std::string&)> callback) override;
    void set_wizard_navigation_callback(
        std::function<void(const std::string&, int)> callback) override;

    void plot_calibration_data(const std::string& plot_id,
                             const std::vector<double>& x_data,
                             const std::vector<double>& y_data,
                             const std::string& title,
                             const std::string& x_label,
                             const std::string& y_label) override;

    void show_bed_leveling_visualization(const std::vector<std::vector<double>>& mesh_data) override;
    void show_extruder_calibration_chart(const std::vector<ExtruderMeasurement>& measurements) override;

    void load_gui_settings() override;
    void save_gui_settings() const override;
    void reset_gui_settings() override;

    // ImGui-specific methods
    void set_io_pointers(ImGuiIO* io);
    void set_fonts(ImFont* default_font, ImFont* bold_font, ImFont* icon_font);

private:
    // GUI state
    bool initialized_;
    bool should_close_;
    GUITheme current_theme_;
    GUILayout current_layout_;
    ImGuiIO* io_;
    ImFont* default_font_;
    ImFont* bold_font_;
    ImFont* icon_font_;

    // Panel visibility
    std::map<GUIPanel, bool> panel_visibility_;

    // Calibration data
    std::string current_calibration_id_;
    CalibrationStatus current_status_;
    int current_progress_;
    std::string current_step_;
    CalibrationResult current_result_;

    // Log messages
    struct LogMessage {
        std::string timestamp;
        std::string level;
        std::string message;
    };
    std::vector<LogMessage> log_messages_;

    // Callbacks
    std::function<void(const CalibrationParameters&)> start_callback_;
    std::function<void(const std::string&, const std::string&)> control_callback_;
    std::function<void(const std::string&, int)> wizard_callback_;

    // Wizard state
    struct WizardState {
        bool active = false;
        int current_step = 0;
        int total_steps = 0;
        std::string wizard_name;
        std::map<std::string, std::string> step_data;
    } wizard_state_;

    // Settings
    struct GUISettings {
        int window_width = 1200;
        int window_height = 800;
        float font_scale = 1.0f;
        bool show_menubar = true;
        bool show_statusbar = true;
        bool auto_save_layout = true;
        std::string config_file_path = "calibration_gui_config.json";
    } gui_settings_;

    // Private rendering methods
    void render_menubar();
    void render_statusbar();
    void render_main_control_panel();
    void render_wizard_panel();
    void render_progress_panel();
    void render_results_panel();
    void render_visualization_panel();
    void render_settings_panel();
    void render_history_panel();
    void render_recommendations_panel();
    void render_diagnostics_panel();

    // Panel-specific rendering
    void render_calibration_type_selector();
    void render_parameter_editor();
    void render_start_button();
    void render_control_buttons();
    void render_wizard_navigation();
    void render_progress_bar();
    void render_quality_metrics();
    void render_recommendations_list();
    void render_history_table();
    void render_system_diagnostics();

    // Visualization helpers
    void render_bed_mesh_plot();
    void render_extruder_calibration_plot();
    void render_temperature_chart();
    void render_quality_gauge();

    // Dialog rendering
    void render_error_dialog();
    void render_settings_dialog();
    void render_about_dialog();

    // Theme management
    void apply_theme(GUITheme theme);
    void apply_color_scheme();
    void apply_font_settings();

    // Layout management
    void apply_layout(GUILayout layout);
    void calculate_panel_sizes();
    void save_layout_state();
    void load_layout_state();

    // Settings persistence
    bool save_settings_to_file() const;
    bool load_settings_from_file();
    json serialize_settings() const;
    void deserialize_settings(const json& j);

    // Utility methods
    ImVec2 get_content_region_available();
    void center_next_window();
    bool is_point_in_rect(const ImVec2& point, const ImVec2& rect_min, const ImVec2& rect_max);
    std::string format_timestamp(const std::chrono::system_clock::time_point& time);
    ImVec4 status_to_color(CalibrationStatus status);
    ImVec4 quality_to_color(CalibrationQuality quality);
};

// Web-based calibration GUI (for future implementation)
class WebCalibrationGUI : public ICalibrationGUI {
public:
    WebCalibrationGUI(int port = 8080);
    virtual ~WebCalibrationGUI() = default;

    // ICalibrationGUI interface implementation
    bool initialize() override;
    void shutdown() override;
    void render() override;
    void handle_events() override;
    bool should_close() const override;

    bool set_theme(GUITheme theme) override;
    GUITheme get_theme() const override;
    bool set_layout(GUILayout layout) override;
    GUILayout get_layout() const override;

    bool show_panel(GUIPanel panel, bool show) override;
    bool is_panel_visible(GUIPanel panel) const override;
    bool toggle_panel(GUIPanel panel) override;

    void update_calibration_status(const std::string& calibration_id,
                                  CalibrationStatus status,
                                  int progress,
                                  const std::string& step_description) override;

    void update_calibration_result(const CalibrationResult& result) override;
    void add_log_message(const std::string& level, const std::string& message) override;
    void show_error_dialog(const std::string& title, const std::string& message) override;

    void set_calibration_start_callback(
        std::function<void(const CalibrationParameters&)> callback) override;
    void set_calibration_control_callback(
        std::function<void(const std::string&, const std::string&)> callback) override;
    void set_wizard_navigation_callback(
        std::function<void(const std::string&, int)> callback) override;

    void plot_calibration_data(const std::string& plot_id,
                             const std::vector<double>& x_data,
                             const std::vector<double>& y_data,
                             const std::string& title,
                             const std::string& x_label,
                             const std::string& y_label) override;

    void show_bed_leveling_visualization(const std::vector<std::vector<double>>& mesh_data) override;
    void show_extruder_calibration_chart(const std::vector<ExtruderMeasurement>& measurements) override;

    void load_gui_settings() override;
    void save_gui_settings() const override;
    void reset_gui_settings() override;

    // Web-specific methods
    bool start_web_server();
    void stop_web_server();
    int get_server_port() const;
    std::string get_server_url() const;
    bool is_server_running() const;

private:
    int server_port_;
    bool server_running_;
    // Web server implementation would go here
};

// GUI Factory
class CalibrationGUIFactory {
public:
    static std::unique_ptr<ICalibrationGUI> create_gui(
        const std::string& gui_type = "imgui",
        const std::map<std::string, std::string>& config = {});

    static std::vector<std::string> get_available_gui_types();
    static std::map<std::string, std::string> get_default_config(const std::string& gui_type);
};

} // namespace turbo_snail::calibration::ui