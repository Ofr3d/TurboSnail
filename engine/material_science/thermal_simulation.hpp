/**
 * @file thermal_simulation.hpp
 * @brief Advanced thermal simulation and heat transfer modeling for 3D printing
 * @author TurboSnail Material Science Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <memory>
#include <functional>

#include "../../core/geometry/geometry_types.hpp"
#include "../config/material_profile.hpp"

namespace turbo_snail {
namespace material_science {

/**
 * @brief Heat transfer mechanisms
 */
enum class HeatTransferMechanism {
    CONDUCTION,        // Heat conduction through material
    CONVECTION,        // Convective cooling with air
    RADIATION,         // Radiative heat transfer
    EVAPORATIVE,       // Evaporative cooling (for some materials)
    PHASE_CHANGE       // Latent heat during phase transitions
};

/**
 * @brief Thermal material properties
 */
struct ThermalMaterialProperties {
    // Basic thermal properties
    double thermal_conductivity = 0.2;        // W/(m·K)
    double specific_heat = 1800.0;             // J/(kg·K)
    double density = 1200.0;                  // kg/m³
    double thermal_diffusivity = 0.1;         // m²/s (calculated from above)

    // Temperature-dependent properties
    double melting_point = 200.0;             // °C
    double glass_transition_temp = 60.0;       // °C
    double solidification_temp = 180.0;        // °C
    double degradation_temp = 250.0;          // °C

    // Latent heat properties
    double latent_heat_fusion = 50000.0;      // J/kg
    double latent_heat_crystallization = 30000.0; // J/kg

    // Radiative properties
    double emissivity = 0.9;                  // dimensionless
    double absorptivity = 0.8;                // dimensionless

    // Convective properties
    double convection_coefficient = 10.0;     // W/(m²·K)

    // Crystallization properties
    double crystallization_rate = 0.1;        // s⁻¹
    double max_crystallinity = 0.4;           // dimensionless
    bool is_semi_crystalline = false;         // Material type flag
};

/**
 * @brief Environmental conditions
 */
struct EnvironmentalConditions {
    double ambient_temperature = 25.0;        // °C
    double bed_temperature = 60.0;            // °C
    double chamber_temperature = 40.0;        // °C
    double air_flow_velocity = 0.1;           // m/s
    double relative_humidity = 0.5;            // dimensionless (0-1)
    double atmospheric_pressure = 101325.0;   // Pa

    // Cooling system parameters
    bool active_cooling = false;
    double cooling_fan_speed = 0.0;           // 0-100%
    double cooling_air_temperature = 25.0;     // °C
};

/**
 * @brief Thermal simulation parameters
 */
struct ThermalSimulationParameters {
    // Spatial discretization
    double grid_resolution = 0.1;             // mm
    double time_step = 0.1;                   // s
    int max_iterations = 1000;                // maximum solver iterations

    // Convergence criteria
    double temperature_tolerance = 1.0;       // °C
    double energy_balance_tolerance = 0.001;  // dimensionless

    // Solver settings
    bool enable_conduction = true;
    bool enable_convection = true;
    bool enable_radiation = true;
    bool enable_phase_change = true;
    bool enable_crystallization = true;

    // Advanced options
    bool adaptive_time_stepping = true;
    double max_time_step = 1.0;               // s
    double min_time_step = 0.001;             // s
};

/**
 * @brief Temperature field data structure
 */
struct TemperatureField {
    std::vector<std::vector<double>> temperatures; // 2D temperature field
    std::vector<std::vector<double>> solidification_progress; // Solidification fraction (0-1)
    std::vector<std::vector<double>> crystallinity; // Crystallinity fraction (0-1)

    // Grid properties
    double grid_size_x;                       // mm
    double grid_size_y;                       // mm
    int grid_points_x;
    int grid_points_y;

    // Time information
    double current_time;                       // s
    double layer_height;                       // mm
};

/**
 * @brief Thermal analysis results
 */
struct ThermalAnalysisResults {
    // Temperature statistics
    double max_temperature;                    // °C
    double min_temperature;                    // °C
    double avg_temperature;                    // °C
    double temperature_gradient;               // °C/mm

    // Cooling rates
    double max_cooling_rate;                  // °C/s
    double avg_cooling_rate;                  // °C/s
    double thermal_gradient_magnitude;        // °C/mm

    // Solidification
    double solidification_time;               // s
    double solidification_front_velocity;      // mm/s
    double thermal_stress;                     // MPa

    // Crystallization (for semi-crystalline materials)
    double final_crystallinity;                // dimensionless
    double crystallization_time;               // s

    // Warping prediction
    double warping_displacement;              // mm
    double residual_stress;                    // MPa
    bool warping_risk_detected;               // flag

    // Recommendations
    std::vector<std::string> recommendations;
    std::vector<std::string> warnings;
};

/**
 * @brief Advanced thermal simulation system
 *
 * This class implements comprehensive thermal modeling including:
 * - Finite difference heat transfer simulation
 * - Convective and radiative cooling
 * - Phase change and crystallization modeling
 * - Thermal stress and warping prediction
 * - Multi-material thermal analysis
 */
class ThermalSimulation {
public:
    ThermalSimulation();
    ~ThermalSimulation() = default;

    /**
     * @brief Set material properties for simulation
     * @param material Material properties
     */
    void set_material_properties(const ThermalMaterialProperties& material);

    /**
     * @brief Set environmental conditions
     * @param env Environmental conditions
     */
    void set_environmental_conditions(const EnvironmentalConditions& env);

    /**
     * @brief Set simulation parameters
     * @param params Simulation parameters
     */
    void set_simulation_parameters(const ThermalSimulationParameters& params);

    /**
     * @brief Run thermal simulation for a single layer
     * @param layer_contours Layer geometry
     * @param nozzle_position Current nozzle position
     * @param nozzle_temperature Nozzle temperature
     * @param initial_temp Initial temperature field (optional)
     * @return Temperature field after simulation
     */
    TemperatureField simulate_layer(const geometry::Polygons& layer_contours,
                                   const geometry::Point& nozzle_position,
                                   double nozzle_temperature,
                                   const TemperatureField* initial_temp = nullptr);

    /**
     * @brief Run multi-layer thermal simulation
     * @param all_layers All layer contours
     * @param nozzle_path Nozzle path for all layers
     * @param layer_height Layer height
     * @param nozzle_temperatures Nozzle temperatures for each layer
     * @return Vector of temperature fields for each layer
     */
    std::vector<TemperatureField> simulate_multilayer(
        const std::vector<geometry::Polygons>& all_layers,
        const std::vector<geometry::Point>& nozzle_path,
        double layer_height,
        const std::vector<double>& nozzle_temperatures);

    /**
     * @brief Calculate cooling rate at a specific point
     * @param position Position in mm
     * @param time Time in seconds
     * @return Cooling rate in °C/s
     */
    double calculate_cooling_rate(const geometry::Point& position, double time) const;

    /**
     * @brief Predict thermal stress and warping
     * @param temperature_field Current temperature field
     * @param material_constraints Material constraints
     * @return Thermal stress analysis results
     */
    ThermalAnalysisResults predict_thermal_stress(const TemperatureField& temperature_field,
                                                  const std::map<std::string, double>& material_constraints) const;

    /**
     * @brief Optimize cooling parameters for minimal warping
     * @param target_cooling_rate Target cooling rate in °C/s
     * @param max_temperature_gradient Max allowed gradient in °C/mm
     * @return Optimized cooling parameters
     */
    EnvironmentalConditions optimize_cooling_parameters(double target_cooling_rate,
                                                       double max_temperature_gradient) const;

    /**
     * @brief Get thermal properties for common materials
     * @param material_type Material type (PLA, ABS, PETG, etc.)
     * @return Thermal material properties
     */
    static ThermalMaterialProperties get_material_properties(const std::string& material_type);

    /**
     * @brief Validate simulation parameters
     * @param params Parameters to validate
     * @param error_message Error message if validation fails
     * @return True if parameters are valid
     */
    static bool validate_parameters(const ThermalSimulationParameters& params,
                                  std::string& error_message);

    /**
     * @brief Generate thermal analysis report
     * @param results Analysis results
     * @return Formatted report string
     */
    static std::string generate_thermal_report(const ThermalAnalysisResults& results);

    /**
     * @brief Set progress callback for long simulations
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    ThermalMaterialProperties material_;
    EnvironmentalConditions environment_;
    ThermalSimulationParameters params_;
    std::function<void(double)> progress_callback_;

    // Core simulation methods
    void initialize_temperature_field(const geometry::Polygons& layer_contours,
                                    TemperatureField& field,
                                    double initial_temp = 25.0);

    void apply_heat_source(const geometry::Point& nozzle_position,
                          double nozzle_temperature,
                          TemperatureField& field);

    void solve_heat_equation(TemperatureField& field, double dt);

    void apply_boundary_conditions(TemperatureField& field);

    void update_phase_change(TemperatureField& field, double dt);

    void update_crystallization(TemperatureField& field, double dt);

    // Heat transfer calculations
    double calculate_conductive_flux(const TemperatureField& field,
                                   int i, int j) const;

    double calculate_convective_flux(const TemperatureField& field,
                                   int i, int j) const;

    double calculate_radiative_flux(const TemperatureField& field,
                                  int i, int j) const;

    double calculate_phase_change_heat(const TemperatureField& field,
                                     int i, int j) const;

    // Utility methods
    double get_thermal_conductivity(double temperature) const;
    double get_specific_heat(double temperature) const;
    double get_density(double temperature) const;

    geometry::Point grid_to_world(int i, int j) const;
    std::pair<int, int> world_to_grid(const geometry::Point& point) const;

    bool is_inside_geometry(const geometry::Point& point, const geometry::Polygons& contours) const;

    void update_progress(double progress);

    // Analysis methods
    double calculate_thermal_stress_2d(const TemperatureField& field,
                                      const geometry::Point& point) const;

    double calculate_warping_displacement(const TemperatureField& field,
                                        const geometry::Point& point) const;

    void detect_warping_risks(const TemperatureField& field,
                             ThermalAnalysisResults& results) const;

    void generate_recommendations(const TemperatureField& field,
                                ThermalAnalysisResults& results) const;
};

/**
 * @brief Thermal property database for common materials
 */
namespace thermal_database {
    ThermalMaterialProperties get_pla_properties();
    ThermalMaterialProperties get_abs_properties();
    ThermalMaterialProperties get_petg_properties();
    ThermalMaterialProperties get_tpu_properties();
    ThermalMaterialProperties get_nylon_properties();
    ThermalMaterialProperties get_pc_properties();
}

} // namespace material_science
} // namespace turbo_snail