#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

namespace mako {
namespace printer {

/**
 * @brief Printer kinematic systems
 */
enum class KinematicsType {
    CARTESIAN,          // Traditional X/Y/Z with bed moving in Y
    BED_SLINGER,        // Bed moves Y, head moves X/Z
    CORE_XY,            // CoreXY kinematics - head moves X/Y, bed moves Z  
    CORE_XZ,            // CoreXZ variant
    H_BOT,              // H-Bot kinematics
    DELTA,              // Delta kinematics (3 towers)
    POLAR,              // Polar coordinates
    SCARA,              // SCARA arm kinematics
    HANGPRINTER,        // Cable-driven hangprinter
    BELT_PRINTER        // Infinite Z belt printer
};

/**
 * @brief Extruder drive systems
 */
enum class ExtruderType {
    BOWDEN,             // Bowden tube system
    DIRECT_DRIVE,       // Direct drive extruder
    GEARED_DIRECT,      // Geared direct drive (Bondtech, etc.)
    DUAL_DRIVE,         // Dual-gear drive system
    REMOTE_DIRECT       // Remote direct drive (Zesty Nimble, etc.)
};

/**
 * @brief Firmware types with specific G-code dialects
 */
enum class FirmwareType {
    MARLIN,             // Standard Marlin firmware
    KLIPPER,            // Klipper with Mainsail/Fluidd
    PRUSA,              // PrusaSlicer-compatible
    BAMBU_LAB,          // Bambu Lab X1/P1 series
    REPETIER,           // Repetier firmware
    REPRAP,             // RepRapFirmware (Duet)
    SMOOTHIEWARE,       // Smoothieware
    GRBL,               // GRBL for CNC-style printers
    SAILFISH,           // Sailfish (MakerBot-derived)
    TEACUP,             // Teacup firmware
    SPRINTER,           // Sprinter firmware
    CUSTOM              // Custom G-code profile
};

/**
 * @brief Bed leveling sensor types
 */
enum class BedLevelingSensorType {
    NONE,               // No auto bed leveling
    BLTOUCH,            // BLTouch probe
    INDUCTIVE,          // Inductive proximity sensor
    CAPACITIVE,         // Capacitive sensor
    PIEZO,              // Piezo sensor
    STRAIN_GAUGE,       // Load cell/strain gauge
    OPTICAL,            // Optical sensor
    MICROSWITCH,        // Mechanical microswitch
    MAGNETIC,           // Magnetic probe
    NOZZLE_CONTACT,     // Nozzle contact probing
    LASER,              // Laser triangulation
    CAMERA_VISION       // Camera-based bed mesh
};

/**
 * @brief Bed surface types
 */
enum class BedSurfaceType {
    GLASS,              // Glass bed
    PEI,                // PEI sheet
    BUILDTAK,           // BuildTak surface
    KAPTON,             // Kapton tape
    BLUE_TAPE,          // Painter's tape
    GAROLITE,           // G10/Garolite
    SPRING_STEEL,       // Magnetic spring steel
    TEXTURED_PEI,       // Textured PEI
    SMOOTH_PEI,         // Smooth PEI
    CARBON_FIBER,       // Carbon fiber
    ALUMINUM,           // Raw aluminum
    CUSTOM              // Custom surface
};

/**
 * @brief Multi-material systems
 */
enum class MultiMaterialSystemType {
    NONE,               // Single material
    MANUAL_CHANGE,      // Manual tool changes
    PRUSA_MMU2S,        // Prusa MMU2S
    PRUSA_MMU3,         // Prusa MMU3
    ERCF_V1,            // ERCF v1.1
    ERCF_V2,            // ERCF v2.0
    BAMBU_AMS,          // Bambu Lab AMS
    PALETTE_3,          // Mosaic Palette 3
    E3D_TOOLCHANGER,    // E3D ToolChanger
    PRUSA_XL_CHANGER,   // Prusa XL tool changer
    CUSTOM_MMU          // Custom MMU system
};

/**
 * @brief Physical printer dimensions and constraints
 */
struct PrinterDimensions {
    // Build volume (mm)
    double bed_size_x = 220.0;
    double bed_size_y = 220.0;
    double build_height_z = 250.0;
    
    // Physical constraints
    double bed_center_x = 110.0;           // Bed center X offset
    double bed_center_y = 110.0;           // Bed center Y offset  
    double safe_homing_x = 110.0;          // Safe homing position X
    double safe_homing_y = 110.0;          // Safe homing position Y
    double z_offset = 0.0;                 // Z-offset from endstop to nozzle
    
    // Movement limits
    double max_feedrate_x = 300.0;         // mm/s
    double max_feedrate_y = 300.0;
    double max_feedrate_z = 5.0;
    double max_feedrate_e = 25.0;          // Extruder feedrate
    
    // Acceleration limits
    double max_acceleration_x = 3000.0;    // mm/s²
    double max_acceleration_y = 3000.0;
    double max_acceleration_z = 100.0;
    double max_acceleration_e = 5000.0;    // Extruder acceleration
    
    // Jerk limits
    double max_jerk_x = 10.0;              // mm/s
    double max_jerk_y = 10.0;
    double max_jerk_z = 0.3;
    double max_jerk_e = 5.0;
};

/**
 * @brief Temperature capabilities
 */
struct TemperatureCapabilities {
    // Hotend temperatures
    double hotend_min_temp = 15.0;         // °C
    double hotend_max_temp = 300.0;        // °C
    double hotend_max_power = 255;         // PWM max
    
    // Bed temperatures
    bool has_heated_bed = true;
    double bed_min_temp = 15.0;            // °C
    double bed_max_temp = 110.0;           // °C
    double bed_max_power = 255;            // PWM max
    
    // Chamber heating
    bool has_heated_chamber = false;
    double chamber_min_temp = 15.0;        // °C
    double chamber_max_temp = 70.0;        // °C
    bool chamber_fan_control = false;
    
    // Thermal protection
    bool thermal_protection_hotend = true;
    bool thermal_protection_bed = true;
    bool thermal_protection_chamber = false;
    double thermal_protection_period = 20.0;  // seconds
    double thermal_protection_hysteresis = 2.0; // °C
};

/**
 * @brief Cooling system configuration
 */
struct CoolingSystemConfig {
    // Part cooling fan
    bool has_part_cooling_fan = true;
    double part_fan_max_speed = 255;       // PWM max
    bool part_fan_pin_invert = false;
    
    // Hotend cooling fan
    bool has_hotend_fan = true;
    double hotend_fan_min_speed = 100;     // PWM minimum
    double hotend_fan_threshold = 50.0;    // °C activation threshold
    
    // Controller cooling
    bool has_controller_fan = false;
    bool controller_fan_auto = true;
    
    // Chamber exhaust
    bool has_exhaust_fan = false;
    bool exhaust_fan_auto = false;
};

/**
 * @brief Extruder configuration for each tool
 */
struct ExtruderConfig {
    int extruder_index = 0;
    ExtruderType extruder_type = ExtruderType::BOWDEN;
    
    // Physical properties
    double nozzle_diameter = 0.4;          // mm
    double filament_diameter = 1.75;       // mm
    double steps_per_mm = 415.0;           // Steps per mm extrusion
    
    // Temperature settings
    double min_extrude_temp = 170.0;       // °C
    double max_extrude_temp = 285.0;       // °C
    
    // Retraction settings (defaults)
    double retraction_distance = 2.0;      // mm
    double retraction_speed = 40.0;        // mm/s
    double unretract_extra_length = 0.0;   // mm
    double unretract_speed = 0.0;          // mm/s (0 = use retract speed)
    
    // Linear advance
    bool supports_linear_advance = true;
    double linear_advance_k = 0.05;        // K-factor
    
    // Pressure advance (Klipper)
    bool supports_pressure_advance = true;
    double pressure_advance = 0.05;        // PA value
    double pressure_advance_smooth_time = 0.04; // seconds
    
    // Tool offsets (for multi-tool printers)
    double offset_x = 0.0;                 // mm
    double offset_y = 0.0;                 // mm
    double offset_z = 0.0;                 // mm
};

/**
 * @brief Bed leveling configuration
 */
struct BedLevelingConfig {
    BedLevelingSensorType sensor_type = BedLevelingSensorType::NONE;
    
    // Probe settings
    double probe_offset_x = 0.0;           // mm from nozzle
    double probe_offset_y = 0.0;           // mm from nozzle  
    double probe_offset_z = -2.0;          // mm from nozzle tip
    
    // Probing parameters
    double probe_speed = 5.0;              // mm/s probing speed
    double travel_speed = 150.0;           // mm/s travel speed
    int probe_samples = 2;                 // Number of samples per point
    double sample_tolerance = 0.1;         // mm tolerance between samples
    
    // Auto bed leveling
    bool auto_bed_leveling = false;
    bool bed_leveling_3_point = false;     // 3-point vs mesh leveling
    bool unified_bed_leveling = false;     // UBL (Marlin)
    bool mesh_bed_leveling = false;        // Manual mesh bed leveling
    
    // Mesh parameters
    int mesh_points_x = 5;                 // Grid points X
    int mesh_points_y = 5;                 // Grid points Y
    double mesh_min_x = 10.0;              // mm
    double mesh_max_x = 210.0;             // mm  
    double mesh_min_y = 10.0;              // mm
    double mesh_max_y = 210.0;             // mm
    
    // Bed surface
    BedSurfaceType bed_surface = BedSurfaceType::PEI;
    double bed_adhesion_offset = 0.0;      // Additional Z offset for adhesion
};

/**
 * @brief Advanced printer features
 */
struct AdvancedFeatures {
    // Smart features
    bool filament_runout_sensor = false;
    bool power_loss_recovery = false;
    bool mesh_validation = false;
    bool input_shaping = false;            // Klipper input shaping
    bool resonance_compensation = false;   // Resonance testing
    
    // Chamber features
    bool has_enclosure = false;
    bool chamber_lighting = false;
    bool air_filtration = false;
    bool humidity_control = false;
    
    // Monitoring
    bool has_camera = false;
    std::string camera_url = "";
    bool progress_monitoring = false;
    bool vibration_monitoring = false;
    
    // Connectivity
    bool wifi_enabled = false;
    bool ethernet_enabled = false;
    bool sd_card_support = true;
    bool usb_printing = true;
    
    // Calibration features
    bool automatic_pid_tuning = false;
    bool skew_correction = false;
    bool backlash_compensation = false;
};

/**
 * @brief Complete printer profile definition
 */
struct PrinterProfile {
    // Basic information
    std::string name = "Generic Printer";
    std::string manufacturer = "Generic";
    std::string model = "Generic Model";
    std::string notes = "";
    
    // Core configuration
    KinematicsType kinematics = KinematicsType::CARTESIAN;
    FirmwareType firmware = FirmwareType::MARLIN;
    PrinterDimensions dimensions;
    TemperatureCapabilities temperatures;
    CoolingSystemConfig cooling;
    BedLevelingConfig bed_leveling;
    AdvancedFeatures advanced_features;
    
    // Extruders and multi-material
    std::vector<ExtruderConfig> extruders;
    MultiMaterialSystemType mmu_system = MultiMaterialSystemType::NONE;
    int active_extruders = 1;
    
    // G-code customization
    std::string start_gcode = "";
    std::string end_gcode = "";
    std::string layer_change_gcode = "";
    std::string tool_change_gcode = "";
    std::string pause_gcode = "";
    std::string resume_gcode = "";
    std::string cancel_gcode = "";
    
    // Custom G-code macros
    std::unordered_map<std::string, std::string> custom_gcode_macros;
    
    // Firmware-specific settings
    std::unordered_map<std::string, std::string> firmware_settings;
    
    // Performance tuning
    double layer_height_min = 0.05;        // mm
    double layer_height_max = 0.5;         // mm
    double line_width_min = 0.1;           // mm  
    double line_width_max = 1.2;           // mm
    double print_speed_max = 150.0;        // mm/s recommended max
    double travel_speed_max = 250.0;       // mm/s
};

/**
 * @brief Printer profile manager
 */
class PrinterProfileManager {
private:
    std::vector<std::unique_ptr<PrinterProfile>> profiles_;
    PrinterProfile* active_profile_ = nullptr;
    std::string profiles_directory_;
    
public:
    PrinterProfileManager();
    ~PrinterProfileManager();
    
    /**
     * @brief Load printer profiles from directory
     */
    bool loadProfiles(const std::string& directory);
    
    /**
     * @brief Save printer profiles to directory
     */
    bool saveProfiles(const std::string& directory);
    
    /**
     * @brief Create new printer profile
     */
    PrinterProfile* createProfile(const std::string& name);
    
    /**
     * @brief Get printer profile by name
     */
    PrinterProfile* getProfile(const std::string& name);
    
    /**
     * @brief Set active printer profile
     */
    void setActiveProfile(const std::string& name);
    PrinterProfile* getActiveProfile() const { return active_profile_; }
    
    /**
     * @brief Get all profile names
     */
    std::vector<std::string> getProfileNames() const;
    
    /**
     * @brief Remove printer profile
     */
    bool removeProfile(const std::string& name);
    
    /**
     * @brief Duplicate printer profile
     */
    PrinterProfile* duplicateProfile(const std::string& source_name, const std::string& new_name);
    
    /**
     * @brief Import profile from file
     */
    bool importProfile(const std::string& file_path);
    
    /**
     * @brief Export profile to file
     */
    bool exportProfile(const std::string& profile_name, const std::string& file_path);
    
    /**
     * @brief Validate printer profile
     */
    std::vector<std::string> validateProfile(const PrinterProfile& profile);
    
    /**
     * @brief Get firmware-specific G-code generator
     */
    std::string generateStartGcode(const PrinterProfile& profile, const std::unordered_map<std::string, double>& variables);
    std::string generateEndGcode(const PrinterProfile& profile);
    std::string generateToolChangeGcode(const PrinterProfile& profile, int from_tool, int to_tool);
    
    /**
     * @brief Create common printer profiles
     */
    void createDefaultProfiles();
    
private:
    /**
     * @brief Create specific printer profiles
     */
    PrinterProfile createPrusaI3MK3SProfile();
    PrinterProfile createEnder3V2Profile();
    PrinterProfile createVoronV24Profile();
    PrinterProfile createBambuLabX1CarbonProfile();
    PrinterProfile createPrusaXLProfile();
    PrinterProfile createAnycubicKobra2Profile();
    PrinterProfile createQidiTech3DProfile();
    PrinterProfile createFlashForgeProfile();
    
    /**
     * @brief Firmware-specific G-code generation
     */
    std::string generateMarlinGcode(const PrinterProfile& profile, const std::string& gcode_type);
    std::string generateKlipperGcode(const PrinterProfile& profile, const std::string& gcode_type);
    std::string generatePrusaGcode(const PrinterProfile& profile, const std::string& gcode_type);
    std::string generateBambuLabGcode(const PrinterProfile& profile, const std::string& gcode_type);
    std::string generateRepRapGcode(const PrinterProfile& profile, const std::string& gcode_type);
    
    /**
     * @brief Profile serialization
     */
    std::string serializeProfile(const PrinterProfile& profile);
    PrinterProfile deserializeProfile(const std::string& data);
    
    /**
     * @brief Kinematic-specific optimizations
     */
    void optimizeForKinematics(PrinterProfile& profile);
    void optimizeCartesian(PrinterProfile& profile);
    void optimizeCoreXY(PrinterProfile& profile);
    void optimizeDelta(PrinterProfile& profile);
};

/**
 * @brief Printer capability analyzer
 */
class PrinterCapabilityAnalyzer {
public:
    /**
     * @brief Analyze what features are supported by printer
     */
    static std::vector<std::string> getSupportedFeatures(const PrinterProfile& profile);
    
    /**
     * @brief Check if specific feature is supported
     */
    static bool supportsFeature(const PrinterProfile& profile, const std::string& feature);
    
    /**
     * @brief Get optimal print settings for printer
     */
    static std::unordered_map<std::string, double> getOptimalSettings(const PrinterProfile& profile, const std::string& material);
    
    /**
     * @brief Validate print job against printer capabilities
     */
    static std::vector<std::string> validatePrintJob(const PrinterProfile& profile, const std::vector<std::string>& requirements);
};

} // namespace printer
} // namespace mako