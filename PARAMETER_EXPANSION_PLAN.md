# TurboSnail Parameter Expansion Plan
## Executive Summary

**Current State**: TurboSnail has ~95 parameters, covering basic slicing functionality but lacking comprehensive industry parity.

**Target**: Expand to 200+ parameters to achieve market competitiveness with OrcaSlicer (400+), PrusaSlicer (300+), and Cura (350+).

**Gap Analysis**: Missing 105+ critical parameters across 7 key categories needed for production-grade 3D printing.

## Current Parameter Inventory (95 parameters)

### 1. Basic Settings (15 parameters)
- Layer height, first layer height
- Line width, nozzle diameter
- Resolution, adaptive layer heights
- Basic dimensional settings

### 2. Speed Settings (25+ parameters)
- General print speeds
- Feature-specific speeds (perimeter, infill, support)
- Overhang speed curves (5-angle system)
- Travel and Z-hop speeds

### 3. Motion Dynamics (10 parameters)
- Acceleration limits (X, Y, Z, general)
- Jerk control (X, Y, Z, general)
- Volumetric flow limits

### 4. Support Structures (20+ parameters)
- Tree support configuration
- Support interface settings
- Distance and spacing controls
- Support type selection

### 5. Cooling System (12 parameters)
- Fan speed controls
- Cooling thresholds
- Bridge and overhang cooling
- Auto-cooling features

### 6. Adhesion Systems (15 parameters)
- Skirt, brim, raft configurations
- Adhesion type selection
- Specialized adhesion features

### 7. Advanced Features (8 parameters)
- Vase mode settings
- Ironing surface finishing
- AI optimization toggles

## Critical Missing Parameters by Category

### 🌡️ Advanced Cooling & Temperature (25+ missing)

**Fan Speed Curves & Control (12 missing)**
```
- fan_speed_layer_0: Layer 0 fan speed (%)
- fan_speed_min_layer_time: Minimum layer time for fan activation (s)
- fan_speed_full_at_layer: Layer to reach full fan speed
- fan_speed_cooling_fan_speed: Dedicated cooling fan speed
- fan_speed_bridge_fan_speed_percent: Bridge fan speed multiplier
- fan_speed_overhang_fan_speed_percent: Overhang fan speed multiplier
- fan_speed_top_fan_speed_percent: Top surface fan speed multiplier
- fan_speed_cooling_min: Minimum cooling fan speed
- fan_speed_cooling_max: Maximum cooling fan speed
- fan_speed_enclosure_fan: Enclosure fan speed
- fan_speed_part_cooling_fan_min: Part cooling minimum
- fan_speed_part_cooling_fan_max: Part cooling maximum
```

**Temperature Management (8 missing)**
```
- temperature_nozzle_initial: Initial nozzle temperature
- temperature_nozzle_final: Final nozzle temperature
- temperature_bed_initial: Initial bed temperature
- temperature_bed_final: Final bed temperature
- temperature_chamber: Chamber temperature
- temperature_standby: Standby temperature for multi-extruder
- temperature_wipe_tower: Wipe tower temperature
- temperature_purge_tower: Purge tower temperature
```

**Cooling Thresholds & Overrides (5 missing)**
```
- cooling_min_layer_time_fan_speed_max: Fan speed at minimum layer time
- cooling_enable_cooling_fan: Enable part cooling fan
- cooling_fan_full_layer: Layer to enable full cooling
- cooling_min_print_speed: Minimum speed for cooling
- cooling_max_print_speed: Maximum speed for cooling
```

### ⚡ Motion Dynamics & Acceleration (20+ missing)

**Jerk & Pressure Advance (8 missing)**
```
- jerk_pressure_advance: Pressure advance factor
- jerk_pressure_advance_smooth_time: Pressure advance smoothing
- jerk_outer_wall_jerk: Outer wall jerk limit
- jerk_inner_wall_jerk: Inner wall jerk limit
- jerk_infill_jerk: Infill jerk limit
- jerk_support_jerk: Support jerk limit
- jerk_travel_jerk: Travel jerk limit
- jerk_minimum_extruding_jerk: Minimum extruding jerk
```

**Acceleration Profiles (7 missing)**
```
- acceleration_outer_wall: Outer wall acceleration
- acceleration_inner_wall: Inner wall acceleration
- acceleration_infill: Infill acceleration
- acceleration_top_surface: Top surface acceleration
- acceleration_support: Support acceleration
- acceleration_travel: Travel acceleration
- acceleration_first_layer: First layer acceleration
```

**Vibration Compensation (5 missing)**
```
- vibration_limit: Vibration frequency limit
- vibration_damping_factor: Vibration damping
- resonance_frequency: Machine resonance frequency
- input_shaping: Input shaping enable
- smoothing_iterations: Smoothing iteration count
```

### 🎯 Quality & Surface Finishing (30+ missing)

**Ironing & Surface Optimization (10 missing)**
```
- ironing_flow: Ironing flow rate
- ironing_inset: Ironing inset distance
- ironing_angle: Ironing pattern angle
- ironing_only_on_top_surfaces: Top surfaces only
- ironing_pattern: Ironing pattern type
- ironing_speed: Ironing speed
- ironing_spacing: Ironing line spacing
- ironing_layer_height: Ironing layer height
- ironing_monotonic: Monotonic ironing
- ironing_use_external_perimeter: External perimeter ironing
```

**Layer Bonding & Quality (12 missing)**
```
- layer_height_variability: Layer height variation
- layer_overlap: Layer overlap percentage
- layer_seam_position: Seam position strategy
- layer_seam_gap: Seam gap distance
- layer_seam_angle_cost: Seam angle cost
- layer_seam_preferred_direction: Preferred seam direction
- layer_seam_jitter: Seam jitter amount
- layer_seam_start_point: Start point selection
- layer_seam_external_perimeters_only: External perimeters only
- layer_seam_stitch: Seam stitching enable
- layer_seam_hide_seam: Hide seam location
- layer_seam_randomize: Random seam placement
```

**Overhang Quality (8 missing)**
```
- overhang_speed_manual: Manual overhang speed control
- overhang_threshold_for_speed: Speed threshold angle
- overhang_threshold_for_fan: Fan threshold angle
- overhang_reverse: Reverse overhang direction
- overhang_reverse_threshold: Reverse threshold angle
- overhang_reverse_every_layers: Reverse every N layers
- overhang_reverse_perimeter_min: Minimum perimeter for reverse
- overhang_reverse_bridge_count: Bridge count for reverse
```

### 🧪 Material & Extrusion (25+ missing)

**Pressure Advance & Linear Advance (8 missing)**
```
- extruder_pressure_advance: Pressure advance factor
- extruder_pressure_advance_smooth_time: Smoothing time
- extruder_linear_advance_factor: Linear advance factor
- extruder_linear_advance_max: Maximum linear advance
- extruder_retract_before_wipe: Retract before wipe
- extruder_wipe_distance: Wipe distance
- extruder_wipe_speed: Wipe speed
- extruder_extra_unload: Extra unload distance
```

**Retraction Tuning (10 missing)**
```
- retraction_minimum_travel: Minimum travel for retraction
- retraction_retract_on_layer_change: Layer change retraction
- retraction_wipe_before_retract: Wipe before retract
- retraction_retract_length_before_travel: Travel retraction length
- retraction_retract_restart_extra: Restart extra distance
- retraction_retract_restart_extra_toolchange: Toolchange restart extra
- retraction_retract_lift_before_travel: Travel Z-lift
- retraction_retract_lift_above: Z-lift above height
- retraction_retract_lift_below: Z-lift below height
- retraction_retract_lift_enforce: Enforce Z-lift
```

**Material Flow Control (7 missing)**
```
- extruder_multiplier: Extrusion multiplier
- extruder_filament_diameter: Filament diameter
- extruder_filament_density: Filament density
- extruder_volumetric_extrusion_limit: Volumetric limit
- extruder_extrusion_width: Default extrusion width
- extruder_extrusion_width_top: Top surface width
- extruder_extrusion_width_bottom: Bottom surface width
```

### 🏗️ Support Structures (20+ missing)

**Tree Support Configuration (10 missing)**
```
- support_tree_angle: Tree support angle
- support_tree_branch_diameter: Branch diameter
- support_tree_branch_diameter_angle: Diameter angle scaling
- support_tree_branch_diameter_double_height: Double height scaling
- support_tree_tip_diameter: Tip diameter
- support_tree_branch_distance: Branch spacing
- support_tree_branch_distance_angle: Distance angle scaling
- support_tree_tip_distance: Tip spacing
- support_tree_prefer_branching: Prefer branching strategy
- support_tree_prefer_tree: Tree preference weight
```

**Support Interface Optimization (6 missing)**
```
- support_interface_pattern_spacing: Interface pattern spacing
- support_interface_fan_speed: Interface fan speed
- support_interface_with_holes: Interface with holes
- support_interface_skip_height: Skip height
- support_interface_skip_margin: Skip margin
- support_interface_loops: Interface loop count
```

**Support Removal & Quality (4 missing)**
```
- support_remove_small_overhangs: Remove small overhangs
- support_small_overhang_threshold: Small overhang threshold
- support_use_small_overhangs: Use small overhangs
- support_small_overhang_angle_threshold: Small overhang angle
```

### 🔲 Advanced Infill (15+ missing)

**Pattern-Specific Settings (8 missing)**
```
- infill_pattern_spacing: Pattern spacing
- infill_pattern_angle: Pattern angle
- infill_pattern_outline: Pattern outline
- infill_pattern_connect_infill_lines: Connect lines
- infill_pattern_fill_gaps: Fill gaps
- infill_pattern_overlap: Pattern overlap
- infill_pattern_density_multiplier: Density multiplier
- infill_pattern_speed_multiplier: Speed multiplier
```

**Multi-Density Infill (4 missing)**
```
- infill_density_min: Minimum density
- infill_density_max: Maximum density
- infill_density_transition: Density transition
- infill_density_layers: Density layer count
```

**Infill Optimization (3 missing)**
```
- infill_anchor: Anchor infill
- infill_anchor_max: Maximum anchor distance
- infill_every_layers: Every N layers
```

### 🖨️ Printer Communication (15+ missing)

**G-code Customization (8 missing)**
```
- gcode_flavor: G-code flavor (Marlin, RepRap, etc.)
- gcode_start_gcode: Start G-code
- gcode_end_gcode: End G-code
- gcode_before_layer_change_gcode: Before layer change
- gcode_layer_change_gcode: Layer change G-code
- gcode_tool_change_gcode: Tool change G-code
- gcode_between_objects_gcode: Between objects G-code
- gcode_color_change_gcode: Color change G-code
```

**Machine-Specific Commands (7 missing)**
```
- machine_max_acceleration_e: Extruder acceleration
- machine_max_acceleration_extruding: Extruding acceleration
- machine_max_acceleration_retracting: Retracting acceleration
- machine_max_speed_e: Extruder speed
- machine_max_speed_x: X-axis speed
- machine_max_speed_y: Y-axis speed
- machine_max_speed_z: Z-axis speed
```

## Implementation Architecture

### Parameter Management System
```cpp
struct ParameterDefinition {
    std::string key;
    std::string category;
    std::string display_name;
    std::string description;
    std::variant<double, int, bool, std::string> default_value;
    std::variant<double, int, bool, std::string> min_value;
    std::variant<double, int, bool, std::string> max_value;
    std::vector<std::string> dependencies;
    std::string validation_rule;
    std::string unit;
    bool expert_mode;
    std::string group;
};

class ParameterRegistry {
public:
    static ParameterRegistry& instance();
    void register_parameter(const ParameterDefinition& def);
    const ParameterDefinition* get_parameter(const std::string& key) const;
    std::vector<ParameterDefinition> get_parameters_by_category(const std::string& category) const;

private:
    std::unordered_map<std::string, ParameterDefinition> parameters_;
    std::unordered_map<std::string, std::vector<std::string>> category_index_;
};
```

### Validation & Dependency System
```cpp
class ParameterValidator {
public:
    std::vector<std::string> validate(const PrintConfig& config);
    bool validate_parameter(const std::string& key, const std::variant<double, int, bool, std::string>& value);
    std::vector<std::string> get_parameter_dependencies(const std::string& key) const;

private:
    void build_dependency_graph();
    bool check_dependency(const std::string& key, const PrintConfig& config) const;
    std::string validate_range(const std::string& key, const std::variant<double, int, bool, std::string>& value) const;
};
```

## Physics-Based Default Calculations

### Speed Calculations
```cpp
double calculate_default_print_speed(double nozzle_diameter) {
    // Based on heat transfer and material flow physics
    return 50.0 * (nozzle_diameter / 0.4); // mm/s
}

double calculate_default_layer_height(double nozzle_diameter) {
    // Based on nozzle geometry and layer adhesion
    return std::min(0.75 * nozzle_diameter, 0.4);
}
```

### Cooling Calculations
```cpp
double calculate_fan_speed_from_layer_time(double layer_time, double target_time = 10.0) {
    // Adaptive fan speed based on layer time
    if (layer_time > target_time * 2.0) return 0.0;
    if (layer_time > target_time) return 100.0 * (1.0 - (layer_time - target_time) / target_time);
    return 100.0;
}
```

## Implementation Timeline

### Phase 1: Core Parameters (60 new parameters)
- **Week 1-2**: Advanced cooling system (25 parameters)
- **Week 3-4**: Motion dynamics optimization (20 parameters)
- **Week 5-6**: Quality and surface finishing (15 parameters)

### Phase 2: Material & Support (45 new parameters)
- **Week 7-8**: Material and extrusion control (25 parameters)
- **Week 9-10**: Advanced support structures (20 parameters)

### Phase 3: Advanced Features (40+ new parameters)
- **Week 11-12**: Advanced infill patterns (15 parameters)
- **Week 13-14**: Printer communication (15 parameters)
- **Week 15-16**: Expert features and optimization (10+ parameters)

## UI Organization Strategy

### Tiered Parameter System
1. **Basic Mode**: 40 essential parameters for beginners
2. **Standard Mode**: 120 parameters for experienced users
3. **Expert Mode**: All 200+ parameters for professionals

### Category-Based Organization
- **Quality Settings**: Layer heights, speeds, quality optimization
- **Material Properties**: Temperature, flow, material-specific settings
- **Support Structures**: Support generation, tree supports, interfaces
- **Advanced Features**: Ironing, vase mode, special effects
- **Machine Settings**: G-code, communication, calibration
- **Expert Tuning**: Advanced physics, optimization parameters

## Success Metrics

- **Parameter Count**: Achieve 200+ parameters by end of Phase 3
- **Quality Parity**: Match OrcaSlicer print quality on benchmark models
- **Performance**: Maintain or improve slicing speed with additional parameters
- **User Experience**: Clear parameter organization and validation
- **Compatibility**: Import/export settings from major slicers

## Risk Mitigation

- **Parameter Explosion**: Implement progressive disclosure (Basic/Standard/Expert modes)
- **Validation Complexity**: Build robust dependency and validation system
- **Performance Impact**: Optimize parameter storage and access patterns
- **User Overwhelm**: Design intuitive categorization and help system

## Conclusion

This parameter expansion plan will transform TurboSnail from a basic slicer with 95 parameters to a market-leading solution with 200+ parameters, achieving feature parity with established industry leaders while maintaining the simplicity and performance advantages that define the TurboSnail architecture.

The implementation follows a phased approach, prioritizing the most impactful parameters first and building a robust architecture that can scale to support future enhancements.