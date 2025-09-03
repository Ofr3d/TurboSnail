#ifndef MAKO_NOZZLE_DYNAMICS_SIMULATOR_HPP
#define MAKO_NOZZLE_DYNAMICS_SIMULATOR_HPP

#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako::physics {

/**
 * @brief Advanced nozzle pressure dynamics and material flow simulation
 * 
 * Features:
 * - Real-time pressure dynamics modeling
 * - Material viscosity and temperature effects
 * - Non-Newtonian fluid behavior
 * - Pressure advance optimization
 * - Flow rate prediction and compensation
 * - Ooze and stringing prediction
 * - Multi-material flow transitions
 */
class NozzleDynamicsSimulator {
public:
    struct MaterialFlowProperties {
        // Basic properties
        double viscosity_pa_s = 1000.0;           // Material viscosity at printing temp
        double density_kg_m3 = 1240.0;            // Material density
        double thermal_conductivity = 0.13;       // W/(m·K)
        double specific_heat_capacity = 1800;     // J/(kg·K)
        
        // Flow behavior
        bool is_newtonian = false;                 // True for simple flow, false for complex
        double power_law_index = 0.3;             // For non-Newtonian materials (0.2-0.8)
        double consistency_index = 15000;         // Pa·s^n
        double yield_stress_pa = 0;               // Minimum stress to start flow
        
        // Temperature dependence
        double reference_temperature = 210;       // °C
        double viscosity_temperature_coefficient = -0.05; // Per °C
        double flow_activation_energy = 15000;    // J/mol for Arrhenius equation
        
        // Pressure sensitivity
        double compressibility = 4.5e-10;         // Pa^-1
        double pressure_coefficient = 0.02;       // Flow rate change per Pa
        
        // Advanced properties
        double surface_tension = 0.034;           // N/m
        double contact_angle_degrees = 85;        // With nozzle material
        double die_swell_ratio = 1.15;           // Expansion after nozzle exit
        double elastic_modulus_pa = 2.3e9;       // For elastic recovery
    };

    struct NozzleGeometry {
        double inlet_diameter_mm = 2.0;           // Filament diameter
        double throat_diameter_mm = 0.4;          // Nozzle orifice diameter
        double length_mm = 15.0;                  // Total nozzle length
        double taper_angle_degrees = 30;          // Half angle of taper
        double land_length_mm = 0.5;              // Straight section length
        
        // Advanced geometry
        std::vector<double> diameter_profile;     // Diameter along length
        std::vector<double> position_profile;     // Position along length
        double surface_roughness_microns = 1.6;  // Ra surface roughness
        std::string nozzle_material = "brass";   // brass, steel, ruby, etc.
        double thermal_mass_j_k = 2.5;          // Thermal mass J/K
    };

    struct FlowState {
        // Current conditions
        double temperature_celsius = 210;
        double pressure_pa = 101325;
        double flow_rate_mm3_s = 2.5;
        double velocity_mm_s = 50;
        
        // Dynamics
        double pressure_buildup_pa = 0;
        double flow_acceleration_mm_s2 = 0;
        double temperature_gradient_c_mm = 0;
        double residence_time_s = 0.8;
        
        // Quality indicators
        double reynolds_number = 0;
        double flow_stability_index = 1.0;       // 0-1, 1 = perfectly stable
        bool is_laminar_flow = true;
        double wall_shear_stress_pa = 0;
        
        // Predictions
        double ooze_rate_mm3_s = 0;
        double stringing_probability = 0;        // 0-1
        double layer_adhesion_quality = 1.0;    // 0-1
        double dimensional_accuracy_factor = 1.0; // Actual/intended width
    };

    struct PressureAdvanceSettings {
        double pressure_advance_coefficient = 0.05; // s
        double smooth_time_s = 0.04;              // Smoothing time constant
        double max_pressure_change_pa_s = 50000;  // Maximum pressure change rate
        bool adaptive_pressure_advance = true;    // Adjust based on conditions
        double minimum_extrusion_length_mm = 0.5; // Minimum length to apply PA
    };

    static NozzleDynamicsSimulator& instance();

    // Core simulation
    FlowState simulate_flow_state(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        double target_flow_rate_mm3_s,
        double temperature_celsius,
        double ambient_pressure_pa = 101325
    );

    // Dynamic flow prediction
    std::vector<FlowState> simulate_flow_trajectory(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        const std::vector<double>& target_flow_rates,
        const std::vector<double>& temperatures,
        double time_step_s = 0.001
    );

    // Pressure advance optimization
    PressureAdvanceSettings optimize_pressure_advance(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        const std::vector<double>& test_flow_rates,
        double target_dimensional_accuracy = 0.02 // ±2%
    );

    // Flow rate compensation
    struct FlowCompensation {
        std::vector<double> flow_multipliers;     // Per segment flow adjustment
        std::vector<double> pressure_advance_values; // Per segment PA values
        std::vector<double> temperature_adjustments; // Per segment temp changes
        double overall_flow_calibration = 1.0;   // Global flow multiplier
        std::string compensation_method;
    };

    FlowCompensation calculate_flow_compensation(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        const std::vector<double>& target_speeds,
        const std::vector<double>& target_widths,
        const std::vector<double>& layer_heights
    );

    // Multi-material transitions
    struct MaterialTransition {
        double purge_volume_mm3 = 150;           // Volume to purge
        double transition_length_mm = 10;       // Distance over which to transition
        std::vector<double> mixing_ratios;      // Ratio of old to new material
        double temperature_ramp_rate_c_s = 2;   // Temperature change rate
        bool requires_prime_tower = false;
        double ooze_shield_distance_mm = 2;
    };

    MaterialTransition optimize_material_transition(
        const MaterialFlowProperties& from_material,
        const MaterialFlowProperties& to_material,
        const NozzleGeometry& nozzle,
        double transition_quality_target = 0.95 // 0-1
    );

    // Thermal modeling
    struct ThermalState {
        std::vector<double> temperature_profile; // Temperature along nozzle length
        double heat_input_watts = 40;           // Heater power
        double heat_loss_watts = 8;             // Heat loss to environment
        double thermal_lag_s = 15;              // Time to reach target temp
        double temperature_stability_c = 0.5;   // Temperature variation ±°C
    };

    ThermalState simulate_thermal_dynamics(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        double target_temperature,
        double ambient_temperature = 25,
        double flow_rate_mm3_s = 2.5
    );

    // Quality prediction
    struct QualityMetrics {
        double dimensional_accuracy_xy = 0.98;   // Actual/target dimensions
        double layer_adhesion_strength = 0.95;  // Normalized strength
        double surface_finish_quality = 0.85;   // 0-1, surface smoothness
        double stringing_severity = 0.1;        // 0-1, amount of stringing
        double oozing_amount_mm3 = 0.5;         // Material lost to oozing
        double warpage_risk = 0.2;              // 0-1, probability of warping
        
        std::vector<std::string> quality_issues; // Specific problems detected
        std::vector<std::string> recommendations; // Suggested improvements
    };

    QualityMetrics predict_print_quality(
        const MaterialFlowProperties& material,
        const NozzleGeometry& nozzle,
        const std::vector<FlowState>& flow_trajectory,
        const std::vector<double>& layer_heights,
        const std::vector<double>& print_speeds
    );

    // Advanced modeling features
    struct ViscosityModel {
        std::function<double(double, double, double)> calculate_viscosity; // temp, shear_rate, pressure
        bool accounts_for_shear_thinning = true;
        bool accounts_for_temperature_dependence = true;
        bool accounts_for_pressure_dependence = true;
    };

    void set_custom_viscosity_model(const std::string& material_id, const ViscosityModel& model);
    ViscosityModel get_viscosity_model(const std::string& material_id) const;

    // Calibration and tuning
    struct CalibrationData {
        std::vector<double> measured_flow_rates;
        std::vector<double> measured_line_widths;
        std::vector<double> measured_pressures;
        std::vector<double> measured_temperatures;
        std::string calibration_method;
        double calibration_accuracy = 0.95;
    };

    void calibrate_material_model(const std::string& material_id, const CalibrationData& data);
    MaterialFlowProperties get_calibrated_material_properties(const std::string& material_id) const;

    // Real-time optimization
    struct OptimizationSettings {
        bool enable_real_time_adjustment = true;
        double adjustment_aggressiveness = 0.5;  // 0-1
        double minimum_change_threshold = 0.01; // Minimum change to apply
        int smoothing_window_size = 10;         // Number of samples to average
        bool predict_future_states = true;     // Use predictive modeling
    };

    void configure_real_time_optimization(const OptimizationSettings& settings);
    FlowCompensation get_real_time_adjustments(const FlowState& current_state, const FlowState& target_state);

    // Simulation configuration
    void set_simulation_precision(int precision_level); // 1-5, 5 = highest
    void enable_advanced_physics(bool enabled);
    void set_computational_budget_ms(double max_computation_time);

    // Data export and analysis
    void export_simulation_data(const std::string& file_path, const std::vector<FlowState>& data) const;
    void export_calibration_report(const std::string& material_id, const std::string& file_path) const;
    std::string generate_flow_analysis_report(const std::vector<FlowState>& flow_states) const;

private:
    NozzleDynamicsSimulator() = default;
    ~NozzleDynamicsSimulator() = default;
    NozzleDynamicsSimulator(const NozzleDynamicsSimulator&) = delete;
    NozzleDynamicsSimulator& operator=(const NozzleDynamicsSimulator&) = delete;

    // Internal physics calculations
    double calculate_pressure_drop(const MaterialFlowProperties& material, const NozzleGeometry& nozzle, double flow_rate);
    double calculate_shear_rate(double flow_rate, double diameter);
    double calculate_effective_viscosity(const MaterialFlowProperties& material, double temperature, double shear_rate, double pressure);
    double calculate_reynolds_number(const MaterialFlowProperties& material, double velocity, double diameter);
    
    // Thermal calculations
    double calculate_heat_transfer_coefficient(const MaterialFlowProperties& material, const FlowState& state);
    double calculate_temperature_distribution(double position, const ThermalState& thermal_state);
    
    // Flow stability analysis
    double analyze_flow_stability(const FlowState& state, const MaterialFlowProperties& material);
    bool predict_flow_instabilities(const std::vector<FlowState>& trajectory);
    
    // Quality correlation models
    double correlate_dimensional_accuracy(const FlowState& state, const MaterialFlowProperties& material);
    double correlate_layer_adhesion(const FlowState& state, double layer_height);
    double correlate_surface_finish(const FlowState& state, const std::vector<double>& flow_variations);

    // Internal state
    std::unordered_map<std::string, MaterialFlowProperties> calibrated_materials_;
    std::unordered_map<std::string, ViscosityModel> custom_viscosity_models_;
    OptimizationSettings optimization_settings_;
    int simulation_precision_ = 3;
    bool advanced_physics_enabled_ = true;
    double computational_budget_ms_ = 100;
};

} // namespace mako::physics

#endif // MAKO_NOZZLE_DYNAMICS_SIMULATOR_HPP