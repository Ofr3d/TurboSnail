# Physics-Based Parameter Calculations for TurboSnail
## Scientific Methodology for Default Value Determination

### Overview
This document outlines the scientific methodology for calculating physics-based default values for TurboSnail's 200+ parameter system. These calculations ensure optimal print quality while maintaining safety and performance.

## Core Physics Principles

### 1. Heat Transfer & Thermal Dynamics

#### Nozzle Temperature Calculation
```cpp
/**
 * Calculate optimal nozzle temperature based on material properties and layer height
 *
 * Formula: T = T_base + (k_h * h) + (k_m * V_m) + (k_s * s)
 * Where:
 *   T_base = Base material temperature
 *   k_h = Layer height coefficient
 *   h = Layer height
 *   k_m = Material viscosity coefficient
 *   V_m = Material viscosity factor
 *   k_s = Surface quality coefficient
 *   s = Surface quality factor
 */
double calculate_nozzle_temperature(const std::string& material, double layer_height,
                                   double surface_quality_factor = 1.0) {

    // Material base temperatures (melting points + processing margin)
    static const std::unordered_map<std::string, double> base_temps = {
        {"PLA", 180.0},    // PLA glass transition ~60°C, processing 180-220°C
        {"ABS", 220.0},    // ABS glass transition ~105°C, processing 220-250°C
        {"PETG", 210.0},   // PETG glass transition ~80°C, processing 210-230°C
        {"TPU", 200.0},    // TPU processing 200-230°C
        {"PC", 280.0},     // Polycarbonate processing 280-320°C
        {"NYLON", 250.0}   // Nylon processing 250-290°C
    };

    // Material-specific coefficients
    static const std::unordered_map<std::string, double> viscosity_coeffs = {
        {"PLA", 15.0},     // PLA flows easily
        {"ABS", 20.0},     // ABS has moderate viscosity
        {"PETG", 18.0},    // PETG viscosity between PLA and ABS
        {"TPU", 25.0},     // TPU has high viscosity
        {"PC", 30.0},      // Polycarbonate very viscous
        {"NYLON", 22.0}    // Nylon moderate viscosity
    };

    double base_temp = base_temps.at(material);
    double viscosity_coeff = viscosity_coeffs.at(material);

    // Layer height compensation (thicker layers need more heat)
    double layer_height_factor = layer_height * 50.0;

    // Surface quality compensation (higher quality needs more heat)
    double quality_factor = surface_quality_factor * 10.0;

    // Viscosity compensation (higher viscosity needs more heat)
    double viscosity_factor = viscosity_coeff * 0.5;

    return base_temp + layer_height_factor + quality_factor + viscosity_factor;
}
```

#### Bed Temperature Calculation
```cpp
/**
 * Calculate optimal bed temperature considering material properties and bed size
 *
 * Formula: T_bed = T_base + (k_a * ln(A/A_0)) + (k_w * w_f)
 * Where:
 *   T_base = Base bed temperature
 *   k_a = Bed area coefficient
 *   A = Actual bed area
 *   A_0 = Reference bed area (220x220 = 48400 mm²)
 *   k_w = Warping factor coefficient
 *   w_f = Warping factor (material-specific)
 */
double calculate_bed_temperature(const std::string& material, double bed_width, double bed_depth) {

    // Material base bed temperatures
    static const std::unordered_map<std::string, double> base_bed_temps = {
        {"PLA", 60.0},     // PLA minimal bed adhesion needed
        {"ABS", 110.0},    // ABS requires heated bed to prevent warping
        {"PETG", 85.0},    // PETG moderate bed temperature
        {"TPU", 50.0},     // TPU flexible, lower bed temp
        {"PC", 100.0},     // Polycarbonate requires heated bed
        {"NYLON", 90.0}    // Nylon moderate bed temperature
    };

    // Material warping factors
    static const std::unordered_map<std::string, double> warping_factors = {
        {"PLA", 0.1},      // PLA minimal warping
        {"ABS", 1.0},      // ABS high warping tendency
        {"PETG", 0.3},     // PETG moderate warping
        {"TPU", 0.0},      // TPU no warping
        {"PC", 0.8},       // Polycarbonate high warping
        {"NYLON", 0.6}     // Nylon moderate warping
    };

    double base_temp = base_bed_temps.at(material);
    double warping_factor = warping_factors.at(material);
    double bed_area = bed_width * bed_depth;
    double reference_area = 220.0 * 220.0; // Standard bed size

    // Larger beds need slightly higher temperatures for consistency
    double area_compensation = (bed_area > reference_area) ?
        std::log(bed_area / reference_area) * 5.0 : 0.0;

    // Warping compensation
    double warping_compensation = warping_factor * 10.0;

    return base_temp + area_compensation + warping_compensation;
}
```

### 2. Fluid Dynamics & Extrusion Physics

#### Print Speed Calculation
```cpp
/**
 * Calculate optimal print speed based on nozzle diameter and material properties
 *
 * Formula: v = (Q_max * k_n * k_m * k_t) / (π * (d/2)²)
 * Where:
 *   Q_max = Maximum volumetric flow rate
 *   k_n = Nozzle diameter efficiency factor
 *   k_m = Material flowability factor
 *   k_t = Temperature efficiency factor
 *   d = Nozzle diameter
 */
double calculate_optimal_print_speed(double nozzle_diameter, const std::string& material,
                                    double temperature = 210.0) {

    // Maximum volumetric flow rates (mm³/s) for different nozzle sizes
    static const std::unordered_map<double, double> max_volumetric_flow = {
        {0.2, 5.0},   // 0.2mm nozzle - very low flow
        {0.3, 10.0},  // 0.3mm nozzle - low flow
        {0.4, 15.0},  // 0.4mm nozzle - standard flow
        {0.6, 25.0},  // 0.6mm nozzle - high flow
        {0.8, 35.0},  // 0.8mm nozzle - very high flow
        {1.0, 45.0}   // 1.0mm nozzle - maximum flow
    };

    // Material flowability factors
    static const std::unordered_map<std::string, double> flowability = {
        {"PLA", 1.0},      // PLA flows easily
        {"ABS", 0.8},      // ABS less flowable
        {"PETG", 0.9},     // PETG moderate flow
        {"TPU", 0.6},      // TPU very restrictive flow
        {"PC", 0.7},       // Polycarbonate restrictive flow
        {"NYLON", 0.85}    // Nylon moderate flow
    };

    // Temperature efficiency factors
    double temp_efficiency = 1.0;
    if (temperature > 200.0) {
        temp_efficiency = 1.0 + (temperature - 200.0) / 100.0;
    }

    double nozzle_area = 3.14159 * (nozzle_diameter / 2.0) * (nozzle_diameter / 2.0);
    double max_flow = max_volumetric_flow.at(nozzle_diameter);
    double material_factor = flowability.at(material);

    return (max_flow * material_factor * temp_efficiency) / nozzle_area;
}
```

#### Volumetric Flow Limit Calculation
```cpp
/**
 * Calculate maximum volumetric flow rate based on nozzle geometry
 *
 * Formula: Q_max = π * (d/2)² * v_max * k_h * k_p
 * Where:
 *   d = Nozzle diameter
 *   v_max = Maximum linear velocity
 *   k_h = Heat transfer coefficient
 *   k_p = Pressure drop coefficient
 */
double calculate_volumetric_flow_limit(double nozzle_diameter, double nozzle_length = 10.0) {

    // Maximum linear velocity based on heat transfer (mm/s)
    static const std::unordered_map<double, double> max_linear_velocity = {
        {0.2, 25.0},  // Small nozzles need slower speeds for heat transfer
        {0.3, 35.0},  // Moderate nozzles
        {0.4, 50.0},  // Standard nozzles
        {0.6, 60.0},  // Large nozzles can handle higher speeds
        {0.8, 70.0},  // Very large nozzles
        {1.0, 80.0}   // Maximum size nozzles
    };

    // Heat transfer coefficient (longer nozzles need more heat)
    double heat_coeff = 1.0 / (1.0 + nozzle_length / 20.0);

    // Pressure drop coefficient (smaller nozzles have higher pressure)
    double pressure_coeff = nozzle_diameter / 0.4; // Normalized to 0.4mm

    double nozzle_area = 3.14159 * (nozzle_diameter / 2.0) * (nozzle_diameter / 2.0);
    double max_velocity = max_linear_velocity.at(nozzle_diameter);

    return nozzle_area * max_velocity * heat_coeff * pressure_coeff;
}
```

### 3. Mechanical Dynamics & Motion Control

#### Acceleration Limit Calculation
```cpp
/**
 * Calculate safe acceleration limits based on machine and material properties
 *
 * Formula: a_max = (F_max * k_n * k_m) / (m_eff * k_l)
 * Where:
 *   F_max = Maximum force from motors
 *   k_n = Nozzle size factor
 *   k_m = Material stiffness factor
 *   m_eff = Effective moving mass
 *   k_l = Layer quality factor
 */
double calculate_acceleration_limit(double nozzle_diameter, const std::string& material,
                                 double machine_mass = 5.0, double layer_height = 0.2) {

    // Material stiffness factors (relative to PLA)
    static const std::unordered_map<std::string, double> stiffness_factors = {
        {"PLA", 1.0},      // PLA standard stiffness
        {"ABS", 0.9},      // ABS slightly less stiff
        {"PETG", 0.95},    // PETG close to PLA
        {"TPU", 0.1},      // TPU very flexible
        {"PC", 1.2},       // Polycarbonate very stiff
        {"NYLON", 0.7}     // Nylon flexible
    };

    // Base acceleration (mm/s²) for 0.4mm nozzle and PLA
    const double base_acceleration = 3000.0;

    // Nozzle size factor (larger nozzles need lower acceleration)
    double nozzle_factor = 0.4 / nozzle_diameter;

    // Material stiffness factor
    double stiffness_factor = stiffness_factors.at(material);

    // Machine mass factor (heavier machines need lower acceleration)
    double mass_factor = 5.0 / machine_mass;

    // Layer quality factor (thinner layers need lower acceleration)
    double layer_factor = 0.2 / layer_height;

    return base_acceleration * nozzle_factor * stiffness_factor * mass_factor * layer_factor;
}
```

#### Jerk Limit Calculation
```cpp
/**
 * Calculate jerk limits based on machine dynamics and print quality
 *
 * Formula: j_max = a_max * sqrt(k_d * k_q * k_m)
 * Where:
 *   a_max = Maximum acceleration
 *   k_d = Damping factor
 *   k_q = Quality factor
 *   k_m = Machine resonance factor
 */
double calculate_jerk_limit(double acceleration, double machine_resonance_freq = 40.0,
                          double quality_factor = 1.0) {

    // Damping factor based on machine resonance
    double damping_factor = 1.0 / (1.0 + machine_resonance_freq / 50.0);

    // Quality factor (higher quality needs lower jerk)
    double quality_damping = 1.0 / quality_factor;

    // Machine resonance factor (lower resonance needs lower jerk)
    double resonance_factor = 40.0 / machine_resonance_freq;

    return acceleration * std::sqrt(damping_factor * quality_damping * resonance_factor);
}
```

### 4. Thermal Management & Cooling Physics

#### Cooling Fan Speed Calculation
```cpp
/**
 * Calculate optimal cooling fan speed based on layer time and material properties
 *
 * Formula: f = f_max * (1 - min(1, t_layer / t_threshold)) * k_m * k_a
 * Where:
 *   f_max = Maximum fan speed
 *   t_layer = Layer time
 *   t_threshold = Threshold layer time for cooling
 *   k_m = Material cooling factor
 *   k_a = Ambient temperature factor
 */
double calculate_cooling_fan_speed(double layer_time, const std::string& material,
                                double ambient_temp = 25.0) {

    // Material cooling factors
    static const std::unordered_map<std::string, double> cooling_factors = {
        {"PLA", 1.0},      // PLA cools quickly
        {"ABS", 0.2},      // ABS needs minimal cooling
        {"PETG", 0.6},     // PETG moderate cooling
        {"TPU", 0.1},      // TPU very minimal cooling
        {"PC", 0.3},       // Polycarbonate minimal cooling
        {"NYLON", 0.4}     // Nylon moderate cooling
    };

    // Threshold layer times for cooling (seconds)
    static const std::unordered_map<std::string, double> cooling_thresholds = {
        {"PLA", 15.0},     // PLA starts cooling at 15s
        {"ABS", 30.0},     // ABS starts cooling at 30s
        {"PETG", 20.0},    // PETG starts cooling at 20s
        {"TPU", 60.0},     // TPU rarely needs cooling
        {"PC", 25.0},      // Polycarbonate starts cooling at 25s
        {"NYLON", 35.0}    // Nylon starts cooling at 35s
    };

    double max_fan_speed = 100.0;
    double cooling_threshold = cooling_thresholds.at(material);
    double cooling_factor = cooling_factors.at(material);

    // Ambient temperature factor
    double ambient_factor = 1.0;
    if (ambient_temp > 30.0) {
        ambient_factor = 0.8; // Reduce cooling in hot environments
    } else if (ambient_temp < 20.0) {
        ambient_factor = 1.2; // Increase cooling in cold environments
    }

    // Calculate fan speed based on layer time
    double time_factor = 1.0 - std::min(1.0, layer_time / cooling_threshold);

    return max_fan_speed * time_factor * cooling_factor * ambient_factor;
}
```

### 5. Quality & Surface Finish Physics

#### Layer Height Calculation
```cpp
/**
 * Calculate optimal layer height based on nozzle diameter and quality requirements
 *
 * Formula: h = min(h_max, max(h_min, d * k_n * k_q * k_r))
 * Where:
 *   h_max = Maximum layer height
 *   h_min = Minimum layer height
 *   d = Nozzle diameter
 *   k_n = Nozzle efficiency factor
 *   k_q = Quality factor
 *   k_r = Resolution factor
 */
double calculate_optimal_layer_height(double nozzle_diameter, double quality_factor = 1.0,
                                    double resolution_factor = 1.0) {

    // Physical limits based on nozzle geometry
    double max_layer_height = nozzle_diameter * 0.75; // 75% of nozzle diameter
    double min_layer_height = 0.04; // 40 microns minimum

    // Nozzle efficiency factor
    double nozzle_efficiency = 1.0;
    if (nozzle_diameter < 0.3) {
        nozzle_efficiency = 0.8; // Small nozzles less efficient
    } else if (nozzle_diameter > 0.6) {
        nozzle_efficiency = 1.2; // Large nozzles more efficient
    }

    // Quality factor (higher quality = thinner layers)
    double quality_multiplier = 1.0 / quality_factor;

    // Resolution factor (higher resolution = thinner layers)
    double resolution_multiplier = 1.0 / resolution_factor;

    double optimal_height = nozzle_diameter * 0.5 * nozzle_efficiency *
                            quality_multiplier * resolution_multiplier;

    return std::clamp(optimal_height, min_layer_height, max_layer_height);
}
```

#### Line Width Calculation
```cpp
/**
 * Calculate optimal line width based on nozzle diameter and material properties
 *
 * Formula: w = d * k_n * k_m * k_s
 * Where:
 *   d = Nozzle diameter
 *   k_n = Nozzle geometry factor
 *   k_m = Material flow factor
 *   k_s = Surface quality factor
 */
double calculate_optimal_line_width(double nozzle_diameter, const std::string& material,
                                   double surface_quality = 1.0) {

    // Material flow compensation factors
    static const std::unordered_map<std::string, double> flow_compensation = {
        {"PLA", 1.0},      // PLA flows as expected
        {"ABS", 1.05},     // ABS tends to shrink slightly
        {"PETG", 1.02},    // PETG minimal compensation
        {"TPU", 0.95},     // TPU expands slightly
        {"PC", 1.08},      // Polycarbonate significant shrinkage
        {"NYLON", 1.06}    // Nylon moderate shrinkage
    };

    // Base line width factor
    double base_factor = 1.0;

    // Material flow compensation
    double material_factor = flow_compensation.at(material);

    // Surface quality factor
    double surface_factor = 1.0 + (surface_quality - 1.0) * 0.1;

    // Nozzle geometry factor
    double nozzle_factor = 1.0;
    if (nozzle_diameter < 0.3) {
        nozzle_factor = 0.9; // Small nozzles need less compensation
    } else if (nozzle_diameter > 0.6) {
        nozzle_factor = 1.1; // Large nozzles need more compensation
    }

    return nozzle_diameter * base_factor * material_factor * surface_factor * nozzle_factor;
}
```

### 6. Support Structure Physics

#### Support Overhang Angle Calculation
```cpp
/**
 * Calculate maximum support-free overhang angle based on material properties
 *
 * Formula: θ_max = θ_base + k_m * k_t + k_l * k_s
 * Where:
 *   θ_base = Base overhang angle
 *   k_m = Material overhang ability factor
 *   k_t = Temperature factor
 *   k_l = Layer height factor
 *   k_s = Speed factor
 */
double calculate_support_overhang_angle(const std::string& material, double temperature,
                                      double layer_height, double print_speed) {

    // Base overhang angles by material
    static const std::unordered_map<std::string, double> base_overhang_angles = {
        {"PLA", 45.0},     // PLA good overhang ability
        {"ABS", 40.0},     // ABS moderate overhang ability
        {"PETG", 42.0},    // PETG good overhang ability
        {"TPU", 55.0},     // TPU excellent overhang ability
        {"PC", 38.0},      // Polycarbonate poor overhang ability
        {"NYLON", 48.0}    // Nylon very good overhang ability
    };

    // Material overhang ability factors
    static const std::unordered_map<std::string, double> overhang_factors = {
        {"PLA", 1.0},      // PLA standard
        {"ABS", 0.8},      // ABS less overhang ability
        {"PETG", 0.9},     // PETG good
        {"TPU", 1.3},      // TPU excellent
        {"PC", 0.7},       // Polycarbonate poor
        {"NYLON", 1.1}     // Nylon very good
    };

    double base_angle = base_overhang_angles.at(material);
    double material_factor = overhang_factors.at(material);

    // Temperature factor (higher temperature allows better overhangs)
    double temp_factor = (temperature - 200.0) / 100.0;

    // Layer height factor (thinner layers allow better overhangs)
    double layer_factor = (0.2 - layer_height) / 0.1;

    // Speed factor (slower speeds allow better overhangs)
    double speed_factor = (50.0 - print_speed) / 50.0;

    return base_angle + material_factor * 5.0 + temp_factor * 2.0 +
           layer_factor * 3.0 + speed_factor * 2.0;
}
```

## Implementation Guidelines

### 1. Physics Calculator Integration
```cpp
class PhysicsCalculator {
public:
    // Temperature calculations
    static double calculate_nozzle_temperature(const std::string& material, double layer_height);
    static double calculate_bed_temperature(const std::string& material, double bed_area);

    // Speed calculations
    static double calculate_print_speed(double nozzle_diameter, const std::string& material);
    static double calculate_volumetric_flow_limit(double nozzle_diameter);

    // Motion calculations
    static double calculate_acceleration_limit(double nozzle_diameter, const std::string& material);
    static double calculate_jerk_limit(double acceleration);

    // Cooling calculations
    static double calculate_fan_speed(double layer_time, const std::string& material);

    // Quality calculations
    static double calculate_layer_height(double nozzle_diameter, double quality);
    static double calculate_line_width(double nozzle_diameter, const std::string& material);

    // Support calculations
    static double calculate_overhang_angle(const std::string& material, double temperature);
};
```

### 2. Parameter Registry Integration
```cpp
// Register physics-based calculators
void register_physics_calculators() {
    auto& registry = ParameterRegistry::instance();

    // Register temperature calculators
    ParameterDefinition nozzle_temp_def = create_temperature_parameter(
        "nozzle_temperature", "Nozzle Temperature", 210.0, 0.0, 400.0);
    nozzle_temp_def.calculator = [](const ParameterValue&) {
        return PhysicsCalculator::calculate_nozzle_temperature(
            registry.get_value<std::string>("selected_material_type").value_or("PLA"),
            registry.get_value<double>("layer_height").value_or(0.2));
    };
    registry.register_parameter(nozzle_temp_def);

    // Register speed calculators
    ParameterDefinition print_speed_def = create_speed_parameter(
        "print_speed", "Print Speed", 50.0, 1.0, 300.0);
    print_speed_def.calculator = [](const ParameterValue&) {
        return PhysicsCalculator::calculate_print_speed(
            registry.get_value<double>("nozzle_diameter").value_or(0.4),
            registry.get_value<std::string>("selected_material_type").value_or("PLA"));
    };
    registry.register_parameter(print_speed_def);
}
```

### 3. Validation & Safety Limits
```cpp
class PhysicsValidator {
public:
    static ValidationResult validate_temperature(const ParameterValue& value, const std::string& material) {
        ValidationResult result;

        if (!std::holds_alternative<double>(value)) {
            result.is_valid = false;
            result.error_message = "Temperature must be a number";
            return result;
        }

        double temp = std::get<double>(value);

        // Material-specific safety limits
        static const std::unordered_map<std::string, std::pair<double, double>> temp_limits = {
            {"PLA", {180.0, 240.0}},
            {"ABS", {220.0, 260.0}},
            {"PETG", {210.0, 250.0}},
            {"TPU", {200.0, 240.0}},
            {"PC", {280.0, 320.0}},
            {"NYLON", {250.0, 290.0}}
        };

        auto limits = temp_limits.at(material);
        if (temp < limits.first || temp > limits.second) {
            result.is_valid = false;
            result.error_message = "Temperature outside safe range for " + material;
            return result;
        }

        result.is_valid = true;
        return result;
    }
};
```

## Conclusion

This physics-based calculation methodology provides a scientific foundation for determining optimal default values across TurboSnail's 200+ parameter system. The calculations consider:

1. **Material Properties**: Each material has unique thermal, flow, and mechanical characteristics
2. **Machine Geometry**: Nozzle size, bed dimensions, and machine mass affect optimal settings
3. **Environmental Factors**: Ambient temperature and machine resonance impact performance
4. **Quality Requirements**: Higher quality demands affect speed, temperature, and cooling
5. **Safety Constraints**: Physical limits prevent machine damage and poor print quality

By implementing these physics-based calculations, TurboSnail ensures that default values are:
- **Optimal**: Provide the best balance of speed and quality
- **Safe**: Prevent machine damage and poor prints
- **Adaptive**: Adjust to different materials and machine configurations
- **Scientific**: Based on established physics principles rather than arbitrary values

This approach significantly improves upon the static, arbitrary defaults found in many slicers, providing users with a solid foundation for their prints while allowing full customization when needed.