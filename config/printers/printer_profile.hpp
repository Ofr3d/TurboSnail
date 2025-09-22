#pragma once

#include <string>
#include <vector>
#include <map>

namespace turbo_snail::config {

// Extruder/hotend configuration
struct ExtruderConfig {
    std::string name;
    std::string manufacturer;
    std::string model;
    double nozzle_diameter = 0.4;          // mm
    double max_temperature = 300.0;        // °C
    double max_flow_rate = 15.0;           // mm³/s
    double retraction_length = 1.0;        // mm
    double retraction_speed = 25.0;        // mm/s
    std::vector<std::string> compatible_materials;
    bool requires_admin_approval = false;  // For custom additions
    std::string approval_status = "approved"; // approved/pending/rejected
};

// Build platform configuration  
struct BuildPlatform {
    std::string name;
    std::string type;                      // "heated", "magnetic", "glass", "pei"
    double width = 220.0;                  // mm
    double depth = 220.0;                  // mm
    double max_temperature = 100.0;        // °C
    double z_offset = 0.0;                 // mm - custom magnetic surface offset
    std::string texture_appearance = "smooth"; // For visual representation
    std::string color = "#2c3e50";         // Hex color for UI
    bool has_auto_leveling = false;
    bool has_mesh_leveling = false;
};

// Complete printer profile
struct PrinterProfile {
    std::string name;
    std::string manufacturer;
    std::string model;
    std::string firmware_type = "marlin";  // marlin/klipper/reprap
    
    // Physical dimensions
    double build_volume_x = 220.0;         // mm
    double build_volume_y = 220.0;         // mm  
    double build_volume_z = 250.0;         // mm
    
    // Motion system
    double max_speed_x = 150.0;            // mm/s
    double max_speed_y = 150.0;            // mm/s
    double max_speed_z = 5.0;              // mm/s
    double max_acceleration_x = 3000.0;    // mm/s²
    double max_acceleration_y = 3000.0;    // mm/s²
    double max_acceleration_z = 100.0;     // mm/s²
    
    // Extruders and platform
    std::vector<ExtruderConfig> extruders;
    BuildPlatform build_platform;
    
    // Start/end G-code
    std::string start_gcode;
    std::string end_gcode;
    std::string layer_change_gcode;
    
    // Turbo Snail Purging System
    struct PurgingSystem {
        enum PurgeType {
            TURBO_SNAIL_TRAIL,   // Use Turbo Snail spiral + trail design
            OEM_ORIGINAL,        // Use manufacturer's original purge
            CUSTOM_USER          // User-defined custom purge
        };
        
        PurgeType type = TURBO_SNAIL_TRAIL;
        std::string custom_purge_gcode;        // For CUSTOM_USER type
        std::string oem_purge_gcode;           // Original manufacturer purge
        
        // Turbo Snail trail configuration (auto-calculated per printer)
        struct SnailTrailConfig {
            double start_x = 10.0;             // Starting X position
            double start_y = 10.0;             // Starting Y position
            double spiral_diameter = 8.0;      // Snail shell diameter
            double trail_length = 40.0;        // Length of purge trail
            double purge_amount = 15.0;        // Total filament to purge (mm)
            bool adapt_to_bed_size = true;     // Auto-adapt to printer bed
            std::string orientation = "left";  // left/right/center
        } snail_config;
        
        bool enabled = true;
        std::string user_preference_note;      // Why user chose this option
    } purging_system;
    
    // Macro system integration
    std::string macro_profile_name;            // Associated macro profile
    bool use_advanced_macros = true;          // Enable comprehensive macro system
    
    // Printer-specific features
    bool supports_multi_material = false;
    bool supports_auto_bed_leveling = false;
    bool has_heated_chamber = false;
    bool has_filament_sensor = false;
    
    // Quality presets
    std::map<std::string, double> speed_presets; // "fast"->80, "normal"->50, "quality"->30
    
    // Metadata
    std::string profile_version = "1.0";
    std::string created_date;
    std::string last_modified;
    bool is_oem_profile = true;            // OEM vs aftermarket
};

// Printer profile database manager
class PrinterProfileManager {
public:
    // Load printer profiles from database
    static std::vector<PrinterProfile> load_printer_database();
    
    // Save custom printer profile (requires admin approval)
    static bool save_custom_printer(const PrinterProfile& profile, bool requires_approval = true);
    
    // Get profile by name
    static PrinterProfile get_printer_profile(const std::string& name);
    
    // Get all available printer names
    static std::vector<std::string> get_available_printers();
    
    // OEM printer presets (pre-approved)
    static std::vector<PrinterProfile> get_oem_presets();
    
    // Custom/aftermarket printers (user submissions)
    static std::vector<PrinterProfile> get_custom_printers();
    
    // Validation and approval system
    static bool validate_printer_profile(const PrinterProfile& profile, std::string& error_message);
    static bool approve_custom_printer(const std::string& name);
    static bool reject_custom_printer(const std::string& name, const std::string& reason);
    
private:
    static std::string get_database_path();
    static std::vector<PrinterProfile> oem_printers_;
    static std::vector<PrinterProfile> custom_printers_;
    static void initialize_oem_database();
};

} // namespace turbo_snail::config