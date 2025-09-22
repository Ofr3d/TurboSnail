/**
 * @file turbo_snail_config_integration.cpp
 * @brief Integration between TurboSnail settings and existing PrintConfig system
 */

#include "turbo_snail_settings.hpp"
#include "../../engine/config/print_config.hpp"
#include "../../engine/config/quality_preset.hpp"
#include "../../engine/config/material_profile.hpp"
#include "../../engine/config/printer_profile.hpp"
#include "../../utils/logging.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

// ================================================================
// CONFIG INTEGRATION IMPLEMENTATION
// ================================================================

void ConfigIntegration::to_print_config(const SettingsStateManager& turbo_snail_state,
                                       turbo_snail::config::PrintConfig& config) {

    auto& logger = utils::Logger::instance();
    logger.debug("Converting TurboSnail settings to PrintConfig");

    // Quality settings
    config.layer_height = setting_utils::value_to_double(turbo_snail_state.get_value("layer_height"));
    config.first_layer_height = setting_utils::value_to_double(turbo_snail_state.get_value("first_layer_height"));
    config.line_width = setting_utils::value_to_double(turbo_snail_state.get_value("line_width"));

    // Wall settings
    config.perimeter_count = setting_utils::value_to_int(turbo_snail_state.get_value("wall_loops"));
    config.external_perimeters_first = setting_utils::value_to_bool(turbo_snail_state.get_value("wall_loop_direction") == "outer to inner");

    // Infill settings
    config.infill_density = setting_utils::value_to_double(turbo_snail_state.get_value("sparse_infill_density")) / 100.0;

    // Convert infill pattern
    std::string infill_pattern = setting_utils::value_to_string(turbo_snail_state.get_value("sparse_infill_pattern"));
    if (infill_pattern == "grid") {
        config.infill_pattern = config::InfillPattern::GRID;
    } else if (infill_pattern == "lines") {
        config.infill_pattern = config::InfillPattern::LINES;
    } else if (infill_pattern == "honeycomb") {
        config.infill_pattern = config::InfillPattern::HONEYCOMB;
    } else if (infill_pattern == "gyroid") {
        config.infill_pattern = config::InfillPattern::GYROID;
    } else {
        config.infill_pattern = config::InfillPattern::RECTILINEAR; // default
    }

    // Speed settings
    config.print_speed = setting_utils::value_to_double(turbo_snail_state.get_value("outer_wall_speed"));
    config.infill_speed = setting_utils::value_to_double(turbo_snail_state.get_value("infill_speed"));
    config.first_layer_speed = setting_utils::value_to_double(turbo_snail_state.get_value("first_layer_speed"));
    config.travel_speed = setting_utils::value_to_double(turbo_snail_state.get_value("travel_speed"));

    // Temperature settings
    config.nozzle_temperature = setting_utils::value_to_double(turbo_snail_state.get_value("nozzle_temperature"));
    config.bed_temperature = setting_utils::value_to_double(turbo_snail_state.get_value("bed_temperature"));

    // Machine settings
    std::string nozzle_str = setting_utils::value_to_string(turbo_snail_state.get_value("nozzle_diameter"));
    config.nozzle_diameter = setting_utils::value_to_double(SettingValue(nozzle_str.substr(0, nozzle_str.length() - 2)));

    // Support settings
    config.generate_supports = setting_utils::value_to_bool(turbo_snail_state.get_value("enable_support"));
    config.support_density = setting_utils::value_to_double(turbo_snail_state.get_value("support_density")) / 100.0;
    config.support_overhang_threshold = setting_utils::value_to_double(turbo_snail_state.get_value("threshold_angle"));

    // Flow rate
    config.extrusion_multiplier = setting_utils::value_to_double(turbo_snail_state.get_value("flow_rate")) / 100.0;

    logger.debug("PrintConfig updated from TurboSnail settings");
}

void ConfigIntegration::from_print_config(const turbo_snail::config::PrintConfig& config,
                                         SettingsStateManager& turbo_snail_state) {

    auto& logger = utils::Logger::instance();
    logger.debug("Converting PrintConfig to TurboSnail settings");

    // Quality settings
    turbo_snail_state.set_value("layer_height", config.layer_height);
    turbo_snail_state.set_value("first_layer_height", config.first_layer_height);
    turbo_snail_state.set_value("line_width", config.line_width);

    // Wall settings
    turbo_snail_state.set_value("wall_loops", config.perimeter_count);
    turbo_snail_state.set_value("wall_loop_direction", config.external_perimeters_first ? std::string("outer to inner") : std::string("inner to outer"));

    // Infill settings
    turbo_snail_state.set_value("sparse_infill_density", config.infill_density * 100.0);

    // Convert infill pattern back to string
    std::string pattern_str = "rectilinear";
    switch (config.infill_pattern) {
        case config::InfillPattern::GRID:
            pattern_str = "grid";
            break;
        case config::InfillPattern::LINES:
            pattern_str = "lines";
            break;
        case config::InfillPattern::HONEYCOMB:
            pattern_str = "honeycomb";
            break;
        case config::InfillPattern::GYROID:
            pattern_str = "gyroid";
            break;
        default:
            pattern_str = "rectilinear";
            break;
    }
    turbo_snail_state.set_value("sparse_infill_pattern", pattern_str);

    // Speed settings
    turbo_snail_state.set_value("outer_wall_speed", config.print_speed);
    turbo_snail_state.set_value("infill_speed", config.infill_speed);
    turbo_snail_state.set_value("first_layer_speed", config.first_layer_speed);
    turbo_snail_state.set_value("travel_speed", config.travel_speed);

    // Temperature settings
    turbo_snail_state.set_value("nozzle_temperature", config.nozzle_temperature);
    turbo_snail_state.set_value("bed_temperature", config.bed_temperature);

    // Machine settings
    turbo_snail_state.set_value("nozzle_diameter", std::to_string(config.nozzle_diameter) + "mm");

    // Support settings
    turbo_snail_state.set_value("enable_support", config.generate_supports);
    turbo_snail_state.set_value("support_density", config.support_density * 100.0);
    turbo_snail_state.set_value("threshold_angle", config.support_overhang_threshold);

    // Flow rate
    turbo_snail_state.set_value("flow_rate", config.extrusion_multiplier * 100.0);

    logger.debug("TurboSnail settings updated from PrintConfig");
}

void ConfigIntegration::sync_quality_preset(const std::string& preset_name,
                                           SettingsStateManager& turbo_snail_state) {

    auto& logger = utils::Logger::instance();
    logger.debug("Syncing quality preset: " + preset_name);

    try {
        // Load the quality preset from the existing system
        auto preset = config::QualityPresetManager::get_quality_preset(preset_name);

        // Update TurboSnail settings with preset values
        turbo_snail_state.set_value("layer_height", preset.layer_height);
        turbo_snail_state.set_value("first_layer_height", preset.first_layer_height);
        turbo_snail_state.set_value("line_width", preset.line_width);
        turbo_snail_state.set_value("outer_wall_speed", preset.print_speed);
        turbo_snail_state.set_value("infill_speed", preset.infill_speed);
        turbo_snail_state.set_value("first_layer_speed", preset.first_layer_speed);
        turbo_snail_state.set_value("travel_speed", preset.travel_speed);

        // Infill settings
        turbo_snail_state.set_value("sparse_infill_density", preset.infill_density * 100.0);
        turbo_snail_state.set_value("wall_loops", preset.perimeter_count);

        // Temperature overrides if specified
        if (preset.nozzle_temperature_override > 0) {
            turbo_snail_state.set_value("nozzle_temperature", preset.nozzle_temperature_override);
        }
        if (preset.bed_temperature_override > 0) {
            turbo_snail_state.set_value("bed_temperature", preset.bed_temperature_override);
        }

        // Support settings
        turbo_snail_state.set_value("enable_support", preset.generate_supports);
        turbo_snail_state.set_value("support_density", preset.support_density * 100.0);
        turbo_snail_state.set_value("threshold_angle", preset.support_overhang_threshold);

        logger.debug("Quality preset synchronized successfully");

    } catch (const std::exception& e) {
        logger.error("Failed to sync quality preset: " + std::string(e.what()));
    }
}

// ================================================================
// PRESET MANAGEMENT IMPLEMENTATION
// ================================================================

// Implement preset save/load functionality in SettingsStateManager
void SettingsStateManager::save_preset(const std::string& name) {
    auto& logger = utils::Logger::instance();
    logger.debug("Saving preset: " + name);

    try {
        std::string json_data = export_to_json();
        std::string filename = "presets/" + name + ".json";

        // Create presets directory if it doesn't exist
        std::filesystem::create_directories("presets");

        std::ofstream file(filename);
        if (file.is_open()) {
            file << json_data;
            file.close();
            logger.debug("Preset saved successfully: " + filename);
        } else {
            logger.error("Failed to save preset: " + filename);
        }

    } catch (const std::exception& e) {
        logger.error("Error saving preset: " + std::string(e.what()));
    }
}

void SettingsStateManager::load_preset(const std::string& name) {
    auto& logger = utils::Logger::instance();
    logger.debug("Loading preset: " + name);

    try {
        std::string filename = "presets/" + name + ".json";
        std::ifstream file(filename);

        if (file.is_open()) {
            std::string json_data((std::istreambuf_iterator<char>(file)),
                                 std::istreambuf_iterator<char>());
            file.close();

            if (import_from_json(json_data)) {
                logger.debug("Preset loaded successfully: " + filename);
            } else {
                logger.error("Failed to parse preset: " + filename);
            }
        } else {
            logger.error("Preset file not found: " + filename);
        }

    } catch (const std::exception& e) {
        logger.error("Error loading preset: " + std::string(e.what()));
    }
}

std::vector<std::string> SettingsStateManager::get_available_presets() const {
    std::vector<std::string> presets;

    try {
        if (std::filesystem::exists("presets")) {
            for (const auto& entry : std::filesystem::directory_iterator("presets")) {
                if (entry.is_regular_file() && entry.path().extension() == ".json") {
                    presets.push_back(entry.path().stem().string());
                }
            }
        }
    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("Error scanning presets: " + std::string(e.what()));
    }

    std::sort(presets.begin(), presets.end());
    return presets;
}

// ================================================================
// JSON IMPORT/EXPORT IMPLEMENTATION
// ================================================================

std::string SettingsStateManager::export_to_json() const {
    json j;

    for (const auto& [key, value] : current_state_) {
        j[key] = std::visit([](auto&& arg) -> json {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, bool>) {
                return arg;
            } else if constexpr (std::is_same_v<T, int>) {
                return arg;
            } else if constexpr (std::is_same_v<T, double>) {
                return arg;
            } else if constexpr (std::is_same_v<T, std::string>) {
                return arg;
            }
            return nullptr;
        }, value);
    }

    return j.dump(2);
}

bool SettingsStateManager::import_from_json(const std::string& json_str) {
    try {
        json j = json::parse(json_str);
        std::map<std::string, SettingValue> new_state;

        for (auto& [key, value] : j.items()) {
            if (value.is_boolean()) {
                new_state[key] = value.get<bool>();
            } else if (value.is_number_integer()) {
                new_state[key] = value.get<int>();
            } else if (value.is_number_float()) {
                new_state[key] = value.get<double>();
            } else if (value.is_string()) {
                new_state[key] = value.get<std::string>();
            }
        }

        push_state(new_state);
        return true;

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("Failed to parse JSON: " + std::string(e.what()));
        return false;
    }
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail