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

// Comprehensive printer database implementation
std::vector<PrinterProfile> create_comprehensive_printer_database() {
    std::vector<PrinterProfile> printers;
    
    // === BAMBU LAB PRINTERS === (Market leaders in 2024-2025)
    
    // Bambu Lab A1 Mini
    PrinterProfile a1_mini;
    a1_mini.name = "Bambu A1 Mini";
    a1_mini.manufacturer = "Bambu Lab";
    a1_mini.model = "A1 Mini";
    a1_mini.firmware_type = "bambu";
    a1_mini.build_volume_x = 180.0;
    a1_mini.build_volume_y = 180.0;
    a1_mini.build_volume_z = 180.0;
    a1_mini.supports_auto_bed_leveling = true;
    a1_mini.has_filament_sensor = true;
    a1_mini.supports_multi_material = false;
    
    ExtruderConfig a1_mini_extruder;
    a1_mini_extruder.name = "Bambu Lab Hotend";
    a1_mini_extruder.manufacturer = "Bambu Lab";
    a1_mini_extruder.nozzle_diameter = 0.4;
    a1_mini_extruder.max_temperature = 300.0;
    a1_mini_extruder.retraction_length = 0.8;
    a1_mini_extruder.retraction_speed = 30.0;
    a1_mini_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PLA-CF", "PETG-CF"};
    a1_mini.extruders.push_back(a1_mini_extruder);
    
    a1_mini.build_platform.name = "Textured PEI Plate";
    a1_mini.build_platform.type = "pei";
    a1_mini.build_platform.width = 180.0;
    a1_mini.build_platform.depth = 180.0;
    a1_mini.build_platform.max_temperature = 100.0;
    a1_mini.build_platform.color = "#2a2a2a";
    a1_mini.build_platform.has_auto_leveling = true;
    a1_mini.build_platform.has_mesh_leveling = true;
    
    printers.push_back(a1_mini);
    
    // Bambu Lab A1
    PrinterProfile a1;
    a1.name = "Bambu A1";
    a1.manufacturer = "Bambu Lab";
    a1.model = "A1";
    a1.firmware_type = "bambu";
    a1.build_volume_x = 256.0;
    a1.build_volume_y = 256.0;
    a1.build_volume_z = 256.0;
    a1.supports_auto_bed_leveling = true;
    a1.has_filament_sensor = true;
    a1.supports_multi_material = true; // AMS Lite compatible
    
    ExtruderConfig a1_extruder;
    a1_extruder.name = "Bambu Lab Hotend";
    a1_extruder.manufacturer = "Bambu Lab";
    a1_extruder.nozzle_diameter = 0.4;
    a1_extruder.max_temperature = 300.0;
    a1_extruder.retraction_length = 0.8;
    a1_extruder.retraction_speed = 30.0;
    a1_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PLA-CF", "PETG-CF", "TPU"};
    a1.extruders.push_back(a1_extruder);
    
    a1.build_platform.name = "Textured PEI Plate";
    a1.build_platform.type = "pei";
    a1.build_platform.width = 256.0;
    a1.build_platform.depth = 256.0;
    a1.build_platform.max_temperature = 100.0;
    a1.build_platform.color = "#2a2a2a";
    a1.build_platform.has_auto_leveling = true;
    a1.build_platform.has_mesh_leveling = true;
    
    printers.push_back(a1);
    
    // Bambu Lab X1 Carbon
    PrinterProfile x1c;
    x1c.name = "Bambu X1 Carbon";
    x1c.manufacturer = "Bambu Lab";
    x1c.model = "X1C";
    x1c.firmware_type = "bambu";
    x1c.build_volume_x = 256.0;
    x1c.build_volume_y = 256.0;
    x1c.build_volume_z = 256.0;
    x1c.supports_auto_bed_leveling = true;
    x1c.has_filament_sensor = true;
    x1c.supports_multi_material = true; // AMS compatible
    x1c.has_heated_chamber = true;
    
    ExtruderConfig x1c_extruder;
    x1c_extruder.name = "Bambu Lab All-Metal Hotend";
    x1c_extruder.manufacturer = "Bambu Lab";
    x1c_extruder.nozzle_diameter = 0.4;
    x1c_extruder.max_temperature = 300.0;
    x1c_extruder.retraction_length = 0.8;
    x1c_extruder.retraction_speed = 35.0;
    x1c_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PC", "PA", "PLA-CF", "PETG-CF", "PA-CF", "PET-CF"};
    x1c.extruders.push_back(x1c_extruder);
    
    x1c.build_platform.name = "Cool Plate";
    x1c.build_platform.type = "pei";
    x1c.build_platform.width = 256.0;
    x1c.build_platform.depth = 256.0;
    x1c.build_platform.max_temperature = 100.0;
    x1c.build_platform.color = "#1a1a1a";
    x1c.build_platform.has_auto_leveling = true;
    x1c.build_platform.has_mesh_leveling = true;
    
    printers.push_back(x1c);
    
    // === PRUSA RESEARCH PRINTERS ===
    
    // Prusa MK4
    PrinterProfile prusa_mk4;
    prusa_mk4.name = "Prusa MK4";
    prusa_mk4.manufacturer = "Prusa Research";
    prusa_mk4.model = "MK4";
    prusa_mk4.firmware_type = "marlin";
    prusa_mk4.build_volume_x = 250.0;
    prusa_mk4.build_volume_y = 210.0;
    prusa_mk4.build_volume_z = 220.0;
    prusa_mk4.supports_auto_bed_leveling = true;
    prusa_mk4.has_filament_sensor = true;
    prusa_mk4.supports_multi_material = true; // MMU3 compatible
    
    ExtruderConfig prusa_mk4_extruder;
    prusa_mk4_extruder.name = "Prusa Nextruder";
    prusa_mk4_extruder.manufacturer = "Prusa Research";
    prusa_mk4_extruder.nozzle_diameter = 0.4;
    prusa_mk4_extruder.max_temperature = 300.0;
    prusa_mk4_extruder.retraction_length = 0.8;
    prusa_mk4_extruder.retraction_speed = 70.0;
    prusa_mk4_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PC", "PA", "FLEX", "WOOD", "METAL"};
    prusa_mk4.extruders.push_back(prusa_mk4_extruder);
    
    prusa_mk4.build_platform.name = "Satin Steel Sheet";
    prusa_mk4.build_platform.type = "magnetic";
    prusa_mk4.build_platform.width = 250.0;
    prusa_mk4.build_platform.depth = 210.0;
    prusa_mk4.build_platform.max_temperature = 120.0;
    prusa_mk4.build_platform.color = "#c0c0c0";
    prusa_mk4.build_platform.has_mesh_leveling = true;
    
    printers.push_back(prusa_mk4);
    
    // === CREALITY PRINTERS ===
    
    // Ender 3 V2 (Most popular budget printer)
    PrinterProfile ender3_v2;
    ender3_v2.name = "Ender 3 V2";
    ender3_v2.manufacturer = "Creality";
    ender3_v2.model = "Ender 3 V2";
    ender3_v2.firmware_type = "marlin";
    ender3_v2.build_volume_x = 220.0;
    ender3_v2.build_volume_y = 220.0;
    ender3_v2.build_volume_z = 250.0;
    
    ExtruderConfig ender3_v2_extruder;
    ender3_v2_extruder.name = "Bowden Extruder";
    ender3_v2_extruder.manufacturer = "Creality";
    ender3_v2_extruder.nozzle_diameter = 0.4;
    ender3_v2_extruder.max_temperature = 260.0;
    ender3_v2_extruder.retraction_length = 6.0;
    ender3_v2_extruder.retraction_speed = 25.0;
    ender3_v2_extruder.compatible_materials = {"PLA", "PETG", "ABS", "TPU"};
    ender3_v2.extruders.push_back(ender3_v2_extruder);
    
    ender3_v2.build_platform.name = "Glass Bed";
    ender3_v2.build_platform.type = "glass";
    ender3_v2.build_platform.width = 220.0;
    ender3_v2.build_platform.depth = 220.0;
    ender3_v2.build_platform.max_temperature = 100.0;
    ender3_v2.build_platform.color = "#e8f4f8";
    
    printers.push_back(ender3_v2);
    
    // Creality K1 Max (High speed printer)
    PrinterProfile k1_max;
    k1_max.name = "Creality K1 Max";
    k1_max.manufacturer = "Creality";
    k1_max.model = "K1 Max";
    k1_max.firmware_type = "klipper";
    k1_max.build_volume_x = 300.0;
    k1_max.build_volume_y = 300.0;
    k1_max.build_volume_z = 300.0;
    k1_max.supports_auto_bed_leveling = true;
    k1_max.has_filament_sensor = true;
    k1_max.has_heated_chamber = true;
    
    ExtruderConfig k1_max_extruder;
    k1_max_extruder.name = "Unicorn All-Metal Hotend";
    k1_max_extruder.manufacturer = "Creality";
    k1_max_extruder.nozzle_diameter = 0.4;
    k1_max_extruder.max_temperature = 300.0;
    k1_max_extruder.retraction_length = 0.8;
    k1_max_extruder.retraction_speed = 40.0;
    k1_max_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PA", "TPU"};
    k1_max.extruders.push_back(k1_max_extruder);
    
    k1_max.build_platform.name = "PEI Flexible Plate";
    k1_max.build_platform.type = "pei";
    k1_max.build_platform.width = 300.0;
    k1_max.build_platform.depth = 300.0;
    k1_max.build_platform.max_temperature = 100.0;
    k1_max.build_platform.color = "#2a2a2a";
    k1_max.build_platform.has_auto_leveling = true;
    
    printers.push_back(k1_max);
    
    // === SOVOL PRINTERS === (Popular budget to mid-range)
    
    // Sovol SV06 Plus
    PrinterProfile sv06_plus;
    sv06_plus.name = "Sovol SV06 Plus";
    sv06_plus.manufacturer = "Sovol";
    sv06_plus.model = "SV06 Plus";
    sv06_plus.firmware_type = "marlin";
    sv06_plus.build_volume_x = 300.0;
    sv06_plus.build_volume_y = 300.0;
    sv06_plus.build_volume_z = 340.0;
    sv06_plus.supports_auto_bed_leveling = true;
    sv06_plus.has_filament_sensor = true;
    
    ExtruderConfig sv06_plus_extruder;
    sv06_plus_extruder.name = "Direct Drive Extruder";
    sv06_plus_extruder.manufacturer = "Sovol";
    sv06_plus_extruder.nozzle_diameter = 0.4;
    sv06_plus_extruder.max_temperature = 300.0;
    sv06_plus_extruder.retraction_length = 1.0;
    sv06_plus_extruder.retraction_speed = 35.0;
    sv06_plus_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "TPU", "WOOD"};
    sv06_plus.extruders.push_back(sv06_plus_extruder);
    
    sv06_plus.build_platform.name = "PEI Spring Steel";
    sv06_plus.build_platform.type = "pei";
    sv06_plus.build_platform.width = 300.0;
    sv06_plus.build_platform.depth = 300.0;
    sv06_plus.build_platform.max_temperature = 100.0;
    sv06_plus.build_platform.color = "#2a2a2a";
    sv06_plus.build_platform.has_auto_leveling = true;
    
    printers.push_back(sv06_plus);
    
    // Sovol SV07
    PrinterProfile sv07;
    sv07.name = "Sovol SV07";
    sv07.manufacturer = "Sovol";
    sv07.model = "SV07";
    sv07.firmware_type = "klipper";
    sv07.build_volume_x = 220.0;
    sv07.build_volume_y = 220.0;
    sv07.build_volume_z = 280.0;
    sv07.supports_auto_bed_leveling = true;
    sv07.has_filament_sensor = true;
    
    ExtruderConfig sv07_extruder;
    sv07_extruder.name = "Direct Drive All-Metal";
    sv07_extruder.manufacturer = "Sovol";
    sv07_extruder.nozzle_diameter = 0.4;
    sv07_extruder.max_temperature = 300.0;
    sv07_extruder.retraction_length = 0.8;
    sv07_extruder.retraction_speed = 40.0;
    sv07_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PA", "PC", "TPU"};
    sv07.extruders.push_back(sv07_extruder);
    
    sv07.build_platform.name = "PEI Magnetic Plate";
    sv07.build_platform.type = "pei";
    sv07.build_platform.width = 220.0;
    sv07.build_platform.depth = 220.0;
    sv07.build_platform.max_temperature = 110.0;
    sv07.build_platform.color = "#2a2a2a";
    sv07.build_platform.has_auto_leveling = true;
    
    printers.push_back(sv07);
    
    // === ELEGOO PRINTERS ===
    
    // Elegoo Neptune 4 Max
    PrinterProfile neptune_4_max;
    neptune_4_max.name = "Elegoo Neptune 4 Max";
    neptune_4_max.manufacturer = "Elegoo";
    neptune_4_max.model = "Neptune 4 Max";
    neptune_4_max.firmware_type = "klipper";
    neptune_4_max.build_volume_x = 420.0;
    neptune_4_max.build_volume_y = 420.0;
    neptune_4_max.build_volume_z = 500.0;
    neptune_4_max.supports_auto_bed_leveling = true;
    neptune_4_max.has_filament_sensor = true;
    
    ExtruderConfig neptune_4_max_extruder;
    neptune_4_max_extruder.name = "Direct Drive Extruder";
    neptune_4_max_extruder.manufacturer = "Elegoo";
    neptune_4_max_extruder.nozzle_diameter = 0.4;
    neptune_4_max_extruder.max_temperature = 300.0;
    neptune_4_max_extruder.retraction_length = 1.0;
    neptune_4_max_extruder.retraction_speed = 40.0;
    neptune_4_max_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "TPU", "WOOD", "CARBON"};
    neptune_4_max.extruders.push_back(neptune_4_max_extruder);
    
    neptune_4_max.build_platform.name = "PEI Flexible Plate";
    neptune_4_max.build_platform.type = "pei";
    neptune_4_max.build_platform.width = 420.0;
    neptune_4_max.build_platform.depth = 420.0;
    neptune_4_max.build_platform.max_temperature = 110.0;
    neptune_4_max.build_platform.color = "#2a2a2a";
    neptune_4_max.build_platform.has_auto_leveling = true;
    
    printers.push_back(neptune_4_max);
    
    // Elegoo Neptune 3 Plus
    PrinterProfile neptune_3_plus;
    neptune_3_plus.name = "Elegoo Neptune 3 Plus";
    neptune_3_plus.manufacturer = "Elegoo";
    neptune_3_plus.model = "Neptune 3 Plus";
    neptune_3_plus.firmware_type = "marlin";
    neptune_3_plus.build_volume_x = 300.0;
    neptune_3_plus.build_volume_y = 300.0;
    neptune_3_plus.build_volume_z = 400.0;
    neptune_3_plus.supports_auto_bed_leveling = true;
    neptune_3_plus.has_filament_sensor = true;
    
    ExtruderConfig neptune_3_plus_extruder;
    neptune_3_plus_extruder.name = "Bowden Extruder";
    neptune_3_plus_extruder.manufacturer = "Elegoo";
    neptune_3_plus_extruder.nozzle_diameter = 0.4;
    neptune_3_plus_extruder.max_temperature = 260.0;
    neptune_3_plus_extruder.retraction_length = 6.0;
    neptune_3_plus_extruder.retraction_speed = 35.0;
    neptune_3_plus_extruder.compatible_materials = {"PLA", "PETG", "ABS", "TPU"};
    neptune_3_plus.extruders.push_back(neptune_3_plus_extruder);
    
    neptune_3_plus.build_platform.name = "Glass Bed";
    neptune_3_plus.build_platform.type = "glass";
    neptune_3_plus.build_platform.width = 300.0;
    neptune_3_plus.build_platform.depth = 300.0;
    neptune_3_plus.build_platform.max_temperature = 100.0;
    neptune_3_plus.build_platform.color = "#e8f4f8";
    neptune_3_plus.build_platform.has_auto_leveling = true;
    
    printers.push_back(neptune_3_plus);
    
    // === TRONXY PRINTERS === (Large format specialists)
    
    // Tronxy X5SA Pro
    PrinterProfile x5sa_pro;
    x5sa_pro.name = "Tronxy X5SA Pro";
    x5sa_pro.manufacturer = "Tronxy";
    x5sa_pro.model = "X5SA Pro";
    x5sa_pro.firmware_type = "marlin";
    x5sa_pro.build_volume_x = 330.0;
    x5sa_pro.build_volume_y = 330.0;
    x5sa_pro.build_volume_z = 400.0;
    x5sa_pro.supports_auto_bed_leveling = true;
    x5sa_pro.has_filament_sensor = true;
    
    ExtruderConfig x5sa_pro_extruder;
    x5sa_pro_extruder.name = "Titan Direct Drive";
    x5sa_pro_extruder.manufacturer = "Tronxy";
    x5sa_pro_extruder.nozzle_diameter = 0.4;
    x5sa_pro_extruder.max_temperature = 300.0;
    x5sa_pro_extruder.retraction_length = 1.5;
    x5sa_pro_extruder.retraction_speed = 30.0;
    x5sa_pro_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "TPU", "WOOD", "METAL"};
    x5sa_pro.extruders.push_back(x5sa_pro_extruder);
    
    x5sa_pro.build_platform.name = "Glass with PEI";
    x5sa_pro.build_platform.type = "glass";
    x5sa_pro.build_platform.width = 330.0;
    x5sa_pro.build_platform.depth = 330.0;
    x5sa_pro.build_platform.max_temperature = 100.0;
    x5sa_pro.build_platform.color = "#e8f4f8";
    x5sa_pro.build_platform.has_auto_leveling = true;
    
    printers.push_back(x5sa_pro);
    
    // Tronxy XY-2 Pro
    PrinterProfile xy2_pro;
    xy2_pro.name = "Tronxy XY-2 Pro";
    xy2_pro.manufacturer = "Tronxy";
    xy2_pro.model = "XY-2 Pro";
    xy2_pro.firmware_type = "marlin";
    xy2_pro.build_volume_x = 255.0;
    xy2_pro.build_volume_y = 255.0;
    xy2_pro.build_volume_z = 260.0;
    xy2_pro.supports_auto_bed_leveling = true;
    xy2_pro.has_filament_sensor = true;
    
    ExtruderConfig xy2_pro_extruder;
    xy2_pro_extruder.name = "Direct Drive Extruder";
    xy2_pro_extruder.manufacturer = "Tronxy";
    xy2_pro_extruder.nozzle_diameter = 0.4;
    xy2_pro_extruder.max_temperature = 260.0;
    xy2_pro_extruder.retraction_length = 1.0;
    xy2_pro_extruder.retraction_speed = 35.0;
    xy2_pro_extruder.compatible_materials = {"PLA", "PETG", "ABS", "TPU"};
    xy2_pro.extruders.push_back(xy2_pro_extruder);
    
    xy2_pro.build_platform.name = "Glass Bed";
    xy2_pro.build_platform.type = "glass";
    xy2_pro.build_platform.width = 255.0;
    xy2_pro.build_platform.depth = 255.0;
    xy2_pro.build_platform.max_temperature = 100.0;
    xy2_pro.build_platform.color = "#e8f4f8";
    xy2_pro.build_platform.has_auto_leveling = true;
    
    printers.push_back(xy2_pro);
    
    // === MORE PRUSA PRINTERS === (Complete the lineup)
    
    // Prusa MINI+
    PrinterProfile prusa_mini;
    prusa_mini.name = "Prusa MINI+";
    prusa_mini.manufacturer = "Prusa Research";
    prusa_mini.model = "MINI+";
    prusa_mini.firmware_type = "marlin";
    prusa_mini.build_volume_x = 180.0;
    prusa_mini.build_volume_y = 180.0;
    prusa_mini.build_volume_z = 180.0;
    prusa_mini.supports_auto_bed_leveling = true;
    prusa_mini.has_filament_sensor = true;
    
    ExtruderConfig prusa_mini_extruder;
    prusa_mini_extruder.name = "Prusa MINI Hotend";
    prusa_mini_extruder.manufacturer = "Prusa Research";
    prusa_mini_extruder.nozzle_diameter = 0.4;
    prusa_mini_extruder.max_temperature = 280.0;
    prusa_mini_extruder.retraction_length = 3.2;
    prusa_mini_extruder.retraction_speed = 70.0;
    prusa_mini_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "FLEX"};
    prusa_mini.extruders.push_back(prusa_mini_extruder);
    
    prusa_mini.build_platform.name = "Magnetic Steel Sheet";
    prusa_mini.build_platform.type = "magnetic";
    prusa_mini.build_platform.width = 180.0;
    prusa_mini.build_platform.depth = 180.0;
    prusa_mini.build_platform.max_temperature = 100.0;
    prusa_mini.build_platform.color = "#ffa500";
    prusa_mini.build_platform.has_mesh_leveling = true;
    
    printers.push_back(prusa_mini);
    
    // Prusa MK3S+
    PrinterProfile prusa_mk3s;
    prusa_mk3s.name = "Prusa MK3S+";
    prusa_mk3s.manufacturer = "Prusa Research";
    prusa_mk3s.model = "MK3S+";
    prusa_mk3s.firmware_type = "marlin";
    prusa_mk3s.build_volume_x = 250.0;
    prusa_mk3s.build_volume_y = 210.0;
    prusa_mk3s.build_volume_z = 210.0;
    prusa_mk3s.supports_auto_bed_leveling = true;
    prusa_mk3s.has_filament_sensor = true;
    
    ExtruderConfig prusa_mk3s_extruder;
    prusa_mk3s_extruder.name = "E3D V6";
    prusa_mk3s_extruder.manufacturer = "E3D";
    prusa_mk3s_extruder.nozzle_diameter = 0.4;
    prusa_mk3s_extruder.max_temperature = 300.0;
    prusa_mk3s_extruder.retraction_length = 0.8;
    prusa_mk3s_extruder.retraction_speed = 35.0;
    prusa_mk3s_extruder.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "FLEX", "WOOD", "METAL"};
    prusa_mk3s.extruders.push_back(prusa_mk3s_extruder);
    
    prusa_mk3s.build_platform.name = "Magnetic Steel Sheet";
    prusa_mk3s.build_platform.type = "magnetic";
    prusa_mk3s.build_platform.width = 250.0;
    prusa_mk3s.build_platform.depth = 210.0;
    prusa_mk3s.build_platform.max_temperature = 120.0;
    prusa_mk3s.build_platform.color = "#ffa500";
    prusa_mk3s.build_platform.has_mesh_leveling = true;
    
    printers.push_back(prusa_mk3s);
    
    return printers;
}

void PrinterProfileManager::initialize_oem_database() {
    utils::Logger::instance().info("Initializing comprehensive OEM printer database");
    
    // Load comprehensive printer profiles (Bambu, Prusa, Creality, Voron, Elegoo, etc.)
    auto comprehensive_printers = create_comprehensive_printer_database();
    oem_printers_.insert(oem_printers_.end(), comprehensive_printers.begin(), comprehensive_printers.end());
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_printers_.size()) + " comprehensive OEM printer profiles");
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