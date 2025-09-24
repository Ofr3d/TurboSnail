/**
 * @file orcaslicer_preset_database.hpp
 * @brief OrcaSlicer-compatible preset database for TurboSnail
 *
 * Implements OrcaSlicer-style presets with JSON compatibility
 * and comprehensive parameter coverage for quality, materials, and printers.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <memory>
#include <filesystem>
#include "../gcode/print_config.hpp"

namespace turbo_snail {
namespace config {
namespace presets {

/**
 * @brief Preset value types matching OrcaSlicer format
 */
using PresetValue = std::variant<bool, int, double, std::string>;

/**
 * @brief Individual preset parameter definition
 */
struct PresetParameter {
    std::string key;
    PresetValue value;
    std::string description;
    std::string category;  // "quality", "material", "printer"
};

/**
 * @brief Quality preset (Fine, Standard, Draft, etc.)
 */
struct QualityPreset {
    std::string id;
    std::string name;
    std::string description;
    std::map<std::string, PresetValue> parameters;
    std::string category;  // "fine", "standard", "draft"

    // OrcaSlicer compatibility
    std::string orcaslicer_equivalent;
};

/**
 * @brief Material preset (PLA, ABS, PETG, etc.)
 */
struct MaterialPreset {
    std::string id;
    std::string name;
    std::string description;
    std::string material_type;  // "PLA", "ABS", "PETG", "TPU", etc.
    std::string vendor;         // "Generic", "Bambu Lab", "Prusa", etc.
    std::string color;           // "Generic", "White", "Black", etc.

    // Temperature and printing parameters
    std::map<std::string, PresetValue> parameters;

    // Compatibility flags
    bool requires_heated_bed = false;
    bool requires_enclosure = false;
    bool is_flexible = false;

    // OrcaSlicer compatibility
    std::string orcaslicer_equivalent;
};

/**
 * @brief Printer preset (specific printer configurations)
 */
struct PrinterPreset {
    std::string id;
    std::string name;
    std::string description;
    std::string vendor;         // "Bambu Lab", "Prusa", "Creality", etc.
    std::string model;          // "A1", "X1C", "MK4", "Ender 3", etc.

    // Physical specifications
    double bed_size_x = 220.0;
    double bed_size_y = 220.0;
    double bed_size_z = 250.0;
    double nozzle_diameter = 0.4;
    int extruder_count = 1;

    // Printer capabilities
    bool has_heated_bed = true;
    bool supports_high_temp = false;
    bool supports_enclosure = false;
    bool has_direct_drive = false;
    bool supports_multi_material = false;

    // Printer-specific parameters
    std::map<std::string, PresetValue> parameters;

    // OrcaSlicer compatibility
    std::string orcaslicer_equivalent;
};

/**
 * @brief OrcaSlicer preset database
 */
class OrcaSlicerPresetDatabase {
public:
    static OrcaSlicerPresetDatabase& instance();

    // Quality presets
    const std::vector<QualityPreset>& get_quality_presets() const;
    const QualityPreset* get_quality_preset(const std::string& id) const;

    // Material presets
    const std::vector<MaterialPreset>& get_material_presets() const;
    const MaterialPreset* get_material_preset(const std::string& id) const;
    std::vector<MaterialPreset> get_materials_by_type(const std::string& material_type) const;

    // Printer presets
    const std::vector<PrinterPreset>& get_printer_presets() const;
    const PrinterPreset* get_printer_preset(const std::string& id) const;
    std::vector<PrinterPreset> get_printers_by_vendor(const std::string& vendor) const;

    // Import/Export
    bool import_orcaslicer_presets(const std::filesystem::path& orcaslicer_dir);
    bool export_presets(const std::filesystem::path& output_dir) const;

    // Preset combinations
    struct PresetCombination {
        std::string quality_id;
        std::string material_id;
        std::string printer_id;
        std::map<std::string, PresetValue> merged_parameters;
    };

    PresetCombination combine_presets(const std::string& quality_id,
                                     const std::string& material_id,
                                     const std::string& printer_id) const;

    // Validation
    bool validate_preset_combination(const PresetCombination& combo) const;
    std::vector<std::string> get_validation_errors(const PresetCombination& combo) const;

    // Custom preset management
    bool add_quality_preset(const QualityPreset& preset);
    bool add_material_preset(const MaterialPreset& preset);
    bool add_printer_preset(const PrinterPreset& preset);

    bool remove_quality_preset(const std::string& id);
    bool remove_material_preset(const std::string& id);
    bool remove_printer_preset(const std::string& id);

    bool update_quality_preset(const std::string& id, const QualityPreset& updated_preset);
    bool update_material_preset(const std::string& id, const MaterialPreset& updated_preset);
    bool update_printer_preset(const std::string& id, const PrinterPreset& updated_preset);

    // Duplicate presets
    QualityPreset duplicate_quality_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name);
    MaterialPreset duplicate_material_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name);
    PrinterPreset duplicate_printer_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name);

private:
    OrcaSlicerPresetDatabase();
    void initialize_builtin_presets();

    std::vector<QualityPreset> quality_presets_;
    std::vector<MaterialPreset> material_presets_;
    std::vector<PrinterPreset> printer_presets_;

    std::map<std::string, QualityPreset*> quality_preset_map_;
    std::map<std::string, MaterialPreset*> material_preset_map_;
    std::map<std::string, PrinterPreset*> printer_preset_map_;
};

/**
 * @brief Preset integration with existing PrintConfig
 */
class PresetIntegration {
public:
    // Apply quality preset to PrintConfig
    static void apply_quality_preset(const QualityPreset& preset,
                                   turbo_snail::config::PrintConfig& config);

    // Apply material preset to PrintConfig
    static void apply_material_preset(const MaterialPreset& preset,
                                    turbo_snail::config::PrintConfig& config);

    // Apply printer preset to PrintConfig
    static void apply_printer_preset(const PrinterPreset& preset,
                                   turbo_snail::config::PrintConfig& config);

    // Extract preset from current PrintConfig
    static QualityPreset extract_quality_preset(const turbo_snail::config::PrintConfig& config);
    static MaterialPreset extract_material_preset(const turbo_snail::config::PrintConfig& config);
    static PrinterPreset extract_printer_preset(const turbo_snail::config::PrintConfig& config);
};

/**
 * @brief Utility functions for preset conversion
 */
namespace preset_utils {
    // OrcaSlicer JSON conversion
    std::string preset_to_json(const QualityPreset& preset);
    std::string preset_to_json(const MaterialPreset& preset);
    std::string preset_to_json(const PrinterPreset& preset);

    bool json_to_quality_preset(const std::string& json, QualityPreset& preset);
    bool json_to_material_preset(const std::string& json, MaterialPreset& preset);
    bool json_to_printer_preset(const std::string& json, PrinterPreset& preset);

    // Value conversion
    PresetValue config_to_preset_value(const std::string& key, const turbo_snail::config::PrintConfig& config);
    void preset_value_to_config(const PresetValue& value, const std::string& key,
                               turbo_snail::config::PrintConfig& config);

    // Validation helpers
    bool is_compatible_with_printer(const MaterialPreset& material, const PrinterPreset& printer);
    bool is_compatible_with_quality(const QualityPreset& quality, const PrinterPreset& printer);
}

} // namespace presets
} // namespace config
} // namespace turbo_snail