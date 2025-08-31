#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>

namespace mako {
namespace multimaterial {

/**
 * @brief Material properties for multi-material printing
 */
struct MaterialProperties {
    std::string material_id;           // Unique identifier
    std::string display_name;          // User-friendly name
    std::string material_type;         // PLA, ABS, PETG, TPU, etc.
    
    // Temperature settings
    double nozzle_temperature = 210.0;      // °C
    double bed_temperature = 60.0;          // °C
    double chamber_temperature = 0.0;       // °C
    
    // Flow and extrusion
    double flow_rate_multiplier = 1.0;     // Flow adjustment
    double linear_advance = 0.05;           // Pressure advance value
    double retraction_distance = 2.0;       // mm
    double retraction_speed = 40.0;         // mm/s
    double z_lift = 0.0;                   // mm Z-lift during retraction
    
    // Cooling settings
    double fan_speed = 100.0;              // 0-100% part cooling fan
    double bridge_fan_speed = 100.0;       // Fan speed for bridges
    int min_layer_time = 10;               // seconds
    
    // Physical properties
    double density = 1.25;                 // g/cm³
    double diameter = 1.75;                // mm filament diameter
    double cost_per_kg = 25.0;             // USD per kilogram
    
    // Compatibility
    std::vector<std::string> compatible_materials; // Materials that can be used together
    std::vector<std::string> incompatible_materials; // Materials to avoid mixing
    bool requires_enclosure = false;        // Chamber heating required
    bool supports_soluble_support = false; // Can be used as soluble support
};

/**
 * @brief Tool/extruder configuration
 */
struct ToolConfiguration {
    int tool_index;                        // Tool number (0, 1, 2, etc.)
    std::string material_id;               // Currently loaded material
    double nozzle_diameter = 0.4;          // mm
    double nozzle_offset_x = 0.0;          // mm X offset from primary tool
    double nozzle_offset_y = 0.0;          // mm Y offset from primary tool
    double nozzle_offset_z = 0.0;          // mm Z offset from primary tool
    
    // Tool-specific settings
    double max_flow_rate = 15.0;           // mm³/s maximum volumetric flow
    double retract_restart_extra = 0.0;    // mm extra extrusion after unretract
    
    // Wipe tower settings
    double wipe_volume = 200.0;            // mm³ volume to purge during tool change
    double prime_volume = 50.0;            // mm³ volume to prime with
    
    bool is_active = true;                 // Tool is available for use
    std::string extruder_type = "standard"; // standard, mmu2, ercf, etc.
};

/**
 * @brief Tool change sequence definition
 */
struct ToolChangeSequence {
    int from_tool;                         // Source tool index
    int to_tool;                           // Target tool index
    double unload_distance = 80.0;         // mm to unload filament
    double load_distance = 80.0;           // mm to load filament
    double unload_speed = 25.0;            // mm/s unload speed
    double load_speed = 25.0;              // mm/s load speed
    double wipe_distance = 5.0;            // mm to wipe after change
    std::string custom_gcode;              // Custom G-code for this transition
};

/**
 * @brief Prime tower configuration
 */
struct PrimeTower {
    bool enabled = true;
    double x_position = 200.0;             // mm X position on bed
    double y_position = 200.0;             // mm Y position on bed
    double width = 20.0;                   // mm tower width
    double height = 0.0;                   // mm tower height (0 = auto)
    double brim_width = 2.0;               // mm brim around tower
    
    // Advanced settings
    double volume_per_layer = 100.0;       // mm³ to purge per layer
    int walls = 2;                         // Number of tower walls
    double infill_density = 0.1;           // Tower infill density
    bool use_sparse_layers = true;         // Skip tower on single-material layers
    
    std::vector<int> required_tools;       // Tools that need this tower
};

/**
 * @brief Flush/purge volume matrix
 */
class PurgeVolumeMatrix {
private:
    std::unordered_map<std::string, std::unordered_map<std::string, double>> volume_matrix_;
    
public:
    /**
     * @brief Set purge volume for material transition
     * @param from_material Source material ID
     * @param to_material Target material ID
     * @param volume_mm3 Volume to purge in mm³
     */
    void set_purge_volume(const std::string& from_material, 
                         const std::string& to_material, double volume_mm3);
    
    /**
     * @brief Get purge volume for material transition
     * @param from_material Source material ID
     * @param to_material Target material ID
     * @return Purge volume in mm³
     */
    double get_purge_volume(const std::string& from_material, 
                           const std::string& to_material) const;
    
    /**
     * @brief Generate default purge volumes based on material properties
     * @param materials List of available materials
     */
    void generate_default_volumes(const std::vector<MaterialProperties>& materials);
};

/**
 * @brief Comprehensive Multi-Material Management System
 * 
 * Features:
 * - MMU2S, ERCF, and custom MMU support
 * - Intelligent purge volume calculation
 * - Prime tower optimization
 * - Tool change sequence management
 * - Material compatibility checking
 * - Ooze prevention and cleanup
 * - Multi-material interlocking (Cura compatibility)
 */
class MultiMaterialSystem {
private:
    // Material database
    std::vector<MaterialProperties> materials_;
    std::unordered_map<std::string, MaterialProperties> material_lookup_;
    
    // Tool configuration
    std::vector<ToolConfiguration> tools_;
    std::unordered_map<int, ToolConfiguration> tool_lookup_;
    
    // Tool change sequences
    std::vector<ToolChangeSequence> tool_change_sequences_;
    
    // Purge settings
    PurgeVolumeMatrix purge_volumes_;
    PrimeTower prime_tower_;
    
    // System configuration
    struct Config {
        std::string mmu_type = "prusa_mmu2s";    // MMU system type
        bool enable_prime_tower = true;          // Use prime tower
        bool enable_ooze_prevention = true;      // Prevent oozing during idle
        double idle_temperature_reduction = 10.0; // °C to reduce when idle
        double toolchange_retraction = 5.0;      // mm extra retraction for tool change
        bool enable_wipe_tower_sparse = true;    // Skip tower on single-tool layers
        double min_purge_volume = 50.0;          // mm³ minimum purge volume
        double max_purge_volume = 500.0;         // mm³ maximum purge volume
        bool enable_advanced_purging = true;     // Use advanced purge patterns
    } config_;
    
    // Current state
    int current_tool_ = 0;
    std::string current_material_;
    double current_layer_height_ = 0.2;
    
public:
    MultiMaterialSystem();
    
    /**
     * @brief Initialize multi-material system with configuration
     * @param mmu_type Type of MMU system ("prusa_mmu2s", "ercf_v2", "custom")
     * @param num_tools Number of available tools/extruders
     */
    bool initialize(const std::string& mmu_type, int num_tools);
    
    /**
     * @brief Add material to the system
     * @param material Material properties to add
     */
    void add_material(const MaterialProperties& material);
    
    /**
     * @brief Configure tool with material and settings
     * @param tool_index Tool number to configure
     * @param config Tool configuration
     */
    bool configure_tool(int tool_index, const ToolConfiguration& config);
    
    /**
     * @brief Load filament into specified tool
     * @param tool_index Tool to load
     * @param material_id Material being loaded
     * @return G-code sequence for loading
     */
    std::string load_filament(int tool_index, const std::string& material_id);
    
    /**
     * @brief Unload filament from specified tool
     * @param tool_index Tool to unload
     * @return G-code sequence for unloading
     */
    std::string unload_filament(int tool_index);
    
    /**
     * @brief Generate tool change G-code sequence
     * @param from_tool Current tool
     * @param to_tool Target tool
     * @param layer_z Current Z height
     * @param x_pos Current X position
     * @param y_pos Current Y position
     * @return Complete tool change G-code
     */
    std::string generate_tool_change(int from_tool, int to_tool, 
                                   double layer_z, double x_pos, double y_pos);
    
    /**
     * @brief Calculate optimal purge volume for material transition
     * @param from_material Source material ID
     * @param to_material Target material ID
     * @param mixing_ratio How much materials have mixed (0-1)
     * @return Optimal purge volume in mm³
     */
    double calculate_purge_volume(const std::string& from_material,
                                const std::string& to_material,
                                double mixing_ratio = 0.0);
    
    /**
     * @brief Generate prime tower G-code for current layer
     * @param layer_index Current layer number
     * @param layer_z Z height
     * @param tools_used Tools used on this layer
     * @return Prime tower G-code
     */
    std::string generate_prime_tower_layer(int layer_index, double layer_z,
                                          const std::vector<int>& tools_used);
    
    /**
     * @brief Check material compatibility
     * @param material1 First material ID
     * @param material2 Second material ID
     * @return True if materials are compatible
     */
    bool check_material_compatibility(const std::string& material1,
                                    const std::string& material2) const;
    
    /**
     * @brief Optimize tool change sequence for print
     * @param layer_tool_usage Tool usage per layer
     * @return Optimized tool change order
     */
    std::vector<std::vector<int>> optimize_tool_changes(
        const std::vector<std::vector<int>>& layer_tool_usage);
    
    /**
     * @brief Generate ooze prevention G-code
     * @param idle_tool Tool that will be idle
     * @param idle_duration_s Expected idle time in seconds
     * @return Ooze prevention G-code
     */
    std::string generate_ooze_prevention(int idle_tool, double idle_duration_s);
    
    /**
     * @brief Get current material properties for tool
     * @param tool_index Tool to query
     * @return Material properties or nullptr if not found
     */
    const MaterialProperties* get_tool_material(int tool_index) const;
    
    /**
     * @brief Configuration getters/setters
     */
    void set_config(const Config& config) { config_ = config; }
    Config& get_config() { return config_; }
    
    void set_prime_tower(const PrimeTower& tower) { prime_tower_ = tower; }
    PrimeTower& get_prime_tower() { return prime_tower_; }
    
    PurgeVolumeMatrix& get_purge_volumes() { return purge_volumes_; }
    
    std::vector<MaterialProperties>& get_materials() { return materials_; }
    std::vector<ToolConfiguration>& get_tools() { return tools_; }

private:
    /**
     * @brief Initialize MMU-specific settings
     * @param mmu_type Type of MMU system
     */
    void setup_mmu_specifics(const std::string& mmu_type);
    
    /**
     * @brief Generate G-code for specific MMU type
     * @param command MMU command type
     * @param parameters Command parameters
     * @return MMU-specific G-code
     */
    std::string generate_mmu_gcode(const std::string& command,
                                  const std::vector<std::string>& parameters);
    
    /**
     * @brief Calculate temperature for mixed materials
     * @param material1 First material
     * @param material2 Second material
     * @param ratio Mixing ratio (0.0 = pure material1, 1.0 = pure material2)
     * @return Optimal temperature
     */
    double calculate_mixed_temperature(const MaterialProperties& material1,
                                     const MaterialProperties& material2,
                                     double ratio);
    
    /**
     * @brief Generate advanced purge pattern
     * @param purge_volume Volume to purge in mm³
     * @param nozzle_diameter Nozzle diameter
     * @return Purge pattern G-code
     */
    std::string generate_purge_pattern(double purge_volume, double nozzle_diameter);
    
    /**
     * @brief Validate tool change feasibility
     * @param from_tool Source tool
     * @param to_tool Target tool
     * @return True if change is possible
     */
    bool validate_tool_change(int from_tool, int to_tool);
    
    /**
     * @brief Calculate material waste for tool change
     * @param from_material Source material
     * @param to_material Target material
     * @param purge_volume Purge volume used
     * @return Material waste in grams
     */
    double calculate_material_waste(const std::string& from_material,
                                  const std::string& to_material,
                                  double purge_volume);
};

/**
 * @brief Multi-material interlocking system (Cura compatibility)
 */
class MaterialInterlocking {
public:
    /**
     * @brief Generate interlocking structures between materials
     * @param layer_data Layer geometry data
     * @param material_regions Regions assigned to each material
     * @return Modified geometry with interlocking features
     */
    static std::vector<std::vector<std::pair<double, double>>> 
    generate_interlocking(const std::vector<std::vector<std::pair<double, double>>>& layer_data,
                         const std::unordered_map<int, std::string>& material_regions);

private:
    /**
     * @brief Find interfaces between different materials
     * @param layer_data Layer geometry
     * @param material_regions Material assignments
     * @return Interface boundaries
     */
    static std::vector<std::vector<std::pair<double, double>>>
    find_material_interfaces(const std::vector<std::vector<std::pair<double, double>>>& layer_data,
                           const std::unordered_map<int, std::string>& material_regions);
    
    /**
     * @brief Generate interlocking teeth along interface
     * @param interface Interface boundary
     * @param tooth_size Size of interlocking teeth
     * @param tooth_spacing Spacing between teeth
     * @return Interlocking geometry
     */
    static std::vector<std::pair<double, double>>
    generate_interlocking_teeth(const std::vector<std::pair<double, double>>& interface,
                              double tooth_size, double tooth_spacing);
};

/**
 * @brief Multi-material preset configurations
 */
namespace multimaterial_presets {
    
    /**
     * @brief Prusa MMU2S configuration
     */
    MultiMaterialSystem::Config prusa_mmu2s_preset();
    
    /**
     * @brief ERCF v2 configuration
     */
    MultiMaterialSystem::Config ercf_v2_preset();
    
    /**
     * @brief Manual tool change configuration
     */
    MultiMaterialSystem::Config manual_toolchange_preset();
    
    /**
     * @brief Quality-focused multi-material preset
     */
    MultiMaterialSystem::Config quality_multimaterial_preset();
    
    /**
     * @brief Speed-focused multi-material preset
     */
    MultiMaterialSystem::Config speed_multimaterial_preset();
}

} // namespace multimaterial
} // namespace mako