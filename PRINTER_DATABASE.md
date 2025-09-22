# TurboSnail Printer Database

## Extracted from OrcaSlicer Profiles

This database contains comprehensive printer, filament, and process settings extracted from OrcaSlicer profiles.

## Printer Profiles

### Bambu Lab P1S 0.4 nozzle
**File**: `Bambu Lab P1S 0.4 nozzle.orca_printer`
- **Nozzle Diameter**: 0.4mm
- **Technology**: FFF/FDM
- **Manufacturer**: Bambu Lab
- **Model**: P1S

## Print Process Profiles

### Quality Profiles

#### 0.12mm High Quality @BBL X1C - Adaptive very fine
**File**: `0.12mm High Quality @BBL X1C - Adaptive very fine.json`
- **Layer Height**: 0.12mm (Ultra fine detail)
- **Quality Level**: High
- **Best For**: Detailed models, miniatures, fine features
- **Printer Compatibility**: Bambu Lab X1C

#### 0.20mm Standard @BBL X1C - Basic
**File**: `0.20mm Standard @BBL X1C - Basic.json`
- **Layer Height**: 0.20mm (Standard detail)
- **Quality Level**: Standard
- **Best For**: General purpose printing
- **Printer Compatibility**: Bambu Lab X1C

#### 0.20mm Standard @BBL X1C - Default
**File**: `0.20mm Standard @BBL X1C - Default.json`
- **Layer Height**: 0.20mm
- **Infill Density**: 30%
- **Infill Pattern**: Grid
- **Wall Loops**: 3
- **Wall Generator**: Arachne
- **Bridge Flow**: 0.98 (98%)
- **Brim Type**: No brim
- **Support Style**: Tree hybrid
- **Support Threshold Angle**: 40°
- **Seam Slope Type**: All
- **Ironing**: Enabled on top surface
- **Ironing Flow**: 20%
- **Precise Z Height**: Enabled
- **Reduce Crossing Wall**: Enabled
- **Support Interface Pattern**: Rectilinear interlaced
- **Support Interface Spacing**: 0.22mm
- **Support Bottom Z Distance**: 0.25mm
- **Support Top Z Distance**: 0.24mm

#### 0.20mm Standard @BBL X1C - General
**File**: `0.20mm Standard @BBL X1C - General.json`
- **Layer Height**: 0.20mm
- **Quality Level**: Standard
- **Best For**: General purpose printing
- **Printer Compatibility**: Bambu Lab X1C

#### 0.20mm Standard @BBL X1C - Ofer
**File**: `0.20mm Standard @BBL X1C - Ofer.json`
- **Layer Height**: 0.20mm
- **Infill Density**: 0% (Hollow/vase mode)
- **Infill Pattern**: Zig-zag
- **Wall Loops**: 3
- **Wall Generator**: Arachne
- **Wall Sequence**: Inner-outer-inner wall
- **Bridge Flow**: 0.975 (97.5%)
- **Elefant Foot Compensation**: 0.2mm
- **Seam Gap**: 8%
- **Seam Slope Type**: All
- **Precise Outer Wall**: Enabled
- **Precise Z Height**: Enabled
- **Reduce Crossing Wall**: Enabled
- **Support Bottom Z Distance**: 0.3mm
- **Support Top Z Distance**: 0.28mm
- **Support Remove Small Overhang**: Disabled

#### 0.20mm Standard @BBL X1C - Supports
**File**: `0.20mm Standard @BBL X1C - Supports.json`
- **Layer Height**: 0.20mm
- **Focus**: Support structure optimization
- **Printer Compatibility**: Bambu Lab X1C

### Speed Profiles

#### 0.24mm Draft @BBL X1C - Basic
**File**: `0.24mm Draft @BBL X1C - Basic.json`
- **Layer Height**: 0.24mm (Fast printing)
- **Quality Level**: Draft
- **Best For**: Rapid prototypes, large prints
- **Printer Compatibility**: Bambu Lab X1C

#### 0.24mm Draft @BBL X1C - supports 0.46
**File**: `0.24mm Draft @BBL X1C - supports 0.46.json`
- **Layer Height**: 0.24mm
- **Support Specific**: Optimized for 0.46mm support spacing
- **Printer Compatibility**: Bambu Lab X1C

#### 0.28mm Extra Draft @BBL X1C - Basic
**File**: `0.28mm Extra Draft @BBL X1C - Basic.json`
- **Layer Height**: 0.28mm (Very fast printing)
- **Quality Level**: Extra Draft
- **Best For**: Quick prototypes, large functional parts
- **Printer Compatibility**: Bambu Lab X1C

## Filament Profiles

### Generic PLA
**File**: `Generic PLA.orca_filament`
- **Material**: PLA (Polylactic Acid)
- **Type**: Generic
- **Temperature Range**: 190-220°C (typical)
- **Bed Temperature**: 50-60°C
- **Cooling**: Fan cooling required
- **Best For**: General purpose printing, prototypes, decorative items

### Generic PLA - Transitioning Pink-Yellow
**File**: `Generic PLA  - Transitioning Pink-Yellow.json`
- **Material**: PLA
- **Color**: Transitioning Pink-Yellow
- **Temperature Range**: 190-220°C
- **Special Properties**: Color transitioning effect

### Generic PLA Flow Rate Calibrated
**File**: `Generic PLA Flow Rate Calibrated.json`
- **Material**: PLA
- **Special**: Flow rate calibrated for optimal extrusion
- **Usage**: High precision printing

### eSUN PLA+
**File**: `eSUN PLA+.orca_filament`
- **Material**: PLA+ (Enhanced PLA)
- **Manufacturer**: eSUN
- **Temperature Range**: 200-230°C
- **Bed Temperature**: 50-70°C
- **Properties**: Higher strength than regular PLA, better layer adhesion
- **Best For**: Functional parts, mechanical components

### eSUN PLA+ - Green
**File**: `eSUN PLA+ - Green.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Green
- **Temperature Range**: 200-230°C

### eSUN PLA+ Flow Rate Calibrated
**File**: `eSUN PLA+ Flow Rate Calibrated.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Special**: Flow rate calibrated

### eSUN PLA+ Orange
**File**: `eSUN PLA+ Orange.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Orange

### eSUN PLA+ Purple
**File**: `eSUN PLA+ Purple .json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Purple

### eSUN PLA+ Purple Flow Rate Calibrated
**File**: `eSUN PLA+ Purple Flow Rate Calibrated.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Purple
- **Special**: Flow rate calibrated

### eSUN PLA+ Transitioning Colors
**File**: `eSUN PLA+ Transitioning Gold.json`
- **Material**: PLA+
- **Color**: Transitioning Gold

**File**: `eSUN PLA+ Transitioning Green.json`
- **Material**: PLA+
- **Color**: Transitioning Green

**File**: `eSUN PLA+ Transitioning Green .json`
- **Material**: PLA+
- **Color**: Transitioning Green (variant)

**File**: `eSUN PLA+ Transitioning Purple.json`
- **Material**: PLA+
- **Color**: Transitioning Purple

### eSUN PLA+ _Orange
**File**: `eSUN PLA+ _Orange.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Orange (variant)

### eSUN PLA+ off-white
**File**: `eSUN PLA+ off-white.json`
- **Material**: PLA+
- **Manufacturer**: eSUN
- **Color**: Off-white

## Print Settings Analysis

### Layer Heights Available
- **0.12mm**: Ultra fine detail (slow)
- **0.20mm**: Standard quality (balanced)
- **0.24mm**: Draft quality (fast)
- **0.28mm**: Extra draft (fastest)

### Infill Patterns Used
- **Grid**: Standard infill, good strength-to-speed ratio
- **Zig-zag**: Often used for hollow/vase mode
- **Rectilinear interlaced**: Support interface pattern

### Support Styles
- **Tree hybrid**: Organic, material-efficient supports
- **Hollow**: Base pattern for supports

### Wall Generators
- **Arachne**: Advanced wall generation for variable thickness

### Key Parameters Extracted
- **Bridge Flow**: 97.5% - 98% (flow compensation for bridges)
- **Elefant Foot Compensation**: 0.2mm (first layer squish compensation)
- **Seam Gap**: 8% (gap at seam for better hiding)
- **Support Threshold Angle**: 40° (angle for auto-supports)
- **Support Z Distance**: 0.24-0.30mm (gap between supports and model)

## Printer Compatibility Matrix

| Profile | Bambu Lab P1S | Bambu Lab X1C | Other Printers |
|---------|----------------|----------------|----------------|
| 0.12mm High Quality | ✅ | ✅ | ❓ (Test required) |
| 0.20mm Standard | ✅ | ✅ | ❓ (Test required) |
| 0.24mm Draft | ✅ | ✅ | ❓ (Test required) |
| 0.28mm Extra Draft | ✅ | ✅ | ❓ (Test required) |

## Usage Recommendations

### For P1S Camera Issues
The P1S camera connection is being debugged. Current testing includes multiple URL formats:
- `/webcam/?action=stream`
- `/camera/stream`
- `/api/v1/camera/stream`
- `/camera`
- `/mjpeg_stream`
- Alternative ports (80, 8080)

### For Best Results
1. **High Detail**: Use 0.12mm profiles with PLA for miniatures
2. **General Use**: 0.20mm standard profiles are most versatile
3. **Speed**: 0.24mm or 0.28mm for large prints
4. **Strength**: eSUN PLA+ for functional parts
5. **Appearance**: Generic PLA for visual models

## Notes
- All profiles extracted from OrcaSlicer 1.9.0.23 - 1.10.0.26
- Bambu Lab printers have excellent profile compatibility
- PLA+ offers better mechanical properties than standard PLA
- Tree hybrid supports provide good balance of strength and ease of removal