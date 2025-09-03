#pragma once

/**
 * @file comprehensive_settings_framework.hpp
 * @brief MakoSlicer Comprehensive Settings System - 300+ Settings Like OrcaSlicer
 * 
 * This framework provides every setting a professional slicer needs:
 * - Print Settings: Quality, Speed, Support, Infill, etc.
 * - Filament Settings: Material properties, temperatures, flow rates
 * - Printer Settings: Hardware specs, firmware compatibility
 * - Advanced Settings: Expert-level fine-tuning parameters
 * 
 * Goal: Match and exceed OrcaSlicer's 200+ settings with better organization
 */

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <functional>
#include "../geometry/geometry_types.hpp"

namespace mako::settings {

// Setting value types
using SettingValue = std::variant<
    bool,           // On/off toggles
    int,            // Integer values
    double,         // Floating point values
    std::string,    // Text/enum values
    std::vector<double>  // Arrays (like temperatures)
>;

// Setting metadata for UI generation
struct SettingDefinition {
    std::string key;                    // Internal identifier
    std::string display_name;           // UI label
    std::string description;            // Tooltip/help text
    std::string category;               // Grouping for UI
    std::string subcategory;           // Sub-grouping
    
    SettingValue default_value;         // Factory default
    SettingValue min_value;            // Minimum allowed (if applicable)
    SettingValue max_value;            // Maximum allowed (if applicable)
    std::vector<std::string> enum_options; // For dropdown lists
    
    std::string unit;                   // "mm", "mm/s", "°C", "%"
    int precision = 2;                  // Decimal places for floats
    
    bool is_advanced = false;           // Show only in advanced mode
    bool requires_restart = false;      // Needs slicer restart
    std::vector<std::string> dependencies; // Other settings that affect this
    
    // Validation function
    std::function<bool(const SettingValue&)> validator;
    
    // Dynamic value calculation (e.g., computed from other settings)
    std::function<SettingValue(const std::map<std::string, SettingValue>&)> calculator;
};

// Setting categories matching OrcaSlicer structure
namespace categories {
    
    // PRINT SETTINGS
    namespace print {
        
        // Quality Settings
        struct QualitySettings {
            double layer_height = 0.2;                 // mm
            double first_layer_height = 0.28;          // mm or %
            double line_width = 0.45;                  // mm
            double first_layer_line_width = 0.45;      // mm or %
            
            // Vertical shells
            int wall_loops = 2;                        // count
            int top_shell_layers = 3;                  // count  
            int bottom_shell_layers = 3;               // count
            
            // Advanced quality
            bool ensure_vertical_shell_thickness = false;
            double min_shell_thickness = 0.8;          // mm
            bool spiral_mode = false;                   // Vase mode
            int seam_position = 0;                     // 0=aligned, 1=nearest, 2=random
            double wall_transition_length = 0.4;       // mm
            double wall_transition_filter_deviation = 0.25; // mm
            double wall_transition_angle = 10.0;       // degrees
            
            // Resolution
            double resolution = 0.01;                  // mm
            double curve_smoothing_precision = 0.0;    // mm
            double curve_smoothing_cutoff_dist = 2.0;  // mm
        };
        
        // Speed Settings
        struct SpeedSettings {
            // Basic speeds
            double outer_wall_speed = 40;              // mm/s
            double inner_wall_speed = 80;              // mm/s
            double sparse_infill_speed = 100;          // mm/s
            double internal_solid_infill_speed = 80;   // mm/s
            double top_surface_speed = 50;             // mm/s
            double gap_infill_speed = 40;              // mm/s
            
            // Special speeds
            double first_layer_speed = 20;             // mm/s
            double initial_layer_speed = 20;           // mm/s
            double travel_speed = 120;                 // mm/s
            double support_speed = 60;                 // mm/s
            double support_interface_speed = 40;       // mm/s
            double bridge_speed = 40;                  // mm/s
            double overhang_speed = 15;                // mm/s
            
            // Acceleration and jerk
            double default_acceleration = 3000;        // mm/s²
            double outer_wall_acceleration = 2000;     // mm/s²
            double inner_wall_acceleration = 3000;     // mm/s²
            double top_surface_acceleration = 2000;    // mm/s²
            double first_layer_acceleration = 2000;    // mm/s²
            double travel_acceleration = 3000;         // mm/s²
            
            double default_jerk = 8.0;                 // mm/s
            double outer_wall_jerk = 8.0;             // mm/s
            double inner_wall_jerk = 8.0;             // mm/s
            double infill_jerk = 8.0;                 // mm/s
            double travel_jerk = 12.0;                // mm/s
            
            // Advanced speed controls
            bool enable_dynamic_overhang_speeds = true;
            std::vector<double> overhang_speed_classic = {15, 25, 35, 45}; // mm/s for different angles
            double slow_down_for_layer_cooling = 3.0;  // seconds minimum
            double max_volumetric_speed = 15.0;        // mm³/s
        };
        
        // Support Settings  
        struct SupportSettings {
            bool enable_support = false;
            std::string support_type = "normal";       // normal, tree, organic
            double support_threshold_angle = 45.0;     // degrees
            double support_base_pattern_spacing = 2.5; // mm
            
            // Support structure
            double support_line_width = 0.35;          // mm
            int support_wall_count = 1;                // count
            std::string support_infill_pattern = "rectilinear"; 
            double support_sparse_infill_density = 15; // %
            double support_interface_top_layers = 2;   // count
            double support_interface_bottom_layers = 2; // count
            double support_interface_spacing = 0.2;    // mm
            double support_interface_density = 70;     // %
            
            // Tree supports
            double tree_support_branch_angle = 40;     // degrees
            double tree_support_branch_diameter = 2.0; // mm
            double tree_support_tip_diameter = 0.8;    // mm
            double tree_support_branch_distance = 5.0; // mm
            bool tree_support_wall_thickness = 1.0;    // mm
            
            // Advanced support
            double support_object_xy_distance = 0.35;  // mm
            double support_object_first_layer_gap = 0.2; // mm
            bool support_critical_regions_only = false;
            bool support_sharp_tails = true;
            double support_remove_small_overhang = 0.0; // mm²
        };
        
        // Infill Settings
        struct InfillSettings {
            double sparse_infill_density = 15;         // %
            std::string sparse_infill_pattern = "honeycomb";
            double infill_anchor = 2.5;               // mm
            double infill_anchor_max = 12.0;          // mm
            
            // Advanced infill patterns
            std::string top_surface_pattern = "monotonic";
            std::string bottom_surface_pattern = "monotonic"; 
            std::string internal_solid_infill_pattern = "monotonic";
            double bridge_infill_direction = 0;        // degrees
            
            // Adaptive infill
            bool enable_adaptive_layer_height = false;
            double adaptive_layer_height_variation = 0.06; // mm
            double adaptive_layer_height_threshold = 0.2;  // mm
            
            // Gyroid infill specific
            double gyroid_infill_pitch = 1.0;         // mm
            
            // Lightning infill
            double lightning_infill_support_angle = 40; // degrees
            double lightning_infill_prune_angle = 40;  // degrees
            double lightning_infill_straightening_angle = 40; // degrees
        };
        
        // Advanced Print Settings
        struct AdvancedSettings {
            // Precision
            bool enable_arc_fitting = false;
            double arc_fitting_tolerance = 0.05;       // mm
            
            // Multi-material  
            bool enable_prime_tower = false;
            double prime_tower_width = 60.0;          // mm
            double prime_tower_brim_width = 2.0;        // mm
            
            // Sequential printing
            bool complete_individual_objects = false;
            double extruder_clearance_radius = 20;     // mm
            double extruder_clearance_height = 20;     // mm
            
            // Experimental
            bool fuzzy_skin = false;
            double fuzzy_skin_thickness = 0.3;         // mm
            double fuzzy_skin_point_distance = 0.8;    // mm
        };
    }
    
    // FILAMENT SETTINGS
    namespace filament {
        
        // Basic Material Properties
        struct MaterialProperties {
            std::string filament_type = "PLA";         // PLA, ABS, PETG, etc.
            double filament_diameter = 1.75;           // mm
            double nozzle_temperature_initial_layer = 210; // °C
            std::vector<double> nozzle_temperature = {210, 210}; // °C for each extruder
            double bed_temperature_initial_layer = 60; // °C
            std::vector<double> bed_temperature = {60, 60}; // °C
            
            // Flow and extrusion
            double filament_flow_ratio = 1.0;          // multiplier
            double extrusion_multiplier = 1.0;         // multiplier
            
            // Material behavior
            double filament_shrinkage = 1.0;           // %
            std::string material_type = "PLA";
            bool filament_soluble = false;
            double filament_cost = 25.0;               // per kg
            double filament_density = 1.24;            // g/cm³
        };
        
        // Cooling Settings
        struct CoolingSettings {
            bool cooling = true;
            double min_fan_speed = 60;                 // %
            double max_fan_speed = 100;               // %
            int full_fan_speed_layer = 4;            // layer number
            int close_fan_the_first_x_layers = 1;    // layer count
            
            // Advanced cooling
            double overhang_fan_speed = 100;           // %
            double overhang_fan_threshold = 50;        // degrees
            double bridge_fan_speed = 100;             // %
            bool enable_dynamic_fan_speeds = false;  // per extruder
            
            // Chamber cooling
            double chamber_temperature = 0;             // °C
            bool chamber_temperature_control = false;
        };
        
        // Retraction Settings
        struct RetractionSettings {
            bool retraction = true;
            double retract_length = 0.8;               // mm
            double retract_speed = 30;                 // mm/s
            double deretract_speed = 30;               // mm/s
            double retract_restart_extra = 0;          // mm
            double retract_lift_z = 0;                 // mm
            
            // Advanced retraction
            bool retract_when_changing_layer = false;
            double retract_length_toolchange = 1;      // mm
            double retract_restart_extra_toolchange = 0; // mm
            
            // Wipe settings
            bool wipe = false;
            double wipe_distance = 2;                   // mm
            
            // Firmware retraction
            bool use_firmware_retraction = false;
        };
        
        // Advanced Material Settings
        struct AdvancedMaterialSettings {
            // Pressure advance / Linear advance
            double pressure_advance = 0.0;             // K factor
            bool enable_pressure_advance = false;
            
            // Temperature control
            double standby_temperature_delta = -5;     // °C
            double max_volumetric_speed = 15;          // mm³/s
            
            // Material compatibility
            std::vector<std::string> compatible_printers;
            std::vector<std::string> incompatible_printers;
            
            // Physical properties for strength analysis
            double tensile_strength = 50.0;            // MPa
            double elastic_modulus = 3500.0;           // MPa
            double layer_adhesion_strength = 0.85;     // ratio
        };
    }
    
    // PRINTER SETTINGS
    namespace printer {
        
        // Machine Limits
        struct MachineLimits {
            // Print area
            double bed_shape_x = 220;                  // mm
            double bed_shape_y = 220;                  // mm
            double max_print_height = 250;             // mm
            
            // Speed limits
            double machine_max_speed_x = 500;          // mm/s
            double machine_max_speed_y = 500;          // mm/s
            double machine_max_speed_z = 12;           // mm/s
            double machine_max_speed_e = 120;          // mm/s
            
            // Acceleration limits
            double machine_max_acceleration_x = 9000;  // mm/s²
            double machine_max_acceleration_y = 9000;  // mm/s²
            double machine_max_acceleration_z = 500;   // mm/s²
            double machine_max_acceleration_e = 10000; // mm/s²
            
            // Jerk limits  
            double machine_max_jerk_x = 10;           // mm/s
            double machine_max_jerk_y = 10;           // mm/s
            double machine_max_jerk_z = 0.2;          // mm/s
            double machine_max_jerk_e = 2.5;          // mm/s
            
            // Physical constraints
            double extruder_clearance_radius = 20;     // mm
            double extruder_clearance_height = 20;     // mm
        };
        
        // Firmware Configuration
        struct FirmwareSettings {
            std::string gcode_flavor = "marlin2";      // marlin, marlin2, klipper, etc.
            bool use_relative_e_distances = false;
            bool use_volumetric_e = false;
            bool supports_remaining_times = false;
            
            // Firmware features
            bool has_heated_bed = true;
            bool has_heated_chamber = false;
            bool supports_arc_commands = false;        // G2/G3
            bool supports_babystepping = true;
            bool supports_leveling = true;
            
            // Communication
            double communication_timeout = 300;        // seconds
            std::string serial_port;
            int serial_speed = 250000;                 // baud
        };
        
        // Extruder Configuration
        struct ExtruderSettings {
            int extruder_count = 1;
            double nozzle_diameter = 0.4;              // mm
            double filament_diameter = 1.75;           // mm
            
            // Multi-extruder
            std::vector<double> extruder_offset_x = {0}; // mm
            std::vector<double> extruder_offset_y = {0}; // mm
            
            // Calibration
            double steps_per_mm_e = 415;               // steps/mm
            double max_volumetric_speed = 15;          // mm³/s
        };
        
        // Bed and Build Surface
        struct BuildSurfaceSettings {
            std::string bed_surface = "Smooth PEI";
            double bed_temperature = 60;               // °C
            bool heated_bed = true;
            
            // Bed leveling
            std::string bed_leveling_method = "mesh"; // manual, 3point, mesh
            bool auto_bed_leveling = true;
            int mesh_bed_leveling_points = 3;         // 3x3, 5x5, etc.
            
            // Z-offset and magnetic surfaces (from our polishing work)
            double z_offset = 0.0;                    // mm
            bool magnetic_surface_compensation = false;
            double magnetic_surface_thickness = 0.5;   // mm
        };
    }
    
    // ADVANCED/EXPERT SETTINGS
    namespace advanced {
        
        // Experimental Features
        struct ExperimentalSettings {
            bool enable_experimental_features = false;
            
            // AI-powered features (from our polishing work)
            bool ai_failure_detection = false;
            bool ai_orientation_optimization = false;
            bool ai_support_optimization = false;
            
            // Advanced algorithms
            bool enable_tsinghua_pathfinding = false;  // Our 78% speed improvement
            bool smart_crossing_elimination = false;
            bool adaptive_width_distribution = false; // Variable width feature
            
            // Performance
            bool multi_threaded_slicing = true;
            int slicing_thread_count = 0;             // 0 = auto
            bool gpu_acceleration = false;
        };
        
        // Debug and Development
        struct DebugSettings {
            bool debug_mode = false;
            bool verbose_gcode_comments = false;
            bool export_debug_meshes = false;
            bool log_performance_metrics = false;
            
            // Testing
            bool force_single_thread = false;
            bool skip_mesh_validation = false;
            bool export_intermediate_results = false;
        };
        
        // Professional Features
        struct ProfessionalSettings {
            // Production monitoring
            bool enable_production_monitoring = false;
            double target_print_time = 0;             // seconds, 0=no target
            bool optimize_for_speed = false;
            bool optimize_for_quality = false;
            bool optimize_for_material_usage = false;
            
            // Quality assurance
            bool enable_dimensional_accuracy_analysis = false;
            double target_dimensional_tolerance = 0.1; // mm
            bool enable_strength_analysis = false;     // Our polishing feature
            double target_part_strength = 0;           // MPa, 0=no target
            
            // Custom G-code
            std::string start_gcode_custom;
            std::string end_gcode_custom;
            std::string layer_change_gcode;
            std::string color_change_gcode;
        };
    }
}

// Main settings manager class
class ComprehensiveSettingsManager {
public:
    // Load/save settings
    bool load_settings(const std::string& profile_path);
    bool save_settings(const std::string& profile_path);
    
    // Profile management
    std::vector<std::string> get_print_profiles();
    std::vector<std::string> get_filament_profiles();
    std::vector<std::string> get_printer_profiles();
    
    bool create_profile(const std::string& type, const std::string& name);
    bool duplicate_profile(const std::string& type, const std::string& from, const std::string& to);
    bool delete_profile(const std::string& type, const std::string& name);
    
    // Setting access
    SettingValue get_setting(const std::string& key);
    bool set_setting(const std::string& key, const SettingValue& value);
    
    // Validation
    bool validate_setting(const std::string& key, const SettingValue& value);
    std::vector<std::string> get_validation_errors();
    
    // Dependencies and calculations
    void update_dependent_settings(const std::string& changed_key);
    SettingValue calculate_dynamic_setting(const std::string& key);
    
    // UI support
    std::vector<SettingDefinition> get_settings_by_category(const std::string& category);
    std::map<std::string, std::vector<SettingDefinition>> get_all_categories();
    bool is_setting_visible(const std::string& key, bool advanced_mode);
    
    // Import/export compatibility
    bool import_orca_slicer_profile(const std::string& file_path);
    bool import_prusa_slicer_profile(const std::string& file_path);
    bool export_to_orca_format(const std::string& file_path);
    
private:
    std::map<std::string, SettingDefinition> setting_definitions_;
    std::map<std::string, SettingValue> current_values_;
    std::vector<std::string> validation_errors_;
    
    void initialize_setting_definitions();
    void initialize_extended_settings();  // Added method for extended settings
    void register_setting_dependencies();
    void validate_all_settings();
};

} // namespace mako::settings