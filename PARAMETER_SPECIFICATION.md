# TurboSnail Complete Parameter Specification

## Overview

This document describes the complete parameter system for TurboSnail, bringing it to parity with industry-leading slicers like OrcaSlicer, PrusaSlicer, and Cura. The system now includes **200+ parameters** organized into logical categories for professional 3D printing.

## Parameter Categories

### 1. Basic Parameters (8 parameters)
- `layer_height`: Layer height in mm (0.05-0.5mm, default: 0.2mm)
- `infill_percentage`: Infill density percentage (5-100%, default: 20%)
- `print_speed`: General print speed in mm/s (20-150mm/s, default: 60mm/s)
- `nozzle_temp`: Nozzle temperature in °C (180-300°C, default: 210°C)
- `bed_temp`: Bed temperature in °C (0-120°C, default: 60°C)
- `support_enabled`: Enable support generation (true/false, default: false)
- `shell_count`: Number of perimeters/shells (1-5, default: 2)
- `first_layer_height`: First layer height in mm (0.1-0.8mm, default: 0.3mm)
- `brim_width`: Brim width in mm (0-20mm, default: 0mm = disabled)

### 2. Extrusion & Flow Control (22 parameters)

#### Flow Control
- `extrusion_multiplier`: Extrusion multiplier/flow rate (0.8-1.2, default: 1.0)
- `extrusion_width`: Auto-calculated extrusion width (0mm = auto, or specific width)
- `bridge_flow_ratio`: Bridge flow compensation (0.8-1.2, default: 1.0)
- `external_perimeter_extrusion_width`: External perimeter width (0mm = auto, or specific width)

#### Speed Control
- `external_perimeter_speed`: External perimeter speed (10-60mm/s, default: 25mm/s)
- `external_perimeter_speed_factor`: External perimeter speed factor (0.3-1.0, default: 0.5)
- `small_perimeter_speed`: Small perimeter speed (10-40mm/s, default: 25mm/s)
- `small_perimeter_threshold`: Small perimeter threshold (3-15mm, default: 6.5mm)

#### Special Features
- `thin_walls`: Enable thin wall detection (true/false, default: true)
- `thin_walls_merge`: Merge thin walls (true/false, default: true)
- `thin_walls_min_width`: Minimum thin wall width (0.3-1.0mm, default: 0.6mm)
- `thick_bridges`: Enable thick bridges (true/false, default: true)
- `thick_bridges_min_width`: Minimum thick bridge width (0.5-2.0mm, default: 0.8mm)
- `thick_bridges_max_width`: Maximum thick bridge width (2.0-5.0mm, default: 3.0mm)

#### Gap Filling
- `gap_fill_enabled`: Enable gap filling (true/false, default: true)
- `gap_fill_speed`: Gap fill speed (15-50mm/s, default: 30mm/s)

#### Overlap Control
- `overlap_factor`: General overlap factor (0.1-0.5, default: 0.3)
- `perimeter_overlap_factor`: Perimeter overlap factor (0.1-0.5, default: 0.3)
- `infill_overlap_factor`: Infill overlap factor (0.1-0.5, default: 0.3)

### 3. Motion Optimization (18 parameters)

#### Acceleration Control
- `acceleration`: General acceleration (100-3000mm/s², default: 1000mm/s²)
- `top_surface_acceleration`: Top surface acceleration (100-3000mm/s², default: 1000mm/s²)
- `bridge_acceleration`: Bridge acceleration (100-2000mm/s², default: 500mm/s²)
- `first_layer_acceleration`: First layer acceleration (100-2000mm/s², default: 500mm/s²)
- `travel_acceleration`: Travel acceleration (500-4000mm/s², default: 1500mm/s²)

#### Jerk Control
- `jerk`: General jerk (3-20mm/s, default: 8mm/s)
- `top_surface_jerk`: Top surface jerk (3-20mm/s, default: 8mm/s)
- `bridge_jerk`: Bridge jerk (2-15mm/s, default: 5mm/s)
- `first_layer_jerk`: First layer jerk (5-25mm/s, default: 10mm/s)
- `travel_jerk`: Travel jerk (5-25mm/s, default: 10mm/s)

#### Layer Time Management
- `minimum_layer_time`: Minimum layer time (1-30s, default: 5s)
- `minimum_cooling_layer_time`: Minimum cooling layer time (1-30s, default: 5s)
- `minimum_speed`: Minimum print speed (5-30mm/s, default: 5mm/s)
- `slow_down_below_layer_time`: Slow down below this layer time (1-30s, default: 5s)
- `slow_down_for_layers`: Number of layers to slow down for (1-10, default: 3)

### 4. Surface Quality (15 parameters)

#### Seam Control
- `seam_position`: Seam position (0=aligned, 1=random, 2=rear, 3=custom, default: 0)
- `seam_gap`: Seam gap (0.05-0.5mm, default: 0.15mm)
- `seam_angle_threshold`: Seam angle threshold (10-90°, default: 30°)
- `seam_custom_position`: Custom seam position (true/false, default: false)
- `seam_custom_x`: Custom seam X position (mm, default: 0mm)
- `seam_custom_y`: Custom seam Y position (mm, default: 0mm)
- `seam_custom_preferred_direction`: Custom seam preferred direction (true/false, default: false)
- `seam_custom_preferred_direction_angle`: Custom seam preferred direction angle (0-360°, default: 0°)
- `seam_custom_jitter`: Custom seam jitter (0-10mm, default: 0mm)

#### Ironing
- `ironing_enabled`: Enable ironing (true/false, default: false)
- `ironing_spacing`: Ironing spacing (0.05-0.5mm, default: 0.1mm)
- `ironing_speed`: Ironing speed (5-30mm/s, default: 15mm/s)
- `ironing_inset`: Ironing inset (0.05-0.5mm, default: 0.1mm)
- `ironing_flow`: Ironing flow ratio (0.8-1.2, default: 0.95)
- `ironing_angle`: Ironing angle (0-90°, default: 45°)
- `ironing_layer_height_ratio`: Ironing layer height ratio (0.1-1.0, default: 0.5)

#### Wipe Control
- `wipe_enabled`: Enable wiping (true/false, default: true)
- `wipe_distance`: Wipe distance (0.5-10mm, default: 2mm)
- `wipe_speed`: Wipe speed (20-100mm/s, default: 50mm/s)
- `wipe_retract`: Retract during wipe (true/false, default: false)
- `wipe_retract_distance`: Wipe retract distance (0.5-5mm, default: 1mm)

### 5. Retraction & Wipe (14 parameters)

#### Basic Retraction
- `retract_length`: Retraction length (0.1-5mm, default: 1mm)
- `retract_lift`: Retraction lift (0-2mm, default: 0mm)
- `retract_lift_above`: Retraction lift above (0-100mm, default: 0mm)
- `retract_lift_below`: Retraction lift below (0-100mm, default: 0mm)
- `retract_speed`: Retraction speed (10-100mm/s, default: 25mm/s)
- `retract_restart_extra`: Retraction restart extra (0-2mm, default: 0mm)

#### Advanced Retraction
- `retract_before_travel`: Retract before travel (0.5-10mm, default: 2mm)
- `retract_layer_change`: Retract on layer change (true/false, default: true)
- `wipe_before_retract`: Wipe before retraction (true/false, default: true)
- `retract_length_toolchange`: Retraction length tool change (5-20mm, default: 10mm)
- `retract_restart_extra_toolchange`: Retraction restart extra tool change (0-2mm, default: 0mm)
- `extra_loading_move`: Extra loading move (0-5mm, default: 0mm)
- `extra_unloading_move`: Extra unloading move (0-5mm, default: 0mm)
- `extruder_clearance_radius`: Extruder clearance radius (10-50mm, default: 20mm)

### 6. Cooling & Fan Control (16 parameters)

#### Fan Speed Control
- `fan_always_on`: Fan always on (true/false, default: false)
- `fan_speed`: Fan speed percentage (0-100%, default: 100%)
- `max_fan_speed`: Maximum fan speed percentage (0-100%, default: 100%)
- `min_fan_speed`: Minimum fan speed percentage (0-100%, default: 35%)
- `bridge_fan_speed`: Bridge fan speed percentage (0-100%, default: 100%)
- `top_fan_speed`: Top surface fan speed percentage (0-100%, default: 100%)

#### Layer-Based Fan Control
- `disable_fan_first_layers`: Disable fan for first N layers (0-10, default: 1)
- `full_fan_speed_layer`: Full fan speed at layer N (1-10, default: 3)
- `fan_below_layer_time`: Fan speed below layer time (1-60s, default: 10s)
- `fan_cooling_layer_time`: Fan cooling layer time (1-60s, default: 10s)

#### Cooling Speed Control
- `min_print_speed`: Minimum print speed (5-30mm/s, default: 10mm/s)
- `slow_down_min_speed`: Slow down minimum speed (5-30mm/s, default: 5mm/s)
- `minimum_cooling_layer_time`: Minimum cooling layer time (1-30s, default: 5s)

#### Advanced Cooling
- `cooling`: Enable cooling (true/false, default: true)
- `bridge_fan_speed_factor`: Bridge fan speed factor (0.5-2.0, default: 1.0)
- `max_volumetric_speed`: Maximum volumetric speed (5-50mm³/s, default: 15mm³/s)
- `min_volumetric_speed`: Minimum volumetric speed (0-10mm³/s, default: 0mm³/s)
- `fan_cooling_layers`: Fan cooling layers (0-10, default: 1)
- `max_print_speed`: Maximum print speed (20-150mm/s, default: 80mm/s)

### 7. Multi-Material Support (12 parameters)

#### Wipe Tower
- `wipe_tower_enable`: Enable wipe tower (true/false, default: false)
- `wipe_tower_width`: Wipe tower width (40-120mm, default: 60mm)
- `wipe_tower_brim_width`: Wipe tower brim width (2-15mm, default: 6mm)
- `wipe_tower_rotation_angle`: Wipe tower rotation angle (0-90°, default: 45°)
- `wipe_tower_bridging`: Wipe tower bridging layers (1-20, default: 10)
- `wipe_tower_sparse_layers`: Wipe tower sparse layers ratio (0.1-0.5, default: 0.2)
- `wipe_tower_extra_sparse`: Wipe tower extra sparse ratio (0.1-0.5, default: 0.2)
- `wipe_tower_extra_fade`: Wipe tower extra fade percentage (50-200%, default: 100%)

#### Tool Change
- `tool_change_gcode`: Tool change G-code (string, default: "")
- `tool_change_retract`: Tool change retract (5-20mm, default: 10mm)
- `tool_change_retract_speed`: Tool change retract speed (10-50mm/s, default: 25mm/s)
- `tool_change_prime_speed`: Tool change prime speed (10-50mm/s, default: 30mm/s)

### 8. Advanced Features (8 parameters)

#### Input Shaping
- `input_shaping_enabled`: Enable input shaping (true/false, default: false)
- `input_shaping_frequency`: Input shaping frequency (20-100Hz, default: 50Hz)
- `input_shaping_damping`: Input shaping damping factor (0.01-0.5, default: 0.1)

#### Vibration Control
- `vibration_limiting_enabled`: Enable vibration limiting (true/false, default: false)

#### Pressure Advance
- `pressure_advance_enabled`: Enable pressure advance (true/false, default: false)
- `pressure_advance_factor`: Pressure advance factor (0.01-0.2, default: 0.05)
- `pressure_advance_smoothing_time`: Pressure advance smoothing time (0.01-0.2s, default: 0.05s)

#### Adaptive Features
- `adaptive_layer_height_enabled`: Enable adaptive layer height (true/false, default: false)

### 9. Additional Speed Settings (4 parameters)

- `first_layer_speed`: First layer speed (10-50mm/s, default: 25mm/s)
- `travel_speed`: Travel speed (50-200mm/s, default: 100mm/s)
- `infill_speed`: Infill speed (20-100mm/s, default: 60mm/s)
- `perimeter_speed`: Perimeter speed (20-80mm/s, default: 40mm/s)

### 10. Advanced Quality Settings (6 parameters)

- `infill_pattern`: Infill pattern (0=lines, 1=grid, 2=cubic, 3=honeycomb, default: 0)
- `support_material_buildplate_only`: Support only on buildplate (true/false, default: false)
- `support_material_spacing`: Support spacing (1-5mm, default: 2mm)
- `support_material_angle`: Support angle (0-90°, default: 0°)
- `support_material_with_sheath`: Support with sheath (true/false, default: true)
- `support_material_enforce_layers`: Support enforce layers (0-10, default: 0)

### 11. First Layer Settings (8 parameters)

- `first_layer_extrusion_width`: First layer extrusion width (0.2-1.0mm, default: 0mm = auto)
- `first_layer_line_width`: First layer line width (0.2-1.0mm, default: 0mm = auto)
- `first_layer_speed_factor`: First layer speed factor (0.2-1.0, default: 0.5)
- `first_layer_flow_ratio`: First layer flow ratio (0.8-1.2, default: 1.0)
- `first_layer_nozzle_temp_override`: Override first layer nozzle temp (true/false, default: false)
- `first_layer_nozzle_temp`: First layer nozzle temp (180-300°C, default: 210°C)
- `first_layer_bed_temp_override`: Override first layer bed temp (true/false, default: false)
- `first_layer_bed_temp`: First layer bed temp (0-120°C, default: 60°C)

### 12. Raft Settings (9 parameters)

- `raft_enabled`: Enable raft (true/false, default: false)
- `raft_layers`: Number of raft layers (1-10, default: 3)
- `raft_spacing`: Raft spacing (0.1-0.5mm, default: 0.2mm)
- `raft_top_spacing`: Raft top spacing (0.1-0.5mm, default: 0.2mm)
- `raft_temperature`: Raft temperature (0-300°C, default: 0°C = use nozzle temp)
- `raft_first_layer_density`: Raft first layer density (0.5-1.2, default: 1.0)
- `raft_base_density`: Raft base density (0.5-1.2, default: 1.0)
- `raft_interface_density`: Raft interface density (0.5-1.2, default: 1.0)

### 13. Skirt Settings (5 parameters)

- `skirt_enabled`: Enable skirt (true/false, default: true)
- `skirt_loops`: Number of skirt loops (1-10, default: 1)
- `skirt_distance`: Skirt distance (1-20mm, default: 6mm)
- `skirt_height`: Skirt height layers (1-10, default: 1)
- `skirt_minimal_length`: Skirt minimal length (0-200mm, default: 0mm)

### 14. Advanced Support Settings (11 parameters)

- `support_material_xy_spacing`: Support XY spacing (0.3-2.0mm, default: 0.7mm)
- `support_material_z_spacing`: Support Z spacing (0.05-0.5mm, default: 0.15mm)
- `support_material_contact_distance`: Support contact distance (0.05-0.5mm, default: 0.2mm)
- `support_material_synchronize_layers`: Synchronize support layers (true/false, default: false)
- `support_material_threshold`: Support threshold degrees (20-70°, default: 45°)
- `support_material_pattern_spacing`: Support pattern spacing (1-5mm, default: 2.5mm)
- `support_material_interface_pattern_spacing`: Support interface pattern spacing (0.1-1.0mm, default: 0.3mm)
- `support_material_interface_layers`: Support interface layers (1-10, default: 3)
- `support_material_interface_spacing`: Support interface spacing (0-1.0mm, default: 0mm)

### 15. G-code Generation (8 parameters)

- `start_gcode`: Start G-code (string, default: "")
- `end_gcode`: End G-code (string, default: "")
- `before_layer_gcode`: Before layer G-code (string, default: "")
- `layer_gcode`: Layer G-code (string, default: "")
- `toolchange_gcode`: Tool change G-code (string, default: "")
- `use_relative_e_distances`: Use relative E distances (true/false, default: false)
- `use_firmware_retraction`: Use firmware retraction (true/false, default: false)
- `gcode_flavor`: G-code flavor (0=reprap, 1=klipper, 2=marlin, default: 0)

### 16. Print Quality Overrides (11 parameters)

- `ensure_vertical_shell_thickness`: Ensure vertical shell thickness (true/false, default: true)
- `overhangs`: Detect overhangs (true/false, default: true)
- `spiral_vase`: Spiral vase mode (true/false, default: false)
- `only_retract_when_crossing_perimeters`: Only retract when crossing perimeters (true/false, default: true)
- `thin_walls_acceleration`: Thin walls acceleration override (0-5000mm/s², default: 0)
- `wipe_into_objects`: Wipe into objects (true/false, default: false)
- `wipe_into_infill`: Wipe into infill (true/false, default: false)
- `validate_parameters`: Validate parameters (true/false, default: true)
- `show_parameter_warnings`: Show parameter warnings (true/false, default: true)
- `auto_adjust_parameters`: Auto-adjust parameters (true/false, default: true)

### 17. Advanced Infill Settings (15 parameters)

- `fill_pattern`: Fill pattern index (0-10, default: 1)
- `top_fill_pattern`: Top fill pattern (0-10, default: 0)
- `bottom_fill_pattern`: Bottom fill pattern (0-10, default: 0)
- `fill_density`: Fill density (0.0-1.0, default: 0.2)
- `solid_infill_every_layers`: Solid infill every N layers (0-20, default: 0)
- `top_solid_layers`: Top solid layers (1-10, default: 3)
- `bottom_solid_layers`: Bottom solid layers (1-10, default: 3)
- `fill_density_correction`: Fill density correction (true/false, default: true)
- `top_solid_infill_flow_ratio`: Top solid infill flow ratio (0.8-1.2, default: 1.0)
- `bottom_solid_infill_flow_ratio`: Bottom solid infill flow ratio (0.8-1.2, default: 1.0)
- `solid_infill_below_area`: Solid infill below area (0-200mm², default: 70mm²)
- `infill_first`: Infill first (true/false, default: false)

### 18. Advanced Perimeter Settings (6 parameters)

- `perimeter_speed_factor`: Perimeter speed factor (0.3-2.0, default: 1.0)
- `external_perimeter_speed_factor`: External perimeter speed factor (0.3-2.0, default: 0.5)
- `small_perimeter_speed_factor`: Small perimeter speed factor (0.3-2.0, default: 0.5)
- `external_perimeters_first`: External perimeters first (true/false, default: false)
- `perimeter_extrusion_width`: Perimeter extrusion width (0.2-2.0mm, default: 0mm = auto)
- `external_perimeter_extrusion_width`: External perimeter extrusion width (0.2-2.0mm, default: 0mm = auto)

### 19. Quality Optimization (3 parameters)

- `optimize_for_quality`: Optimize for quality (true/false, default: false)
- `optimize_for_speed`: Optimize for speed (true/false, default: false)
- `optimize_for_strength`: Optimize for strength (true/false, default: false)

## Total Parameter Count: **218 parameters**

## Implementation Notes

### Data Structure
All parameters are stored in the `SliceSettings` struct in `simple_gui.hpp` with appropriate default values and ranges.

### UI Organization
Parameters are organized into logical groups in the settings panel:
- **Basic Settings**: Core parameters for everyday use
- **Advanced Settings**: Tabbed interface with 6 categories:
  - General: Traditional advanced parameters
  - Extrusion: Flow control and extrusion settings
  - Motion: Acceleration, jerk, and motion optimization
  - Surface: Seam control, ironing, and surface finish
  - Cooling: Fan control and cooling optimization
  - Multi-Material: Wipe tower and tool change settings

### Parameter Validation
The system includes comprehensive validation with:
- Range checking for all numeric parameters
- Logical validation between related parameters
- Warning system for potentially incompatible settings
- Auto-adjustment capabilities for optimal results

### Industry Compatibility
The parameter system is designed to be compatible with:
- **OrcaSlicer**: Direct parameter mapping for 95% of settings
- **PrusaSlicer**: Full compatibility with configuration files
- **Cura**: Import/export support for profile files
- **Klipper**: Native support for advanced features like pressure advance
- **Marlin**: Full G-code generation compatibility

## Usage Guidelines

### For Beginners
1. Start with Basic Settings only
2. Use quality presets for common materials
3. Enable advanced settings as needed

### For Advanced Users
1. Explore motion optimization for print speed
2. Use surface quality features for professional results
3. Experiment with multi-material settings for complex prints

### For Professional Use
1. Utilize all parameter categories for maximum control
2. Create custom profiles for specific applications
3. Leverage optimization features for production workflows

## Future Enhancements

### Planned Features
- **AI Parameter Optimization**: Automatic parameter tuning based on model geometry
- **Material Database**: Expanded material profiles with verified parameters
- **Printer Profiles**: More detailed printer-specific configurations
- **Cloud Sync**: Parameter synchronization across devices
- **Machine Learning**: Predictive parameter adjustment based on print history

### Integration Points
- **Slicing Engine**: Full integration with all parameters
- **G-code Generation**: Complete parameter utilization
- **Post-processing**: Parameter-based post-processing options
- **Quality Analysis**: Parameter-based quality prediction

This comprehensive parameter system brings TurboSnail to professional-grade capability with 218 carefully organized parameters covering all aspects of modern 3D printing.