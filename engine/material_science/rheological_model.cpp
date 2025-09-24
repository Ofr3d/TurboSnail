/**
 * @file rheological_model.cpp
 * @brief Implementation of advanced rheological modeling for 3D printing materials
 */

#include "rheological_model.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>

#include "../../utils/logging.hpp"

namespace turbo_snail {
namespace material_science {

RheologicalModel::RheologicalModel() {
    // Initialize with default PLA parameters
    params_ = rheology_database::get_pla_parameters();
}

void RheologicalModel::set_parameters(const RheologicalParameters& params) {
    std::string error_message;
    if (!validate_parameters(params, error_message)) {
        utils::Logger::instance().error("Invalid rheological parameters: " + error_message);
        return;
    }
    params_ = params;
    utils::Logger::instance().info("Rheological parameters updated for model type: " +
                                  std::to_string(static_cast<int>(params.model_type)));
}

double RheologicalModel::calculate_viscosity(double shear_rate,
                                           double temperature,
                                           double pressure) const {
    if (shear_rate <= 0.0) {
        shear_rate = 1e-6; // Avoid division by zero
    }

    double viscosity = 0.0;

    // Calculate viscosity based on model type
    switch (params_.model_type) {
        case RheologicalModel::POWER_LAW:
            viscosity = calculate_power_law_viscosity(shear_rate, temperature);
            break;
        case RheologicalModel::CROSS_MODEL:
            viscosity = calculate_cross_model_viscosity(shear_rate, temperature);
            break;
        case RheologicalModel::HERSCHEL_BULKLEY:
            viscosity = calculate_herschel_bulkley_viscosity(shear_rate, temperature);
            break;
        case RheologicalModel::CARREAU:
            viscosity = calculate_carreau_viscosity(shear_rate, temperature);
            break;
        case RheologicalModel::ELLIS:
            viscosity = calculate_ellis_viscosity(shear_rate, temperature);
            break;
        default:
            viscosity = calculate_power_law_viscosity(shear_rate, temperature);
            break;
    }

    // Apply temperature correction if enabled
    if (params_.temperature_dependent) {
        viscosity = apply_temperature_correction(viscosity, temperature);
    }

    // Apply pressure correction if enabled
    if (params_.pressure_dependent) {
        viscosity = apply_pressure_correction(viscosity, pressure);
    }

    return viscosity;
}

double RheologicalModel::calculate_power_law_viscosity(double shear_rate, double temperature) const {
    // Power law: η = K * γ̇^(n-1)
    // where K is consistency index, n is flow behavior index
    return params_.consistency_index * std::pow(shear_rate, params_.flow_behavior_index - 1.0);
}

double RheologicalModel::calculate_cross_model_viscosity(double shear_rate, double temperature) const {
    // Cross model: η = η∞ + (η₀ - η∞) / (1 + (γ̇/γ̇c)^n)
    double eta_inf = params_.infinite_shear_viscosity;
    double eta_0 = params_.zero_shear_viscosity;
    double gamma_c = params_.critical_shear_rate;
    double n = params_.flow_behavior_index;

    return eta_inf + (eta_0 - eta_inf) / (1.0 + std::pow(shear_rate / gamma_c, n));
}

double RheologicalModel::calculate_herschel_bulkley_viscosity(double shear_rate, double temperature) const {
    // Herschel-Bulkley: η = τ₀/γ̇ + K * γ̇^(n-1) for τ > τ₀
    // If shear stress is below yield stress, material behaves like a solid
    double yield_stress = params_.yield_stress;
    double shear_stress = yield_stress + params_.consistency_index * std::pow(shear_rate, params_.flow_behavior_index);

    if (shear_stress <= yield_stress && shear_rate < 1e-3) {
        return 1e6; // Very high viscosity (solid-like behavior)
    }

    return shear_stress / shear_rate;
}

double RheologicalModel::calculate_carreau_viscosity(double shear_rate, double temperature) const {
    // Carreau model: η = η∞ + (η₀ - η∞) * [1 + (λγ̇)²]^((n-1)/2)
    double eta_inf = params_.infinite_shear_viscosity;
    double eta_0 = params_.zero_shear_viscosity;
    double lambda = params_.relaxation_time;
    double n = params_.power_law_index;

    return eta_inf + (eta_0 - eta_inf) * std::pow(1.0 + std::pow(lambda * shear_rate, 2.0), (n - 1.0) / 2.0);
}

double RheologicalModel::calculate_ellis_viscosity(double shear_rate, double temperature) const {
    // Ellis model: 1/η = 1/η₀ + (τ/τ₀)^((α-1)/α) / η₀
    // Simplified implementation for shear thinning behavior
    double eta_0 = params_.zero_shear_viscosity;
    double tau_0 = params_.consistency_index;
    double alpha = 1.0 / params_.flow_behavior_index;

    double shear_stress = eta_0 * shear_rate;
    return 1.0 / (1.0/eta_0 + std::pow(shear_stress / tau_0, (alpha - 1.0) / alpha) / eta_0);
}

double RheologicalModel::apply_temperature_correction(double viscosity, double temperature) const {
    // Arrhenius equation: η(T) = η(Tref) * exp(Ea/R * (1/T - 1/Tref))
    const double R = 8.314; // Gas constant J/(mol·K)
    double T_ref = params_.reference_temperature + 273.15; // Convert to Kelvin
    double T = temperature + 273.15;

    double activation_energy = params_.activation_energy;
    double temperature_factor = std::exp((activation_energy / R) * (1.0/T - 1.0/T_ref));

    return viscosity * temperature_factor;
}

double RheologicalModel::apply_pressure_correction(double viscosity, double pressure) const {
    // Barus equation: η(P) = η₀ * exp(β * P)
    return viscosity * std::exp(params_.pressure_coefficient * (pressure - 101325.0));
}

double RheologicalModel::calculate_shear_rate(double flow_rate,
                                             double nozzle_diameter,
                                             ShearRateMethod method) const {
    switch (method) {
        case ShearRateMethod::APPROXIMATE_CYLINDER:
            return calculate_shear_rate_approximate(flow_rate, nozzle_diameter);
        case ShearRateMethod::RABINOWITSCH:
            return calculate_shear_rate_rabinowitsch(flow_rate, nozzle_diameter);
        case ShearRateMethod::WEISENBERG_RABINOWITSCH:
            return calculate_shear_rate_weissenberg(flow_rate, nozzle_diameter);
        case ShearRateMethod::NUMERICAL_INTEGRATION:
            return calculate_shear_rate_numerical(flow_rate, nozzle_diameter);
        default:
            return calculate_shear_rate_rabinowitsch(flow_rate, nozzle_diameter);
    }
}

double RheologicalModel::calculate_shear_rate_approximate(double flow_rate, double nozzle_diameter) const {
    // Approximate: γ̇ = 32Q / (πD³)
    double diameter_m = nozzle_diameter / 1000.0; // Convert mm to m
    double flow_rate_m3s = flow_rate / 1e9; // Convert mm³/s to m³/s

    return 32.0 * flow_rate_m3s / (M_PI * std::pow(diameter_m, 3.0));
}

double RheologicalModel::calculate_shear_rate_rabinowitsch(double flow_rate, double nozzle_diameter) const {
    // Rabinowitsch correction for non-Newtonian fluids
    double gamma_dot_approx = calculate_shear_rate_approximate(flow_rate, nozzle_diameter);

    // Apply Rabinowitsch correction factor
    double n = params_.flow_behavior_index;
    double correction_factor = (3.0 * n + 1.0) / (4.0 * n);

    return gamma_dot_approx * correction_factor;
}

double RheologicalModel::calculate_shear_rate_weissenberg(double flow_rate, double nozzle_diameter) const {
    // Weissenberg-Rabinowitsch equation for power-law fluids
    double diameter_m = nozzle_diameter / 1000.0;
    double flow_rate_m3s = flow_rate / 1e9;
    double n = params_.flow_behavior_index;

    double velocity = flow_rate_m3s / (M_PI * std::pow(diameter_m / 2.0, 2.0));
    return (3.0 * n + 1.0) / n * velocity / (diameter_m / 2.0);
}

double RheologicalModel::calculate_shear_rate_numerical(double flow_rate, double nozzle_diameter) const {
    // Numerical integration method for complex velocity profiles
    const int num_points = 100;
    double radius = nozzle_diameter / 2.0 / 1000.0; // Convert to meters
    double dr = radius / num_points;

    double shear_rate_integral = 0.0;
    for (int i = 1; i <= num_points; ++i) {
        double r = i * dr;
        double velocity_gradient = calculate_velocity_gradient(r, radius, flow_rate);
        shear_rate_integral += velocity_gradient * dr;
    }

    return shear_rate_integral / radius;
}

double RheologicalModel::calculate_velocity_gradient(double radius, double pipe_radius, double flow_rate) const {
    // Calculate velocity gradient at given radius for power-law fluid
    double n = params_.flow_behavior_index;
    double K = params_.consistency_index;

    double pressure_gradient = calculate_pressure_gradient(flow_rate, pipe_radius);
    double shear_stress = pressure_gradient * radius / 2.0;

    if (shear_stress <= 0.0) return 0.0;

    return std::pow(shear_stress / K, 1.0 / n);
}

double RheologicalModel::calculate_pressure_gradient(double flow_rate, double pipe_radius) const {
    // Calculate pressure gradient for power-law fluid
    double n = params_.flow_behavior_index;
    double K = params_.consistency_index;
    double Q = flow_rate / 1e9; // Convert to m³/s

    double R = pipe_radius;
    return (2.0 * K / R) * std::pow((3.0 * n + 1.0) * Q / (n * M_PI * std::pow(R, 3.0)), n);
}

double RheologicalModel::calculate_pressure_drop(double flow_rate,
                                               double nozzle_diameter,
                                               double nozzle_length,
                                               double temperature) const {
    // Calculate pressure drop using Hagen-Poiseuille equation for non-Newtonian fluids
    double shear_rate = calculate_shear_rate(flow_rate, nozzle_diameter);
    double viscosity = calculate_viscosity(shear_rate, temperature);

    double diameter_m = nozzle_diameter / 1000.0;
    double length_m = nozzle_length / 1000.0;
    double flow_rate_m3s = flow_rate / 1e9;

    // Average velocity
    double velocity = flow_rate_m3s / (M_PI * std::pow(diameter_m / 2.0, 2.0));

    // Reynolds number
    double density = 1200.0; // Typical polymer density kg/m³
    double reynolds = calculate_reynolds_number(flow_rate_m3s, diameter_m, density, viscosity);

    // Friction factor (for laminar flow)
    double friction_factor = 64.0 / reynolds;

    // Pressure drop: ΔP = f * (L/D) * (ρv²/2)
    return friction_factor * (length_m / diameter_m) * (density * velocity * velocity / 2.0);
}

double RheologicalModel::calculate_die_swell(double shear_rate,
                                            double temperature,
                                            double residence_time) const {
    // Calculate die swell ratio B = D_extrudate / D_die

    // Entry swell (contraction effect)
    double entry_swell = calculate_entry_swell(0.8, 100.0); // Typical values

    // Exit swell (elastic recovery)
    double exit_swell = calculate_exit_swell(shear_rate, residence_time);

    // Total swell ratio
    double total_swell = entry_swell * exit_swell;

    // Temperature correction
    double temp_factor = 1.0 - 0.001 * (temperature - 200.0); // Empirical correction

    return total_swell * temp_factor;
}

double RheologicalModel::calculate_entry_swell(double contraction_ratio, double reynolds_number) const {
    // Entry swell due to contraction
    return 1.0 + 0.1 * std::pow(contraction_ratio, -0.5) * std::pow(reynolds_number, 0.1);
}

double RheologicalModel::calculate_exit_swell(double shear_rate, double residence_time) const {
    // Exit swell due to elastic recovery
    double elastic_recovery = calculate_elastic_recovery(shear_rate, 200.0); // Use reference temp
    double time_factor = 1.0 - std::exp(-residence_time / params_.relaxation_time);

    return 1.0 + elastic_recovery * time_factor;
}

double RheologicalModel::calculate_elastic_recovery(double shear_rate, double temperature) const {
    // Calculate elastic recovery based on shear rate and material elasticity
    double first_normal_stress_difference = calculate_first_normal_stress_difference(shear_rate, temperature);
    double elastic_modulus = 1e6; // Pa, typical for polymers

    return first_normal_stress_difference / elastic_modulus;
}

double RheologicalModel::calculate_first_normal_stress_difference(double shear_rate, double temperature) const {
    // Simplified calculation of first normal stress difference
    double viscosity = calculate_viscosity(shear_rate, temperature);
    double relaxation_time = params_.relaxation_time;

    return viscosity * shear_rate * shear_rate * relaxation_time;
}

double RheologicalModel::calculate_wall_shear_stress(double pressure_gradient, double pipe_radius) const {
    // Wall shear stress: τ_w = (ΔP/L) * R/2
    return pressure_gradient * pipe_radius / 2.0;
}

double RheologicalModel::calculate_reynolds_number(double flow_rate,
                                                  double pipe_diameter,
                                                  double density,
                                                  double apparent_viscosity) const {
    // Reynolds number: Re = ρvD/η
    double velocity = flow_rate / (M_PI * std::pow(pipe_diameter / 2.0, 2.0));
    return density * velocity * pipe_diameter / apparent_viscosity;
}

std::pair<double, double> RheologicalModel::optimize_extrusion_parameters(
    double target_flow_rate,
    double nozzle_diameter,
    double temperature,
    double max_pressure) const {

    double optimized_flow_rate = target_flow_rate;
    double resulting_pressure = 0.0;

    // Binary search for optimal flow rate
    double low = 0.1;
    double high = target_flow_rate * 2.0;

    for (int i = 0; i < 20; ++i) {
        double mid = (low + high) / 2.0;
        double pressure = calculate_pressure_drop(mid, nozzle_diameter, 5.0, temperature);

        if (pressure < max_pressure * 0.9) {
            low = mid;
            optimized_flow_rate = mid;
            resulting_pressure = pressure;
        } else {
            high = mid;
        }
    }

    return std::make_pair(optimized_flow_rate, resulting_pressure);
}

RheologicalParameters RheologicalModel::get_material_parameters(const std::string& material_type) {
    if (material_type == "PLA") {
        return rheology_database::get_pla_parameters();
    } else if (material_type == "ABS") {
        return rheology_database::get_abs_parameters();
    } else if (material_type == "PETG") {
        return rheology_database::get_petg_parameters();
    } else if (material_type == "TPU") {
        return rheology_database::get_tpu_parameters();
    } else if (material_type == "NYLON") {
        return rheology_database::get_nylon_parameters();
    } else if (material_type == "PC") {
        return rheology_database::get_pc_parameters();
    } else {
        // Default to PLA parameters
        return rheology_database::get_pla_parameters();
    }
}

bool RheologicalModel::validate_parameters(const RheologicalParameters& params,
                                          std::string& error_message) {
    if (params.consistency_index <= 0.0) {
        error_message = "Consistency index must be positive";
        return false;
    }

    if (params.flow_behavior_index <= 0.0 || params.flow_behavior_index > 2.0) {
        error_message = "Flow behavior index must be between 0 and 2";
        return false;
    }

    if (params.zero_shear_viscosity <= params.infinite_shear_viscosity) {
        error_message = "Zero shear viscosity must be greater than infinite shear viscosity";
        return false;
    }

    if (params.critical_shear_rate <= 0.0) {
        error_message = "Critical shear rate must be positive";
        return false;
    }

    if (params.yield_stress < 0.0) {
        error_message = "Yield stress cannot be negative";
        return false;
    }

    if (params.activation_energy <= 0.0) {
        error_message = "Activation energy must be positive";
        return false;
    }

    return true;
}

std::string RheologicalModel::generate_rheological_report(double flow_rate,
                                                          double nozzle_diameter,
                                                          double temperature) const {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(3);

    ss << "=== RHEOLOGICAL ANALYSIS REPORT ===\n\n";

    double shear_rate = calculate_shear_rate(flow_rate, nozzle_diameter);
    double viscosity = calculate_viscosity(shear_rate, temperature);
    double pressure_drop = calculate_pressure_drop(flow_rate, nozzle_diameter, 5.0, temperature);
    double die_swell = calculate_die_swell(shear_rate, temperature, 0.1);

    ss << "Input Parameters:\n";
    ss << "  Flow Rate: " << flow_rate << " mm³/s\n";
    ss << "  Nozzle Diameter: " << nozzle_diameter << " mm\n";
    ss << "  Temperature: " << temperature << " °C\n\n";

    ss << "Calculated Properties:\n";
    ss << "  Shear Rate: " << shear_rate << " s⁻¹\n";
    ss << "  Apparent Viscosity: " << viscosity << " Pa·s\n";
    ss << "  Pressure Drop: " << pressure_drop << " Pa\n";
    ss << "  Die Swell Ratio: " << die_swell << "\n\n";

    ss << "Flow Regime Analysis:\n";
    double density = 1200.0; // kg/m³
    double reynolds = calculate_reynolds_number(flow_rate / 1e9, nozzle_diameter / 1000.0, density, viscosity);
    ss << "  Reynolds Number: " << reynolds << "\n";
    ss << "  Flow Regime: " << (reynolds < 2100 ? "Laminar" : "Turbulent") << "\n\n";

    ss << "Model Parameters:\n";
    ss << "  Model Type: " << static_cast<int>(params_.model_type) << "\n";
    ss << "  Consistency Index: " << params_.consistency_index << " Pa·s^n\n";
    ss << "  Flow Behavior Index: " << params_.flow_behavior_index << "\n";
    ss << "  Activation Energy: " << params_.activation_energy << " J/mol\n";

    return ss.str();
}

// Rheological database implementations
namespace rheology_database {

RheologicalParameters get_pla_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::POWER_LAW;
    params.consistency_index = 850.0;      // Pa·s^n
    params.flow_behavior_index = 0.65;     // dimensionless
    params.activation_energy = 48000.0;   // J/mol
    params.reference_temperature = 200.0;   // °C
    params.temperature_dependent = true;
    return params;
}

RheologicalParameters get_abs_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::CROSS_MODEL;
    params.consistency_index = 1200.0;     // Pa·s^n
    params.flow_behavior_index = 0.55;     // dimensionless
    params.zero_shear_viscosity = 15000.0; // Pa·s
    params.infinite_shear_viscosity = 0.2; // Pa·s
    params.critical_shear_rate = 8.0;     // s⁻¹
    params.activation_energy = 55000.0;    // J/mol
    params.reference_temperature = 240.0;   // °C
    params.temperature_dependent = true;
    return params;
}

RheologicalParameters get_petg_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::CARREAU;
    params.consistency_index = 950.0;      // Pa·s^n
    params.flow_behavior_index = 0.6;      // dimensionless
    params.zero_shear_viscosity = 12000.0; // Pa·s
    params.infinite_shear_viscosity = 0.15; // Pa·s
    params.critical_shear_rate = 12.0;    // s⁻¹
    params.relaxation_time = 0.08;        // s
    params.power_law_index = 0.5;          // dimensionless
    params.activation_energy = 52000.0;    // J/mol
    params.reference_temperature = 230.0;   // °C
    params.temperature_dependent = true;
    return params;
}

RheologicalParameters get_tpu_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::HERSCHEL_BULKLEY;
    params.consistency_index = 2500.0;     // Pa·s^n
    params.flow_behavior_index = 0.4;      // dimensionless
    params.yield_stress = 500.0;          // Pa
    params.activation_energy = 45000.0;    // J/mol
    params.reference_temperature = 220.0;   // °C
    params.temperature_dependent = true;
    return params;
}

RheologicalParameters get_nylon_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::POWER_LAW;
    params.consistency_index = 1100.0;     // Pa·s^n
    params.flow_behavior_index = 0.7;      // dimensionless
    params.activation_energy = 60000.0;    // J/mol
    params.reference_temperature = 260.0;   // °C
    params.temperature_dependent = true;
    return params;
}

RheologicalParameters get_pc_parameters() {
    RheologicalParameters params;
    params.model_type = RheologicalModel::CROSS_MODEL;
    params.consistency_index = 1800.0;      // Pa·s^n
    params.flow_behavior_index = 0.5;      // dimensionless
    params.zero_shear_viscosity = 25000.0; // Pa·s
    params.infinite_shear_viscosity = 0.1; // Pa·s
    params.critical_shear_rate = 5.0;      // s⁻¹
    params.activation_energy = 70000.0;    // J/mol
    params.reference_temperature = 300.0;   // °C
    params.temperature_dependent = true;
    return params;
}

} // namespace rheology_database

} // namespace material_science
} // namespace turbo_snail