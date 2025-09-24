# Getting Started with TurboSnail

## Table of Contents
1. [Welcome to TurboSnail](#welcome-to-turbosnail)
2. [Your First 15 Minutes](#your-first-15-minutes)
3. [Loading Your First Model](#loading-your-first-model)
4. [Basic Model Manipulation](#basic-model-manipulation)
5. [Understanding the Interface](#understanding-the-interface)
6. [Slicing Basics](#slicing-basics)
7. [Your First Print](#your-first-print)
8. [Common Workflow Scenarios](#common-workflow-scenarios)

## Welcome to TurboSnail

### What is TurboSnail?

TurboSnail is a next-generation 3D slicing software designed for both beginners and professionals. It transforms your 3D models into instructions that your 3D printer can understand (G-code).

**Key Benefits:**
- **Fast Slicing**: GPU-accelerated processing
- **Smart Features**: AI-powered optimization
- **Professional Results**: Production-quality output
- **Easy to Use**: Intuitive interface design
- **Extensible**: Plugin architecture for customization

### Who is This Guide For?

This guide is designed for:
- **3D Printing Beginners**: New to slicing software
- **Switching Users**: Coming from other slicers (PrusaSlicer, Cura, etc.)
- **TurboSnail Newcomers**: First time using this software
- **Casual Users**: Hobbyists and makers

### Prerequisites

Before starting, ensure you have:
- **3D Printer**: Set up and calibrated
- **TurboSnail Installed**: Follow the [Installation Guide](installation.md)
- **3D Model Files**: STL, OBJ, or 3MF files to work with
- **Basic Knowledge**: Understanding of 3D printing concepts

## Your First 15 Minutes

### Step 1: Launch TurboSnail

**First Launch Experience:**
1. Double-click the TurboSnail desktop icon
2. Wait for the welcome screen to appear
3. Choose your experience level (Beginner recommended)
4. Follow the quick setup wizard

![Welcome Screen](../assets/welcome-screen.png)

### Step 2: Quick Setup

The setup wizard will guide you through:

1. **Language Selection**: Choose your preferred language
2. **Units**: Select metric or imperial units
3. **Theme**: Choose your visual theme
4. **Printer Setup**: Select your 3D printer from the list
5. **Material Setup**: Configure your filament materials

### Step 3: Interface Tour

Once setup is complete, you'll see the main interface:

**Main Components:**
- **Top Menu Bar**: File, Edit, View, Tools, Help
- **Left Sidebar**: Settings panels (resizable)
- **Center Viewport**: 3D model display
- **Bottom Status Bar**: System information and status

### Step 4: Load a Test Model

1. Click **File → Open** or drag a file into the window
2. Select a simple test model (like the included calibration cube)
3. Watch as the model loads and appears on the build plate

## Loading Your First Model

### Supported File Formats

**Primary Formats:**
- **STL (.stl)**: Standard 3D printing format
- **OBJ (.obj)**: Multi-material support
- **3MF (.3mf)**: Modern format with metadata
- **PLY (.ply)**: Point cloud format
- **STEP (.step/.stp)**: CAD engineering format

**Loading Methods:**

#### Method 1: File Menu
1. Click **File → Open**
2. Navigate to your model file
3. Select file and click **Open**

#### Method 2: Drag and Drop
1. Open file explorer
2. Drag your model file onto TurboSnail window
3. Drop to load automatically

#### Method 3: Recent Files
1. Click **File → Recent Files**
2. Select from recently opened models

### Loading Progress

**What Happens During Loading:**
1. **File Validation**: Check file integrity
2. **Mesh Processing**: Analyze and optimize model
3. **Orientation**: AI-powered initial placement
4. **Display**: Render 3D model in viewport

**Status Indicators:**
- **Green Check**: Model loaded successfully
- **Yellow Warning**: Minor issues (non-manifold edges)
- **Red Error**: Major problems (cannot process)

### Model Analysis

**Automatic Checks:**
- **Manifold Status**: Is model watertight?
- **Size Analysis**: Dimensions and scale
- **Complexity**: Triangle count and processing needs
- **Printability**: Basic printability assessment

**Analysis Results:**
```
Model: test_cube.stl
Status: OK
Triangles: 12
Dimensions: 20.0 x 20.0 x 20.0 mm
Manifold: Yes
Estimated Print Time: 15 minutes
```

## Basic Model Manipulation

### View Controls

**Mouse Controls:**
- **Rotate**: Left-click + drag
- **Pan**: Middle-click + drag OR Right-click + drag
- **Zoom**: Mouse wheel scroll
- **Reset View**: Double-click OR Home key

**Keyboard Shortcuts:**
- **F**: Focus on model
- **R**: Reset view
- **W/S/A/D**: Pan view
- **Q/E**: Rotate view
- **+/-**: Zoom in/out

### Model Positioning

**Selection:**
- Click on the model to select it
- Selected models show a bounding box
- Multiple models: Ctrl+click to select/deselect

**Movement Tools:**

#### Move Tool
- **Activate**: Click move icon or press 'M'
- **Usage**: Click and drag to move on build plate
- **Precision**: Use arrow keys for 1mm adjustments
- **Constraints**: Hold Shift to move on one axis only

#### Rotate Tool
- **Activate**: Click rotate icon or press 'R'
- **Usage**: Drag rotation handles or use angle input
- **Precision**: Input exact angles (e.g., 45°)
- **Snapping**: Hold Shift for 15° increments

#### Scale Tool
- **Activate**: Click scale icon or press 'S'
- **Usage**: Drag handles or input exact dimensions
- **Uniform**: Drag corner handle for proportional scaling
- **Non-uniform**: Drag side handles for axis scaling

### Advanced Positioning

**Lay Flat Function:**
1. Select model
2. Click **"Lay Flat"** button
3. Automatically places model flat on build plate

**Center on Build Plate:**
1. Select model
2. Click **"Center"** button
3. Moves model to center of build plate

**Multiple Models:**
- **Arrange**: Automatically arrange multiple models
- **Spacing**: Set minimum distance between models
- **Avoid Overlap**: Prevent model collision

### Model Repair

**Common Issues:**
- **Non-manifold Edges**: Edges with more than two faces
- **Holes**: Gaps in the model surface
- **Intersecting Faces**: Faces that cross through each other

**Auto-Repair:**
1. Select model with issues
2. Click **"Repair Model"** button
3. TurboSnail attempts to fix common problems
4. Review repair results and accept/reject

## Understanding the Interface

### Main Window Layout

![Interface Layout](../assets/interface-layout.png)

#### 1. Top Menu Bar
- **File**: Model operations, save, export
- **Edit**: Undo/redo, model manipulation
- **View**: Camera controls, display options
- **Slice**: Slicing settings and execution
- **Tools**: Advanced tools and utilities
- **Help**: Documentation and support

#### 2. Left Sidebar (Resizable: 200-400px)
**Tabs:**
- **Quality**: Layer height, speed, quality presets
- **Strength**: Wall thickness, infill, top/bottom layers
- **Speed**: Print speeds, acceleration settings
- **Support**: Support generation settings
- **Material**: Temperature, retraction, cooling
- **Advanced**: Expert-level parameters

#### 3. Central Viewport
**Display Modes:**
- **3D Model View**: Interactive model viewing
- **Layer Preview**: Slice-by-layer visualization
- **G-code Preview**: Toolpath visualization
- **Print Simulation**: Animated print simulation

#### 4. Bottom Status Bar
**Information Displayed:**
- **Model Information**: Dimensions, triangle count
- **Print Status**: Current operation progress
- **Performance**: GPU usage, memory status
- **Coordinates**: Mouse position and model coordinates

### Settings Panels

#### Quality Settings
```json
{
  "layer_height": 0.2,
  "quality_preset": "standard",
  "first_layer_height": 0.25,
  "variable_layer_height": false
}
```

#### Strength Settings
```json
{
  "wall_thickness": 1.2,
  "top_bottom_thickness": 0.8,
  "infill_density": 20,
  "infill_pattern": "grid"
}
```

#### Speed Settings
```json
{
  "print_speed": 60,
  "first_layer_speed": 30,
  "travel_speed": 120,
  "infill_speed": 60
}
```

### Toolbars and Quick Actions

#### Main Toolbar
- **Open File**: Load new model
- **Save Project**: Save current work
- **Slice**: Start slicing process
- **Preview**: View sliced layers
- **Export**: Save G-code to file
- **Print**: Send directly to printer

#### View Toolbar
- **Reset View**: Return to default view
- **Focus**: Zoom to selected model
- **Top View**: Look down from above
- **Front View**: Look from front
- **Side View**: Look from side
- **Isometric**: 3D isometric view

#### Quick Actions Panel
- **Auto-rotate**: AI-powered orientation
- **Lay Flat**: Place model flat
- **Center**: Center on build plate
- **Scale to Fit**: Scale to build volume
- **Duplicate**: Copy selected model

## Slicing Basics

### What is Slicing?

Slicing is the process of converting your 3D model into layers that your 3D printer can print. TurboSnail analyzes your model and generates step-by-step instructions (G-code) for your printer.

**Slicing Process:**
1. **Model Analysis**: Examine model geometry
2. **Layer Generation**: Cut model into horizontal layers
3. **Toolpath Planning**: Plan printer movements
4. **G-code Generation**: Create printer instructions

### Quick Slicing

#### Step 1: Configure Basic Settings
1. Select a quality preset (Fine/Standard/Draft)
2. Choose your material type
3. Verify printer settings

#### Step 2: Start Slicing
1. Click the **"Slice"** button in the toolbar
2. Wait for slicing to complete (progress bar shows status)
3. Review the sliced results in the preview

#### Step 3: Preview Results
- **Layer View**: See each layer individually
- **3D View**: View complete sliced model
- **Time Estimate**: Check estimated print time
- **Material Usage**: View filament consumption

### Understanding Slicing Settings

#### Layer Settings
- **Layer Height**: Thickness of each layer (0.05-0.4mm)
  - *Thinner layers = more detail, longer print time*
  - *Thicker layers = faster print, less detail*

- **First Layer Height**: Height of initial layer
  - *Usually slightly thicker for better adhesion*

#### Infill Settings
- **Infill Density**: How solid the inside is (0-100%)
  - *0% = hollow, 100% = completely solid*
  - *20% is typical for strength-to-weight ratio*

- **Infill Pattern**: Internal structure pattern
  - *Grid: Simple, fast*
  - *Honeycomb: Strong, flexible*
  - *Gyroid: Isotropic strength*

#### Support Settings
- **Support Type**: How supports are generated
  - *Tree supports: Minimal material, easy removal*
  - *Grid supports: Traditional, reliable*

- **Overhang Angle**: Minimum angle needing support
  - *45° is standard, adjust based on printer capability*

### Quality Presets

#### Fine Quality (Best Detail)
```
Layer Height: 0.1mm
Infill: 25%
Speed: 40mm/s
Best for: Detailed models, small parts
```

#### Standard Quality (Balanced)
```
Layer Height: 0.2mm
Infill: 20%
Speed: 60mm/s
Best for: Everyday prints, functional parts
```

#### Draft Quality (Fastest)
```
Layer Height: 0.3mm
Infill: 10%
Speed: 80mm/s
Best for: Prototypes, test prints
```

## Your First Print

### Preparing for Printing

#### Step 1: Final Checks
1. **Model Review**: Ensure model is properly positioned
2. **Settings Verification**: Double-check all settings
3. **Preview Inspection**: Look for potential issues

#### Step 2: Export G-code
1. Click **"Export G-code"** or **"Save"**
2. Choose save location
3. Select file format (gcode, gco, etc.)
4. Click **Save**

#### Step 3: Printer Preparation
1. **Preheat Printer**: Start heating bed and nozzle
2. **Load Filament**: Ensure filament is loaded correctly
3. **Level Bed**: Verify bed is properly leveled
4. **Clean Build Plate**: Ensure clean, dust-free surface

### Print Options

#### Direct Print (USB)
1. Connect printer via USB cable
2. Click **"Print"** button
3. Select printer from list
4. Monitor progress in TurboSnail

#### SD Card Export
1. Export G-code to SD card
2. Insert SD card into printer
3. Select file on printer's LCD
4. Start print from printer

#### Network Printing
1. Configure printer network settings
2. Send G-code via network
3. Monitor remotely via web interface

### Print Monitoring

#### In TurboSnail
- **Progress Bar**: Real-time print progress
- **Time Remaining**: Estimated completion time
- **Layer Information**: Current layer number
- **Status Messages**: Printer status and alerts

#### Printer Status Indicators
- **Temperature**: Nozzle and bed temperatures
- **Position**: Current print head position
- **Speed**: Current print speed
- **Material Usage**: Filament consumed so far

## Common Workflow Scenarios

### Scenario 1: Printing a Calibration Cube

**Purpose**: Test printer calibration and settings
**Model**: 20x20x20mm calibration cube

**Steps:**
1. Load calibration cube STL
2. Select "Standard" quality preset
3. Choose your material (PLA recommended)
4. Click "Slice"
5. Review layer preview
6. Export G-code
7. Print and measure results

**Expected Results:**
- Dimensions should be exactly 20mm
- Layers should be clearly defined
- No stringing or artifacts

### Scenario 2: Printing a Functional Part

**Purpose**: Print a useful object (e.g., phone stand)
**Model**: Custom or downloaded functional part

**Steps:**
1. Load functional part model
2. Check model orientation for strength
3. Select "Standard" or "Fine" quality
4. Increase infill for strength (25-40%)
5. Add supports if needed
6. Slice and preview
7. Export and print

**Tips:**
- Orient part so load-bearing surfaces are on bottom
- Use higher infill for structural parts
- Consider part-in-use orientation during design

### Scenario 3: Batch Printing Multiple Parts

**Purpose**: Print multiple copies or different parts
**Models**: Multiple small objects

**Steps:**
1. Load first model
2. Duplicate or load additional models
3. Use "Arrange" to optimize placement
4. Check total print time and material
5. Slice all models together
6. Export combined G-code
7. Print all parts in one session

**Optimization Tips:**
- Arrange parts to minimize travel distance
- Group similar height parts together
- Consider total print time for large batches

### Scenario 4: Printing Large Models

**Purpose**: Print models that approach build volume limits
**Model**: Large or tall object

**Steps:**
1. Load large model
2. Check dimensions against build volume
3. Scale if necessary (maintain proportions)
4. Use "Split" if model is too tall
5. Optimize orientation for printability
6. Consider print time and material usage
7. Use supports for overhangs

**Large Print Tips:**
- Monitor first layer carefully
- Ensure good bed adhesion
- Consider using brim or raft
- Monitor print progress periodically

---

## Quick Reference Cheat Sheet

### Keyboard Shortcuts
- **Ctrl+O**: Open file
- **Ctrl+S**: Save project
- **Ctrl+Z**: Undo
- **Ctrl+Y**: Redo
- **F**: Focus on model
- **R**: Reset view
- **M**: Move tool
- **S**: Scale tool
- **Space**: Start/stop slicing

### Common Settings Ranges
- **Layer Height**: 0.1mm (fine) to 0.3mm (draft)
- **Infill**: 10% (light) to 40% (strong)
- **Print Speed**: 40mm/s (detail) to 100mm/s (fast)
- **Temperature**: 180-220°C (PLA), 220-250°C (ABS)

### Troubleshooting Quick Tips
- **Poor Adhesion**: Increase first layer height, use brim
- **Stringing**: Increase retraction, reduce temperature
- **Warping**: Increase bed temperature, use brim
- **Layer Shifts**: Reduce acceleration, check belt tension

---

## Next Steps

Now that you've completed your first prints, explore:
- **Advanced Settings**: Fine-tune your prints
- **Material Profiles**: Create custom material settings
- **Plugins**: Extend TurboSnail with community plugins
- **Community**: Join forums to share and learn

**Resources:**
- [Full User Manual](README.md)
- [Advanced Features Guide](advanced_features.md)
- [Community Forum](https://community.turbosnail.com)
- [Video Tutorials](https://youtube.com/turbosnail)

Happy printing! 🎉

---

**Guide Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024