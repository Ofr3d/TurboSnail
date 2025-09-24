#include "bambu_protocol.hpp"
#include "../../../../src/utils/logging.hpp"
#include <sstream>
#include <thread>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <random>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail::printer::protocols {

BambuProtocol::BambuProtocol(const PrinterInfo& printer_info)
    : printer_info_(printer_info), connection_status_(PrinterConnectionStatus::DISCONNECTED),
      timeout_(30), verbose_logging_(false), monitoring_(false), running_(false) {

    // Initialize Bambu-specific data
    bambu_info_ = BambuPrinterInfo();
    bambu_info_.dev_id = printer_info.device_id;
    bambu_info_.name = printer_info.name;
    bambu_info_.ip = printer_info.ip_address;

    // Setup base URL and headers
    base_url_ = "http://" + printer_info.ip_address;
    headers_["Content-Type"] = "application/json";
    headers_["User-Agent"] = "TurboSnail/1.0";

    utils::Logger::instance().info("BambuProtocol initialized for printer: " + printer_info.name);
}

BambuProtocol::~BambuProtocol() {
    disconnect();
}

bool BambuProtocol::connect() {
    if (is_connected()) {
        utils::Logger::instance().warning("Already connected to Bambu printer");
        return true;
    }

    utils::Logger::instance().info("Connecting to Bambu printer at " + printer_info_.ip_address);

    // Test connection with basic endpoint
    std::string response = send_http_request("/printer");
    if (response.empty()) {
        utils::Logger::instance().error("Failed to connect to Bambu printer");
        return false;
    }

    // Parse response to verify it's a Bambu printer
    try {
        json j = json::parse(response);
        if (j.contains("print") || j.contains("printer")) {
            connection_status_ = PrinterConnectionStatus::CONNECTED;

            // Get printer information
            get_bambu_printer_info(bambu_info_);

            // Authenticate if access code is provided
            if (!access_code_.empty()) {
                authenticate();
            }

            utils::Logger::instance().info("Successfully connected to Bambu printer: " + bambu_info_.product_name);
            emit_status_event(PrinterConnectionStatus::CONNECTED, "Connected to Bambu printer");
            return true;
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Invalid response from Bambu printer: " + std::string(e.what()));
    }

    connection_status_ = PrinterConnectionStatus::ERROR;
    return false;
}

void BambuProtocol::disconnect() {
    if (!is_connected()) {
        return;
    }

    utils::Logger::instance().info("Disconnecting from Bambu printer");

    stop_monitoring();
    disconnect_websocket();

    connection_status_ = PrinterConnectionStatus::DISCONNECTED;
    emit_status_event(PrinterConnectionStatus::DISCONNECTED, "Disconnected from Bambu printer");
}

bool BambuProtocol::is_connected() const {
    return connection_status_ == PrinterConnectionStatus::CONNECTED;
}

PrinterConnectionStatus BambuProtocol::get_connection_status() const {
    return connection_status_;
}

bool BambuProtocol::get_printer_info(PrinterInfo& info) {
    if (!is_connected()) {
        return false;
    }

    BambuPrinterInfo bambu_info;
    if (get_bambu_printer_info(bambu_info)) {
        info.device_id = bambu_info.dev_id;
        info.name = bambu_info.name;
        info.ip_address = bambu_info.ip;
        info.is_connected = bambu_info.online;
        return true;
    }

    return false;
}

bool BambuProtocol::get_capabilities(PrinterCapabilities& caps) {
    if (!is_connected()) {
        return false;
    }

    // Get Bambu-specific capabilities
    caps.supports_multi_material = is_ams_attached();
    caps.supports_timelapse = true;
    caps.supports_camera = true;
    caps.supports_remote_control = true;
    caps.max_tools = is_ams_attached() ? 16 : 1; // AMS supports up to 16 filaments

    return true;
}

bool BambuProtocol::get_current_status(std::map<std::string, std::string>& status) {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer");
        json j = json::parse(response);

        // Extract status information
        if (j.contains("print")) {
            auto print_info = j["print"];
            status["state"] = print_info.value("state", "unknown");
            status["filename"] = print_info.value("filename", "");
            status["progress"] = std::to_string(print_info.value("progress", 0.0));
        }

        if (j.contains("printer")) {
            auto printer_info = j["printer"];
            status["bed_temp"] = std::to_string(printer_info.value("bed_temp", 0.0));
            status["nozzle_temp"] = std::to_string(printer_info.value("nozzle_temp", 0.0));
            status["chamber_temp"] = std::to_string(printer_info.value("chamber_temp", 0.0));
        }

        return true;
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to parse printer status: " + std::string(e.what()));
    }

    return false;
}

// Print operations
bool BambuProtocol::send_print_job(const PrintJob& job, ProgressCallback progress) {
    if (!is_connected()) {
        return false;
    }

    utils::Logger::instance().info("Sending print job: " + job.file_path);

    // Upload G-code file first
    if (!upload_gcode_file(job.file_path, job.file_name, progress)) {
        utils::Logger::instance().error("Failed to upload G-code file");
        return false;
    }

    // Start print
    return start_print();
}

bool BambuProtocol::start_print() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "start"}
        };

        std::string response = send_http_request("/printer/print", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("Print started successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to start print: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::pause_print() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "pause"}
        };

        std::string response = send_http_request("/printer/print", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("Print paused successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to pause print: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::resume_print() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "resume"}
        };

        std::string response = send_http_request("/printer/print", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("Print resumed successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to resume print: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::cancel_print() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "stop"}
        };

        std::string response = send_http_request("/printer/print", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("Print cancelled successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to cancel print: " + std::string(e.what()));
    }

    return false;
}

// File operations
bool BambuProtocol::upload_gcode_file(const std::string& local_path, const std::string& remote_name, ProgressCallback progress) {
    if (!is_connected()) {
        return false;
    }

    utils::Logger::instance().info("Uploading G-code file: " + local_path);

    // Read local file
    std::ifstream file(local_path, std::ios::binary);
    if (!file.is_open()) {
        utils::Logger::instance().error("Failed to open local file: " + local_path);
        return false;
    }

    // Get file size
    file.seekg(0, std::ios::end);
    size_t file_size = file.tellg();
    file.seekg(0, std::ios::beg);

    // Read file content
    std::vector<char> file_data(file_size);
    file.read(file_data.data(), file_size);
    file.close();

    // Send upload request (simplified - real implementation would use multipart/form-data)
    try {
        json request = {
            {"filename", remote_name},
            {"size", file_size},
            {"data", std::string(file_data.begin(), file_data.end())}
        };

        std::string response = send_http_request("/printer/upload", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("File uploaded successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to upload file: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::delete_remote_file(const std::string& remote_name) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"filename", remote_name}
        };

        std::string response = send_http_request("/printer/delete", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.value("success", false)) {
                utils::Logger::instance().info("File deleted successfully");
                return true;
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to delete file: " + std::string(e.what()));
    }

    return false;
}

std::vector<std::string> BambuProtocol::list_remote_files() {
    std::vector<std::string> files;

    if (!is_connected()) {
        return files;
    }

    try {
        std::string response = send_http_request("/printer/files");
        if (!response.empty()) {
            json result = json::parse(response);
            if (result.contains("files")) {
                for (const auto& file : result["files"]) {
                    files.push_back(file.value("name", ""));
                }
            }
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to list files: " + std::string(e.what()));
    }

    return files;
}

// Control operations
bool BambuProtocol::home_printer() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "home"}
        };

        std::string response = send_http_request("/printer/command", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to home printer: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::heat_bed(float temperature) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "heat_bed"},
            {"temperature", temperature}
        };

        std::string response = send_http_request("/printer/command", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to heat bed: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::heat_nozzle(float temperature) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "heat_nozzle"},
            {"temperature", temperature}
        };

        std::string response = send_http_request("/printer/command", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to heat nozzle: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::load_filament() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "load_filament"}
        };

        std::string response = send_http_request("/printer/command", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to load filament: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::unload_filament() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "unload_filament"}
        };

        std::string response = send_http_request("/printer/command", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to unload filament: " + std::string(e.what()));
    }

    return false;
}

// Calibration operations
bool BambuProtocol::start_bed_leveling() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "bed_leveling"}
        };

        std::string response = send_http_request("/printer/calibrate", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to start bed leveling: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::start_vibration_calibration() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "vibration_calibration"}
        };

        std::string response = send_http_request("/printer/calibrate", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to start vibration calibration: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::start_flow_calibration() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "flow_calibration"}
        };

        std::string response = send_http_request("/printer/calibrate", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to start flow calibration: " + std::string(e.what()));
    }

    return false;
}

// Callbacks
void BambuProtocol::set_status_callback(StatusCallback callback) {
    status_callback_ = callback;
}

void BambuProtocol::set_print_status_callback(PrintStatusCallback callback) {
    print_status_callback_ = callback;
}

// Error handling
bool BambuProtocol::auto_reconnect_enabled() const {
    return true; // Bambu protocol supports auto-reconnect
}

void BambuProtocol::enable_auto_reconnect(bool enable) {
    // Auto-reconnect is always enabled for Bambu printers
    (void)enable; // Suppress unused warning
}

void BambuProtocol::attempt_reconnection() {
    utils::Logger::instance().info("Attempting to reconnect to Bambu printer");
    disconnect();
    std::this_thread::sleep_for(std::chrono::seconds(5));
    connect();
}

// Real-time monitoring
bool BambuProtocol::start_monitoring() {
    if (monitoring_) {
        return true;
    }

    if (!is_connected()) {
        utils::Logger::instance().error("Cannot start monitoring - not connected");
        return false;
    }

    utils::Logger::instance().info("Starting Bambu printer monitoring");
    monitoring_ = true;
    running_ = true;

    // Start monitoring thread
    monitoring_thread_ = std::thread(&BambuProtocol::monitoring_worker, this);

    // Connect WebSocket for real-time updates
    connect_websocket();

    return true;
}

void BambuProtocol::stop_monitoring() {
    if (!monitoring_) {
        return;
    }

    utils::Logger::instance().info("Stopping Bambu printer monitoring");
    monitoring_ = false;
    running_ = false;

    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }

    disconnect_websocket();
}

bool BambuProtocol::is_monitoring() const {
    return monitoring_;
}

// Bambu Lab specific methods
bool BambuProtocol::get_bambu_printer_info(BambuPrinterInfo& info) {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer/info");
        if (!response.empty()) {
            json result = json::parse(response);

            info.dev_id = result.value("dev_id", "");
            info.name = result.value("name", "");
            info.product_name = result.value("product_name", "");
            info.sn = result.value("sn", "");
            info.ip = printer_info_.ip_address;
            info.online = result.value("online", false);
            info.duty = result.value("duty", "");
            info.version = result.value("version", "");
            info.module = result.value("module", "");
            info.nozzles = result.value("nozzles", "");
            info.nozzles_type = result.value("nozzles_type", "");
            info.connect_mode = result.value("connect_mode", "");
            info.command_mode = result.value("command_mode", "");
            info.wifi_signal = result.value("wifi_signal", "");
            info.ssid = result.value("ssid", "");

            return true;
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to get Bambu printer info: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::get_bambu_print_job(BambuPrintJob& job) {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer/job");
        if (!response.empty()) {
            json result = json::parse(response);

            job.job_id = result.value("job_id", "");
            job.name = result.value("name", "");
            job.status = result.value("status", "");
            job.subtask_id = result.value("subtask_id", 0);
            job.subtask_num = result.value("subtask_num", 0);
            job.layer_num = result.value("layer_num", 0);
            job.current_layer = result.value("current_layer", 0);
            job.total_layer_num = result.value("total_layer_num", 0.0);
            job.gcode_file_size = result.value("gcode_file_size", 0.0);
            job.gcode_file_done = result.value("gcode_file_done", 0.0);
            job.print_time_left = result.value("print_time_left", 0.0);
            job.print_gcode_start = result.value("print_gcode_start", 0);
            job.print_gcode_end = result.value("print_gcode_end", 0);
            job.print_gcode_cur = result.value("print_gcode_cur", 0);
            job.print_percentage = result.value("print_percentage", "");
            job.gcode_state = result.value("gcode_state", "");
            job.gcode_file_prepare_percent = result.value("gcode_file_prepare_percent", "");
            job.profile_id = result.value("profile_id", "");
            job.project_id = result.value("project_id", "");
            job.timelapse = result.value("timelapse", "");
            job.bed_type = result.value("bed_type", "");
            job.bed_temp = result.value("bed_temp", "");
            job.nozzle_temp = result.value("nozzle_temp", "");
            job.nozzle_diameter = result.value("nozzle_diameter", 0);
            job.ams = result.value("ams", "");
            job.vt_tray = result.value("vt_tray", "");
            job.sdcard = result.value("sdcard", "");
            job.mc_print_error_code = result.value("mc_print_error_code", "");
            job.mc_print_stage = result.value("mc_print_stage", "");
            job.mc_print_sub_stage = result.value("mc_print_sub_stage", "");
            job.mc_print_error = result.value("mc_print_error", "");

            return true;
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to get Bambu print job: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::get_ams_info(BambuAMSInfo& ams_info) {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer/ams");
        if (!response.empty()) {
            json result = json::parse(response);

            ams_info.ams_id = result.value("ams_id", "");
            ams_info.ams_status = result.value("ams_status", "");
            ams_info.humidity_index = result.value("humidity_index", "");
            ams_info.temperature = result.value("temperature", "");
            ams_info.ams_exist = result.value("ams_exist", "");

            // Parse trays information
            if (result.contains("trays") && result["trays"].is_array()) {
                for (const auto& tray : result["trays"]) {
                    std::map<std::string, std::string> tray_info;
                    for (auto it = tray.begin(); it != tray.end(); ++it) {
                        tray_info[it.key()] = it.value().get<std::string>();
                    }
                    ams_info.trays.push_back(tray_info);
                }
            }

            return true;
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to get AMS info: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::get_camera_info(BambuCameraInfo& camera_info) {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer/camera");
        if (!response.empty()) {
            json result = json::parse(response);

            camera_info.camera_id = result.value("camera_id", "");
            camera_info.camera_type = result.value("camera_type", "");
            camera_info.camera_resolution = result.value("camera_resolution", "");
            camera_info.camera_fps = result.value("camera_fps", "");
            camera_info.camera_url = result.value("camera_url", "");
            camera_info.is_recording = result.value("is_recording", false);
            camera_info.is_streaming = result.value("is_streaming", false);
            camera_info.recording_url = result.value("recording_url", "");
            camera_info.streaming_url = result.value("streaming_url", "");

            return true;
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to get camera info: " + std::string(e.what()));
    }

    return false;
}

// Advanced Bambu Lab features
bool BambuProtocol::start_timelapse(bool enable) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "timelapse"},
            {"enable", enable}
        };

        std::string response = send_http_request("/printer/timelapse", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            return result.value("success", false);
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to " + std::string(enable ? "start" : "stop") + " timelapse: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::stop_timelapse() {
    return start_timelapse(false);
}

bool BambuProtocol::take_snapshot() {
    if (!is_connected()) {
        return false;
    }

    try {
        std::string response = send_http_request("/printer/camera/snapshot", "POST");
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to take snapshot: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::get_camera_frame(std::vector<uint8_t>& frame_data) {
    if (!is_connected()) {
        return false;
    }

    // This would require implementing image downloading from the camera
    // For now, return not implemented
    utils::Logger::instance().warning("Camera frame download not yet implemented");
    return false;
}

// AMS commands
bool BambuProtocol::send_ams_command(const std::string& command, const std::map<std::string, std::string>& params) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", command}
        };

        // Add parameters
        for (const auto& [key, value] : params) {
            request[key] = value;
        }

        std::string response = send_http_request("/printer/ams", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            return result.value("success", false);
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to send AMS command: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::set_ams_mapping(const std::map<int, int>& tray_mapping) {
    if (!is_connected()) {
        return false;
    }

    try {
        json mapping = json::object();
        for (const auto& [tool, tray] : tray_mapping) {
            mapping[std::to_string(tool)] = tray;
        }

        json request = {
            {"command", "set_mapping"},
            {"mapping", mapping}
        };

        std::string response = send_http_request("/printer/ams", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            return result.value("success", false);
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to set AMS mapping: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::run_ams_calibration() {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "calibrate"}
        };

        std::string response = send_http_request("/printer/ams", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            return result.value("success", false);
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to run AMS calibration: " + std::string(e.what()));
    }

    return false;
}

// Printer control
bool BambuProtocol::set_led_brightness(int brightness) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "set_led"},
            {"brightness", brightness}
        };

        std::string response = send_http_request("/printer/control", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to set LED brightness: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::set_fan_speed(int speed) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "set_fan"},
            {"speed", speed}
        };

        std::string response = send_http_request("/printer/control", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to set fan speed: " + std::string(e.what()));
    }

    return false;
}

bool BambuProtocol::set_print_speed(double speed_factor) {
    if (!is_connected()) {
        return false;
    }

    try {
        json request = {
            {"command", "set_speed"},
            {"speed_factor", speed_factor}
        };

        std::string response = send_http_request("/printer/control", "POST", request.dump());
        return !response.empty();
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to set print speed: " + std::string(e.what()));
    }

    return false;
}

// Status queries
std::string BambuProtocol::get_firmware_version() {
    return bambu_info_.version;
}

std::string BambuProtocol::get_device_id() {
    return bambu_info_.dev_id;
}

std::string BambuProtocol::get_serial_number() {
    return bambu_info_.sn;
}

bool BambuProtocol::is_ams_attached() {
    BambuAMSInfo ams_info;
    if (get_ams_info(ams_info)) {
        return ams_info.ams_exist == "true";
    }
    return false;
}

std::vector<std::string> BambuProtocol::get_ams_status() {
    std::vector<std::string> status;

    BambuAMSInfo ams_info;
    if (get_ams_info(ams_info)) {
        status.push_back("AMS Status: " + ams_info.ams_status);
        status.push_back("Humidity: " + ams_info.humidity_index);
        status.push_back("Temperature: " + ams_info.temperature);

        for (size_t i = 0; i < ams_info.trays.size(); ++i) {
            const auto& tray = ams_info.trays[i];
            std::string tray_status = "Tray " + std::to_string(i) + ": ";
            if (tray.find("status") != tray.end()) {
                tray_status += tray.at("status");
            }
            status.push_back(tray_status);
        }
    }

    return status;
}

double BambuProtocol::get_bed_temperature() {
    std::map<std::string, std::string> status;
    if (get_current_status(status)) {
        try {
            return std::stod(status["bed_temp"]);
        } catch (...) {
            return 0.0;
        }
    }
    return 0.0;
}

double BambuProtocol::get_nozzle_temperature() {
    std::map<std::string, std::string> status;
    if (get_current_status(status)) {
        try {
            return std::stod(status["nozzle_temp"]);
        } catch (...) {
            return 0.0;
        }
    }
    return 0.0;
}

double BambuProtocol::get_chamber_temperature() {
    std::map<std::string, std::string> status;
    if (get_current_status(status)) {
        try {
            return std::stod(status["chamber_temp"]);
        } catch (...) {
            return 0.0;
        }
    }
    return 0.0;
}

// Configuration
void BambuProtocol::set_access_code(const std::string& access_code) {
    access_code_ = access_code;
    if (is_connected()) {
        authenticate();
    }
}

void BambuProtocol::set_timeout(int timeout_seconds) {
    timeout_ = timeout_seconds;
}

void BambuProtocol::enable_verbose_logging(bool enable) {
    verbose_logging_ = enable;
}

// Private methods
bool BambuProtocol::authenticate() {
    if (access_code_.empty()) {
        return true; // No authentication required
    }

    try {
        json request = {
            {"access_code", access_code_}
        };

        std::string response = send_http_request("/printer/auth", "POST", request.dump());
        if (!response.empty()) {
            json result = json::parse(response);
            return result.value("success", false);
        }
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Authentication failed: " + std::string(e.what()));
    }

    return false;
}

std::string BambuProtocol::send_http_request(const std::string& endpoint,
                                           const std::string& method,
                                           const std::string& body,
                                           const std::map<std::string, std::string>& extra_headers) {
    // This is a simplified HTTP implementation
    // In a real implementation, you would use a proper HTTP client like libcurl

    std::string url = get_api_endpoint(endpoint);
    if (verbose_logging_) {
        utils::Logger::instance().debug("HTTP " + method + " " + url);
    }

    // Simulate HTTP request - in real implementation this would make actual HTTP calls
    // For now, return empty to indicate not implemented
    return "";
}

void BambuProtocol::monitoring_worker() {
    utils::Logger::instance().debug("Bambu monitoring worker started");

    while (running_) {
        if (!is_connected()) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            continue;
        }

        // Update printer status
        update_printer_status();

        // Sleep for monitoring interval
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    utils::Logger::instance().debug("Bambu monitoring worker stopped");
}

void BambuProtocol::update_printer_status() {
    std::map<std::string, std::string> status;
    if (get_current_status(status)) {
        // Parse status update
        try {
            json status_json;
            for (const auto& [key, value] : status) {
                status_json[key] = value;
            }
            parse_status_update(status_json);
        } catch (const json::exception& e) {
            utils::Logger::instance().error("Failed to parse status update: " + std::string(e.what()));
        }
    }
}

void BambuProtocol::parse_status_update(const json& status) {
    // Update current print job
    BambuPrintJob job;
    if (get_bambu_print_job(job)) {
        current_job_ = job;

        // Emit print status event
        if (print_status_callback_) {
            PrintJobStatus print_status = PrintJobStatus::IDLE;
            if (job.status == "RUNNING") print_status = PrintJobStatus::PRINTING;
            else if (job.status == "PAUSE") print_status = PrintJobStatus::PAUSED;
            else if (job.status == "FINISH") print_status = PrintJobStatus::COMPLETED;
            else if (job.status == "FAILED") print_status = PrintJobStatus::FAILED;

            print_status_callback_(print_status, job.name);
        }
    }

    // Update AMS info
    BambuAMSInfo ams_info;
    if (get_ams_info(ams_info)) {
        ams_info_ = ams_info;
    }
}

void BambuProtocol::emit_status_event(PrinterConnectionStatus status, const std::string& message) {
    if (status_callback_) {
        status_callback_(status, message);
    }
}

void BambuProtocol::emit_print_status_event(PrintJobStatus status, const std::string& details) {
    if (print_status_callback_) {
        print_status_callback_(status, details);
    }
}

// API endpoint helpers
std::string BambuProtocol::get_api_endpoint(const std::string& path) const {
    return base_url_ + path;
}

std::string BambuProtocol::get_websocket_url() const {
    return "ws://" + printer_info_.ip_address + "/ws";
}

// Request builders
std::string BambuProtocol::build_print_request(const PrintJob& job) const {
    json request = {
        {"filename", job.file_name},
        {"settings", {
            {"layer_height", job.settings.layer_height},
            {"infill_density", job.settings.infill_density},
            {"print_speed", job.settings.print_speed}
        }}
    };
    return request.dump();
}

std::string BambuProtocol::build_control_request(const std::string& command, const std::map<std::string, std::string>& params) const {
    json request = {
        {"command", command}
    };

    for (const auto& [key, value] : params) {
        request[key] = value;
    }

    return request.dump();
}

std::string BambuProtocol::build_ams_request(const std::string& command, const std::map<std::string, std::string>& params) const {
    json request = {
        {"command", command}
    };

    for (const auto& [key, value] : params) {
        request[key] = value;
    }

    return request.dump();
}

// WebSocket methods (simplified - real implementation would use WebSocket library)
bool BambuProtocol::connect_websocket() {
    utils::Logger::instance().debug("WebSocket connection not yet implemented");
    return false;
}

void BambuProtocol::disconnect_websocket() {
    utils::Logger::instance().debug("WebSocket disconnect not yet implemented");
}

bool BambuProtocol::send_websocket_message(const std::string& message) {
    (void)message; // Suppress unused warning
    return false;
}

void BambuProtocol::websocket_message_handler(const std::string& message) {
    try {
        json msg = json::parse(message);
        // Handle WebSocket messages
        utils::Logger::instance().debug("Received WebSocket message: " + message);
    } catch (const json::exception& e) {
        utils::Logger::instance().error("Failed to parse WebSocket message: " + std::string(e.what()));
    }
}

// Error handling
void BambuProtocol::handle_http_error(int status_code, const std::string& response) {
    utils::Logger::instance().error("HTTP error " + std::to_string(status_code) + ": " + response);
}

void BambuProtocol::handle_websocket_error(const std::string& error) {
    utils::Logger::instance().error("WebSocket error: " + error);
}

bool BambuProtocol::is_error_response(const json& response) {
    return response.value("error", false) || response.contains("error_code");
}

std::string BambuProtocol::get_error_message(const json& response) {
    return response.value("error_message", response.value("error", "Unknown error"));
}

// Utility methods
std::string BambuProtocol::url_encode(const std::string& str) const {
    std::string encoded;
    for (char c : str) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += c;
        } else {
            char buf[4];
            snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
            encoded += buf;
        }
    }
    return encoded;
}

std::string BambuProtocol::generate_request_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;
    return std::to_string(dis(gen));
}

std::chrono::system_clock::time_point BambuProtocol::get_current_time() const {
    return std::chrono::system_clock::now();
}

void BambuProtocol::log_debug(const std::string& message) const {
    if (verbose_logging_) {
        utils::Logger::instance().debug("[BambuProtocol] " + message);
    }
}

void BambuProtocol::log_error(const std::string& message) const {
    utils::Logger::instance().error("[BambuProtocol] " + message);
}

// BambuDiscoveryHelper implementation
std::vector<PrinterInfo> BambuDiscoveryHelper::discover_bambu_printers(const std::string& network_range) {
    std::vector<PrinterInfo> printers;

    // Generate IP range from network CIDR
    std::vector<std::string> ips = generate_ip_range(network_range);

    for (const auto& ip : ips) {
        PrinterInfo info = discover_bambu_by_ip(ip);
        if (!info.device_id.empty()) {
            printers.push_back(info);
        }
    }

    return printers;
}

PrinterInfo BambuDiscoveryHelper::discover_bambu_by_ip(const std::string& ip_address, int port) {
    PrinterInfo info;

    std::string url = "http://" + ip_address + ":" + std::to_string(port) + "/printer/info";
    if (probe_bambu_endpoint(url)) {
        json device_info = get_bambu_device_info("http://" + ip_address + ":" + std::to_string(port));

        info.device_id = device_info.value("dev_id", "");
        info.name = device_info.value("name", "");
        info.ip_address = ip_address;
        info.port = port;
        info.is_connected = device_info.value("online", false);
        info.printer_type = "bambu";
        info.model = device_info.value("product_name", "");
    }

    return info;
}

bool BambuDiscoveryHelper::is_bambu_printer(const std::string& ip_address, int port) {
    PrinterInfo info = discover_bambu_by_ip(ip_address, port);
    return !info.device_id.empty();
}

std::string BambuDiscoveryHelper::get_bambu_model(const std::string& ip_address, int port) {
    PrinterInfo info = discover_bambu_by_ip(ip_address, port);
    return info.model;
}

std::vector<int> BambuDiscoveryHelper::find_bambu_ports(const std::string& ip_address) {
    std::vector<int> ports;

    // Common ports for Bambu printers
    std::vector<int> common_ports = {80, 8080, 8888, 443};

    for (int port : common_ports) {
        std::string url = "http://" + ip_address + ":" + std::to_string(port) + "/printer/info";
        if (probe_bambu_endpoint(url)) {
            ports.push_back(port);
        }
    }

    return ports;
}

bool BambuDiscoveryHelper::probe_bambu_endpoint(const std::string& url) {
    // In a real implementation, this would make an HTTP request to check if the endpoint responds
    // For now, return false to indicate not implemented
    return false;
}

json BambuDiscoveryHelper::get_bambu_device_info(const std::string& base_url) {
    // In a real implementation, this would make an HTTP request to get device info
    // For now, return empty JSON
    return json::object();
}

std::vector<std::string> BambuDiscoveryHelper::generate_ip_range(const std::string& network_range) {
    std::vector<std::string> ips;

    // Simple implementation for /24 subnet
    if (network_range.size() > 4 && network_range.substr(network_range.size() - 4) == "/24") {
        std::string base = network_range.substr(0, network_range.size() - 4);
        for (int i = 1; i < 255; ++i) {
            ips.push_back(base + std::to_string(i));
        }
    }

    return ips;
}

// BambuCloudService implementation
std::string BambuCloudService::access_token_;
std::string BambuCloudService::refresh_token_;
std::string BambuCloudService::cloud_region_;
std::chrono::system_clock::time_point BambuCloudService::token_expiry_;

bool BambuCloudService::authenticate(const std::string& username, const std::string& password, const std::string& region) {
    // In a real implementation, this would make actual cloud API calls
    // For now, return false to indicate not implemented
    return false;
}

std::vector<BambuCloudService::CloudPrinter> BambuCloudService::get_cloud_printers() {
    std::vector<CloudPrinter> printers;
    // In a real implementation, this would fetch printers from cloud
    return printers;
}

bool BambuCloudService::get_printer_access_token(const std::string& device_id) {
    // In a real implementation, this would get access token for specific printer
    return false;
}

bool BambuCloudService::print_from_cloud(const std::string& device_id, const std::string& file_id) {
    // In a real implementation, this would start print job from cloud
    return false;
}

std::vector<std::string> BambuCloudService::get_cloud_files(const std::string& device_id) {
    std::vector<std::string> files;
    // In a real implementation, this would list cloud files
    return files;
}

bool BambuCloudService::upload_to_cloud(const std::string& device_id, const std::string& local_file) {
    // In a real implementation, this would upload file to cloud
    return false;
}

bool BambuCloudService::refresh_access_token() {
    // In a real implementation, this would refresh expired access token
    return false;
}

std::string BambuCloudService::get_cloud_api_url(const std::string& endpoint) {
    std::string base_url = "https://api.bambulab.com";
    if (cloud_region_ == "CN") {
        base_url = "https://api.bambulab.cn";
    }
    return base_url + endpoint;
}

std::string BambuCloudService::send_cloud_request(const std::string& endpoint,
                                                 const std::string& method,
                                                 const std::string& body) {
    // In a real implementation, this would make actual HTTP requests to cloud API
    return "";
}

} // namespace turbo_snail::printer::protocols