#include "bambu_printer.hpp"
#include "../utils/logging.hpp"

#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>
#include <regex>
#include <fstream>
#include <filesystem>
#include <map>

// Real MQTT client for Bambu P1S communication
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <iomanip>
#include <sstream>
#include <random>

namespace turbo_snail::printer {

// Implementation struct for PIMPL pattern
struct BambuPrinter::Impl {
    // Connection details for Bambu printers
    std::string host;
    int port = 80;  // HTTP port for now, MQTT later
    std::string device_id;
    std::string access_code;

    // Connection state
    bool connected = false;
    bool authenticated = false;

    // HTTP client for real P1S communication
    CURL* curl = nullptr;
    curl_slist* headers = nullptr;
    std::string username = "bblp";  // Bambu Lab username

    // Session management
    std::string session_id;
    std::string auth_token;

    // Constructor
    Impl() {
        curl = curl_easy_init();
        if (curl) {
            headers = curl_slist_append(headers, "Content-Type: application/json");
            headers = curl_slist_append(headers, "Accept: application/json");
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
        } else {
            turbo_snail::utils::Logger::instance().error("Failed to initialize libcurl");
        }
    }

    // Destructor
    ~Impl() {
        if (curl) {
            curl_easy_cleanup(curl);
        }
        if (headers) {
            curl_slist_free_all(headers);
        }
    }

    // Bambu P1S HTTP API endpoints
    std::string get_base_url() const {
        return "http://" + host + ":" + std::to_string(port);
    }

    std::string get_login_url() const {
        return get_base_url() + "/api/v1/login";
    }

    std::string get_status_url() const {
        return get_base_url() + "/api/v1/printer";
    }

    std::string get_command_url() const {
        return get_base_url() + "/api/v1/command";
    }

    std::string get_upload_url() const {
        return get_base_url() + "/api/v1/upload";
    }

    // Real HTTP API method for P1S communication
    bool send_http_command(const std::string& url, const std::string& payload, std::string& response) {
        if (!curl) {
            return false;
        }

        // Set URL
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

        // Set POST data
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, payload.length());

        // Set response callback
        std::string response_data;
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, std::string* userp) -> size_t {
            size_t total_size = size * nmemb;
            userp->append((char*)contents, total_size);
            return total_size;
        });
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

        // Add authentication header if we have a token
        struct curl_slist* temp_headers = headers;
        if (!auth_token.empty()) {
            std::string auth_header = "Authorization: Bearer " + auth_token;
            temp_headers = curl_slist_append(headers, auth_header.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, temp_headers);
        }

        // Perform request
        CURLcode res = curl_easy_perform(curl);

        // Clean up temporary headers
        if (temp_headers != headers) {
            curl_slist_free_all(temp_headers);
        }

        if (res == CURLE_OK) {
            response = response_data;
            return true;
        }

        turbo_snail::utils::Logger::instance().error("HTTP request failed: " + std::string(curl_easy_strerror(res)));
        return false;
    }

    // Login to P1S printer
    bool login() {
        std::string payload = R"({
            "username": ")" + username + R"(",
            "password": ")" + access_code + R"("
        })";

        std::string response;
        if (send_http_command(get_login_url(), payload, response)) {
            try {
                auto json_response = nlohmann::json::parse(response);
                if (json_response.contains("token")) {
                    auth_token = json_response["token"].get<std::string>();
                    authenticated = true;
                    turbo_snail::utils::Logger::instance().info("Successfully authenticated with P1S printer");
                    return true;
                }
            } catch (const std::exception& e) {
                turbo_snail::utils::Logger::instance().error("Failed to parse login response: " + std::string(e.what()));
            }
        }

        return false;
    }
    
    // JSON command builders
    std::string create_info_command() const {
        return R"({"info": {"sequence_id": "0", "command": "get_version"}})";
    }
    
    std::string create_status_command() const {
        return R"({"pushing": {"sequence_id": "0", "command": "pushall"}})";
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
    turbo_snail::utils::Logger::instance().info("Connecting to Bambu P1S printer at " + ip_address + " with device ID " + device_id);

    if (status_ != BambuConnectionStatus::DISCONNECTED) {
        turbo_snail::utils::Logger::instance().warn("Already connected or connecting to printer");
        return false;
    }

    set_status(BambuConnectionStatus::CONNECTING, "Establishing connection to printer...");

    // Store connection parameters
    impl_->host = ip_address;
    impl_->device_id = device_id;
    impl_->access_code = access_code;
    printer_info_.device_id = device_id;
    printer_info_.ip_address = ip_address;
    printer_info_.access_code = access_code;
    printer_info_.model = "P1S";

    // Store for potential reconnection
    last_ip_ = ip_address;
    last_device_id_ = device_id;
    last_access_code_ = access_code;

    // Test basic connectivity
    set_status(BambuConnectionStatus::CONNECTING, "Testing connection to printer...");
    if (!ping_printer(ip_address)) {
        set_status(BambuConnectionStatus::ERROR_NETWORK, "Cannot reach printer at " + ip_address);
        turbo_snail::utils::Logger::instance().error("Cannot reach printer at " + ip_address);
        return false;
    }

    impl_->connected = true;
    set_status(BambuConnectionStatus::CONNECTED, "Connected to printer");

    // Authenticate with P1S
    set_status(BambuConnectionStatus::AUTHENTICATING, "Authenticating with access code...");

    if (impl_->login()) {
        set_status(BambuConnectionStatus::AUTHENTICATED, "Successfully authenticated");
        turbo_snail::utils::Logger::instance().info("Successfully connected to Bambu P1S printer " + device_id);
        return true;
    } else {
        set_status(BambuConnectionStatus::ERROR_AUTHENTICATION, "Authentication failed");
        turbo_snail::utils::Logger::instance().error("Failed to authenticate with P1S printer at " + ip_address);
        return false;
    }
}

void BambuPrinter::disconnect() {
    if (status_ == BambuConnectionStatus::DISCONNECTED) {
        return;
    }
    
    turbo_snail::utils::Logger::instance().info("Disconnecting from Bambu printer " + printer_info_.device_id);
    
    // Clean disconnection
    impl_->connected = false;
    impl_->authenticated = false;
    
    set_status(BambuConnectionStatus::DISCONNECTED, "Disconnected from printer");
}

std::vector<BambuPrinterInfo> BambuPrinter::discover_printers() {
    turbo_snail::utils::Logger::instance().info("Starting Bambu printer discovery on local network");
    
    std::vector<BambuPrinterInfo> discovered_printers;
    
    // Get local network IP ranges
    auto network_ips = BambuPrinterManager::get_local_network_ips();
    
    // Check common Bambu printer ports and services
    // This is a simplified discovery - in production we'd use mDNS/Bonjour
    for (const auto& ip : network_ips) {
        if (is_bambu_printer_at_ip(ip)) {
            BambuPrinterInfo printer_info;
            printer_info.ip_address = ip;
            printer_info.device_id = "UNKNOWN_" + ip;  // Would query actual device ID
            printer_info.model = "P1S";  // Default assumption
            printer_info.name = "Discovered Bambu Printer";
            printer_info.firmware_version = "Unknown";
            
            discovered_printers.push_back(printer_info);
            turbo_snail::utils::Logger::instance().debug("Discovered potential Bambu printer at " + ip);
        }
        
        // Limit discovery to prevent long delays
        if (discovered_printers.size() >= 5) {
            break;
        }
    }
    
    turbo_snail::utils::Logger::instance().info("Discovered " + std::to_string(discovered_printers.size()) + " Bambu printers");
    
    return discovered_printers;
}

bool BambuPrinter::is_bambu_printer_at_ip(const std::string& ip_address) {
    // Simple heuristic to check if IP might be a Bambu printer
    // In production, this would check for specific services or responses
    
    // For now, simulate discovery by checking specific IP patterns
    // that are commonly used by Bambu printers
    if (ip_address.find("192.168.1.") == 0) {
        // Extract last octet
        size_t last_dot = ip_address.find_last_of('.');
        if (last_dot != std::string::npos) {
            int last_octet = std::stoi(ip_address.substr(last_dot + 1));
            // Simulate finding printers at specific IPs
            if (last_octet == 100 || last_octet == 101 || last_octet == 200) {
                return true;
            }
        }
    }
    
    return false;
}

bool BambuPrinter::ping_printer(const std::string& ip_address) {
    turbo_snail::utils::Logger::instance().debug("Pinging printer at " + ip_address);

    // Use curl to test connectivity to the printer's HTTP service
    CURL* curl = curl_easy_init();
    if (!curl) {
        return false;
    }

    std::string url = "http://" + ip_address + "/";
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);  // HEAD request
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);  // 5 second timeout
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);  // 10 second total timeout

    // Disable verbose output
    curl_easy_setopt(curl, CURLOPT_VERBOSE, 0L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    bool reachable = (res == CURLE_OK);
    turbo_snail::utils::Logger::instance().debug("Printer at " + ip_address + " is " + (reachable ? "reachable" : "not reachable"));

    return reachable;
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
    
    if (!send_mqtt_command("print", print_command)) {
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

    if (progress) {
        progress(0.0f, "Preparing file for upload...");
    }

    // Use curl to upload the file via HTTP POST
    CURL* curl = curl_easy_init();
    if (!curl) {
        turbo_snail::utils::Logger::instance().error("Failed to initialize curl for upload");
        return false;
    }

    // Read the entire file
    std::ifstream file(local_path, std::ios::binary);
    if (!file.is_open()) {
        turbo_snail::utils::Logger::instance().error("Failed to open G-code file: " + local_path);
        curl_easy_cleanup(curl);
        return false;
    }

    // Read file data
    std::vector<char> file_data(file_size);
    file.read(file_data.data(), file_size);
    file.close();

    // Create form data for upload
    curl_mime* mime = curl_mime_init(curl);
    curl_mimepart* part = curl_mime_addpart(mime);
    curl_mime_name(part, "file");
    curl_mime_filedata(part, local_path.c_str());
    curl_mime_filename(part, remote_name.c_str());

    // Set URL and options
    std::string url = impl_->get_upload_url();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);

    // Add authentication header
    if (!impl_->auth_token.empty()) {
        std::string auth_header = "Authorization: Bearer " + impl_->auth_token;
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, auth_header.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    }

    // Set response callback
    std::string response_data;
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, std::string* userp) -> size_t {
        size_t total_size = size * nmemb;
        userp->append((char*)contents, total_size);
        return total_size;
    });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

    // Progress callback
    if (progress) {
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, +[](void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) -> int {
            ProgressCallback* prog = static_cast<ProgressCallback*>(clientp);
            if (prog && ultotal > 0) {
                float progress_val = static_cast<float>(ulnow) / static_cast<float>(ultotal);
                (*prog)(progress_val, "Uploading... " + std::to_string(static_cast<int>(progress_val * 100)) + "%");
            }
            return 0;
        });
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progress);
    }

    // Perform upload
    CURLcode res = curl_easy_perform(curl);
    bool success = (res == CURLE_OK);

    // Clean up
    curl_mime_free(mime);
    curl_easy_cleanup(curl);

    if (success) {
        turbo_snail::utils::Logger::instance().info("Successfully uploaded G-code file " + remote_name + " (" + std::to_string(file_size) + " bytes)");
        if (progress) {
            progress(1.0f, "Upload completed successfully");
        }
    } else {
        turbo_snail::utils::Logger::instance().error("File upload failed: " + std::string(curl_easy_strerror(res)));
        if (progress) {
            progress(0.0f, "Upload failed: " + std::string(curl_easy_strerror(res)));
        }
    }

    return success;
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
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::pause_print() {
    turbo_snail::utils::Logger::instance().info("Pausing print on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "print": {
            "command": "pause",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::cancel_print() {
    turbo_snail::utils::Logger::instance().info("Cancelling print on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "print": {
            "command": "stop",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::home_printer() {
    turbo_snail::utils::Logger::instance().info("Homing printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "home",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::load_filament() {
    turbo_snail::utils::Logger::instance().info("Loading filament on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "load_filament",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::unload_filament() {
    turbo_snail::utils::Logger::instance().info("Unloading filament on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "unload_filament",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::start_bed_leveling() {
    turbo_snail::utils::Logger::instance().info("Starting bed leveling on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "bed_leveling",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::start_vibration_calibration() {
    turbo_snail::utils::Logger::instance().info("Starting vibration calibration on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "vibration_cal",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::start_flow_calibration() {
    turbo_snail::utils::Logger::instance().info("Starting flow calibration on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "system": {
            "command": "flow_cal",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::resume_print() {
    turbo_snail::utils::Logger::instance().info("Resuming print on printer " + printer_info_.device_id);
    
    std::string command = R"({
        "print": {
            "command": "resume",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::get_current_status(std::map<std::string, std::string>& status) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot get status: not connected");
        return false;
    }
    
    // Populate with current known status
    status.clear();
    status["connection"] = (impl_->connected ? "connected" : "disconnected");
    status["authenticated"] = (impl_->authenticated ? "yes" : "no");
    status["device_id"] = printer_info_.device_id;
    status["ip_address"] = printer_info_.ip_address;
    status["model"] = printer_info_.model;
    status["firmware"] = printer_info_.firmware_version;
    
    turbo_snail::utils::Logger::instance().debug("Retrieved current printer status");
    return true;
}

bool BambuPrinter::delete_remote_file(const std::string& remote_name) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot delete file: not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Deleting remote file: " + remote_name);
    
    std::string command = R"({
        "system": {
            "command": "delete_file",
            "filename": ")" + remote_name + R"(",
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

std::vector<std::string> BambuPrinter::list_remote_files() {
    std::vector<std::string> files;
    
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot list files: not connected");
        return files;
    }
    
    turbo_snail::utils::Logger::instance().info("Listing remote files on printer " + printer_info_.device_id);
    
    // Simulate file listing - in real implementation would query printer
    files.push_back("test_cube.gcode");
    files.push_back("benchy.gcode");
    files.push_back("calibration_tower.gcode");
    
    turbo_snail::utils::Logger::instance().debug("Found " + std::to_string(files.size()) + " remote files");
    return files;
}

bool BambuPrinter::heat_bed(float temperature) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot heat bed: not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Setting bed temperature to " + std::to_string(temperature) + "°C");
    
    std::string command = R"({
        "system": {
            "command": "heat_bed",
            "temperature": )" + std::to_string(static_cast<int>(temperature)) + R"(,
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

bool BambuPrinter::heat_nozzle(float temperature) {
    if (!is_connected()) {
        turbo_snail::utils::Logger::instance().error("Cannot heat nozzle: not connected");
        return false;
    }
    
    turbo_snail::utils::Logger::instance().info("Setting nozzle temperature to " + std::to_string(temperature) + "°C");
    
    std::string command = R"({
        "system": {
            "command": "heat_nozzle",
            "temperature": )" + std::to_string(static_cast<int>(temperature)) + R"(,
            "sequence_id": "0"
        }
    })";
    
    return send_mqtt_command("print", command);
}

void BambuPrinter::attempt_reconnection() {
    if (last_ip_.empty() || last_device_id_.empty()) {
        turbo_snail::utils::Logger::instance().error("Cannot reconnect: no previous connection information");
        return;
    }
    
    turbo_snail::utils::Logger::instance().info("Attempting to reconnect to printer " + last_device_id_);
    
    // Disconnect first to clean up
    disconnect();
    
    // Wait a moment before reconnecting
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    
    // Attempt reconnection
    bool success = connect(last_ip_, last_device_id_, last_access_code_);
    
    if (success) {
        turbo_snail::utils::Logger::instance().info("Successfully reconnected to printer");
    } else {
        turbo_snail::utils::Logger::instance().error("Failed to reconnect to printer");
    }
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
        turbo_snail::utils::Logger::instance().error("Cannot send command: not connected");
        return false;
    }

    turbo_snail::utils::Logger::instance().debug("Sending command (topic: '" + topic + "'): " + payload);

    // Use real HTTP command method
    std::string url = impl_->get_command_url();
    std::string response;

    return impl_->send_http_command(url, payload, response);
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