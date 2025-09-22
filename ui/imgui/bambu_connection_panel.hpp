#pragma once

#include "../../printer/bambu_printer.hpp"
#include <memory>
#include <string>
#include <vector>
#include "imgui.h"

namespace turbo_snail::gui {

// GUI panel for managing Bambu Lab printer connections
class BambuConnectionPanel {
public:
    BambuConnectionPanel();
    ~BambuConnectionPanel();

    // Render the connection panel
    void render();
    
    // Get current printer connection
    std::shared_ptr<printer::BambuPrinter> get_current_printer() { return current_printer_; }
    bool is_connected() const;

    // Connection management
    void connect_to_printer(const std::string& ip, const std::string& device_id, const std::string& access_code);
    void disconnect_current_printer();
    
    // Print job management
    bool send_print_job(const std::string& gcode_path, const std::string& project_name);

private:
    // Current printer connection
    std::shared_ptr<printer::BambuPrinter> current_printer_;
    
    // GUI state
    std::string connection_status_;
    bool show_connection_dialog_ = false;
    bool show_discovery_dialog_ = false;
    bool discovering_printers_ = false;
    
    // Connection form fields
    char ip_input_[64] = "192.168.1.100";
    char device_id_input_[32] = "";
    char access_code_input_[16] = "";
    char printer_name_input_[64] = "My Bambu Printer";
    
    // Discovered printers
    std::vector<printer::BambuPrinterInfo> discovered_printers_;
    std::vector<printer::BambuPrinterInfo> saved_printers_;
    int selected_saved_printer_ = -1;
    
    // Status and progress
    float connection_progress_ = 0.0f;
    std::string progress_message_;
    bool show_progress_ = false;
    
    // Internal methods
    void render_connection_status();
    void render_saved_printers();
    void render_connection_dialog();
    void render_discovery_dialog();
    void render_printer_controls();
    
    void start_printer_discovery();
    void stop_printer_discovery();
    void on_printer_discovered(const printer::BambuPrinterInfo& info);
    
    void load_saved_printers();
    void save_printer(const printer::BambuPrinterInfo& info);
    
    // Callbacks
    void on_connection_status_changed(printer::BambuConnectionStatus status, const std::string& message);
    void on_connection_progress(float progress, const std::string& message);
    
    // Helper methods
    const char* get_status_text(printer::BambuConnectionStatus status);
    ImVec4 get_status_color(printer::BambuConnectionStatus status);
    std::string format_printer_name(const printer::BambuPrinterInfo& info);
};

} // namespace turbo_snail::gui