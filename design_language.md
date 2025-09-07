# TurboSnail Design Language & Requirements Specification

## 📋 Document Overview
**Version:** 1.1  
**Last Updated:** September 6, 2025 - LAYOUT IMPLEMENTATION UPDATE  
**Status:** RIBBON SYSTEM + SETTINGS LAYOUT COMPLETE ✅  
**Purpose:** Define comprehensive visual, behavioral, and functional requirements for TurboSnail Professional Slicer

## ✅ **IMPLEMENTATION STATUS UPDATE**
**September 6, 2025 - RIBBON & SETTINGS LAYOUT COMPLETE:**
- ✅ **System Ribbon (24px)**: Ultra-thin top ribbon with Preferences, Back/Forward, Window controls
- ✅ **Action Ribbon (32px)**: Primary workflow ribbon with Load File, Printer, Filament, Calibration
- ✅ **Horizontal Settings Layout**: Fixed vertical stacking issue - settings now display properly side-by-side
- ✅ **Design Language Compliance**: All settings follow 140px + 140px column layout with proper input types
- ✅ **Professional Input Controls**: DragFloat for dimensions, percentages, checkboxes for booleans
- 🔄 **Next Phase**: Tabbed interface implementation, right metrics panel, 3D viewer integration  

---

# PART I: EXECUTIVE OVERVIEW & HIGH-LEVEL REQUIREMENTS

*This section provides a high-level overview of TurboSnail's design philosophy, core requirements, and strategic direction. Detailed specifications and implementation guidelines follow in Part II.*

---

## 🎯 Mission Statement
**TurboSnail** is a production-grade 3D slicer that combines the familiarity of OrcaSlicer with cutting-edge AI optimization, GPU acceleration, and professional-quality output. It targets both hobbyists and professional makers who demand reliability, speed, and precision.

---

## 🎨 OrcaSlicer-Inspired Design Language

### Design Philosophy & Visual Approach
TurboSnail adopts OrcaSlicer's proven **utilitarian-modern** design language with enhanced intelligence:

**Core Visual Principles:**
- **Minimalist & Modular Structure**: Clean collapsible panels prevent visual overload while retaining feature depth
- **Visual Hierarchy & Intuitive Feedback**: High-contrast color coding with real-time interactive previews
- **CAD-Adjacent Workflow**: Precision-oriented, data-driven inputs with conservative spacing
- **Semantic Grouping**: Tabbed and layered interaction enabling both quick-start and expert routes

### Three-Pane Professional Layout
Following OrcaSlicer's proven workflow structure:

1. **Left Sidebar (Object/Scene Controls)**
   - Build plate management with tree/list of models, modifiers, supports
   - Right-click context menus for all operations (scale, rotate, cut, modifiers)
   - Drag-and-drop STL/3MF import capability

2. **Central Viewport (3D Scene)**
   - OpenGL-based interactive 3D scene with build plate grid
   - Layer preview mode with toolpath visualization
   - Color-coded speed/feature types (perimeter, infill, support, travel)
   - Transform gizmos using CAD standard colors (X=red, Y=green, Z=blue)

3. **Right Sidebar (Settings/Inspector)**
   - Context-sensitive panels adapting to selection
   - Print settings with profile system (Printer/Filament/Print separation)
   - Object properties and per-object parameter overrides
   - Expert mode for granular control

### OrcaSlicer-Based Color System
**Dark-mode foundation** with strategic accent colors following OrcaSlicer's proven palette:

**Base Color Scheme:**
- **Background**: Dark gray base (`#212124` primary, `#2F2F32` secondary)
- **Text**: High-contrast white/light gray for professional readability
- **Accent Colors**:
  - **Green** (`#4CAF50`) - Slice/Export actions, success states
  - **Orange** (`#FF9800`) - Warnings, attention states  
  - **Blue** (`#2196F3`) - Active selections, links
  - **Red** (`#F44336`) - Errors, delete actions

**Preview Visualization Colors:**
- **Yellow** - Perimeter paths
- **Red** - Infill patterns
- **Cyan** - Travel moves
- **Purple** - Support structures
- **Green** - Solid infill/bridges

**Extended Theme System (8 Available):**
1. **OrcaSlicer Classic** (Default) - Dark gray with green/orange/blue accents
2. **Purple Professional** - `#261F40`, `#2E2448`, `#A68DD9`
3. **Ocean Blue** - `#142840`, `#1F3448`, `#4297FA`
4. **Forest Green** - `#142829`, `#1F4833`, `#4DB04F`
5. **Sunset Orange** - `#402614`, `#482E1F`, `#FF8A00`
6. **Ruby Red** - `#401414`, `#481F1F`, `#DE3347`
7. **Golden Amber** - `#332E14`, `#3B361F`, `#FFD700`
8. **Midnight Teal** - `#142E2E`, `#1F3838`, `#00C7C7`

### Interaction Design Philosophy
**Heavy context menu usage** following CAD conventions:
- Right-click menus expose contextual actions throughout interface
- Multi-level tabs and collapsible sections for settings organization
- Inline tooltips with technical explanations for all parameters
- Expert mode toggle for advanced parameter access

### Typography Hierarchy
- **Headers**: Bold, clear hierarchy (H1-H6)
- **Body Text**: Readable sans-serif, minimum 12pt
- **Technical Data**: Monospace for measurements and code
- **Icons**: Consistent emoji-based iconography for quick recognition

### Layout Principles
- **Grid System**: 8px base unit for consistent spacing
- **Sidebar Width**: 320px (optimal for settings panels)
- **Content Areas**: Flexible with minimum 600px width
- **Responsive Design**: Adapts to different screen sizes
- **Z-Index Management**: Clear layering for overlays and dialogs

---

## 🖱️ Interaction & Behavior Design

### User Interface Patterns

#### Navigation & Workflow (OrcaSlicer-Based)
**Top-Level Workflow Tabs** (Following proven OrcaSlicer structure):
- **Prepare**: Model import, object manipulation, print settings configuration
- **Preview**: Layer-by-layer inspection, G-code analysis, toolpath visualization  
- **Device**: Printer connection, file upload, remote monitoring
- **Project**: Multi-model projects, batch processing, template management

**Navigation Principles:**
- **Persistent Navigation**: Tab selection remains across sessions
- **Context Preservation**: Settings and selections maintained when switching tabs
- **Progressive Disclosure**: Expert settings hidden by default, revealed on demand
- **Workflow Guidance**: Visual cues guide users through prepare → preview → device flow

**Interface Elements:**
- **Collapsible Sections**: Settings grouped by category with expand/collapse
- **Right-Click Context Menus**: CAD-style contextual actions throughout interface
- **Breadcrumb Navigation**: Clear indication of current location and depth
- **Status Feedback**: Real-time indication of slicing progress and results

#### Input Controls
- **Sliders**: For numerical ranges with visual feedback
- **Dropdowns**: For preset selections and options
- **Text Fields**: For direct numerical input with validation
- **Checkboxes**: For boolean settings with clear labels
- **Radio Buttons**: For mutually exclusive options

#### Feedback Systems
- **Progress Bars**: For slicing operations with percentage and status
- **Status Indicators**: Color-coded system status
- **Error Messages**: Clear, actionable error descriptions
- **Tooltips**: Contextual help without cluttering interface
- **Notifications**: Non-intrusive alerts for important events

### 3D Viewer Interactions
- **Pan**: Right-click drag or Shift+Left-click drag
- **Rotate**: Left-click drag (intuitive camera control)
- **Zoom**: Mouse wheel with smooth scaling
- **Reset View**: Single-click reset to optimal viewing angle
- **Selection**: Click to select objects/features
- **Manipulation Tools**: Move, Scale, Rotate with visual handles

## 🔬 Advanced Visualization & Technical Features
*Building on OrcaSlicer's foundation with TurboSnail intelligence enhancements*

### Layer-by-Layer Analysis & G-code Inspection
**Granular Print Analysis:**
- **Variable Layer Height Visualization**: Dynamic height mapping with color gradients
- **Toolpath Trajectory Analysis**: Interactive G-code inspection with hover details
- **Feature Type Heat Maps**: Speed, extrusion rate, and print feature visualization
- **Z-Seam Analysis**: Alignment controls with visual feedback for surface quality
- **Support Interface Tuning**: Pattern/density/interface visualization with instant preview

### Real-Time Parameter Visualization
**Live Feedback System:**
- **Print Time Estimation**: Updates dynamically with setting changes
- **Filament Usage Calculation**: Material consumption with cost estimation
- **Quality Score Indicators**: AI-driven printability assessment
- **Problem Zone Detection**: Automatic identification of overhangs, bridges, thin walls
- **Structural Integrity Analysis**: Physics-based failure point prediction

### Enhanced 3D Viewport Features
**Professional 3D Scene Management:**
- **Background Gradient**: Subtle depth perception (dark → lighter horizon)
- **Build Plate Visualization**: Accurate printer bed outlines and textures
- **Axis Gizmos**: Always-visible X/Y/Z orientation indicators
- **Transform Handles**: CAD-standard colored manipulation (X=red, Y=green, Z=blue)
- **Layer Slider**: Smooth Z-axis navigation through sliced layers

### AI-Enhanced Intelligence Features
*TurboSnail's competitive advantages over OrcaSlicer:*
- **18-Point Orientation Analysis**: Multi-objective AI optimization (speed/quality/support)
- **Smart Support Placement**: ML-driven support minimization with quality preservation
- **Adaptive Infill Optimization**: Context-aware density distribution
- **Critical Zone Enhancement**: Automatic failure point reinforcement
- **GPU-Accelerated Preview**: Real-time slicing feedback with OpenCL acceleration

## 🎯 Competitive Positioning & Unique Value

### TurboSnail vs Industry Leaders

**vs OrcaSlicer (Foundation + Intelligence):**
- **Familiar Interface**: Same proven three-pane layout and workflow
- **Enhanced with AI**: 18-point orientation optimization vs manual adjustment
- **GPU Acceleration**: Real-time preview vs CPU-only processing
- **Predictive Analytics**: Failure prediction vs reactive problem solving

**vs PrusaSlicer (Reliability + Speed):**
- **Superior Performance**: GPU acceleration + AI optimization
- **Better Defaults**: Crowdsourced optimal settings vs manual tuning
- **Modern Interface**: Contemporary design vs dated appearance
- **Advanced Features**: Critical zone enhancement, smart width distribution

**vs Cura (Ease + Intelligence):**  
- **Professional Focus**: CAD-adjacent workflow vs consumer-oriented
- **Better Algorithms**: Arachne-style width distribution, advanced infill patterns
- **Faster Processing**: Multi-threaded slicing, GPU acceleration
- **Quality Focus**: Production-grade output vs general use

### Core Differentiators

**1. Intelligence-First Design**
- Every setting recommendation backed by AI analysis
- Continuous learning from community success data
- Automatic optimization without manual intervention

**2. Professional Workflow**
- OrcaSlicer familiarity for seamless adoption
- CAD-adjacent precision and data-driven approach
- Advanced visualization and analysis tools

**3. Performance Leadership**
- GPU acceleration for real-time feedback
- Multi-threaded processing for complex models
- Optimized algorithms for production-scale requirements

**4. Community-Driven Optimization**
- Privacy-first crowdsourced settings database
- Manufacturer-verified optimal parameters
- Continuous improvement through user contributions

---

## 🔧 Functional Requirements

### Core Slicer Functionality

#### Model Support
**Input Formats:**
- STL (primary format)
- 3MF (with metadata support)
- OBJ (with materials)
- PLY (point cloud data)
- STEP/STP (CAD format)

**Model Processing:**
- Automatic mesh validation and repair
- Non-manifold geometry detection
- Triangle count optimization
- Boundary detection and analysis
- Volume and surface area calculations

#### Slicing Engine Requirements
**Quality Settings (OrcaSlicer Compatible):**
- Layer Height: 0.05mm - 0.4mm (0.01mm precision)
- Line Width: 0.2mm - 0.8mm (automatic nozzle scaling)
- Wall Loops: 1-10 perimeters
- Top/Bottom Layers: 1-10 layers
- Seam Position: Nearest, Aligned, Back, Random
- Ironing: Optional with pattern control

**Strength Settings:**
- Infill Density: 0-100% (1% increments)
- Infill Patterns: Grid, Gyroid, Triangular, Cubic, Honeycomb, 3D Honeycomb, Hilbert Curve
- Wall Thickness: 0.4mm - 5.0mm
- Adaptive Layer Height: Automatic optimization
- Thin Wall Detection: Sub-nozzle feature handling

**Speed Control:**
- Outer Wall Speed: 5-200mm/s
- Inner Wall Speed: 5-200mm/s  
- Infill Speed: 10-200mm/s
- Travel Speed: 50-300mm/s
- First Layer Speed: 5-50mm/s
- Acceleration Control: 100-5000mm/s²

**Support Generation:**
- Tree Supports (Auto/Slim)
- Normal Supports (Grid pattern)
- Organic Supports (Experimental)
- Support Density: 5-95%
- Overhang Threshold: 10-89°
- Support Interface Layers: 0-5 layers

#### Advanced Features
**AI Optimization:**
- Automatic model orientation (18 candidate analysis)
- Print time estimation with machine learning
- Failure prediction based on geometry
- Material usage optimization
- Quality vs. speed trade-off analysis

**GPU Acceleration:**
- OpenCL implementation for compatible hardware
- 20x performance improvement for complex models
- Automatic fallback to CPU processing
- Memory management for large models
- Real-time progress feedback

---

## 📊 Performance Requirements

### Speed Benchmarks
- **Simple Models** (<10K triangles): <5 seconds
- **Medium Models** (10K-100K triangles): <30 seconds
- **Complex Models** (>100K triangles): <2 minutes
- **GPU Acceleration**: 20x improvement over CPU-only

### Memory Usage
- **Base Application**: <200MB RAM
- **Model Loading**: Efficient streaming for large files
- **Slicing Process**: Temporary memory scaling with model size
- **Cache Management**: Intelligent cleanup of temporary data

### File Size Limits
- **Model Files**: Up to 2GB STL files supported
- **Triangle Count**: Tested up to 5M triangles
- **G-code Output**: Optimized for minimal file size
- **Memory Footprint**: Scalable architecture

---

## 🔌 Integration Requirements

### File System Integration
- **Drag & Drop**: Native Windows file handling
- **Recent Files**: Persistent history (10 files)
- **File Associations**: Register for 3D model formats
- **Export Options**: Multiple G-code flavors

### Printer Connectivity
- **USB Connection**: Direct printer communication
- **Network Printing**: Wi-Fi enabled printers
- **SD Card Export**: Direct file writing
- **Cloud Integration**: Upload to print services

### Settings Management
- **Profile System**: Printer, Filament, Process presets
- **Import/Export**: OrcaSlicer profile compatibility
- **Backup/Restore**: Configuration data management
- **Version Control**: Settings history tracking

---

## 🛡️ Quality Assurance Requirements

### Testing Framework
- **Unit Tests**: Core algorithm verification
- **Integration Tests**: End-to-end workflow validation
- **Performance Tests**: Speed and memory benchmarks
- **UI Tests**: Interface interaction validation
- **Compatibility Tests**: Multi-format file loading

### Error Handling
- **Graceful Failures**: No crashes, clear error messages
- **Recovery Mechanisms**: Automatic retry for transient errors
- **Logging System**: Comprehensive debug information
- **User Feedback**: Error reporting and diagnostics

---

## 📱 Platform Requirements

### Windows Compatibility
- **Minimum OS**: Windows 10 (64-bit)
- **Recommended**: Windows 11 with hardware acceleration
- **Dependencies**: DirectX 11, Visual C++ Redistributable
- **Installation**: NSIS installer with vcpkg dependencies

### Hardware Requirements
**Minimum:**
- CPU: Intel i3 / AMD Ryzen 3 (2+ cores)
- RAM: 4GB
- GPU: DirectX 11 compatible
- Storage: 500MB installation space

**Recommended:**
- CPU: Intel i5 / AMD Ryzen 5 (4+ cores)
- RAM: 8GB+
- GPU: OpenCL compatible for acceleration
- Storage: 1GB+ for models and cache

---

## 🚀 Future Enhancements

### Planned Features (Roadmap)
- **Multi-material Support**: Advanced purge tower generation
- **Network Printing**: Direct printer communication
- **Cloud Sync**: Settings and model synchronization  
- **Plugin System**: Third-party extension support
- **Mobile Companion**: Remote monitoring app
- **AR/VR Integration**: Immersive model inspection

### Extensibility Points
- **Custom Infill Patterns**: User-defined algorithms
- **Material Database**: Expandable material profiles
- **Printer Profiles**: Community-driven printer database
- **Post-Processing**: Custom G-code modification scripts

---

## 📚 Documentation Requirements

### User Documentation
- **Quick Start Guide**: 5-minute setup and first print
- **Feature Guide**: Comprehensive settings explanation
- **Troubleshooting**: Common issues and solutions
- **Video Tutorials**: Step-by-step visual guides

### Developer Documentation
- **API Reference**: Extension and plugin development
- **Architecture Guide**: System component overview
- **Contributing Guide**: Open source contribution process
- **Build Instructions**: Development environment setup

---

## 🎯 Success Metrics

### User Experience KPIs
- **Time to First Print**: <10 minutes for new users
- **Feature Discovery**: 80% of users find key features within 3 sessions
- **Error Rate**: <1% of slicing operations result in errors
- **User Retention**: 70% of users return within 30 days

### Technical KPIs
- **Performance**: 20x faster than baseline CPU slicing
- **Compatibility**: 99%+ success rate for common 3D formats
- **Stability**: <0.1% crash rate in production usage
- **Memory Efficiency**: <2GB peak usage for largest models

---

## 🔄 Version History

### v1.0 (Current - September 2025)
- Complete OrcaSlicer parameter compatibility
- 3D model viewer with full interaction
- 8 professional themes
- GPU acceleration with OpenCL
- Comprehensive settings system
- File browser with drag & drop

### Future Versions
- v1.1: Network printing and cloud sync
- v1.2: Multi-material support
- v1.3: Plugin system and extensions
- v2.0: Mobile companion and AR integration

---

## 📞 Stakeholder Contacts

**Product Owner:** Development Team  
**UI/UX Designer:** [To be assigned]  
**Technical Lead:** [To be assigned]  
**QA Lead:** [To be assigned]  

---

# PART II: DETAILED SPECIFICATIONS & IMPLEMENTATION GUIDELINES

*This section contains the detailed, technical specifications for implementing the high-level requirements defined in Part I. Each section provides comprehensive guidance for developers, designers, and stakeholders.*

---

### Visual Design Specifications

**Design Foundation**: Based on Vecteezy Modern Dashboard Template (vecteezy_dashboard-user-panel-infographic-admin-panel-modern_25868090)

#### Core Layout Structure
- **System Ribbon**: Ultra-thin top bar (24px height) with system-level functions
  - **Left Section**: Machine Preferences, Back/Forward navigation
  - **Right Section**: Minimize, Close window controls
- **Action Ribbon**: Thin header bar (32px height) with workflow controls
  - **Left Section**: Load File, Printer, Filament, Calibration buttons
  - **Right Section**: Action dropdown (Print, Save Project, Save G-code)
- **Left Sidebar**: 280px wide navigation panel with collapsible sections
- **Main Content Area**: Flexible central workspace for 3D viewer and charts
- **Right Sidebar**: 320px widget panel for settings and status information
- **Card-based Layout**: Rounded corners (8px radius) with subtle shadows

#### System Ribbon Specifications (Top Level)
- **Height**: 24px (ultra-minimal system bar)
- **Left Control Group**:
  - **Preferences**: Gear icon (application behavior settings)
  - **Back/Forward**: Arrow navigation buttons (undo/redo actions)
- **Right Control Group**:
  - **Minimize**: Standard minimize button
  - **Close**: Standard close button (X)
- **Styling**: Flat, minimal design with subtle hover effects
- **Background**: Slightly darker than main theme for distinction

#### Application Preferences System
**Purpose**: Control application behavior, UI settings, and user experience

**Interface Settings**:
- **Theme Selection**: Choose from 6 pre-made themes or custom themes
- **Language**: Multi-language support and localization
- **Units**: Metric/Imperial measurement system preference
- **Window Behavior**: Startup size, remember position, multi-monitor support

**Workflow Preferences**:
- **Auto-save**: Project auto-save frequency and backup location
- **Default Directories**: Set default paths for models, projects, G-code output
- **File Associations**: Register TurboSnail for 3D model file types
- **Recent Files**: Number of recent files to remember

**Performance Settings**:
- **GPU Acceleration**: Enable/disable OpenCL acceleration
- **Memory Management**: Cache size, temporary file cleanup
- **Multi-threading**: CPU core usage optimization
- **Preview Quality**: 3D viewer rendering quality vs performance

**Notification Settings**:
- **Slicing Completion**: Sound/visual alerts when slicing finishes
- **Error Notifications**: How to handle warnings and errors
- **Update Notifications**: Automatic update checking preferences

#### Printer Configuration System (Action Ribbon → Printer)
**Purpose**: Individual printer setup and hardware characterization per machine

**Motion System Settings**:
- **Velocities**: Max X/Y/Z velocities, Travel speed, Print speeds per axis
- **Acceleration**: X/Y/Z acceleration values, Print vs Travel acceleration
- **Jerk Settings**: X/Y/Z jerk values, Junction deviation settings
- **Steps per mm**: Motor step calibration for all axes

**Physical Dimensions**:
- **Build Volume**: X/Y/Z maximum dimensions, Origin position
- **Printable Area**: Actual usable print space vs physical bed size
- **Safe Zones**: No-go areas, endstop positions, probe clearances
- **Axis Limits**: Software endstops, homing positions

**Extruder Configuration**:
- **Extruder Count**: Single/dual/multi-extruder setup
- **Extruder Type**: Direct drive vs Bowden configuration
- **Mixing**: Mixing extruder capabilities, color blending ratios
- **Tool Changing**: Tool change sequences, purge requirements

**Thermal Management**:
- **Hotend**: Maximum temperature, PID values, thermal protection
- **Heated Bed**: Maximum temperature, bed type, PID tuning
- **Heated Chamber**: Chamber heater specs, target temperatures
- **Temperature Sensors**: Thermistor types, ADC configurations

**Bed & Leveling System**:
- **Bed Type**: Glass, PEI, Textured, Magnetic, etc.
- **Bed Mesh Sensor**: BLTouch, Inductive, Capacitive, Load cell
- **Leveling Method**: Manual, Semi-auto, Full auto mesh
- **Tilting Bed**: Kinematic bed support, auto-tilt compensation

**Cooling & Airflow**:
- **Part Cooling**: Fan specifications, duct design, PWM control
- **Hotend Cooling**: Always-on fan settings, thermal protection
- **Chamber Fans**: Circulation fans, exhaust systems
- **Auxiliary Cooling**: Additional cooling zones, custom fan curves

**Enclosure Features**:
- **Enclosure Type**: Open frame, Partial enclosure, Full enclosure
- **Door Detection**: Magnetic sensors, safety interlocks
- **Filtration**: HEPA filters, carbon filters, air quality monitoring
- **Lighting**: LED strips, chamber illumination controls

#### Action Ribbon Specifications (Workflow Level)
- **Height**: 32px (compact workflow controls)
- **Left Control Group**:
  - **Load File**: File browser icon + "Load" (opens file dialog)
  - **Printer**: Printer icon + "Printer" (rapid printer profile selection)
  - **Filament**: Spool icon + "Filament" (material selection)
  - **Calibration**: Target icon + "Calibration" (integrated calibration workflow)

#### Left Sidebar Layout Structure

**Printer Panel - Collapsed View (Default)**:
- **Height**: 60px compact display
- **Machine Type**: Icon + brief description (e.g., "FDM CoreXY")
- **Machine Name**: User-defined printer name (e.g., "Workshop Prusa")
- **Nozzle**: Quick display format "Material/Diameter" (e.g., "Brass/0.4mm")
- **Expand Button**: "⋯" or "▼" to access full configuration

**Printer Panel - Expanded View (On Click)**:
- **Height**: 280px when expanded
- **Full Printer Selection**: Complete brand/model dropdowns
- **Detailed Nozzle Config**: All nozzle materials and diameter options
- **Multi-Printer Management**: Library, switching, profile actions
- **Advanced Settings Button**: Links to comprehensive Printer Configuration dialog

**Filament Panel - Collapsed View (Default)**:
- **Height**: 45px compact display  
- **Material Type**: Icon + type name (e.g., "🟣 PLA")
- **Brand**: Manufacturer name (e.g., "Prusament") 
- **Color**: Color swatch + name (e.g., "🔴 Galaxy Red")
- **Expand Button**: "⋯" or "▼" to access full material settings

**Filament Panel - Expanded View (On Click)**:
- **Height**: 320px when expanded
- **Complete Material Properties**: All thermal, physical, and printing parameters
- **Multi-Material Configuration**: AMS/MMU slot management if applicable
- **Advanced Settings Button**: Links to comprehensive Filament Configuration dialog

**Panel Interaction Design**:
- **Smart Defaults**: Collapsed panels show most critical information
- **Progressive Disclosure**: Users can access detail levels as needed
- **State Persistence**: Remember which panels user prefers expanded
- **Quick Actions**: Most common adjustments available in collapsed view
- **Visual Hierarchy**: Clear distinction between summary and detailed information

#### Print Settings Panel - Tabbed Interface
**Layout Structure**: Horizontal tab navigation with content area below

**Tab Organization** (Left to Right - Adapted from OrcaSlicer):

**1. Quality Tab**
- **Simple View (15 settings)**:
  - Layer Height: 0.20 (dropdown: 0.10, 0.15, 0.20, 0.25, 0.30)
  - Line Width: 0.40 (nozzle diameter based)
  - Seam Position: Aligned (dropdown: Nearest, Aligned, Back, Random)
  - Ironing: ☐ Enable top surface smoothing
  - Wall Generator: Precise Wall ☑ (TurboSnail enhancement)
  - Bridge Detection: ☑ Auto-detect bridges
- **Expert View (45+ settings)**:
  - Variable Layer Height, Resolution settings, Slice gap closing
  - Wall transition settings, Gap fill options, Bridge flow ratio
  - Overhang detection, Precision controls, Arc fitting

**2. Strength Tab**
- **Simple View (18 settings)**:
  - Wall Loops: 3 (range: 1-10)
  - Top Layers: 4, Bottom Layers: 3  
  - Infill Density: 15% (slider: 0-100%)
  - Infill Pattern: Gyroid (dropdown: Grid, Honeycomb, Gyroid, Cubic, Tri-hexagon)
  - Combine Infill: ☐ Every 2 layers
- **Expert View (50+ settings)**:
  - Wall thickness calculations, Alternate perimeters, Shell ordering
  - Advanced infill patterns, Infill/perimeter overlap, Monotonic infill
  - Top surface patterns, Bottom surface settings

**3. Speed Tab**  
- **Simple View (12 settings)**:
  - Print Speed: 50.00 mm/s (outer walls)
  - Infill Speed: 80.00 mm/s  
  - Travel Speed: 150.00 mm/s
  - First Layer Speed: 30.00 mm/s
  - Acceleration: 1000.00 mm/s² 
- **Expert View (35+ settings)**:
  - Per-feature speed controls, Overhang speed reduction
  - Jerk settings, Advanced extrusion smoothing
  - Small perimeter speeds, Bridge speeds

**4. Support Tab**
- **Simple View (8 settings)**:
  - Generate Support: ☐ Auto-generate for overhangs >45°
  - Support Type: Tree (dropdown: Normal, Tree, Organic)
  - Support Density: 15%
  - Support Interface: ☑ Enable interface layers
- **Expert View (40+ settings)**:
  - Support painting tools, Blocker/enforcer regions
  - Interface patterns, Raft settings, Support ironing
  - Advanced tree support parameters, Support filament assignment

**5. Advanced Tab**
- **Simple View (10 settings)**:
  - Spiral Vase: ☐ Single continuous wall
  - Fuzzy Skin: ☐ Surface texture randomization  
  - Adaptive Layers: ☐ Variable layer heights
  - Input Shaping: ☐ Vibration compensation
- **Expert View (60+ settings)**:
  - Custom G-code insertion, Post-processing scripts
  - Advanced pressure advance, Per-object settings override
  - Experimental features, Debug options

**6. Material Tab**
- **Simple View (8 settings)**:
  - Nozzle Temp: 210°C (linked to filament profile)
  - Bed Temp: 60°C (linked to filament profile) 
  - Cooling Fan: 100% (after layer 2)
  - Retraction: 0.80mm / 35.00mm/s
- **Expert View (25+ settings)**:
  - Per-layer temperature control, Advanced cooling curves
  - Material-specific overrides, Pressure advance per material
  - Multi-material purge settings, Temperature tower integration

**View Mode Toggle**:
- **Simple View**: 15-25 essential settings per tab, beginner-friendly
- **Expert View**: 40-80+ comprehensive settings per tab, full control
- **Toggle Location**: Top-right of settings panel
- **State Persistence**: Remember user's preferred view mode

**Setting Display Format**:
- **Left Column**: Setting name/title (left-aligned) - 140px width
- **Right Column**: Value input/control (right-aligned) - 140px width  
- **Total Width**: 280px per setting row
- **Layout**: **HORIZONTAL ONLY** - setting name and control must be side-by-side, never stacked vertically
- **Implementation**: Use ImGui::Columns(2) for proper horizontal alignment

**Value Input Types**:
- **Numerical Values**: DragFloat controls with appropriate precision (e.g., "0.20 mm")
- **Percentage Values**: DragFloat with % suffix and 0-100% range (e.g., "15%")
- **Boolean Settings**: Checkbox controls for on/off features
- **Dropdown Lists**: Combo boxes for predefined options (e.g., infill patterns, materials)
- **Unit Indicators**: Always display units (mm, mm/s, °C, %) in the input field
- **Value Ranges**: Appropriate min/max bounds for each setting type

**Critical Layout Rule**:
❌ **NEVER**: Vertical stacking (setting name above input)
✅ **ALWAYS**: Horizontal layout (setting name left, input right)

**Tab Content Structure**:
- **Tab Height**: 40px with clear typography and icons
- **Content Area**: Scrollable area beneath tabs
- **Section Grouping**: Related settings grouped with subtle dividers
- **Tooltips**: Hover help for all settings in both view modes
- **Real-time Updates**: Values update print preview immediately

**Responsive Behavior**:
- **Tab Overflow**: Horizontal scroll if tabs exceed panel width
- **Active Tab**: Clear visual indication of selected tab
- **Content Height**: Dynamic based on view mode (Simple vs Expert)
- **Setting Density**: Optimal spacing for readability and efficiency

#### Main Workspace - 3D Build Plate Viewer
**Purpose**: Realistic 3D representation of the printer build plate with full model manipulation

**Build Plate Visualization**:
- **Realistic Appearance**: Photo-realistic build surface rendering
- **Surface Types**: Glass, PEI sheet, textured bed, magnetic flexible bed
- **Accurate Dimensions**: True-to-scale build volume representation
- **Grid Overlay**: Optional build plate grid with measurements
- **Safe Zones**: Visual indicators for printable area boundaries
- **Heated Bed Indicator**: Color coding for heated/unheated bed status

**Camera Controls & Navigation**:
- **Pan**: Right-click drag OR Shift+Left-click drag
- **Orbit/Rotate**: Left-click drag for 360° viewing angles  
- **Zoom**: Mouse wheel with smooth scaling (10%-500% range)
- **Reset View**: Double-click or dedicated button for optimal viewing angle
- **Preset Views**: Quick buttons for Top, Front, Side, Isometric views
- **Focus on Model**: Auto-frame selected model in viewport

**Model Manipulation Tools**:
- **Move Tool**: Drag model anywhere on build plate
  - **X/Y Translation**: Free movement within build boundaries
  - **Snap to Grid**: Optional grid-snapping for precise placement
  - **Collision Detection**: Prevent model overlap and boundary violations
  - **Multi-select**: Move multiple models simultaneously

- **Rotate Tool**: 3D rotation with visual handles
  - **X/Y/Z Axis Rotation**: Individual axis rotation with angle indicators
  - **Free Rotation**: Mouse-driven rotation in 3D space
  - **Angle Snapping**: 15°/30°/45° incremental snapping options
  - **Orientation Reset**: Quick reset to default orientation

- **Scale Tool**: Uniform and non-uniform scaling
  - **Uniform Scaling**: Maintain aspect ratio while resizing
  - **Individual Axis**: Scale X, Y, Z independently
  - **Percentage Display**: Real-time scaling percentage feedback
  - **Original Size Reset**: One-click return to imported size

**Interactive Features**:
- **Object Selection**: Click to select models with highlight outline
- **Multi-Selection**: Ctrl+click for multiple model selection
- **Context Menu**: Right-click for model-specific actions
- **Drag & Drop**: Direct file dropping onto build plate
- **Auto-Arrange**: Automatic optimal placement of multiple models
- **Copy/Duplicate**: Ctrl+C/Ctrl+V for model duplication

**Visual Feedback Systems**:
- **Selection Highlight**: Bright outline around selected models
- **Manipulation Handles**: 3D gizmos for move/rotate/scale operations
- **Dimension Display**: Real-time size and position coordinates
- **Print Volume Warning**: Red highlight for models outside boundaries
- **Overhang Visualization**: Color coding for overhangs requiring support

**Rendering & Performance**:
- **High-Quality Rendering**: Smooth model surfaces with proper lighting
- **Level of Detail**: Automatic mesh simplification for large models
- **Smooth Performance**: 60fps interaction even with complex scenes
- **Shadow Casting**: Realistic shadows from models on build plate
- **Material Preview**: Basic material appearance simulation

#### Right Panel - Print Metrics & Status
**Purpose**: Real-time print analysis, statistics, and status monitoring without overlapping center workspace

**Right Panel - Collapsed View (Default)**:
- **Width**: 60px ultra-slim sidebar when fully collapsed
- **Collapse Button**: "◀" button to expand panel
- **Essential Metrics Only**: Print time and filament usage icons with values
- **Status Indicator**: Color-coded print status (Ready/Slicing/Error)

**Right Panel - Standard View (Most Common)**:
- **Width**: 280px standard metrics panel
- **Resize Handle**: Draggable border for custom width adjustment (200px - 500px range)
- **Minimize/Maximize**: "◀/▶" buttons for quick collapse/expand

**Right Panel - Expanded View (Full Details)**:
- **Width**: 400px+ detailed analysis view
- **Scrollable Content**: Full metrics with detailed breakdowns
- **Advanced Analytics**: Layer-by-layer analysis, quality predictions

#### Print Metrics Content Organization

**Essential Metrics Section** (Always Visible):
- **Print Time Estimate**: 2h 34m (with confidence indicator)
- **Filament Usage**: 25.4g / 8.7m / $1.23 cost estimate
- **Layer Count**: 186 layers × 0.20mm
- **Print Volume Utilization**: 23% of build volume used

**Live Slicing Status** (During Processing):
- **Progress Bar**: Real-time slicing progress with percentage
- **Current Operation**: "Generating perimeters... Layer 45/186"
- **Performance Stats**: "GPU Acceleration: 18.2x speedup"
- **ETA**: "Slicing complete in 3.4 seconds"

**Quality Analysis Section** (Expandable):
- **Orientation Score**: 8.7/10 (AI optimization result)
- **Support Requirements**: 15% model volume, removable supports
- **Print Quality Prediction**: High quality (based on settings)
- **Potential Issues**: Overhangs detected on layers 23-28
- **Material Compatibility**: Optimal for PLA at current settings

**Advanced Analytics Section** (Expanded View Only):
- **Layer Preview**: Thumbnail view of critical layers
- **Speed Analysis**: Average speeds per feature type
- **Temperature Zones**: Recommended temperature adjustments
- **Failure Risk Assessment**: Low risk based on geometry analysis

#### Panel Interaction Design

**Dynamic Resizing System**:
```cpp
struct RightPanelState {
    enum PanelMode {
        COLLAPSED = 0,    // 60px - icons only
        STANDARD = 1,     // 280px - standard metrics  
        EXPANDED = 2,     // 400px+ - detailed view
        CUSTOM = 3        // User-defined width
    };
    
    PanelMode current_mode = STANDARD;
    float custom_width = 280.0f;      // User's preferred width
    bool is_resizing = false;         // Currently being resized
    float min_width = 60.0f;          // Minimum collapsed width
    float max_width = 500.0f;         // Maximum expanded width
    
    // State persistence
    bool remember_size = true;        // Remember user's preferred size
    float last_expanded_width = 280.0f; // Restore to this width when expanding
};
```

**Resize Interaction Patterns**:
- **Drag Handle**: 4px draggable border between center and right panel
- **Double-click Toggle**: Double-click border to snap between collapsed/standard
- **Button Controls**: "◀/▶" buttons for quick resize without dragging
- **Keyboard Shortcuts**: Ctrl+R to toggle panel, Ctrl+Shift+R for full expand
- **Smooth Animation**: 200ms easing animation for programmatic resizing

**Content Adaptation Based on Width**:
- **< 150px**: Icons only, minimal text, stacked layout
- **150-250px**: Compact view, abbreviated labels, essential metrics
- **250-350px**: Standard view, full labels, organized sections  
- **> 350px**: Expanded view, detailed analytics, additional insights

#### Center Window Protection

**No Overlap Guarantee**:
- **Fixed Layout**: Right panel never overlaps 3D viewer workspace
- **Responsive Center**: Build plate viewer automatically adjusts to available space
- **Minimum Center Width**: Always maintain at least 400px for 3D viewer
- **Smart Scaling**: 3D viewer maintains aspect ratio as panels resize

**Layout Calculation**:
```cpp
struct LayoutManager {
    float screen_width;           // Total available width
    float left_panel_width;      // Left sidebar width
    float right_panel_width;     // Right metrics panel width
    float min_center_width = 400.0f; // Minimum 3D viewer width
    
    float calculate_center_width() {
        float available = screen_width - left_panel_width - right_panel_width;
        return std::max(available, min_center_width);
    }
    
    void enforce_layout_constraints() {
        float total_panels = left_panel_width + right_panel_width;
        if (total_panels > screen_width - min_center_width) {
            // Auto-collapse panels to maintain center workspace
            right_panel_width = std::min(right_panel_width, 60.0f);
        }
    }
};
```

#### User Experience Features

**Smart Panel Behavior**:
- **Auto-hide During Slicing**: Panel automatically minimizes during intensive operations
- **Context Awareness**: Panel content adapts to current workflow stage
- **Multi-monitor Support**: Panel can be moved to secondary monitor if available
- **Full-screen Mode**: Hide all panels for maximum 3D viewer space (F11)

**Accessibility Features**:
- **Keyboard Navigation**: Full panel control via keyboard
- **Screen Reader Support**: Proper ARIA labels for all metrics
- **High Contrast Mode**: Enhanced visibility for panel borders and content
- **Customizable Fonts**: Adjust text size for better readability

#### Calibration System (Action Ribbon → Calibration)
**Purpose**: Integrated calibration workflow adapted from OrcaSlicer's proven methods

**Calibration Panel - Collapsed View (Default)**:
- **Height**: 50px compact display
- **Active Calibration**: Current calibration status (e.g., "Temperature: Complete ✓")
- **Next Recommended**: Next calibration step (e.g., "Flow Rate: Ready")
- **Progress Indicator**: Overall calibration progress bar (3/9 complete)
- **Expand Button**: "⋯" or "▼" to access full calibration suite

**Calibration Panel - Expanded View (On Click)**:
- **Height**: 400px when expanded with scrollable content
- **Progressive Calibration Workflow** (Ordered sequence):

1. **Temperature Calibration**
   - Purpose: Optimal nozzle/bed temperature
   - Status: ☑ Complete (210°C nozzle, 60°C bed)
   - Action: "Re-run Test" button

2. **Flow Rate Calibration** 
   - Purpose: Extrusion multiplier optimization
   - Status: ☐ Not Started
   - Action: "Start Flow Test" → Auto-generate test print

3. **Pressure Advance**
   - Purpose: Linear advance tuning
   - Status: ☐ Not Started  
   - Action: "Generate PA Test" → Adaptive pressure advance

4. **Retraction Settings**
   - Purpose: String minimization
   - Current: 0.80mm / 35.00mm/s
   - Action: "Optimize Retraction"

5. **Max Volumetric Speed**
   - Purpose: Maximum flow rate
   - Status: ☐ Pending (requires flow rate first)
   - Result: Will update speed limits automatically

6. **Advanced Calibrations**:
   - VFA Speed Test: ☐ Resonance frequency analysis
   - Input Shaping: ☐ Vibration compensation  
   - Tolerance Test: ☐ Dimensional accuracy
   - Cornering: ☐ Jerk/junction optimization

**Calibration Workflow Features**:
- **One-Click Generation**: Auto-create calibration prints with current settings
- **Automatic Application**: Results automatically update printer/material profiles  
- **Per-Material Storage**: Calibration results saved per filament type
- **Progress Tracking**: Visual indicators for completed/pending calibrations
- **Intelligent Sequencing**: Calibrations unlock in optimal order
- **Results Integration**: Values automatically populate relevant settings tabs

## COMPREHENSIVE ORCASLICER RESEARCH & FEATURE ANALYSIS

*Based on extensive research of OrcaSlicer's complete feature set, interface design, and capabilities - to be adapted to TurboSnail's philosophy and design language.*

### OrcaSlicer Settings Organization Structure

#### Process Settings Categories:

**1. Quality Settings**
- **Layer Height**: Variable layer heights, adaptive layers
- **Line Width**: Outer/inner wall width, infill line width, support line width
- **Seam**: Seam position (nearest, aligned, back, random), seam gap, wipe settings
- **Precision**: Precise wall feature, resolution settings, slice gap closing radius
- **Ironing**: Top surface smoothing with pattern control and spacing
- **Wall Generator**: Wall ordering, overlap settings, wall transition
- **Walls and Surfaces**: Wall loops, alternate extra perimeters, gap fill
- **Bridging**: Bridge settings, bridge flow ratio, bridge speed
- **Overhangs**: Overhang threshold, fan speed overrides, slow down settings

**2. Strength Settings**
- **Walls**: Wall loops, wall thickness, outer/inner wall order
- **Top and Bottom Shells**: Top/bottom layers, shell thickness, monotonic infill
- **Infill**: Density percentage (0-100%), infill patterns (grid, honeycomb, gyroid, tri-hexagon, cubic, etc.)
- **Fill Patterns**: Advanced patterns with rotation templates
- **Advanced Settings**: Infill/perimeter overlap, combine infill, infill direction

**3. Speed Settings**
- **Initial Layer Speed**: First layer speed controls for adhesion
- **Other Layers Speed**: Outer/inner perimeter, small perimeter, infill speeds
- **Overhang Speed**: Automatic slowdown for overhangs by angle
- **Travel Speed**: Non-printing movement speeds
- **Acceleration**: Print/travel acceleration, first layer acceleration
- **Jerk (XY)**: Junction deviation, cornering speed controls
- **Advanced Extrusion Rate Smoothing**: Flow smoothing algorithms

**4. Support Settings**
- **Support**: Auto support generation, overhang threshold, support density
- **Raft**: Raft layers, raft separation distance
- **Support Filament**: Multi-material support interfaces (PVA, HIPS)
- **Support Ironing**: Support interface smoothing
- **Advanced Support**: Support blocker/enforcer painting tools
- **Tree Supports**: Organic support structures, branch angles, tip diameter

**5. Multimaterial Settings**
- **Prime Tower**: Tower generation, size, purge volumes
- **Filament for Features**: Assign materials to specific features
- **Ooze Prevention**: Wiping, retraction between tools
- **Flush Options**: Purge settings, flush multipliers per material
- **Advanced Multimaterial**: Color change settings, tool change sequences

**6. Other Settings**
- **Skirt**: Skirt loops, distance from object, minimum extrusion length
- **Brim**: Brim width, brim ear detection, brim-object gap
- **Special Mode**: Spiral vase, fuzzy skin settings
- **Fuzzy Skin**: Surface texture randomization, thickness, point distance
- **G-Code Output**: Custom G-code, start/end sequences, layer change scripts
- **Post Processing Scripts**: Custom processing workflows
- **Notes**: Project documentation and settings notes

### OrcaSlicer 3D Viewer & Model Manipulation Features

#### 3D Viewport Capabilities:
- **Camera Controls**: Rotate, zoom, pan with mouse/touchpad
- **View Modes**: Solid, wireframe, X-ray view for internal inspection
- **Layer Preview**: Layer-by-layer slicing preview with scrubbing
- **Real-time Updates**: Immediate visual feedback for all setting changes
- **Multiple View Angles**: Preset views (front, back, left, right, top, bottom)

#### Model Manipulation Tools:
- **Move Tool**: 
  - XYZ axis constraints with numerical input
  - Drag handles for precise positioning
  - Grid snapping for alignment
  - Multi-object selection and movement
  
- **Rotate Tool**:
  - Individual axis rotation with angle input
  - Free rotation with 3D manipulation rings
  - Auto-orient feature for optimal printing orientation
  - Rotation snapping (15°, 30°, 45° increments)
  
- **Scale Tool**:
  - Uniform and non-uniform scaling
  - Percentage or dimensional input
  - Maintain aspect ratio options
  - Real-time dimension display
  
- **Mirror Tool**: Flip objects along any axis
- **Cut Tool**: Split objects with plane cutting
- **Auto-Orient**: AI-powered orientation optimization

#### Build Plate Features:
- **Multi-Plate Support**: Organize large projects across multiple plates
- **Plate Management**: Add/remove/customize plate settings
- **Auto-Arrange**: Optimal object placement algorithms
- **Collision Detection**: Prevent object overlap
- **Print Area Visualization**: Clear boundaries and safe zones
- **Build Volume Display**: Accurate printer dimensions

#### Advanced Interface Features:
- **Object List Panel**: Hierarchical object management
- **Settings Inheritance**: Per-object setting overrides
- **Support Painting**: Manual support placement/removal tools
- **Seam Painting**: Custom seam placement control
- **Variable Layer Height**: Paint variable layer heights directly on model
- **Color Painting**: Multi-color assignment for multimaterial printing

### OrcaSlicer Calibration System

#### Built-in Calibration Tests:
1. **Temperature Tower**: Optimal nozzle/bed temperature finding
2. **Flow Rate Calibration**: Extrusion multiplier optimization
3. **Pressure Advance**: Linear advance/pressure advance tuning
4. **Retraction Test**: String minimization settings
5. **Max Volumetric Speed**: Maximum flow rate determination
6. **Tolerance Test**: Dimensional accuracy verification
7. **Cornering Calibration**: Jerk/junction deviation optimization
8. **Input Shaping**: Vibration compensation for quality improvement
9. **VFA (Vibration Frequency Analysis)**: Resonance speed identification

#### Calibration Features:
- **Automated Test Generation**: One-click calibration print creation
- **Results Integration**: Automatic application of calibrated values
- **Progressive Calibration**: Ordered sequence for optimal results
- **Per-Filament Profiles**: Material-specific calibration storage
- **Advanced Calibration**: Adaptive pressure advance, per-layer settings

### Key Differentiating Features to Adapt:

1. **Precise Wall Technology**: Zero overlap between walls for dimensional accuracy
2. **Adaptive Pressure Advance**: Dynamic pressure compensation
3. **Advanced Support Interface**: Customizable support interaction layers
4. **Multimaterial Optimization**: Smart purge tower generation and waste reduction
5. **Real-time Preview**: Immediate visual feedback for all changes
6. **Progressive Settings Disclosure**: Basic/Advanced view modes
7. **Per-Object Settings**: Individual object parameter overrides
8. **Integrated Calibration Workflow**: Built-in test suite with automatic application
9. **Smart Auto-Arrange**: Optimization algorithms for build plate utilization
10. **Advanced Visualization**: Layer preview, cross-section views, path visualization

#### Filament Configuration System (Action Ribbon → Filament)
**Purpose**: Comprehensive material characterization and multi-filament management

**Basic Material Properties**:
- **Material Type**: Primary classification dropdown
  - PLA, ABS, PETG, TPU, ASA, PC, PA (Nylon), PPS, PEEK, etc.
- **Material Subtype**: Refined classification based on type
  - PLA: Standard, PLA+, Silk, Wood-fill, Metal-fill, Carbon fiber
  - ABS: Standard, ABS+, Fire retardant, ESD-safe, High-temp
  - TPU: Shore hardness variants (85A, 90A, 95A, etc.)
- **Brand**: Manufacturer selection (Prusament, Hatchbox, eSUN, Polymaker, etc.)
- **Color**: Color selection with hex code and visual preview
- **Diameter**: 1.75mm, 2.85mm, 3.0mm with tolerance specification

**Thermal Characteristics**:
- **Print Temperature**: Minimum/Maximum range with recommended default
- **Bed Temperature**: Heated bed temperature recommendation
- **Chamber Temperature**: For enclosed printers (if applicable)
- **Softening Temperature**: Glass transition temperature (Tg)
- **Heat Deflection**: Temperature at which material deforms under load
- **Thermal Expansion**: Linear expansion coefficient

**Physical Properties**:
- **Density**: Material density (g/cm³) for accurate weight calculations
- **Shore Hardness**: For flexible materials (Shore A/D scale)
- **Tensile Strength**: Ultimate tensile strength (MPa)
- **Elastic Modulus**: Material stiffness (GPa)
- **Impact Resistance**: Izod/Charpy impact values

**Shrinkage & Dimensional Accuracy**:
- **X/Y Shrinkage**: Horizontal shrinkage percentage
- **Z Shrinkage**: Vertical/layer shrinkage percentage  
- **Warping Tendency**: Low/Medium/High warping classification
- **Dimensional Tolerance**: Expected dimensional accuracy (±mm)

**Printing Parameters**:
- **Print Speed**: Recommended printing speeds for this material
- **Retraction Settings**: Distance and speed optimized for material
- **Cooling Requirements**: Part cooling fan settings and recommendations
- **Layer Adhesion**: Interlayer bonding characteristics
- **Support Compatibility**: How well material works with supports

**Cost & Supply Chain**:
- **Price per kg**: Material cost for project cost estimation
- **Supplier**: Primary supplier/distributor information
- **Lead Time**: Typical delivery/availability timeframe
- **Shelf Life**: Storage life and degradation timeline
- **Storage Requirements**: Temperature, humidity, UV protection needs

**Multi-Material System Configuration**:
- **AMS/Multi-Material Detection**: Automatic detection of multi-material systems
  - **AMS (Automatic Material System)**: Bambu Lab AMS integration
  - **MMU**: Prusa Multi Material Unit support
  - **ERCF**: Enraged Rabbit Carrot Feeder compatibility
  - **Custom Systems**: User-defined multi-material setups
- **No AMS/Single Material**: Standard single-filament configuration
- **Material Slot Assignment**: For multi-material systems
  - **Slot Configuration**: Assign materials to physical slots (Slot 1-8+)
  - **Active Material**: Currently loaded material per slot
  - **Material Compatibility**: Cross-slot material compatibility checking
  - **Purge Requirements**: Purge volume and tower settings per material transition

**Multi-Material Printing Features**:
- **Material Transitions**: Automatic purge tower generation and optimization
- **Color Changes**: Layer-based color/material switching
- **Support Interface**: Dedicated support materials (PVA, HIPS, breakaway)
- **Multi-Property Printing**: Rigid + flexible, conductive + insulator combinations
- **Waste Optimization**: Minimize purge waste through smart material sequencing

**Multi-Filament Management**:
- **Filament Library**: Organized database of all configured materials
- **Quick Selection**: Rapid switching between frequently used materials
- **Slot Management**: Visual slot assignment and material tracking
- **Compatibility Matrix**: Automatic nozzle/temperature/multi-material compatibility checking
- **Usage Tracking**: Material consumption history and remaining spool estimates per slot
- **Profile Sharing**: Export/import filament profiles and multi-material configurations
- **Runout Detection**: Integration with filament sensors and automatic pausing
- **Right Control Group**:
  - **Action Dropdown**: Single dropdown button with options:
    - "🖨️ Print" (send to printer)
    - "💾 Save Project" (save .turbo project file)
    - "📄 Save G-code" (export sliced G-code)
- **Button Styling**: Flat design, 24px height, 8px padding, hover effects
- **Spacing**: 12px between button groups, 8px between individual buttons

#### Theming System & Color Palettes

**Theme Architecture**: Fully customizable theming system with 6 pre-made themes and user customization capabilities

**Pre-made Themes:**

1. **Purple Professional** (Default)
   - Primary: `#2A1B3D`, Secondary: `#3D2A5A`, Accent: `#8B5CF6`
   - Text: `#FFFFFF` / `#B4A7D1`

2. **Ocean Blue**  
   - Primary: `#1E3A8A`, Secondary: `#1D4ED8`, Accent: `#3B82F6`
   - Text: `#FFFFFF` / `#DBEAFE`

3. **Forest Green**
   - Primary: `#14532D`, Secondary: `#166534`, Accent: `#22C55E` 
   - Text: `#FFFFFF` / `#DCFCE7`

4. **Sunset Orange**
   - Primary: `#9A3412`, Secondary: `#C2410C`, Accent: `#F97316`
   - Text: `#FFFFFF` / `#FED7AA`

5. **Ruby Red**
   - Primary: `#991B1B`, Secondary: `#DC2626`, Accent: `#EF4444`
   - Text: `#FFFFFF` / `#FECACA`

6. **Midnight Charcoal**
   - Primary: `#171717`, Secondary: `#262626`, Accent: `#737373`
   - Text: `#FFFFFF` / `#D4D4D4`

**Universal Status Colors** (consistent across all themes):
- **Success**: `#10B981` (Green for positive metrics)
- **Warning**: `#F59E0B` (Amber for warnings)  
- **Danger**: `#EF4444` (Red for errors)
- **Info**: `#3B82F6` (Blue for information)

#### Theme Customization System
- **Color Picker Interface**: Real-time preview for all color variables
- **Component Preview**: Live preview of all UI components with new colors
- **Export/Import**: `.turbo-theme` files for sharing custom themes
- **Theme Marketplace**: Built-in browser for community-shared themes
- **Reset Options**: Quick reset to default or any pre-made theme
- **Advanced Mode**: Access to gradient stops, opacity values, and shadow colors

#### Typography Hierarchy
- **Headers**: `Segoe UI Bold, 18-24px` for section titles
- **Body Text**: `Segoe UI Regular, 14px` for main content  
- **Labels**: `Segoe UI Semibold, 12px` for form labels and captions
- **Metrics**: `Segoe UI Bold, 28-32px` for large numbers and statistics
- **Technical Data**: `Consolas, 12px` for G-code and measurements

#### Component Specifications
- **Metric Cards**: 240px × 80px with icon, value, and label layout
- **Navigation Items**: 40px height with 16px icons and hover effects
- **Input Fields**: 200px width, 36px height with purple borders
- **Buttons**: Primary (purple), Secondary (outlined), sizes 32px/40px height
- **Charts/Graphs**: Responsive containers with purple/green accent colors

#### Spacing System (8px Grid)
- **Base Unit**: 8px for all margins and padding
- **Section Spacing**: 24px (3 units) between major sections  
- **Component Spacing**: 16px (2 units) between related components
- **Element Spacing**: 8px (1 unit) between small elements
- **Content Margins**: 24px from container edges

### Interaction Design Patterns  
- Detailed user workflows
- Input validation rules
- Error handling patterns
- Accessibility compliance

### Technical Implementation
- Code architecture patterns
- API specifications
- Database schemas
- Performance optimization guidelines

### Testing & Quality Assurance
- Test case specifications
- Acceptance criteria
- Performance benchmarks
- Security requirements

---

*This document is a living specification that evolves with the product. All team members are encouraged to contribute improvements and updates.*