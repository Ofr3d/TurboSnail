/**
 * @file orcaslicer_preset_database.cpp
 * @brief Implementation of OrcaSlicer-compatible preset database
 */

#include "orcaslicer_preset_database.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace turbo_snail {
namespace config {
namespace presets {

// Singleton instance
OrcaSlicerPresetDatabase& OrcaSlicerPresetDatabase::instance() {
    static OrcaSlicerPresetDatabase instance;
    return instance;
}

OrcaSlicerPresetDatabase::OrcaSlicerPresetDatabase() {
    initialize_builtin_presets();
}

void OrcaSlicerPresetDatabase::initialize_builtin_presets() {
    // Quality Presets
    quality_presets_ = {
        {
            "fine", "Fine", "High-quality prints with 0.1mm layers",
            {
                {"layer_height", 0.1},
                {"first_layer_height", 0.1},
                {"perimeters", 4.0},
                {"top_solid_layers", 5.0},
                {"bottom_solid_layers", 5.0},
                {"infill_density", 0.15},
                {"print_speed", 30.0},
                {"travel_speed", 120.0},
                {"first_layer_speed", 15.0},
                {"outer_wall_speed", 25.0},
                {"inner_wall_speed", 40.0},
                {"support_density", 0.15},
                {"support_speed", 30.0}
            },
            "fine",
            "0.10mm Fine @BBL X1C"
        },
        {
            "standard", "Standard", "Standard quality with 0.2mm layers",
            {
                {"layer_height", 0.2},
                {"first_layer_height", 0.2},
                {"perimeters", 3.0},
                {"top_solid_layers", 4.0},
                {"bottom_solid_layers", 4.0},
                {"infill_density", 0.2},
                {"print_speed", 50.0},
                {"travel_speed", 150.0},
                {"first_layer_speed", 25.0},
                {"outer_wall_speed", 40.0},
                {"inner_wall_speed", 60.0},
                {"support_density", 0.2},
                {"support_speed", 50.0}
            },
            "standard",
            "0.20mm Standard @BBL X1C"
        },
        {
            "draft", "Draft", "Fast draft quality with 0.3mm layers",
            {
                {"layer_height", 0.3},
                {"first_layer_height", 0.3},
                {"perimeters", 2.0},
                {"top_solid_layers", 3.0},
                {"bottom_solid_layers", 3.0},
                {"infill_density", 0.15},
                {"print_speed", 80.0},
                {"travel_speed", 200.0},
                {"first_layer_speed", 40.0},
                {"outer_wall_speed", 60.0},
                {"inner_wall_speed", 80.0},
                {"support_density", 0.15},
                {"support_speed", 60.0}
            },
            "draft",
            "0.30mm Draft @BBL X1C"
        }
    };

    // Material Presets
    material_presets_ = {
        {
            "pla_generic", "PLA Generic", "Generic PLA filament",
            "PLA", "Generic", "Generic",
            {
                {"nozzle_temperature", 200.0},
                {"bed_temperature", 60.0},
                {"fan_speed", 100.0},
                {"cooling", true},
                {"retraction_length", 0.8},
                {"retraction_speed", 40.0},
                {"extrusion_multiplier", 1.0},
                {"filament_diameter", 1.75},
                {"max_volumetric_speed", 15.0}
            },
            false, false, false,
            "Generic PLA"
        },
        {
            "abs_generic", "ABS Generic", "Generic ABS filament",
            "ABS", "Generic", "Generic",
            {
                {"nozzle_temperature", 240.0},
                {"bed_temperature", 110.0},
                {"fan_speed", 0.0},
                {"cooling", false},
                {"retraction_length", 1.0},
                {"retraction_speed", 35.0},
                {"extrusion_multiplier", 1.0},
                {"filament_diameter", 1.75},
                {"max_volumetric_speed", 15.0}
            },
            true, true, false,
            "Generic ABS"
        },
        {
            "petg_generic", "PETG Generic", "Generic PETG filament",
            "PETG", "Generic", "Generic",
            {
                {"nozzle_temperature", 230.0},
                {"bed_temperature", 80.0},
                {"fan_speed", 40.0},
                {"cooling", true},
                {"retraction_length", 1.0},
                {"retraction_speed", 35.0},
                {"extrusion_multiplier", 1.0},
                {"filament_diameter", 1.75},
                {"max_volumetric_speed", 12.0}
            },
            true, false, false,
            "Generic PETG"
        },
        {
            "tpu_generic", "TPU Flexible", "Generic TPU flexible filament",
            "TPU", "Generic", "Generic",
            {
                {"nozzle_temperature", 220.0},
                {"bed_temperature", 50.0},
                {"fan_speed", 80.0},
                {"cooling", true},
                {"retraction_length", 0.5},
                {"retraction_speed", 20.0},
                {"extrusion_multiplier", 1.0},
                {"filament_diameter", 1.75},
                {"max_volumetric_speed", 5.0}
            },
            false, false, true,
            "Generic TPU"
        },
        {
            "pla_bambu", "PLA Bambu Basic", "Bambu Lab PLA Basic filament",
            "PLA", "Bambu Lab", "White",
            {
                {"nozzle_temperature", 220.0},
                {"bed_temperature", 65.0},
                {"fan_speed", 100.0},
                {"cooling", true},
                {"retraction_length", 0.8},
                {"retraction_speed", 40.0},
                {"extrusion_multiplier", 1.0},
                {"filament_diameter", 1.75},
                {"max_volumetric_speed", 15.0}
            },
            false, false, false,
            "Bambu PLA Basic"
        }
    };

    // Printer Presets
    printer_presets_ = {
        {
            "bambu_a1", "Bambu Lab A1", "Bambu Lab A1 3D printer",
            "Bambu Lab", "A1",
            256.0, 256.0, 256.0, 0.4, 1,
            true, false, false, true, false,
            {
                {"max_print_height", 256.0},
                {"max_bed_temp", 100.0},
                {"max_nozzle_temp", 300.0},
                {"has_flow_calibration", true},
                {"has_vibration_calibration", true},
                {"supports_pressure_advance", true}
            },
            "Bambu Lab A1 0.4 nozzle"
        },
        {
            "bambu_x1c", "Bambu Lab X1C", "Bambu Lab X1 Carbon 3D printer",
            "Bambu Lab", "X1C",
            256.0, 256.0, 256.0, 0.4, 1,
            true, true, true, true, false,
            {
                {"max_print_height", 256.0},
                {"max_bed_temp", 120.0},
                {"max_nozzle_temp", 300.0},
                {"has_flow_calibration", true},
                {"has_vibration_calibration", true},
                {"has_lidar_scanner", true},
                {"supports_pressure_advance", true}
            },
            "Bambu Lab X1C 0.4 nozzle"
        },
        {
            "prusa_mk4", "Prusa i3 MK4", "Prusa i3 MK4 3D printer",
            "Prusa", "MK4",
            250.0, 210.0, 220.0, 0.4, 1,
            true, false, false, true, false,
            {
                {"max_print_height", 220.0},
                {"max_bed_temp", 100.0},
                {"max_nozzle_temp", 285.0},
                {"has_flow_calibration", true},
                {"supports_pressure_advance", true}
            },
            "Prusa i3 MK4 0.4 nozzle"
        },
        {
            "creality_ender3", "Creality Ender 3", "Creality Ender 3 3D printer",
            "Creality", "Ender 3",
            220.0, 220.0, 250.0, 0.4, 1,
            true, false, false, false, false,
            {
                {"max_print_height", 250.0},
                {"max_bed_temp", 110.0},
                {"max_nozzle_temp", 260.0}
            },
            "Creality Ender 3 0.4 nozzle"
        },
        {
            "generic_cartesian", "Generic Cartesian", "Generic Cartesian 3D printer",
            "Generic", "Cartesian",
            200.0, 200.0, 200.0, 0.4, 1,
            true, false, false, false, false,
            {
                {"max_print_height", 200.0},
                {"max_bed_temp", 100.0},
                {"max_nozzle_temp", 260.0}
            },
            "Generic Cartesian 0.4 nozzle"
        }
    };

    // Build preset maps
    for (auto& preset : quality_presets_) {
        quality_preset_map_[preset.id] = &preset;
    }

    for (auto& preset : material_presets_) {
        material_preset_map_[preset.id] = &preset;
    }

    for (auto& preset : printer_presets_) {
        printer_preset_map_[preset.id] = &preset;
    }

    utils::Logger::instance().info("OrcaSlicer preset database initialized with " +
                                   std::to_string(quality_presets_.size()) + " quality, " +
                                   std::to_string(material_presets_.size()) + " material, and " +
                                   std::to_string(printer_presets_.size()) + " printer presets");
}

// Quality preset accessors
const std::vector<QualityPreset>& OrcaSlicerPresetDatabase::get_quality_presets() const {
    return quality_presets_;
}

const QualityPreset* OrcaSlicerPresetDatabase::get_quality_preset(const std::string& id) const {
    auto it = quality_preset_map_.find(id);
    return it != quality_preset_map_.end() ? it->second : nullptr;
}

// Material preset accessors
const std::vector<MaterialPreset>& OrcaSlicerPresetDatabase::get_material_presets() const {
    return material_presets_;
}

const MaterialPreset* OrcaSlicerPresetDatabase::get_material_preset(const std::string& id) const {
    auto it = material_preset_map_.find(id);
    return it != material_preset_map_.end() ? it->second : nullptr;
}

std::vector<MaterialPreset> OrcaSlicerPresetDatabase::get_materials_by_type(const std::string& material_type) const {
    std::vector<MaterialPreset> result;
    for (const auto& preset : material_presets_) {
        if (preset.material_type == material_type) {
            result.push_back(preset);
        }
    }
    return result;
}

// Printer preset accessors
const std::vector<PrinterPreset>& OrcaSlicerPresetDatabase::get_printer_presets() const {
    return printer_presets_;
}

const PrinterPreset* OrcaSlicerPresetDatabase::get_printer_preset(const std::string& id) const {
    auto it = printer_preset_map_.find(id);
    return it != printer_preset_map_.end() ? it->second : nullptr;
}

std::vector<PrinterPreset> OrcaSlicerPresetDatabase::get_printers_by_vendor(const std::string& vendor) const {
    std::vector<PrinterPreset> result;
    for (const auto& preset : printer_presets_) {
        if (preset.vendor == vendor) {
            result.push_back(preset);
        }
    }
    return result;
}

// Preset combination
OrcaSlicerPresetDatabase::PresetCombination OrcaSlicerPresetDatabase::combine_presets(
    const std::string& quality_id,
    const std::string& material_id,
    const std::string& printer_id) const {

    PresetCombination combo;
    combo.quality_id = quality_id;
    combo.material_id = material_id;
    combo.printer_id = printer_id;

    // Apply quality preset parameters
    const QualityPreset* quality = get_quality_preset(quality_id);
    if (quality) {
        for (const auto& [key, value] : quality->parameters) {
            combo.merged_parameters[key] = value;
        }
    }

    // Apply material preset parameters (with priority)
    const MaterialPreset* material = get_material_preset(material_id);
    if (material) {
        for (const auto& [key, value] : material->parameters) {
            combo.merged_parameters[key] = value;
        }
    }

    // Apply printer preset parameters (with priority)
    const PrinterPreset* printer = get_printer_preset(printer_id);
    if (printer) {
        for (const auto& [key, value] : printer->parameters) {
            combo.merged_parameters[key] = value;
        }
    }

    return combo;
}

bool OrcaSlicerPresetDatabase::validate_preset_combination(const PresetCombination& combo) const {
    return get_validation_errors(combo).empty();
}

std::vector<std::string> OrcaSlicerPresetDatabase::get_validation_errors(const PresetCombination& combo) const {
    std::vector<std::string> errors;

    const QualityPreset* quality = get_quality_preset(combo.quality_id);
    const MaterialPreset* material = get_material_preset(combo.material_id);
    const PrinterPreset* printer = get_printer_preset(combo.printer_id);

    if (!quality) {
        errors.push_back("Quality preset not found: " + combo.quality_id);
    }

    if (!material) {
        errors.push_back("Material preset not found: " + combo.material_id);
    }

    if (!printer) {
        errors.push_back("Printer preset not found: " + combo.printer_id);
    }

    if (quality && material && printer) {
        // Check temperature compatibility
        auto nozzle_temp = std::get_if<double>(&material->parameters.at("nozzle_temperature"));
        auto max_nozzle_temp = std::get_if<double>(&printer->parameters.at("max_nozzle_temp"));

        if (nozzle_temp && max_nozzle_temp && *nozzle_temp > *max_nozzle_temp) {
            errors.push_back("Material nozzle temperature exceeds printer maximum");
        }

        auto bed_temp = std::get_if<double>(&material->parameters.at("bed_temperature"));
        auto max_bed_temp = std::get_if<double>(&printer->parameters.at("max_bed_temp"));

        if (bed_temp && max_bed_temp && *bed_temp > *max_bed_temp) {
            errors.push_back("Material bed temperature exceeds printer maximum");
        }

        // Check if printer supports heated bed
        if (material->requires_heated_bed && !printer->has_heated_bed) {
            errors.push_back("Material requires heated bed but printer doesn't support it");
        }

        // Check if material requires enclosure
        if (material->requires_enclosure && !printer->supports_enclosure) {
            errors.push_back("Material requires enclosure but printer doesn't support it");
        }
    }

    return errors;
}

// Custom preset management
bool OrcaSlicerPresetDatabase::add_quality_preset(const QualityPreset& preset) {
    // Check if preset ID already exists
    if (quality_preset_map_.find(preset.id) != quality_preset_map_.end()) {
        utils::Logger::instance().error("Quality preset with ID '" + preset.id + "' already exists");
        return false;
    }

    quality_presets_.push_back(preset);
    quality_preset_map_[preset.id] = &quality_presets_.back();
    utils::Logger::instance().info("Added quality preset: " + preset.name);
    return true;
}

bool OrcaSlicerPresetDatabase::add_material_preset(const MaterialPreset& preset) {
    // Check if preset ID already exists
    if (material_preset_map_.find(preset.id) != material_preset_map_.end()) {
        utils::Logger::instance().error("Material preset with ID '" + preset.id + "' already exists");
        return false;
    }

    material_presets_.push_back(preset);
    material_preset_map_[preset.id] = &material_presets_.back();
    utils::Logger::instance().info("Added material preset: " + preset.name);
    return true;
}

bool OrcaSlicerPresetDatabase::add_printer_preset(const PrinterPreset& preset) {
    // Check if preset ID already exists
    if (printer_preset_map_.find(preset.id) != printer_preset_map_.end()) {
        utils::Logger::instance().error("Printer preset with ID '" + preset.id + "' already exists");
        return false;
    }

    printer_presets_.push_back(preset);
    printer_preset_map_[preset.id] = &printer_presets_.back();
    utils::Logger::instance().info("Added printer preset: " + preset.name);
    return true;
}

bool OrcaSlicerPresetDatabase::remove_quality_preset(const std::string& id) {
    auto it = quality_preset_map_.find(id);
    if (it == quality_preset_map_.end()) {
        utils::Logger::instance().error("Quality preset with ID '" + id + "' not found");
        return false;
    }

    // Remove from vector
    quality_presets_.erase(std::remove_if(quality_presets_.begin(), quality_presets_.end(),
        [&id](const QualityPreset& p) { return p.id == id; }), quality_presets_.end());

    // Remove from map
    quality_preset_map_.erase(it);
    utils::Logger::instance().info("Removed quality preset: " + id);
    return true;
}

bool OrcaSlicerPresetDatabase::remove_material_preset(const std::string& id) {
    auto it = material_preset_map_.find(id);
    if (it == material_preset_map_.end()) {
        utils::Logger::instance().error("Material preset with ID '" + id + "' not found");
        return false;
    }

    // Remove from vector
    material_presets_.erase(std::remove_if(material_presets_.begin(), material_presets_.end(),
        [&id](const MaterialPreset& p) { return p.id == id; }), material_presets_.end());

    // Remove from map
    material_preset_map_.erase(it);
    utils::Logger::instance().info("Removed material preset: " + id);
    return true;
}

bool OrcaSlicerPresetDatabase::remove_printer_preset(const std::string& id) {
    auto it = printer_preset_map_.find(id);
    if (it == printer_preset_map_.end()) {
        utils::Logger::instance().error("Printer preset with ID '" + id + "' not found");
        return false;
    }

    // Remove from vector
    printer_presets_.erase(std::remove_if(printer_presets_.begin(), printer_presets_.end(),
        [&id](const PrinterPreset& p) { return p.id == id; }), printer_presets_.end());

    // Remove from map
    printer_preset_map_.erase(it);
    utils::Logger::instance().info("Removed printer preset: " + id);
    return true;
}

bool OrcaSlicerPresetDatabase::update_quality_preset(const std::string& id, const QualityPreset& updated_preset) {
    auto it = quality_preset_map_.find(id);
    if (it == quality_preset_map_.end()) {
        utils::Logger::instance().error("Quality preset with ID '" + id + "' not found");
        return false;
    }

    *it->second = updated_preset;
    utils::Logger::instance().info("Updated quality preset: " + updated_preset.name);
    return true;
}

bool OrcaSlicerPresetDatabase::update_material_preset(const std::string& id, const MaterialPreset& updated_preset) {
    auto it = material_preset_map_.find(id);
    if (it == material_preset_map_.end()) {
        utils::Logger::instance().error("Material preset with ID '" + id + "' not found");
        return false;
    }

    *it->second = updated_preset;
    utils::Logger::instance().info("Updated material preset: " + updated_preset.name);
    return true;
}

bool OrcaSlicerPresetDatabase::update_printer_preset(const std::string& id, const PrinterPreset& updated_preset) {
    auto it = printer_preset_map_.find(id);
    if (it == printer_preset_map_.end()) {
        utils::Logger::instance().error("Printer preset with ID '" + id + "' not found");
        return false;
    }

    *it->second = updated_preset;
    utils::Logger::instance().info("Updated printer preset: " + updated_preset.name);
    return true;
}

QualityPreset OrcaSlicerPresetDatabase::duplicate_quality_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name) {
    auto it = quality_preset_map_.find(source_id);
    if (it == quality_preset_map_.end()) {
        utils::Logger::instance().error("Quality preset with ID '" + source_id + "' not found");
        return QualityPreset{};
    }

    QualityPreset new_preset = *it->second;
    new_preset.id = new_id;
    new_preset.name = new_name;
    new_preset.orcaslicer_equivalent = ""; // Custom presets don't have OrcaSlicer equivalents

    if (add_quality_preset(new_preset)) {
        utils::Logger::instance().info("Duplicated quality preset: " + source_id + " -> " + new_id);
        return new_preset;
    }

    return QualityPreset{};
}

MaterialPreset OrcaSlicerPresetDatabase::duplicate_material_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name) {
    auto it = material_preset_map_.find(source_id);
    if (it == material_preset_map_.end()) {
        utils::Logger::instance().error("Material preset with ID '" + source_id + "' not found");
        return MaterialPreset{};
    }

    MaterialPreset new_preset = *it->second;
    new_preset.id = new_id;
    new_preset.name = new_name;
    new_preset.orcaslicer_equivalent = ""; // Custom presets don't have OrcaSlicer equivalents

    if (add_material_preset(new_preset)) {
        utils::Logger::instance().info("Duplicated material preset: " + source_id + " -> " + new_id);
        return new_preset;
    }

    return MaterialPreset{};
}

PrinterPreset OrcaSlicerPresetDatabase::duplicate_printer_preset(const std::string& source_id, const std::string& new_id, const std::string& new_name) {
    auto it = printer_preset_map_.find(source_id);
    if (it == printer_preset_map_.end()) {
        utils::Logger::instance().error("Printer preset with ID '" + source_id + "' not found");
        return PrinterPreset{};
    }

    PrinterPreset new_preset = *it->second;
    new_preset.id = new_id;
    new_preset.name = new_name;
    new_preset.orcaslicer_equivalent = ""; // Custom presets don't have OrcaSlicer equivalents

    if (add_printer_preset(new_preset)) {
        utils::Logger::instance().info("Duplicated printer preset: " + source_id + " -> " + new_id);
        return new_preset;
    }

    return PrinterPreset{};
}

// Import/Export functionality
bool OrcaSlicerPresetDatabase::import_orcaslicer_presets(const std::filesystem::path& orcaslicer_dir) {
    // Placeholder for OrcaSlicer import functionality
    // This would parse OrcaSlicer JSON files and convert them to our format
    utils::Logger::instance().info("OrcaSlicer preset import not yet implemented");
    return false;
}

bool OrcaSlicerPresetDatabase::export_presets(const std::filesystem::path& output_dir) const {
    // Placeholder for preset export functionality
    utils::Logger::instance().info("Preset export not yet implemented");
    return false;
}

} // namespace presets
} // namespace config
} // namespace turbo_snail