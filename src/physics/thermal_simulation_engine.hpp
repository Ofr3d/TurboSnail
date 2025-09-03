#ifndef MAKO_THERMAL_SIMULATION_ENGINE_HPP
#define MAKO_THERMAL_SIMULATION_ENGINE_HPP

#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <chrono>

namespace mako::physics {

/**
 * @brief Advanced thermal simulation and cooling prediction system
 * 
 * Features:
 * - Material cooling simulation and solidification modeling
 * - Warpage prediction and compensation
 * - Residual stress analysis
 * - Layer adhesion strength modeling
 * - Thermal expansion/contraction prediction
 * - Multi-material thermal interactions
 * - Chamber temperature effects
 * - Part cooling optimization
 */
class ThermalSimulationEngine {
public:
    struct MaterialThermalProperties {
        // Basic thermal properties
        double melting_temperature_c = 180;       // Material melting point
        double glass_transition_temp_c = 60;      // Glass transition temperature
        double solidification_temp_c = 160;      // Temperature when solid behavior starts
        double crystallization_temp_c = 120;     // Crystallization temperature
        
        // Heat transfer properties
        double thermal_conductivity = 0.13;      // W/(m·K)
        double thermal_diffusivity = 6.9e-8;    // m²/s
        double specific_heat_capacity = 1800;    // J/(kg·K)
        double density = 1240;                   // kg/m³
        double emissivity = 0.9;                 // Thermal emissivity (0-1)
        
        // Expansion properties
        double linear_expansion_coeff = 8e-5;    // Per °C
        double volumetric_expansion_coeff = 2.4e-4; // Per °C
        std::vector<double> expansion_temp_curve; // Non-linear expansion vs temp
        
        // Solidification behavior
        double shrinkage_factor_cooling = 0.008; // Shrinkage during cooling
        double solidification_shrinkage = 0.005; // Additional shrinkage at solidification
        double crystallinity_degree = 0.3;       // 0-1, affects shrinkage
        double cooling_rate_sensitivity = 0.02;  // How cooling rate affects properties
        
        // Stress and deformation
        double elastic_modulus_hot = 50e6;       // Pa at printing temperature
        double elastic_modulus_cold = 2.3e9;     // Pa at room temperature
        double poisson_ratio = 0.35;            // Dimensionless
        double yield_strength_hot = 2e6;         // Pa at printing temperature
        double yield_strength_cold = 50e6;       // Pa at room temperature
        
        // Advanced properties
        double heat_of_fusion = 140000;          // J/kg
        double heat_of_crystallization = 50000;  // J/kg
        std::function<double(double)> temperature_dependent_conductivity; // k(T)
        std::function<double(double)> temperature_dependent_heat_capacity; // Cp(T)
    };

    struct ThermalEnvironment {
        double ambient_temperature_c = 25;       // Room temperature
        double chamber_temperature_c = 0;        // Heated chamber temp (0 = no chamber)
        double bed_temperature_c = 60;           // Heated bed temperature
        double cooling_fan_speed_percent = 100; // Part cooling fan speed
        double chamber_fan_speed_percent = 0;   // Chamber circulation fan
        
        // Heat transfer coefficients
        double convection_coefficient = 10;      // W/(m²·K) natural convection
        double forced_convection_coefficient = 50; // W/(m²·K) with fan
        double radiation_coefficient = 5.67e-8;  // Stefan-Boltzmann constant
        double bed_contact_coefficient = 500;    // W/(m²·K) bed contact
        
        // Environmental factors
        double humidity_percent = 45;            // Relative humidity
        double air_velocity_m_s = 0.1;          // Air movement speed
        double chamber_volume_m3 = 0.1;          // Chamber volume for thermal mass
    };

    struct LayerThermalState {
        std::vector<std::vector<double>> temperature_field; // 2D temperature distribution
        std::vector<std::vector<double>> cooling_rate_field; // °C/s at each point
        std::vector<std::vector<bool>> solidified_regions;   // Solidification state
        std::vector<std::vector<double>> stress_field_x;     // Stress in X direction
        std::vector<std::vector<double>> stress_field_y;     // Stress in Y direction
        
        double average_temperature = 210;        // Layer average temperature
        double max_temperature = 215;           // Hottest point
        double min_temperature = 180;           // Coolest point
        double temperature_gradient_max = 5;    // Maximum gradient °C/mm
        
        std::chrono::milliseconds cooling_time{0}; // Time to reach solidification
        double residual_stress_level = 0;       // 0-1, normalized stress level
        bool thermal_equilibrium_reached = false;
        
        // Quality indicators
        double layer_adhesion_strength = 1.0;   // Relative to optimal (0-1)
        double warpage_risk_score = 0.1;        // 0-1, probability of warping
        std::vector<std::pair<int, int>> stress_concentration_points; // High stress locations
    };

    struct PrintThermalHistory {
        std::vector<LayerThermalState> layer_states; // One per layer
        std::vector<double> chamber_temp_history;    // Chamber temperature over time
        std::vector<double> bed_temp_history;        // Bed temperature over time
        std::vector<std::chrono::milliseconds> layer_completion_times; // When each layer finished
        
        // Global thermal metrics
        double total_thermal_energy_j = 0;      // Total energy input
        double energy_lost_to_environment_j = 0; // Energy lost to cooling
        double peak_temperature_reached = 0;     // Highest temperature anywhere
        std::chrono::milliseconds total_cooling_time{0}; // Time to ambient
        
        // Warpage and deformation predictions
        std::vector<double> predicted_warpage_mm;    // Per layer warpage
        std::vector<double> predicted_shrinkage_percent; // Per layer shrinkage
        double total_part_shrinkage_xy = 0;         // Overall XY shrinkage
        double total_part_shrinkage_z = 0;          // Overall Z shrinkage
    };

    static ThermalSimulationEngine& instance();

    // Core thermal simulation
    LayerThermalState simulate_layer_cooling(
        const MaterialThermalProperties& material,
        const ThermalEnvironment& environment,
        const std::vector<std::vector<bool>>& layer_geometry, // 2D bitmap of printed areas
        double layer_thickness_mm = 0.2,
        double initial_temperature_c = 210,
        double simulation_time_s = 60
    );

    // Multi-layer thermal history simulation
    PrintThermalHistory simulate_print_thermal_history(
        const MaterialThermalProperties& material,
        const ThermalEnvironment& environment,
        const std::vector<std::vector<std::vector<bool>>>& print_geometry, // 3D layer data
        const std::vector<double>& layer_thicknesses,
        const std::vector<std::chrono::milliseconds>& layer_print_times,
        bool include_interlayer_effects = true
    );

    // Warpage prediction and compensation
    struct WarpageAnalysis {
        std::vector<std::vector<double>> warpage_displacement; // mm displacement per point
        std::vector<std::pair<int, int>> critical_stress_points; // High stress locations
        double max_warpage_mm = 0;              // Maximum displacement
        double warpage_severity_score = 0;      // 0-1, overall severity
        std::string dominant_warpage_mode;      // "corner_lifting", "edge_curling", etc.
        
        // Compensation suggestions
        std::vector<double> bed_temperature_adjustments;  // Per region temp changes
        std::vector<double> cooling_fan_adjustments;     // Per layer fan changes
        std::vector<std::pair<int, int>> additional_brim_locations; // Where to add brim
        bool recommend_enclosure = false;       // Should use heated chamber
        
        std::vector<std::string> mitigation_strategies; // Specific recommendations
    };

    WarpageAnalysis predict_warpage(
        const PrintThermalHistory& thermal_history,
        const MaterialThermalProperties& material,
        const std::vector<std::vector<std::vector<bool>>>& geometry
    );

    // Thermal compensation strategies
    struct ThermalCompensation {
        std::vector<double> bed_temp_profile;        // Temperature per print region
        std::vector<double> chamber_temp_schedule;   // Chamber temp over time
        std::vector<double> cooling_fan_schedule;    // Fan speed over time
        std::vector<double> layer_time_adjustments;  // Slow down fast layers
        
        // Geometry modifications
        std::vector<std::vector<double>> xy_scaling_factors; // Per-layer scaling
        double overall_xy_scaling = 1.0;            // Global XY compensation
        double overall_z_scaling = 1.0;             // Global Z compensation
        
        // Advanced compensation
        std::vector<std::vector<double>> local_heating_map; // Additional heating zones
        std::vector<std::vector<double>> cooling_enhancement_map; // Enhanced cooling zones
        bool use_graduated_cooling = false;         // Gradual cooling strategy
        
        std::string compensation_strategy;           // Description of approach
        double expected_improvement_percent = 0;     // Predicted improvement
    };

    ThermalCompensation calculate_thermal_compensation(
        const WarpageAnalysis& warpage_analysis,
        const MaterialThermalProperties& material,
        const ThermalEnvironment& environment,
        double target_accuracy_mm = 0.1
    );

    // Layer adhesion modeling
    struct AdhesionAnalysis {
        std::vector<std::vector<double>> adhesion_strength_map; // Strength per location
        std::vector<std::pair<int, int>> weak_adhesion_points;   // Problem areas
        double average_adhesion_strength = 1.0;     // Relative to optimal
        double minimum_adhesion_strength = 0.8;     // Weakest point
        
        // Contributing factors
        std::vector<std::vector<double>> temperature_differential; // Temp difference between layers
        std::vector<std::vector<double>> cooling_rate_impact;     // How cooling rate affects adhesion
        std::vector<std::vector<bool>> reheating_zones;          // Areas reheated by subsequent layers
        
        // Recommendations
        std::vector<double> interlayer_temperature_targets; // Optimal temps for adhesion
        std::vector<double> cooling_rate_limits;           // Max cooling rates per layer
        bool recommend_slower_printing = false;            // Reduce speed for better adhesion
        
        std::vector<std::string> adhesion_improvement_suggestions;
    };

    AdhesionAnalysis analyze_layer_adhesion(
        const PrintThermalHistory& thermal_history,
        const MaterialThermalProperties& material,
        double target_adhesion_strength = 0.9
    );

    // Multi-material thermal interactions
    struct MultiMaterialThermalState {
        std::unordered_map<std::string, LayerThermalState> material_states; // Per material
        std::vector<std::vector<std::string>> material_distribution;        // Which material at each point
        std::vector<std::vector<double>> interface_temperature_gradients;   // Temp gradients at interfaces
        std::vector<std::vector<double>> differential_shrinkage_stress;     // Stress from different shrinkage
        
        // Interface analysis
        std::vector<std::pair<std::string, std::string>> material_interfaces; // Material pairs
        std::vector<double> interface_adhesion_strengths;     // Bond strength at interfaces
        std::vector<bool> interface_delamination_risk;       // Risk of separation
        
        double thermal_compatibility_score = 1.0;            // 0-1, how well materials work together
        std::vector<std::string> thermal_compatibility_issues; // Specific problems
    };

    MultiMaterialThermalState simulate_multi_material_thermal_behavior(
        const std::unordered_map<std::string, MaterialThermalProperties>& materials,
        const ThermalEnvironment& environment,
        const std::vector<std::vector<std::vector<std::string>>>& material_geometry, // 3D material assignment
        const std::vector<std::chrono::milliseconds>& layer_print_times
    );

    // Real-time thermal monitoring and adjustment
    struct RealTimeThermalState {
        double current_layer_temp = 210;         // Current layer average temperature
        double bed_temperature_actual = 60;      // Measured bed temperature
        double chamber_temperature_actual = 25;  // Measured chamber temperature
        std::vector<double> nozzle_temperatures; // Per-extruder temperatures
        
        // Thermal predictions for next layers
        std::vector<double> predicted_cooling_times; // Next 5 layers
        std::vector<double> predicted_peak_temps;    // Peak temps for next layers
        double warpage_risk_trend = 0;               // Increasing/decreasing risk
        
        // Recommended adjustments
        double recommended_bed_temp_adjustment = 0;     // ±°C
        double recommended_chamber_temp_adjustment = 0; // ±°C
        double recommended_fan_speed_adjustment = 0;    // ±%
        double recommended_speed_adjustment = 1.0;      // Multiplier
        
        bool thermal_emergency = false;                 // Critical thermal issue
        std::vector<std::string> thermal_warnings;      // Current warnings
    };

    RealTimeThermalState get_real_time_thermal_state(
        const MaterialThermalProperties& material,
        const ThermalEnvironment& current_environment,
        const LayerThermalState& current_layer_state,
        int layers_ahead_to_predict = 5
    );

    // Cooling optimization
    struct CoolingOptimization {
        std::vector<double> optimal_fan_speeds;         // Per layer fan speeds
        std::vector<double> optimal_layer_times;        // Minimum time per layer
        std::vector<bool> requires_additional_cooling;  // Per layer cooling needs
        std::vector<std::pair<int, int>> cooling_tower_locations; // Where to add cooling towers
        
        double overall_cooling_efficiency = 1.0;       // Relative to current
        double predicted_print_time_change_percent = 0; // Impact on print time
        double predicted_quality_improvement = 0;       // Expected quality gain
        
        std::string cooling_strategy;                   // Description of approach
        std::vector<std::string> implementation_notes;  // How to implement
    };

    CoolingOptimization optimize_part_cooling(
        const PrintThermalHistory& thermal_history,
        const MaterialThermalProperties& material,
        const ThermalEnvironment& environment,
        double target_quality_score = 0.95
    );

    // Configuration and settings
    void set_simulation_resolution(double spatial_resolution_mm = 0.5, double temporal_resolution_s = 0.1);
    void enable_advanced_heat_transfer(bool enabled); // Include radiation, advanced convection
    void set_computational_accuracy_level(int level); // 1-5, higher = more accurate but slower
    void enable_stress_analysis(bool enabled);        // Include mechanical stress calculations

    // Data export and visualization
    void export_thermal_field_data(const LayerThermalState& state, const std::string& file_path) const;
    void export_warpage_analysis(const WarpageAnalysis& analysis, const std::string& file_path) const;
    void export_thermal_history_report(const PrintThermalHistory& history, const std::string& file_path) const;
    std::string generate_thermal_optimization_report(const ThermalCompensation& compensation) const;

private:
    ThermalSimulationEngine() = default;
    ~ThermalSimulationEngine() = default;
    ThermalSimulationEngine(const ThermalSimulationEngine&) = delete;
    ThermalSimulationEngine& operator=(const ThermalSimulationEngine&) = delete;

    // Core thermal physics calculations
    double calculate_heat_transfer_coefficient(double air_velocity, double temperature_difference);
    double calculate_radiation_heat_transfer(double surface_temp, double ambient_temp, double emissivity);
    double calculate_conduction_heat_transfer(double thermal_conductivity, double area, double thickness, double temp_diff);
    
    // Finite element thermal analysis
    void solve_heat_equation_2d(std::vector<std::vector<double>>& temperature_field, 
                               const MaterialThermalProperties& material,
                               const ThermalEnvironment& environment,
                               double time_step);
    
    // Stress and deformation calculations
    void calculate_thermal_stress(const std::vector<std::vector<double>>& temperature_field,
                                 const MaterialThermalProperties& material,
                                 std::vector<std::vector<double>>& stress_x,
                                 std::vector<std::vector<double>>& stress_y);
    
    // Warpage prediction algorithms
    double predict_corner_lifting(const LayerThermalState& state, const MaterialThermalProperties& material);
    double predict_edge_curling(const std::vector<std::vector<double>>& temperature_gradients);
    
    // Internal state
    double spatial_resolution_mm_ = 0.5;
    double temporal_resolution_s_ = 0.1;
    bool advanced_heat_transfer_enabled_ = true;
    int computational_accuracy_level_ = 3;
    bool stress_analysis_enabled_ = true;
    
    // Cached computation results
    std::unordered_map<std::string, MaterialThermalProperties> material_cache_;
    std::unordered_map<std::string, std::vector<std::vector<double>>> precomputed_heat_kernels_;
};

} // namespace mako::physics

#endif // MAKO_THERMAL_SIMULATION_ENGINE_HPP