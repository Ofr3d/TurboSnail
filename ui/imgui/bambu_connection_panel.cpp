#include "bambu_connection_panel.hpp"
#include "../../utils/logging.hpp"

#include "imgui.h"
#include <algorithm>
#include <sstream>
#include <ctime>

namespace turbo_snail::gui {

BambuConnectionPanel::BambuConnectionPanel() 
    : connection_status_("Disconnected")
{
    turbo_snail::utils::Logger::instance().debug("BambuConnectionPanel created");
    load_saved_printers();
}

BambuConnectionPanel::~BambuConnectionPanel() {
    if (current_printer_) {
        current_printer_->disconnect();
    }
    turbo_snail::utils::Logger::instance().debug("BambuConnectionPanel destroyed");
}

void BambuConnectionPanel::render() {
    if (ImGui::CollapsingHeader("Bambu Lab Printer", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_connection_status();
        ImGui::Separator();
        render_saved_printers();
        ImGui::Separator();
        render_printer_controls();
    }
    
    // Modal dialogs
    if (show_connection_dialog_) {
        render_connection_dialog();
    }
    
    if (show_discovery_dialog_) {
        render_discovery_dialog();
    }
}

void BambuConnectionPanel::render_connection_status() {
    // Current connection status
    ImVec4 status_color = get_status_color(current_printer_ ? current_printer_->get_status() : printer::BambuConnectionStatus::DISCONNECTED);
    
    ImGui::TextColored(status_color, "Status:");
    ImGui::SameLine();
    ImGui::Text("%s", connection_status_.c_str());
    
    if (current_printer_ && is_connected()) {
        printer::BambuPrinterInfo info;
        if (current_printer_->get_printer_info(info)) {
            ImGui::Text("Device: %s (%s)", info.name.c_str(), info.model.c_str());
            ImGui::Text("IP: %s", info.ip_address.c_str());
            ImGui::Text("Firmware: %s", info.firmware_version.c_str());
        }
    }
    
    // Connection/disconnection buttons
    if (!is_connected()) {
        if (ImGui::Button("Connect")) {
            show_connection_dialog_ = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Discover")) {
            show_discovery_dialog_ = true;
        }
    } else {
        if (ImGui::Button("Disconnect")) {
            disconnect_current_printer();
        }
    }
    
    // Progress bar if connecting
    if (show_progress_) {
        ImGui::Text("%s", progress_message_.c_str());
        ImGui::ProgressBar(connection_progress_, ImVec2(0.0f, 0.0f));
    }
}

void BambuConnectionPanel::render_saved_printers() {
    ImGui::Text("Saved Printers:");
    
    if (saved_printers_.empty()) {
        ImGui::TextDisabled("No saved printers");
        return;
    }
    
    for (size_t i = 0; i < saved_printers_.size(); i++) {
        const auto& printer = saved_printers_[i];
        
        ImGui::PushID(static_cast<int>(i));
        
        std::string label = format_printer_name(printer);
        bool selected = (selected_saved_printer_ == static_cast<int>(i));
        
        if (ImGui::Selectable(label.c_str(), selected)) {
            selected_saved_printer_ = static_cast<int>(i);
        }
        
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("IP: %s", printer.ip_address.c_str());
            ImGui::Text("Device ID: %s", printer.device_id.c_str());
            ImGui::Text("Model: %s", printer.model.c_str());
            ImGui::EndTooltip();
        }
        
        ImGui::PopID();
    }
    
    // Quick connect button for selected printer
    if (selected_saved_printer_ >= 0 && selected_saved_printer_ < static_cast<int>(saved_printers_.size()) && !is_connected()) {
        if (ImGui::Button("Quick Connect")) {
            const auto& printer = saved_printers_[selected_saved_printer_];
            connect_to_printer(printer.ip_address, printer.device_id, printer.access_code);
        }
    }
}

void BambuConnectionPanel::render_connection_dialog() {
    ImGui::OpenPopup("Connect to Bambu Printer");
    
    if (ImGui::BeginPopupModal("Connect to Bambu Printer", &show_connection_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter printer connection details:");
        ImGui::Separator();
        
        ImGui::InputText("Printer Name", printer_name_input_, sizeof(printer_name_input_));
        ImGui::InputText("IP Address", ip_input_, sizeof(ip_input_));
        ImGui::InputText("Device ID (Serial)", device_id_input_, sizeof(device_id_input_));
        ImGui::InputText("Access Code", access_code_input_, sizeof(access_code_input_), ImGuiInputTextFlags_Password);
        
        ImGui::Separator();
        ImGui::Text("📋 Instructions to connect to your Bambu P1S:");
        ImGui::Separator();
        ImGui::BulletText("1. On your printer display: Settings → WLAN → LAN Only Mode");
        ImGui::BulletText("2. Enable LAN Only Mode to see Access Code");
        ImGui::BulletText("3. Find your printer's IP address on your router/network");
        ImGui::BulletText("4. Device ID = Serial number on printer label");
        ImGui::Spacing();
        ImGui::Text("💡 Tip: Access Code changes when you toggle LAN Mode");
        
        ImGui::Separator();
        
        if (ImGui::Button("Connect")) {
            if (strlen(ip_input_) > 0 && strlen(device_id_input_) > 0 && strlen(access_code_input_) > 0) {
                connect_to_printer(ip_input_, device_id_input_, access_code_input_);
                show_connection_dialog_ = false;
            }
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            show_connection_dialog_ = false;
        }
        
        ImGui::EndPopup();
    }
}

void BambuConnectionPanel::render_discovery_dialog() {
    ImGui::OpenPopup("Discover Bambu Printers");
    
    if (ImGui::BeginPopupModal("Discover Bambu Printers", &show_discovery_dialog_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Scanning local network for Bambu Lab printers...");
        
        if (!discovering_printers_) {
            if (ImGui::Button("Start Discovery")) {
                start_printer_discovery();
            }
        } else {
            ImGui::Text("Scanning...");
            if (ImGui::Button("Stop Discovery")) {
                stop_printer_discovery();
            }
        }
        
        ImGui::Separator();
        
        if (!discovered_printers_.empty()) {
            ImGui::Text("Discovered Printers:");
            for (size_t i = 0; i < discovered_printers_.size(); i++) {
                const auto& printer = discovered_printers_[i];
                
                ImGui::PushID(static_cast<int>(i));
                
                std::string label = format_printer_name(printer);
                if (ImGui::Selectable(label.c_str())) {
                    // Fill connection dialog with discovered printer info
                    strncpy_s(ip_input_, printer.ip_address.c_str(), sizeof(ip_input_) - 1);
                    strncpy_s(device_id_input_, printer.device_id.c_str(), sizeof(device_id_input_) - 1);
                    strncpy_s(printer_name_input_, printer.name.c_str(), sizeof(printer_name_input_) - 1);
                    
                    show_discovery_dialog_ = false;
                    show_connection_dialog_ = true;
                }
                
                ImGui::PopID();
            }
        } else if (!discovering_printers_) {
            ImGui::TextDisabled("No printers discovered yet");
        }
        
        ImGui::Separator();
        
        if (ImGui::Button("Close")) {
            stop_printer_discovery();
            show_discovery_dialog_ = false;
        }
        
        ImGui::EndPopup();
    }
}

void BambuConnectionPanel::render_printer_controls() {
    if (!is_connected()) {
        ImGui::TextDisabled("Connect to a printer to access controls");
        return;
    }
    
    ImGui::Text("Printer Controls:");
    
    // Basic controls
    if (ImGui::Button("Home All Axes")) {
        if (current_printer_) {
            current_printer_->home_printer();
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Load Filament")) {
        if (current_printer_) {
            current_printer_->load_filament();
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Unload Filament")) {
        if (current_printer_) {
            current_printer_->unload_filament();
        }
    }
    
    // Calibration controls
    if (ImGui::Button("Bed Leveling")) {
        if (current_printer_) {
            current_printer_->start_bed_leveling();
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Vibration Cal.")) {
        if (current_printer_) {
            current_printer_->start_vibration_calibration();
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Flow Cal.")) {
        if (current_printer_) {
            current_printer_->start_flow_calibration();
        }
    }
}

void BambuConnectionPanel::connect_to_printer(const std::string& ip, const std::string& device_id, const std::string& access_code) {
    turbo_snail::utils::Logger::instance().info("Connecting to Bambu printer at " + ip + " with device ID " + device_id);
    
    // Disconnect existing connection
    if (current_printer_) {
        current_printer_->disconnect();
    }
    
    // Create new printer connection
    current_printer_ = std::make_shared<printer::BambuPrinter>();
    
    // Set up callbacks
    current_printer_->set_status_callback([this](printer::BambuConnectionStatus status, const std::string& message) {
        on_connection_status_changed(status, message);
    });
    
    // Show progress
    show_progress_ = true;
    connection_progress_ = 0.0f;
    progress_message_ = "Connecting...";
    
    // Start connection in background
    std::thread([this, ip, device_id, access_code]() {
        bool success = current_printer_->connect(ip, device_id, access_code);
        
        if (success) {
            // Save printer info
            printer::BambuPrinterInfo info;
            if (current_printer_->get_printer_info(info)) {
                info.name = printer_name_input_;
                save_printer(info);
            }
        }
        
        show_progress_ = false;
    }).detach();
}

void BambuConnectionPanel::disconnect_current_printer() {
    if (current_printer_) {
        current_printer_->disconnect();
        current_printer_.reset();
    }
    connection_status_ = "Disconnected";
}

bool BambuConnectionPanel::is_connected() const {
    return current_printer_ && current_printer_->is_connected();
}

void BambuConnectionPanel::start_printer_discovery() {
    turbo_snail::utils::Logger::instance().info("Starting Bambu printer discovery");
    discovering_printers_ = true;
    discovered_printers_.clear();
    
    // Start discovery in background thread
    std::thread([this]() {
        auto printers = printer::BambuPrinter::discover_printers();
        
        for (const auto& printer : printers) {
            on_printer_discovered(printer);
        }
        
        discovering_printers_ = false;
    }).detach();
}

void BambuConnectionPanel::stop_printer_discovery() {
    discovering_printers_ = false;
}

void BambuConnectionPanel::on_printer_discovered(const printer::BambuPrinterInfo& info) {
    turbo_snail::utils::Logger::instance().debug("Discovered Bambu printer: " + info.device_id + " at " + info.ip_address);
    discovered_printers_.push_back(info);
}

void BambuConnectionPanel::load_saved_printers() {
    saved_printers_ = printer::BambuPrinterManager::instance().get_saved_printers();
    turbo_snail::utils::Logger::instance().debug("Loaded " + std::to_string(saved_printers_.size()) + " saved printers");
}

void BambuConnectionPanel::save_printer(const printer::BambuPrinterInfo& info) {
    printer::BambuPrinterManager::instance().add_printer(info);
    load_saved_printers();  // Refresh the list
}

void BambuConnectionPanel::on_connection_status_changed(printer::BambuConnectionStatus status, const std::string& message) {
    connection_status_ = std::string(get_status_text(status));
    if (!message.empty()) {
        connection_status_ += " - " + message;
    }
    
    turbo_snail::utils::Logger::instance().debug("Bambu connection status changed: " + connection_status_);
}

void BambuConnectionPanel::on_connection_progress(float progress, const std::string& message) {
    connection_progress_ = progress;
    progress_message_ = message;
}

const char* BambuConnectionPanel::get_status_text(printer::BambuConnectionStatus status) {
    switch (status) {
        case printer::BambuConnectionStatus::DISCONNECTED: return "Disconnected";
        case printer::BambuConnectionStatus::CONNECTING: return "Connecting";
        case printer::BambuConnectionStatus::CONNECTED: return "Connected";
        case printer::BambuConnectionStatus::AUTHENTICATING: return "Authenticating";
        case printer::BambuConnectionStatus::AUTHENTICATED: return "Authenticated";
        case printer::BambuConnectionStatus::ERROR_CONNECTION: return "Connection Error";
        case printer::BambuConnectionStatus::ERROR_AUTHENTICATION: return "Authentication Error";
        case printer::BambuConnectionStatus::ERROR_NETWORK: return "Network Error";
        default: return "Unknown";
    }
}

ImVec4 BambuConnectionPanel::get_status_color(printer::BambuConnectionStatus status) {
    switch (status) {
        case printer::BambuConnectionStatus::DISCONNECTED: 
            return ImVec4(0.7f, 0.7f, 0.7f, 1.0f);  // Gray
        case printer::BambuConnectionStatus::CONNECTING:
        case printer::BambuConnectionStatus::AUTHENTICATING:
            return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);  // Yellow
        case printer::BambuConnectionStatus::CONNECTED:
        case printer::BambuConnectionStatus::AUTHENTICATED:
            return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);  // Green
        case printer::BambuConnectionStatus::ERROR_CONNECTION:
        case printer::BambuConnectionStatus::ERROR_AUTHENTICATION:
        case printer::BambuConnectionStatus::ERROR_NETWORK:
            return ImVec4(1.0f, 0.0f, 0.0f, 1.0f);  // Red
        default:
            return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);  // White
    }
}

std::string BambuConnectionPanel::format_printer_name(const printer::BambuPrinterInfo& info) {
    std::ostringstream oss;
    if (!info.name.empty()) {
        oss << info.name;
    } else {
        oss << info.model << " (" << info.device_id.substr(0, 8) << ")";
    }
    
    oss << " - " << info.ip_address;
    
    return oss.str();
}

bool BambuConnectionPanel::send_print_job(const std::string& gcode_path, const std::string& project_name) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot send print job: printer not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Sending print job '" + project_name + "' from file: " + gcode_path);
    
    // Create print job structure
    printer::BambuPrintJob job;
    job.project_name = project_name;
    job.gcode_file_path = gcode_path;
    job.filament_type = "PLA";  // Default - could be user-configurable
    job.bed_type = "textured";   // Default - could be user-configurable
    job.nozzle_temp = 220.0f;   // PLA default
    job.bed_temp = 60.0f;       // PLA default
    job.print_sequence = static_cast<int>(std::time(nullptr));  // Use timestamp as sequence
    
    // Send the job with progress callback
    bool success = current_printer_->send_print_job(job, 
        [this](float progress, const std::string& status) {
            // Update UI with progress - could be shown in a separate dialog
            turbo_snail::utils::Logger::instance().debug("Print job progress: " + 
                std::to_string(static_cast<int>(progress * 100)) + "% - " + status);
        });
    
    if (success) {
        turbo_snail::utils::Logger::instance().info("Successfully submitted print job to printer");
    } else {
        turbo_snail::utils::Logger::instance().error("Failed to submit print job to printer");
    }
    
    return success;
}

} // namespace turbo_snail::gui