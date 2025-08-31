#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <optional>

namespace mako {
namespace printers {

// Extruder system types
enum class ExtruderType {
    BOWDEN,              // Bowden tube system
    DIRECT_DRIVE,        // Direct drive extruder
    GEARED_DIRECT,       // Geared direct drive (e.g., Bondtech BMG)
    TITAN,               // E3D Titan extruder
    HEMERA,              // E3D Hemera integrated
    ORBITER,             // LDO Orbiter lightweight
    SHERPA_MINI,         // Annex Sherpa Mini
    CUSTOM               // User-defined extruder
};

// Print head kinematics
enum class KinematicsType {
    CARTESIAN,           // Standard X/Y/Z movement (Prusa, Ender)
    CORE_XY,             // CoreXY kinematics (Voron, HyperCube)
    CORE_XZ,             // CoreXZ kinematics
    H_BOT,               // H-Bot kinematics
    DELTA,               // Delta kinematics (Kossel, Rostock)
    POLAR,               // Polar coordinates
    SCARA,               // SCARA arm kinematics
    BELT_PRINTER,        // Belt/conveyor printer
    CUSTOM               // Custom kinematics
};

// Bed leveling systems
enum class LevelingType {
    MANUAL,              // Manual bed leveling
    MESH_BED_LEVELING,   // Manual mesh bed leveling
    AUTO_BED_LEVELING,   // 3-point auto leveling
    BILINEAR,            // Bilinear bed leveling
    UNIFIED_BED_LEVELING, // UBL (Marlin)
    BLTOUCH,             // BLTouch probe
    INDUCTIVE_PROBE,     // Inductive proximity probe
    CAPACITIVE_PROBE,    // Capacitive probe
    PIEZO_PROBE,         // Piezo probe
    LOAD_CELL_PROBE,     // Load cell probe
    NONE                 // No automatic leveling
};

// Hotend specifications
struct HotendSpec {
    std::string name;                    // E3D V6, Mosquito, Dragon, etc.
    std::string manufacturer;            // E3D, Slice Engineering, Phaetus
    double nozzle_diameter = 0.4;        // Standard nozzle size (mm)
    std::vector<double> available_nozzles; // Available nozzle sizes
    int max_temperature = 300;          // Maximum temperature (°C)
    bool all_metal = false;             // All-metal hotend
    bool has_sock = true;               // Silicone sock available
    double heater_power_watts = 40.0;   // Heater cartridge power
    std::string thermistor_type = "Generic 3950"; // Thermistor specification
    
    // Thermal characteristics
    double thermal_mass_factor = 1.0;   // Thermal mass relative to standard
    double heating_rate_c_per_sec = 2.0; // Heating rate
    double cooling_rate_c_per_sec = 1.0; // Cooling rate
    
    // Material compatibility
    std::vector<std::string> recommended_materials;
    std::vector<std::string> incompatible_materials;
};

// Print bed specifications
struct PrintBedSpec {
    std::string surface_type;           // Glass, PEI, BuildTak, etc.
    geometry::Point3D dimensions;       // Bed size (X, Y, Z max height)
    bool heated_bed = true;             // Whether bed is heated
    int max_bed_temperature = 100;     // Maximum bed temperature (°C)
    double bed_power_watts = 200.0;    // Heated bed power
    
    // Bed characteristics
    bool removable = false;             // Removable build plate
    double surface_roughness = 0.1;    // Surface roughness (Ra in μm)
    double thermal_conductivity = 200.0; // W/m·K for aluminum
    double warp_resistance = 0.8;       // Warp resistance factor (0-1)
    
    // Adhesion properties
    std::unordered_map<std::string, double> material_adhesion; // Material -> adhesion score
};

// Cooling system specifications  
struct CoolingSpec {
    bool part_cooling_fan = true;       // Part cooling fan present
    int part_fan_max_speed = 100;       // Max part cooling speed (%)
    double part_fan_cfm = 5.0;          // Air flow rate (CFM)
    
    bool hotend_cooling_fan = true;     // Hotend cooling fan
    bool always_on_fan = true;          // Fan always on during printing
    
    // Advanced cooling
    bool dual_cooling_fans = false;     // Dual part cooling fans
    bool variable_speed_control = true; // Variable speed control
    double fan_response_time_sec = 0.5; // Fan spin-up time
    
    // Chamber cooling
    bool chamber_fan = false;           // Chamber exhaust fan
    bool active_chamber_cooling = false; // Active chamber temperature control
};

// Comprehensive printer profile
struct PrinterProfile {
    // Basic information
    std::string printer_id;             // Unique identifier
    std::string manufacturer;           // Prusa, Creality, Bambu, etc.
    std::string model_name;             // Printer model
    std::string variant;                // MK3S+, Pro, etc.
    std::string firmware_type;          // Marlin, Klipper, Prusa, etc.
    std::string release_year;           // Release year
    
    // Mechanical specifications
    KinematicsType kinematics = KinematicsType::CARTESIAN;
    geometry::Point3D build_volume;     // Build volume (mm)
    geometry::Point3D machine_limits;   // Machine movement limits
    bool enclosed = false;              // Enclosed chamber
    double chamber_volume_liters = 0.0; // Chamber volume
    
    // Motion system
    struct MotionSystem {
        // Linear guides and bearings
        std::string x_axis_guide = "Linear Rod"; // Linear rod, rail, etc.
        std::string y_axis_guide = "Linear Rod";
        std::string z_axis_guide = "Lead Screw";
        
        // Drive systems
        std::string x_drive = "Belt";       // Belt, lead screw, etc.
        std::string y_drive = "Belt";
        std::string z_drive = "Lead Screw";
        
        // Stepper motors
        std::string x_motor = "NEMA 17";    // Motor specifications
        std::string y_motor = "NEMA 17";
        std::string z_motor = "NEMA 17";
        std::string e_motor = "NEMA 17";
        
        // Motion characteristics
        double max_feedrate_x = 200.0;      // mm/s
        double max_feedrate_y = 200.0;      // mm/s  
        double max_feedrate_z = 12.0;       // mm/s
        double max_feedrate_e = 25.0;       // mm/s
        
        double max_acceleration_x = 1000.0; // mm/s²
        double max_acceleration_y = 1000.0; // mm/s²
        double max_acceleration_z = 100.0;  // mm/s²
        double max_acceleration_e = 5000.0; // mm/s²
        
        double max_jerk_x = 10.0;           // mm/s
        double max_jerk_y = 10.0;           // mm/s
        double max_jerk_z = 0.4;            // mm/s
        double max_jerk_e = 2.5;            // mm/s
        
        // Precision and accuracy
        double steps_per_mm_x = 80.0;       // Steps per mm
        double steps_per_mm_y = 80.0;
        double steps_per_mm_z = 400.0;
        double steps_per_mm_e = 400.0;
        
        double backlash_x = 0.0;            // Backlash compensation (mm)
        double backlash_y = 0.0;
        double backlash_z = 0.0;
    } motion;
    
    // Extruder system
    ExtruderType extruder_type = ExtruderType::BOWDEN;
    HotendSpec hotend;
    
    struct ExtruderSpec {
        std::string extruder_model;        // BMG, Titan, Stock, etc.
        double filament_diameter = 1.75;   // 1.75mm or 3.0mm
        double nozzle_offset_x = 0.0;      // Multi-extruder offset
        double nozzle_offset_y = 0.0;
        double nozzle_offset_z = 0.0;
        
        // Bowden tube specifications (if applicable)
        double bowden_length_mm = 0.0;     // Bowden tube length
        double bowden_inner_diameter = 2.0; // Inner diameter (mm)
        std::string bowden_material = "PTFE"; // PTFE, Capricorn, etc.
        
        // Pressure advance and linear advance
        bool supports_pressure_advance = false;
        double pressure_advance_default = 0.05;
        bool supports_linear_advance = false;
        double linear_advance_k_factor = 0.0;
        
        // Retraction characteristics
        double recommended_retraction_length = 1.0; // mm
        double recommended_retraction_speed = 25.0; // mm/s
        double recommended_zhop_height = 0.2;      // mm
        
        // Flow characteristics  
        double max_volumetric_flow = 15.0; // mm³/s
        double recommended_flow_ratio = 1.0; // Flow multiplier
        double pressure_response_time = 0.1; // Pressure buildup time (s)
    } extruder;
    
    // Print bed system
    PrintBedSpec bed;
    LevelingType leveling_type = LevelingType::MANUAL;
    
    struct LevelingSpec {
        int probe_points = 9;              // Number of probing points (3x3)
        double probe_offset_x = -44.0;     // Probe offset from nozzle
        double probe_offset_y = -5.0;
        double probe_offset_z = -1.2;
        
        bool fade_height_enabled = true;   // Fade height for mesh leveling
        double fade_height = 10.0;         // Fade height (mm)
        
        double probing_speed = 5.0;        // Probing feedrate (mm/s)
        double probing_lift = 5.0;         // Z lift between points (mm)
        
        std::vector<geometry::Point2D> probe_points_manual; // Custom probe points
    } leveling;
    
    // Cooling system
    CoolingSpec cooling;
    
    // Electronics and control
    struct Electronics {
        std::string control_board;         // SKR, RAMPS, Einsy, etc.
        std::string processor;             // ARM, AVR, etc.
        int cpu_frequency_mhz = 84;       // CPU frequency
        
        bool has_filament_sensor = false; // Filament runout sensor
        bool has_power_loss_recovery = false; // Power loss recovery
        bool has_resume_print = false;    // Resume after pause/power loss
        
        // Display and interface
        std::string display_type = "None"; // LCD12864, TFT, None
        bool has_sd_card = true;          // SD card support
        bool has_usb = true;              // USB connectivity
        bool has_wifi = false;            // WiFi connectivity
        bool has_ethernet = false;        // Ethernet connectivity
        
        // Sensors
        bool has_chamber_thermistor = false; // Chamber temperature sensor
        bool has_ambient_sensor = false;   // Ambient temperature/humidity
        bool has_vibration_sensor = false; // Accelerometer for input shaping
    } electronics;
    
    // Firmware-specific settings
    struct FirmwareSettings {
        std::string firmware_version;     // Version information
        
        // Marlin-specific
        bool marlin_auto_report_temps = true;
        bool marlin_thermal_protection = true;
        bool marlin_mesh_bed_leveling = false;
        
        // Klipper-specific  
        bool klipper_input_shaping = false;
        std::string klipper_config_path = "printer.cfg";
        
        // OctoPrint integration
        bool octoprint_compatible = true;
        std::vector<std::string> octoprint_plugins;
        
        // Custom G-code commands
        std::vector<std::string> start_gcode;
        std::vector<std::string> end_gcode;
        std::vector<std::string> layer_change_gcode;
        std::vector<std::string> pause_gcode;
        std::vector<std::string> resume_gcode;
        std::vector<std::string> cancel_gcode;
    } firmware;
    
    // Material compatibility and recommendations
    struct MaterialCompatibility {
        std::vector<std::string> excellent_materials;  // Materials that work perfectly
        std::vector<std::string> good_materials;      // Materials that work well
        std::vector<std::string> challenging_materials; // Materials that need tweaking
        std::vector<std::string> incompatible_materials; // Materials not recommended
        
        // Default temperature profiles per material
        std::unordered_map<std::string, int> nozzle_temperatures;
        std::unordered_map<std::string, int> bed_temperatures;
        std::unordered_map<std::string, double> flow_ratios;
        std::unordered_map<std::string, double> retraction_lengths;
    } materials;
    
    // AI optimization parameters specific to this printer
    struct AIOptimization {
        // Genetic algorithm tuning for this printer
        double orientation_weight_factor = 1.0;  // How much to weight orientation optimization
        double speed_optimization_limit = 1.5;   // Max speed multiplier for this printer
        double quality_baseline_score = 0.7;     // Baseline quality score
        
        // Neural network model preferences
        std::string preferred_nn_model = "default"; // Which NN model works best
        double prediction_confidence_threshold = 0.8;
        
        // Critical zone enhancement tuning
        double max_width_multiplier = 1.8;       // Max safe width increase
        double max_temperature_boost = 10.0;     // Max safe temp increase (°C)
        bool enable_adaptive_layer_height = true;
        
        // Reinforcement learning parameters
        double rl_exploration_rate = 0.1;        // How aggressive RL should be
        bool enable_live_parameter_adjustment = false; // Safety consideration
    } ai_optimization;
    
    // Quality and performance characteristics
    struct PerformanceProfile {
        double dimensional_accuracy_rating = 0.8; // 0-1 scale
        double surface_quality_rating = 0.7;     // 0-1 scale  
        double reliability_rating = 0.9;         // 0-1 scale
        double ease_of_use_rating = 0.8;         // 0-1 scale
        
        // Speed capabilities
        double recommended_max_print_speed = 60.0; // mm/s
        double recommended_max_travel_speed = 150.0; // mm/s
        
        // Layer height recommendations
        double min_layer_height = 0.05;          // Minimum achievable layer height
        double max_layer_height = 0.4;           // Maximum recommended layer height
        double optimal_layer_height = 0.2;       // Sweet spot layer height
        
        // Typical print times (relative to baseline)
        double speed_factor = 1.0;               // Speed relative to average printer
        double warmup_time_minutes = 5.0;        // Time to reach printing temperature
    } performance;
    
    // Community data and updates
    struct CommunityData {
        int community_rating = 0;                // 1-5 star community rating
        std::vector<std::string> community_notes; // User-contributed notes
        std::vector<std::string> common_upgrades; // Popular upgrades
        std::vector<std::string> known_issues;   // Known problems/solutions
        
        // Modification compatibility
        std::vector<std::string> compatible_mods; // Compatible modifications
        std::vector<std::string> recommended_mods; // Recommended modifications
        
        std::string last_updated;               // When profile was last updated
        int usage_count = 0;                    // How many users use this profile
    } community;
};

// Comprehensive printer database with all major FDM printers
class PrinterDatabase {
public:
    // Database initialization and management
    PrinterDatabase();
    ~PrinterDatabase();
    
    // Load printer database from files
    bool load_database(const std::string& database_path = "data/printers");
    bool save_database(const std::string& database_path = "data/printers");
    
    // Printer profile management
    std::vector<PrinterProfile> get_all_printers() const;
    std::vector<PrinterProfile> get_printers_by_manufacturer(const std::string& manufacturer) const;
    std::optional<PrinterProfile> get_printer_by_id(const std::string& printer_id) const;
    std::optional<PrinterProfile> get_printer_by_name(const std::string& manufacturer, 
                                                      const std::string& model) const;
    
    // Search and filtering
    std::vector<PrinterProfile> search_printers(const std::string& query) const;
    std::vector<PrinterProfile> filter_by_build_volume(const geometry::Point3D& min_volume) const;
    std::vector<PrinterProfile> filter_by_price_range(double min_price, double max_price) const;
    std::vector<PrinterProfile> filter_by_features(const std::vector<std::string>& required_features) const;
    std::vector<PrinterProfile> filter_by_materials(const std::vector<std::string>& materials) const;
    
    // Printer recommendations
    struct RecommendationCriteria {
        double max_budget = 10000.0;            // Maximum budget
        geometry::Point3D min_build_volume;     // Minimum required build volume
        std::vector<std::string> required_materials; // Materials user wants to print
        std::string experience_level = "intermediate"; // beginner, intermediate, expert
        std::vector<std::string> required_features; // Features user needs
        bool prefer_enclosed = false;           // Prefer enclosed printers
        bool prefer_auto_leveling = true;       // Prefer auto bed leveling
        std::string use_case = "general";       // general, prototyping, production, miniatures
    };
    
    std::vector<PrinterProfile> recommend_printers(const RecommendationCriteria& criteria) const;
    
    // Custom printer profile creation
    PrinterProfile create_custom_profile(const std::string& base_printer_id = "") const;
    bool add_custom_printer(const PrinterProfile& profile);
    bool update_printer_profile(const PrinterProfile& profile);
    bool delete_printer_profile(const std::string& printer_id);
    
    // Profile validation and analysis
    bool validate_printer_profile(const PrinterProfile& profile) const;
    std::vector<std::string> get_profile_issues(const PrinterProfile& profile) const;
    
    // Material compatibility analysis
    std::vector<std::string> get_compatible_materials(const std::string& printer_id) const;
    double get_material_compatibility_score(const std::string& printer_id, 
                                           const std::string& material) const;
    
    // Performance estimation
    double estimate_print_time(const PrinterProfile& printer, 
                              const geometry::Mesh& model,
                              const config::PrintConfig& settings) const;
    
    double estimate_print_quality(const PrinterProfile& printer,
                                 const geometry::Mesh& model,
                                 const config::PrintConfig& settings) const;
    
    // Database statistics and management
    int get_printer_count() const;
    std::vector<std::string> get_all_manufacturers() const;
    std::vector<std::string> get_supported_materials() const;
    std::vector<std::string> get_supported_firmware_types() const;
    
    // Update and synchronization
    bool update_from_cloud();
    bool sync_community_data();
    void check_for_database_updates();
    
    // Import/Export
    bool export_printer_profile(const std::string& printer_id, const std::string& filename) const;
    bool import_printer_profile(const std::string& filename);
    bool import_from_prusa_slicer(const std::string& config_file);
    bool import_from_cura_profile(const std::string& profile_file);
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    // Internal database storage
    std::unordered_map<std::string, PrinterProfile> printer_profiles_;
    std::unordered_map<std::string, std::vector<std::string>> manufacturer_index_;
    
    // Default printer profiles initialization
    void initialize_default_printers();
    void add_prusa_printers();
    void add_creality_printers();
    void add_bambu_printers();
    void add_voron_printers();
    void add_ultimaker_printers();
    void add_formlabs_printers();
    void add_markforged_printers();
    void add_raise3d_printers();
    void add_flashforge_printers();
    void add_qidi_printers();
    void add_artillery_printers();
    void add_anycubic_printers();
    void add_elegoo_printers();
    void add_voxelab_printers();
    void add_sovol_printers();
    void add_sidewinder_printers();
    void add_kingroon_printers();
    void add_longer_printers();
    void add_tronxy_printers();
    void add_flsun_printers();
    
    // Profile creation helpers
    PrinterProfile create_prusa_mk4();
    PrinterProfile create_prusa_mk3s_plus();
    PrinterProfile create_prusa_mini();
    PrinterProfile create_prusa_xl();
    
    PrinterProfile create_creality_ender3_v2();
    PrinterProfile create_creality_ender3_s1();
    PrinterProfile create_creality_cr10_smart_pro();
    PrinterProfile create_creality_k1();
    PrinterProfile create_creality_k1_max();
    
    PrinterProfile create_bambu_x1_carbon();
    PrinterProfile create_bambu_a1_mini();
    PrinterProfile create_bambu_p1p();
    
    PrinterProfile create_voron_24();
    PrinterProfile create_voron_trident();
    PrinterProfile create_voron_02();
    
    // Validation helpers
    bool validate_build_volume(const geometry::Point3D& volume) const;
    bool validate_temperature_ranges(const HotendSpec& hotend, const PrintBedSpec& bed) const;
    bool validate_motion_limits(const PrinterProfile::MotionSystem& motion) const;
    
    // Search and filtering helpers
    bool matches_search_query(const PrinterProfile& profile, const std::string& query) const;
    double calculate_compatibility_score(const PrinterProfile& profile, 
                                        const RecommendationCriteria& criteria) const;
};

// Printer setup wizard for easy configuration
class PrinterSetupWizard {
public:
    struct SetupStep {
        std::string step_name;
        std::string description;
        std::vector<std::string> options;
        bool is_required = true;
        std::string help_text;
    };
    
    PrinterSetupWizard();
    
    // Guided setup process
    std::vector<SetupStep> get_setup_steps() const;
    PrinterProfile run_guided_setup() const;
    
    // Automatic detection
    std::vector<PrinterProfile> auto_detect_connected_printers() const;
    bool detect_printer_from_firmware_response(const std::string& response) const;
    
    // Configuration validation and testing
    bool test_printer_configuration(const PrinterProfile& profile) const;
    std::vector<std::string> validate_setup(const PrinterProfile& profile) const;
    
private:
    std::vector<SetupStep> setup_steps_;
    
    SetupStep create_manufacturer_step() const;
    SetupStep create_model_step(const std::string& manufacturer) const;
    SetupStep create_extruder_step() const;
    SetupStep create_bed_step() const;
    SetupStep create_leveling_step() const;
    SetupStep create_firmware_step() const;
};

// Printer profile migration utilities
namespace migration {
    
    // Import from other slicers
    class ProfileImporter {
    public:
        static PrinterProfile import_from_prusa_slicer(const std::string& ini_file);
        static PrinterProfile import_from_cura(const std::string& json_file);
        static PrinterProfile import_from_superslicer(const std::string& ini_file);
        static PrinterProfile import_from_orca_slicer(const std::string& json_file);
        
        // Generic configuration parsing
        static PrinterProfile parse_marlin_configuration(const std::string& config_h_file);
        static PrinterProfile parse_klipper_config(const std::string& cfg_file);
        
    private:
        static HotendSpec parse_hotend_settings(const std::unordered_map<std::string, std::string>& settings);
        static PrintBedSpec parse_bed_settings(const std::unordered_map<std::string, std::string>& settings);
    };
    
    // Export to other formats
    class ProfileExporter {
    public:
        static bool export_to_prusa_slicer(const PrinterProfile& profile, const std::string& filename);
        static bool export_to_cura(const PrinterProfile& profile, const std::string& filename);
        static bool export_to_json(const PrinterProfile& profile, const std::string& filename);
        static bool export_to_yaml(const PrinterProfile& profile, const std::string& filename);
    };
}

} // namespace printers
} // namespace mako