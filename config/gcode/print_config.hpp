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
    
    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
    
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