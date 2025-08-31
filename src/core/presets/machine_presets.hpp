#pragma once

#include "../gcode/gcode_macro_system.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <chrono>

namespace mako {
namespace presets {

/**
 * @brief Machine Presets System with Start/End/Layer Change Sequences
 * 
 * Provides comprehensive machine-specific G-code sequences for:
 * - Print start sequences (bed leveling, heating, priming)
 * - Print end sequences (cooling, bed clearing, parking)
 * - Layer change sequences (Z-hop, retraction, speed changes)
 * - Tool change sequences (multi-extruder support)
 * - Custom sequences for specific printer models
 * - User-customizable templates and macros
 */
class MachinePresets {
public:
    /**
     * @brief Machine preset categories
     */
    enum class PresetType {
        PRINT_START,           // Beginning of print sequence
        PRINT_END,             // End of print sequence  
        LAYER_CHANGE,          // Layer change sequence
        TOOL_CHANGE,           // Extruder/tool change
        FILAMENT_CHANGE,       // Filament swap sequence
        PAUSE_RESUME,          // Pause/resume sequences
        TEMPERATURE_CONTROL,   // Temperature management
        BED_LEVELING,          // Bed leveling routines
        CALIBRATION,           // Calibration sequences
        MAINTENANCE,           // Maintenance routines
        EMERGENCY,             // Emergency stop/recovery
        CUSTOM_SEQUENCE        // User-defined sequences
    };
    
    /**
     * @brief Machine-specific preset configuration
     */
    struct MachinePreset {
        std::string preset_id;                    // Unique identifier
        std::string name;                         // Display name
        std::string description;                  // Detailed description
        PresetType type;                         // Preset category
        
        // Machine compatibility
        std::vector<std::string> compatible_printers;  // Supported printer models
        std::string printer_series;             // Printer series/family
        std::string manufacturer;               // Printer manufacturer
        
        // G-code sequence
        std::vector<std::string> gcode_sequence; // Complete G-code sequence
        std::string raw_gcode;                   // Raw G-code as single string
        
        // Parameters and customization
        struct PresetParameter {
            std::string parameter_name;          // Parameter identifier
            std::string display_name;            // User-friendly name
            std::string parameter_type;          // "temperature", "speed", "distance", etc.
            double default_value;                // Default parameter value
            double min_value;                    // Minimum allowed value
            double max_value;                    // Maximum allowed value
            std::string unit;                    // Unit of measurement
            std::string description;             // Parameter description
            bool user_adjustable;               // Whether user can modify
        };
        std::vector<PresetParameter> parameters; // Customizable parameters
        
        // Usage context
        std::string usage_notes;                 // How/when to use this preset
        std::string prerequisites;               // What needs to be done first
        std::string safety_warnings;            // Important safety information
        std::chrono::seconds estimated_duration; // How long sequence takes
        
        // Metadata
        std::string author;                      // Creator of the preset
        std::string version;                     // Preset version
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point modified_at;
        bool is_builtin;                        // Built-in vs user-created
        bool is_validated;                      // Tested and verified
        int usage_count;                        // How many times used
        double user_rating;                     // User rating (1-5)
        std::vector<std::string> tags;          // Searchable tags
    };
    
    /**
     * @brief Complete machine configuration with all presets
     */
    struct MachineConfiguration {
        std::string machine_id;                  // Machine identifier
        std::string machine_name;                // Machine display name
        std::string manufacturer;                // Manufacturer name
        std::string model;                       // Model name/number
        
        // Assigned presets for each category
        std::unordered_map<PresetType, std::string> assigned_presets;
        
        // Machine-specific settings
        struct MachineSettings {
            // Build volume
            double build_volume_x;
            double build_volume_y; 
            double build_volume_z;
            
            // Extruder configuration
            int extruder_count;
            std::vector<double> nozzle_diameters;
            std::string extruder_type; // "bowden", "direct", etc.
            
            // Heated components
            bool has_heated_bed;
            bool has_heated_chamber;
            double max_bed_temp;
            double max_hotend_temp;
            double max_chamber_temp;
            
            // Movement capabilities
            double max_feedrate_x;
            double max_feedrate_y;
            double max_feedrate_z;
            double max_feedrate_e;
            double max_acceleration;
            double max_jerk;
            
            // Features
            bool supports_auto_leveling;
            bool supports_mesh_leveling;
            bool supports_filament_runout;
            bool supports_power_recovery;
            bool supports_linear_advance;
            
            // Communication
            std::string communication_protocol; // "USB", "WiFi", "Ethernet", etc.
            int baud_rate;
        } settings;
        
        // Custom overrides
        std::unordered_map<std::string, std::string> custom_variables;
        std::vector<std::string> custom_macros;
    };
    
    /**
     * @brief Constructor
     */
    MachinePresets();
    
    /**
     * @brief Initialize machine presets system
     * @return true if initialization successful
     */
    bool initialize();
    
    // Preset Management
    
    /**
     * @brief Create new machine preset
     * @param name Preset name
     * @param type Preset type
     * @param gcode_sequence G-code commands
     * @return Preset ID if created successfully
     */
    std::string create_preset(const std::string& name, 
                             PresetType type,
                             const std::vector<std::string>& gcode_sequence);
    
    /**
     * @brief Update existing preset
     * @param preset_id Preset to update
     * @param updated_preset Updated preset data
     * @return true if updated successfully
     */
    bool update_preset(const std::string& preset_id, const MachinePreset& updated_preset);
    
    /**
     * @brief Delete preset
     * @param preset_id Preset to delete
     * @return true if deleted successfully
     */
    bool delete_preset(const std::string& preset_id);
    
    /**
     * @brief Get preset by ID
     * @param preset_id Preset identifier
     * @return Preset data (empty if not found)
     */
    MachinePreset get_preset(const std::string& preset_id) const;
    
    /**
     * @brief Get all presets of specific type
     * @param type Preset type
     * @param printer_model Filter by printer model (empty = all)
     * @return Vector of matching presets
     */
    std::vector<MachinePreset> get_presets_by_type(PresetType type, 
                                                   const std::string& printer_model = "") const;
    
    /**
     * @brief Search presets by name or description
     * @param search_term Search string
     * @param type Filter by type (optional)
     * @return Matching presets
     */
    std::vector<MachinePreset> search_presets(const std::string& search_term,
                                             PresetType type = static_cast<PresetType>(-1)) const;
    
    // Machine Configuration
    
    /**
     * @brief Create machine configuration
     * @param machine_name Machine name
     * @param manufacturer Manufacturer name
     * @param model Model name
     * @return Machine ID if created successfully
     */
    std::string create_machine_configuration(const std::string& machine_name,
                                            const std::string& manufacturer,
                                            const std::string& model);
    
    /**
     * @brief Assign preset to machine configuration
     * @param machine_id Machine identifier
     * @param preset_type Type of preset
     * @param preset_id Preset to assign
     * @return true if assigned successfully
     */
    bool assign_preset_to_machine(const std::string& machine_id,
                                 PresetType preset_type,
                                 const std::string& preset_id);
    
    /**
     * @brief Get complete machine configuration
     * @param machine_id Machine identifier
     * @return Machine configuration
     */
    MachineConfiguration get_machine_configuration(const std::string& machine_id) const;
    
    /**
     * @brief Get all configured machines
     * @return Vector of machine configurations
     */
    std::vector<MachineConfiguration> get_all_machine_configurations() const;
    
    /**
     * @brief Generate complete G-code sequence for machine
     * @param machine_id Machine identifier
     * @param preset_type Type of sequence needed
     * @param context Additional context variables
     * @return Generated G-code sequence
     */
    std::vector<std::string> generate_machine_gcode(const std::string& machine_id,
                                                   PresetType preset_type,
                                                   const std::unordered_map<std::string, std::string>& context = {});
    
    // Built-in Presets
    
    /**
     * @brief Load built-in presets for common printers
     */
    void load_builtin_presets();
    
    /**
     * @brief Get built-in presets for specific printer
     * @param manufacturer Printer manufacturer
     * @param model Printer model
     * @return Vector of built-in presets
     */
    std::vector<MachinePreset> get_builtin_presets(const std::string& manufacturer,
                                                  const std::string& model) const;
    
    // Template System
    
    /**
     * @brief Create preset from template
     * @param template_name Template identifier
     * @param customization_params Template parameters
     * @return Created preset ID
     */
    std::string create_preset_from_template(const std::string& template_name,
                                           const std::unordered_map<std::string, std::string>& customization_params);
    
    /**
     * @brief Get available preset templates
     * @param type Filter by preset type (optional)
     * @return Vector of template names
     */
    std::vector<std::string> get_available_templates(PresetType type = static_cast<PresetType>(-1)) const;
    
    // Parameter Substitution
    
    /**
     * @brief Process G-code with parameter substitution
     * @param gcode_template Template G-code with placeholders
     * @param parameters Parameter values
     * @return Processed G-code
     */
    std::vector<std::string> process_gcode_template(const std::vector<std::string>& gcode_template,
                                                   const std::unordered_map<std::string, std::string>& parameters);
    
    /**
     * @brief Extract parameters from G-code template
     * @param gcode_template Template G-code
     * @return Vector of parameter names found
     */
    std::vector<std::string> extract_template_parameters(const std::vector<std::string>& gcode_template);
    
    // Import/Export
    
    /**
     * @brief Export preset to file
     * @param preset_id Preset to export
     * @param filename Output filename
     * @param format Export format ("json", "gcode", "ini")
     * @return true if exported successfully
     */
    bool export_preset(const std::string& preset_id,
                      const std::string& filename,
                      const std::string& format = "json");
    
    /**
     * @brief Import preset from file
     * @param filename Input filename
     * @return Imported preset ID (empty if failed)
     */
    std::string import_preset(const std::string& filename);
    
    /**
     * @brief Export machine configuration
     * @param machine_id Machine to export
     * @param filename Output filename
     * @return true if exported successfully
     */
    bool export_machine_configuration(const std::string& machine_id,
                                     const std::string& filename);
    
    /**
     * @brief Import machine configuration
     * @param filename Input filename
     * @return Imported machine ID (empty if failed)
     */
    std::string import_machine_configuration(const std::string& filename);
    
    // Integration with Macro System
    
    /**
     * @brief Convert machine preset to macro sequence
     * @param preset_id Preset to convert
     * @return Macro sequence ID
     */
    std::string convert_preset_to_macro(const std::string& preset_id);
    
    /**
     * @brief Synchronize with macro system
     * @param macro_system Reference to macro system
     */
    void synchronize_with_macro_system(gcode::GCodeMacroSystem& macro_system);
    
    // Event Callbacks
    
    using PresetAppliedCallback = std::function<void(const std::string& preset_id, const std::string& machine_id)>;
    using MachineConfigChangedCallback = std::function<void(const std::string& machine_id)>;
    
    void set_preset_applied_callback(PresetAppliedCallback callback);
    void set_machine_config_changed_callback(MachineConfigChangedCallback callback);
    
private:
    std::unordered_map<std::string, MachinePreset> presets_;
    std::unordered_map<std::string, MachineConfiguration> machine_configurations_;
    std::unordered_map<std::string, std::vector<std::string>> preset_templates_;
    
    // Callbacks
    PresetAppliedCallback preset_applied_callback_;
    MachineConfigChangedCallback machine_config_changed_callback_;
    
    // Internal methods
    std::string generate_preset_id(const std::string& name, PresetType type);
    std::string generate_machine_id(const std::string& name, const std::string& manufacturer);
    bool validate_preset(const MachinePreset& preset);
    bool validate_machine_config(const MachineConfiguration& config);
    void create_builtin_preset(const std::string& name, PresetType type, 
                              const std::vector<std::string>& gcode,
                              const std::vector<std::string>& compatible_printers);
    std::string substitute_parameters(const std::string& gcode_line,
                                    const std::unordered_map<std::string, std::string>& parameters);
    
    // Built-in preset creators
    void create_prusa_presets();
    void create_ender_presets();
    void create_bambu_presets(); 
    void create_ultimaker_presets();
    void create_generic_presets();
};

/**
 * @brief Machine preset templates for quick creation
 */
class MachinePresetTemplates {
public:
    /**
     * @brief Get basic start sequence template
     * @return Template G-code with parameters
     */
    static std::vector<std::string> get_basic_start_template();
    
    /**
     * @brief Get basic end sequence template
     * @return Template G-code with parameters
     */
    static std::vector<std::string> get_basic_end_template();
    
    /**
     * @brief Get multi-extruder tool change template
     * @return Template G-code with parameters
     */
    static std::vector<std::string> get_tool_change_template();
    
    /**
     * @brief Get filament change template
     * @return Template G-code with parameters
     */
    static std::vector<std::string> get_filament_change_template();
    
    /**
     * @brief Get bed leveling template
     * @return Template G-code with parameters
     */
    static std::vector<std::string> get_bed_leveling_template();
    
    /**
     * @brief Get pause/resume templates
     * @return Pair of pause and resume templates
     */
    static std::pair<std::vector<std::string>, std::vector<std::string>> get_pause_resume_templates();
    
    /**
     * @brief Get emergency stop template
     * @return Template G-code for emergency procedures
     */
    static std::vector<std::string> get_emergency_stop_template();
};

} // namespace presets
} // namespace mako