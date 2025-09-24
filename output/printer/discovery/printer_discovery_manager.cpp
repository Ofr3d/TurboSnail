#include "printer_discovery_manager.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <thread>
#include <future>
#include <chrono>
#include <random>

#include <boost/asio.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/http.hpp>
#include <nlohmann/json.hpp>

#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"
#include "../../utils/logging.hpp"

namespace turbo_snail::printer::discovery {

using namespace std::chrono_literals;

// Implementation of DiscoveredPrinter methods
PrinterInfo DiscoveredPrinter::to_printer_info() const {
    PrinterInfo info;
    info.id = id;
    info.name = name;
    info.model = model;
    info.manufacturer = manufacturer;
    info.ip_address = ip_address;
    info.port = port;
    info.serial_port = serial_port;
    info.connection_type = connection_type;
    info.firmware_version = firmware_version;

    // Set capabilities based on discovered capabilities
    info.supports_wifi = (connection_type == "network");
    info.supports_ethernet = (connection_type == "network");
    info.supports_usb = (connection_type == "usb");

    return info;
}

// Singleton instance
PrinterDiscoveryManager& PrinterDiscoveryManager::instance() {
    static PrinterDiscoveryManager instance;
    return instance;
}

// Initialization
void PrinterDiscoveryManager::initialize(const DiscoveryConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Initialize discovery engines
    intelligent_discovery_ = std::make_unique<turbo_snail::discovery::IntelligentDiscovery>();
    intelligent_discovery_->initialize();

    // Load saved printers
    load_saved_printers();

    // Start background discovery if enabled
    if (config_.enable_background_discovery) {
        start_background_discovery();
    }

    utils::Logger::instance().info("Printer discovery manager initialized");
}

void PrinterDiscoveryManager::shutdown() {
    {
        std::lock_guard<std::mutex> lock(config_mutex_);
        running_ = false;
    }

    // Stop discovery
    stop_discovery();
    stop_background_discovery();

    // Shutdown discovery engines
    if (intelligent_discovery_) {
        intelligent_discovery_->shutdown();
    }

    // Wait for threads to finish
    if (discovery_thread_.joinable()) {
        discovery_thread_.join();
    }
    if (background_discovery_thread_.joinable()) {
        background_discovery_thread_.join();
    }

    utils::Logger::instance().info("Printer discovery manager shutdown");
}

// Discovery methods
void PrinterDiscoveryManager::start_discovery(DiscoveryMethod method) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (discovering_) {
        utils::Logger::instance().warning("Discovery already in progress");
        return;
    }

    discovering_ = true;
    current_method_ = method;

    // Reset progress
    progress_ = DiscoveryProgress();
    update_progress(0, "Starting discovery", "Initializing discovery process");

    // Start discovery thread
    discovery_thread_ = std::thread(&PrinterDiscoveryManager::discovery_worker, this);

    utils::Logger::instance().info("Started printer discovery with method: " + std::to_string(static_cast<int>(method)));
}

void PrinterDiscoveryManager::stop_discovery() {
    {
        std::lock_guard<std::mutex> lock(config_mutex_);
        discovering_ = false;
    }

    if (discovery_thread_.joinable()) {
        discovery_thread_.join();
    }

    update_progress(0, "Discovery stopped", "Discovery process cancelled");
    utils::Logger::instance().info("Printer discovery stopped");
}

bool PrinterDiscoveryManager::is_discovering() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return discovering_;
}

// Manual discovery methods
std::vector<DiscoveredPrinter> PrinterDiscoveryManager::discover_by_ip(const std::string& ip_address, int port) {
    std::vector<DiscoveredPrinter> results;

    try {
        boost::asio::io_context io_context;
        boost::asio::ip::tcp::resolver resolver(io_context);
        boost::asio::ip::tcp::resolver::results_type endpoints = resolver.resolve(ip_address, std::to_string(port));

        for (const auto& endpoint : endpoints) {
            boost::asio::ip::tcp::socket socket(io_context);

            if (socket.connect(endpoint)) {
                DiscoveredPrinter printer;
                printer.id = generate_printer_id();
                printer.ip_address = ip_address;
                printer.port = port;
                printer.connection_type = "network";
                printer.discovered_at = std::chrono::system_clock::now();
                printer.last_seen = printer.discovered_at;

                // Try to identify the printer
                auto enhanced = enhance_printer_info(printer);
                if (validate_discovered_printer(enhanced)) {
                    results.push_back(enhanced);
                }
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error discovering printer by IP " + ip_address + ": " + e.what());
    }

    return results;
}

std::vector<DiscoveredPrinter> PrinterDiscoveryManager::discover_usb_printers() {
    std::vector<DiscoveredPrinter> results;

    // This would typically use platform-specific USB enumeration
    // For now, we'll simulate USB discovery

    utils::Logger::instance().info("Starting USB printer discovery");

    // Simulate finding some USB printers
    std::vector<std::string> simulated_ports = {"COM3", "COM4", "COM5"};

    for (const auto& port : simulated_ports) {
        DiscoveredPrinter printer;
        printer.id = generate_printer_id();
        printer.name = "USB Printer on " + port;
        printer.serial_port = port;
        printer.connection_type = "usb";
        printer.discovered_at = std::chrono::system_clock::now();
        printer.last_seen = printer.discovered_at;

        // Try to communicate with the printer
        if (is_printer_reachable(printer)) {
            auto enhanced = enhance_printer_info(printer);
            if (validate_discovered_printer(enhanced)) {
                results.push_back(enhanced);
            }
        }
    }

    utils::Logger::instance().info("USB discovery found " + std::to_string(results.size()) + " printers");
    return results;
}

// Cloud discovery methods
std::vector<DiscoveredPrinter> PrinterDiscoveryManager::discover_bambu_cloud_printers(const std::string& auth_token) {
    std::vector<DiscoveredPrinter> results;

    if (!config_.enable_bambu_cloud) {
        utils::Logger::instance().warning("Bambu Cloud discovery disabled");
        return results;
    }

    // This would make actual API calls to Bambu Cloud
    // For now, we'll simulate the discovery

    utils::Logger::instance().info("Discovering Bambu Cloud printers");

    // Simulate finding some Bambu printers
    DiscoveredPrinter bambu_printer;
    bambu_printer.id = generate_printer_id();
    bambu_printer.name = "Bambu Lab P1S";
    bambu_printer.manufacturer = "Bambu Lab";
    bambu_printer.model = "P1S";
    bambu_printer.connection_type = "cloud";
    bambu_printer.cloud_service = "Bambu Cloud";
    bambu_printer.cloud_device_id = "bambu_device_123";
    bambu_printer.discovered_at = std::chrono::system_clock::now();
    bambu_printer.last_seen = bambu_printer.discovered_at;
    bambu_printer.is_online = true;

    results.push_back(bambu_printer);

    utils::Logger::instance().info("Bambu Cloud discovery found " + std::to_string(results.size()) + " printers");
    return results;
}

// Discovery results
std::vector<DiscoveredPrinter> PrinterDiscoveryManager::get_discovered_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);
    return discovered_printers_;
}

DiscoveredPrinter PrinterDiscoveryManager::get_printer_by_id(const std::string& id) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = std::find_if(discovered_printers_.begin(), discovered_printers_.end(),
                           [&id](const DiscoveredPrinter& p) { return p.id == id; });

    if (it != discovered_printers_.end()) {
        return *it;
    }

    return DiscoveredPrinter();
}

// Printer management
bool PrinterDiscoveryManager::save_printer(const DiscoveredPrinter& printer) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    // Check if printer already exists
    auto it = std::find_if(saved_printers_.begin(), saved_printers_.end(),
                           [&printer](const DiscoveredPrinter& p) { return p.id == printer.id; });

    if (it != saved_printers_.end()) {
        *it = printer; // Update existing
    } else {
        saved_printers_.push_back(printer); // Add new
    }

    save_saved_printers();
    utils::Logger::instance().info("Saved printer: " + printer.name);
    return true;
}

bool PrinterDiscoveryManager::remove_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = std::remove_if(saved_printers_.begin(), saved_printers_.end(),
                           [&printer_id](const DiscoveredPrinter& p) { return p.id == printer_id; });

    if (it != saved_printers_.end()) {
        saved_printers_.erase(it, saved_printers_.end());
        save_saved_printers();
        utils::Logger::instance().info("Removed printer: " + printer_id);
        return true;
    }

    return false;
}

std::vector<DiscoveredPrinter> PrinterDiscoveryManager::get_saved_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);
    return saved_printers_;
}

// Printer testing
bool PrinterDiscoveryManager::test_printer_connection(const std::string& printer_id) {
    auto printer = get_printer_by_id(printer_id);
    if (printer.id.empty()) {
        utils::Logger::instance().error("Printer not found: " + printer_id);
        return false;
    }

    return is_printer_reachable(printer);
}

// Progress monitoring
DiscoveryProgress PrinterDiscoveryManager::get_discovery_progress() const {
    std::lock_guard<std::mutex> lock(progress_mutex_);
    return progress_;
}

void PrinterDiscoveryManager::set_progress_callback(std::function<void(const DiscoveryProgress&)> callback) {
    std::lock_guard<std::mutex> lock(progress_mutex_);
    progress_callback_ = callback;
}

// Background discovery
void PrinterDiscoveryManager::start_background_discovery() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (background_discovering_) {
        return;
    }

    background_discovering_ = true;
    background_discovery_thread_ = std::thread(&PrinterDiscoveryManager::background_discovery_worker, this);

    utils::Logger::instance().info("Started background printer discovery");
}

void PrinterDiscoveryManager::stop_background_discovery() {
    {
        std::lock_guard<std::mutex> lock(config_mutex_);
        background_discovering_ = false;
    }

    if (background_discovery_thread_.joinable()) {
        background_discovery_thread_.join();
    }

    utils::Logger::instance().info("Stopped background printer discovery");
}

bool PrinterDiscoveryManager::is_background_discovery_enabled() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return background_discovering_;
}

// Private methods
void PrinterDiscoveryManager::discovery_worker() {
    std::vector<DiscoveredPrinter> results;

    try {
        switch (current_method_) {
            case DiscoveryMethod::AUTOMATIC_NETWORK:
                results = perform_network_discovery();
                break;
            case DiscoveryMethod::USB_SERIAL:
                results = perform_usb_discovery();
                break;
            case DiscoveryMethod::CLOUD_SERVICE:
                results = perform_cloud_discovery();
                break;
            case DiscoveryMethod::MDNS_BONJOUR:
                results = perform_service_discovery();
                break;
            default:
                utils::Logger::instance().warning("Unsupported discovery method");
                break;
        }

        // Update discovered printers
        {
            std::lock_guard<std::mutex> lock(printers_mutex_);
            discovered_printers_ = results;
        }

        // Emit discovery complete event
        if (discovery_complete_callback_) {
            discovery_complete_callback_(results);
        }

        update_progress(100, "Discovery complete", "Found " + std::to_string(results.size()) + " printers");

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Discovery worker error: " + std::string(e.what()));
        progress_.errors.push_back(e.what());
    }

    {
        std::lock_guard<std::mutex> lock(config_mutex_);
        discovering_ = false;
    }
}

void PrinterDiscoveryManager::background_discovery_worker() {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(config_mutex_);
            if (!background_discovering_) {
                break;
            }
        }

        // Perform background discovery
        try {
            auto results = perform_network_discovery();

            // Update discovered printers
            {
                std::lock_guard<std::mutex> lock(printers_mutex_);
                discovered_printers_ = results;
            }

            // Check for new printers
            for (const auto& printer : results) {
                emit_discovery_event(printer);
            }

        } catch (const std::exception& e) {
            utils::Logger::instance().error("Background discovery error: " + std::string(e.what()));
        }

        // Wait for next discovery cycle
        std::this_thread::sleep_for(config_.background_interval);
    }
}

// Discovery implementations
std::vector<DiscoveredPrinter> PrinterDiscoveryManager::perform_network_discovery() {
    std::vector<DiscoveredPrinter> results;

    if (!config_.enable_network_scan) {
        return results;
    }

    update_progress(10, "Network discovery", "Scanning network for printers");

    // Use intelligent discovery for network scanning
    if (intelligent_discovery_) {
        auto discoveries = intelligent_discovery_->discover_printers(config_.network_ranges);

        for (const auto& discovery : discoveries) {
            DiscoveredPrinter printer;
            printer.id = generate_printer_id();
            printer.name = discovery.name.empty() ? discovery.manufacturer + " " + discovery.model : discovery.name;
            printer.manufacturer = discovery.manufacturer;
            printer.model = discovery.model;
            printer.ip_address = discovery.ip_address;
            printer.port = 80;
            printer.connection_type = "network";
            printer.firmware_version = discovery.firmware_version;
            printer.discovered_at = discovery.discovered_at;
            printer.last_seen = discovery.last_seen;
            printer.confidence_score = discovery.confidence_score;

            if (validate_discovered_printer(printer)) {
                results.push_back(printer);
            }
        }
    }

    update_progress(90, "Network discovery", "Found " + std::to_string(results.size()) + " printers");
    return results;
}

std::vector<DiscoveredPrinter> PrinterDiscoveryManager::perform_usb_discovery() {
    update_progress(10, "USB discovery", "Scanning USB ports for printers");

    auto results = discover_usb_printers();

    update_progress(90, "USB discovery", "Found " + std::to_string(results.size()) + " printers");
    return results;
}

std::vector<DiscoveredPrinter> PrinterDiscoveryManager::perform_cloud_discovery() {
    std::vector<DiscoveredPrinter> results;

    if (!config_.enable_cloud_discovery) {
        return results;
    }

    update_progress(10, "Cloud discovery", "Querying cloud services");

    if (config_.enable_bambu_cloud) {
        auto bambu_printers = discover_bambu_cloud_printers("");
        results.insert(results.end(), bambu_printers.begin(), bambu_printers.end());
    }

    // Add other cloud services as needed

    update_progress(90, "Cloud discovery", "Found " + std::to_string(results.size()) + " printers");
    return results;
}

std::vector<DiscoveredPrinter> PrinterDiscoveryManager::perform_service_discovery() {
    std::vector<DiscoveredPrinter> results;

    update_progress(10, "Service discovery", "Scanning for printer services");

    // Use mDNS, UPnP, and other service discovery protocols
    if (intelligent_discovery_) {
        auto service_discoveries = intelligent_discovery_->discover_printers();

        for (const auto& discovery : service_discoveries) {
            DiscoveredPrinter printer;
            printer.id = generate_printer_id();
            printer.name = discovery.name.empty() ? discovery.manufacturer + " " + discovery.model : discovery.name;
            printer.manufacturer = discovery.manufacturer;
            printer.model = discovery.model;
            printer.ip_address = discovery.ip_address;
            printer.port = 80;
            printer.connection_type = "network";
            printer.discovered_at = discovery.discovered_at;
            printer.last_seen = discovery.last_seen;
            printer.confidence_score = discovery.confidence_score;

            if (validate_discovered_printer(printer)) {
                results.push_back(printer);
            }
        }
    }

    update_progress(90, "Service discovery", "Found " + std::to_string(results.size()) + " printers");
    return results;
}

// Helper methods
void PrinterDiscoveryManager::update_progress(int step, const std::string& stage, const std::string& message) {
    std::lock_guard<std::mutex> lock(progress_mutex_);

    progress_.current_step = step;
    progress_.current_stage = stage;
    progress_.status_message = message;
    progress_.progress = (step * 100) / 10; // Assume 10 steps total

    // Call progress callback if set
    if (progress_callback_) {
        progress_callback_(progress_);
    }
}

void PrinterDiscoveryManager::emit_discovery_event(const DiscoveredPrinter& printer) {
    if (printer_discovered_callback_) {
        printer_discovered_callback_(printer);
    }
}

void PrinterDiscoveryManager::emit_lost_event(const std::string& printer_id) {
    if (printer_lost_callback_) {
        printer_lost_callback_(printer_id);
    }
}

bool PrinterDiscoveryManager::validate_discovered_printer(const DiscoveredPrinter& printer) const {
    // Basic validation
    if (printer.id.empty() || printer.connection_type.empty()) {
        return false;
    }

    // Validate connection details
    if (printer.connection_type == "network" && printer.ip_address.empty()) {
        return false;
    }

    if (printer.connection_type == "usb" && printer.serial_port.empty()) {
        return false;
    }

    // Validate confidence score
    if (printer.confidence_score < 0.5) {
        return false;
    }

    return true;
}

DiscoveredPrinter PrinterDiscoveryManager::enhance_printer_info(const DiscoveredPrinter& printer) const {
    DiscoveredPrinter enhanced = printer;

    // Query capabilities
    enhanced.capabilities = query_printer_capabilities(printer);

    // Add supported materials based on manufacturer/model
    if (printer.manufacturer == "Bambu Lab") {
        enhanced.supported_materials = {"PLA", "ABS", "PETG", "TPU", "PET-CF", "PA-CF"};
    } else if (printer.manufacturer == "Prusa") {
        enhanced.supported_materials = {"PLA", "ABS", "PETG", "Flexible", "ASA", "PC"};
    } else if (printer.manufacturer == "Creality") {
        enhanced.supported_materials = {"PLA", "ABS", "PETG", "TPU", "Wood", "Metal"};
    } else {
        enhanced.supported_materials = {"PLA", "ABS", "PETG"}; // Generic support
    }

    return enhanced;
}

// Persistence methods
void PrinterDiscoveryManager::load_saved_printers() {
    try {
        std::ifstream file("saved_printers.json");
        if (file.is_open()) {
            nlohmann::json j;
            file >> j;

            std::lock_guard<std::mutex> lock(printers_mutex_);
            saved_printers_.clear();

            for (const auto& item : j) {
                DiscoveredPrinter printer;
                printer.id = item["id"];
                printer.name = item["name"];
                printer.manufacturer = item["manufacturer"];
                printer.model = item["model"];
                printer.ip_address = item["ip_address"];
                printer.port = item["port"];
                printer.serial_port = item["serial_port"];
                printer.connection_type = item["connection_type"];
                printer.firmware_version = item["firmware_version"];
                printer.is_configured = item["is_configured"];

                saved_printers_.push_back(printer);
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error loading saved printers: " + std::string(e.what()));
    }
}

void PrinterDiscoveryManager::save_saved_printers() {
    try {
        nlohmann::json j;

        {
            std::lock_guard<std::mutex> lock(printers_mutex_);
            for (const auto& printer : saved_printers_) {
                nlohmann::json item;
                item["id"] = printer.id;
                item["name"] = printer.name;
                item["manufacturer"] = printer.manufacturer;
                item["model"] = printer.model;
                item["ip_address"] = printer.ip_address;
                item["port"] = printer.port;
                item["serial_port"] = printer.serial_port;
                item["connection_type"] = printer.connection_type;
                item["firmware_version"] = printer.firmware_version;
                item["is_configured"] = printer.is_configured;

                j.push_back(item);
            }
        }

        std::ofstream file("saved_printers.json");
        file << j.dump(4);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error saving printers: " + std::string(e.what()));
    }
}

// Utility methods
std::string PrinterDiscoveryManager::generate_printer_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex = "0123456789abcdef";

    std::string id = "printer_";
    for (int i = 0; i < 8; ++i) {
        id += hex[dis(gen)];
    }

    return id;
}

bool PrinterDiscoveryManager::is_printer_reachable(const DiscoveredPrinter& printer) const {
    try {
        if (printer.connection_type == "network") {
            boost::asio::io_context io_context;
            boost::asio::ip::tcp::socket socket(io_context);
            boost::asio::ip::tcp::endpoint endpoint(
                boost::asio::ip::address::from_string(printer.ip_address), printer.port);

            return socket.connect(endpoint);
        } else if (printer.connection_type == "usb") {
            // Simple port availability check
            // In a real implementation, this would attempt serial communication
            return true;
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().debug("Printer reachability check failed: " + std::string(e.what()));
    }

    return false;
}

std::map<std::string, bool> PrinterDiscoveryManager::query_printer_capabilities(const DiscoveredPrinter& printer) const {
    std::map<std::string, bool> capabilities;

    // Default capabilities based on manufacturer/model
    if (printer.manufacturer == "Bambu Lab") {
        capabilities["camera"] = true;
        capabilities["flow_calibration"] = true;
        capabilities["vibration_calibration"] = true;
        capabilities["bed_leveling"] = true;
        capabilities["filament_sensor"] = true;
    } else if (printer.manufacturer == "Prusa") {
        capabilities["bed_leveling"] = true;
        capabilities["filament_sensor"] = true;
        capabilities["flow_calibration"] = true;
    } else if (printer.manufacturer == "Creality") {
        capabilities["bed_leveling"] = false; // May vary by model
        capabilities["filament_sensor"] = false;
    } else {
        // Generic printer capabilities
        capabilities["bed_leveling"] = false;
        capabilities["filament_sensor"] = false;
        capabilities["flow_calibration"] = false;
    }

    return capabilities;
}

} // namespace turbo_snail::printer::discovery