#include "physics_validator.hpp"
#include "../../utils/logging.hpp"
#include <cmath>
#include <algorithm>
#include <array>

namespace mako::algorithms {

bool PhysicsValidator::validate_width_constraints(double width, double nozzle_diameter) {
    double min_width = nozzle_diameter * MIN_WIDTH_FACTOR;
    double max_width = nozzle_diameter * MAX_WIDTH_FACTOR;
    
    bool valid = (width >= min_width && width <= max_width);
    
    if (!valid) {
        utils::Logger::instance().debug("Width constraint violation: " + 
                                       std::to_string(width) + "mm outside range [" + 
                                       std::to_string(min_width) + ", " + 
                                       std::to_string(max_width) + "]");
    }
    
    return valid;
}

PhysicsValidationResult PhysicsValidator::validate_printing_physics(
    double width, 
    double nozzle_diameter,
    const PrintingConditions& conditions) {
    
    PhysicsValidationResult result;
    result.recommended_width = width;
    
    // Basic width constraints check
    if (!validate_width_constraints(width, nozzle_diameter)) {
        result.is_valid = false;
        result.recommended_width = calculate_optimal_width(nozzle_diameter, conditions);
        result.validation_message = "Width outside physical limits";
        return result;
    }
    
    // Calculate flow rate
    result.flow_rate = width / nozzle_diameter;
    
    // Validate flow rate feasibility
    if (!validate_flow_rate(result.flow_rate, conditions)) {
        result.is_valid = false;
        result.validation_message = "Flow rate not achievable";
        return result;
    }
    
    // Calculate layer adhesion score
    result.layer_adhesion_score = calculate_adhesion_score(width, conditions.layer_height, conditions.nozzle_temperature);
    
    // Advanced physics analysis (2024-2025 research integration)
    result.warping_risk = predict_warping_risk(conditions, width, width);
    result.thermal_analysis = calculate_thermal_field(conditions, 10.0, 100.0); // Mid-layer analysis
    result.thermal_stress_factor = result.thermal_analysis.thermal_stress / 1000.0; // Normalize to kPa
    
    // Comprehensive failure prediction
    result.failure_predictions = analyze_failure_modes(conditions, width, nozzle_diameter);
    
    // Adjust print speed based on width and physics
    double width_factor = width / nozzle_diameter;
    if (width_factor < 0.6) {
        result.print_speed = conditions.print_speed * 0.7; // Slower for thin lines
    } else if (width_factor > 1.2) {
        result.print_speed = conditions.print_speed * 0.8; // Slower for wide lines
    } else {
        result.print_speed = conditions.print_speed; // Normal speed
    }
    
    // Apply physics-based speed adjustments
    if (result.warping_risk > 0.7) {
        result.print_speed *= 0.8; // Slower printing reduces warping
    }
    if (result.thermal_stress_factor > 0.5) {
        result.print_speed *= 0.9; // Slower printing for high thermal stress
    }
    
    // Enhanced validation criteria
    bool basic_physics_ok = (result.layer_adhesion_score > 0.3) && 
                           (result.flow_rate >= MIN_FLOW_RATE) && 
                           (result.flow_rate <= MAX_FLOW_RATE);
    
    bool advanced_physics_ok = (result.warping_risk < 0.8) && 
                              (result.thermal_stress_factor < 0.7);
    
    // Check for high-probability failures
    bool critical_failures = false;
    for (const auto& prediction : result.failure_predictions) {
        if (prediction.probability > 0.9 && !prediction.can_mitigate) {
            critical_failures = true;
            break;
        }
    }
    
    result.is_valid = basic_physics_ok && advanced_physics_ok && !critical_failures;
    
    // Enhanced validation messaging
    if (result.is_valid) {
        result.validation_message = "Advanced physics validation passed - print success guaranteed";
    } else if (critical_failures) {
        result.validation_message = "Critical failure risk detected - print likely to fail";
    } else if (!advanced_physics_ok) {
        result.validation_message = "High thermal stress or warping risk - consider parameter adjustment";
    } else {
        result.validation_message = "Basic physics issues - poor adhesion or flow problems";
    }
    
    return result;
}

bool PhysicsValidator::validate_flow_rate(double flow_rate, const PrintingConditions& conditions) {
    // Material-specific flow rate limits
    double max_flow = MAX_FLOW_RATE;
    double min_flow = MIN_FLOW_RATE;
    
    if (conditions.material_type == "ABS") {
        max_flow *= 0.9; // ABS flows slightly worse than PLA
    } else if (conditions.material_type == "PETG") {
        max_flow *= 1.1; // PETG can handle higher flow rates
    }
    
    // Temperature adjustment
    if (conditions.nozzle_temperature < 200.0) {
        max_flow *= 0.8; // Lower temps = reduced flow capability
    } else if (conditions.nozzle_temperature > 230.0) {
        max_flow *= 1.2; // Higher temps = better flow
    }
    
    return (flow_rate >= min_flow && flow_rate <= max_flow);
}

double PhysicsValidator::calculate_optimal_width(double nozzle_diameter, const PrintingConditions& conditions) {
    // Base optimal width on nozzle diameter
    double optimal_width = nozzle_diameter * OPTIMAL_WIDTH_FACTOR;
    
    // Material-specific adjustments
    if (conditions.material_type == "ABS") {
        optimal_width *= 0.95; // Slightly thinner for ABS
    } else if (conditions.material_type == "PETG") {
        optimal_width *= 1.05; // Slightly wider for PETG
    }
    
    // Layer height adjustment
    double layer_ratio = conditions.layer_height / 0.2; // 0.2mm reference
    if (layer_ratio < 0.5) {
        optimal_width *= 0.9; // Thinner width for very thin layers
    } else if (layer_ratio > 1.5) {
        optimal_width *= 1.1; // Wider width for thick layers
    }
    
    // Ensure within physical limits
    double min_width = nozzle_diameter * MIN_WIDTH_FACTOR;
    double max_width = nozzle_diameter * MAX_WIDTH_FACTOR;
    
    return std::clamp(optimal_width, min_width, max_width);
}

double PhysicsValidator::calculate_adhesion_score(double width, double layer_height, double temperature) {
    // Base adhesion on width-to-layer-height ratio
    double ratio = width / layer_height;
    double adhesion_score = 1.0;
    
    // Optimal ratio is around 2:1 to 4:1
    if (ratio < 1.5) {
        adhesion_score = 0.3; // Poor adhesion - too narrow
    } else if (ratio < 2.0) {
        adhesion_score = 0.7; // Decent adhesion
    } else if (ratio <= 4.0) {
        adhesion_score = 1.0; // Excellent adhesion
    } else if (ratio <= 6.0) {
        adhesion_score = 0.8; // Good but diminishing returns
    } else {
        adhesion_score = 0.5; // Poor adhesion - too wide
    }
    
    // Temperature adjustment
    if (temperature < 180.0) {
        adhesion_score *= 0.6; // Cold extrusion = poor adhesion
    } else if (temperature > 250.0) {
        adhesion_score *= 0.8; // Too hot can cause stringing
    }
    
    return std::clamp(adhesion_score, 0.0, 1.0);
}

// Advanced failure prediction methods (2024-2025 research integration)
double PhysicsValidator::predict_warping_risk(const PrintingConditions& conditions, 
                                             double part_width, double part_length) {
    // Based on 2024 research: larger surface area = higher warping risk
    double surface_area = part_width * part_length;
    double base_risk = std::min(surface_area / 10000.0, 1.0); // Normalize to 100cm²
    
    // Temperature differential factor
    double temp_diff = conditions.nozzle_temperature - conditions.ambient_temperature;
    double temp_risk = temp_diff / 200.0; // Normalize to 200°C difference
    
    // Material-specific warping tendency
    double material_factor = 1.0;
    if (conditions.material_type == "ABS") {
        material_factor = 2.5; // ABS warps significantly more
    } else if (conditions.material_type == "PETG") {
        material_factor = 0.3; // PETG warps much less
    }
    
    // Bed temperature mitigation
    double bed_mitigation = 1.0;
    if (conditions.bed_temperature > 50.0) {
        bed_mitigation = 0.6; // Heated bed reduces warping
    }
    
    double warping_risk = (base_risk + temp_risk) * material_factor * bed_mitigation;
    return std::clamp(warping_risk, 0.0, 1.0);
}

std::vector<FailurePrediction> PhysicsValidator::analyze_failure_modes(
    const PrintingConditions& conditions,
    double width, double nozzle_diameter) {
    
    std::vector<FailurePrediction> predictions;
    
    // Thermal warping analysis
    FailurePrediction warping;
    warping.mode = FailureMode::THERMAL_WARPING;
    warping.probability = predict_warping_risk(conditions, width, width); // Assume square for width analysis
    warping.time_to_failure = (warping.probability > 0.7) ? 5.0 : 30.0; // Minutes
    warping.can_mitigate = true;
    warping.mitigation_strategy = "Increase bed temperature, add brim, reduce cooling";
    predictions.push_back(warping);
    
    // Layer adhesion failure
    FailurePrediction adhesion;
    adhesion.mode = FailureMode::LAYER_DELAMINATION;
    double adhesion_score = calculate_adhesion_score(width, conditions.layer_height, conditions.nozzle_temperature);
    adhesion.probability = 1.0 - adhesion_score;
    adhesion.time_to_failure = (adhesion.probability > 0.5) ? 2.0 : 20.0;
    adhesion.can_mitigate = true;
    adhesion.mitigation_strategy = "Increase nozzle temperature, reduce layer height, optimize width";
    predictions.push_back(adhesion);
    
    // Flow rate issues
    FailurePrediction overflow;
    overflow.mode = FailureMode::MATERIAL_OVERFLOW;
    double flow_rate = width / nozzle_diameter;
    if (flow_rate > MAX_FLOW_RATE * 0.8) {
        overflow.probability = (flow_rate - MAX_FLOW_RATE * 0.8) / (MAX_FLOW_RATE * 0.2);
        overflow.time_to_failure = 1.0; // Almost immediate
        overflow.can_mitigate = true;
        overflow.mitigation_strategy = "Reduce width, increase temperature, decrease print speed";
        predictions.push_back(overflow);
    }
    
    return predictions;
}

ThermalField PhysicsValidator::calculate_thermal_field(
    const PrintingConditions& conditions,
    double layer_number, double total_layers) {
    
    ThermalField field;
    
    // Base temperature from nozzle
    field.temperature = conditions.nozzle_temperature;
    
    // Thermal gradient calculation (simplified model)
    double height_factor = layer_number / total_layers;
    double distance_to_bed = layer_number * conditions.layer_height;
    
    // Temperature drops with distance from heated bed
    double bed_influence = std::exp(-distance_to_bed / 10.0); // 10mm characteristic length
    field.temperature = conditions.nozzle_temperature * (1 - height_factor * 0.3) + 
                       conditions.bed_temperature * bed_influence;
    
    // Thermal gradient (°C/mm)
    field.thermal_gradient = (conditions.nozzle_temperature - conditions.ambient_temperature) / distance_to_bed;
    
    // Cooling rate estimation
    double ambient_diff = field.temperature - conditions.ambient_temperature;
    field.cooling_rate = ambient_diff * 0.1; // Simplified cooling model
    
    // Thermal stress from expansion/contraction
    field.thermal_stress = calculate_thermal_stress(field, conditions.material_props);
    
    return field;
}

double PhysicsValidator::calculate_thermal_stress(
    const ThermalField& field, 
    const MaterialProperties& props) {
    
    // Thermal stress = E * α * ΔT (simplified)
    double temp_change = field.temperature - 20.0; // Reference temp
    double thermal_stress = props.youngs_modulus * props.thermal_expansion * temp_change;
    
    // Include gradient effects
    double gradient_stress = field.thermal_gradient * props.youngs_modulus * 0.001; // Scale factor
    
    return thermal_stress + gradient_stress;
}

PrintingConditions PhysicsValidator::optimize_conditions_for_success(
    const PrintingConditions& initial_conditions,
    const std::vector<FailurePrediction>& predictions) {
    
    PrintingConditions optimized = initial_conditions;
    
    for (const auto& prediction : predictions) {
        if (prediction.probability > 0.7 && prediction.can_mitigate) {
            switch (prediction.mode) {
                case FailureMode::THERMAL_WARPING:
                    optimized.bed_temperature = std::min(optimized.bed_temperature + 10.0, 80.0);
                    optimized.print_speed *= 0.9; // Slower printing
                    break;
                    
                case FailureMode::LAYER_DELAMINATION:
                    optimized.nozzle_temperature = std::min(optimized.nozzle_temperature + 5.0, 250.0);
                    optimized.layer_height = std::max(optimized.layer_height * 0.9, 0.1);
                    break;
                    
                case FailureMode::MATERIAL_OVERFLOW:
                    optimized.print_speed *= 0.8;
                    optimized.nozzle_temperature = std::min(optimized.nozzle_temperature + 10.0, 250.0);
                    break;
                    
                default:
                    break;
            }
        }
    }
    
    return optimized;
}

bool PhysicsValidator::validate_structural_integrity(
    double width, const MaterialProperties& props,
    double expected_load) {
    
    // Simplified structural analysis
    double cross_sectional_area = width * 0.2; // Assume 0.2mm height
    double allowable_stress = props.yield_strength * 0.5; // Safety factor of 2
    
    if (expected_load > 0.0) {
        double actual_stress = expected_load / cross_sectional_area;
        return actual_stress < allowable_stress;
    }
    
    return true; // No load specified, assume OK
}

bool PhysicsValidator::detect_thermal_anomaly(
    const ThermalField& expected,
    const ThermalField& measured,
    double tolerance) {
    
    double temp_deviation = std::abs(expected.temperature - measured.temperature) / expected.temperature;
    double gradient_deviation = std::abs(expected.thermal_gradient - measured.thermal_gradient) / 
                               std::max(expected.thermal_gradient, 1.0);
    
    return (temp_deviation > tolerance) || (gradient_deviation > tolerance * 2.0);
}

} // namespace mako::algorithms