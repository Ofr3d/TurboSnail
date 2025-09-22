# TurboSnail Settings from Orca Slicer (Authentic Data)

This settings list has been extracted directly from Orca Slicer installation files to provide authentic, accurate settings with their actual ranges and values.

## Quality Settings
### Layer Configuration
1. **Layer height**
   - Default: 0.2mm
   - Range: 0.06mm to 0.56mm (based on process files)
   - Common values: 0.08mm, 0.10mm, 0.12mm, 0.14mm, 0.16mm, 0.18mm, 0.20mm, 0.24mm, 0.28mm, 0.30mm, 0.32mm, 0.36mm, 0.40mm, 0.42mm, 0.48mm, 0.56mm

2. **Initial layer height**
   - Default: 0.2mm
   - Range: 0.2mm to 0.3mm

3. **Line width**
   - Default: 0.42mm
   - Initial layer: 0.5mm
   - Inner wall: 0.45mm
   - Outer wall: 0.42mm
   - Sparse infill: 0.45mm
   - Internal solid infill: 0.42mm
   - Top surface: 0.42mm
   - Support: 0.42mm

4. **Resolution**
   - Default: 0.012mm

5. **Seam position**
   - Options: aligned
   - System also supports: nearest, random, back, aligned back

6. **Scarf joint**
   - Default: Enabled (enable_arc_fitting: "1")
   - Angle threshold: 155°

7. **Elephant foot compensation**
   - Default: 0mm

8. **X-Y hole compensation**
   - Default: 0mm

9. **X-Y contour compensation**
   - Default: 0mm

## Strength Settings
### Wall Configuration
1. **Wall loops**
   - Default: 2
   - Range: 1-10

2. **Top shell layers**
   - Default: 3
   - Also controlled by: top_shell_thickness: 0.8mm

3. **Bottom shell layers**
   - Default: 3
   - Also controlled by: bottom_shell_thickness: 0mm (uses layers)

4. **Sparse infill density**
   - Default: 15%
   - Range: 0% to 100%

5. **Sparse infill pattern**
   - Default: crosshatch
   - Options: grid, lines, rectilinear, triangles, honeycomb, cubic, gyroid, 3d infill, concentric, cross hatch, zig-zag

6. **Internal solid infill pattern**
   - Default: monotonic
   - Options: monotonic, monotonic line, align, hilbert curve, archimedean chords

7. **Infill/wall overlap**
   - Default: 15%

8. **Minimum sparse infill area**
   - Default: 15mm²

9. **Wall generator**
   - Default: classic
   - Options: classic, arachne

## Supports Settings
1. **Enable support**
   - Default: Disabled (0)

2. **Support type**
   - Default: normal(auto)
   - Options: normal(auto), tree(organic), supports everywhere, for support enforcers only

3. **Support style**
   - Default: default
   - Options: grid, lines, zig-zag, cross, concentric, default

4. **Support threshold angle**
   - Default: 30°
   - Range: 0° to 90°

5. **Support on build plate only**
   - Default: Disabled (0)

6. **Raft layers**
   - Default: 0

7. **Support top Z distance**
   - Default: 0.2mm
   - Range: 0mm to 0.5mm

8. **Support bottom Z distance**
   - Default: 0.2mm
   - Range: 0mm to 0.5mm

9. **Support/object XY distance**
   - Default: 0.35mm
   - Range: 0.1mm to 1.0mm

10. **Support interface layers**
    - Top layers: 2
    - Bottom layers: 2

11. **Tree support settings**
    - Branch angle: 45°
    - Branch diameter: 2mm
    - Wall count: 0

## Bed Adhesion Settings
1. **Skirt loops**
   - Default: 0
   - Height: 1 layer
   - Distance: 2mm

2. **Brim width**
   - Default: 5mm
   - Object gap: 0.1mm

3. **Brim type**
   - Default: outer brim only
   - Options: no-brim, outer brim only, inner brim only, outer and inner brim

4. **Draft shield**
   - Default: disabled

## Multimaterial Settings
1. **Prime tower**
   - Default: Enabled (1)
   - Width: 35mm

2. **Wipe tower**
   - Default: Enabled for multimaterial

3. **Flush settings**
   - Into supports: Available
   - Into infill: Available
   - Into model: Available

## Extra Settings
1. **Print sequence**
   - Default: by layer
   - Options: by layer, by object

2. **Spiral vase**
   - Default: Disabled (0)

3. **Ironing**
   - Default: no ironing
   - Flow: 10%
   - Spacing: 0.15mm
   - Speed: 30mm/s

4. **Detect thin walls**
   - Default: Disabled (0)

5. **Single extruder multimaterial**
   - Default: Enabled (1)

6. **Detect overhang walls**
   - Default: Enabled (1)

7. **Wall infill order**
   - Default: inner wall/outer wall/infill

## Speed Settings
1. **Outer wall speed**
   - Default: 120mm/s

2. **Inner wall speed**
   - Default: 40mm/s

3. **Infill speed**
   - Default: 50mm/s
   - Gap infill: 30mm/s

4. **Top/bottom surface speed**
   - Default: 30mm/s
   - Internal solid infill: 40mm/s

5. **Support material speed**
   - Default: 40mm/s
   - Interface: 80mm/s

6. **Initial layer speed**
   - Default: 20mm/s

7. **Bridge speed**
   - Default: 25mm/s
   - Flow: 95%

8. **Travel speed**
   - Default: 400mm/s

9. **Overhang speed**
   - Default: 19mm/s

## Material Settings (PLA)
### Temperature
1. **Nozzle temperature**
   - Default: 220°C
   - Range: 190°C to 240°C

2. **Bed temperature**
   - Cool plate: 35°C
   - Hot plate: 55°C
   - Textured plate: 55°C
   - Engineering plate: 0°C

3. **Initial layer temperatures**
   - Same as above settings

### Cooling
1. **Fan speed**
   - Minimum: 100%
   - Additional cooling: 70%
   - Overhang threshold: 50%
   - First X layers: 1

2. **Minimum layer time**
   - Default: 4 seconds
   - Cooling layer time: 100 seconds

3. **Slow down settings**
   - Minimum speed: 10mm/s
   - Layer time: 4 seconds

### Material Properties
1. **Filament diameter**
   - Default: 1.75mm

2. **Flow rate**
   - Default: 98% (0.98)

3. **Material density**
   - PLA: 1.24 g/cm³

4. **Maximum volumetric speed**
   - PLA: 12 mm³/s

5. **Filament cost**
   - Default: $20 per kg

## Retraction Settings
1. **Retraction length**
   - Default: 0.8mm

2. **Retraction speed**
   - Default: 30mm/s

3. **Deretraction speed**
   - Default: 30mm/s

4. **Retraction minimum travel**
   - Default: 1mm

5. **Z hop**
   - Default: 0.4mm
   - Types: Auto Lift

6. **Wipe before retract**
   - Default: 0%

## Machine Settings
1. **Nozzle diameter**
   - Default: 0.4mm
   - Options: 0.2mm, 0.4mm, 0.6mm, 0.8mm

2. **Machine limits**
   - Max acceleration X/Y: 20,000 mm/s²
   - Max acceleration Z: 500/200 mm/s²
   - Max acceleration E: 5,000 mm/s²
   - Max speed X/Y: 500/200 mm/s
   - Max speed Z: 20 mm/s
   - Max speed E: 30 mm/s
   - Max jerk X/Y: 9 mm/s³
   - Max jerk Z: 3 mm/s³
   - Max jerk E: 2.5 mm/s³

3. **G-code flavor**
   - Default: Marlin (Bambu Lab specific)

4. **Printable area**
   - Default: 256x256mm (Bambu Lab P1S)

## Special Modes
### Adaptive Layer Height
1. **Adaptive layer height**
   - Default: Disabled (0)

2. **Smooth coefficient**
   - Default: 80

### Bridge Settings
1. **Bridge flow**
   - Default: 95%

2. **Bridge speed**
   - Default: 25mm/s

3. **Max bridge length**
   - Default: 0 (auto)

### Overhang Settings
1. **Overhang threshold**
   - Default: 50% for fan
   - Totally speed: 19mm/s

## Quality Optimization
1. **Reduce crossing wall**
   - Default: Disabled (0)

2. **Reduce infill retraction**
   - Default: Enabled (1)

3. **Only one wall on top**
   - Default: Enabled (1)

4. **Interface shells**
   - Default: Disabled (0)

## Support Customization
1. **Support expansion**
   - Default: 0mm

2. **Support base pattern**
   - Default: default
   - Spacing: 2.5mm

3. **Support interface pattern**
   - Default: auto
   - Spacing: 0.5mm

4. **Support interface loop pattern**
   - Default: Disabled (0)

## Print Sequence
1. **Wall infill order**
   - Default: inner wall/outer wall/infill

2. **Infill combination**
   - Default: Disabled (0)

3. **Infill settings**
   - Direction: 45°
   - Shift step: 0.4mm
   - Rotate step: 0°
   - Symmetric Y axis: Disabled (0)

## Notes:
- This data was extracted directly from Orca Slicer version 2.3.1-beta installation files
- Settings are specifically from BBL (Bambu Lab) configuration files
- Some settings may vary based on specific printer model and nozzle size
- Values shown are defaults and typical ranges may vary based on material and printer capabilities