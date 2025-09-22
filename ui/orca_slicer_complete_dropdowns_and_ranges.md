# TurboSnail Complete Settings - All Dropdown Options & Parameter Ranges

This comprehensive list contains ALL dropdown options, toggle settings, and parameter ranges extracted directly from Orca Slicer installation files for complete implementation in TurboSnail.

## **QUALITY SETTINGS**

### Layer Configuration
1. **Layer height** 📊
   - **Type**: Numeric range with precision steps
   - **Range**: 0.06mm to 0.56mm
   - **Precision Options**: 0.06, 0.08, 0.10, 0.12, 0.14, 0.16, 0.18, 0.20, 0.24, 0.28, 0.30, 0.32, 0.36, 0.40, 0.42, 0.48, 0.56
   - **Default**: 0.2mm
   - **UI**: Slider + input field with 0.01mm precision

2. **First layer height** 📊
   - **Type**: Numeric range
   - **Range**: 0.05mm to 0.4mm
   - **Common values**: 0.05, 0.1, 0.15, 0.2, 0.25, 0.3, 0.4
   - **Default**: 0.2mm
   - **UI**: Slider + input field

3. **Line width (default)** 📊
   - **Type**: Numeric range
   - **Range**: 0.1mm to 1.0mm
   - **Common**: 0.35, 0.4, 0.42, 0.45, 0.5, 0.6, 0.8
   - **Default**: 0.42mm
   - **UI**: Slider + input field

4. **Resolution** 📊
   - **Type**: Numeric range
   - **Range**: 0.006mm to 0.02mm
   - **Options**: 0.006, 0.008, 0.01, 0.012, 0.015, 0.02
   - **Default**: 0.012mm
   - **UI**: Dropdown

5. **Seam position** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "aligned" (default)
     - "nearest"
     - "random"
     - "back"
     - "aligned back"
   - **UI**: Dropdown

6. **Scarf joint** 🔄
   - **Type**: Toggle + numeric angle
   - **Toggle**: Enabled/Disabled
   - **Angle threshold**: 155° (range: 0° to 180°)
   - **Default**: Enabled
   - **UI**: Toggle switch + number input

7. **Elephant foot compensation** 📊
   - **Type**: Numeric range
   - **Range**: -0.5mm to 0.5mm
   - **Increment**: 0.05mm
   - **Default**: 0mm
   - **UI**: Slider + input field

8. **Elephant foot comp. layers** 📊
   - **Type**: Numeric range
   - **Range**: 0 to 10 layers
   - **Default**: 1
   - **UI**: Number input or slider

9. **X-Y hole compensation** 📊
   - **Type**: Numeric range
   - **Range**: -0.5mm to 0.5mm
   - **Increment**: 0.05mm
   - **Default**: 0mm
   - **UI**: Slider + input field

10. **X-Y contour compensation** 📊
    - **Type**: Numeric range
    - **Range**: -0.5mm to 0.5mm
    - **Increment**: 0.05mm
    - **Default**: 0mm
    - **UI**: Slider + input field

## **STRENGTH SETTINGS**

### Wall Configuration
1. **Wall loops** 📊
   - **Type**: Numeric range
   - **Range**: 1 to 10 walls
   - **Default**: 2
   - **UI**: Number input or slider

2. **Top shell layers** 📊
   - **Type**: Numeric range
   - **Range**: 1 to 10 layers
   - **Default**: 3
   - **Alternative control**: Top shell thickness (0.1mm to 5.0mm)
   - **UI**: Number input or slider

3. **Bottom shell layers** 📊
   - **Type**: Numeric range
   - **Range**: 1 to 10 layers
   - **Default**: 3
   - **Alternative control**: Bottom shell thickness (0.1mm to 5.0mm)
   - **UI**: Number input or slider

4. **Sparse infill density** 📊
   - **Type**: Numeric range
   - **Range**: 0% to 100%
   - **Increment**: 1%
   - **Default**: 15%
   - **UI**: Slider + percentage input

5. **Sparse infill pattern** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "crosshatch" (default)
     - "grid"
     - "lines"
     - "rectilinear"
     - "triangles"
     - "honeycomb"
     - "cubic"
     - "gyroid"
     - "3d infill"
     - "concentric"
     - "zig-zag"
   - **UI**: Dropdown

6. **Internal solid infill pattern** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "monotonic" (default)
     - "monotonic line"
     - "align"
     - "hilbert curve"
     - "archimedean chords"
   - **UI**: Dropdown

7. **Infill/wall overlap** 📊
   - **Type**: Numeric range
   - **Range**: 0% to 50%
   - **Increment**: 1%
   - **Default**: 15%
   - **UI**: Slider + percentage input

8. **Minimum sparse infill threshold** 📊
   - **Type**: Numeric range
   - **Range**: 0mm² to 100mm²
   - **Increment**: 1mm²
   - **Default**: 15mm²
   - **UI**: Number input

9. **Wall generator** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "classic" (default)
     - "arachne"
   - **UI**: Dropdown

## **SUPPORTS SETTINGS**

### Support Configuration
1. **Enable support** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

2. **Support type** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "normal(auto)" (default)
     - "tree(organic)"
     - "supports everywhere"
     - "for support enforcers only"
   - **UI**: Dropdown

3. **Support style** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "default" (default)
     - "grid"
     - "lines"
     - "zig-zag"
     - "cross"
     - "concentric"
     - "snug"
   - **UI**: Dropdown

4. **Support threshold angle** 📊
   - **Type**: Numeric range
   - **Range**: 0° to 90°
   - **Increment**: 1°
   - **Default**: 30°
   - **UI**: Slider + degree input

5. **Support on build plate only** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

6. **Raft layers** 📊
   - **Type**: Numeric range
   - **Range**: 0 to 10 layers
   - **Default**: 0
   - **UI**: Number input

7. **Top Z distance** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 0.5mm
   - **Increment**: 0.05mm
   - **Default**: 0.2mm
   - **UI**: Slider + input field

8. **Bottom Z distance** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 0.5mm
   - **Increment**: 0.05mm
   - **Default**: 0.2mm
   - **UI**: Slider + input field

9. **Support/object XY distance** 📊
   - **Type**: Numeric range
   - **Range**: 0.1mm to 1.0mm
   - **Increment**: 0.05mm
   - **Default**: 0.35mm
   - **UI**: Slider + input field

10. **Support density** 📊
    - **Type**: Numeric range
    - **Range**: 5% to 50%
    - **Increment**: 1%
    - **Default**: 15%
    - **UI**: Slider + percentage input

11. **Support line width** 📊
    - **Type**: Numeric range
    - **Range**: 0.2mm to 1.0mm
    - **Increment**: 0.05mm
    - **Default**: 0.42mm
    - **UI**: Slider + input field

12. **Support interface layers** 📊
    - **Type**: Two numeric inputs
    - **Top layers**: 0 to 10 (default: 2)
    - **Bottom layers**: 0 to 10 (default: 2)
    - **UI**: Number inputs

13. **Support interface pattern** 🎯
    - **Type**: Dropdown
    - **Options**:
     - "auto" (default)
     - "rectilinear"
     - "concentric"
    - **UI**: Dropdown

14. **Tree support settings** 📊
    - **Branch angle**: 10° to 90° (default: 45°)
    - **Branch diameter**: 1mm to 10mm (default: 2mm)
    - **Wall count**: 0 to 5 (default: 0)
    - **UI**: Multiple sliders/inputs

## **BED ADHESION SETTINGS**

### Adhesion Configuration
1. **Skirt loops** 📊
   - **Type**: Numeric range
   - **Range**: 0 to 10 loops
   - **Default**: 0
   - **UI**: Number input

2. **Skirt distance** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 20mm
   - **Increment**: 1mm
   - **Default**: 2mm
   - **UI**: Slider + input field

3. **Brim type** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "no-brim"
     - "outer brim only" (default)
     - "inner brim only"
     - "outer and inner brim"
     - "auto_brim"
   - **UI**: Dropdown

4. **Brim width** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 20mm
   - **Increment**: 1mm
   - **Default**: 5mm
   - **UI**: Slider + input field

5. **Brim object gap** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 0.5mm
   - **Increment**: 0.05mm
   - **Default**: 0.1mm
   - **UI**: Slider + input field

6. **Draft shield** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "disabled" (default)
     - "enabled"
     - "limited"
   - **UI**: Dropdown

7. **Raft type** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "default"
     - "grid"
     - "lines"
     - "circles"
     - "pattern"
     - "fractal"
   - **UI**: Dropdown

## **MULTIMATERIAL SETTINGS**

### Multimaterial Configuration
1. **Prime tower** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Enabled
   - **UI**: Toggle switch

2. **Prime tower width** 📊
   - **Type**: Numeric range
   - **Range**: 20mm to 100mm
   - **Increment**: 5mm
   - **Default**: 35mm
   - **UI**: Slider + input field

3. **Prime tower volume** 📊
   - **Type**: Numeric range
   - **Range**: 10mm³ to 100mm³
   - **Increment**: 5mm³
   - **Default**: 45mm³
   - **UI**: Slider + input field

4. **Wipe tower** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Enabled for multimaterial
   - **UI**: Toggle switch

5. **Flush into supports** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Enabled
   - **UI**: Toggle switch

6. **Flush into infill** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

7. **Flush into model** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

## **EXTRA SETTINGS**

### Special Modes
1. **Print sequence** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "by layer" (default)
     - "by object"
   - **UI**: Dropdown

2. **Spiral vase** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

3. **Ironing** 🎯
   - **Type**: Dropdown + numeric settings
   - **Options**:
     - "no ironing" (default)
     - "all solid layers"
     - "top solid layers"
   - **Settings**:
     - Ironing flow: 5% to 30% (default: 10%)
     - Ironing spacing: 0.1mm to 0.5mm (default: 0.15mm)
     - Ironing speed: 10mm/s to 60mm/s (default: 30mm/s)
   - **UI**: Dropdown + multiple sliders

4. **Detect thin walls** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

5. **Single extruder multimaterial** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Enabled
   - **UI**: Toggle switch

6. **Avoid crossing perimeters** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

7. **Wipe before external travel** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

8. **G-code macros** 📝
   - **Type**: Text areas
   - **Sections**: Pre-print, Mid-print, Post-print
   - **UI**: Multi-line text inputs

## **SPEED SETTINGS**

### Speed Configuration
1. **Outer wall speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 150mm/s
   - **Increment**: 5mm/s
   - **Default**: 120mm/s
   - **UI**: Slider + input field

2. **Inner wall speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 200mm/s
   - **Increment**: 10mm/s
   - **Default**: 40mm/s
   - **UI**: Slider + input field

3. **Infill speed** 📊
   - **Type**: Numeric range
   - **Range**: 20mm/s to 200mm/s
   - **Increment**: 10mm/s
   - **Default**: 50mm/s
   - **UI**: Slider + input field

4. **Top/bottom skin speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 30mm/s
   - **UI**: Slider + input field

5. **Support material speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 40mm/s
   - **UI**: Slider + input field

6. **First layer speed** 📊
   - **Type**: Numeric range
   - **Range**: 5mm/s to 50mm/s
   - **Increment**: 5mm/s
   - **Default**: 20mm/s
   - **UI**: Slider + input field

7. **Travel speed** 📊
   - **Type**: Numeric range
   - **Range**: 50mm/s to 500mm/s
   - **Increment**: 25mm/s
   - **Default**: 400mm/s
   - **UI**: Slider + input field

8. **Small perimeter speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 25mm/s
   - **UI**: Slider + input field

## **MATERIAL SETTINGS**

### Material Types
1. **Material type** 🎯
   - **Type**: Dropdown with categories
   - **High Temperature Materials**:
     - "ABS", "ASA", "PC", "PA", "PA-CF", "PA-GF", "PA6-CF", "PET-CF", "PPS", "PPS-CF", "PPA-CF", "PPA-GF", "ABS-GF", "ASA-Aero"
   - **Low Temperature Materials**:
     - "PLA", "TPU", "PLA-CF", "PLA-AERO", "PVA", "BVOH", "SBS"
   - **Compatible Materials**:
     - "HIPS", "PETG", "PE", "PP", "EVA", "PE-CF", "PP-CF", "PP-GF", "PHA"
   - **Default**: "PLA"
   - **UI**: Categorized dropdown

2. **Nozzle temperature** 📊
   - **Type**: Numeric range with material limits
   - **Range**: 150°C to 350°C
   - **Increment**: 5°C
   - **PLA default**: 220°C (range: 190°C-240°C)
   - **ABS default**: 250°C (range: 220°C-280°C)
   - **PETG default**: 240°C (range: 220°C-260°C)
   - **UI**: Slider + input with material-specific warnings

3. **Bed temperature** 📊
   - **Type**: Multiple bed type settings
   - **Cool plate**: 0°C to 60°C (PLA: 35°C)
   - **Hot plate**: 0°C to 120°C (PLA: 55°C)
   - **Textured plate**: 0°C to 120°C (PLA: 55°C)
   - **Engineering plate**: 0°C to 120°C (PLA: 0°C)
   - **UI**: Multiple inputs based on plate type

4. **Nozzle temperature initial layer** 📊
   - **Type**: Numeric range
   - **Range**: 150°C to 350°C
   - **Increment**: 5°C
   - **Default**: Same as nozzle temperature
   - **UI**: Slider + input field

5. **Bed temperature initial layer** 📊
   - **Type**: Multiple bed type settings
   - **Same ranges as bed temperature**
   - **UI**: Multiple inputs

6. **Filament diameter** 🎯
   - **Type**: Dropdown
   - **Options**: "1.75mm", "2.85mm", "3.00mm"
   - **Default**: "1.75mm"
   - **UI**: Dropdown

7. **Flow rate** 📊
   - **Type**: Numeric range
   - **Range**: 80% to 120%
   - **Increment**: 1%
   - **Default**: 98% (0.98)
   - **UI**: Slider + percentage input

8. **Cooling** 🔄
   - **Type**: Toggle + fan settings
   - **Toggle**: Enabled/Disabled
   - **Fan speed**: 0% to 100%
   - **Minimum layer time**: 0s to 60s
   - **UI**: Toggle + multiple sliders

9. **Fan speed** 📊
   - **Type**: Multiple fan settings
   - **Minimum speed**: 0% to 100% (default: 100%)
   - **Additional cooling**: 0% to 100% (default: 70%)
   - **Overhang threshold**: 0% to 100% (default: 50%)
   - **First X layers**: 0 to 10 (default: 1)
   - **UI**: Multiple sliders + inputs

## **RETRACTION SETTINGS**

### Retraction Configuration
1. **Retraction length** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 10mm
   - **Increment**: 0.1mm
   - **Default**: 0.8mm
   - **UI**: Slider + input field

2. **Retraction speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 30mm/s
   - **UI**: Slider + input field

3. **Deretraction speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 30mm/s
   - **UI**: Slider + input field

4. **Retraction minimum travel** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 10mm
   - **Increment**: 0.5mm
   - **Default**: 1mm
   - **UI**: Slider + input field

5. **Z hop** 📊
   - **Type**: Numeric range + dropdown
   - **Range**: 0mm to 5mm
   - **Increment**: 0.1mm
   - **Z hop types**: "Auto Lift", "Manual Lift", "No Lift"
   - **Default**: 0.4mm, "Auto Lift"
   - **UI**: Slider + dropdown

6. **Wipe distance** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 10mm
   - **Increment**: 0.5mm
   - **Default**: 0mm
   - **UI**: Slider + input field

7. **Retract before wipe** 📊
   - **Type**: Numeric range
   - **Range**: 0% to 100%
   - **Increment**: 1%
   - **Default**: 0%
   - **UI**: Slider + percentage input

## **MACHINE SETTINGS**

### Machine Configuration
1. **Nozzle diameter** 🎯
   - **Type**: Dropdown
   - **Options**: "0.2mm", "0.25mm", "0.3mm", "0.4mm", "0.5mm", "0.6mm", "0.8mm", "1.0mm", "1.2mm"
   - **Default**: "0.4mm"
   - **Nozzle types**: "hardened_steel", "stainless_steel", "brass"
   - **UI**: Dropdown + nozzle type selector

2. **Extruder offset** 📊
   - **Type**: X/Y coordinate inputs
   - **Range**: -100mm to 100mm
   - **Default**: 0, 0
   - **UI**: Coordinate inputs

3. **Machine limits** 📊
   - **Type**: Multiple numeric inputs
   - **Max velocity X/Y**: 0 to 1000 mm/s
   - **Max acceleration X/Y**: 0 to 50000 mm/s²
   - **Max jerk X/Y**: 0 to 50 mm/s³
   - **Max velocity Z**: 0 to 100 mm/s
   - **Max acceleration Z**: 0 to 5000 mm/s²
   - **Max jerk Z**: 0 to 10 mm/s³
   - **UI**: Multiple inputs with validation

4. **G-code flavor** 🎯
   - **Type**: Dropdown
   - **Options**: "Marlin", "RepRap", "Teacup", "Makerware", "Sailfish", "Mach3", "UltiGCode", "Smoothie", "Repetier", "Grbl"
   - **Default**: "Marlin"
   - **UI**: Dropdown

5. **Use relative e distances** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

## **SPECIAL MODES**

### Advanced Settings
1. **Bridge flow** 📊
   - **Type**: Numeric range
   - **Range**: 50% to 150%
   - **Increment**: 5%
   - **Default**: 95%
   - **UI**: Slider + percentage input

2. **Bridge speed** 📊
   - **Type**: Numeric range
   - **Range**: 10mm/s to 100mm/s
   - **Increment**: 5mm/s
   - **Default**: 25mm/s
   - **UI**: Slider + input field

3. **Gap fill** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Enabled
   - **UI**: Toggle switch

4. **Overhang threshold** 📊
   - **Type**: Numeric range
   - **Range**: 0% to 100%
   - **Increment**: 5%
   - **Default**: 50%
   - **UI**: Slider + percentage input

5. **Adaptive layer height** 🔄
   - **Type**: Toggle + numeric settings
   - **Toggle**: Enabled/Disabled
   - **Quality/Speed balance**: 0% to 100%
   - **Smooth radius**: 0mm to 10mm
   - **UI**: Toggle + multiple sliders

6. **Variable layer height** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

7. **Quality/Speed balance** 📊
   - **Type**: Numeric range
   - **Range**: 0% to 100%
   - **Default**: 50%
   - **UI**: Slider

8. **Smooth radius** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 10mm
   - **Increment**: 0.5mm
   - **Default**: 2mm
   - **UI**: Slider + input field

## **SUPPORT CUSTOMIZATION**

### Advanced Support Settings
1. **Support overhang threshold** 📊
   - **Type**: Numeric range
   - **Range**: 0° to 90°
   - **Increment**: 1°
   - **Default**: 30°
   - **UI**: Slider + degree input

2. **Support density** 📊
   - **Type**: Numeric range
   - **Range**: 5% to 50%
   - **Increment**: 1%
   - **Default**: 15%
   - **UI**: Slider + percentage input

3. **Support interface pattern** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "rectilinear"
     - "concentric"
     - "default"
   - **UI**: Dropdown

4. **Support spacing** 📊
   - **Type**: Numeric range
   - **Range**: 0.5mm to 5mm
   - **Increment**: 0.5mm
   - **Default**: 2.5mm
   - **UI**: Slider + input field

5. **Support expansion** 📊
   - **Type**: Numeric range
   - **Range**: 0mm to 5mm
   - **Increment**: 0.5mm
   - **Default**: 0mm
   - **UI**: Slider + input field

## **PRINT SEQUENCE**

### Sequence Configuration
1. **Order by region** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

2. **Sequential printing** 🔄
   - **Type**: Toggle
   - **Options**: Enabled/Disabled
   - **Default**: Disabled
   - **UI**: Toggle switch

3. **Extruder clearance** 📊
   - **Type**: Numeric range
   - **Range**: 5mm to 50mm
   - **Increment**: 5mm
   - **Default**: 20mm
   - **UI**: Slider + input field

4. **Wall infill order** 🎯
   - **Type**: Dropdown
   - **Options**:
     - "inner wall/outer wall/infill" (default)
     - "outer wall/inner wall/infill"
   - **UI**: Dropdown

## **IMPLEMENTATION NOTES**

### UI Component Types
- 📊 **Numeric Range**: Slider + input field with min/max validation
- 🎯 **Dropdown**: Select from predefined options
- 🔄 **Toggle**: On/Off switch
- 📝 **Text Area**: Multi-line text input
- 🌡️ **Temperature**: Specialized input with material limits

### Data Structure
```javascript
settings = {
  "layer_height": {
    type: "range",
    min: 0.06,
    max: 0.56,
    step: 0.01,
    default: 0.2,
    unit: "mm"
  },
  "seam_position": {
    type: "dropdown",
    options: ["aligned", "nearest", "random", "back", "aligned back"],
    default: "aligned"
  }
}
```

### Validation Rules
- Material-specific temperature limits
- Nozzle diameter compatibility checks
- Layer height vs nozzle diameter validation
- Support angle vs overhang detection
- Speed vs acceleration limits

This comprehensive list provides all the data needed for complete dropdown and range implementation in TurboSnail, extracted directly from Orca Slicer's configuration files.