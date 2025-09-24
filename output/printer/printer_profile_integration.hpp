/**
 * @file printer_profile_integration.hpp
 * @brief Printer Profile Integration for TurboSnail
 *
 * Integrates printer-specific profiles with G-code generation, including
 * start/end G-code, tool change scripts, and printer-specific optimizations.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace output {

/**
 * @brief Printer profile types
 */
enum class PrinterProfileType {
    GENERIC_MARLIN,      // Generic Marlin-based printer
    BAMBU_LAB,          // Bambu Lab printers (A1, X1, P1)
    PRUSA,              // Prusa printers (MK4, Mini, XL)
    ULTIMAKER,          // Ultimaker printers
    CREALITY,           // Creality printers (Ender, CR series)
    ANYCUBIC,           // Anycubic printers
    KLIPPER,            // Klipper-based printers
    OCTOPRINT,          // OctoPrint-connected printers
    CUSTOM              // Custom printer profile
};

/**
 * @brief G-code section types
 */
enum class GCodeSection {
    START_GCODE,         // Start G-code (before printing)
    END_GCODE,           // End G-code (after printing)
    LAYER_CHANGE,        // Layer change G-code
    TOOL_CHANGE,         // Tool change G-code
    PAUSE_GCODE,         // Pause G-code
    RESUME_GCODE,        // Resume G-code
    CANCEL_GCODE,        // Cancel G-code
    BEFORE_TOOLCHANGE,   // Before tool change
    AFTER_TOOLCHANGE,    // After tool change
    CUSTOM_MACRO         // Custom macro section
};

/**
 * @brief Printer capabilities
 */
struct PrinterCapabilities {
    bool has_bed_leveling = false;
    bool has_auto_bed_leveling = false;
    bool has_linear_advance = false;
    bool has_pressure_advance = false;
    bool has_input_shaping = false;
    bool has_arc_support = true;
    bool has_firmware_retraction = false;
    bool has_variable_fan_speed = true;
    bool has_duet_retraction = false;
    bool supports_g2_g3 = true;
    bool supports_m220_m221 = true;
    bool supports_m900 = false;
    bool supports_m163_m164 = false;  // MMU2 support
    bool supports_g29 = true;
    bool supports_g80 = true;
    bool supports_custom_macros = true;
    bool supports_conditional_gcode = false;
    bool supports_variables = false;

    PrinterCapabilities() = default;
};

/**
 * @brief Printer physical specifications
 */
struct PrinterSpecs {
    // Build volume
    double build_volume_x = 220.0;
    double build_volume_y = 220.0;
    double build_volume_z = 250.0;

    // Nozzle specifications
    std::vector<double> nozzle_diameters = {0.4};  // Available nozzle diameters
    double max_nozzle_temp = 250.0;
    double min_nozzle_temp = 180.0;

    // Bed specifications
    double max_bed_temp = 100.0;
    double min_bed_temp = 0.0;
    std::string bed_type = "buildtak";  // buildtak, glass, pei, etc.

    // Motion specifications
    double max_feed_rate = 150.0;       // mm/s
    double max_acceleration = 1000.0;   // mm/s²
    double max_jerk = 10.0;             // mm/s
    double max_jerk_z = 0.4;            // mm/s
    double max_jerk_e = 2.5;            // mm/s

    // Extruder specifications
    double max_extrusion_rate = 25.0;   // mm³/s
    double retraction_distance = 1.0;   // mm
    double retraction_speed = 35.0;     // mm/s
    double deretraction_speed = 25.0;   // mm/s
    double retract_length_wipe = 0.0;   // mm

    // Hotend specifications
    double filament_diameter = 1.75;    // mm
    int extruder_count = 1;
    bool direct_drive = true;
    double bowden_length = 0.0;         // mm (0 for direct drive)

    PrinterSpecs() = default;
};

/**
 * @brief G-code script with metadata
 */
struct GCodeScript {
    std::string script;                  // G-code script content
    std::string description;             // Script description
    std::vector<std::string> tags;      // Script tags
    bool enabled = true;                 // Whether script is enabled
    int priority = 0;                    // Execution priority
    std::unordered_map<std::string, std::string> parameters; // Script parameters

    GCodeScript() = default;
    GCodeScript(const std::string& s, const std::string& desc = "")
        : script(s), description(desc), enabled(true), priority(0) {}
};

/**
 * @brief Tool change script
 */
struct ToolChangeScript {
    int from_tool = -1;
    int to_tool = -1;
    std::string script;
    double purge_amount = 0.0;
    double temperature = 0.0;
    int cooling_time = 0;
    bool requires_wipe = false;
    bool requires_prime = false;

    ToolChangeScript() = default;
    ToolChangeScript(int from, int to, const std::string& s)
        : from_tool(from), to_tool(to), script(s) {}
};

/**
 * @brief Printer profile
 */
struct PrinterProfile {
    std::string name;                    // Profile name
    std::string manufacturer;            // Manufacturer
    std::string model;                   // Model name
    PrinterProfileType type = PrinterProfileType::GENERIC_MARLIN;
    std::string version = "1.0";         // Profile version

    PrinterCapabilities capabilities;
    PrinterSpecs specs;

    // G-code scripts
    std::unordered_map<GCodeSection, GCodeScript> gcode_scripts;
    std::vector<ToolChangeScript> tool_change_scripts;

    // Material profiles
    std::vector<std::string> material_profiles;
    std::string default_material;

    // Quality presets
    std::vector<std::string> quality_presets;
    std::string default_quality;

    // Multi-material support
    bool supports_multi_material = false;
    std::string mmu_type;                // MMU type
    int mmu_tool_count = 1;
    std::string mmu_gcode;               // MMU-specific G-code

    // Calibration support
    bool supports_flow_calibration = true;
    bool supports_temp_calibration = true;
    bool supports_retraction_calibration = true;
    bool supports_pressure_calibration = false;
    bool supports_linear_calibration = false;

    // Network capabilities
    bool supports_network_upload = false;
    std::string upload_protocol;        // HTTP, FTP, etc.
    std::string upload_endpoint;        // Upload endpoint
    std::string api_key;                 // API key for network operations

    // Metadata
    std::string author;
    std::string description;
    std::string documentation_url;
    std::vector<std::string> compatible_versions;
    std::string created_date;
    std::string last_modified;

    PrinterProfile() = default;
};

/**
 * @brief Profile integration result
 */
struct ProfileIntegrationResult {
    bool success = false;
    std::string integrated_gcode;
    std::string error_message;
    std::vector<std::string> warnings;
    std::vector<std::string> applied_scripts;

    size_t lines_added = 0;
    size_t lines_modified = 0;
    size_t custom_commands_inserted = 0;

    ProfileIntegrationResult() = default;
};

/**
 * @brief Script context for variable substitution
 */
struct ScriptContext {
    double current_x = 0.0;
    double current_y = 0.0;
    double current_z = 0.0;
    double current_e = 0.0;
    double current_feed_rate = 0.0;

    int current_layer = 0;
    int total_layers = 0;
    double layer_height = 0.2;

    int current_tool = 0;
    int tool_count = 1;

    double nozzle_temp = 200.0;
    double bed_temp = 60.0;
    double chamber_temp = 25.0;

    double filament_diameter = 1.75;
    double nozzle_diameter = 0.4;

    double print_time_elapsed = 0.0;
    double print_time_remaining = 0.0;
    double print_progress = 0.0;

    std::string filename;
    std::string job_id;

    std::unordered_map<std::string, double> variables;
    std::unordered_map<std::string, std::string> strings;

    ScriptContext() = default;
};

/**
 * @brief Printer Profile Integration System
 *
 * Integrates printer-specific profiles with G-code generation,
 * handling start/end G-code, tool changes, and printer-specific optimizations.
 */
class PrinterProfileIntegration {
public:
    /**
     * @brief Constructor
     */
    PrinterProfileIntegration();

    /**
     * @brief Destructor
     */
    ~PrinterProfileIntegration();

    // Profile management
    bool load_profile(const std::string& profile_path);
    bool save_profile(const std::string& profile_path) const;
    bool create_default_profile(PrinterProfileType type);
    void set_profile(const PrinterProfile& profile);
    const PrinterProfile& get_profile() const;

    // G-code integration
    ProfileIntegrationResult integrate_gcode(const std::string& gcode, const ScriptContext& context = ScriptContext());
    ProfileIntegrationResult integrate_section(const std::string& gcode, GCodeSection section, const ScriptContext& context = ScriptContext());

    // Script management
    bool add_gcode_script(GCodeSection section, const GCodeScript& script);
    bool remove_gcode_script(GCodeSection section);
    bool modify_gcode_script(GCodeSection section, const GCodeScript& script);
    GCodeScript get_gcode_script(GCodeSection section) const;
    std::vector<GCodeSection> get_available_script_sections() const;

    // Tool change scripts
    bool add_tool_change_script(const ToolChangeScript& script);
    bool remove_tool_change_script(int from_tool, int to_tool);
    bool modify_tool_change_script(const ToolChangeScript& script);
    ToolChangeScript get_tool_change_script(int from_tool, int to_tool) const;
    std::vector<ToolChangeScript> get_tool_change_scripts() const;

    // Variable substitution
    std::string substitute_variables(const std::string& script, const ScriptContext& context) const;
    std::string evaluate_expressions(const std::string& script, const ScriptContext& context) const;

    // Profile validation
    bool validate_profile(const PrinterProfile& profile, std::string& error_message) const;
    std::vector<std::string> get_profile_warnings(const PrinterProfile& profile) const;
    bool is_profile_compatible(const PrinterProfile& profile, const std::string& gcode) const;

    // Profile customization
    bool customize_for_gcode_flavor(const std::string& gcode_flavor);
    bool optimize_for_speed(const std::string& gcode);
    bool optimize_for_quality(const std::string& gcode);
    bool apply_material_specific_settings(const std::string& material);

    // Template system
    std::string create_profile_template(PrinterProfileType type) const;
    bool fill_template_values(const std::string& template_path, const std::unordered_map<std::string, std::string>& values);

    // Multi-material support
    bool enable_multi_material_support(int tool_count);
    bool generate_multi_material_gcode(const std::string& gcode, int tool_count);
    std::string generate_tool_change_gcode(int from_tool, int to_tool, const ScriptContext& context) const;

    // Calibration support
    std::string generate_flow_calibration_gcode(const ScriptContext& context) const;
    std::string generate_temp_calibration_gcode(const ScriptContext& context) patterns;
    std::string generate_retraction_calibration_gcode(const ScriptContext& context) const;
    std::string generate_pressure_calibration_gcode(const ScriptContext& context) const;

    // Network operations
    bool prepare_for_network_upload(const std::string& gcode, std::string& upload_data) const;
    bool validate_network_capabilities(const PrinterProfile& profile) const;

    // Profile comparison
    bool are_profiles_compatible(const PrinterProfile& profile1, const PrinterProfile& profile2) const;
    std::vector<std::string> compare_profiles(const PrinterProfile& profile1, const PrinterProfile& profile2) const;
    PrinterProfile merge_profiles(const PrinterProfile& profile1, const PrinterProfile& profile2) const;

    // Built-in profiles
    std::vector<PrinterProfile> get_builtin_profiles() const;
    PrinterProfile get_builtin_profile(PrinterProfileType type) const;
    bool is_builtin_profile(const std::string& profile_name) const;

private:
    // Script processing
    std::string process_start_gcode(const std::string& gcode, const ScriptContext& context) const;
    std::string process_end_gcode(const std::string& gcode, const ScriptContext& context) const;
    std::string process_layer_change_gcode(const std::string& gcode, const ScriptContext& context) const;
    std::string process_tool_change_gcode(const std::string& gcode, const ScriptContext& context) const;
    std::string process_pause_gcode(const std::string& gcode, const ScriptContext& context) const;
    std::string process_resume_gcode(const std::string& gcode, const ScriptContext& context) const;

    // Variable substitution engine
    std::string substitute_standard_variables(const std::string& script, const ScriptContext& context) const;
    std::string substitute_custom_variables(const std::string& script, const ScriptContext& context) const;
    std::string substitute_mathematical_expressions(const std::string& script, const ScriptContext& context) const;
    std::string substitute_conditional_expressions(const std::string& script, const ScriptContext& context) const;

    // G-code optimization
    std::string optimize_for_printer_capabilities(const std::string& gcode) const;
    std::string adapt_gcode_to_limits(const std::string& gcode) const;
    std::string add_printer_specific_commands(const std::string& gcode) const;

    // Script validation
    bool validate_gcode_script(const GCodeScript& script, std::string& error_message) const;
    bool validate_tool_change_script(const ToolChangeScript& script, std::string& error_message) const;
    bool check_script_compatibility(const std::string& script, const PrinterProfile& profile) const;

    // Built-in profile generation
    PrinterProfile create_marlin_profile() const;
    PrinterProfile create_bambu_profile() const;
    PrinterProfile create_prusa_profile() const;
    PrinterProfile create_ultimaker_profile() const;
    PrinterProfile create_creality_profile() const;
    PrinterProfile create_anycubic_profile() const;
    PrinterProfile create_klipper_profile() const;
    PrinterProfile create_octoprint_profile() const;

    // Calibration pattern generation
    std::string generate_flow_calibration_pattern(const ScriptContext& context) const;
    std::string generate_temp_tower_pattern(const ScriptContext& context) const;
    std::string generate_retraction_tower_pattern(const ScriptContext& context) const;
    std::string generate_pressure_advance_pattern(const ScriptContext& context) const;

    // Utility functions
    std::string format_gcode_value(double value, int precision = 3) const;
    std::string sanitize_gcode_command(const std::string& command) const;
    bool is_safe_gcode_command(const std::string& command) const;
    std::string generate_unique_id() const;

    // Configuration management
    bool load_profile_from_json(const std::string& json_data);
    std::string save_profile_to_json() const;
    bool validate_json_profile(const std::string& json_data, std::string& error_message) const;

    // Thread safety
    mutable std::mutex profile_mutex_;

    // Current profile
    PrinterProfile current_profile_;

    // Built-in profiles cache
    std::unordered_map<PrinterProfileType, PrinterProfile> builtin_profiles_;

    // Script execution context
    mutable ScriptContext execution_context_;

    // Performance tracking
    struct PerformanceMetrics {
        size_t profiles_loaded = 0;
        size_t scripts_executed = 0;
        double average_processing_time = 0.0;
        size_t variables_substituted = 0;
        size_t optimizations_applied = 0;
    };

    PerformanceMetrics metrics_;

    // Script templates
    std::unordered_map<GCodeSection, std::string> script_templates_;
};

/**
 * @brief Factory functions for common profiles
 */
PrinterProfile create_bambu_a1_profile();
PrinterProfile create_bambu_x1c_profile();
PrinterProfile create_prusa_mk4_profile();
PrinterProfile create_prusa_mini_profile();
PrinterProfile create_prusa_xl_profile();
PrinterProfile create_ultimaker_s3_profile();
PrinterProfile create_creality_ender3_profile();
PrinterProfile create_anycubic_kobra_profile();
PrinterProfile create_generic_marlin_profile();

/**
 * @brief Utility functions
 */
std::string printer_type_to_string(PrinterProfileType type);
PrinterProfileType string_to_printer_type(const std::string& type_str);
std::string gcode_section_to_string(GCodeSection section);
GCodeSection string_to_gcode_section(const std::string& section_str);
bool is_builtin_printer_type(PrinterProfileType type);

/**
 * @brief Validation functions
 */
bool validate_printer_specs(const PrinterSpecs& specs, std::string& error_message);
bool validate_printer_capabilities(const PrinterCapabilities& capabilities, std::string& error_message);
bool validate_gcode_script_content(const std::string& script, std::string& error_message);

/**
 * @brief Analysis functions
 */
std::vector<std::string> analyze_profile_compatibility(const PrinterProfile& profile, const std::string& gcode);
std::vector<std::string> suggest_profile_improvements(const PrinterProfile& profile);
double estimate_profile_efficiency(const PrinterProfile& profile, const std::string& gcode);

} // namespace output
} // namespace turbo_snail