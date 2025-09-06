# TurboSnail Minimal Architecture

## 🎯 **ENGINEERING PRINCIPLES**
**SMART** → **LOGICAL** → **MINIMAL** → **MODULAR** → **CLEAR** → **EASY TO MAINTAIN**

## 📁 **MINIMAL MODULE STRUCTURE**

```
src/
├── core/              # Essential data types (no behavior)
│   ├── types.hpp     # Point3D, Triangle, Color, ViewConfig  
│   └── mesh.hpp      # Mesh container + bounds calculation
├── io/               # File operations (single responsibility)
│   └── loader.hpp    # Load any file format → Mesh
├── render/           # Display operations (single responsibility)  
│   └── viewer.hpp    # Mesh + ViewConfig → Screen pixels
├── config/           # Settings (static data)
│   └── filaments.hpp # Filament presets (name, color, temps)
└── app/              # Application logic (orchestration)
    └── turbo_snail_app.hpp # Main app state + user actions
```

## 🧠 **LOGICAL SEPARATION**

**Data** (`core/`) → **Operations** (`io/`, `render/`) → **Configuration** (`config/`) → **Orchestration** (`app/`)

### **SMART Dependencies**:
- `core/` depends on nothing (pure data)  
- `io/` depends only on `core/` (loads data)
- `render/` depends only on `core/` (displays data)
- `config/` depends only on `core/` (configures data)  
- `app/` depends on everything (orchestrates)

## 🔧 **MINIMAL INTERFACES** 

### **File Loading** (CLEAR)
```cpp
Mesh mesh = Loader::load_file("model.stl");  // One function, any format
```

### **3D Rendering** (SIMPLE)  
```cpp  
Viewer::render_mesh(mesh, view_config, width, height);  // One function, any mode
```

### **Filament Selection** (LOGICAL)
```cpp
Color color = Filaments::get_preset(index)->color;  // Static access, no objects
```

### **Application Control** (MODULAR)
```cpp
TurboSnailApp app;
app.load_model("file.stl");    // User action
app.set_filament(2);           // User action  
app.set_view_mode(WIREFRAME);  // User action
app.run();                     // Display loop
```

## ⚡ **MAINTAINABILITY BENEFITS**

1. **CLEAR**: Each file has ONE purpose
2. **MINIMAL**: No unnecessary abstractions or complexity
3. **TESTABLE**: Each module can be tested independently  
4. **DEBUGGABLE**: Issues isolated to specific modules
5. **EXTENSIBLE**: Add features by adding modules, not changing existing ones

## 📋 **MIGRATION STRATEGY**

1. **Phase 1**: Create new minimal modules (parallel to existing code)
2. **Phase 2**: Update main application to use new modules  
3. **Phase 3**: Remove old monolithic code
4. **Phase 4**: Test and verify all functionality preserved

This architecture ensures **every line of code has a clear purpose** and **every module is easy to understand and maintain**.