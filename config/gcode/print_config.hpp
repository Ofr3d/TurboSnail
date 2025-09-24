#pragma once

#include <string>
#include <unordered_map>
#include <vector>
// Note: support_generator.hpp removed during cleanup - placeholder comment
#include "../printers/printer_profile.hpp"
#include "../materials/material_profile.hpp"

namespace turbo_snail {
namespace config {

// Print quality settings
enum class PrintQuality {
    DRAFT,     // Fast, lower quality
    NORMAL,    // Balanced
    HIGH,      // Slow, high quality
    CUSTOM     // User-defined
};

// Print configuration parameters
struct PrintConfig {
    // Profile integration - NEW FEATURE for professional workflow
    std::string selected_printer_profile = "Ender 3 V2";  // From printer database
    std::string selected_material_profile = "PLA Standard"; // From material database
    std::string selected_material_type = "PLA";            // Material type filter
    
    // Auto-sync with profiles (when true, settings sync with selected profiles)
    bool auto_sync_printer_profile = true;
    bool auto_sync_material_profile = true;
    
    // Dimensional accuracy compensation (from thoughts.md)
    bool enable_material_shrinkage_compensation = true;
    double target_dimensional_accuracy = 0.1;               // mm target precision
    
    // Basic settings
    double layer_height = 0.2;           // mm
    double first_layer_height = 0.3;     // mm
    double line_width = 0.4;             // mm
    double nozzle_diameter = 0.4;        // mm
    
    // Comprehensive speed settings (mm/s) - all user-configurable
    double print_speed = 50.0;              // Default/fallback speed
    double travel_speed = 150.0;            // Non-printing moves
    double first_layer_speed = 25.0;        // Critical for bed adhesion
    
    // Perimeter speeds (quality-critical)
    double outer_perimeter_speed = 30.0;    // External walls - quality priority
    double inner_perimeter_speed = 45.0;    // Internal walls - can be faster
    double perimeter_speed = 40.0;          // Fallback for generic perimeter
    
    // Infill speeds (speed-priority)
    double infill_speed = 80.0;             // Regular infill - speed priority
    double solid_infill_speed = 50.0;       // Top/bottom solid layers
    double sparse_infill_speed = 100.0;     // Low-density infill - very fast
    
    // Support speeds (quality less critical)
    double support_speed = 45.0;            // Support structures
    
    // Special feature speeds
    double bridge_speed = 25.0;             // Bridging - cooling critical
    double gap_fill_speed = 20.0;           // Thin wall gap filling - precision
    double ironing_speed = 15.0;            // Surface finishing - very slow
    double skirt_speed = 30.0;              // Bed preparation
    double top_surface_speed = 40.0;        // Top solid layers - quality priority
    double thin_walls_speed = 25.0;         // Thin wall printing - precision
    
    // Overhang speeds (angle-dependent like OrcaSlicer)
    double overhang_speed_0 = 50.0;         // 0° overhang (normal speed)
    double overhang_speed_25 = 40.0;        // 25° overhang (slightly slower)
    double overhang_speed_45 = 30.0;        // 45° overhang (slower for quality)
    double overhang_speed_60 = 20.0;        // 60° overhang (much slower)
    double overhang_speed_75 = 15.0;        // 75°+ overhang (very slow)
    
    // Travel & Z-hop speeds
    double z_hop_speed = 5.0;               // Z-axis hop speed (mm/s)
    
    // Machine motion limits (critical for time estimation)
    double max_acceleration_x = 3000.0;     // mm/s² X-axis
    double max_acceleration_y = 3000.0;     // mm/s² Y-axis  
    double max_acceleration_z = 100.0;      // mm/s² Z-axis (much slower)
    double max_acceleration = 3000.0;       // mm/s² fallback/general
    
    double max_jerk_x = 10.0;               // mm/s³ X-axis jerk
    double max_jerk_y = 10.0;               // mm/s³ Y-axis jerk
    double max_jerk_z = 0.3;                // mm/s³ Z-axis jerk (very low)
    double max_jerk = 10.0;                 // mm/s³ fallback/general
    
    double volumetric_flow_limit = 15.0;    // mm³/s - hotend capability limit
    double max_volumetric_speed = 15.0;     // Alternative name for same concept

    // WEEK 1: ADVANCED MOTION CONTROL PARAMETERS

    // 1.1 Advanced acceleration control (mm/s²)
    double travel_acceleration = 3000.0;     // Travel moves acceleration
    double retraction_acceleration = 1500.0; // Retraction acceleration
    double extruder_acceleration = 1000.0;  // Extruder-specific acceleration
    double outer_wall_acceleration = 800.0; // External wall acceleration
    double inner_wall_acceleration = 1500.0; // Internal wall acceleration
    double infill_acceleration = 2500.0;    // Infill printing acceleration
    double top_surface_acceleration = 1000.0; // Top solid layer acceleration
    double bridge_acceleration = 500.0;     // Bridging acceleration
    double first_layer_acceleration = 500.0; // First layer acceleration
    double support_acceleration = 2000.0;    // Support structure acceleration

    // 1.2 Advanced jerk control (mm/s³)
    double travel_jerk = 8.0;                // Travel moves jerk
    double retraction_jerk = 15.0;           // Retraction jerk
    double extruder_jerk = 5.0;              // Extruder-specific jerk
    double pressure_advance_jerk = 10.0;     // Pressure advance jerk control
    double outer_wall_jerk = 4.0;            // External wall jerk limits
    double inner_wall_jerk = 6.0;            // Internal wall jerk limits

    // 1.3 Pressure advance / linear advance
    double pressure_advance_factor = 0.0;     // Pressure advance factor (K-factor)
    bool enable_pressure_advance = false;     // Enable pressure advance compensation
    double pressure_advance_smooth_time = 0.04; // Smoothing time (seconds)
    double pressure_advance_extruder_factor = 1.0; // Extruder-specific factor
    double pressure_advance_speed_threshold = 5.0; // Speed threshold (mm/s)
    double pressure_advance_cross_section = 0.0; // Cross-sectional area (mm²)

    // 1.4 Velocity limits (mm/s)
    double outer_wall_velocity_limit = 50.0;   // External wall max velocity
    double inner_wall_velocity_limit = 80.0;   // Internal wall max velocity
    double bridge_velocity_limit = 25.0;       // Bridge max velocity
    double small_feature_velocity_limit = 15.0; // Small feature max velocity
    double acceleration_to_deceleration_ratio = 0.5; // Transition ratio

    // 1.5 Vibration control
    double resonance_frequency = 40.0;        // Printer resonance frequency (Hz)
    bool enable_input_shaping = false;         // Enable input shaping
    double vibration_damping = 0.1;            // Vibration damping factor
    bool enable_dynamic_acceleration_adjustment = false; // Dynamic acceleration

    // WEEK 2: MATERIAL SCIENCE PARAMETERS

    // 2.1 Flow dynamics
    double filament_diameter = 1.75;           // Actual filament diameter (mm)
    double filament_density = 1.24;           // Material density (g/cm³)
    double flow_rate = 1.0;                    // Flow rate multiplier
    double flow_ratio = 1.0;                   // Flow ratio calculations
    double extrusion_multiplier = 1.0;         // Extrusion multiplier factor
    double filament_pressure = 0.0;            // Filament pressure (MPa)
    double viscosity_factor = 1.0;             // Material viscosity factor
    double flow_temperature_coefficient = 0.0; // Temperature effect on flow

    // 2.2 Thermal properties
    double thermal_conductivity = 0.15;       // Thermal conductivity (W/m·K)
    double heat_capacity = 1.8;                // Specific heat capacity (J/g·K)
    double glass_transition_temp = 60.0;       // Glass transition temperature (°C)
    double melting_temperature = 200.0;        // Material melting point (°C)
    double thermal_expansion_coefficient = 0.00006; // Thermal expansion coefficient (1/K)
    double cooling_rate = 1.0;                 // Material cooling rate
    double thermal_diffusivity = 0.1;          // Thermal diffusivity (mm²/s)

    // 2.3 Mechanical properties
    double tensile_strength = 50.0;           // Tensile strength (MPa)
    double elastic_modulus = 3000.0;           // Young's modulus (MPa)
    double shear_modulus = 1100.0;            // Material shear modulus (MPa)
    double poisson_ratio = 0.35;               // Poisson's ratio
    double yield_strength = 40.0;               // Material yield strength (MPa)
    double flexural_strength = 80.0;           // Flexural strength (MPa)
    double impact_strength = 5.0;               // Impact resistance (kJ/m²)

    // 2.4 Moisture & degradation
    double moisture_absorption_rate = 0.02;    // Moisture absorption (%/hr)
    double hydrolysis_rate = 0.0;              // Hydrolysis degradation rate
    double thermal_degradation_temperature = 300.0; // Thermal degradation point (°C)
    double oxidation_rate = 0.0;               // Oxidation rate at temperature
    double material_age_factor = 1.0;          // Material aging effects

    // Temperature settings (°C)
    double nozzle_temperature = 210.0;
    double bed_temperature = 60.0;
    double chamber_temperature = 0.0;
    
    // Perimeter settings
    int perimeter_count = 2;
    double perimeter_overlap = 0.1;      // mm
    bool external_perimeters_first = false;
    
    // Infill settings
    double infill_density = 0.15;        // 15%
    std::string infill_pattern = "grid";
    double infill_overlap = 0.1;         // mm
    int solid_infill_threshold = 70;     // Angle in degrees
    
    // SUPPORT SETTINGS - ENHANCED FOR COMMERCIAL QUALITY
    bool enable_support = true;
    double support_overhang_threshold = 45.0; // degrees
    double support_density = 0.15;
    std::string support_pattern = "grid";
    double support_distance = 0.2;       // mm from model
    
    // Advanced support settings
    bool enable_support_generation = false;
    double support_overhang_angle = 45.0;
    
    // Support type enum for better control
    enum class SupportType {
        NORMAL,         // Traditional grid/line supports
        TREE_AUTO,      // Automatic tree supports  
        TREE_SLIM,      // Slim tree supports
        ORGANIC,        // Organic tree supports
        HYBRID          // Hybrid normal + tree
    };
    
    SupportType support_type = SupportType::TREE_AUTO;
    
    // Support interface settings - CRITICAL MISSING FEATURE
    bool enable_support_interface = true;
    int support_interface_layers = 2;           // Interface layer count
    std::string support_interface_pattern = "concentric"; // Interface pattern
    double support_interface_density = 0.8;     // Interface density (0-1)
    double support_interface_speed = 25.0;      // Interface print speed (mm/s)
    bool enable_support_roof = true;            // Support roof layers
    bool enable_support_floor = true;           // Support floor layers
    int support_roof_layers = 2;               // Roof interface layers
    int support_floor_layers = 1;              // Floor interface layers
    
    // Support spacing and gaps - ENHANCED PRECISION
    double support_xy_distance = 0.7;          // Horizontal distance (mm)
    double support_z_distance = 0.2;           // Vertical distance (mm) 
    double support_top_z_distance = 0.2;       // Top Z distance (mm)
    double support_bottom_z_distance = 0.2;    // Bottom Z distance (mm)
    double support_horizontal_expansion = 0.0;  // Horizontal expansion (mm)
    
    // Tree support specific settings
    double tree_support_branch_angle = 40.0;   // Tree branch angle (degrees)
    double tree_support_branch_diameter = 2.0; // Tree branch diameter (mm)
    double tree_support_branch_distance = 1.0; // Tree branch spacing (mm)
    bool tree_support_adaptive_layers = true;  // Adaptive tree layers
    
    // Support advanced features
    bool gradual_support_infill = false;       // Gradual support infill
    bool support_on_build_plate_only = false;  // Build plate only supports
    bool dont_support_bridges = true;          // Skip bridge support
    double support_enforce_layers = 0;         // Manual enforce layers
    
    // PRO-TIER: Enhanced support optimization
    bool enable_pro_support_optimization = false;  // Enable Pro-tier Easy-Removal supports
    bool enable_adaptive_infill = false;           // Enable Pro-tier Structure-Aware Adaptive Infill
    bool enable_pro_optimizations = false;         // Enable all Pro-tier features
    
    // Retraction settings
    double retraction_distance = 2.0;    // mm
    double retraction_speed = 40.0;      // mm/s
    double retraction_lift = 0.0;        // mm Z-lift
    
    // Cooling settings
    bool enable_cooling = true;
    double fan_speed = 100.0;            // 0-100%
    double max_fan_speed = 100.0;        // Maximum fan speed
    double min_fan_speed = 35.0;         // Minimum fan speed
    int cooling_start_layer = 2;
    double min_layer_time = 10.0;        // seconds
    double bridge_fan_speed = 100.0;     // Fan speed for bridges
    double overhang_fan_speed = 100.0;   // Fan speed for overhangs
    double top_surface_fan_speed = 100.0; // Fan speed for top surfaces
    
    // Advanced cooling curves
    bool enable_auto_cooling = true;     // Enable automatic cooling adjustments
    double cooling_threshold_layer_time = 60.0; // Layer time threshold for cooling
    double fan_kickstart_time = 0.5;     // Fan kickstart duration (seconds)
    
    // BED ADHESION SETTINGS - CRITICAL FOR COMMERCIAL PARITY
    enum class AdhesionType {
        NONE,
        SKIRT,
        BRIM,
        RAFT
    };
    
    AdhesionType bed_adhesion_type = AdhesionType::SKIRT;
    
    // Skirt settings
    int skirt_line_count = 2;           // Number of skirt lines
    double skirt_distance = 6.0;        // Distance from model (mm)
    int skirt_height = 1;               // Height in layers
    double minimum_skirt_length = 0.0;  // Minimum skirt length (mm)
    
    // Brim settings  
    double brim_width = 8.0;            // Brim width (mm)
    int brim_line_count = 10;           // Number of brim lines
    bool brim_only_on_outside = true;   // External brim only
    double inner_brim_width = 1.5;      // Inner brim width (mm)
    bool brim_ears = false;             // Enable brim ears
    double brim_ears_max_angle = 60.0;  // Max angle for brim ears
    
    // Raft settings
    int raft_layers = 3;                // Total raft layers
    double raft_contact_z_distance = 0.2; // Z distance from raft to model
    double raft_base_speed = 15.0;       // Base layer speed (mm/s)
    double raft_interface_speed = 20.0;  // Interface layer speed (mm/s)
    double raft_surface_speed = 25.0;    // Surface layer speed (mm/s)
    double raft_base_layer_height = 0.3;  // Base layer height (mm)
    double raft_interface_layer_height = 0.2; // Interface layer height (mm)
    double raft_surface_layer_height = 0.1;  // Surface layer height (mm)
    double raft_expansion = 1.5;         // Raft expansion beyond model (mm)
    
    // Quality settings
    PrintQuality quality_preset = PrintQuality::NORMAL;
    double resolution = 0.01;            // mm
    bool adaptive_layer_heights = false;
    
    // Advanced settings
    bool enable_ai_optimization = false;
    bool enable_smart_width_distribution = true;
    bool enable_intelligent_toolpath = true;
    bool enable_critical_zone_enhancement = true;

    // VASE MODE SETTINGS - Continuous spiral printing
    bool enable_vase_mode = false;              // Enable continuous spiral printing
    double vase_mode_base_height = 1.0;          // Number of solid base layers
    double vase_mode_layer_height = 0.2;        // Layer height for spiral section
    double vase_mode_thickness = 0.8;            // Wall thickness (multiple of line width)
    bool vase_mode_smooth_spiral = true;        // Smooth spiral transitions
    double vase_mode_acceleration_factor = 1.2;  // Acceleration multiplier for smooth motion

    // IRONING SURFACE FINISHING - Ultra-smooth top surfaces
    bool enable_ironing = false;                 // Enable ironing surface finishing
    double ironing_spacing = 0.1;                // Spacing between ironing lines (mm)
    double ironing_speed = 15.0;                 // Ironing print speed (mm/s)
    double ironing_flow = 0.95;                  // Ironing flow rate (0.0-1.0)
    int ironing_top_layers = 2;                  // Number of top layers to iron
    double ironing_inset = 0.0;                  // Distance from edge to start ironing (mm)
    bool ironing_overhangs_only = false;          // Only iron overhanging areas
    bool ironing_all_top_surfaces = true;        // Apply ironing to all top surfaces

    // WEEK 3: QUALITY OPTIMIZATION PARAMETERS

    // 3.1 Surface finish
    double surface_roughness_target = 0.1;    // Target surface roughness (μm)
    double layer_smoothness_factor = 1.0;     // Layer-to-layer smoothness
    double overhang_surface_quality = 1.0;    // Overhang surface quality target
    double top_surface_smoothness = 1.0;       // Top surface smoothness factor
    double wall_smoothness = 1.0;              // Wall surface smoothness control

    // 3.2 Dimensional accuracy
    double xy_dimensional_tolerance = 0.1;    // XY dimensional tolerance (mm)
    double z_dimensional_tolerance = 0.05;     // Z dimensional tolerance (mm)
    double hole_size_tolerance = 0.05;         // Hole size accuracy (mm)
    double feature_size_tolerance = 0.1;       // Small feature tolerance (mm)
    double dimensional_stability_factor = 1.0; // Overall dimensional stability

    // 3.3 Strength optimization
    double layer_adhesion_factor = 1.0;       // Layer-to-layer adhesion strength
    double infill_shell_bonding = 1.0;         // Infill-to-shell bonding strength
    double tensile_strength_target = 40.0;     // Target tensile strength (MPa)
    double impact_resistance_target = 4.0;    // Target impact resistance (kJ/m²)
    double fatigue_resistance = 1.0;           // Fatigue resistance factor

    // 3.4 Precision control
    double feature_recognition_threshold = 0.5; // Minimum feature size (mm)
    double gap_filling_precision = 0.8;        // Gap filling accuracy
    double thin_wall_handling = 1.0;           // Thin wall printing precision
    double corner_sharpness = 1.0;             // Corner sharpness control
    double detail_resolution = 0.1;             // Fine detail resolution (mm)

    // Enhanced physics-based validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
    std::vector<std::string> get_physics_warnings() const;
    std::vector<std::string> get_optimization_suggestions() const;

    // Physics validation categories
    bool validate_motion_constraints() const;
    bool validate_thermal_constraints() const;
    bool validate_flow_constraints() const;
    bool validate_material_constraints() const;
    bool validate_quality_constraints() const;

    // Quality scoring
    double get_print_quality_score() const;
    double get_print_speed_score() const;
    double get_material_efficiency_score() const;
    double get_overall_score() const;

    // Physics constraint checking
    bool check_acceleration_feasibility() const;
    bool check_velocity_feasibility() const;
    bool check_thermal_feasibility() const;
    bool check_flow_feasibility() const;
    bool check_dimensional_feasibility() const;
    
    // Serialization
    bool save_to_file(const std::string& filepath) const;
    bool load_from_file(const std::string& filepath);
    
    // Presets
    static PrintConfig get_quality_preset(PrintQuality quality, double nozzle_diameter = 0.4);
    void apply_quality_preset(PrintQuality quality);
    
    // Material-specific adjustments
    void apply_material_settings(const std::string& material_type);
    
    // NEW: Profile integration methods (implementing thoughts.md requirements)
    void sync_with_printer_profile(const PrinterProfile& printer);
    void sync_with_material_profile(const MaterialProfile& material);
    void apply_shrinkage_compensation(const MaterialProfile& material);
    
    // Profile management
    bool load_printer_settings(const std::string& printer_name);
    bool load_material_settings(const std::string& material_name, const std::string& material_type);
    std::vector<std::string> get_compatible_materials_for_printer(const std::string& printer_name) const;
};

// Configuration manager
class ConfigManager {
public:
    static ConfigManager& instance() {
        static ConfigManager instance;
        return instance;
    }
    
    // Configuration file management
    bool load_config(const std::string& config_file);
    bool save_config(const std::string& config_file) const;
    bool save_config_json(const std::string& config_file) const;
    bool load_config_json(const std::string& config_file);

    // User profile management
    bool save_user_profile(const std::string& profile_name) const;
    bool load_user_profile(const std::string& profile_name);
    std::vector<std::string> get_available_user_profiles() const;
    bool delete_user_profile(const std::string& profile_name);

    // Settings history and undo/redo
    void push_to_history(const PrintConfig& config);
    bool undo();
    bool redo();
    void clear_history();
    std::vector<std::string> get_history_description() const;

    // Import/Export for OrcaSlicer compatibility
    bool import_orcaslicer_config(const std::string& config_file);
    bool export_orcaslicer_config(const std::string& config_file) const;
    bool export_settings_summary(const std::string& summary_file) const;
    
    // Profile management (Enhanced for integrated workflow)
    bool load_printer_profile(const std::string& profile_file);
    bool load_material_profile(const std::string& material_file);
    
    // NEW: Integrated profile management from database
    bool set_active_printer(const std::string& printer_name);
    bool set_active_material(const std::string& material_name, const std::string& material_type);
    
    // Profile synchronization
    void sync_print_config_with_profiles();
    
    // Get current active profiles
    PrinterProfile get_active_printer_profile() const;
    MaterialProfile get_active_material_profile() const;
    
    // Profile compatibility checking
    std::vector<std::string> get_compatible_materials() const;
    bool validate_printer_material_compatibility() const;
    
    // Current configuration access
    PrintConfig& get_print_config() { return print_config_; }
    const PrintConfig& get_print_config() const { return print_config_; }
    
    // Default configurations
    void reset_to_defaults();
    std::vector<std::string> get_available_presets() const;
    
    // Configuration parsing helpers
    bool parse_config_line(const std::string& line);
    
private:
    ConfigManager() = default;
    PrintConfig print_config_;
    std::string serialize_config() const;

    // History management
    struct HistoryEntry {
        PrintConfig config;
        std::string description;
        std::string timestamp;
    };
    std::vector<HistoryEntry> history_;
    size_t current_history_index_ = 0;
    static const size_t MAX_HISTORY_SIZE = 50;

    // Settings management helpers
    std::string get_user_profiles_directory() const;
    std::string generate_history_description(const PrintConfig& config) const;
    std::string config_to_json() const;
    bool json_to_config(const std::string& json_str);
    bool ensure_directory_exists(const std::string& path) const;
};

} // namespace config
} // namespace turbo_snail