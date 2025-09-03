#pragma once

#include <string>
#include <vector>
#include <map>
#include "../geometry/geometry_types.hpp"

namespace turbo_snail::config {

// Build plate thermal properties
struct BuildPlateThermal {
    double max_temperature = 100.0;        // °C - maximum safe temperature
    double thermal_mass = 1.0;             // Relative thermal mass (aluminum = 1.0)
    double heat_distribution = 0.9;        // 0.0-1.0 uniformity factor
    double warm_up_time = 300.0;           // seconds to reach target temp
    bool has_thermal_runaway_protection = true;
};

// Physical build plate properties
struct BuildPlatePhysical {
    double width = 220.0;                  // mm - X dimension
    double depth = 220.0;                  // mm - Y dimension
    double thickness = 3.0;                // mm - plate thickness
    double z_probe_offset = 0.0;           // mm - offset from Z sensor to nozzle
    std::string material = "aluminum";      // "aluminum", "steel", "glass", "carbon_fiber"
    std::string coating = "none";          // "none", "PEI", "textured", "smooth_PEI"
    bool is_magnetic = false;              // Can use magnetic build surfaces
    bool is_removable = true;              // Can be removed for part extraction
};

// Build surface properties (replaceable surfaces)
struct BuildSurface {
    std::string name;                      // "PEI Smooth", "Textured PEI", "Glass"
    std::string material = "PEI";          // Surface material
    double thickness = 0.5;               // mm - surface thickness
    double surface_energy = 0.8;          // 0.0-1.0 adhesion factor
    bool requires_adhesive = false;       // Need glue stick, hairspray, etc.
    bool is_magnetic = false;             // Magnetic attachment
    bool is_conductive = false;           // For eddy current sensors
    double z_offset = 0.0;                // mm - additional Z offset for this surface
    
    // Temperature compatibility
    double max_safe_temp = 100.0;         // °C - maximum temperature
    std::vector<std::string> compatible_materials; // PLA, PETG, ABS, etc.
    
    // Surface characteristics
    double roughness_ra = 0.8;            // μm - surface roughness
    std::string finish = "smooth";        // "smooth", "textured", "satin"
    std::string color = "black";          // Visual identification
};

// Build plate leveling and calibration
struct LevelingSystem {
    enum Type { MANUAL, PROBE_ASSISTED, AUTO_BED_LEVELING, MESH_LEVELING };
    Type leveling_type = MANUAL;
    
    int probe_points = 9;                 // 3x3, 5x5, etc.
    double mesh_resolution = 20.0;        // mm between probe points
    bool has_z_probe = false;             // Z probe available
    std::string probe_type = "none";      // "bltouch", "inductive", "capacitive", "eddy"
    
    // Probe-specific settings
    double probe_x_offset = 0.0;         // mm - probe X offset from nozzle
    double probe_y_offset = 0.0;         // mm - probe Y offset from nozzle
    double probe_z_offset = 0.0;         // mm - probe Z offset from nozzle
    double probing_speed = 5.0;          // mm/s - probing feed rate
};

// Complete build plate profile
struct BuildPlateProfile {
    std::string name;                     // "Prusa i3 MK3S", "Ender 3 V2"
    std::string manufacturer = "Generic"; // Printer manufacturer
    std::string printer_model;            // Compatible printer models
    
    // Core properties
    BuildPlateThermal thermal;
    BuildPlatePhysical physical;
    LevelingSystem leveling;
    
    // Available build surfaces
    std::vector<BuildSurface> available_surfaces;
    std::string default_surface;         // Name of default surface
    
    // Calibration and maintenance
    bool requires_initial_calibration = true;
    double recalibration_interval = 100.0; // hours between recalibrations  
    std::vector<std::string> maintenance_notes;
    
    // Safety features
    bool has_thermal_runaway_protection = true;
    bool has_emergency_stop = true;
    double max_safe_z_height = 250.0;    // mm - maximum safe Z position
    
    // Metadata
    std::string profile_version = "1.0";
    bool is_oem_profile = true;
    std::string created_date;
};

// Build plate profile manager
class BuildPlateManager {
public:
    // Load build plate profiles database
    static std::vector<BuildPlateProfile> load_build_plate_database();
    
    // Get profile by printer model
    static BuildPlateProfile get_build_plate_profile(const std::string& printer_model);
    
    // Save custom build plate profile
    static bool save_custom_build_plate(const BuildPlateProfile& profile);
    
    // Build surface management
    static std::vector<BuildSurface> get_compatible_surfaces(const BuildPlateProfile& plate);
    static BuildSurface get_surface_by_name(const BuildPlateProfile& plate, const std::string& surface_name);
    
    // Calculate effective Z positions with surface compensation
    static double calculate_effective_z_position(const BuildPlateProfile& plate, 
                                               const std::string& surface_name,
                                               double nominal_z);
    
    // Custom Z-offset management for magnetic surface replacements
    static double apply_custom_magnetic_offset(const BuildPlateProfile& plate,
                                             const std::string& surface_name,
                                             double custom_offset_mm);
    
    // Automatic Z-offset detection for different magnetic surfaces
    static double detect_magnetic_surface_offset(const BuildPlateProfile& plate,
                                               const std::string& old_surface,
                                               const std::string& new_surface);
    
    // Eddy current sensor compensation for non-conductive surfaces  
    static double calculate_eddy_current_compensation(const BuildPlateProfile& plate,
                                                    const BuildSurface& surface);
    
    // Build plate heating time estimation
    static double estimate_heating_time(const BuildPlateProfile& plate, 
                                      double target_temperature, 
                                      double ambient_temperature = 20.0);
    
    // Thermal expansion compensation
    static geometry::Point2D calculate_thermal_expansion(const BuildPlateProfile& plate,
                                                       const geometry::Point2D& position,
                                                       double temperature);
    
    // Validation and compatibility
    static bool validate_build_plate_profile(const BuildPlateProfile& profile, std::string& error_message);
    static bool check_material_surface_compatibility(const std::string& material, const BuildSurface& surface);
    
private:
    static std::vector<BuildPlateProfile> oem_plates_;
    static std::vector<BuildPlateProfile> custom_plates_;
    static void initialize_oem_build_plates();
    static std::string get_database_path();
};

} // namespace turbo_snail::config