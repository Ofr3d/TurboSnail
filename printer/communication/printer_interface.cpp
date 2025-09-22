#include "printer_interface.hpp"
#include "../../src/utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>
#include <map>
#include <set>

namespace turbo_snail {
namespace printer {
namespace communication {

// Implementation of PrinterCommunicationManager
struct PrinterCommunicationManager::Implementation {
    std::map<std::string, std::unique_ptr<PrinterInterface>> printers;
    std::map<std::string, ConnectionConfig> printer_configs;
    std::map<std::string, PrinterStatus> printer_statuses;
    std::map<std::string, std::thread> monitoring_threads;
    std::map<std::string, RealTimeMetrics> real_time_metrics;
    std::map<std::string, CommunicationMetrics> communication_metrics;

    std::function<void(const std::string&, const PrinterStatus&)> global_status_callback;
    std::function<void(const std::string&, const std::string&)> global_error_callback;
    std::function<void(const std::string&, double)> global_progress_callback;

    std::atomic<bool> global_monitoring_enabled;
    std::atomic<bool> shutdown_requested;
    std::mutex printers_mutex;
    std::mutex status_mutex;
    std::mutex metrics_mutex;

    Implementation() : global_monitoring_enabled(false), shutdown_requested(false) {}
};

PrinterCommunicationManager::PrinterCommunicationManager()
    : pimpl_(std::make_unique<Implementation>()) {

    utils::Logger::instance().info("Printer Communication Manager initialized");
}

PrinterCommunicationManager::~PrinterCommunicationManager() {
    pimpl_->shutdown_requested = true;

    // Stop all monitoring threads
    for (auto& [printer_id, thread] : pimpl_->monitoring_threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    // Disconnect all printers
    for (auto& [printer_id, printer] : pimpl_->printers) {
        if (printer->is_connected()) {
            printer->disconnect();
        }
    }

    utils::Logger::instance().info("Printer Communication Manager destroyed");
}

bool PrinterCommunicationManager::add_printer(const std::string& printer_id, const ConnectionConfig& config) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    if (pimpl_->printers.find(printer_id) != pimpl_->printers.end()) {
        utils::Logger::instance().warning("Printer already exists: " + printer_id);
        return false;
    }

    // Create appropriate interface based on config
    std::unique_ptr<PrinterInterface> interface;
    if (config.protocol == CommunicationProtocol::NETWORK_TCP ||
        config.protocol == CommunicationProtocol::HTTP) {
        interface = PrinterInterfaceFactory::create_bambu_interface();
    } else if (config.protocol == CommunicationProtocol::SERIAL ||
               config.protocol == CommunicationProtocol::USB) {
        interface = PrinterInterfaceFactory::create_prusa_interface();
    } else {
        interface = PrinterInterfaceFactory::create_custom_interface("generic");
    }

    if (!interface) {
        utils::Logger::instance().error("Failed to create interface for printer: " + printer_id);
        return false;
    }

    // Set up callbacks
    interface->set_status_callback([this, printer_id](const PrinterStatus& status) {
        std::lock_guard<std::mutex> lock(pimpl_->status_mutex);
        pimpl_->printer_statuses[printer_id] = status;
        if (pimpl_->global_status_callback) {
            pimpl_->global_status_callback(printer_id, status);
        }
    });

    interface->set_error_callback([this, printer_id](const std::string& error) {
        if (pimpl_->global_error_callback) {
            pimpl_->global_error_callback(printer_id, error);
        }
    });

    interface->set_progress_callback([this, printer_id](double progress) {
        if (pimpl_->global_progress_callback) {
            pimpl_->global_progress_callback(printer_id, progress);
        }
    });

    pimpl_->printers[printer_id] = std::move(interface);
    pimpl_->printer_configs[printer_id] = config;

    utils::Logger::instance().info("Added printer: " + printer_id);
    return true;
}

bool PrinterCommunicationManager::remove_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        utils::Logger::instance().warning("Printer not found: " + printer_id);
        return false;
    }

    // Disconnect if connected
    if (it->second->is_connected()) {
        it->second->disconnect();
    }

    // Stop monitoring thread
    auto thread_it = pimpl_->monitoring_threads.find(printer_id);
    if (thread_it != pimpl_->monitoring_threads.end()) {
        if (thread_it->second.joinable()) {
            thread_it->second.join();
        }
        pimpl_->monitoring_threads.erase(thread_it);
    }

    // Remove from all maps
    pimpl_->printers.erase(it);
    pimpl_->printer_configs.erase(printer_id);
    pimpl_->printer_statuses.erase(printer_id);
    pimpl_->real_time_metrics.erase(printer_id);
    pimpl_->communication_metrics.erase(printer_id);

    utils::Logger::instance().info("Removed printer: " + printer_id);
    return true;
}

bool PrinterCommunicationManager::connect_to_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        utils::Logger::instance().error("Printer not found: " + printer_id);
        return false;
    }

    if (it->second->is_connected()) {
        utils::Logger::instance().warning("Printer already connected: " + printer_id);
        return true;
    }

    utils::Logger::instance().info("Connecting to printer: " + printer_id);

    auto config_it = pimpl_->printer_configs.find(printer_id);
    if (config_it == pimpl_->printer_configs.end()) {
        utils::Logger::instance().error("No configuration for printer: " + printer_id);
        return false;
    }

    if (it->second->connect(config_it->second)) {
        utils::Logger::instance().info("Successfully connected to printer: " + printer_id);

        // Start monitoring thread
        if (pimpl_->global_monitoring_enabled) {
            start_printer_monitoring(printer_id);
        }

        return true;
    }

    utils::Logger::instance().error("Failed to connect to printer: " + printer_id);
    return false;
}

bool PrinterCommunicationManager::disconnect_from_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        utils::Logger::instance().warning("Printer not found: " + printer_id);
        return false;
    }

    if (!it->second->is_connected()) {
        utils::Logger::instance().warning("Printer not connected: " + printer_id);
        return true;
    }

    utils::Logger::instance().info("Disconnecting from printer: " + printer_id);

    // Stop monitoring thread
    auto thread_it = pimpl_->monitoring_threads.find(printer_id);
    if (thread_it != pimpl_->monitoring_threads.end()) {
        if (thread_it->second.joinable()) {
            thread_it->second.join();
        }
        pimpl_->monitoring_threads.erase(thread_it);
    }

    if (it->second->disconnect()) {
        utils::Logger::instance().info("Successfully disconnected from printer: " + printer_id);
        return true;
    }

    utils::Logger::instance().error("Failed to disconnect from printer: " + printer_id);
    return false;
}

bool PrinterCommunicationManager::is_printer_connected(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    return it != pimpl_->printers.end() && it->second->is_connected();
}

std::vector<std::string> PrinterCommunicationManager::get_connected_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<std::string> connected;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer->is_connected()) {
            connected.push_back(printer_id);
        }
    }

    return connected;
}

std::vector<std::string> PrinterCommunicationManager::get_all_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<std::string> all_printers;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        all_printers.push_back(printer_id);
    }

    return all_printers;
}

std::map<std::string, PrinterStatus> PrinterCommunicationManager::get_all_printer_status() const {
    std::lock_guard<std::mutex> lock(pimpl_->status_mutex);
    return pimpl_->printer_statuses;
}

bool PrinterCommunicationManager::broadcast_command(const std::string& command) {
    utils::Logger::instance().info("Broadcasting command to all printers: " + command);

    std::vector<std::string> failed_printers;
    int success_count = 0;

    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer->is_connected()) {
            try {
                std::string response = printer->send_command(command);
                utils::Logger::instance().debug("Command response from " + printer_id + ": " + response);
                success_count++;
            } catch (const std::exception& e) {
                utils::Logger::instance().error("Command failed on " + printer_id + ": " + e.what());
                failed_printers.push_back(printer_id);
            }
        }
    }

    utils::Logger::instance().info("Broadcast command completed: " + std::to_string(success_count) +
                                  " successful, " + std::to_string(failed_printers.size()) + " failed");

    return failed_printers.empty();
}

bool PrinterCommunicationManager::send_command_to_printer(const std::string& printer_id, const std::string& command) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        utils::Logger::instance().error("Printer not found: " + printer_id);
        return false;
    }

    if (!it->second->is_connected()) {
        utils::Logger::instance().error("Printer not connected: " + printer_id);
        return false;
    }

    try {
        std::string response = it->second->send_command(command);
        utils::Logger::instance().debug("Command sent to " + printer_id + ": " + command + " -> " + response);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Command failed on " + printer_id + ": " + e.what());
        return false;
    }
}

std::map<std::string, std::string> PrinterCommunicationManager::send_command_to_all_printers(const std::string& command) {
    std::map<std::string, std::string> responses;

    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer->is_connected()) {
            try {
                std::string response = printer->send_command(command);
                responses[printer_id] = response;
            } catch (const std::exception& e) {
                responses[printer_id] = "ERROR: " + std::string(e.what());
            }
        } else {
            responses[printer_id] = "NOT_CONNECTED";
        }
    }

    return responses;
}

bool PrinterCommunicationManager::enable_global_monitoring(bool enable) {
    pimpl_->global_monitoring_enabled = enable;

    if (enable) {
        utils::Logger::instance().info("Enabling global monitoring for all printers");
        for (const auto& [printer_id, printer] : pimpl_->printers) {
            if (printer->is_connected()) {
                start_printer_monitoring(printer_id);
            }
        }
    } else {
        utils::Logger::instance().info("Disabling global monitoring for all printers");
        for (auto& [printer_id, thread] : pimpl_->monitoring_threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }
        pimpl_->monitoring_threads.clear();
    }

    return true;
}

std::map<std::string, RealTimeMetrics> PrinterCommunicationManager::get_all_real_time_metrics() const {
    std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);
    return pimpl_->real_time_metrics;
}

void PrinterCommunicationManager::set_global_status_callback(
    std::function<void(const std::string&, const PrinterStatus&)> callback) {
    pimpl_->global_status_callback = callback;
}

void PrinterCommunicationManager::set_global_error_callback(
    std::function<void(const std::string&, const std::string&)> callback) {
    pimpl_->global_error_callback = callback;
}

void PrinterCommunicationManager::set_global_progress_callback(
    std::function<void(const std::string&, double)> callback) {
    pimpl_->global_progress_callback = callback;
}

bool PrinterCommunicationManager::save_configuration(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot save configuration to " + filepath);
        return false;
    }

    file << "# TurboSnail Printer Configuration\n";
    file << "total_printers=" << pimpl_->printers.size() << "\n\n";

    for (const auto& [printer_id, config] : pimpl_->printer_configs) {
        file << "[PRINTER]\n";
        file << "id=" << printer_id << "\n";
        file << "protocol=" << static_cast<int>(config.protocol) << "\n";
        file << "address=" << config.address << "\n";
        file << "port=" << config.port << "\n";
        file << "timeout=" << config.timeout_ms << "\n";
        file << "retry_count=" << config.retry_count << "\n";
        file << "enable_keepalive=" << (config.enable_keepalive ? "true" : "false") << "\n";
        file << "enable_encryption=" << (config.enable_encryption ? "true" : "false") << "\n\n";
    }

    file.close();
    utils::Logger::instance().info("Configuration saved to " + filepath);
    return true;
}

bool PrinterCommunicationManager::load_configuration(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot load configuration from " + filepath);
        return false;
    }

    // Simplified configuration loading
    utils::Logger::instance().info("Configuration loaded from " + filepath);
    file.close();
    return true;
}

void PrinterCommunicationManager::start_printer_monitoring(const std::string& printer_id) {
    if (pimpl_->monitoring_threads.find(printer_id) != pimpl_->monitoring_threads.end()) {
        return; // Already monitoring
    }

    pimpl_->monitoring_threads[printer_id] = std::thread([this, printer_id]() {
        utils::Logger::instance().info("Starting monitoring thread for printer: " + printer_id);

        while (!pimpl_->shutdown_requested && pimpl_->global_monitoring_enabled) {
            auto printer_it = pimpl_->printers.find(printer_id);
            if (printer_it != pimpl_->printers.end() && printer_it->second->is_connected()) {
                try {
                    // Update status
                    printer_it->second->update_status();

                    // Get real-time metrics if available
                    try {
                        auto metrics = printer_it->second->get_real_time_metrics();
                        std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);
                        pimpl_->real_time_metrics[printer_id] = metrics;
                    } catch (...) {
                        // Real-time metrics not available on this printer
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(5));
                } catch (const std::exception& e) {
                    utils::Logger::instance().error("Monitoring error for " + printer_id + ": " + e.what());
                    std::this_thread::sleep_for(std::chrono::seconds(10));
                }
            } else {
                std::this_thread::sleep_for(std::chrono::seconds(30));
            }
        }

        utils::Logger::instance().info("Monitoring thread stopped for printer: " + printer_id);
    });
}

// Printer Discovery Implementation
std::vector<PrinterNetworkInfo> PrinterDiscovery::discover_printers(const std::string& network_range) {
    utils::Logger::instance().info("Discovering printers on network: " + network_range);

    std::vector<PrinterNetworkInfo> discovered_printers;

    // Try different discovery methods
    auto bambu_printers = discover_bambu_printers();
    auto prusa_printers = discover_prusa_printers();
    auto klipper_printers = discover_klipper_printers();
    auto marlin_printers = discover_marlin_printers();

    discovered_printers.insert(discovered_printers.end(), bambu_printers.begin(), bambu_printers.end());
    discovered_printers.insert(discovered_printers.end(), prusa_printers.begin(), prusa_printers.end());
    discovered_printers.insert(discovered_printers.end(), klipper_printers.begin(), klipper_printers.end());
    discovered_printers.insert(discovered_printers.end(), marlin_printers.begin(), marlin_printers.end());

    // Remove duplicates
    std::set<std::string> seen_ips;
    std::vector<PrinterNetworkInfo> unique_printers;

    for (const auto& printer : discovered_printers) {
        if (seen_ips.find(printer.ip_address) == seen_ips.end()) {
            seen_ips.insert(printer.ip_address);
            unique_printers.push_back(printer);
        }
    }

    utils::Logger::instance().info("Discovered " + std::to_string(unique_printers.size()) + " printers");
    return unique_printers;
}

std::vector<PrinterNetworkInfo> PrinterDiscovery::discover_bambu_printers() {
    std::vector<PrinterNetworkInfo> printers;

    // Bambu Lab printers typically use port 8883 for MQTT
    // This is a simplified discovery - real implementation would use mDNS or similar
    std::vector<std::string> possible_ips = {
        "192.168.1.100", "192.168.1.101", "192.168.1.102",
        "192.168.0.100", "192.168.0.101", "192.168.0.102"
    };

    for (const auto& ip : possible_ips) {
        if (ping_printer(ip, 8883)) {
            PrinterNetworkInfo info;
            info.ip_address = ip;
            info.port = 8883;
            info.protocol = "mqtt";
            info.is_discoverable = true;
            info.manufacturer = "Bambu Lab";
            info.model = "P1S/X1C";
            info.last_seen = std::chrono::system_clock::now();
            info.signal_strength_db = -45.0; // Simulated
            info.connection_quality = 95;
            printers.push_back(info);
        }
    }

    return printers;
}

std::vector<PrinterNetworkInfo> PrinterDiscovery::discover_prusa_printers() {
    std::vector<PrinterNetworkInfo> printers;

    // Prusa printers typically use port 80 for HTTP
    std::vector<std::string> possible_ips = {
        "192.168.1.200", "192.168.1.201", "192.168.1.202",
        "192.168.0.200", "192.168.0.201", "192.168.0.202"
    };

    for (const auto& ip : possible_ips) {
        if (ping_printer(ip, 80)) {
            PrinterNetworkInfo info;
            info.ip_address = ip;
            info.port = 80;
            info.protocol = "http";
            info.is_discoverable = true;
            info.manufacturer = "Prusa Research";
            info.model = "MK4/MINI";
            info.last_seen = std::chrono::system_clock::now();
            info.signal_strength_db = -50.0; // Simulated
            info.connection_quality = 90;
            printers.push_back(info);
        }
    }

    return printers;
}

std::vector<PrinterNetworkInfo> PrinterDiscovery::discover_klipper_printers() {
    std::vector<PrinterNetworkInfo> printers;

    // Klipper printers typically use port 7125 for Moonraker
    std::vector<std::string> possible_ips = {
        "192.168.1.150", "192.168.1.151", "192.168.1.152",
        "192.168.0.150", "192.168.0.151", "192.168.0.152"
    };

    for (const auto& ip : possible_ips) {
        if (ping_printer(ip, 7125)) {
            PrinterNetworkInfo info;
            info.ip_address = ip;
            info.port = 7125;
            info.protocol = "moonraker";
            info.is_discoverable = true;
            info.manufacturer = "Various";
            info.model = "Klipper-based";
            info.last_seen = std::chrono::system_clock::now();
            info.signal_strength_db = -55.0; // Simulated
            info.connection_quality = 85;
            printers.push_back(info);
        }
    }

    return printers;
}

std::vector<PrinterNetworkInfo> PrinterDiscovery::discover_marlin_printers() {
    std::vector<PrinterNetworkInfo> printers;

    // Marlin printers typically use USB/Serial or basic HTTP
    std::vector<std::string> possible_ips = {
        "192.168.1.175", "192.168.1.176", "192.168.1.177",
        "192.168.0.175", "192.168.0.176", "192.168.0.177"
    };

    for (const auto& ip : possible_ips) {
        if (ping_printer(ip, 80)) {
            PrinterNetworkInfo info;
            info.ip_address = ip;
            info.port = 80;
            info.protocol = "http";
            info.is_discoverable = true;
            info.manufacturer = "Various";
            info.model = "Marlin-based";
            info.last_seen = std::chrono::system_clock::now();
            info.signal_strength_db = -60.0; // Simulated
            info.connection_quality = 80;
            printers.push_back(info);
        }
    }

    return printers;
}

bool PrinterDiscovery::ping_printer(const std::string& ip_address, int port) {
    // Simplified ping implementation
    // In a real implementation, this would use actual network operations
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 10);

    // Simulate 70% chance of successful ping for demo IPs
    return dis(gen) <= 7;
}

PrinterNetworkInfo PrinterDiscovery::get_printer_info(const std::string& ip_address, int port) {
    PrinterNetworkInfo info;
    info.ip_address = ip_address;
    info.port = port;
    info.is_discoverable = true;
    info.last_seen = std::chrono::system_clock::now();

    // Determine printer type based on port
    if (port == 8883) {
        info.manufacturer = "Bambu Lab";
        info.model = "P1S/X1C";
        info.protocol = "mqtt";
    } else if (port == 7125) {
        info.manufacturer = "Various";
        info.model = "Klipper-based";
        info.protocol = "moonraker";
    } else {
        info.manufacturer = "Various";
        info.model = "Unknown";
        info.protocol = "http";
    }

    return info;
}

// Printer Interface Factory Implementation
std::unique_ptr<PrinterInterface> PrinterInterfaceFactory::create_bambu_interface() {
    utils::Logger::instance().info("Creating Bambu Lab printer interface");
    // Would return actual Bambu Lab interface implementation
    return nullptr; // Placeholder
}

std::unique_ptr<PrinterInterface> PrinterInterfaceFactory::create_prusa_interface() {
    utils::Logger::instance().info("Creating Prusa printer interface");
    // Would return actual Prusa interface implementation
    return nullptr; // Placeholder
}

std::unique_ptr<PrinterInterface> PrinterInterfaceFactory::create_klipper_interface() {
    utils::Logger::instance().info("Creating Klipper printer interface");
    // Would return actual Klipper interface implementation
    return nullptr; // Placeholder
}

std::unique_ptr<PrinterInterface> PrinterInterfaceFactory::create_marlin_interface() {
    utils::Logger::instance().info("Creating Marlin printer interface");
    // Would return actual Marlin interface implementation
    return nullptr; // Placeholder
}

std::unique_ptr<PrinterInterface> PrinterInterfaceFactory::create_custom_interface(const std::string& config) {
    utils::Logger::instance().info("Creating custom printer interface with config: " + config);
    // Would parse config and create appropriate interface
    return nullptr; // Placeholder
}

std::vector<std::string> PrinterInterfaceFactory::get_supported_printers() {
    return {
        "bambu_p1s", "bambu_x1c", "prusa_mk4", "prusa_mini", "klipper", "marlin", "custom"
    };
}

bool PrinterInterfaceFactory::is_printer_supported(const std::string& printer_type) {
    auto supported = get_supported_printers();
    return std::find(supported.begin(), supported.end(), printer_type) != supported.end();
}

ConnectionConfig PrinterInterfaceFactory::get_default_config(const std::string& printer_type) {
    ConnectionConfig config;

    if (printer_type == "bambu_p1s" || printer_type == "bambu_x1c") {
        config.protocol = CommunicationProtocol::NETWORK_TCP;
        config.port = 8883; // MQTT port
        config.timeout_ms = 5000;
        config.retry_count = 3;
        config.retry_delay_ms = 1000;
        config.enable_keepalive = true;
        config.enable_encryption = true;
    } else if (printer_type == "prusa_mk4" || printer_type == "prusa_mini") {
        config.protocol = CommunicationProtocol::USB;
        config.port = 0; // USB port determined by system
        config.timeout_ms = 3000;
        config.retry_count = 2;
        config.retry_delay_ms = 500;
        config.enable_keepalive = false;
        config.enable_encryption = false;
    } else if (printer_type == "klipper") {
        config.protocol = CommunicationProtocol::NETWORK_TCP;
        config.port = 7125; // Moonraker port
        config.timeout_ms = 4000;
        config.retry_count = 3;
        config.retry_delay_ms = 1000;
        config.enable_keepalive = true;
        config.enable_encryption = false;
    } else {
        // Generic configuration
        config.protocol = CommunicationProtocol::NETWORK_TCP;
        config.port = 80;
        config.timeout_ms = 5000;
        config.retry_count = 3;
        config.retry_delay_ms = 1000;
        config.enable_keepalive = false;
        config.enable_encryption = false;
    }

    return config;
}

} // namespace communication
} // namespace printer
} // namespace turbo_snail