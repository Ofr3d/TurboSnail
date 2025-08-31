# Mako Slicer Project Structure Plan

## Directory Tree
```
Mako/
├── README.md                    # Project overview and build instructions
├── CMakeLists.txt              # Main build configuration
├── FEATURES_TRACKER.md         # Development progress tracker
├── claude.md                   # Claude instructions (existing)
├── 
├── src/
│   ├── core/                   # Core slicer engine
│   │   ├── geometry/           # Geometry processing
│   │   │   ├── mesh_analyzer.hpp/.cpp     # CGAL-based mesh analysis
│   │   │   ├── ray_caster.hpp/.cpp        # Embree ray-casting engine
│   │   │   ├── manifold_utils.hpp/.cpp    # Manifold Boolean operations
│   │   │   └── geometry_types.hpp         # Common geometric types
│   │   │
│   │   ├── io/                 # File input/output
│   │   │   ├── file_reader.hpp/.cpp       # STL/3MF/OBJ reader
│   │   │   ├── gcode_writer.hpp/.cpp      # G-code output
│   │   │   └── metadata_cache.hpp/.cpp    # 3MF metadata handling
│   │   │
│   │   ├── slicing/            # Core slicing algorithms
│   │   │   ├── layer_generator.hpp/.cpp   # Layer-by-layer slicing
│   │   │   ├── infill_generator.hpp/.cpp  # Infill patterns
│   │   │   ├── perimeter_generator.hpp/.cpp # Wall/perimeter logic
│   │   │   └── support_generator.hpp/.cpp # Support structure generation
│   │   │
│   │   └── config/             # Configuration system
│   │       ├── print_config.hpp/.cpp      # Print parameters
│   │       ├── printer_profile.hpp/.cpp   # Printer-specific settings
│   │       └── material_profile.hpp/.cpp  # Material properties
│   │
│   ├── algorithms/             # Advanced algorithms
│   │   ├── width_distribution/ # Smart width distribution
│   │   │   ├── arachne_analyzer.hpp/.cpp  # Arachne integration
│   │   │   ├── visibility_optimizer.hpp/.cpp # Visibility-based optimization
│   │   │   └── physics_validator.hpp/.cpp # Physics constraints
│   │   │
│   │   ├── toolpath/           # Toolpath optimization
│   │   │   ├── tsinghua_pathfinder.hpp/.cpp # Advanced pathfinding
│   │   │   ├── segment_chainer.hpp/.cpp     # Continuous path chaining
│   │   │   └── crossing_optimizer.hpp/.cpp # Grid crossing strategies
│   │   │
│   │   ├── orientation/        # Part orientation optimization
│   │   │   ├── feature_extractor.hpp/.cpp  # Geometric feature analysis
│   │   │   ├── multi_objective.hpp/.cpp    # Multi-objective optimization
│   │   │   ├── ml_predictor.hpp/.cpp       # ML-based scoring
│   │   │   └── printer_aware.hpp/.cpp      # Printer-specific logic
│   │   │
│   │   └── critical_zones/     # Critical zone enhancement
│   │       ├── zone_detector.hpp/.cpp      # Critical zone detection
│   │       └── adhesion_enhancer.hpp/.cpp  # Adhesion improvements
│   │
│   ├── ai/                     # AI/ML components
│   │   ├── genetic_optimizer/  # Genetic algorithm optimization
│   │   │   ├── population.hpp/.cpp         # Population management
│   │   │   ├── fitness.hpp/.cpp           # Fitness function
│   │   │   └── evolution.hpp/.cpp         # Evolution logic
│   │   │
│   │   └── models/             # ML models
│   │       ├── lstm_predictor.hpp/.cpp     # LSTM for failure prediction
│   │       └── gradient_booster.hpp/.cpp   # Gradient boosting
│   │
│   ├── utils/                  # Utility functions
│   │   ├── math_utils.hpp/.cpp            # Mathematical utilities
│   │   ├── performance_timer.hpp/.cpp     # Performance measurement
│   │   ├── logging.hpp/.cpp              # Logging system
│   │   └── memory_pool.hpp/.cpp          # Memory management
│   │
│   └── main.cpp                # Application entry point
│
├── include/                    # Public headers (if building as library)
│   └── mako/                  # Main include directory
│       ├── slicer.hpp         # Main slicer interface
│       └── types.hpp          # Public type definitions
│
├── libs/                       # Third-party libraries
│   ├── CGAL/                  # CGAL computational geometry
│   ├── manifold/              # Manifold Boolean operations
│   ├── embree/                # Intel Embree ray-tracing
│   ├── lib3mf/                # 3MF file format
│   └── eigen/                 # Linear algebra
│
├── tests/                      # Unit and integration tests
│   ├── unit/                  # Unit tests
│   │   ├── geometry/          # Geometry module tests
│   │   ├── algorithms/        # Algorithm tests
│   │   └── utils/             # Utility tests
│   │
│   ├── integration/           # Integration tests
│   │   ├── full_pipeline/     # End-to-end pipeline tests
│   │   └── performance/       # Performance benchmarks
│   │
│   └── data/                  # Test data
│       ├── stl/               # STL test files
│       ├── 3mf/               # 3MF test files
│       └── expected/          # Expected output files
│
├── tools/                      # Development and utility tools
│   ├── mesh_validator/        # Standalone mesh validation tool
│   ├── benchmark_runner/      # Performance benchmarking tool
│   └── config_generator/      # Configuration file generator
│
├── docs/                       # Documentation
│   ├── api/                   # API documentation
│   ├── algorithms/            # Algorithm explanations
│   ├── performance/           # Performance analysis
│   └── examples/              # Usage examples
│
├── scripts/                    # Build and development scripts
│   ├── build.sh/.bat          # Build scripts
│   ├── test.sh/.bat           # Testing scripts
│   └── setup_deps.sh/.bat     # Dependency setup
│
└── config/                     # Default configuration files
    ├── printers/              # Printer profiles
    ├── materials/             # Material profiles
    └── presets/               # Print presets
```

## Build System Strategy

### CMake Configuration
- Main `CMakeLists.txt` with modular sub-projects
- Separate libraries for each major component
- Optional components (can disable AI features if ML libraries unavailable)
- Cross-platform support (Windows, Linux, macOS)

### Dependency Management
- Use vcpkg or Conan for C++ dependencies
- Git submodules for source-included libraries
- CMake ExternalProject for complex builds

### Key Design Principles
1. **Modularity**: Each feature in separate library
2. **Simplicity**: Minimal dependencies per module  
3. **Testability**: Clear interfaces for unit testing
4. **Performance**: Optimized data structures and algorithms
5. **Maintainability**: Clear separation of concerns

## Implementation Strategy
1. Start with core geometry engine (Phase 1)
2. Build each module incrementally
3. Add comprehensive tests for each component
4. Validate with benchmark datasets (Thingi10K)
5. Profile and optimize performance-critical paths