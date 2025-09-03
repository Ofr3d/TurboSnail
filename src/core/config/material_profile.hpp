#pragma once

#include <string>
#include <vector>
#include <map>

namespace turbo_snail::config {

// Material thermal properties
struct ThermalProperties {
    double nozzle_temperature = 200.0;        // °C - printing temperature
    double bed_temperature = 60.0;            // °C - heated bed temperature
    double chamber_temperature = 0.0;         // °C - heated chamber (if available)
    double glass_transition_temp = 60.0;      // °C - Tg for warping prediction
    double melting_point = 160.0;             // °C - material melting point
    double thermal_expansion = 0.00007;       // coefficient per °C
};

// Material flow and mechanical properties
struct FlowProperties {
    double viscosity_factor = 1.0;            // Relative viscosity (PLA = 1.0)
    double max_volumetric_flow = 12.0;        // mm³/s maximum flow rate
    double pressure_advance = 0.05;           // seconds - linear advance factor
    double retraction_length = 1.0;           // mm - optimal retraction distance
    double retraction_speed = 25.0;           // mm/s - retraction speed
    double wipe_distance = 2.0;               // mm - nozzle wipe after retraction
};

// Dimensional accuracy and shrinkage
struct DimensionalProperties {
    double shrinkage_xy = 0.003;               // 0.3% XY shrinkage (typical PLA)
    double shrinkage_z = 0.001;                // 0.1% Z shrinkage
    double first_layer_expansion = 0.0;        // mm - elephant foot compensation
    double dimensional_accuracy = 0.1;         // mm - expected tolerance
    bool requires_enclosure = false;           // For ABS, ASA, PC
};

// Layer adhesion and surface quality
struct AdhesionProperties {
    double layer_adhesion_strength = 1.0;     // Relative strength (PLA = 1.0)
    double surface_roughness = 0.5;           // μm - typical surface finish
    double overhang_angle = 45.0;             // degrees - maximum unsupported angle
    double bridging_distance = 10.0;          // mm - maximum bridge span
    std::string bed_adhesion_type = "none";   // "none", "brim", "raft", "skirt"
};

// Complete material profile
struct MaterialProfile {
    std::string name;                          // "PLA Premium", "PETG Transparent"
    std::string manufacturer = "Generic";      // Brand name
    std::string material_type;                 // "PLA", "ABS", "PETG", "TPU"
    std::string color = "Natural";             // Color designation
    
    // Material properties
    ThermalProperties thermal;
    FlowProperties flow;
    DimensionalProperties dimensional;
    AdhesionProperties adhesion;
    
    // Quality presets
    std::map<std::string, double> speed_presets; // "draft"->80, "normal"->50, "detail"->30
    std::vector<std::string> compatible_extruders; // Nozzle materials: "brass", "steel", "ruby"
    
    // Environmental requirements
    double storage_temperature = 25.0;        // °C - optimal storage temp
    double humidity_sensitivity = 0.3;         // 0.0-1.0 - moisture absorption
    bool requires_drying = false;              // Pre-print drying requirement
    
    // Safety and compliance
    std::vector<std::string> safety_notes;     // VOCs, ventilation requirements
    std::string recyclability = "Standard";    // Recycling classification
    
    // Metadata
    std::string profile_version = "1.0";
    std::string created_date;
    std::string last_modified;
    bool is_oem_profile = true;                // OEM vs aftermarket/custom
};

// Material profile database manager
class MaterialProfileManager {
public:
    // Load material profiles from database
    static std::vector<MaterialProfile> load_material_database();
    
    // Save custom material profile (requires validation)
    static bool save_custom_material(const MaterialProfile& profile, bool requires_approval = true);
    
    // Get profile by name and type
    static MaterialProfile get_material_profile(const std::string& name, const std::string& type);
    
    // Get materials by type
    static std::vector<MaterialProfile> get_materials_by_type(const std::string& type);
    
    // Get all available material names
    static std::vector<std::string> get_available_materials();
    
    // OEM material presets (pre-approved)
    static std::vector<MaterialProfile> get_oem_materials();
    
    // Custom/aftermarket materials (user submissions)
    static std::vector<MaterialProfile> get_custom_materials();
    
    // Material compatibility checking
    static bool check_material_extruder_compatibility(const MaterialProfile& material, const std::string& extruder_type);
    
    // Validation and approval system
    static bool validate_material_profile(const MaterialProfile& profile, std::string& error_message);
    static bool approve_custom_material(const std::string& name);
    static bool reject_custom_material(const std::string& name, const std::string& reason);
    
    // Calculate shrinkage compensation
    static void apply_shrinkage_compensation(MaterialProfile& profile, double target_accuracy = 0.1);
    
private:
    static std::string get_database_path();
    static std::vector<MaterialProfile> oem_materials_;
    static std::vector<MaterialProfile> custom_materials_;
    static void initialize_oem_database();
    static void initialize_material_presets();
};

} // namespace turbo_snail::config