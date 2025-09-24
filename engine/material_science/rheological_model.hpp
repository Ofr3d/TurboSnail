/**
 * @file rheological_model.hpp
 * @brief Advanced non-Newtonian fluid behavior modeling for 3D printing materials
 * @author TurboSnail Material Science Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <functional>

#include "material_profile.hpp"

namespace turbo_snail {
namespace material_science {

/**
 * @brief Rheological model types for non-Newtonian fluid behavior
 */
enum class RheologicalModel {
    POWER_LAW,         // Power law (Ostwald-de Waele) model
    CROSS_MODEL,        // Cross model for polymer melts
    HERSCHEL_BULKLEY,   // Herschel-Bulkley model with yield stress
    CARREAU,           // Carreau model for shear thinning
    ELLIS              // Ellis model for viscosity vs shear rate
};

/**
 * @brief Non-Newtonian fluid parameters
 */
struct RheologicalParameters {
    RheologicalModel model_type = RheologicalModel::POWER_LAW;

    // Power law parameters
    double consistency_index = 1000.0;     // Pa·s^n (K)
    double flow_behavior_index = 0.7;        // dimensionless (n)

    // Cross model parameters
    double zero_shear_viscosity = 10000.0;    // Pa·s (η₀)
    double infinite_shear_viscosity = 0.1;    // Pa·s (η∞)
    double critical_shear_rate = 10.0;        // s⁻¹ (γ̇c)

    // Herschel-Bulkley parameters
    double yield_stress = 0.0;                // Pa (τ₀)

    // Carreau model parameters
    double relaxation_time = 0.1;             // s (λ)
    double power_law_index = 0.5;             // dimensionless (n)

    // Temperature dependence
    double activation_energy = 50000.0;       // J/mol (Ea)
    double reference_temperature = 200.0;     // °C (Tref)
    bool temperature_dependent = true;

    // Pressure dependence
    double pressure_coefficient = 1e-9;       // Pa⁻¹ (β)
    bool pressure_dependent = false;
};

/**
 * @brief Shear rate calculation methods
 */
enum class ShearRateMethod {
    APPROXIMATE_CYLINDER,    // Approximate for cylindrical flow
    RABINOWITSCH,           // Rabinowitsch correction for non-Newtonian
    WEISENBERG_RABINOWITSCH, // Weissenberg-Rabinowitsch equation
    NUMERICAL_INTEGRATION    // Numerical integration method
};

/**
 * @brief Die swell (extrudate swell) parameters
 */
struct DieSwellParameters {
    double swell_ratio = 1.5;                 // dimensionless (B)
    double recovery_ratio = 0.3;              // dimensionless (recovery of elastic deformation)
    double die_land_length = 5.0;              // mm (L)
    double die_diameter = 0.4;                // mm (D)
    double contraction_ratio = 0.8;           // dimensionless (contraction)

    // Elastic properties
    double relaxation_time = 0.1;              // s
    double elastic_modulus = 1e6;              // Pa
    double poisson_ratio = 0.4;                // dimensionless
};

/**
 * @brief Advanced rheological modeling system
 *
 * This class implements sophisticated non-Newtonian fluid behavior modeling
 * for 3D printing materials, including shear rate dependent viscosity,
 * temperature effects, and die swell compensation.
 */
class RheologicalModel {
public:
    RheologicalModel();
    ~RheologicalModel() = default;

    /**
     * @brief Set rheological parameters for a material
     * @param params Rheological parameters
     */
    void set_parameters(const RheologicalParameters& params);

    /**
     * @brief Calculate apparent viscosity at given shear rate
     * @param shear_rate Shear rate in s⁻¹
     * @param temperature Temperature in °C
     * @param pressure Pressure in Pa (optional)
     * @return Apparent viscosity in Pa·s
     */
    double calculate_viscosity(double shear_rate,
                             double temperature,
                             double pressure = 101325.0) const;

    /**
     * @brief Calculate shear rate in cylindrical nozzle
     * @param flow_rate Volumetric flow rate in mm³/s
     * @param nozzle_diameter Nozzle diameter in mm
     * @param method Calculation method
     * @return Shear rate in s⁻¹
     */
    double calculate_shear_rate(double flow_rate,
                              double nozzle_diameter,
                              ShearRateMethod method = ShearRateMethod::RABINOWITSCH) const;

    /**
     * @brief Calculate pressure drop for flow through nozzle
     * @param flow_rate Volumetric flow rate in mm³/s
     * @param nozzle_diameter Nozzle diameter in mm
     * @param nozzle_length Nozzle length in mm
     * @param temperature Temperature in °C
     * @return Pressure drop in Pa
     */
    double calculate_pressure_drop(double flow_rate,
                                 double nozzle_diameter,
                                 double nozzle_length,
                                 double temperature) const;

    /**
     * @brief Calculate die swell ratio
     * @param shear_rate Shear rate at die exit in s⁻¹
     * @param temperature Temperature in °C
     * @param residence_time Residence time in die in seconds
     * @return Die swell ratio (extrudate diameter / die diameter)
     */
    double calculate_die_swell(double shear_rate,
                              double temperature,
                              double residence_time) const;

    /**
     * @brief Calculate wall shear stress
     * @param pressure_gradient Pressure gradient in Pa/m
     * @param pipe_radius Pipe radius in m
     * @return Wall shear stress in Pa
     */
    double calculate_wall_shear_stress(double pressure_gradient,
                                     double pipe_radius) const;

    /**
     * @brief Calculate Reynolds number for non-Newtonian flow
     * @param flow_rate Volumetric flow rate in m³/s
     * @param pipe_diameter Pipe diameter in m
     * @param density Fluid density in kg/m³
     * @param apparent_viscosity Apparent viscosity in Pa·s
     * @return Reynolds number (dimensionless)
     */
    double calculate_reynolds_number(double flow_rate,
                                   double pipe_diameter,
                                   double density,
                                   double apparent_viscosity) const;

    /**
     * @brief Optimize extrusion parameters for stable flow
     * @param target_flow_rate Target flow rate in mm³/s
     * @param nozzle_diameter Nozzle diameter in mm
     * @param temperature Temperature in °C
     * @param max_pressure Maximum allowable pressure in Pa
     * @return Optimized flow rate and pressure
     */
    std::pair<double, double> optimize_extrusion_parameters(
        double target_flow_rate,
        double nozzle_diameter,
        double temperature,
        double max_pressure) const;

    /**
     * @brief Get material-specific rheological parameters
     * @param material_type Material type (PLA, ABS, PETG, etc.)
     * @return Rheological parameters for the material
     */
    static RheologicalParameters get_material_parameters(const std::string& material_type);

    /**
     * @brief Validate rheological parameters
     * @param params Parameters to validate
     * @param error_message Error message if validation fails
     * @return True if parameters are valid
     */
    static bool validate_parameters(const RheologicalParameters& params,
                                  std::string& error_message);

    /**
     * @brief Generate rheological report
     * @param flow_rate Flow rate in mm³/s
     * @param nozzle_diameter Nozzle diameter in mm
     * @param temperature Temperature in °C
     * @return Formatted report string
     */
    std::string generate_rheological_report(double flow_rate,
                                          double nozzle_diameter,
                                          double temperature) const;

private:
    RheologicalParameters params_;

    // Viscosity calculation methods
    double calculate_power_law_viscosity(double shear_rate, double temperature) const;
    double calculate_cross_model_viscosity(double shear_rate, double temperature) const;
    double calculate_herschel_bulkley_viscosity(double shear_rate, double temperature) const;
    double calculate_carreau_viscosity(double shear_rate, double temperature) const;
    double calculate_ellis_viscosity(double shear_rate, double temperature) const;

    // Temperature correction (Arrhenius equation)
    double apply_temperature_correction(double viscosity, double temperature) const;

    // Pressure correction
    double apply_pressure_correction(double viscosity, double pressure) const;

    // Shear rate calculation methods
    double calculate_shear_rate_approximate(double flow_rate, double nozzle_diameter) const;
    double calculate_shear_rate_rabinowitsch(double flow_rate, double nozzle_diameter) const;
    double calculate_shear_rate_weissenberg(double flow_rate, double nozzle_diameter) const;
    double calculate_shear_rate_numerical(double flow_rate, double nozzle_diameter) const;

    // Utility methods
    double calculate_generalized_reynolds_number(double flow_rate,
                                              double pipe_diameter,
                                              double density,
                                              double consistency_index,
                                              double flow_behavior_index) const;

    // Die swell calculation methods
    double calculate_elastic_recovery(double shear_rate, double temperature) const;
    double calculate_entry_swell(double contraction_ratio, double reynolds_number) const;
    double calculate_exit_swell(double shear_rate, double residence_time) const;
};

/**
 * @brief Rheological property database for common materials
 */
namespace rheology_database {
    RheologicalParameters get_pla_parameters();
    RheologicalParameters get_abs_parameters();
    RheologicalParameters get_petg_parameters();
    RheologicalParameters get_tpu_parameters();
    RheologicalParameters get_nylon_parameters();
    RheologicalParameters get_pc_parameters();
}

} // namespace material_science
} // namespace turbo_snail