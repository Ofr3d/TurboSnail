/**
 * @file advanced_parameter_manager.hpp
 * @brief Advanced parameter system with 200+ OrcaSlicer-compatible parameters
 *
 * Provides comprehensive parameter management with physics-based defaults,
 * validation, and OrcaSlicer compatibility for commercial-grade 3D slicing.
 */

#pragma once

#include "parameter_registry.hpp"
#include "parameter_validator.hpp"
#include "../gcode/print_config.hpp"
#include <string>
#include <vector>
#include <map>
#include <functional>

namespace turbo_snail {
namespace config {

/**
 * @brief Advanced parameter manager with 200+ OrcaSlicer-compatible parameters
 *
 * This class provides comprehensive parameter management including:
 * - 200+ professionally categorized parameters
 * - Physics-based default calculations
 * - Dependency management between parameters
 * - OrcaSlicer compatibility import/export
 * - Simple/Expert mode parameter filtering
 * - Quality/speed/strength optimization presets
 */
class AdvancedParameterManager {
public:
    static AdvancedParameterManager& instance();

    /**
     * @brief Initialize parameter system from existing PrintConfig
     */
    void initialize_from_print_config(const PrintConfig& config);

    /**
     * @brief Export parameters to PrintConfig format
     */
    PrintConfig export_to_print_config() const;

    /**
     * @brief Validate all parameters
     */
    ValidationResult validate_all_parameters() const;

    /**
     * @brief Get parameters for a specific category
     */
    std::vector<std::string> get_parameters_for_category(ParameterCategory category) const;

    /**
     * @brief Get parameters for simple mode
     */
    std::vector<std::string> get_simple_mode_parameters() const;

    /**
     * @brief Get parameters for expert mode
     */
    std::vector<std::string> get_expert_mode_parameters() const;

    /**
     * @brief Optimize parameters for quality
     */
    void optimize_parameters_for_quality();

    /**
     * @brief Optimize parameters for speed
     */
    void optimize_parameters_for_speed();

    /**
     * @brief Optimize parameters for strength
     */
    void optimize_parameters_for_strength();

    /**
     * @brief Recalculate physics-based parameters
     */
    void recalculate_physics_parameters();

    /**
     * @brief Save parameters in OrcaSlicer format
     */
    bool save_to_orcaslicer_format(const std::string& filepath) const;

    /**
     * @brief Load parameters from OrcaSlicer format
     */
    bool load_from_orcaslicer_format(const std::string& filepath);

    /**
     * @brief Get total parameter count
     */
    size_t get_parameter_count() const {
        return ParameterRegistry::instance().get_parameter_count();
    }

private:
    AdvancedParameterManager();
    ~AdvancedParameterManager() = default;

    // Physics calculators
    std::map<std::string, std::function<std::variant<bool, int, double, std::string>(
        const std::map<std::string, std::variant<bool, int, double, std::string>>&
    )>> physics_calculators_;

    // Parameter registration methods
    void register_all_parameters();
    void register_basic_parameters();
    void register_motion_parameters();
    void register_quality_parameters();
    void register_material_parameters();
    void register_support_parameters();
    void register_cooling_parameters();
    void register_advanced_parameters();
    void register_printer_parameters();
    void register_experimental_parameters();

    // System setup methods
    void initialize_physics_calculators();
    void register_parameter_dependencies();
    void setup_parameter_validation();
};

} // namespace config
} // namespace turbo_snail