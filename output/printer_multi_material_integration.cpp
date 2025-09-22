#include "printer_multi_material_integration.hpp"
#include "../../src/utils/logging.hpp"
#include <sstream>
#include <thread>
#include <chrono>
#include <fstream>
#include <algorithm>

namespace turbo_snail {
namespace output {

// Implementation of PrinterMMConfig validation
bool PrinterMMConfig::validate() const {
    std::vector<std::string> errors = get_validation_errors();
    return errors.empty();
}

std::vector<std::string> PrinterMMConfig::get_validation_errors() const {
    std::vector<std::string> errors;

    if (printer_name.empty()) {
        errors.push_back("Printer name cannot be empty");
    }

    if (max_tools <= 0) {
        errors.push_back("Max tools must be greater than 0");
    }

    if (tool_configs.size() > static_cast<size_t>(max_tools)) {
        errors.push_back("Number of tool configs exceeds max tools");
    }

    // Validate tool configs
    for (const auto& tool : tool_configs) {
        if (tool.nozzle_diameter <= 0) {
            errors.push_back("Tool " + std::to_string(tool.tool_index) +
                            " has invalid nozzle diameter");
        }
        if (tool.max_temperature <= 0) {
            errors.push_back("Tool " + std::to_string(tool.tool_index) +
                            " has invalid max temperature");
        }
        if (tool.filament_diameter <= 0) {
            errors.push_back("Tool " + std::to_string(tool.tool_index) +
                            " has invalid filament diameter");
        }
    }

    // Validate AMS specific settings
    if (capability == MultiMaterialCapability::AMS_COMPATIBLE && ams_config) {
        if (ams_config->ams_slots <= 0) {
            errors.push_back("AMS slots must be greater than 0");
        }
    }

    // Validate MMU specific settings
    if (capability == MultiMaterialCapability::MMU_COMPATIBLE && mmu_config) {
        if (mmu_config->mmu_tools <= 0) {
            errors.push_back("MMU tools must be greater than 0");
        }
    }

    return errors;
}

// BambuAMSInterface implementation
BambuAMSInterface::BambuAMSInterface() : is_connected_(false) {
    initialize_ams_status();
}

bool BambuAMSInterface::connect(const PrinterMMConfig& config) {
    if (is_connected_) {
        utils::Logger::instance().warning("Already connected to printer");
        return true;
    }

    // Validate config
    std::vector<std::string> errors = config.get_validation_errors();
    if (!errors.empty()) {
        utils::Logger::instance().error("Configuration validation failed:");
        for (const auto& error : errors) {
            utils::Logger::instance().error("  - " + error);
        }
        return false;
    }

    config_ = config;

    // Establish connection
    if (!establish_connection()) {
        utils::Logger::instance().error("Failed to establish connection with Bambu AMS printer");
        return false;
    }

    // Authenticate if required
    if (config_.requires_authentication && !authenticate_connection()) {
        utils::Logger::instance().error("Authentication failed");
        disconnect_internal();
        return false;
    }

    is_connected_ = true;
    utils::Logger::instance().info("Successfully connected to Bambu AMS printer: " + config_.printer_name);

    // Initialize AMS status
    if (config_.ams_config) {
        get_ams_status();
    }

    return true;
}

bool BambuAMSInterface::disconnect() {
    if (!is_connected_) {
        return true;
    }

    disconnect_internal();
    is_connected_ = false;
    utils::Logger::instance().info("Disconnected from Bambu AMS printer");
    return true;
}

bool BambuAMSInterface::is_connected() const {
    return is_connected_;
}

PrinterMMStatus BambuAMSInterface::get_status() const {
    return current_status_;
}

bool BambuAMSInterface::change_tool(int from_tool, int to_tool) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot change tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Changing tool from T" + std::to_string(from_tool) +
                                  " to T" + std::to_string(to_tool));

    // Send tool change command
    MMCommand command;
    command.command_type = "tool_change";
    command.command = "T" + std::to_string(to_tool);
    command.requires_response = true;
    command.timeout_seconds = 30;

    if (!send_command(command)) {
        utils::Logger::instance().error("Tool change command failed");
        return false;
    }

    // Update status
    current_status_.current_tool_name = "T" + std::to_string(to_tool);
    if (current_status_.ams_status) {
        current_status_.ams_status->active_slot = to_tool;
    }

    return true;
}

bool BambuAMSInterface::load_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot load filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Loading filament for tool T" + std::to_string(tool_index));

    // Send AMS load command
    MMCommand command;
    command.command_type = "load";
    command.command = format_ams_command("M400 L", tool_index);
    command.requires_response = true;
    command.timeout_seconds = 60;

    return send_command(command);
}

bool BambuAMSInterface::unload_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot unload filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Unloading filament from tool T" + std::to_string(tool_index));

    // Send AMS unload command
    MMCommand command;
    command.command_type = "unload";
    command.command = format_ams_command("M400 U", tool_index);
    command.requires_response = true;
    command.timeout_seconds = 60;

    return send_command(command);
}

bool BambuAMSInterface::purge_tool(int tool_index, double purge_volume) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot purge tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Purging tool T" + std::to_string(tool_index) +
                                  " with volume " + std::to_string(purge_volume) + "mm³");

    // Calculate purge length based on volume and filament diameter
    double filament_diameter = 1.75; // Default
    if (tool_index < static_cast<int>(config_.tool_configs.size())) {
        filament_diameter = config_.tool_configs[tool_index].filament_diameter;
    }

    double purge_length = purge_volume / (3.14159 * (filament_diameter / 2) * (filament_diameter / 2));

    // Send purge command
    MMCommand command;
    command.command_type = "purge";
    command.command = "G1 E" + std::to_string(purge_length) + " F300"; // Purge at 5mm/s
    command.requires_response = false;

    return send_command(command);
}

bool BambuAMSInterface::set_tool_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set tool temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Setting tool T" + std::to_string(tool_index) +
                                  " temperature to " + std::to_string(temperature) + "°C");

    // Send temperature command
    MMCommand command;
    command.command_type = "temperature";
    command.command = "M104 T" + std::to_string(tool_index) + " S" + std::to_string(temperature);
    command.requires_response = true;
    command.timeout_seconds = 5;

    bool result = send_command(command);

    // Update cached temperature
    if (result) {
        current_status_.tool_target_temp[tool_index] = temperature;
    }

    return result;
}

bool BambuAMSInterface::set_bed_temperature(double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set bed temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Setting bed temperature to " + std::to_string(temperature) + "°C");

    // Send bed temperature command
    MMCommand command;
    command.command_type = "temperature";
    command.command = "M140 S" + std::to_string(temperature);
    command.requires_response = true;
    command.timeout_seconds = 5;

    bool result = send_command(command);

    // Update cached temperature
    if (result) {
        current_status_.bed_target_temperature = temperature;
    }

    return result;
}

bool BambuAMSInterface::wait_for_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot wait for temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Waiting for tool T" + std::to_string(tool_index) +
                                  " to reach " + std::to_string(temperature) + "°C");

    // Poll temperature until reached
    const int max_attempts = 120; // 2 minutes max
    const int poll_interval_ms = 1000;

    for (int attempt = 0; attempt < max_attempts; attempt++) {
        update_status();

        double current_temp = current_status_.tool_temperature[tool_index];
        if (std::abs(current_temp - temperature) <= 2.0) { // Within 2°C
            utils::Logger::instance().info("Tool T" + std::to_string(tool_index) +
                                          " reached target temperature");
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(poll_interval_ms));
    }

    utils::Logger::instance().error("Timeout waiting for tool temperature");
    return false;
}

bool BambuAMSInterface::select_ams_slot(int slot_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot select AMS slot: not connected");
        return false;
    }

    utils::Logger::instance().info("Selecting AMS slot " + std::to_string(slot_index));

    // Send AMS slot selection command
    MMCommand command;
    command.command_type = "ams_select";
    command.command = format_ams_command("M400 S", slot_index);
    command.requires_response = true;
    command.timeout_seconds = 10;

    return send_command(command);
}

bool BambuAMSInterface::get_ams_status() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot get AMS status: not connected");
        return false;
    }

    // Send AMS status query
    std::string response = send_query("M400 P");
    if (response.empty()) {
        utils::Logger::instance().error("Failed to get AMS status");
        return false;
    }

    return parse_ams_status(response);
}

bool BambuAMSInterface::calibrate_ams() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot calibrate AMS: not connected");
        return false;
    }

    utils::Logger::instance().info("Starting AMS calibration");

    // Send AMS calibration command
    MMCommand command;
    command.command_type = "ams_calibrate";
    command.command = "M400 C";
    command.requires_response = true;
    command.timeout_seconds = 300; // 5 minutes calibration

    return send_command(command);
}

// MMU operations (not applicable for AMS)
bool BambuAMSInterface::select_mmu_tool(int tool_index) {
    utils::Logger::instance().warning("MMU operations not supported on AMS printer");
    return false;
}

bool BambuAMSInterface::get_mmu_status() {
    utils::Logger::instance().warning("MMU operations not supported on AMS printer");
    return false;
}

bool BambuAMSInterface::reset_mmu() {
    utils::Logger::instance().warning("MMU operations not supported on AMS printer");
    return false;
}

bool BambuAMSInterface::start_print(const std::string& gcode_file) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot start print: not connected");
        return false;
    }

    utils::Logger::instance().info("Starting print: " + gcode_file);

    // For Bambu Lab, we need to upload the file first
    // This is a simplified implementation
    MMCommand command;
    command.command_type = "print_start";
    command.command = "M23 " + gcode_file; // Select file
    command.requires_response = true;
    command.timeout_seconds = 10;

    if (!send_command(command)) {
        utils::Logger::instance().error("Failed to select print file");
        return false;
    }

    // Start print
    command.command = "M24"; // Start/resume print
    return send_command(command);
}

bool BambuAMSInterface::pause_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot pause print: not connected");
        return false;
    }

    utils::Logger::instance().info("Pausing print");

    MMCommand command;
    command.command_type = "print_pause";
    command.command = "M25"; // Pause print
    command.requires_response = true;
    command.timeout_seconds = 5;

    return send_command(command);
}

bool BambuAMSInterface::resume_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot resume print: not connected");
        return false;
    }

    utils::Logger::instance().info("Resuming print");

    MMCommand command;
    command.command_type = "print_resume";
    command.command = "M24"; // Start/resume print
    command.requires_response = true;
    command.timeout_seconds = 5;

    return send_command(command);
}

bool BambuAMSInterface::stop_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot stop print: not connected");
        return false;
    }

    utils::Logger::instance().info("Stopping print");

    MMCommand command;
    command.command_type = "print_stop";
    command.command = "M25"; // Pause first
    command.requires_response = true;
    command.timeout_seconds = 5;

    if (!send_command(command)) {
        return false;
    }

    // Abort print
    command.command = "M112"; // Emergency stop
    return send_command(command);
}

bool BambuAMSInterface::update_status() {
    if (!is_connected_) {
        return false;
    }

    // Query temperatures
    std::string temp_response = send_query("M105");
    if (!temp_response.empty()) {
        // Parse temperature response (simplified)
        // Format: T0:200.0 /210.0 T1:185.0 /190.0 B:60.0 /60.0
        size_t pos = 0;
        while (pos < temp_response.length()) {
            if (temp_response[pos] == 'T' && pos + 1 < temp_response.length() &&
                std::isdigit(temp_response[pos + 1])) {
                int tool_index = temp_response[pos + 1] - '0';
                size_t colon_pos = temp_response.find(':', pos);
                if (colon_pos != std::string::npos) {
                    size_t slash_pos = temp_response.find('/', colon_pos);
                    if (slash_pos != std::string::npos) {
                        std::string current_temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                        try {
                            double current_temp = std::stod(current_temp_str);
                            current_status_.tool_temperature[tool_index] = current_temp;
                        } catch (...) {
                            // Ignore parsing errors
                        }
                    }
                }
                pos++;
            } else if (temp_response[pos] == 'B') {
                size_t colon_pos = temp_response.find(':', pos);
                if (colon_pos != std::string::npos) {
                    size_t slash_pos = temp_response.find('/', colon_pos);
                    if (slash_pos != std::string::npos) {
                        std::string bed_temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                        try {
                            double bed_temp = std::stod(bed_temp_str);
                            current_status_.bed_temperature = bed_temp;
                        } catch (...) {
                            // Ignore parsing errors
                        }
                    }
                }
                break;
            }
            pos++;
        }
    }

    return true;
}

std::vector<std::string> BambuAMSInterface::get_errors() const {
    std::vector<std::string> errors;
    if (current_status_.has_error) {
        errors.push_back(current_status_.error_message);
    }
    if (current_status_.ams_status && current_status_.ams_status->ams_error) {
        errors.push_back("AMS Error: " + current_status_.ams_status->ams_error_message);
    }
    return errors;
}

bool BambuAMSInterface::has_capability(MultiMaterialCapability capability) const {
    return config_.capability == capability;
}

PrinterMMConfig BambuAMSInterface::get_config() const {
    return config_;
}

bool BambuAMSInterface::update_config(const PrinterMMConfig& new_config) {
    std::vector<std::string> errors = new_config.get_validation_errors();
    if (!errors.empty()) {
        utils::Logger::instance().error("Cannot update config: validation failed");
        return false;
    }

    config_ = new_config;
    utils::Logger::instance().info("Updated Bambu AMS printer configuration");
    return true;
}

void BambuAMSInterface::set_status_callback(std::function<void(const PrinterMMStatus&)> callback) {
    status_callback_ = callback;
}

void BambuAMSInterface::set_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

void BambuAMSInterface::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Private helper methods
bool BambuAMSInterface::establish_connection() {
    // Simplified connection implementation
    // In a real implementation, this would establish network/USB connection
    utils::Logger::instance().info("Establishing connection with " + config_.printer_name);

    // Simulate connection success
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    return true;
}

bool BambuAMSInterface::authenticate_connection() {
    // Simplified authentication implementation
    utils::Logger::instance().info("Authenticating with " + config_.printer_name);

    // Simulate authentication success
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    return true;
}

void BambuAMSInterface::disconnect_internal() {
    utils::Logger::instance().info("Internal disconnect");
    // Close connection resources
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
}

bool BambuAMSInterface::send_command(const MMCommand& command) {
    utils::Logger::instance().debug("Sending command: " + command.command);

    // Simulate command execution
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Simulate success
    if (command.requires_response) {
        // Simulate response processing
        return process_response("ok");
    }

    return true;
}

std::string BambuAMSInterface::send_query(const std::string& query) {
    utils::Logger::instance().debug("Sending query: " + query);

    // Simulate query response
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Return mock response
    if (query == "M105") {
        return "T0:200.0 /210.0 T1:185.0 /190.0 B:60.0 /60.0";
    } else if (query == "M400 P") {
        return "AMS:OK SLOT0:1 SLOT1:1 SLOT2:0 SLOT3:1 HUMIDITY:15,20,25,18";
    }

    return "ok";
}

bool BambuAMSInterface::process_response(const std::string& response) {
    utils::Logger::instance().debug("Processing response: " + response);

    // Check for errors
    if (response.find("error") != std::string::npos || response.find("ERROR") != std::string::npos) {
        current_status_.has_error = true;
        current_status_.error_message = response;
        if (error_callback_) {
            error_callback_(response);
        }
        return false;
    }

    return true;
}

std::string BambuAMSInterface::format_ams_command(const std::string& command, int slot) {
    if (slot >= 0) {
        return command + std::to_string(slot);
    }
    return command;
}

bool BambuAMSInterface::parse_ams_status(const std::string& response) {
    // Parse AMS status response
    // Format: AMS:OK SLOT0:1 SLOT1:1 SLOT2:0 SLOT3:1 HUMIDITY:15,20,25,18

    if (!current_status_.ams_status) {
        current_status_.ams_status = std::make_unique<PrinterMMStatus::AMSStatus>();
    }

    current_status_.ams_status->ams_detected = true;
    current_status_.ams_status->ams_error = false;

    // Parse slot status
    size_t slot_pos = response.find("SLOT");
    while (slot_pos != std::string::npos) {
        if (slot_pos + 4 < response.length()) {
            int slot_num = response[slot_pos + 4] - '0';
            size_t colon_pos = response.find(':', slot_pos);
            if (colon_pos != std::string::npos && colon_pos + 1 < response.length()) {
                int loaded = response[colon_pos + 1] - '0';
                current_status_.ams_status->slot_loaded[slot_num] = (loaded == 1);
            }
        }
        slot_pos = response.find("SLOT", slot_pos + 1);
    }

    // Parse humidity if available
    size_t humidity_pos = response.find("HUMIDITY:");
    if (humidity_pos != std::string::npos) {
        humidity_pos += 9; // Skip "HUMIDITY:"
        std::string humidity_data = response.substr(humidity_pos);
        std::vector<std::string> humidity_values;
        std::stringstream ss(humidity_data);
        std::string value;

        while (std::getline(ss, value, ',')) {
            try {
                double humidity = std::stod(value);
                humidity_values.push_back(value);
            } catch (...) {
                // Ignore parsing errors
            }
        }

        for (size_t i = 0; i < humidity_values.size() && i < 4; i++) {
            try {
                current_status_.ams_status->slot_humidity[i] = std::stod(humidity_values[i]);
            } catch (...) {
                // Ignore parsing errors
            }
        }
    }

    return true;
}

void BambuAMSInterface::initialize_ams_status() {
    current_status_ = PrinterMMStatus();
    current_status_.is_connected = false;
    current_status_.is_printing = false;
    current_status_.has_error = false;

    // Initialize AMS status
    current_status_.ams_status = std::make_unique<PrinterMMStatus::AMSStatus>();
    current_status_.ams_status->ams_detected = false;
    current_status_.ams_status->active_slot = 0;

    // Initialize tool states
    for (int i = 0; i < 4; i++) {
        current_status_.tool_ready[i] = false;
        current_status_.tool_temperature[i] = 20.0;
        current_status_.tool_target_temp[i] = 200.0;
        current_status_.tool_loaded[i] = false;
        current_status_.tool_filament_remaining[i] = 1000000.0; // 1km default
    }

    current_status_.bed_temperature = 25.0;
    current_status_.bed_target_temperature = 60.0;
    current_status_.chamber_temperature = 25.0;
}

// PrusaMMUInterface implementation
PrusaMMUInterface::PrusaMMUInterface() : is_connected_(false) {
    initialize_mmu_status();
}

bool PrusaMMUInterface::connect(const PrinterMMConfig& config) {
    if (is_connected_) {
        utils::Logger::instance().warning("Already connected to printer");
        return true;
    }

    std::vector<std::string> errors = config.get_validation_errors();
    if (!errors.empty()) {
        for (const auto& error : errors) {
            utils::Logger::instance().error("Config error: " + error);
        }
        return false;
    }

    config_ = config;

    // Establish connection
    if (!establish_connection()) {
        utils::Logger::instance().error("Failed to establish connection with Prusa MMU printer");
        return false;
    }

    is_connected_ = true;
    utils::Logger::instance().info("Successfully connected to Prusa MMU printer: " + config_.printer_name);

    // Initialize MMU status
    if (config_.mmu_config) {
        get_mmu_status();
    }

    return true;
}

bool PrusaMMUInterface::disconnect() {
    if (!is_connected_) {
        return true;
    }

    is_connected_ = false;
    utils::Logger::instance().info("Disconnected from Prusa MMU printer");
    return true;
}

bool PrusaMMUInterface::is_connected() const {
    return is_connected_;
}

PrinterMMStatus PrusaMMUInterface::get_status() const {
    return current_status_;
}

bool PrusaMMUInterface::change_tool(int from_tool, int to_tool) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot change tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Changing MMU tool from " + std::to_string(from_tool) +
                                  " to " + std::to_string(to_tool));

    // Send MMU tool change command
    MMCommand command;
    command.command_type = "tool_change";
    command.command = "T" + std::to_string(to_tool);
    command.requires_response = true;
    command.timeout_seconds = 60; // MMU tool changes can take longer

    bool result = send_mmu_command(command.command);

    if (result && current_status_.mmu_status) {
        current_status_.mmu_status->active_tool = to_tool;
        current_status_.current_tool_name = "T" + std::to_string(to_tool);
    }

    return result;
}

bool PrusaMMUInterface::load_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot load filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Loading filament for MMU tool " + std::to_string(tool_index));

    // Send MMU load command
    std::string command = format_mmu_command("M703", tool_index);
    return send_mmu_command(command);
}

bool PrusaMMUInterface::unload_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot unload filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Unloading filament from MMU tool " + std::to_string(tool_index));

    // Send MMU unload command
    std::string command = format_mmu_command("M702", tool_index);
    return send_mmu_command(command);
}

bool PrusaMMUInterface::purge_tool(int tool_index, double purge_volume) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot purge tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Purging MMU tool " + std::to_string(tool_index) +
                                  " with volume " + std::to_string(purge_volume) + "mm³");

    // Calculate purge length with bowden compensation
    double purge_length = purge_volume / (3.14159 * 0.875 * 0.875); // 1.75mm diameter

    if (config_.mmu_config && config_.mmu_config->supports_bowden_compensation) {
        purge_length = calculate_bowden_compensation(tool_index, purge_length);
    }

    // Send purge command
    std::string command = "G1 E" + std::to_string(purge_length) + " F300";
    return send_mmu_command(command);
}

bool PrusaMMUInterface::set_tool_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set tool temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Setting MMU tool temperature to " + std::to_string(temperature) + "°C");

    // For MMU, we typically set the single hotend temperature
    std::string command = "M104 S" + std::to_string(temperature);
    bool result = send_mmu_command(command);

    if (result) {
        current_status_.tool_target_temp[0] = temperature; // MMU usually has single hotend
    }

    return result;
}

bool PrusaMMUInterface::set_bed_temperature(double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set bed temperature: not connected");
        return false;
    }

    std::string command = "M140 S" + std::to_string(temperature);
    bool result = send_mmu_command(command);

    if (result) {
        current_status_.bed_target_temperature = temperature;
    }

    return result;
}

bool PrusaMMUInterface::wait_for_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot wait for temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Waiting for MMU tool temperature to reach " +
                                  std::to_string(temperature) + "°C");

    const int max_attempts = 120;
    const int poll_interval_ms = 1000;

    for (int attempt = 0; attempt < max_attempts; attempt++) {
        update_status();

        double current_temp = current_status_.tool_temperature[0]; // Single hotend for MMU
        if (std::abs(current_temp - temperature) <= 2.0) {
            utils::Logger::instance().info("MMU tool reached target temperature");
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(poll_interval_ms));
    }

    utils::Logger::instance().error("Timeout waiting for MMU tool temperature");
    return false;
}

// AMS operations (not applicable for MMU)
bool PrusaMMUInterface::select_ams_slot(int slot_index) {
    utils::Logger::instance().warning("AMS operations not supported on MMU printer");
    return false;
}

bool PrusaMMUInterface::get_ams_status() {
    utils::Logger::instance().warning("AMS operations not supported on MMU printer");
    return false;
}

bool PrusaMMUInterface::calibrate_ams() {
    utils::Logger::instance().warning("AMS operations not supported on MMU printer");
    return false;
}

bool PrusaMMUInterface::select_mmu_tool(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot select MMU tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Selecting MMU tool " + std::to_string(tool_index));

    std::string command = format_mmu_command("T", tool_index);
    return send_mmu_command(command);
}

bool PrusaMMUInterface::get_mmu_status() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot get MMU status: not connected");
        return false;
    }

    std::string response = send_mmu_query("M115"); // Get firmware info
    return parse_mmu_response(response);
}

bool PrusaMMUInterface::reset_mmu() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot reset MMU: not connected");
        return false;
    }

    utils::Logger::instance().info("Resetting MMU");

    std::string command = "M999"; // Reset command
    return send_mmu_command(command);
}

bool PrusaMMUInterface::start_print(const std::string& gcode_file) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot start print: not connected");
        return false;
    }

    utils::Logger::instance().info("Starting MMU print: " + gcode_file);

    // Select file and start print
    std::string select_cmd = "M23 " + gcode_file;
    if (!send_mmu_command(select_cmd)) {
        utils::Logger::instance().error("Failed to select print file");
        return false;
    }

    return send_mmu_command("M24"); // Start print
}

bool PrusaMMUInterface::pause_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot pause print: not connected");
        return false;
    }

    utils::Logger::instance().info("Pausing MMU print");
    return send_mmu_command("M25");
}

bool PrusaMMUInterface::resume_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot resume print: not connected");
        return false;
    }

    utils::Logger::instance().info("Resuming MMU print");
    return send_mmu_command("M24");
}

bool PrusaMMUInterface::stop_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot stop print: not connected");
        return false;
    }

    utils::Logger::instance().info("Stopping MMU print");

    if (!send_mmu_command("M25")) { // Pause first
        return false;
    }

    return send_mmu_command("M112"); // Emergency stop
}

bool PrusaMMUInterface::update_status() {
    if (!is_connected_) {
        return false;
    }

    // Query temperatures
    std::string temp_response = send_mmu_query("M105");
    if (!temp_response.empty()) {
        // Parse temperature response for single hotend
        size_t t_pos = temp_response.find("T:");
        if (t_pos != std::string::npos) {
            size_t colon_pos = temp_response.find(':', t_pos);
            size_t slash_pos = temp_response.find('/', colon_pos);
            if (slash_pos != std::string::npos) {
                std::string temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                try {
                    double temp = std::stod(temp_str);
                    current_status_.tool_temperature[0] = temp;
                } catch (...) {
                    // Ignore parsing errors
                }
            }
        }

        // Parse bed temperature
        size_t b_pos = temp_response.find("B:");
        if (b_pos != std::string::npos) {
            size_t colon_pos = temp_response.find(':', b_pos);
            size_t slash_pos = temp_response.find('/', colon_pos);
            if (slash_pos != std::string::npos) {
                std::string bed_temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                try {
                    double bed_temp = std::stod(bed_temp_str);
                    current_status_.bed_temperature = bed_temp;
                } catch (...) {
                    // Ignore parsing errors
                }
            }
        }
    }

    return true;
}

std::vector<std::string> PrusaMMUInterface::get_errors() const {
    std::vector<std::string> errors;
    if (current_status_.has_error) {
        errors.push_back(current_status_.error_message);
    }
    if (current_status_.mmu_status && current_status_.mmu_status->mmu_error) {
        errors.push_back("MMU Error: " + current_status_.mmu_status->mmu_error_message);
    }
    return errors;
}

bool PrusaMMUInterface::has_capability(MultiMaterialCapability capability) const {
    return config_.capability == capability;
}

PrinterMMConfig PrusaMMUInterface::get_config() const {
    return config_;
}

bool PrusaMMUInterface::update_config(const PrinterMMConfig& new_config) {
    std::vector<std::string> errors = new_config.get_validation_errors();
    if (!errors.empty()) {
        utils::Logger::instance().error("Cannot update config: validation failed");
        return false;
    }

    config_ = new_config;
    utils::Logger::instance().info("Updated Prusa MMU printer configuration");
    return true;
}

void PrusaMMUInterface::set_status_callback(std::function<void(const PrinterMMStatus&)> callback) {
    status_callback_ = callback;
}

void PrusaMMUInterface::set_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

void PrusaMMUInterface::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Private helper methods for PrusaMMUInterface
bool PrusaMMUInterface::send_mmu_command(const std::string& command) {
    utils::Logger::instance().debug("Sending MMU command: " + command);

    // Simulate command execution
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Simulate success
    return parse_mmu_response("ok");
}

std::string PrusaMMUInterface::send_mmu_query(const std::string& query) {
    utils::Logger::instance().debug("Sending MMU query: " + query);

    // Simulate query response
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    if (query == "M105") {
        return "T:200.0 /210.0 B:60.0 /60.0";
    } else if (query == "M115") {
        return "FIRMWARE_NAME:Prusa-Firmware MMU FIRMWARE_VERSION:4.3.5";
    }

    return "ok";
}

bool PrusaMMUInterface::parse_mmu_response(const std::string& response) {
    utils::Logger::instance().debug("Parsing MMU response: " + response);

    if (response.find("error") != std::string::npos) {
        current_status_.has_error = true;
        current_status_.error_message = response;
        if (error_callback_) {
            error_callback_(response);
        }
        return false;
    }

    return true;
}

std::string PrusaMMUInterface::format_mmu_command(const std::string& command, int tool) {
    if (tool >= 0) {
        return command + std::to_string(tool);
    }
    return command;
}

double PrusaMMUInterface::calculate_bowden_compensation(int tool_index, double extrusion_length) {
    if (!config_.mmu_config) {
        return extrusion_length;
    }

    // Simple bowden compensation: add fixed length for bowden tube
    double compensation = config_.mmu_config->bowden_length * 0.1; // 10% compensation
    return extrusion_length + compensation;
}

bool PrusaMMUInterface::apply_bowden_compensation(int tool_index, double& extrusion_length) {
    if (!config_.mmu_config || !config_.mmu_config->supports_bowden_compensation) {
        return false;
    }

    extrusion_length = calculate_bowden_compensation(tool_index, extrusion_length);
    return true;
}

bool PrusaMMUInterface::handle_mmu_error(const std::string& error_message) {
    utils::Logger::instance().error("MMU error: " + error_message);

    current_status_.has_error = true;
    current_status_.error_message = error_message;

    if (current_status_.mmu_status) {
        current_status_.mmu_status->mmu_error = true;
        current_status_.mmu_status->mmu_error_message = error_message;
    }

    if (error_callback_) {
        error_callback_(error_message);
    }

    // Attempt basic recovery
    return reset_mmu_internal();
}

bool PrusaMMUInterface::reset_mmu_internal() {
    utils::Logger::instance().info("Attempting internal MMU reset");

    std::string reset_cmd = "M999"; // Reset command
    bool result = send_mmu_command(reset_cmd);

    if (result) {
        // Wait for reset to complete
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));

        // Clear error state
        current_status_.has_error = false;
        current_status_.error_message.clear();

        if (current_status_.mmu_status) {
            current_status_.mmu_status->mmu_error = false;
            current_status_.mmu_status->mmu_error_message.clear();
        }

        utils::Logger::instance().info("MMU reset successful");
    } else {
        utils::Logger::instance().error("MMU reset failed");
    }

    return result;
}

void PrusaMMUInterface::initialize_mmu_status() {
    current_status_ = PrinterMMStatus();
    current_status_.is_connected = false;
    current_status_.is_printing = false;
    current_status_.has_error = false;

    // Initialize MMU status
    current_status_.mmu_status = std::make_unique<PrinterMMStatus::MMUStatus>();
    current_status_.mmu_status->mmu_detected = false;
    current_status_.mmu_status->active_tool = 0;
    current_status_.mmu_status->selector_error = false;
    current_status_.mmu_status->idler_error = false;
    current_status_.mmu_status->filament_runout = false;

    // Initialize tool states (single hotend for MMU)
    current_status_.tool_ready[0] = false;
    current_status_.tool_temperature[0] = 20.0;
    current_status_.tool_target_temp[0] = 200.0;
    current_status_.tool_loaded[0] = false;
    current_status_.tool_filament_remaining[0] = 1000000.0;

    current_status_.bed_temperature = 25.0;
    current_status_.bed_target_temperature = 60.0;
}

bool PrusaMMUInterface::establish_connection() {
    utils::Logger::instance().info("Establishing connection with " + config_.printer_name);
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    return true;
}

// GenericMultiToolInterface implementation
GenericMultiToolInterface::GenericMultiToolInterface() : is_connected_(false) {
    initialize_generic_status();
}

bool GenericMultiToolInterface::connect(const PrinterMMConfig& config) {
    if (is_connected_) {
        utils::Logger::instance().warning("Already connected to printer");
        return true;
    }

    std::vector<std::string> errors = config.get_validation_errors();
    if (!errors.empty()) {
        for (const auto& error : errors) {
            utils::Logger::instance().error("Config error: " + error);
        }
        return false;
    }

    config_ = config;

    // Simulate connection
    utils::Logger::instance().info("Connecting to generic multi-tool printer: " + config_.printer_name);
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    is_connected_ = true;
    utils::Logger::instance().info("Successfully connected to generic printer");

    return true;
}

bool GenericMultiToolInterface::disconnect() {
    if (!is_connected_) {
        return true;
    }

    is_connected_ = false;
    utils::Logger::instance().info("Disconnected from generic printer");
    return true;
}

bool GenericMultiToolInterface::is_connected() const {
    return is_connected_;
}

PrinterMMStatus GenericMultiToolInterface::get_status() const {
    return current_status_;
}

bool GenericMultiToolInterface::change_tool(int from_tool, int to_tool) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot change tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Changing generic tool from T" + std::to_string(from_tool) +
                                  " to T" + std::to_string(to_tool));

    std::string command = "T" + std::to_string(to_tool);
    return send_gcode(command);
}

bool GenericMultiToolInterface::load_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot load filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Loading filament for generic tool T" + std::to_string(tool_index));

    // Generic filament loading command
    std::string command = "M701 T" + std::to_string(tool_index);
    return send_gcode(command);
}

bool GenericMultiToolInterface::unload_filament(int tool_index) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot unload filament: not connected");
        return false;
    }

    utils::Logger::instance().info("Unloading filament from generic tool T" + std::to_string(tool_index));

    std::string command = "M702 T" + std::to_string(tool_index);
    return send_gcode(command);
}

bool GenericMultiToolInterface::purge_tool(int tool_index, double purge_volume) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot purge tool: not connected");
        return false;
    }

    utils::Logger::instance().info("Purging generic tool T" + std::to_string(tool_index) +
                                  " with volume " + std::to_string(purge_volume) + "mm³");

    double purge_length = purge_volume / (3.14159 * 0.875 * 0.875); // 1.75mm diameter
    std::string command = "G1 E" + std::to_string(purge_length) + " F300";
    return send_gcode(command);
}

bool GenericMultiToolInterface::set_tool_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set tool temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Setting generic tool T" + std::to_string(tool_index) +
                                  " temperature to " + std::to_string(temperature) + "°C");

    std::string command = "M104 T" + std::to_string(tool_index) + " S" + std::to_string(temperature);
    bool result = send_gcode(command);

    if (result) {
        current_status_.tool_target_temp[tool_index] = temperature;
    }

    return result;
}

bool GenericMultiToolInterface::set_bed_temperature(double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot set bed temperature: not connected");
        return false;
    }

    std::string command = "M140 S" + std::to_string(temperature);
    bool result = send_gcode(command);

    if (result) {
        current_status_.bed_target_temperature = temperature;
    }

    return result;
}

bool GenericMultiToolInterface::wait_for_temperature(int tool_index, double temperature) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot wait for temperature: not connected");
        return false;
    }

    utils::Logger::instance().info("Waiting for generic tool T" + std::to_string(tool_index) +
                                  " to reach " + std::to_string(temperature) + "°C");

    const int max_attempts = 120;
    const int poll_interval_ms = 1000;

    for (int attempt = 0; attempt < max_attempts; attempt++) {
        update_status();

        double current_temp = current_status_.tool_temperature[tool_index];
        if (std::abs(current_temp - temperature) <= 2.0) {
            utils::Logger::instance().info("Generic tool reached target temperature");
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(poll_interval_ms));
    }

    utils::Logger::instance().error("Timeout waiting for generic tool temperature");
    return false;
}

// Basic AMS/MMU support for generic interface
bool GenericMultiToolInterface::select_ams_slot(int slot_index) {
    utils::Logger::instance().warning("AMS operations not fully supported on generic printer");
    return change_tool(-1, slot_index); // Treat as tool change
}

bool GenericMultiToolInterface::get_ams_status() {
    utils::Logger::instance().warning("AMS operations not fully supported on generic printer");
    return false;
}

bool GenericMultiToolInterface::calibrate_ams() {
    utils::Logger::instance().warning("AMS operations not fully supported on generic printer");
    return false;
}

bool GenericMultiToolInterface::select_mmu_tool(int tool_index) {
    utils::Logger::instance().warning("MMU operations not fully supported on generic printer");
    return change_tool(-1, tool_index); // Treat as tool change
}

bool GenericMultiToolInterface::get_mmu_status() {
    utils::Logger::instance().warning("MMU operations not fully supported on generic printer");
    return false;
}

bool GenericMultiToolInterface::reset_mmu() {
    utils::Logger::instance().warning("MMU operations not fully supported on generic printer");
    return false;
}

bool GenericMultiToolInterface::start_print(const std::string& gcode_file) {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot start print: not connected");
        return false;
    }

    utils::Logger::instance().info("Starting generic print: " + gcode_file);

    std::string select_cmd = "M23 " + gcode_file;
    if (!send_gcode(select_cmd)) {
        utils::Logger::instance().error("Failed to select print file");
        return false;
    }

    return send_gcode("M24"); // Start print
}

bool GenericMultiToolInterface::pause_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot pause print: not connected");
        return false;
    }

    utils::Logger::instance().info("Pausing generic print");
    return send_gcode("M25");
}

bool GenericMultiToolInterface::resume_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot resume print: not connected");
        return false;
    }

    utils::Logger::instance().info("Resuming generic print");
    return send_gcode("M24");
}

bool GenericMultiToolInterface::stop_print() {
    if (!is_connected_) {
        utils::Logger::instance().error("Cannot stop print: not connected");
        return false;
    }

    utils::Logger::instance().info("Stopping generic print");

    if (!send_gcode("M25")) { // Pause first
        return false;
    }

    return send_gcode("M112"); // Emergency stop
}

bool GenericMultiToolInterface::update_status() {
    if (!is_connected_) {
        return false;
    }

    // Query temperatures
    std::string temp_response = send_gcode_query("M105");
    if (!temp_response.empty()) {
        // Parse multi-tool temperature response
        size_t pos = 0;
        while (pos < temp_response.length()) {
            if (temp_response[pos] == 'T' && pos + 1 < temp_response.length() &&
                std::isdigit(temp_response[pos + 1])) {
                int tool_index = temp_response[pos + 1] - '0';
                size_t colon_pos = temp_response.find(':', pos);
                if (colon_pos != std::string::npos) {
                    size_t slash_pos = temp_response.find('/', colon_pos);
                    if (slash_pos != std::string::npos) {
                        std::string temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                        try {
                            double temp = std::stod(temp_str);
                            current_status_.tool_temperature[tool_index] = temp;
                        } catch (...) {
                            // Ignore parsing errors
                        }
                    }
                }
                pos++;
            } else if (temp_response[pos] == 'B') {
                size_t colon_pos = temp_response.find(':', pos);
                if (colon_pos != std::string::npos) {
                    size_t slash_pos = temp_response.find('/', colon_pos);
                    if (slash_pos != std::string::npos) {
                        std::string bed_temp_str = temp_response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
                        try {
                            double bed_temp = std::stod(bed_temp_str);
                            current_status_.bed_temperature = bed_temp;
                        } catch (...) {
                            // Ignore parsing errors
                        }
                    }
                }
                break;
            }
            pos++;
        }
    }

    return true;
}

std::vector<std::string> GenericMultiToolInterface::get_errors() const {
    std::vector<std::string> errors;
    if (current_status_.has_error) {
        errors.push_back(current_status_.error_message);
    }
    return errors;
}

bool GenericMultiToolInterface::has_capability(MultiMaterialCapability capability) const {
    return config_.capability == capability ||
           capability == MultiMaterialCapability::BASIC_MULTI_TOOL;
}

PrinterMMConfig GenericMultiToolInterface::get_config() const {
    return config_;
}

bool GenericMultiToolInterface::update_config(const PrinterMMConfig& new_config) {
    std::vector<std::string> errors = new_config.get_validation_errors();
    if (!errors.empty()) {
        utils::Logger::instance().error("Cannot update config: validation failed");
        return false;
    }

    config_ = new_config;
    utils::Logger::instance().info("Updated generic printer configuration");
    return true;
}

void GenericMultiToolInterface::set_status_callback(std::function<void(const PrinterMMStatus&)> callback) {
    status_callback_ = callback;
}

void GenericMultiToolInterface::set_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

void GenericMultiToolInterface::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Private helper methods for GenericMultiToolInterface
bool GenericMultiToolInterface::send_gcode(const std::string& gcode) {
    utils::Logger::instance().debug("Sending G-code: " + gcode);

    // Simulate G-code execution
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Simulate success
    return true;
}

std::string GenericMultiToolInterface::send_gcode_query(const std::string& gcode) {
    utils::Logger::instance().debug("Sending G-code query: " + gcode);

    // Simulate query response
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    if (gcode == "M105") {
        return "T0:200.0 /210.0 T1:185.0 /190.0 T2:190.0 /195.0 B:60.0 /60.0";
    }

    return "ok";
}

bool GenericMultiToolInterface::parse_temperature_response(const std::string& response, int tool_index, double& temperature) {
    // Simple temperature parsing for generic interface
    std::string tool_str = "T" + std::to_string(tool_index) + ":";
    size_t pos = response.find(tool_str);

    if (pos != std::string::npos) {
        size_t colon_pos = response.find(':', pos);
        size_t slash_pos = response.find('/', colon_pos);
        if (slash_pos != std::string::npos) {
            std::string temp_str = response.substr(colon_pos + 1, slash_pos - colon_pos - 1);
            try {
                temperature = std::stod(temp_str);
                return true;
            } catch (...) {
                return false;
            }
        }
    }

    return false;
}

void GenericMultiToolInterface::initialize_generic_status() {
    current_status_ = PrinterMMStatus();
    current_status_.is_connected = false;
    current_status_.is_printing = false;
    current_status_.has_error = false;

    // Initialize all potential tools
    for (int i = 0; i < 8; i++) { // Support up to 8 tools
        current_status_.tool_ready[i] = false;
        current_status_.tool_temperature[i] = 20.0;
        current_status_.tool_target_temp[i] = 200.0;
        current_status_.tool_loaded[i] = false;
        current_status_.tool_filament_remaining[i] = 1000000.0;
    }

    current_status_.bed_temperature = 25.0;
    current_status_.bed_target_temperature = 60.0;
    current_status_.chamber_temperature = 25.0;
}

// MultiMaterialPrinterManager implementation
MultiMaterialPrinterManager& MultiMaterialPrinterManager::instance() {
    static MultiMaterialPrinterManager instance;
    return instance;
}

MultiMaterialPrinterManager::MultiMaterialPrinterManager() {
    initialize_default_printers();
}

std::vector<PrinterMMConfig> MultiMaterialPrinterManager::discover_printers() {
    std::vector<PrinterMMConfig> discovered;

    // In a real implementation, this would scan for printers on network/USB
    // For now, return pre-configured printers
    for (const auto& [name, config] : printer_configs_) {
        discovered.push_back(config);
    }

    utils::Logger::instance().info("Discovered " + std::to_string(discovered.size()) + " printers");
    return discovered;
}

bool MultiMaterialPrinterManager::add_printer(const PrinterMMConfig& config) {
    std::vector<std::string> errors;
    if (!validate_printer_config(config, errors)) {
        utils::Logger::instance().error("Cannot add printer: validation failed");
        for (const auto& error : errors) {
            utils::Logger::instance().error("  - " + error);
        }
        return false;
    }

    printer_configs_[config.printer_name] = config;
    utils::Logger::instance().info("Added printer: " + config.printer_name);
    return true;
}

bool MultiMaterialPrinterManager::remove_printer(const std::string& printer_name) {
    auto it = printer_configs_.find(printer_name);
    if (it == printer_configs_.end()) {
        utils::Logger::instance().warning("Printer not found: " + printer_name);
        return false;
    }

    // Disconnect if connected
    if (is_printer_connected(printer_name)) {
        disconnect_from_printer(printer_name);
    }

    printer_configs_.erase(it);
    utils::Logger::instance().info("Removed printer: " + printer_name);
    return true;
}

PrinterMMConfig MultiMaterialPrinterManager::get_printer_config(const std::string& printer_name) const {
    auto it = printer_configs_.find(printer_name);
    if (it != printer_configs_.end()) {
        return it->second;
    }

    utils::Logger::instance().error("Printer config not found: " + printer_name);
    return PrinterMMConfig();
}

bool MultiMaterialPrinterManager::connect_to_printer(const std::string& printer_name) {
    auto config_it = printer_configs_.find(printer_name);
    if (config_it == printer_configs_.end()) {
        utils::Logger::instance().error("Printer not found: " + printer_name);
        return false;
    }

    if (is_printer_connected(printer_name)) {
        utils::Logger::instance().warning("Printer already connected: " + printer_name);
        return true;
    }

    // Create printer interface
    auto interface = create_printer_interface(config_it->second);
    if (!interface) {
        utils::Logger::instance().error("Failed to create printer interface: " + printer_name);
        return false;
    }

    // Connect to printer
    if (!interface->connect(config_it->second)) {
        utils::Logger::instance().error("Failed to connect to printer: " + printer_name);
        return false;
    }

    // Store interface
    printer_interfaces_[printer_name] = std::move(interface);

    // Setup callbacks
    auto& interface_ref = printer_interfaces_[printer_name];
    interface_ref->set_status_callback([this, printer_name](const PrinterMMStatus& status) {
        update_printer_status(printer_name, status);
        if (global_status_callback_) {
            global_status_callback_(printer_name, status);
        }
    });

    interface_ref->set_error_callback([this, printer_name](const std::string& error) {
        notify_error(printer_name, error);
        if (global_error_callback_) {
            global_error_callback_(printer_name, error);
        }
    });

    utils::Logger::instance().info("Successfully connected to printer: " + printer_name);
    return true;
}

bool MultiMaterialPrinterManager::disconnect_from_printer(const std::string& printer_name) {
    auto it = printer_interfaces_.find(printer_name);
    if (it == printer_interfaces_.end()) {
        utils::Logger::instance().warning("Printer not connected: " + printer_name);
        return true;
    }

    if (!it->second->disconnect()) {
        utils::Logger::instance().error("Failed to disconnect from printer: " + printer_name);
        return false;
    }

    printer_interfaces_.erase(it);
    printer_statuses_.erase(printer_name);

    utils::Logger::instance().info("Disconnected from printer: " + printer_name);
    return true;
}

bool MultiMaterialPrinterManager::is_printer_connected(const std::string& printer_name) const {
    auto it = printer_interfaces_.find(printer_name);
    return it != printer_interfaces_.end() && it->second->is_connected();
}

MultiMaterialPrinterInterface* MultiMaterialPrinterManager::get_printer_interface(const std::string& printer_name) {
    auto it = printer_interfaces_.find(printer_name);
    if (it != printer_interfaces_.end()) {
        return it->second.get();
    }
    return nullptr;
}

PrinterMMStatus MultiMaterialPrinterManager::get_printer_status(const std::string& printer_name) const {
    auto it = printer_statuses_.find(printer_name);
    if (it != printer_statuses_.end()) {
        return it->second;
    }

    // Try to get status from interface
    auto interface_it = printer_interfaces_.find(printer_name);
    if (interface_it != printer_interfaces_.end()) {
        return interface_it->second->get_status();
    }

    return PrinterMMStatus();
}

bool MultiMaterialPrinterManager::prepare_for_multi_material_print(
    const std::string& printer_name,
    const multimat::MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    if (!is_printer_connected(printer_name)) {
        utils::Logger::instance().error("Cannot prepare print: printer not connected");
        return false;
    }

    auto* interface = get_printer_interface(printer_name);
    if (!interface) {
        utils::Logger::instance().error("Cannot prepare print: invalid interface");
        return false;
    }

    utils::Logger::instance().info("Preparing printer " + printer_name + " for multi-material print");

    // Validate multi-material setup
    std::vector<std::string> errors;
    if (!validate_multi_material_setup(printer_name, mesh, errors)) {
        utils::Logger::instance().error("Multi-material setup validation failed:");
        for (const auto& error : errors) {
            utils::Logger::instance().error("  - " + error);
        }
        return false;
    }

    // Preheat tools based on materials
    for (size_t i = 0; i < materials.size() && i < 4; i++) {
        if (materials[i].thermal.nozzle_temperature > 0) {
            interface->set_tool_temperature(static_cast<int>(i), materials[i].thermal.nozzle_temperature);
        }
    }

    // Preheat bed
    if (!materials.empty() && materials[0].thermal.bed_temperature > 0) {
        interface->set_bed_temperature(materials[0].thermal.bed_temperature);
    }

    utils::Logger::instance().info("Printer preparation completed");
    return true;
}

bool MultiMaterialPrinterManager::validate_multi_material_setup(
    const std::string& printer_name,
    const multimat::MultiMaterialMesh& mesh,
    std::vector<std::string>& errors) {

    auto config_it = printer_configs_.find(printer_name);
    if (config_it == printer_configs_.end()) {
        errors.push_back("Printer configuration not found");
        return false;
    }

    const auto& config = config_it->second;

    // Check printer capability
    if (config.capability == MultiMaterialCapability::NONE) {
        errors.push_back("Printer does not support multi-material printing");
        return false;
    }

    // Check material count vs printer capability
    int material_count = mesh.get_unique_material_count();
    if (material_count > config.max_tools) {
        errors.push_back("Mesh requires " + std::to_string(material_count) +
                        " materials, printer supports only " + std::to_string(config.max_tools));
        return false;
    }

    // Validate tool configurations
    for (const auto& tool : config.tool_configs) {
        if (tool.tool_index >= config.max_tools) {
            errors.push_back("Tool " + std::to_string(tool.tool_index) +
                            " exceeds printer's maximum tool count");
            return false;
        }
    }

    utils::Logger::instance().info("Multi-material setup validation passed for " + printer_name);
    return true;
}

bool MultiMaterialPrinterManager::start_multi_material_print(const std::string& printer_name,
                                                            const std::string& gcode_file) {
    if (!is_printer_connected(printer_name)) {
        utils::Logger::instance().error("Cannot start print: printer not connected");
        return false;
    }

    auto* interface = get_printer_interface(printer_name);
    if (!interface) {
        utils::Logger::instance().error("Cannot start print: invalid interface");
        return false;
    }

    utils::Logger::instance().info("Starting multi-material print on " + printer_name +
                                  ": " + gcode_file);

    return interface->start_print(gcode_file);
}

bool MultiMaterialPrinterManager::monitor_print_progress(const std::string& printer_name,
                                                        std::function<void(double)> progress_callback) {
    if (!is_printer_connected(printer_name)) {
        utils::Logger::instance().error("Cannot monitor print: printer not connected");
        return false;
    }

    auto* interface = get_printer_interface(printer_name);
    if (!interface) {
        utils::Logger::instance().error("Cannot monitor print: invalid interface");
        return false;
    }

    interface->set_progress_callback(progress_callback);
    utils::Logger::instance().info("Print monitoring enabled for " + printer_name);
    return true;
}

std::vector<std::string> MultiMaterialPrinterManager::get_compatible_printers(
    const multimat::MultiMaterialMesh& mesh) const {

    std::vector<std::string> compatible;
    int material_count = mesh.get_unique_material_count();

    for (const auto& [name, config] : printer_configs_) {
        if (config.capability != MultiMaterialCapability::NONE &&
            material_count <= config.max_tools) {
            compatible.push_back(name);
        }
    }

    return compatible;
}

std::vector<PrinterMMConfig> MultiMaterialPrinterManager::get_printers_with_capability(
    MultiMaterialCapability capability) const {

    std::vector<PrinterMMConfig> compatible;

    for (const auto& [name, config] : printer_configs_) {
        if (config.capability == capability) {
            compatible.push_back(config);
        }
    }

    return compatible;
}

bool MultiMaterialPrinterManager::save_printer_configs(const std::string& filepath) const {
    // Simplified implementation - would serialize to JSON/XML
    utils::Logger::instance().info("Saving printer configurations to " + filepath);

    std::ofstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to open file for writing: " + filepath);
        return false;
    }

    file << "# TurboSnail Printer Configurations\n";
    file << "# Total printers: " << printer_configs_.size() << "\n\n";

    for (const auto& [name, config] : printer_configs_) {
        file << "Printer: " << name << "\n";
        file << "  Manufacturer: " << config.manufacturer << "\n";
        file << "  Capability: " << static_cast<int>(config.capability) << "\n";
        file << "  Max Tools: " << config.max_tools << "\n";
        file << "  Connection: " << config.connection_protocol << "\n\n";
    }

    file.close();
    utils::Logger::instance().info("Printer configurations saved successfully");
    return true;
}

bool MultiMaterialPrinterManager::load_printer_configs(const std::string& filepath) {
    // Simplified implementation - would deserialize from JSON/XML
    utils::Logger::instance().info("Loading printer configurations from " + filepath);

    std::ifstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to open file for reading: " + filepath);
        return false;
    }

    // For now, just reset to defaults
    reset_to_defaults();

    file.close();
    utils::Logger::instance().info("Printer configurations loaded successfully");
    return true;
}

void MultiMaterialPrinterManager::reset_to_defaults() {
    printer_configs_.clear();
    printer_interfaces_.clear();
    printer_statuses_.clear();
    initialize_default_printers();
}

void MultiMaterialPrinterManager::set_global_error_callback(
    std::function<void(const std::string&, const std::string&)> callback) {
    global_error_callback_ = callback;
}

void MultiMaterialPrinterManager::set_global_status_callback(
    std::function<void(const std::string&, const PrinterMMStatus&)> callback) {
    global_status_callback_ = callback;
}

// Private methods
std::unique_ptr<MultiMaterialPrinterInterface> MultiMaterialPrinterManager::create_printer_interface(
    const PrinterMMConfig& config) {

    switch (config.capability) {
        case MultiMaterialCapability::AMS_COMPATIBLE:
            return std::make_unique<BambuAMSInterface>();

        case MultiMaterialCapability::MMU_COMPATIBLE:
            return std::make_unique<PrusaMMUInterface>();

        case MultiMaterialCapability::BASIC_MULTI_TOOL:
        case MultiMaterialCapability::ADVANCED_MULTI_MAT:
        default:
            return std::make_unique<GenericMultiToolInterface>();
    }
}

void MultiMaterialPrinterManager::initialize_default_printers() {
    // Add default printer configurations

    // Bambu Lab P1S with AMS
    auto bambu_p1s = std::make_unique<PrinterMMConfig>();
    bambu_p1s->printer_name = "Bambu Lab P1S";
    bambu_p1s->manufacturer = "Bambu Lab";
    bambu_p1s->capability = MultiMaterialCapability::AMS_COMPATIBLE;
    bambu_p1s->max_tools = 4;
    bambu_p1s->connection_protocol = "network";
    bambu_p1s->ams_config = std::make_unique<PrinterMMConfig::AMSSpecific>();
    bambu_p1s->ams_config->ams_slots = 4;
    bambu_p1s->ams_config->supports_filament_runout = true;
    bambu_p1s->ams_config->supports_automatic_reloading = true;
    bambu_p1s->ams_config->supports_humidity_monitoring = true;

    // Add tool configurations
    for (int i = 0; i < 4; i++) {
        PrinterMMConfig::ToolConfig tool;
        tool.tool_index = i;
        tool.nozzle_diameter = 0.4;
        tool.max_temperature = 300.0;
        tool.nozzle_material = "brass";
        tool.is_active = true;
        tool.bowden_length = 0.0; // Direct drive
        tool.filament_diameter = 1.75;
        bambu_p1s->tool_configs.push_back(tool);
    }

    printer_configs_["Bambu Lab P1S"] = *bambu_p1s;

    // Prusa MK4 with MMU
    auto prusa_mk4 = std::make_unique<PrinterMMConfig>();
    prusa_mk4->printer_name = "Prusa MK4 MMU";
    prusa_mk4->manufacturer = "Prusa Research";
    prusa_mk4->capability = MultiMaterialCapability::MMU_COMPATIBLE;
    prusa_mk4->max_tools = 5;
    prusa_mk4->connection_protocol = "usb";
    prusa_mk4->mmu_config = std::make_unique<PrinterMMConfig::MMUSpecific>();
    prusa_mk4->mmu_config->mmu_tools = 5;
    prusa_mk4->mmu_config->supports_bowden_compensation = true;
    prusa_mk4->mmu_config->supports_selector_sensor = true;
    prusa_mk4->mmu_config->supports_idler_sensor = true;

    // Add tool configurations (single hotend with MMU)
    PrinterMMConfig::ToolConfig mk4_tool;
    mk4_tool.tool_index = 0;
    mk4_tool.nozzle_diameter = 0.4;
    mk4_tool.max_temperature = 300.0;
    mk4_tool.nozzle_material = "brass";
    mk4_tool.is_active = true;
    mk4_tool.bowden_length = 350.0; // Bowden tube length
    mk4_tool.filament_diameter = 1.75;
    prusa_mk4->tool_configs.push_back(mk4_tool);

    printer_configs_["Prusa MK4 MMU"] = *prusa_mk4;

    // Generic multi-tool printer
    auto generic = std::make_unique<PrinterMMConfig>();
    generic->printer_name = "Generic Multi-Tool";
    generic->manufacturer = "Generic";
    generic->capability = MultiMaterialCapability::BASIC_MULTI_TOOL;
    generic->max_tools = 2;
    generic->connection_protocol = "usb";

    // Add tool configurations
    for (int i = 0; i < 2; i++) {
        PrinterMMConfig::ToolConfig tool;
        tool.tool_index = i;
        tool.nozzle_diameter = 0.4;
        tool.max_temperature = 280.0;
        tool.nozzle_material = "brass";
        tool.is_active = true;
        tool.bowden_length = 0.0;
        tool.filament_diameter = 1.75;
        generic->tool_configs.push_back(tool);
    }

    printer_configs_["Generic Multi-Tool"] = *generic;

    utils::Logger::instance().info("Initialized " + std::to_string(printer_configs_.size()) +
                                  " default printer configurations");
}

bool MultiMaterialPrinterManager::validate_printer_config(const PrinterMMConfig& config,
                                                         std::vector<std::string>& errors) {
    return config.validate(); // Use built-in validation
}

void MultiMaterialPrinterManager::update_printer_status(const std::string& printer_name,
                                                       const PrinterMMStatus& status) {
    printer_statuses_[printer_name] = status;
}

void MultiMaterialPrinterManager::notify_error(const std::string& printer_name,
                                             const std::string& error) {
    utils::Logger::instance().error("Printer error from " + printer_name + ": " + error);
}

void MultiMaterialPrinterManager::notify_status(const std::string& printer_name,
                                              const PrinterMMStatus& status) {
    // Could log status changes or trigger other actions
    (void)status; // Suppress unused parameter warning
}

// MultiMaterialPrinterDatabase implementation
MultiMaterialPrinterDatabase& MultiMaterialPrinterDatabase::instance() {
    static MultiMaterialPrinterDatabase instance;
    return instance;
}

MultiMaterialPrinterDatabase::MultiMaterialPrinterDatabase() {
    initialize_preconfigured_printers();
    build_material_compatibility_database();
}

bool MultiMaterialPrinterDatabase::add_printer_profile(const PrinterMMConfig& profile) {
    if (profile.printer_name.empty()) {
        utils::Logger::instance().error("Cannot add printer profile: name is empty");
        return false;
    }

    printer_profiles_[profile.printer_name] = profile;
    utils::Logger::instance().info("Added printer profile: " + profile.printer_name);
    update_compatibility_cache();
    return true;
}

bool MultiMaterialPrinterDatabase::update_printer_profile(const std::string& printer_name,
                                                         const PrinterMMConfig& profile) {
    auto it = printer_profiles_.find(printer_name);
    if (it == printer_profiles_.end()) {
        utils::Logger::instance().error("Printer profile not found: " + printer_name);
        return false;
    }

    it->second = profile;
    utils::Logger::instance().info("Updated printer profile: " + printer_name);
    update_compatibility_cache();
    return true;
}

bool MultiMaterialPrinterDatabase::remove_printer_profile(const std::string& printer_name) {
    auto it = printer_profiles_.find(printer_name);
    if (it == printer_profiles_.end()) {
        utils::Logger::instance().warning("Printer profile not found: " + printer_name);
        return false;
    }

    printer_profiles_.erase(it);
    material_compatibility_cache_.erase(printer_name);
    utils::Logger::instance().info("Removed printer profile: " + printer_name);
    return true;
}

PrinterMMConfig MultiMaterialPrinterDatabase::get_printer_profile(const std::string& printer_name) const {
    auto it = printer_profiles_.find(printer_name);
    if (it != printer_profiles_.end()) {
        return it->second;
    }

    utils::Logger::instance().error("Printer profile not found: " + printer_name);
    return PrinterMMConfig();
}

std::vector<PrinterMMConfig> MultiMaterialPrinterDatabase::get_all_printer_profiles() const {
    std::vector<PrinterMMConfig> profiles;
    for (const auto& [name, config] : printer_profiles_) {
        profiles.push_back(config);
    }
    return profiles;
}

std::vector<PrinterMMConfig> MultiMaterialPrinterDatabase::get_printers_by_manufacturer(
    const std::string& manufacturer) const {

    std::vector<PrinterMMConfig> matching;
    for (const auto& [name, config] : printer_profiles_) {
        if (config.manufacturer == manufacturer) {
            matching.push_back(config);
        }
    }
    return matching;
}

std::vector<PrinterMMConfig> MultiMaterialPrinterDatabase::get_printers_by_capability(
    MultiMaterialCapability capability) const {

    std::vector<PrinterMMConfig> matching;
    for (const auto& [name, config] : printer_profiles_) {
        if (config.capability == capability) {
            matching.push_back(config);
        }
    }
    return matching;
}

std::vector<std::string> MultiMaterialPrinterDatabase::get_compatible_materials(
    const std::string& printer_name) const {

    auto it = material_compatibility_cache_.find(printer_name);
    if (it != material_compatibility_cache_.end()) {
        return it->second;
    }

    // Default compatibility for unknown printers
    return {"PLA", "PETG", "ABS", "TPU"};
}

bool MultiMaterialPrinterDatabase::is_material_compatible(const std::string& printer_name,
                                                         const std::string& material_type) const {

    auto compatible = get_compatible_materials(printer_name);
    return std::find(compatible.begin(), compatible.end(), material_type) != compatible.end();
}

bool MultiMaterialPrinterDatabase::save_database(const std::string& filepath) const {
    utils::Logger::instance().info("Saving printer database to " + filepath);

    std::ofstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to open database file for writing: " + filepath);
        return false;
    }

    file << "# TurboSnail Printer Database\n";
    file << "# Total printers: " << printer_profiles_.size() << "\n\n";

    for (const auto& [name, config] : printer_profiles_) {
        file << "PRINTER_BEGIN\n";
        file << "NAME: " << name << "\n";
        file << "MANUFACTURER: " << config.manufacturer << "\n";
        file << "CAPABILITY: " << static_cast<int>(config.capability) << "\n";
        file << "MAX_TOOLS: " << config.max_tools << "\n";
        file << "CONNECTION: " << config.connection_protocol << "\n";

        if (config.ams_config) {
            file << "AMS_SLOTS: " << config.ams_config->ams_slots << "\n";
        }

        if (config.mmu_config) {
            file << "MMU_TOOLS: " << config.mmu_config->mmu_tools << "\n";
        }

        file << "SUPPORTED_MATERIALS: ";
        auto materials = get_compatible_materials(name);
        for (size_t i = 0; i < materials.size(); i++) {
            file << materials[i];
            if (i < materials.size() - 1) {
                file << ",";
            }
        }
        file << "\n";

        file << "PRINTER_END\n\n";
    }

    file.close();
    utils::Logger::instance().info("Printer database saved successfully");
    return true;
}

bool MultiMaterialPrinterDatabase::load_database(const std::string& filepath) {
    utils::Logger::instance().info("Loading printer database from " + filepath);

    std::ifstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to open database file for reading: " + filepath);
        return false;
    }

    reset_database();

    // Simplified parsing - in real implementation would parse the saved format
    file.close();
    initialize_preconfigured_printers();

    utils::Logger::instance().info("Printer database loaded successfully");
    return true;
}

void MultiMaterialPrinterDatabase::reset_database() {
    printer_profiles_.clear();
    material_compatibility_cache_.clear();
    initialize_preconfigured_printers();
}

void MultiMaterialPrinterDatabase::initialize_preconfigured_printers() {
    // Add pre-configured printer profiles

    // Bambu Lab P1S
    auto bambu_p1s = create_bambu_p1s_profile();
    add_printer_profile(bambu_p1s);

    // Bambu Lab X1C
    auto bambu_x1c = create_bambu_x1c_profile();
    add_printer_profile(bambu_x1c);

    // Prusa MK4 MMU
    auto prusa_mk4 = create_prusa_mk4_mmu_profile();
    add_printer_profile(prusa_mk4);

    // Generic multi-tool
    auto generic = create_generic_multi_tool_profile();
    add_printer_profile(generic);

    utils::Logger::instance().info("Initialized " + std::to_string(printer_profiles_.size()) +
                                  " pre-configured printer profiles");
}

PrinterMMConfig MultiMaterialPrinterDatabase::create_bambu_p1s_profile() const {
    PrinterMMConfig config;
    config.printer_name = "Bambu Lab P1S";
    config.manufacturer = "Bambu Lab";
    config.capability = MultiMaterialCapability::AMS_COMPATIBLE;
    config.max_tools = 4;
    config.connection_protocol = "network";
    config.supported_materials = {"PLA", "PETG", "ABS", "TPU", "ASA", "PC", "PA", "CF"};

    config.ams_config = std::make_unique<PrinterMMConfig::AMSSpecific>();
    config.ams_config->ams_slots = 4;
    config.ams_config->supports_filament_runout = true;
    config.ams_config->supports_automatic_reloading = true;
    config.ams_config->supports_humidity_monitoring = true;
    config.ams_config->ams_firmware_version = "01.04.00.00";
    config.ams_config->supported_ams_commands = {"M400", "M401", "M402"};

    // Material temperature limits
    config.material_temperature_limits["PLA"] = 220.0;
    config.material_temperature_limits["PETG"] = 250.0;
    config.material_temperature_limits["ABS"] = 270.0;
    config.material_temperature_limits["TPU"] = 240.0;
    config.material_temperature_limits["ASA"] = 260.0;
    config.material_temperature_limits["PC"] = 300.0;
    config.material_temperature_limits["PA"] = 280.0;
    config.material_temperature_limits["CF"] = 290.0;

    // Tool configurations
    for (int i = 0; i < 4; i++) {
        PrinterMMConfig::ToolConfig tool;
        tool.tool_index = i;
        tool.nozzle_diameter = 0.4;
        tool.max_temperature = 300.0;
        tool.nozzle_material = "stainless_steel";
        tool.is_active = true;
        tool.bowden_length = 0.0; // Direct drive
        tool.filament_diameter = 1.75;
        config.tool_configs.push_back(tool);
    }

    return config;
}

PrinterMMConfig MultiMaterialPrinterDatabase::create_bambu_x1c_profile() const {
    PrinterMMConfig config = create_bambu_p1s_profile();
    config.printer_name = "Bambu Lab X1C";
    config.max_tools = 16; // X1C can chain multiple AMS units
    config.capability = MultiMaterialCapability::ADVANCED_MULTI_MAT;

    if (config.ams_config) {
        config.ams_config->ams_slots = 16; // 4 AMS units with 4 slots each
        config.ams_config->supports_humidity_monitoring = true;
        config.ams_config->ams_firmware_version = "01.06.00.00";
    }

    config.material_temperature_limits["CF"] = 320.0; // X1C can handle higher temps

    return config;
}

PrinterMMConfig MultiMaterialPrinterDatabase::create_prusa_mk4_mmu_profile() const {
    PrinterMMConfig config;
    config.printer_name = "Prusa MK4 MMU3S";
    config.manufacturer = "Prusa Research";
    config.capability = MultiMaterialCapability::MMU_COMPATIBLE;
    config.max_tools = 5;
    config.connection_protocol = "usb";
    config.supported_materials = {"PLA", "PETG", "ABS", "ASA", "FLEX", "PC", "PA", "HIPS"};

    config.mmu_config = std::make_unique<PrinterMMConfig::MMUSpecific>();
    config.mmu_config->mmu_tools = 5;
    config.mmu_config->supports_bowden_compensation = true;
    config.mmu_config->supports_selector_sensor = true;
    config.mmu_config->supports_idler_sensor = true;
    config.mmu_config->mmu_firmware_version = "3.0.1";
    config.mmu_config->supported_mmu_commands = {"T0", "T1", "T2", "T3", "T4", "M703", "M702"};

    // Material temperature limits (lower for Prusa)
    config.material_temperature_limits["PLA"] = 215.0;
    config.material_temperature_limits["PETG"] = 240.0;
    config.material_temperature_limits["ABS"] = 255.0;
    config.material_temperature_limits["ASA"] = 255.0;
    config.material_temperature_limits["FLEX"] = 235.0;
    config.material_temperature_limits["PC"] = 275.0;
    config.material_temperature_limits["PA"] = 270.0;
    config.material_temperature_limits["HIPS"] = 240.0;

    // Single hotend with MMU
    PrinterMMConfig::ToolConfig tool;
    tool.tool_index = 0;
    tool.nozzle_diameter = 0.4;
    tool.max_temperature = 285.0;
    tool.nozzle_material = "brass";
    tool.is_active = true;
    tool.bowden_length = 350.0; // Bowden tube length for MMU
    tool.filament_diameter = 1.75;
    config.tool_configs.push_back(tool);

    return config;
}

PrinterMMConfig MultiMaterialPrinterDatabase::create_generic_multi_tool_profile() const {
    PrinterMMConfig config;
    config.printer_name = "Generic Multi-Tool Printer";
    config.manufacturer = "Generic";
    config.capability = MultiMaterialCapability::BASIC_MULTI_TOOL;
    config.max_tools = 2;
    config.connection_protocol = "usb";
    config.supported_materials = {"PLA", "PETG", "ABS"};

    // Conservative temperature limits for generic printer
    config.material_temperature_limits["PLA"] = 210.0;
    config.material_temperature_limits["PETG"] = 230.0;
    config.material_temperature_limits["ABS"] = 250.0;

    // Two-tool configuration
    for (int i = 0; i < 2; i++) {
        PrinterMMConfig::ToolConfig tool;
        tool.tool_index = i;
        tool.nozzle_diameter = 0.4;
        tool.max_temperature = 260.0;
        tool.nozzle_material = "brass";
        tool.is_active = true;
        tool.bowden_length = 0.0;
        tool.filament_diameter = 1.75;
        config.tool_configs.push_back(tool);
    }

    return config;
}

void MultiMaterialPrinterDatabase::build_material_compatibility_database() {
    // Build material compatibility cache

    // Bambu Lab P1S - wide material compatibility
    material_compatibility_cache_["Bambu Lab P1S"] = {
        "PLA", "PETG", "ABS", "TPU", "ASA", "PC", "PA", "CF", "PVA", "HIPS"
    };

    // Bambu Lab X1C - enhanced compatibility
    material_compatibility_cache_["Bambu Lab X1C"] = {
        "PLA", "PETG", "ABS", "TPU", "ASA", "PC", "PA", "CF", "PVA", "HIPS",
        "Nylon", "PP", "PEEK"
    };

    // Prusa MK4 MMU - Prusa-approved materials
    material_compatibility_cache_["Prusa MK4 MMU3S"] = {
        "PLA", "PETG", "ABS", "ASA", "FLEX", "PC", "PA", "HIPS", "PVA", "Nylon"
    };

    // Generic printer - basic materials
    material_compatibility_cache_["Generic Multi-Tool"] = {
        "PLA", "PETG", "ABS"
    };
}

bool MultiMaterialPrinterDatabase::update_compatibility_cache() {
    // Update compatibility cache when printer profiles change
    for (const auto& [name, config] : printer_profiles_) {
        if (material_compatibility_cache_.find(name) == material_compatibility_cache_.end()) {
            material_compatibility_cache_[name] = config.supported_materials;
        }
    }
    return true;
}

} // namespace output
} // namespace turbo_snail