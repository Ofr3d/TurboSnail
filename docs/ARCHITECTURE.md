# TurboSnail Modular Architecture

## 📁 **MODULAR CODEBASE STRUCTURE**

### 🎯 **Design Principles**
- **Logic** → **Libraries** → **Behavior** → **Design** → **UI Components**
- **Short & Light**: Each module focused on single responsibility
- **Clean Separation**: Clear interfaces between modules
- **Easy Testing**: Each component independently testable
- **Maintainability**: Changes isolated to specific modules

### 🏗️ **CORE MODULES**

```
src/
├── core/                    # Core business logic
│   ├── algorithms/         # Slicing algorithms (modular)
│   ├── geometry/          # Geometry primitives  
│   ├── ai/               # AI optimization modules
│   └── performance/      # Performance optimization
├── engine/                # Processing engines
│   ├── slicer/           # Main slicing engine
│   ├── gcode/            # G-code generation
│   └── gpu/              # GPU acceleration  
├── io/                   # Input/Output handling
│   ├── loaders/          # File format loaders
│   ├── exporters/        # Export formats
│   └── validation/       # Input validation
├── config/               # Configuration management
│   ├── materials/        # Material profiles
│   ├── printers/         # Printer profiles
│   └── presets/          # Quality presets
├── gui/                  # User interface
│   ├── components/       # Reusable UI components
│   ├── panels/           # Main interface panels
│   ├── dialogs/          # Dialog windows
│   └── themes/           # Theme system
├── utils/                # Shared utilities
│   ├── math/             # Mathematical utilities
│   ├── memory/           # Memory management
│   └── logging/          # Logging system
└── platform/             # Platform-specific code
    ├── windows/          # Windows-specific
    ├── directx/          # DirectX integration
    └── opencl/           # OpenCL GPU code
```

### 🔧 **MODULE RESPONSIBILITIES**

**Core Modules**: Pure business logic, no dependencies on UI or platform
**Engine Modules**: Processing pipelines, depend only on core
**IO Modules**: File handling, validation, format conversion
**Config Modules**: Settings, profiles, user preferences
**GUI Modules**: User interface, depends on all other modules
**Utils Modules**: Shared functionality used everywhere
**Platform Modules**: OS/hardware specific implementations

### 📋 **INTERFACE CONTRACTS**

Each module exposes clean C++ interfaces:
- **Header-only** for templates and inline functions
- **Clear APIs** with documented parameters
- **Error handling** through exceptions or return codes
- **Resource management** through RAII
- **Thread safety** where required

### 🎨 **EXAMPLE MODULE STRUCTURE**

```cpp
// geometry/primitives/point.hpp
namespace turbo_snail::geometry::primitives {
    class Point3D {
        // Clean, focused interface
    };
}

// engine/slicer/mesh_slicer.hpp  
namespace turbo_snail::engine::slicer {
    class MeshSlicer {
        // Depends only on geometry primitives
    };
}

// gui/panels/model_viewer.hpp
namespace turbo_snail::gui::panels {
    class ModelViewer {
        // Depends on geometry, uses engine results
    };
}
```