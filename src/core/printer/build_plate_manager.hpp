#pragma once

/**
 * @file build_plate_manager.hpp
 * @brief Advanced Build Plate Customization System
 * 
 * Implements comprehensive build plate management with:
 * - Custom build plate profiles with thickness/material properties
 * - Z-offset calculation for eddy current sensors and magnetic surfaces  
 * - Real build plate visualization matching actual hardware
 * - Quick-swap build plate configuration
 * - Temperature compensation for build surface materials
 */

#include "../geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace mako::printer {

// Build plate surface materials with thermal properties
enum class BuildSurfaceMaterial {
    GLASS,                  // Borosilicate glass
    PEI_SHEET,             // PEI flexible sheet
    MAGNETIC_PEI,          // Magnetic PEI surface
    SPRING_STEEL,          // Spring steel sheet
    BUILDTAK,              // BuildTak adhesive surface
    GAROLITE_G10,          // G10/FR4 composite
    ALUMINUM,              // Raw aluminum bed
    COPPER,                // Copper surface
    CARBON_FIBER,          // Carbon fiber sheet
    CUSTOM                 // User-defined material
};

// Build plate geometry and configuration
struct BuildPlateProfile {
    std::string name;                      // User-friendly name
    std::string id;                        // Unique identifier
    
    // Physical dimensions
    double width_mm = 220.0;               // X dimension
    double height_mm = 220.0;              // Y dimension  
    double thickness_mm = 3.0;             // Total thickness
    
    // Surface configuration
    BuildSurfaceMaterial surface_material = BuildSurfaceMaterial::PEI_SHEET;
    double surface_thickness_mm = 0.5;     // Top surface layer thickness
    bool is_removable = true;              // Can be removed for cleaning
    bool is_magnetic = true;               // Magnetic attachment
    
    // Thermal properties
    double thermal_conductivity = 0.25;    // W/m·K for heat distribution
    double thermal_expansion_coeff = 0.000023; // per °C expansion
    double max_temperature = 120.0;        // Maximum safe temperature
    
    // Sensor compatibility  
    bool eddy_current_compatible = true;   // Works with eddy current leveling
    bool mechanical_probe_compatible = true; // Works with mechanical probes
    bool capacitive_probe_compatible = false; // Works with capacitive probes
    double sensor_offset_mm = 0.0;         // Additional Z offset for sensors
    
    // Visual representation
    std::string texture_path;              // Path to surface texture image
    std::array<float, 3> color_rgb = {0.8f, 0.8f, 0.8f}; // RGB color
    double glossiness = 0.2;               // Surface glossiness 0-1
    
    // Usage statistics
    int print_count = 0;                   // Prints completed on this plate
    double total_print_time_hours = 0.0;   // Cumulative print time
    std::chrono::system_clock::time_point last_used;
    std::chrono::system_clock::time_point created;
    
    // Maintenance
    bool needs_cleaning = false;
    bool needs_replacement = false;
    double wear_level = 0.0;               // 0.0-1.0 wear indicator
    std::string maintenance_notes;
};

// Z-offset calculation for different sensor types
struct SensorOffsetCalculation {
    double bed_leveling_sensor_z = 0.0;    // Z position detected by sensor
    double build_plate_thickness = 3.0;    // Physical plate thickness
    double surface_material_thickness = 0.5; // Top surface layer
    double magnetic_field_offset = 0.0;    // For eddy current sensors on non-conductive surfaces
    double user_manual_offset = 0.0;       // Additional user adjustment
    
    // Calculated offsets
    double calculated_z_offset = 0.0;      // Final Z offset to use
    double nozzle_to_surface_distance = 0.0; // Real distance to print surface
    
    std::string calculation_method;        // "eddy_current", "mechanical", "capacitive"
    bool calculation_valid = true;
    std::string error_message;
};

// Build plate visualization data
struct BuildPlateVisualization {
    // 3D model data for accurate representation
    std::vector<mako::geometry::Triangle> plate_mesh;
    std::vector<mako::geometry::Point2D> texture_coords;
    
    // Surface texture and material properties
    std::string material_shader;          // Shader for realistic rendering
    std::map<std::string, float> shader_params; // Material parameters
    
    // Print area boundaries
    mako::geometry::Polygon printable_area; // Actual printable region
    std::vector<mako::geometry::Polygon> exclusion_zones; // Areas to avoid
    
    // Visual indicators
    bool show_grid_lines = true;
    bool show_center_point = true;
    bool show_dimensions = false;
    double grid_spacing_mm = 10.0;
};

// Build plate management system
class BuildPlateManager {
public:
    BuildPlateManager();
    ~BuildPlateManager() = default;
    
    // Profile management
    bool create_build_plate_profile(const BuildPlateProfile& profile);
    bool update_build_plate_profile(const std::string& profile_id, const BuildPlateProfile& profile);
    bool delete_build_plate_profile(const std::string& profile_id);
    
    std::vector<std::string> list_build_plate_profiles();
    std::shared_ptr<BuildPlateProfile> get_build_plate_profile(const std::string& profile_id);
    
    // Active plate management
    bool set_active_build_plate(const std::string& profile_id);
    std::shared_ptr<BuildPlateProfile> get_active_build_plate();
    std::string get_active_build_plate_id();
    
    // Z-offset calculation and management
    SensorOffsetCalculation calculate_z_offset(
        const std::string& profile_id,
        const std::string& sensor_type, // "eddy_current", "mechanical", "capacitive"  
        double sensor_reading_z,
        double additional_user_offset = 0.0
    );
    
    bool apply_z_offset_compensation(const SensorOffsetCalculation& offset_calc);
    double get_current_z_offset();
    
    // Quick-swap functionality for magnetic surfaces
    struct QuickSwapSession {
        std::string previous_plate_id;
        std::string new_plate_id;
        SensorOffsetCalculation offset_adjustment;
        bool requires_releveling = false;
        std::vector<std::string> setup_instructions;
    };
    
    QuickSwapSession initiate_quick_swap(const std::string& new_plate_id);
    bool complete_quick_swap(const QuickSwapSession& session);
    
    // Temperature compensation
    double calculate_thermal_expansion_offset(
        const std::string& profile_id,
        double current_bed_temperature,
        double ambient_temperature = 20.0
    );
    
    // Build plate visualization
    BuildPlateVisualization generate_plate_visualization(const std::string& profile_id);
    bool update_plate_visualization(const std::string& profile_id);
    
    // Maintenance tracking
    void record_print_completion(const std::string& profile_id, double print_time_hours);
    void update_wear_level(const std::string& profile_id, double wear_increment);
    std::vector<std::string> get_maintenance_alerts();
    
    // Import/Export
    bool export_build_plate_profiles(const std::string& file_path);
    bool import_build_plate_profiles(const std::string& file_path);
    
    // OEM and community plate database
    std::vector<BuildPlateProfile> get_oem_plate_profiles(const std::string& printer_model);
    std::vector<BuildPlateProfile> get_community_plate_profiles();
    bool contribute_plate_profile(const BuildPlateProfile& profile); // Submit to community
    
private:
    std::map<std::string, std::shared_ptr<BuildPlateProfile>> profiles_;
    std::string active_profile_id_;
    double current_z_offset_ = 0.0;
    
    // Helper methods
    std::string generate_profile_id(const std::string& name);
    bool validate_profile(const BuildPlateProfile& profile, std::string& error_message);
    void initialize_default_profiles();
    void load_oem_profiles();
    
    // Material property calculations
    double get_material_thermal_conductivity(BuildSurfaceMaterial material);
    double get_material_expansion_coefficient(BuildSurfaceMaterial material);
    double get_material_max_temperature(BuildSurfaceMaterial material);
    
    // Sensor-specific calculations
    double calculate_eddy_current_offset(const BuildPlateProfile& profile, double sensor_reading);
    double calculate_mechanical_probe_offset(const BuildPlateProfile& profile, double sensor_reading);
    double calculate_capacitive_probe_offset(const BuildPlateProfile& profile, double sensor_reading);
    
    // File I/O
    bool save_profiles_to_file();
    bool load_profiles_from_file();
    std::string get_profiles_file_path();
};

// Utility functions
namespace build_plate_utils {
    
    // Material property lookups
    std::string get_material_name(BuildSurfaceMaterial material);
    BuildSurfaceMaterial get_material_from_string(const std::string& material_name);
    std::vector<std::string> get_all_material_names();
    
    // Build plate recommendations
    BuildPlateProfile recommend_plate_for_material(const std::string& print_material);
    BuildPlateProfile recommend_plate_for_printer(const std::string& printer_model);
    
    // Compatibility checks
    bool is_material_compatible(BuildSurfaceMaterial plate_material, const std::string& print_material);
    bool is_temperature_safe(const BuildPlateProfile& profile, double target_temperature);
    
    // Quick setup wizards
    BuildPlateProfile create_glass_bed_profile(double width, double height, double thickness = 4.0);
    BuildPlateProfile create_pei_magnetic_profile(double width, double height);
    BuildPlateProfile create_spring_steel_profile(double width, double height);
    
    // Maintenance helpers
    bool should_clean_plate(const BuildPlateProfile& profile);
    bool should_replace_plate(const BuildPlateProfile& profile);
    std::vector<std::string> get_cleaning_instructions(BuildSurfaceMaterial material);
    std::vector<std::string> get_replacement_recommendations(const BuildPlateProfile& profile);
}

} // namespace mako::printer