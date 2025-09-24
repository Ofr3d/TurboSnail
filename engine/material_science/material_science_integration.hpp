/**
 * @file material_science_integration.hpp
 * @brief Integration layer for advanced material science modeling in TurboSnail
 * @author TurboSnail Material Science Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>

#include "rheological_model.hpp"
#include "thermal_simulation.hpp"
#include "../config/material_profile.hpp"
#include "../config/print_config.hpp"

namespace turbo_snail {
namespace material_science {

/**
 * @brief Integrated material science analysis results
 */
struct MaterialScienceAnalysis {
    // Rheological analysis
    double apparent_viscosity;                 // Pa·s
    double shear_rate;                        // s⁻¹
    double reynolds_number;                   // dimensionless
    double pressure_drop;                     // Pa
    double die_swell_ratio;                   // dimensionless
    bool flow_stability;                      // flag

    // Thermal analysis
    double cooling_rate;                      // °C/s
    double thermal_gradient;                  // °C/mm
    double thermal_stress;                    // MPa
    double solidification_time;               // s
    bool warping_risk;                        // flag

    // Crystallization analysis (for applicable materials)
    double crystallinity;                     // dimensionless
    double crystallization_time;              // s

    // Optimization recommendations
    std::vector<std::string> recommendations;
    std::vector<std::string> warnings;
    double material_score;                    // 0-100 quality score

    // Predictive metrics
    double expected_dimensional_accuracy;      // mm
    double expected_layer_strength;           // MPa
    double expected_surface_quality;           // 0-10 rating
};

/**
 * @brief Material optimization constraints
 */
struct OptimizationConstraints {
    double max_pressure_drop = 5e6;           // Pa (5 MPa)
    double max_cooling_rate = 10.0;           // °C/s
    double min_flow_stability = 0.8;          // dimensionless
    double max_thermal_gradient = 5.0;       // °C/mm
    double max_thermal_stress = 10.0;         // MPa
    bool prioritize_accuracy = true;          // optimization goal
    bool prioritize_speed = false;            // optimization goal
    bool prioritize_strength = false;         // optimization goal
};

/**
 * @brief Advanced material science integration system
 *
 * This class provides a unified interface for:
 * - Rheological modeling and flow optimization
 * - Thermal simulation and cooling control
 * - Material degradation analysis
 * - Multi-material compatibility
 * - Predictive quality assessment
 */
class MaterialScienceIntegration {
public:
    MaterialScienceIntegration();
    ~MaterialScienceIntegration() = default;

    /**
     * @brief Initialize with material profile
     * @param material Material profile
     */
    void initialize(const config::MaterialProfile& material);

    /**
     * @brief Perform comprehensive material science analysis
     * @param print_settings Print configuration
     * @param flow_rate Flow rate in mm³/s
     * @param nozzle_diameter Nozzle diameter in mm
     * @param layer_height Layer height in mm
     * @return Complete analysis results
     */
    MaterialScienceAnalysis analyze_material_behavior(
        const config::PrintConfig& print_settings,
        double flow_rate,
        double nozzle_diameter,
        double layer_height);

    /**
     * @brief Optimize extrusion parameters for given conditions
     * @param target_flow_rate Target flow rate in mm³/s
     * @print_settings Print configuration
     * @constraints Optimization constraints
     * @return Optimized parameters and analysis
     */
    std::pair<config::PrintConfig, MaterialScienceAnalysis> optimize_extrusion_parameters(
        double target_flow_rate,
        const config::PrintConfig& base_settings,
        const OptimizationConstraints& constraints);

    /**
     * @brief Predict material degradation during printing
     * @param exposure_time Time at temperature in seconds
     * @param temperature Exposure temperature in °C
     * @return Degradation analysis (0-1, where 1 is complete degradation)
     */
    double predict_material_degradation(double exposure_time, double temperature) const;

    /**
     * @brief Calculate multi-material interface properties
     * @param material1 First material
     * @param material2 Second material
     * @param interface_temperature Interface temperature in °C
     * @return Interface analysis results
     */
    MaterialScienceAnalysis analyze_material_interface(
        const config::MaterialProfile& material1,
        const config::MaterialProfile& material2,
        double interface_temperature);

    /**
     * @brief Generate material-specific print recommendations
     * @param analysis Results from material analysis
     * @return Detailed recommendations
     */
    std::vector<std::string> generate_print_recommendations(
        const MaterialScienceAnalysis& analysis) const;

    /**
     * @brief Validate print parameters against material science constraints
     * @param settings Print settings to validate
     * @param material Material profile
     * @param warnings List of warnings (output)
     * @param errors List of errors (output)
     * @return True if settings are valid
     */
    bool validate_print_parameters(const config::PrintConfig& settings,
                                  const config::MaterialProfile& material,
                                  std::vector<std::string>& warnings,
                                  std::vector<std::string>& errors) const;

    /**
     * @brief Calculate expected print quality metrics
     * @param analysis Material science analysis
     * @param model_complexity Model complexity factor (0-1)
     * @return Quality prediction (0-100)
     */
    double predict_print_quality(const MaterialScienceAnalysis& analysis,
                                 double model_complexity) const;

    /**
     * @brief Get material science parameters for common materials
     * @param material_type Material type
     * @return Combined rheological and thermal parameters
     */
    static std::pair<RheologicalParameters, ThermalMaterialProperties>
    get_material_science_parameters(const std::string& material_type);

    /**
     * @brief Generate comprehensive material science report
     * @param analysis Analysis results
     * @param settings Print settings
     * @return Formatted report string
     */
    static std::string generate_comprehensive_report(
        const MaterialScienceAnalysis& analysis,
        const config::PrintConfig& settings);

    /**
     * @brief Set progress callback for long operations
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    config::MaterialProfile current_material_;
    std::unique_ptr<RheologicalModel> rheological_model_;
    std::unique_ptr<ThermalSimulation> thermal_simulation_;
    std::function<void(double)> progress_callback_;

    // Integration methods
    MaterialScienceAnalysis perform_rheological_analysis(
        const config::PrintConfig& settings,
        double flow_rate,
        double nozzle_diameter);

    MaterialScienceAnalysis perform_thermal_analysis(
        const config::PrintConfig& settings,
        double layer_height);

    MaterialScienceAnalysis perform_crystallization_analysis(
        const config::PrintConfig& settings,
        double temperature);

    // Optimization methods
    config::PrintConfig optimize_temperature_settings(
        const config::PrintConfig& base_settings,
        const MaterialScienceAnalysis& analysis,
        const OptimizationConstraints& constraints);

    config::PrintConfig optimize_flow_settings(
        const config::PrintConfig& base_settings,
        const MaterialScienceAnalysis& analysis,
        const OptimizationConstraints& constraints);

    config::PrintConfig optimize_cooling_settings(
        const config::PrintConfig& base_settings,
        const MaterialScienceAnalysis& analysis,
        const OptimizationConstraints& constraints);

    // Validation methods
    bool validate_flow_parameters(const config::PrintConfig& settings,
                                 const RheologicalParameters& rheo_params,
                                 std::vector<std::string>& warnings) const;

    bool validate_thermal_parameters(const config::PrintConfig& settings,
                                    const ThermalMaterialProperties& thermal_props,
                                    std::vector<std::string>& warnings) const;

    // Quality prediction methods
    double calculate_dimensional_accuracy_score(const MaterialScienceAnalysis& analysis) const;
    double calculate_layer_strength_score(const MaterialScienceAnalysis& analysis) const;
    double calculate_surface_quality_score(const MaterialScienceAnalysis& analysis) const;

    // Material degradation modeling
    double calculate_thermal_degradation(double time, double temperature) const;
    double calculate_oxidative_degradation(double time, double temperature, double oxygen_concentration) const;
    double calculate_hydrolytic_degradation(double time, double temperature, double humidity) const;

    // Multi-material interface analysis
    double calculate_interface_adhesion(const config::MaterialProfile& mat1,
                                      const config::MaterialProfile& mat2,
                                      double temperature) const;

    double calculate_interface_thermal_resistance(const config::MaterialProfile& mat1,
                                                const config::MaterialProfile& mat2) const;

    // Utility methods
    void update_progress(double progress);
    std::string get_material_compatibility_grade(const MaterialScienceAnalysis& analysis) const;
};

/**
 * @brief Factory functions for creating material science systems
 */
namespace material_science_factory {
    std::unique_ptr<MaterialScienceIntegration> create_for_material(const std::string& material_type);
    std::unique_ptr<RheologicalModel> create_rheological_model(const std::string& material_type);
    std::unique_ptr<ThermalSimulation> create_thermal_simulation(const std::string& material_type);
}

} // namespace material_science
} // namespace turbo_snail