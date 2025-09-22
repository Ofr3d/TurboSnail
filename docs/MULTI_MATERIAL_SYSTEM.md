# TurboSnail Multi-Material System Documentation

## Overview

The TurboSnail Multi-Material System provides industrial-grade multi-material 3D printing capabilities with advanced optimization, waste reduction, and comprehensive printer integration. This system supports modern multi-material printers including Bambu Lab AMS, Prusa MMU, and generic multi-tool systems.

## System Architecture

### Core Components

1. **Multi-Material Mesh Representation** (`engine/multimat/multi_material_mesh.hpp`)
   - Per-face and per-object material assignments
   - Tool configuration and mapping
   - Material palette and spool management
   - Gradient and blended material support

2. **Tool Change Optimization** (`engine/multimat/tool_change_optimizer.hpp`)
   - Advanced optimization algorithms
   - Purge tower generation and placement
   - Wipe and prime mechanism optimization
   - Temperature scheduling and management

3. **Multi-Material G-code Generation** (`output/multi_material_gcode_generator.hpp`)
   - Printer-specific G-code generation
   - Tool change command generation
   - Material usage tracking and analysis
   - Advanced optimization integration

4. **Printer Integration** (`output/printer_multi_material_integration.hpp`)
   - Bambu Lab AMS integration
   - Prusa MMU integration
   - Generic multi-tool printer support
   - Real-time monitoring and control

## Key Features

### 1. Advanced Material Assignment

#### Per-Face Material Assignment
```cpp
// Assign material to individual faces
MaterialAssignmentManager assignment_manager;
assignment_manager.assign_material_to_face(face_index, "PLA Basic");
assignment_manager.assign_material_to_face(face_index + 1, "PETG Basic");
```

#### Per-Object Material Assignment
```cpp
// Assign material to entire objects
assignment_manager.assign_material_to_object("object_1", "ABS Basic");
assignment_manager.assign_material_to_object("object_2", "TPU Flexible");
```

#### Gradient Material Assignment
```cpp
// Create smooth material transitions
assignment_manager.create_gradient_assignment(start_face, end_face, "PLA", "PETG");
```

### 2. Material Palette Management

#### Spool Management
```cpp
MaterialPaletteManager palette_manager;

// Add material spools
MaterialSpool spool;
spool.spool_id = "spool_001";
spool.material_name = "PLA Basic";
spool.material_type = "PLA";
spool.filament_diameter = 1.75;
spool.remaining_length = 1000000; // 1km
palette_manager.add_spool(spool);

// Assign spools to tools
palette_manager.assign_spool_to_tool("spool_001", 0);
```

#### Inventory Management
```cpp
// Check filament levels
auto available_spools = palette_manager.get_available_spools();
for (auto* spool : available_spools) {
    double usage_percentage = spool->get_usage_percentage();
    if (usage_percentage < 10.0) {
        // Low filament warning
    }
}

// Get optimization recommendations
auto recommendations = palette_manager.get_recommended_replacements();
```

### 3. Tool Change Optimization

#### Optimization Strategies
```cpp
ToolChangeOptimizer optimizer;

// Configure optimization strategy
optimizer.set_optimization_strategy(
    ToolChangeOptimizer::OptimizationStrategy::BALANCED
);

// Optimize material sequence
std::vector<int> materials = {0, 1, 2, 3};
MaterialSequence sequence = optimizer.optimize_material_sequence(
    materials, mesh, layer_heights
);
```

#### Purge Tower Configuration
```cpp
PurgeTowerConfig purge_config;
purge_config.enabled = true;
purge_config.strategy = PurgeTowerConfig::PurgeStrategy::ADAPTIVE_VOLUME;
purge_config.base_purge_volume = 50.0; // mm³
purge_config.enable_infill_optimization = true;
purge_config.enable_hollow_core = true;
```

#### Wipe and Prime Configuration
```cpp
WipePrimeConfig wipe_config;
wipe_config.enable_wipe = true;
wipe_config.wipe_distance = 15.0; // mm
wipe_config.enable_prime = true;
wipe_config.prime_volume = 25.0; // mm³
```

### 4. Multi-Material G-code Generation

#### Basic Multi-Material G-code
```cpp
MultiMaterialGCodeGenerator generator;

MultiMaterialGCodeSettings settings;
settings.enable_multi_material = true;
settings.max_tools = 4;
settings.enable_purge_tower = true;

// Generate G-code
MultiMaterialGCodeResult result = generator.generate_multi_material_gcode(
    layer_contours, layer_heights, mesh, settings
);
```

#### Printer-Specific G-code
```cpp
// Bambu Lab AMS
auto bambu_result = generator.generate_bambu_ams_gcode(
    layer_contours, layer_heights, mesh, settings
);

// Prusa MMU
auto prusa_result = generator.generate_prusa_mmu_gcode(
    layer_contours, layer_heights, mesh, settings
);
```

### 5. Printer Integration

#### Bambu Lab AMS Integration
```cpp
BambuAMSInterface bambu_interface;

// Connect to printer
PrinterMMConfig bambu_config;
bambu_config.printer_name = "Bambu Lab P1S";
bambu_config.capability = MultiMaterialCapability::AMS_COMPATIBLE;
bambu_config.ams_config = std::make_unique<PrinterMMConfig::AMSSpecific>();
bambu_config.ams_config->ams_slots = 4;

if (bambu_interface.connect(bambu_config)) {
    // Manage AMS
    bambu_interface.select_ams_slot(0);
    bambu_interface.get_ams_status();
    bambu_interface.calibrate_ams();

    // Print control
    bambu_interface.start_print("output.gcode");
}
```

#### Prusa MMU Integration
```cpp
PrusaMMUInterface prusa_interface;

// Connect to printer
PrinterMMConfig prusa_config;
prusa_config.printer_name = "Prusa MK4 MMU";
prusa_config.capability = MultiMaterialCapability::MMU_COMPATIBLE;
prusa_config.mmu_config = std::make_unique<PrinterMMConfig::MMUSpecific>();
prusa_config.mmu_config->mmu_tools = 5;

if (prusa_interface.connect(prusa_config)) {
    // Manage MMU
    prusa_interface.select_mmu_tool(0);
    prusa_interface.load_filament(0);
    prusa_interface.get_mmu_status();

    // Print control
    prusa_interface.start_print("output.gcode");
}
```

## Advanced Features

### 1. Smart Tool Change Optimization

The system uses advanced algorithms to optimize tool changes:

- **Traveling Salesman Problem (TSP) Optimization**: Minimizes tool changes using TSP algorithms
- **Material Compatibility Analysis**: Considers material transition costs
- **Layer-Aware Optimization**: Groups materials by layer requirements
- **Geometry-Aware Placement**: Optimizes purge tower placement based on model geometry

### 2. Adaptive Purging

The system intelligently manages purge volumes:

```cpp
// Material-specific purge volumes
std::map<std::pair<std::string, std::string>, double> transition_purge_multipliers = {
    {{"PLA", "PETG"}, 1.2},    // 20% more purge for PLA->PETG
    {{"PLA", "ABS"}, 1.5},     // 50% more purge for PLA->ABS
    {{"PETG", "ABS"}, 1.3},    // 30% more purge for PETG->ABS
};
```

### 3. Temperature Management

Advanced temperature scheduling:

```cpp
TemperatureManager temp_manager;
temp_manager.enable_preheat = true;
temp_manager.preheat_lead_time = 30.0; // seconds
temp_manager.max_temperature_gradient = 2.0; // °C/second

// Automatic temperature scheduling
std::vector<TemperatureChange> schedule = optimizer.optimize_temperature_schedule(
    tool_changes, material_temperatures
);
```

### 4. Waste Reduction

The system implements multiple waste reduction strategies:

- **Minimal Purge Strategy**: Minimizes purge volumes
- **Hollow Core Purge Tower**: Reduces material usage
- **Adaptive Purging**: Adjusts purge volume based on material differences
- **Smart Tool Ordering**: Minimizes transitions between incompatible materials

## Performance Metrics

The system provides comprehensive performance analysis:

```cpp
// Material efficiency analysis
auto efficiency = analyze_material_efficiency(result);
double total_efficiency = efficiency["total_material_efficiency"];
double waste_percentage = efficiency["waste_percentage"];

// Tool change analysis
double change_percentage = result.tool_change_percentage;
double avg_change_time = result.average_tool_change_time;

// Print time analysis
double print_time = result.estimated_print_time;
double change_time = result.total_tool_change_time;
```

## Integration with Existing Systems

### Material Profile Integration

The multi-material system integrates seamlessly with the existing material profile system:

```cpp
// Use existing material profiles
config::MaterialProfile pla_profile = config::MaterialProfileManager::get_material_profile("PLA Basic", "PLA");

// Apply multi-material settings
MultiMaterialGCodeSettings settings;
settings.material_profiles[0] = pla_profile;
settings.tool_temperatures[0] = pla_profile.thermal.nozzle_temperature;
```

### Print Configuration Integration

```cpp
// Extend existing print configuration
PrintConfig print_config;
print_config.selected_material_profile = "PLA Basic";
print_config.auto_sync_material_profile = true;

// Multi-material extension
MultiMaterialGCodeSettings mm_settings;
mm_settings.enable_multi_material = true;
mm_settings.optimization_strategy = ToolChangeOptimizer::OptimizationStrategy::BALANCED;
```

## Supported Printers

### Bambu Lab Printers
- **P1S**: Full AMS support with 4-material capability
- **X1C**: Advanced AMS support with humidity monitoring
- **A1 Mini**: Basic multi-material support

### Prusa Printers
- **MK4 MMU**: Full MMU3S support
- **XL**: 5-tool multi-material support
- **i3 MK3S+:** MMU2S support

### Generic Printers
- **Any multi-tool printer**: Basic multi-material support
- **Custom configurations**: Configurable tool mapping

## Configuration Options

### Global Settings
```cpp
// Enable multi-material features
settings.enable_multi_material = true;
settings.max_tools = 4;

// Optimization settings
settings.enable_smart_tool_change_optimization = true;
settings.enable_adaptive_purging = true;
settings.enable_temperature_optimization = true;
```

### Purge Tower Settings
```cpp
settings.purge_tower_config.strategy = PurgeTowerConfig::PurgeStrategy::ADAPTIVE_VOLUME;
settings.purge_tower_config.base_purge_volume = 50.0;
settings.purge_tower_config.enable_infill_optimization = true;
settings.purge_tower_config.enable_hollow_core = true;
```

### Printer-Specific Settings
```cpp
// Bambu Lab AMS
settings.ams_settings.enable_ams_commands = true;
settings.ams_settings.ams_slots = 4;
settings.ams_settings.enable_filament_runout_sensor = true;

// Prusa MMU
settings.mmu_settings.enable_mmu_commands = true;
settings.mmu_settings.mmu_tools = 5;
settings.mmu_settings.enable_bowden_length_compensation = true;
```

## Best Practices

### 1. Material Selection
- Choose compatible materials for multi-material printing
- Consider temperature compatibility between materials
- Use materials with similar bed adhesion requirements

### 2. Tool Optimization
- Use the BALANCED optimization strategy for most prints
- Consider MINIMAL_PURGE for expensive materials
- Use QUALITY_PRIORITY for critical prints

### 3. Purge Tower Configuration
- Enable hollow core for material savings
- Use adaptive purging for optimal waste reduction
- Position purge tower away from model

### 4. Temperature Management
- Enable preheating for faster tool changes
- Use appropriate standby temperatures
- Consider chamber temperature for ABS/ASA materials

## Troubleshooting

### Common Issues

**1. Tool Change Failures**
- Check filament loading in AMS/MMU
- Verify tool temperatures
- Ensure proper purge tower placement

**2. Poor Material Transitions**
- Increase purge volumes for incompatible materials
- Check wipe settings
- Verify temperature settings

**3. High Waste**
- Use MINIMAL_PURGE optimization strategy
- Enable hollow core purge tower
- Optimize material ordering

**4. Print Quality Issues**
- Use QUALITY_PRIORITY optimization
- Increase purge volumes for critical transitions
- Verify material compatibility

### Performance Optimization

**1. Reduce Tool Changes**
- Optimize material order
- Group similar materials together
- Use per-layer material assignment

**2. Minimize Purge Waste**
- Use adaptive purging
- Enable hollow core purge tower
- Optimize purge tower placement

**3. Improve Print Speed**
- Use SPEED_PRIORITY optimization
- Reduce purge volumes where possible
- Optimize temperature scheduling

## API Reference

### Key Classes

- **MultiMaterialMesh**: Multi-material mesh representation
- **MaterialPaletteManager**: Material spool and palette management
- **ToolChangeOptimizer**: Advanced tool change optimization
- **MultiMaterialGCodeGenerator**: Multi-material G-code generation
- **MultiMaterialPrinterInterface**: Printer integration interface
- **BambuAMSInterface**: Bambu Lab AMS integration
- **PrusaMMUInterface**: Prusa MMU integration

### Key Enums

- **MaterialAssignmentType**: Types of material assignments
- **PurgeTowerConfig::PurgeStrategy**: Purge optimization strategies
- **ToolChangeOptimizer::OptimizationStrategy**: Tool change optimization strategies
- **MultiMaterialCapability**: Printer capability levels

### Key Structures

- **MaterialAssignment**: Material assignment data
- **ToolIdentifier**: Tool configuration
- **MaterialSpool**: Filament spool information
- **ToolChange**: Tool change operation
- **PurgeTowerConfig**: Purge tower configuration
- **MultiMaterialGCodeSettings**: G-code generation settings

## Examples

See `examples/multi_material_example.cpp` for comprehensive usage examples including:

- Complete multi-material workflow
- Tool change optimization strategies
- Printer integration examples
- Performance analysis

## Future Enhancements

### Planned Features
1. **Advanced Gradient Materials**: More sophisticated gradient and blending algorithms
2. **Multi-Material GUI**: Visual material assignment and editing interface
3. **Real-time Optimization**: Adaptive optimization during printing
4. **Material Database**: Expanded material compatibility database
5. **Cloud Integration**: Remote printer management and monitoring

### Performance Improvements
1. **GPU Acceleration**: Faster optimization algorithms
2. **Machine Learning**: Predictive tool change optimization
3. **Parallel Processing**: Multi-threaded optimization
4. **Memory Optimization**: Reduced memory footprint for large prints

## Contributing

The multi-material system is designed to be extensible and modular. Contributions are welcome in the following areas:

- New printer integrations
- Optimization algorithm improvements
- Material compatibility research
- GUI development
- Testing and validation

## License

This multi-material system is part of the TurboSnail project and is released under the same license terms.