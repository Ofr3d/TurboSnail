# TurboSnail Simple vs Advanced Mode Settings Analysis

## Executive Summary

Based on analysis of Orca Slicer authentic settings data and professional 3D slicer UI patterns (Cura, PrusaSlicer, Orca Slicer), this document provides a comprehensive categorization of settings for TurboSnail's Simple and Advanced modes. The goal is to provide beginners with an intuitive interface while offering professionals access to all detailed options.

## Design Philosophy

### Simple Mode (8-12 Essential Settings)
- **Target Users**: Beginners, casual users, quick prints
- **Goal**: Get 95% of prints right with minimal configuration
- **Approach**: Hide complexity, expose only critical settings
- **Layout**: Single-page, clean interface with clear defaults

### Advanced Mode (Complete Control)
- **Target Users**: Professionals, enthusiasts, specific material needs
- **Goal**: Full control over every aspect of printing
- **Approach**: Organized complexity with logical grouping
- **Layout**: Categorized sections with expandable groups

---

## Simple Mode: Essential Settings (10 Core Settings)

### 1. Quality Settings
**Layer Height** - *Most impactful quality setting*
- **Default**: 0.20mm
- **Options**: 0.08mm, 0.12mm, 0.16mm, 0.20mm, 0.24mm, 0.28mm, 0.32mm, 0.40mm
- **Why**: Directly impacts print time, quality, and detail level
- **UI**: Slider with quality presets (Draft → Standard → Fine → Ultra Fine)

### 2. Strength Settings
**Infill Density** - *Controls internal strength and material usage*
- **Default**: 15%
- **Options**: 0%, 5%, 10%, 15%, 20%, 25%, 30%, 40%, 50%, 75%, 100%
- **Why**: Balances strength, weight, and material consumption
- **UI**: Slider with strength presets (Hollow → Light → Standard → Strong → Solid)

**Wall Loops (Perimeters)** - *External wall strength*
- **Default**: 2
- **Options**: 1, 2, 3, 4, 5
- **Why**: Controls wall thickness and durability
- **UI**: Simple number selector

### 3. Support Settings
**Enable Support** - *Toggle for overhang support*
- **Default**: Auto (based on overhang angle)
- **Options**: Off, Auto, Everywhere
- **Why**: Critical for complex geometries
- **UI**: Simple toggle with auto-detection

### 4. Bed Adhesion
**Bed Adhesion Type** - *First layer stickiness*
- **Default**: Skirt
- **Options**: None, Skirt, Brim, Raft
- **Why**: Prevents warping and ensures first layer success
- **UI**: Visual icons showing each type

### 5. Material Settings
**Material Type** - *Presets for different filaments*
- **Default**: PLA
- **Options**: PLA, PETG, ABS, TPU, PETG-CF, ABS-CF, Nylon, PC
- **Why**: Automatically configures temperature, speed, and cooling
- **UI**: Dropdown with material icons and descriptions

### 6. Speed Settings
**Print Speed** - *Overall printing speed*
- **Default**: 50mm/s
- **Options**: 20mm/s to 100mm/s
- **Why**: Balances print time and quality
- **UI**: Slider with speed presets (Slow → Normal → Fast)

### 7. Temperature Settings
**Nozzle Temperature** - *Material-specific temperature*
- **Default**: 220°C (PLA)
- **Range**: Material-dependent (150°C - 350°C)
- **Why**: Critical for proper extrusion and layer adhesion
- **UI**: Temperature slider with material presets

**Bed Temperature** - *Heated bed temperature*
- **Default**: 55°C (PLA)
- **Range**: Material-dependent (0°C - 150°C)
- **Why**: Essential for bed adhesion and preventing warping
- **UI**: Temperature slider with material presets

### 8. Quality Presets
**Quality Profile** - *Quick quality selection*
- **Options**:
  - **Draft**: 0.28mm layer height, 15% infill, 2 walls, 80mm/s
  - **Standard**: 0.20mm layer height, 20% infill, 3 walls, 50mm/s
  - **Quality**: 0.12mm layer height, 25% infill, 4 walls, 40mm/s
  - **Ultra Quality**: 0.08mm layer height, 30% infill, 5 walls, 30mm/s
- **Why**: One-click optimization for different use cases
- **UI**: Large buttons with estimated time and material usage

### 9. Cooling Settings
**Cooling/Fan Speed** - *Part cooling control*
- **Default**: 100% (PLA)
- **Options**: 0% to 100%
- **Why**: Critical for overhangs and bridging
- **UI**: Simple slider with Auto/Manual toggle

### 10. Support Type
**Support Style** - *Support structure type*
- **Default**: Tree (Organic)
- **Options**: Normal, Tree (Organic), Grid
- **Why**: Different support types for different geometries
- **UI**: Visual preview of each support type

---

## Advanced Mode: Complete Settings Categorization

### Quality Settings (Advanced)
- **First Layer Height**: 0.1mm - 0.5mm (first layer adhesion)
- **Line Width**: 0.35mm - 0.8mm (extrusion width)
- **Resolution**: 0.006mm - 0.02mm (model detail resolution)
- **Seam Position**: Aligned, Nearest, Random, Back (seam visibility)
- **Scarf Joint**: Enabled/Disabled (layer joint strength)
- **Elephant Foot Compensation**: 0mm - 0.3mm (first layer bulge correction)
- **Adaptive Layer Height**: Enabled/Disabled (variable layer heights)
- **Variable Layer Height**: Enabled/Disabled (manual layer height control)

### Strength Settings (Advanced)
- **Top Shell Layers**: 1 - 10 (top surface thickness)
- **Bottom Shell Layers**: 1 - 10 (bottom surface thickness)
- **Sparse Infill Pattern**: Grid, Lines, Rectilinear, Triangles, Honeycomb, Cubic, Gyroid, 3D Infill, Concentric, Cross Hatch, Zig-zag
- **Internal Solid Infill Pattern**: Rectilinear, Monotonic, Monotonic Line, Align, Hilbert Curve, Archimedean Chords, Octagram Spiral
- **Infill/Wall Overlap**: 0% - 50% (infill-perimeter bonding)
- **Minimum Sparse Infill Area**: 0mm² - 50mm² (small area infill threshold)
- **Wall Generator**: Classic, Arachne (wall generation algorithm)

### Support Settings (Advanced)
- **Support Threshold Angle**: 0° - 90° (overhang detection angle)
- **Support On Build Plate Only**: Enabled/Disabled (support from bed only)
- **Raft Layers**: 0 - 10 (raft thickness)
- **Support Top Z Distance**: 0mm - 0.5mm (support-model gap)
- **Support Bottom Z Distance**: 0mm - 0.5mm (support-bed gap)
- **Support/Object XY Distance**: 0.1mm - 1.0mm (support-model horizontal gap)
- **Support Density**: 5% - 50% (support infill density)
- **Support Interface Layers**: 0 - 10 (support top layers)
- **Tree Support Branch Angle**: 20° - 60° (organic support angle)
- **Tree Support Branch Diameter**: 1mm - 5mm (organic support thickness)

### Bed Adhesion Settings (Advanced)
- **Skirt Loops**: 0 - 10 (skirt line count)
- **Skirt Distance**: 0mm - 10mm (distance from model)
- **Brim Width**: 0mm - 20mm (brim width)
- **Brim Type**: No-brim, Outer brim only, Inner brim only, Outer and inner brim
- **Brim Object Gap**: 0mm - 0.5mm (brim-model gap)
- **Raft Type**: Default, Grid, Lines, Circles, Pattern, Fractal
- **Draft Shield**: Enabled/Disabled (wind protection)

### Speed Settings (Advanced)
- **Outer Wall Speed**: 10mm/s - 100mm/s (perimeter speed)
- **Inner Wall Speed**: 10mm/s - 150mm/s (internal wall speed)
- **Infill Speed**: 20mm/s - 200mm/s (internal infill speed)
- **Top/Bottom Skin Speed**: 10mm/s - 100mm/s (surface speed)
- **Support Material Speed**: 10mm/s - 100mm/s (support printing speed)
- **First Layer Speed**: 5mm/s - 50mm/s (first layer speed)
- **Travel Speed**: 50mm/s - 300mm/s (non-printing movement speed)
- **Small Perimeter Speed**: 10mm/s - 100mm/s (small feature speed)
- **Bridge Speed**: 10mm/s - 100mm/s (bridging speed)
- **Gap Fill Speed**: 5mm/s - 50mm/s (gap filling speed)

### Material Settings (Advanced)
- **Nozzle Temperature Initial Layer**: 150°C - 350°C (first layer temperature)
- **Bed Temperature Initial Layer**: 0°C - 150°C (first layer bed temperature)
- **Filament Diameter**: 1.75mm, 2.85mm, 3.00mm (filament thickness)
- **Flow Rate**: 80% - 120% (extrusion multiplier)
- **Material Density**: Material-specific (material density for calculations)
- **Filament Cost**: Cost per kg (cost calculations)
- **Maximum Volumetric Speed**: Material-specific (extrusion limit)

### Retraction Settings (Advanced)
- **Retraction Length**: 0mm - 10mm (filament pullback distance)
- **Retraction Speed**: 10mm/s - 100mm/s (retraction speed)
- **Deretraction Speed**: 10mm/s - 100mm/s (filament push-forward speed)
- **Retraction Minimum Travel**: 0mm - 10mm (minimum movement for retraction)
- **Z Hop**: 0mm - 2mm (nozzle lift during travel)
- **Wipe Before Retract**: 0% - 100% (nozzle cleaning before retraction)

### Machine Settings (Advanced)
- **Nozzle Diameter**: 0.2mm - 1.2mm (nozzle size)
- **Extruder Offset**: X/Y offset calibration
- **Machine Limits**: Maximum velocity, acceleration, jerk settings
- **G-code Flavor**: Marlin, RepRap, Teacup, Makerware, etc.
- **Use Relative E Distances**: Enabled/Disabled (extruder coordinate system)

### Special Modes (Advanced)
- **Spiral Vase**: Enabled/Disabled (single-wall vase mode)
- **Fuzzy Skin**: None, Low, Medium, High, Custom (surface texture)
- **Ironing**: Enabled/Disabled (surface smoothing)
- **Ironing Pattern**: Rectilinear, Concentric, Zig-zag
- **Ironing Flow**: 5% - 30% (ironing extrusion amount)
- **Bridge Flow**: 50% - 150% (bridging extrusion multiplier)
- **Overhang Threshold**: 0% - 100% (overhang detection sensitivity)

### Quality Optimization (Advanced)
- **Reduce Crossing Wall**: Enabled/Disabled (perimeter crossing reduction)
- **Reduce Infill Retraction**: Enabled/Disabled (infill retraction optimization)
- **Only One Wall on Top**: Enabled/Disabled (top layer optimization)
- **Interface Shells**: Enabled/Disabled (interface layer optimization)
- **Adaptive Layer Height**: Enabled/Disabled (automatic layer height adjustment)
- **Quality/Speed Balance**: 0% - 100% (quality vs speed slider)
- **Smooth Radius**: 0mm - 10mm (model smoothing radius)

### Multimaterial Settings (Advanced)
- **Prime Tower**: Enabled/Disabled (material purge tower)
- **Prime Tower Width**: 20mm - 70mm (tower size)
- **Flush Into Supports**: Enabled/Disabled (support flushing)
- **Flush Into Infill**: Enabled/Disabled (infill flushing)
- **Flush Into Model**: Enabled/Disabled (model flushing)
- **Wipe Tower**: Enabled/Disabled (material wipe tower)

### Cooling Settings (Advanced)
- **Minimum Layer Time**: 0s - 60s (minimum time per layer)
- **Cooling Start Layer**: 1 - 20 (layer to start cooling)
- **Bridge Fan Speed**: 50% - 100% (bridging cooling)
- **Overhang Fan Speed**: 50% - 100% (overhang cooling)
- **Top Surface Fan Speed**: 50% - 100% (top surface cooling)
- **Auto Cooling**: Enabled/Disabled (automatic cooling adjustment)

---

## Implementation Recommendations

### Simple Mode UI Layout
```
┌─────────────────────────────────────────────────────────────┐
│  🎯 QUALITY PRESETS                                        │
│  [Draft] [Standard] [Quality] [Ultra Quality]             │
│                                                             │
│  📊 QUALITY SETTINGS                                       │
│  Layer Height:    ████▓▒░ 0.20mm                           │
│  Wall Loops:     ███▓▒░ 2                                  │
│                                                             │
│  💪 STRENGTH SETTINGS                                      │
│  Infill Density:  ████▓▒░ 15%                              │
│                                                             │
│  🌲 SUPPORT SETTINGS                                       │
│  Enable Support: [✓] Auto   Type: [Tree (Organic)▼]       │
│                                                             │
│  🛏️ BED ADHESION                                          │
│  Adhesion Type: [Skirt▼]                                   │
│                                                             │
│  🧵 MATERIAL SETTINGS                                      │
│  Material: [PLA▼]    Nozzle: 220°C    Bed: 55°C            │
│                                                             │
│  🏃 SPEED SETTINGS                                         │
│  Print Speed:    ████▓▒░ 50mm/s    Cooling: 100%          │
│                                                             │
│  [SLICE] [SAVE] [LOAD] [SETTINGS]                          │
└─────────────────────────────────────────────────────────────┘
```

### Advanced Mode UI Structure
```
┌─────────────────────────────────────────────────────────────┐
│  🔍 Search Settings...                                      │
│                                                             │
│  ═════════════ 🎯 QUALITY ══════════════════════════════   │
│  ▼ Layer Settings                                           │
│    ├─ Layer Height: 0.20mm                                  │
│    ├─ First Layer Height: 0.20mm                           │
│    ├─ Line Width: 0.42mm                                   │
│    └─ Resolution: 0.012mm                                   │
│                                                             │
│  ▼ Wall Settings                                            │
│    ├─ Wall Loops: 2                                         │
│    ├─ Top Shell Layers: 3                                  │
│    ├─ Bottom Shell Layers: 3                               │
│    └─ Wall Generator: Classic                              │
│                                                             │
│  ═════════════ 💪 STRENGTH ══════════════════════════════   │
│  ▼ Infill Settings                                          │
│    ├─ Infill Density: 15%                                   │
│    ├─ Infill Pattern: Grid                                  │
│    └─ Infill/Wall Overlap: 15%                             │
│                                                             │
│  ═════════════ 🌲 SUPPORT ════════════════════════════════   │
│  ▼ Support Generation                                      │
│    ├─ Enable Support: [ ]                                   │
│    ├─ Support Type: Tree (Organic)                         │
│    └─ Overhang Threshold: 45°                               │
│                                                             │
│  [SLICE] [SAVE] [LOAD] [SETTINGS]                          │
└─────────────────────────────────────────────────────────────┘
```

## User Experience Guidelines

### Simple Mode Principles
1. **Progressive Disclosure**: Show only what's needed, hide complexity
2. **Smart Defaults**: Provide intelligent defaults for each material type
3. **Visual Feedback**: Use icons, colors, and visual indicators
4. **Quick Actions**: One-click quality presets and material profiles
5. **Contextual Help**: Hover tooltips explaining each setting

### Advanced Mode Principles
1. **Logical Grouping**: Organize related settings together
2. **Search Functionality**: Quick access to any setting
3. **Expert Defaults**: Professional-grade default values
4. **Dependency Management**: Show/hide settings based on selections
5. **Real-time Validation**: Prevent invalid configurations

## Testing Recommendations

### Simple Mode Testing Scenarios
1. **First-Time User**: Can they successfully print a benchy with default settings?
2. **Material Change**: Can they switch materials and get good results?
3. **Quality Adjustment**: Can they easily adjust quality levels?
4. **Support Generation**: Can they enable supports for overhangs?
5. **Speed Adjustment**: Can they balance speed and quality?

### Advanced Mode Testing Scenarios
1. **Professional User**: Can they access all needed settings efficiently?
2. **Material Optimization**: Can they fine-tune settings for exotic materials?
3. **Quality Optimization**: Can they achieve maximum quality requirements?
4. **Speed Optimization**: Can they maximize print speed while maintaining quality?
5. **Special Cases**: Can they handle complex geometries and special requirements?

## Conclusion

This categorization provides a solid foundation for TurboSnail's Simple and Advanced modes. The Simple mode focuses on the 10 most critical settings that cover 95% of use cases, while the Advanced mode provides complete control for professionals. The implementation should follow progressive disclosure principles, ensuring beginners aren't overwhelmed while experts have access to all necessary controls.

The key to success lies in intelligent defaults, smart material profiles, and a clean, intuitive interface that guides users toward successful prints regardless of their experience level.