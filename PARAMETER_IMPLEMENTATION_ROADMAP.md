# TurboSnail Parameter Implementation Roadmap
## Phase-by-Phase Execution Plan for 200+ Parameter Expansion

### Overview
This roadmap provides a detailed implementation plan for expanding TurboSnail from 95 to 200+ parameters, achieving market parity with OrcaSlicer, PrusaSlicer, and Cura.

## Current Status
- **Parameters**: 95 implemented
- **Target**: 200+ parameters
- **Gap**: 105+ parameters needed
- **Timeline**: 16 weeks (4 phases)

---

## Phase 1: Core Parameters (Weeks 1-6)
**Target**: +60 new parameters (Total: 155)

### Week 1-2: Advanced Cooling System (25 parameters)
**Priority**: HIGH - Critical for print quality

**1.1 Fan Speed Curves & Control (12 parameters)**
```cpp
// File: config/gcode/advanced_cooling.hpp
struct AdvancedCooling {
    // Layer-based fan control
    double fan_speed_layer_0 = 0.0;          // Layer 0 fan speed (%)
    int fan_speed_full_at_layer = 3;         // Layer to reach full speed
    double fan_speed_cooling_fan_speed = 100.0; // Dedicated cooling speed

    // Feature-specific multipliers
    double fan_speed_bridge_fan_speed_percent = 100.0;  // Bridge speed multiplier
    double fan_speed_overhang_fan_speed_percent = 100.0; // Overhang multiplier
    double fan_speed_top_fan_speed_percent = 100.0;     // Top surface multiplier

    // System fan controls
    double fan_speed_enclosure_fan = 0.0;      // Enclosure fan speed
    double fan_speed_part_cooling_fan_min = 35.0;  // Part cooling minimum
    double fan_speed_part_cooling_fan_max = 100.0; // Part cooling maximum

    // Advanced cooling thresholds
    double cooling_min_layer_time_fan_speed_max = 100.0; // Max speed at min time
    bool cooling_enable_cooling_fan = true;      // Enable part cooling
    double cooling_min_print_speed = 15.0;       // Min speed for cooling
    double cooling_max_print_speed = 80.0;       // Max speed for cooling
};
```

**1.2 Temperature Management (8 parameters)**
```cpp
struct TemperatureManagement {
    // Temperature transitions
    double temperature_nozzle_initial = 210.0;    // Initial nozzle temp
    double temperature_nozzle_final = 210.0;      // Final nozzle temp
    double temperature_bed_initial = 60.0;       // Initial bed temp
    double temperature_bed_final = 60.0;         // Final bed temp

    // Multi-extruder temperatures
    double temperature_standby = 180.0;          // Standby temperature
    double temperature_wipe_tower = 200.0;        // Wipe tower temperature
    double temperature_purge_tower = 200.0;        // Purge tower temperature
    double temperature_chamber = 0.0;             // Chamber temperature
};
```

**1.3 Cooling Thresholds & Overrides (5 parameters)**
```cpp
struct CoolingThresholds {
    double cooling_threshold_layer_time = 60.0;   // Layer time threshold
    double cooling_fan_full_layer = 3.0;          // Layer for full cooling
    bool cooling_enable_retraction_cooling = true; // Retraction cooling
    double cooling_minimum_extrusion_rate = 0.1;  // Min extrusion for cooling
    bool cooling_enable_if_extrusion_restarts = true; // Cooling on restart
};
```

### Week 3-4: Motion Dynamics Optimization (20 parameters)
**Priority**: HIGH - Essential for print quality and machine safety

**2.1 Jerk & Pressure Advance (8 parameters)**
```cpp
struct AdvancedMotion {
    // Pressure advance for better extrusion control
    double jerk_pressure_advance = 0.0;          // Pressure advance factor
    double jerk_pressure_advance_smooth_time = 0.08; // Smoothing time

    // Feature-specific jerk control
    double jerk_outer_wall_jerk = 8.0;           // Outer wall jerk
    double jerk_inner_wall_jerk = 10.0;          // Inner wall jerk
    double jerk_infill_jerk = 12.0;              // Infill jerk
    double jerk_support_jerk = 15.0;             // Support jerk
    double jerk_travel_jerk = 10.0;               // Travel jerk
    double jerk_minimum_extruding_jerk = 5.0;     // Minimum extruding jerk
};
```

**2.2 Acceleration Profiles (7 parameters)**
```cpp
struct AccelerationProfiles {
    // Feature-specific acceleration
    double acceleration_outer_wall = 1000.0;      // Outer wall acceleration
    double acceleration_inner_wall = 2000.0;      // Inner wall acceleration
    double acceleration_infill = 3000.0;         // Infill acceleration
    double acceleration_top_surface = 1500.0;     // Top surface acceleration
    double acceleration_support = 2500.0;        // Support acceleration
    double acceleration_travel = 3000.0;         // Travel acceleration
    double acceleration_first_layer = 500.0;     // First layer acceleration
};
```

**2.3 Vibration Compensation (5 parameters)**
```cpp
struct VibrationControl {
    double vibration_limit = 25.0;                // Frequency limit
    double vibration_damping_factor = 0.8;       // Damping factor
    double resonance_frequency = 40.0;            // Machine resonance
    bool input_shaping = false;                   // Input shaping enable
    int smoothing_iterations = 3;                 // Smoothing iterations
};
```

### Week 5-6: Quality & Surface Finishing (15 parameters)
**Priority**: MEDIUM - Professional-grade surface quality

**3.1 Advanced Ironing (10 parameters)**
```cpp
struct AdvancedIroning {
    bool ironing_enabled = false;                // Enable ironing
    double ironing_flow = 0.95;                  // Ironing flow rate
    double ironing_inset = 0.0;                  // Inset distance
    double ironing_angle = 45.0;                 // Pattern angle
    bool ironing_only_on_top_surfaces = true;    // Top surfaces only
    std::string ironing_pattern = "rectilinear"; // Pattern type
    double ironing_speed = 15.0;                 // Ironing speed
    double ironing_spacing = 0.1;                // Line spacing
    double ironing_layer_height = 0.1;           // Layer height
    bool ironing_monotonic = true;               // Monotonic ironing
};
```

**3.2 Layer Bonding Quality (5 parameters)**
```cpp
struct LayerBonding {
    double layer_overlap = 0.15;                 // Layer overlap percentage
    bool layer_seam_external_perimeters_only = true; // External perimeters only
    double layer_seam_gap = 0.1;                 // Seam gap distance
    bool layer_seam_stitch = true;               // Seam stitching
    bool layer_seam_hide_seam = false;            // Hide seam location
};
```

---

## Phase 2: Material & Support Systems (Weeks 7-10)
**Target**: +45 new parameters (Total: 200)

### Week 7-8: Material & Extrusion Control (25 parameters)
**Priority**: HIGH - Critical for material-specific quality

**4.1 Pressure Advance & Linear Advance (8 parameters)**
```cpp
struct AdvancedExtrusion {
    // Pressure advance control
    double extruder_pressure_advance = 0.0;      // Pressure advance factor
    double extruder_pressure_advance_smooth_time = 0.08; // Smoothing time
    double extruder_linear_advance_factor = 0.0; // Linear advance factor
    double extruder_linear_advance_max = 0.2;    // Maximum linear advance

    // Wipe control
    bool extruder_retract_before_wipe = true;    // Retract before wipe
    double extruder_wipe_distance = 2.0;         // Wipe distance
    double extruder_wipe_speed = 30.0;           // Wipe speed
    double extruder_extra_unload = 0.0;          // Extra unload distance
};
```

**4.2 Advanced Retraction (10 parameters)**
```cpp
struct AdvancedRetraction {
    double retraction_minimum_travel = 2.0;      // Minimum travel for retraction
    bool retraction_retract_on_layer_change = true; // Layer change retraction
    bool retraction_wipe_before_retract = false;  // Wipe before retract
    double retraction_retract_length_before_travel = 1.0; // Travel retraction length
    double retraction_retract_restart_extra = 0.0; // Restart extra distance
    double retraction_retract_restart_extra_toolchange = 0.0; // Toolchange restart extra
    double retraction_retract_lift_before_travel = 0.0; // Travel Z-lift
    double retraction_retract_lift_above = 0.0; // Z-lift above height
    double retraction_retract_lift_below = 0.0; // Z-lift below height
    bool retraction_retract_lift_enforce = false; // Enforce Z-lift
};
```

**4.3 Material Flow Control (7 parameters)**
```cpp
struct MaterialFlow {
    double extruder_multiplier = 1.0;            // Extrusion multiplier
    double extruder_filament_diameter = 1.75;     // Filament diameter
    double extruder_filament_density = 1.24;      // Filament density
    double extruder_volumetric_extrusion_limit = 15.0; // Volumetric limit
    double extruder_extrusion_width = 0.4;        // Default extrusion width
    double extruder_extrusion_width_top = 0.4;    // Top surface width
    double extruder_extrusion_width_bottom = 0.4; // Bottom surface width
};
```

### Week 9-10: Advanced Support Structures (20 parameters)
**Priority**: HIGH - Essential for complex geometries

**5.1 Tree Support Configuration (10 parameters)**
```cpp
struct TreeSupportAdvanced {
    double support_tree_angle = 40.0;            // Tree support angle
    double support_tree_branch_diameter = 2.0;    // Branch diameter
    double support_tree_branch_diameter_angle = 5.0; // Diameter angle scaling
    double support_tree_branch_diameter_double_height = 1.0; // Double height scaling
    double support_tree_tip_diameter = 0.4;       // Tip diameter
    double support_tree_branch_distance = 1.0;    // Branch spacing
    double support_tree_branch_distance_angle = 2.0; // Distance angle scaling
    double support_tree_tip_distance = 0.5;       // Tip spacing
    bool support_tree_prefer_branching = true;    // Prefer branching strategy
    double support_tree_prefer_tree = 1.0;        // Tree preference weight
};
```

**5.2 Support Interface Optimization (6 parameters)**
```cpp
struct SupportInterfaceAdvanced {
    double support_interface_pattern_spacing = 0.2; // Interface pattern spacing
    double support_interface_fan_speed = 100.0;    // Interface fan speed
    bool support_interface_with_holes = false;     // Interface with holes
    double support_interface_skip_height = 0.2;    // Skip height
    double support_interface_skip_margin = 0.5;    // Skip margin
    int support_interface_loops = 0;               // Interface loop count
};
```

**5.3 Support Removal & Quality (4 parameters)**
```cpp
struct SupportQuality {
    bool support_remove_small_overhangs = false;  // Remove small overhangs
    double support_small_overhang_threshold = 0.5; // Small overhang threshold
    bool support_use_small_overhangs = true;      // Use small overhangs
    double support_small_overhang_angle_threshold = 30.0; // Small overhang angle
};
```

---

## Phase 3: Advanced Features (Weeks 11-14)
**Target**: +40 new parameters (Total: 240)

### Week 11-12: Advanced Infill Patterns (15 parameters)
**Priority**: MEDIUM - Performance and quality optimization

**6.1 Pattern-Specific Settings (8 parameters)**
```cpp
struct AdvancedInfill {
    double infill_pattern_spacing = 2.0;         // Pattern spacing
    double infill_pattern_angle = 45.0;          // Pattern angle
    bool infill_pattern_outline = true;          // Pattern outline
    bool infill_pattern_connect_infill_lines = true; // Connect lines
    bool infill_pattern_fill_gaps = true;        // Fill gaps
    double infill_pattern_overlap = 0.1;         // Pattern overlap
    double infill_pattern_density_multiplier = 1.0; // Density multiplier
    double infill_pattern_speed_multiplier = 1.0;  // Speed multiplier
};
```

**6.2 Multi-Density Infill (4 parameters)**
```cpp
struct MultiDensityInfill {
    double infill_density_min = 0.05;            // Minimum density
    double infill_density_max = 0.4;              // Maximum density
    double infill_density_transition = 0.1;       // Density transition
    int infill_density_layers = 10;               // Density layer count
};
```

**6.3 Infill Optimization (3 parameters)**
```cpp
struct InfillOptimization {
    double infill_anchor = 2.5;                   // Anchor infill
    double infill_anchor_max = 10.0;             // Maximum anchor distance
    int infill_every_layers = 1;                  // Every N layers
};
```

### Week 13-14: Printer Communication (15 parameters)
**Priority**: MEDIUM - Machine compatibility and customization

**7.1 G-code Customization (8 parameters)**
```cpp
struct GCodeCustomization {
    std::string gcode_flavor = "marlin";          // G-code flavor
    std::string gcode_start_gcode = "";           // Start G-code
    std::string gcode_end_gcode = "";             // End G-code
    std::string gcode_before_layer_change_gcode = ""; // Before layer change
    std::string gcode_layer_change_gcode = "";    // Layer change G-code
    std::string gcode_tool_change_gcode = "";     // Tool change G-code
    std::string gcode_between_objects_gcode = ""; // Between objects G-code
    std::string gcode_color_change_gcode = "";    // Color change G-code
};
```

**7.2 Machine-Specific Commands (7 parameters)**
```cpp
struct MachineLimits {
    double machine_max_acceleration_e = 1000.0;   // Extruder acceleration
    double machine_max_acceleration_extruding = 2000.0; // Extruding acceleration
    double machine_max_acceleration_retracting = 3000.0; // Retracting acceleration
    double machine_max_speed_e = 50.0;            // Extruder speed
    double machine_max_speed_x = 200.0;           // X-axis speed
    double machine_max_speed_y = 200.0;           // Y-axis speed
    double machine_max_speed_z = 10.0;            // Z-axis speed
    bool machine_use_firmware_retraction = false; // Firmware retraction
};
```

---

## Phase 4: Expert Features & Optimization (Weeks 15-16)
**Target**: +15+ new parameters (Total: 255+)

### Week 15-16: Expert Features & Optimization (15+ parameters)
**Priority**: LOW - Advanced user features

**8.1 Overhang Speed Control (8 parameters)**
```cpp
struct OverhangControl {
    bool overhang_speed_manual = false;           // Manual overhang speed control
    double overhang_threshold_for_speed = 45.0;   // Speed threshold angle
    double overhang_threshold_for_fan = 45.0;     // Fan threshold angle
    bool overhang_reverse = false;                // Reverse overhang direction
    double overhang_reverse_threshold = 45.0;    // Reverse threshold angle
    int overhang_reverse_every_layers = 1;        // Reverse every N layers
    double overhang_reverse_perimeter_min = 2.0;  // Minimum perimeter for reverse
    int overhang_reverse_bridge_count = 3;        // Bridge count for reverse
};
```

**8.2 Seam Control (4 parameters)**
```cpp
struct SeamControl {
    double layer_seam_angle_cost = 1.0;          // Seam angle cost
    std::string layer_seam_preferred_direction = ""; // Preferred direction
    double layer_seam_jitter = 0.0;               // Seam jitter amount
    bool layer_seam_randomize = false;            // Random seam placement
};
```

**8.3 Advanced Features (3+ parameters)**
```cpp
struct AdvancedFeatures {
    bool enable_arachne = false;                  // Arachne engine
    double arachne_wall_splitting_threshold = 1.0; // Wall splitting threshold
    bool enable_variable_layer_height = false;    // Variable layer height
    // ... additional expert features as needed
};
```

---

## Implementation Strategy

### Step 1: Parameter Definition (Each parameter set)
1. **Create parameter definition file** (`config/advanced/parameter_category.hpp`)
2. **Define parameter structures** with proper types and defaults
3. **Add physics-based calculators** for automatic value computation
4. **Implement validation rules** and dependencies
5. **Add UI metadata** (display names, descriptions, categories)

### Step 2: Integration with Existing System
1. **Update PrintConfig structure** to include new parameter groups
2. **Modify ConfigManager** to handle new parameter persistence
3. **Update validation system** for new parameter constraints
4. **Integrate with existing parameter registry**
5. **Add to serialization/deserialization**

### Step 3: UI Integration
1. **Create parameter panels** for each category
2. **Add to tabbed interface** system
3. **Implement progressive disclosure** (Basic/Standard/Expert)
4. **Add help tooltips** and parameter descriptions
5. **Integrate with preset system**

### Step 4: Testing & Validation
1. **Unit tests** for parameter validation
2. **Integration tests** with slicing pipeline
3. **Performance testing** to ensure no slowdown
4. **Cross-platform testing** for consistency
5. **User acceptance testing** for usability

---

## Success Metrics

### Technical Metrics
- **Parameter Count**: 200+ parameters implemented
- **Validation**: 100% parameter validation coverage
- **Dependencies**: All dependencies resolved and tested
- **Performance**: <5% performance impact from parameter expansion
- **Memory**: <10% memory increase from parameter system

### Quality Metrics
- **Print Quality**: Match OrcaSlicer on benchmark prints
- **Compatibility**: Import/export from major slicers
- **Stability**: No crashes from parameter combinations
- **Usability**: Clear parameter organization and help

### User Experience Metrics
- **Learning Curve**: New users can start with 40 basic parameters
- **Expert Access**: All 200+ parameters available in expert mode
- **Discoverability**: Search functionality for parameter discovery
- **Presets**: Quality presets for common use cases

---

## Risk Mitigation

### Technical Risks
- **Parameter Explosion**: Progressive disclosure (Basic/Standard/Expert modes)
- **Validation Complexity**: Robust dependency system with clear error messages
- **Performance Impact**: Efficient storage and access patterns
- **Memory Usage**: Optimized parameter registry design

### User Experience Risks
- **Parameter Overwhelm**: Clear categorization and progressive disclosure
- **Discovery Issues**: Comprehensive search and filtering system
- **Compatibility**: Import/export from existing slicer configurations
- **Learning Curve**: Comprehensive documentation and tooltips

### Development Risks
- **Timeline Slippage**: Phased approach with clear milestones
- **Quality Issues**: Comprehensive testing at each phase
- **Integration Complexity**: Modular design with clear interfaces
- **Documentation**: Inline documentation and external guides

---

## Conclusion

This implementation roadmap provides a clear, structured approach to expanding TurboSnail's parameter system from 95 to 200+ parameters. The phased approach ensures that the most critical parameters are implemented first, with each phase building upon the previous one.

The architecture is designed to be scalable, maintainable, and user-friendly, ensuring that TurboSnail can compete effectively with established market leaders while maintaining its performance and usability advantages.

By following this roadmap, TurboSnail will achieve full market parity with OrcaSlicer, PrusaSlicer, and Cura while establishing itself as a leader in parameter management and user experience design.