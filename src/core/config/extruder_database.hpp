#pragma once

#include <string>
#include <vector>
#include <map>

namespace turbo_snail::config {

// Nozzle specifications
struct NozzleSpec {
    std::string name;                      // "E3D V6 0.4mm Brass"
    std::string manufacturer = "Generic";   // E3D, Micro Swiss, etc.
    double diameter = 0.4;                 // mm - orifice diameter
    std::string material = "brass";        // "brass", "steel", "ruby", "diamond"
    std::string coating = "none";          // "none", "nickel", "TiAlN", "DLC"
    
    // Performance characteristics
    double max_temperature = 250.0;       // °C - safe operating temperature
    double max_volumetric_flow = 12.0;    // mm³/s - maximum flow rate
    double thermal_conductivity = 1.0;    // Relative to brass (brass = 1.0)
    double wear_resistance = 1.0;         // Relative durability (brass = 1.0)
    
    // Material compatibility
    std::vector<std::string> compatible_materials; // PLA, PETG, ABS, etc.
    std::vector<std::string> abrasive_safe;       // Materials safe for this nozzle
    bool carbon_fiber_safe = false;       // Can handle carbon fiber filaments
    bool glass_fiber_safe = false;        // Can handle glass fiber filaments
    bool metal_safe = false;              // Can handle metal-filled filaments
    
    // Flow characteristics
    double pressure_factor = 1.0;         // Affects pressure advance settings
    double oozing_tendency = 0.5;         // 0.0-1.0 (lower = less oozing)
    
    // Quality settings
    std::map<std::string, double> recommended_layer_heights; // "min", "max", "optimal"
    std::map<std::string, double> recommended_speeds;        // "perimeter", "infill", "travel"
    
    // Metadata
    double price_usd = 10.0;              // Retail price for cost calculations
    std::string availability = "common";   // "common", "specialty", "rare"
    std::vector<std::string> notes;        // Special usage notes
};

// Hotend specifications
struct HotendSpec {
    std::string name;                      // "E3D V6", "Micro Swiss All Metal"
    std::string manufacturer;
    std::string hotend_type = "bowden";    // "bowden", "direct", "dual"
    
    // Physical characteristics
    double heater_block_mass = 10.0;      // grams - affects heating time
    double thermal_mass = 1.0;            // Relative thermal mass (E3D V6 = 1.0)
    double max_temperature = 285.0;       // °C - maximum safe temperature
    double heating_rate = 5.0;            // °C/second - heating speed
    
    // Thermistor and heating
    std::string thermistor_type = "semitec_104GT2"; // Thermistor model
    std::string heater_cartridge = "24V_40W";       // Heater specifications
    double pid_kp = 22.0;                 // Default PID tuning
    double pid_ki = 1.08;
    double pid_kd = 114.0;
    
    // Filament path characteristics
    double filament_diameter = 1.75;      // mm - 1.75 or 3.0
    double melt_zone_length = 22.0;       // mm - length of heated zone
    bool all_metal = false;               // All-metal vs PTFE-lined
    double max_retraction = 10.0;         // mm - maximum safe retraction
    
    // Compatible nozzles
    std::vector<std::string> compatible_nozzles; // List of compatible nozzle names
    std::string nozzle_thread = "M6";     // Thread specification
    
    // Performance characteristics
    std::map<std::string, double> material_flow_rates; // Max flow per material type
    double temperature_stability = 0.5;   // ±°C typical variation
    double temperature_overshoot = 2.0;   // °C typical overshoot
    
    // Installation and compatibility
    std::vector<std::string> compatible_printers; // Compatible printer models
    bool requires_modification = false;    // Needs printer modifications
    std::vector<std::string> modification_notes;   // What modifications needed
    
    // Quality and reliability
    double mtbf_hours = 1000.0;           // Mean time between failures
    std::vector<std::string> common_issues; // Known problems and solutions
    std::vector<std::string> maintenance_notes; // Cleaning, replacement schedule
};

// Extruder mechanism specifications
struct ExtruderSpec {
    std::string name;                      // "BMG Direct", "Titan Aero"
    std::string manufacturer;
    std::string extruder_type = "bowden";  // "bowden", "direct", "flex"
    
    // Mechanical characteristics
    double gear_ratio = 3.0;              // Reduction ratio
    double steps_per_mm = 415.0;          // Default steps/mm (can be calibrated)
    double max_force = 50.0;              // Newtons - maximum extrusion force
    bool dual_drive = false;              // Dual drive gears
    
    // Performance specifications  
    double max_speed = 50.0;              // mm/s - maximum reliable speed
    double max_acceleration = 10000.0;    // mm/s² - maximum acceleration
    double max_jerk = 10.0;               // mm/s - maximum jerk
    double torque_nm = 0.4;               // N⋅m - motor torque
    
    // Filament compatibility
    double min_filament_diameter = 1.70;  // mm
    double max_filament_diameter = 1.80;  // mm
    bool flexible_capable = false;        // Can handle TPU, TPE
    double min_shore_hardness = 85;       // Minimum Shore A for flexible
    
    // Installation requirements
    std::string motor_type = "NEMA17";     // Stepper motor specification
    double motor_current = 0.8;           // Amperes - recommended motor current
    bool requires_driver_tuning = false;  // Needs TMC driver tuning
    
    // Compatible hotends
    std::vector<std::string> compatible_hotends;
    std::vector<std::string> compatible_printers;
    
    // Calibration and tuning
    bool supports_linear_advance = true;  // Compatible with linear advance
    double recommended_k_factor = 0.22;   // Linear advance K factor
    bool supports_pressure_advance = true; // Klipper pressure advance
    double recommended_pa = 0.055;        // Pressure advance value
    
    // Quality characteristics
    double backlash_mm = 0.02;            // Mechanical backlash
    double repeatability = 0.95;          // Extrusion repeatability (0-1)
    bool grinding_prone = false;          // Tends to grind soft filaments
};

// Complete printer toolhead profile
struct ToolheadProfile {
    std::string name;                      // "Prusa i3 MK3S+ Standard"
    std::string printer_model;
    
    ExtruderSpec extruder;
    HotendSpec hotend;  
    std::vector<NozzleSpec> available_nozzles;
    std::string default_nozzle;
    
    // System integration
    bool auto_bed_leveling = false;
    bool filament_sensor = false;
    bool load_cell = false;                // For flow rate calibration
    
    // Metadata
    bool is_oem_profile = true;
    std::string profile_version = "1.0";
    std::vector<std::string> validation_notes;
};

// Database management
class ExtruderDatabase {
public:
    // Load all component databases
    static std::vector<NozzleSpec> load_nozzle_database();
    static std::vector<HotendSpec> load_hotend_database();  
    static std::vector<ExtruderSpec> load_extruder_database();
    static std::vector<ToolheadProfile> load_toolhead_database();
    
    // Component lookup
    static NozzleSpec get_nozzle_by_name(const std::string& name);
    static HotendSpec get_hotend_by_name(const std::string& name);
    static ExtruderSpec get_extruder_by_name(const std::string& name);
    static ToolheadProfile get_toolhead_by_printer(const std::string& printer_model);
    
    // Compatibility checking
    static bool check_nozzle_hotend_compatibility(const NozzleSpec& nozzle, const HotendSpec& hotend);
    static bool check_hotend_extruder_compatibility(const HotendSpec& hotend, const ExtruderSpec& extruder);
    static bool check_material_nozzle_compatibility(const std::string& material, const NozzleSpec& nozzle);
    
    // Flow rate calculations
    static double calculate_max_volumetric_flow(const NozzleSpec& nozzle, const HotendSpec& hotend, const std::string& material);
    static double calculate_optimal_layer_height(const NozzleSpec& nozzle, double quality_factor = 0.75);
    
    // Custom component submission (requires approval)
    static bool submit_custom_nozzle(const NozzleSpec& nozzle, bool requires_approval = true);
    static bool submit_custom_hotend(const HotendSpec& hotend, bool requires_approval = true);
    static bool submit_custom_extruder(const ExtruderSpec& extruder, bool requires_approval = true);
    
    // Approval system for user submissions
    static bool approve_custom_component(const std::string& type, const std::string& name);
    static bool reject_custom_component(const std::string& type, const std::string& name, const std::string& reason);
    static std::vector<std::string> get_pending_approvals(const std::string& type);
    
    // Validation
    static bool validate_nozzle_spec(const NozzleSpec& spec, std::string& error_message);
    static bool validate_hotend_spec(const HotendSpec& spec, std::string& error_message);
    static bool validate_extruder_spec(const ExtruderSpec& spec, std::string& error_message);

private:
    static std::vector<NozzleSpec> oem_nozzles_;
    static std::vector<HotendSpec> oem_hotends_;
    static std::vector<ExtruderSpec> oem_extruders_;
    static std::vector<ToolheadProfile> oem_toolheads_;
    
    static std::vector<NozzleSpec> custom_nozzles_;
    static std::vector<HotendSpec> custom_hotends_;
    static std::vector<ExtruderSpec> custom_extruders_;
    
    static void initialize_oem_databases();
    static void initialize_nozzle_database();
    static void initialize_hotend_database(); 
    static void initialize_extruder_database();
    static std::string get_database_path(const std::string& component_type);
};

} // namespace turbo_snail::config