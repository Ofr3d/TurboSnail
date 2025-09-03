#include "printer_profile.hpp"
#include "../../utils/logging.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <sstream>
#include <iomanip>

namespace turbo_snail::config {

// Static member initialization
std::vector<PrinterProfile> PrinterProfileManager::oem_printers_;
std::vector<PrinterProfile> PrinterProfileManager::custom_printers_;

std::vector<PrinterProfile> PrinterProfileManager::load_printer_database() {
    utils::Logger::instance().info("Loading printer profile database");
    
    // Initialize OEM database if not already done
    if (oem_printers_.empty()) {
        initialize_oem_database();
    }
    
    // Combine OEM and custom printers
    std::vector<PrinterProfile> all_printers = oem_printers_;
    all_printers.insert(all_printers.end(), custom_printers_.begin(), custom_printers_.end());
    
    utils::Logger::instance().info("Loaded " + std::to_string(all_printers.size()) + " printer profiles");
    return all_printers;
}

bool PrinterProfileManager::save_custom_printer(const PrinterProfile& profile, bool requires_approval) {
    std::string error_message;
    if (!validate_printer_profile(profile, error_message)) {
        utils::Logger::instance().error("Invalid printer profile: " + error_message);
        return false;
    }
    
    // Add to custom printers with approval status
    PrinterProfile custom_profile = profile;
    custom_profile.is_oem_profile = false;
    
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    custom_profile.created_date = ss.str();
    custom_profile.last_modified = custom_profile.created_date;
    
    custom_printers_.push_back(custom_profile);
    
    utils::Logger::instance().info("Saved custom printer profile: " + profile.name);
    return true;
}

PrinterProfile PrinterProfileManager::get_printer_profile(const std::string& name) {
    // Search OEM printers first
    for (const auto& printer : oem_printers_) {
        if (printer.name == name) {
            return printer;
        }
    }
    
    // Search custom printers
    for (const auto& printer : custom_printers_) {
        if (printer.name == name) {
            return printer;
        }
    }
    
    // Return default printer if not found
    utils::Logger::instance().warn("Printer profile not found: " + name + ", returning default");
    return oem_printers_.empty() ? PrinterProfile{} : oem_printers_[0];
}

std::vector<std::string> PrinterProfileManager::get_available_printers() {
    std::vector<std::string> names;
    
    for (const auto& printer : oem_printers_) {
        names.push_back(printer.name + " (OEM)");
    }
    
    for (const auto& printer : custom_printers_) {
        names.push_back(printer.name + " (Custom)");
    }
    
    return names;
}

std::vector<PrinterProfile> PrinterProfileManager::get_oem_presets() {
    if (oem_printers_.empty()) {
        initialize_oem_database();
    }
    return oem_printers_;
}

std::vector<PrinterProfile> PrinterProfileManager::get_custom_printers() {
    return custom_printers_;
}

bool PrinterProfileManager::validate_printer_profile(const PrinterProfile& profile, std::string& error_message) {
    // Basic validation
    if (profile.name.empty()) {
        error_message = "Printer name cannot be empty";
        return false;
    }
    
    if (profile.build_volume_x <= 0 || profile.build_volume_y <= 0 || profile.build_volume_z <= 0) {
        error_message = "Build volume dimensions must be positive";
        return false;
    }
    
    if (profile.extruders.empty()) {
        error_message = "At least one extruder must be configured";
        return false;
    }
    
    // Validate extruders
    for (const auto& extruder : profile.extruders) {
        if (extruder.nozzle_diameter <= 0 || extruder.nozzle_diameter > 2.0) {
            error_message = "Invalid nozzle diameter: " + std::to_string(extruder.nozzle_diameter);
            return false;
        }
        
        if (extruder.max_temperature < 150 || extruder.max_temperature > 500) {
            error_message = "Invalid max temperature: " + std::to_string(extruder.max_temperature);
            return false;
        }
    }
    
    return true;
}

void PrinterProfileManager::initialize_oem_database() {
    utils::Logger::instance().info("Initializing OEM printer database");
    
    // Prusa i3 MK3S+
    PrinterProfile prusa_mk3s;
    prusa_mk3s.name = "Prusa i3 MK3S+";
    prusa_mk3s.manufacturer = "Prusa Research";
    prusa_mk3s.model = "MK3S+";
    prusa_mk3s.firmware_type = "marlin";
    prusa_mk3s.build_volume_x = 250.0;
    prusa_mk3s.build_volume_y = 210.0;
    prusa_mk3s.build_volume_z = 210.0;
    prusa_mk3s.supports_auto_bed_leveling = true;
    prusa_mk3s.has_filament_sensor = true;
    
    ExtruderConfig prusa_extruder;
    prusa_extruder.name = "E3D V6";
    prusa_extruder.manufacturer = "E3D";
    prusa_extruder.nozzle_diameter = 0.4;
    prusa_extruder.max_temperature = 300.0;
    prusa_extruder.retraction_length = 0.8;
    prusa_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA"};
    prusa_mk3s.extruders.push_back(prusa_extruder);
    
    prusa_mk3s.build_platform.name = "Magnetic Steel Sheet";
    prusa_mk3s.build_platform.type = "magnetic";
    prusa_mk3s.build_platform.width = 250.0;
    prusa_mk3s.build_platform.depth = 210.0;
    prusa_mk3s.build_platform.max_temperature = 120.0;
    prusa_mk3s.build_platform.color = "#ffa500";
    prusa_mk3s.build_platform.has_mesh_leveling = true;
    
    prusa_mk3s.start_gcode = "G28 ; home all axes\nG80 ; mesh bed leveling\nM104 S{nozzle_temperature}\nM140 S{bed_temperature}";
    prusa_mk3s.end_gcode = "G1 E-4 F1800\nG28 X Y\nM84";
    
    oem_printers_.push_back(prusa_mk3s);
    
    // Ender 3 V2
    PrinterProfile ender3;
    ender3.name = "Ender 3 V2";
    ender3.manufacturer = "Creality";
    ender3.model = "Ender 3 V2";
    ender3.build_volume_x = 220.0;
    ender3.build_volume_y = 220.0;
    ender3.build_volume_z = 250.0;
    
    ExtruderConfig ender_extruder;
    ender_extruder.name = "Bowden Extruder";
    ender_extruder.manufacturer = "Creality";
    ender_extruder.nozzle_diameter = 0.4;
    ender_extruder.max_temperature = 260.0;
    ender_extruder.retraction_length = 6.0; // Bowden tube
    ender_extruder.compatible_materials = {"PLA", "PETG", "ABS"};
    ender3.extruders.push_back(ender_extruder);
    
    ender3.build_platform.name = "Glass Bed";
    ender3.build_platform.type = "glass";
    ender3.build_platform.width = 220.0;
    ender3.build_platform.depth = 220.0;
    ender3.build_platform.max_temperature = 100.0;
    ender3.build_platform.color = "#e8f4f8";
    
    ender3.start_gcode = "G28 ; home all axes\nG92 E0 ; reset extruder";
    ender3.end_gcode = "G91\nG1 E-2 F2700\nG28 X Y\nM84";
    
    oem_printers_.push_back(ender3);
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_printers_.size()) + " OEM printer profiles");
}

std::string PrinterProfileManager::get_database_path() {
    return "config/printer_profiles.json";
}

bool PrinterProfileManager::approve_custom_printer(const std::string& name) {
    for (auto& printer : custom_printers_) {
        if (printer.name == name) {
            // Move to OEM database after approval
            printer.is_oem_profile = true;
            oem_printers_.push_back(printer);
            
            // Remove from custom database
            custom_printers_.erase(
                std::remove_if(custom_printers_.begin(), custom_printers_.end(),
                    [&name](const PrinterProfile& p) { return p.name == name; }),
                custom_printers_.end());
            
            utils::Logger::instance().info("Approved custom printer: " + name);
            return true;
        }
    }
    return false;
}

bool PrinterProfileManager::reject_custom_printer(const std::string& name, const std::string& reason) {
    auto it = std::remove_if(custom_printers_.begin(), custom_printers_.end(),
        [&name](const PrinterProfile& p) { return p.name == name; });
    
    if (it != custom_printers_.end()) {
        custom_printers_.erase(it, custom_printers_.end());
        utils::Logger::instance().info("Rejected custom printer: " + name + " - " + reason);
        return true;
    }
    return false;
}

} // namespace turbo_snail::config