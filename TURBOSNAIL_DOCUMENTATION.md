# TurboSnail 3D Interface Documentation

## Overview
TurboSnail is a comprehensive 3D printing slicer interface built with Three.js, featuring an intuitive 3D workspace with advanced controls and professional-grade settings management.

## System Architecture

### Core Components
- **Three.js 3D Engine**: Handles all 3D rendering and scene management
- **Print Bed**: 300x300mm build volume on XY plane (corrected from XZ plane)
- **Navigation System**: Full 3D camera controls (rotate, pan, zoom)
- **UI Overlay System**: Glass-morphism panels that don't obscure 3D scene
- **Settings Management**: Dynamic UI generation from structured data

### File Structure
```
D:\TurboSnail\
├── web_interface_final.html      # Main application file
├── icon_test.html               # Icon testing interface
└── ui\
    ├── turbo_snail_settings_analysis.md    # Simple vs Advanced mode analysis
    ├── orca_slicer_authentic_settings.md   # Authentic settings data
    └── complete_settings_list.md          # Complete settings taxonomy
```

## 3D Scene Configuration

### Print Bed Orientation
- **Position**: Centered at origin (0, 0, 0)
- **Plane**: XY plane (corrected from XZ for proper 3D slicer convention)
- **Rotation**: 180° around Y-axis for proper orientation
- **Size**: 300x300mm build volume
- **Material**: Transparent with grid overlay for visibility

### Camera Setup
- **Default Position**: (0, 50, 400) - looking down at printbed from above
- **Target**: Origin (0, 0, 0)
- **Controls**:
  - Left-click + drag: Rotate camera around printbed
  - Right-click + drag: Pan camera
  - Mouse wheel: Zoom in/out
  - Double-click: Reset camera to default view

### Axis System
- **X Axis**: Red, extends horizontally (left-right)
- **Y Axis**: Green, extends vertically (up-down)
- **Z Axis**: Blue, extends depth (front-back)
- **Indicator**: Positioned in top-left corner with proper 3D orientation

## User Interface Components

### Floating Overlay Panels
Glass-morphism design with backdrop blur for transparency:

#### Left Sidebar - Print Settings
- **Width**: 280px
- **Position**: Top-left (20px from edges)
- **Tabs**: Quality, Strength, Supports, Bed Adhesion, Multimaterial, Extras
- **Mode Toggle**: Simple/Advanced modes
- **Settings**: Dynamic generation from structured data

#### Right Sidebar - Controls & Metrics
- **Width**: 320px
- **Position**: Top-right (20px from edges)
- **Sections**:
  - Printer Metrics (temperature, speed, progress)
  - Slice Projections (time, material, layer info)
  - Live Controls (print, pause, cancel)
  - Settings Buttons (material, printer, filament)

#### Bottom Bar - Layer Navigation
- **Position**: Bottom center
- **Controls**:
  - Layer slider (0-100%)
  - Current layer display
  - Model dissection controls

### Settings Management System

#### Data Structure
```javascript
const settings = {
    "layer_height": {
        type: "range",
        min: 0.06,
        max: 0.56,
        step: 0.01,
        default: 0.2,
        unit: "mm",
        precision_options: [0.06, 0.08, 0.10, 0.12, 0.14, 0.16, 0.18, 0.20, 0.24, 0.28, 0.30, 0.32, 0.36, 0.40, 0.42, 0.48, 0.56]
    }
    // ... complete settings taxonomy
};
```

#### UI Component Types
1. **Range Sliders**: For continuous values (layer height, temperature, speed)
2. **Dropdowns**: For discrete selections (patterns, materials, modes)
3. **Toggles**: For boolean settings (enable/disable features)
4. **Number Inputs**: For precise numerical values

#### Settings Categories

##### Quality Settings
- Layer height, First layer height, Line width
- Resolution, Seam position, Scarf joint
- Elephant foot compensation, XY hole compensation

##### Strength Settings
- Wall loops, Top/Bottom shell layers
- Infill density and patterns
- Wall generator (Classic/Arachne)
- Infill/wall overlap

##### Support Settings
- Enable support, Support type (Normal/Tree/Organic)
- Threshold angle, Support density
- Interface layers, Z distances
- Tree support customization

##### Bed Adhesion Settings
- Skirt/brim configuration
- Raft settings
- Draft shield

##### Material Settings
- Temperature profiles
- Cooling settings
- Flow rate, Filament properties
- Material-specific parameters

## Interactive Features

### 3D Navigation
- **Mouse Controls**: Intuitive camera manipulation
- **Zoom Levels**: Double increments for precise control
- **View Reset**: Double-click to return to default view
- **Axis Locking**: Proper XYZ orientation maintained

### Settings Validation
- **Range Checking**: All inputs validated against min/max values
- **Material Profiles**: Automatic configuration based on material type
- **Dependency Management**: Settings show/hide based on selections
- **Real-time Updates**: Immediate feedback on parameter changes

### Visual Feedback
- **Hover Effects**: Interactive elements respond to mouse
- **Active States**: Clear indication of selected options
- **Transition Animations**: Smooth UI state changes
- **Responsive Design**: Adapts to different screen sizes

## Technical Implementation

### Three.js Integration
```javascript
// Scene setup
scene = new THREE.Scene();
scene.background = new THREE.Color(0xf8f9fa);

// Camera configuration
camera = new THREE.PerspectiveCamera(
    45,
    window.innerWidth / window.innerHeight,
    0.1,
    1000
);
camera.position.set(0, 50, 400);
camera.lookAt(0, 0, 0);

// Renderer with anti-aliasing
renderer = new THREE.WebGLRenderer({
    canvas: document.getElementById('canvas'),
    antialias: true
});
```

### Event Handling
```javascript
// Mouse interaction state
let isDragging = false;
let isPanning = false;
let previousMousePosition = { x: 0, y: 0 };

// Navigation controls
canvas.addEventListener('mousedown', onMouseDown);
canvas.addEventListener('mousemove', onMouseMove);
canvas.addEventListener('mouseup', onMouseUp);
canvas.addEventListener('wheel', onMouseWheel);
canvas.addEventListener('dblclick', resetCamera);
```

### UI Generation
```javascript
function createUIComponent(settingKey, settingData) {
    const setting = settingData;
    let componentHTML = '';

    switch (setting.type) {
        case "range":
            componentHTML = `
                <div class="setting-control">
                    <label>${formatSettingName(settingKey)}</label>
                    <input type="range"
                           min="${setting.min}"
                           max="${setting.max}"
                           step="${setting.step}"
                           value="${setting.default}"
                           onchange="updateSetting('${settingKey}', this.value)">
                    <span class="value-display">${setting.default}${setting.unit || ''}</span>
                </div>`;
            break;
        // ... other component types
    }

    return componentHTML;
}
```

## Settings Reference

### Simple Mode (10 Essential Settings)
1. **Layer Height**: 0.06-0.56mm (Quality control)
2. **Wall Loops**: 1-10 (External strength)
3. **Infill Density**: 0-100% (Internal strength)
4. **Support Enable**: Toggle (Overhang support)
5. **Bed Adhesion**: Skirt/Brim/Raft (First layer adhesion)
6. **Material Type**: PLA/PETG/ABS/TPU (Temperature profiles)
7. **Print Speed**: 10-200mm/s (Time vs quality)
8. **Nozzle Temperature**: 150-350°C (Material specific)
9. **Bed Temperature**: 0-150°C (Material specific)
10. **Cooling**: 0-100% (Part cooling fan)

### Advanced Mode (Complete Control)
- **100+ settings** across all categories
- **Expert-level controls** for every parameter
- **Material optimization** settings
- **Speed optimization** profiles
- **Quality optimization** tools
- **Special modes** (spiral vase, fuzzy skin, ironing)

## Browser Compatibility

### Supported Browsers
- **Chrome/Edge**: Full feature support
- **Firefox**: Full feature support
- **Safari**: Full feature support
- **Mobile**: Limited support (touch controls not implemented)

### Performance Considerations
- **GPU Acceleration**: Required for 3D rendering
- **Memory Usage**: Moderate (single 3D scene)
- **Frame Rate**: 60 FPS target
- **Responsive**: Adapts to window resizing

## Development Notes

### Key Technical Decisions
1. **Printbed Plane**: Corrected from XZ to XY plane for industry standard
2. **Camera System**: Professional 3D application navigation
3. **UI Architecture**: Non-obstructive overlay design
4. **Settings System**: Dynamic generation from authentic data
5. **Interaction Model**: Mouse-based 3D manipulation

### Known Limitations
- **Touch Support**: Not implemented for mobile devices
- **Multi-selection**: Ctrl+click for multiple object selection
- **Undo/Redo**: Basic implementation only
- **File Import/Export**: Placeholder functionality

### Future Enhancements
- **G-code Preview**: Visualize toolpaths
- **Multi-extruder Support**: Advanced color management
- **Simulation Mode**: Print time estimation
- **Cloud Integration**: Profile synchronization
- **Plugin System**: Extensibility framework

## Troubleshooting

### Common Issues
1. **Black Screen**: Check WebGL support in browser
2. **Poor Performance**: Update GPU drivers or reduce detail
3. **Control Issues**: Ensure canvas has focus
4. **Settings Not Saving**: Check browser localStorage permissions

### Debug Commands
Open browser console and use:
- `scene.children.length` - Check scene objects
- `camera.position` - Verify camera position
- `renderer.info` - Performance statistics

---

This documentation covers the complete TurboSnail 3D interface implementation. For specific technical questions or feature requests, refer to the source code files in the project directory.