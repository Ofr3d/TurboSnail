#include "bambu_printer.hpp"
#include "../utils/logging.hpp"

#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>
#include <regex>
#include <fstream>
#include <filesystem>

// JSON parsing (will add nlohmann/json later if needed)
// For now, we'll use simple string manipulation
#include <map>

namespace turbo_snail::printer {

// Implementation struct for PIMPL pattern
struct BambuPrinter::Impl {
    // MQTT connection details
    std::string mqtt_host;
    int mqtt_port = 8883;  // Bambu uses port 8883 with TLS
    std::string device_id;
    std::string access_code;
    
    // Connection state
    bool connected = false;
    bool authenticated = false;
    
    // Placeholder for future MQTT client
    // Will be replaced with async-mqtt client once library is installed
    void* mqtt_client = nullptr;
    
    // Topics for Bambu communication
    std::string get_report_topic() const {
        return "device/" + device_id + "/report";
    }
    
    std::string get_request_topic() const {
        return "device/" + device_id + "/request";
    }
};

BambuPrinter::BambuPrinter() 
    : status_(BambuConnectionStatus::DISCONNECTED)
    , impl_(std::make_unique<Impl>()) 
{
    turbo_snail::utils::Logger::instance().debug("BambuPrinter created");
}

BambuPrinter::~BambuPrinter() {
    disconnect();
    turbo_snail::utils::Logger::instance().debug("BambuPrinter destroyed");
}

bool BambuPrinter::connect(const std::string& ip_address, const std::string& device_id, const std::string& access_code) {
    turbo_snail::utils::Logger::instance().info("Connecting to Bambu printer at " + ip_address + " with device ID " + device_id);
    
    if (status_ != BambuConnectionStatus::DISCONNECTED) {
        turbo_snail::utils::Logger::instance().warn("Already connected or connecting to printer");
        return false;
    }
    
    set_status(BambuConnectionStatus::CONNECTING, "Establishing MQTT connection...");
    
    // Store connection parameters
    impl_->mqtt_host = ip_address;
    impl_->device_id = device_id;
    impl_->access_code = access_code;
    printer_info_.device_id = device_id;
    printer_info_.ip_address = ip_address;
    printer_info_.access_code = access_code;
    
    // TODO: Initialize MQTT client when async-mqtt is available
    // For now, simulate connection
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Simulate successful connection
    impl_->connected = true;
    set_status(BambuConnectionStatus::CONNECTED, "Connected to printer");
    
    // TODO: Start authentication process
    set_status(BambuConnectionStatus::AUTHENTICATING, "Authenticating with access code...");
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    
    impl_->authenticated = true;
    set_status(BambuConnectionStatus::AUTHENTICATED, "Successfully authenticated");
    
    turbo_snail::utils::Logger::instance().info("Successfully connected to Bambu printer " + device_id);
    return true;
}

void BambuPrinter::disconnect() {
    if (status_ == BambuConnectionStatus::DISCONNECTED) {
        return;
    }
    
    turbo_snail::utils::Logger::instance().info("Disconnecting from Bambu printer " + printer_info_.device_id);
    
    // TODO: Disconnect MQTT client
    impl_->connected = false;
    impl_->authenticated = false;
    
    set_status(BambuConnectionStatus::DISCONNECTED, "Disconnected from printer");
}

std::vector<BambuPrinterInfo> BambuPrinter::discover_printers() {
    turbo_snail::utils::Logger::instance().info("Starting Bambu printer discovery on local network");
    
    std::vector<BambuPrinterInfo> discovered_printers;
    
    // TODO: Implement actual network discovery
    // For now, return empty list
    turbo_snail::utils::Logger::instance().info("Discovered " + std::to_string(discovered_printers.size()) + " Bambu printers");
    
    return discovered_printers;
}

bool BambuPrinter::ping_printer(const std::string& ip_address) {
    // TODO: Implement actual ping/connectivity test
    turbo_snail::utils::Logger::instance().debug("Pinging printer at " + ip_address);
    
    // For now, assume all IPs are reachable
    return true;
}

bool BambuPrinter::get_printer_info(BambuPrinterInfo& info) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot get printer info: not connected");
        return false;
    }
    
    // TODO: Query printer for actual information
    // For now, return stored info
    info = printer_info_;
    info.model = "P1S";  // Default assumption
    info.name = "Bambu Lab " + info.model;
    info.firmware_version = "1.07.00.00";  // Example version
    
    turbo_snail::utils::Logger::instance().debug("Retrieved printer info for " + info.device_id);
    return true;
}

bool BambuPrinter::send_print_job(const BambuPrintJob& job, ProgressCallback progress) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot send print job: not connected to printer");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Sending print job '" + job.project_name + "' to printer " + printer_info_.device_id);
    
    if (progress) {
        progress(0.0f, "Preparing print job...");
    }
    
    // Step 1: Upload G-code file if needed
    if (progress) {
        progress(0.2f, "Uploading G-code file...");
    }
    
    std::string remote_filename = job.project_name + ".gcode";
    if (!upload_gcode_file(job.gcode_file_path, remote_filename, [&](float file_progress, const std::string& status) {
        if (progress) {
            progress(0.2f + file_progress * 0.6f, status);
        }
    })) {
        turbo_snail::utils::Logger::instance().error("Failed to upload G-code file");
        return false;
    }
    
    // Step 2: Send print command
    if (progress) {
        progress(0.8f, "Starting print job...");
    }
    
    std::string print_command = create_print_command_json(job);
    std::string topic = impl_->get_request_topic();
    
    if (!send_mqtt_command(topic, print_command)) {
        turbo_snail::utils::Logger::instance().error("Failed to send print command to printer");
        return false;
    }
    
    if (progress) {
        progress(1.0f, "Print job submitted successfully");
    }
    
    turbo_snail::utils::Logger::instance().info("Successfully submitted print job '" + job.project_name + "'");
    return true;
}

bool BambuPrinter::upload_gcode_file(const std::string& local_path, const std::string& remote_name, ProgressCallback progress) {
    turbo_snail::utils::Logger::instance().info("Uploading G-code file " + local_path + " as " + remote_name);
    
    if (!std::filesystem::exists(local_path)) {
        turbo_snail::utils::Logger::instance().error("G-code file does not exist: " + local_path);
        return false;
    }
    
    auto file_size = std::filesystem::file_size(local_path);
    turbo_snail::utils::Logger::instance().debug("File size: " + std::to_string(file_size) + " bytes");
    
    // TODO: Implement actual file upload via MQTT/HTTP
    // For now, simulate upload with progress
    const int steps = 10;
    for (int i = 0; i <= steps; i++) {
        if (progress) {
            float prog = static_cast<float>(i) / steps;
            progress(prog, "Uploading file... " + std::to_string(static_cast<int>(prog * 100)) + "%");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    turbo_snail::utils::Logger::instance().info("Successfully uploaded G-code file " + remote_name);
    return true;
}

bool BambuPrinter::start_print() {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot start print: not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Starting print on printer " + printer_info_.device_id);
    
    // TODO: Send actual start print command
    std::string command = R"({
        "print": {
            "command": "resume",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::pause_print() {
    turbo_snail::utils::Logger::instance().info("Pausing print on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "print": {
            "command": "pause",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::cancel_print() {
    turbo_snail::utils::Logger::instance().info("Cancelling print on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "print": {
            "command": "stop",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::home_printer() {
    turbo_snail::utils::Logger::instance().info("Homing printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "home",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::load_filament() {
    turbo_snail::utils::Logger::instance().info("Loading filament on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "load_filament",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::unload_filament() {
    turbo_snail::utils::Logger::instance().info("Unloading filament on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "unload_filament",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::start_bed_leveling() {
    turbo_snail::utils::Logger::instance().info("Starting bed leveling on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "bed_leveling",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::start_vibration_calibration() {
    turbo_snail::utils::Logger::instance().info("Starting vibration calibration on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "vibration_cal",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

bool BambuPrinter::start_flow_calibration() {
    turbo_snail::utils::Logger::instance().info("Starting flow calibration on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "flow_cal",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command(impl_->get_request_topic(), command);
}

void BambuPrinter::set_status(BambuConnectionStatus status, const std::string& message) {
    status_ = status;
    
    if (status_callback_) {
        status_callback_(status, message);
    }
    
    turbo_snail::utils::Logger::instance().debug("Bambu printer status changed to " + std::to_string(static_cast<int>(status)) + " - " + message);
}

bool BambuPrinter::send_mqtt_command(const std::string& topic, const std::string& payload) {
    if (!impl_->connected) {
        turbo_snail::utils::Logger::instance().error("Cannot send MQTT command: not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().debug("Sending MQTT command to topic '" + topic + "': " + payload);
    
    // TODO: Send actual MQTT message when client is available
    // For now, just log the command
    
    return true;
}

std::string BambuPrinter::create_print_command_json(const BambuPrintJob& job) {
    // Create Bambu-specific print command JSON
    std::ostringstream json;
    json << "{\n";
    json << "  \"print\": {\n";
    json << "    \"command\": \"project_file\",\n";
    json << "    \"project_id\": \"0\",\n";
    json << "    \"profile_id\": \"0\",\n";
    json << "    \"task_id\": \"0\",\n";
    json << "    \"subtask_id\": \"0\",\n";
    json << "    \"file\": \"" << job.project_name << ".gcode\",\n";
    json << "    \"bed_type\": \"" << job.bed_type << "\",\n";
    json << "    \"timelapse\": false,\n";
    json << "    \"bed_levelling\": true,\n";
    json << "    \"flow_cali\": false,\n";
    json << "    \"vibration_cali\": false,\n";
    json << "    \"layer_inspect\": false,\n";
    json << "    \"use_ams\": false,\n";
    json << "    \"sequence_id\": \"" << job.print_sequence << "\"\n";
    json << "  }\n";
    json << "}";
    
    return json.str();
}

// BambuPrinterManager implementation
BambuPrinterManager& BambuPrinterManager::instance() {
    static BambuPrinterManager instance;
    return instance;
}

void BambuPrinterManager::add_printer(const BambuPrinterInfo& info) {
    turbo_snail::utils::Logger::instance().info("Adding Bambu printer " + info.device_id + " to saved printers");
    
    // Remove existing printer with same device_id
    auto it = std::find_if(saved_printers_.begin(), saved_printers_.end(),
        [&info](const BambuPrinterInfo& existing) {
            return existing.device_id == info.device_id;
        });
    
    if (it != saved_printers_.end()) {
        saved_printers_.erase(it);
    }
    
    saved_printers_.push_back(info);
    save_printer_config(info);
}

std::vector<BambuPrinterInfo> BambuPrinterManager::get_saved_printers() {
    return saved_printers_;
}

bool BambuPrinterManager::save_printer_config(const BambuPrinterInfo& info) {
    // TODO: Implement actual config file saving
    turbo_snail::utils::Logger::instance().debug("Saving printer config for " + info.device_id);
    return true;
}

std::vector<std::string> BambuPrinterManager::get_local_network_ips() {
    // TODO: Implement network scanning
    std::vector<std::string> ips;
    
    // For now, return common local network ranges for testing
    for (int i = 1; i < 255; i++) {
        ips.push_back("192.168.1." + std::to_string(i));
        ips.push_back("192.168.0." + std::to_string(i));
    }
    
    return ips;
}

} // namespace turbo_snail::printer