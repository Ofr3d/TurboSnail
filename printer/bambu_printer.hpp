/**
 * @file bambu_printer.hpp
 * @brief Minimal Bambu Lab printer interface
 */

#pragma once

#include <string>
#include <memory>

namespace turbo_snail {
namespace printer {

struct BambuPrinterConfig {
    std::string ip_address;
    std::string access_code;
    std::string model;
    bool is_connected = false;
};

struct BambuPrinterInfo {
    std::string name;
    std::string ip_address;
    std::string model;
    std::string serial_number;
    bool is_connected = false;
};

enum class BambuConnectionStatus {
    Disconnected,
    Connecting,
    Connected,
    Error
};

class BambuPrinter {
public:
    BambuPrinter() = default;
    ~BambuPrinter() = default;

    bool connect(const std::string& ip, const std::string& code) { return true; }
    bool disconnect() { return true; }
    bool is_connected() const { return false; }
    std::string get_status() const { return "Disconnected"; }

private:
    BambuPrinterConfig config_;
};

} // namespace printer
} // namespace turbo_snail