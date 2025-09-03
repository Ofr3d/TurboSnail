#pragma once
#include <vector>
#include <string>

namespace mako::algorithms {

// Enhanced failure prediction modes from 2024-2025 research
enum class FailureMode {
    THERMAL_WARPING,
    LAYER_DELAMINATION, 
    SUPPORT_FAILURE,
    MATERIAL_OVERFLOW,
    DIMENSIONAL_INACCURACY,
    SURFACE_DEFECTS,
    ADHESION_FAILURE
};

struct ThermalField {
    double temperature = 0.0;
    double thermal_gradient = 0.0;
    double cooling_rate = 0.0;
    double thermal_stress = 0.0;
};

struct FailurePrediction {
    FailureMode mode;
    double probability = 0.0;
    double time_to_failure = 0.0;
    std::string mitigation_strategy;
    bool can_mitigate = false;
};

struct PhysicsValidationResult {
    bool is_valid = false;
    double recommended_width = 0.0;
    double flow_rate = 1.0;
    double print_speed = 50.0;
    double layer_adhesion_score = 1.0;
    double warping_risk = 0.0;
    double thermal_stress_factor = 0.0;
    ThermalField thermal_analysis;
    std::vector<FailurePrediction> failure_predictions;
    std::string validation_message;
};

struct MaterialProperties {
    double youngs_modulus = 3500.0;        // MPa (PLA default)
    double yield_strength = 60.0;          // MPa
    double thermal_expansion = 68e-6;      // 1/K
    double thermal_conductivity = 0.13;    // W/mK
    double glass_transition_temp = 60.0;   // °C
    double melting_temp = 175.0;           // °C
};

struct PrintingConditions {
    double nozzle_temperature = 210.0;  // °C
    double bed_temperature = 60.0;      // °C
    double layer_height = 0.2;          // mm
    double print_speed = 50.0;          // mm/s
    double ambient_temperature = 20.0;   // °C
    double humidity = 50.0;             // %
    std::string material_type = "PLA";
    MaterialProperties material_props;
};

// Advanced physics-based validator with failure prediction
class PhysicsValidator {
public:
    // Core validation methods
    static bool validate_width_constraints(double width, double nozzle_diameter);
    static PhysicsValidationResult validate_printing_physics(
        double width, 
        double nozzle_diameter,
        const PrintingConditions& conditions);
    static bool validate_flow_rate(double flow_rate, const PrintingConditions& conditions);
    static double calculate_optimal_width(double nozzle_diameter, const PrintingConditions& conditions);
    static double calculate_adhesion_score(double width, double layer_height, double temperature);
    
    // Advanced failure prediction (2024-2025 research integration)
    static double predict_warping_risk(const PrintingConditions& conditions, 
                                     double part_width, double part_length);
    static std::vector<FailurePrediction> analyze_failure_modes(
        const PrintingConditions& conditions,
        double width, double nozzle_diameter);
    
    // Thermal stress analysis
    static ThermalField calculate_thermal_field(
        const PrintingConditions& conditions,
        double layer_number, double total_layers);
    static double calculate_thermal_stress(
        const ThermalField& field, 
        const MaterialProperties& props);
    
    // Physics-informed corrections
    static PrintingConditions optimize_conditions_for_success(
        const PrintingConditions& initial_conditions,
        const std::vector<FailurePrediction>& predictions);
    
    // Multi-physics validation
    static bool validate_structural_integrity(
        double width, const MaterialProperties& props,
        double expected_load = 0.0);
    
    // Real-time monitoring support
    static bool detect_thermal_anomaly(
        const ThermalField& expected,
        const ThermalField& measured,
        double tolerance = 0.05);
    
private:
    static constexpr double MIN_WIDTH_FACTOR = 0.3;
    static constexpr double MAX_WIDTH_FACTOR = 1.5;
    static constexpr double OPTIMAL_WIDTH_FACTOR = 1.0;   // Sweet spot for most materials
    static constexpr double MAX_FLOW_RATE = 2.0;          // Maximum practical flow rate
    static constexpr double MIN_FLOW_RATE = 0.2;          // Minimum reliable flow rate
};

} // namespace mako::algorithms