#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>

#include "../../output/printer_connectivity.hpp"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

namespace turbo_snail::ui {

class PrinterConnectivityPanel {
public:
    PrinterConnectivityPanel();
    ~PrinterConnectivityPanel();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // Event handlers
    void on_printer_connected(const std::string& printer_id);
    void on_printer_disconnected(const std::string& printer_id);
    void on_print_job_status_changed(const std::string& job_id, turbo_snail::printer::PrintJobStatus status);

private:
    // UI state
    bool visible_ = false;
    bool show_discovery_ = false;
    bool show_add_printer_ = false;
    bool show_printer_details_ = false;

    // Data
    std::vector<turbo_snail::printer::PrinterInfo> discovered_printers_;
    std::vector<turbo_snail::printer::PrinterInfo> saved_printers_;
    std::map<std::string, turbo_snail::printer::PrintJob> print_jobs_;

    // Selected items
    std::string selected_printer_id_;
    std::string selected_job_id_;

    // Forms
    turbo_snail::printer::PrinterInfo new_printer_form_;

    // Discovery state
    bool discovering_ = false;
    float discovery_progress_ = 0.0f;

    // UI rendering methods
    void render_printer_list();
    void render_printer_details();
    void render_discovery_panel();
    void render_add_printer_dialog();
    void render_job_queue();
    void render_control_panel();

    // Helper methods
    void refresh_printer_list();
    void start_discovery();
    void stop_discovery();
    void add_printer();
    void remove_printer(const std::string& printer_id);
    void connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer(const std::string& printer_id);
    void test_printer_connection(const std::string& printer_id);

    // Job management
    void create_print_job();
    void start_print_job(const std::string& job_id);
    void pause_print_job(const std::string& job_id);
    void resume_print_job(const std::string& job_id);
    void cancel_print_job(const std::string& job_id);

    // Printer control
    void home_printer();
    void heat_bed();
    void heat_nozzle();
    void load_filament();
    void unload_filament();

    // UI helpers
    void render_status_indicator(turbo_snail::printer::PrinterConnectionStatus status);
    void render_job_status_indicator(turbo_snail::printer::PrintJobStatus status);
    const char* get_status_text(turbo_snail::printer::PrinterConnectionStatus status);
    const char* get_job_status_text(turbo_snail::printer::PrintJobStatus status);
    ImVec4 get_status_color(turbo_snail::printer::PrinterConnectionStatus status);
    ImVec4 get_job_status_color(turbo_snail::printer::PrintJobStatus status);

    // File dialog
    void show_file_dialog();
    std::string selected_gcode_file_;

    // Callback handlers
    void setup_callbacks();
    void cleanup_callbacks();

    // Threading
    void discovery_thread();
    std::thread discovery_thread_;
    std::atomic<bool> discovery_running_{false};

    // Timers
    double last_refresh_time_ = 0.0;
    double refresh_interval_ = 2.0; // seconds
};

} // namespace turbo_snail::ui