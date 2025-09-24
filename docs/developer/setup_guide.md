# Developer Setup Guide

## Table of Contents
1. [Prerequisites](#prerequisites)
2. [Development Environment Setup](#development-environment-setup)
3. [Building TurboSnail](#building-turbosnail)
4. [Testing Framework](#testing-framework)
5. [Debugging Setup](#debugging-setup)
6. [IDE Integration](#ide-integration)
7. [Contribution Guidelines](#contribution-guidelines)
8. [Code Style and Standards](#code-style-and-standards)

## Prerequisites

### System Requirements

#### Minimum Requirements
- **Operating System**: Windows 10 64-bit (version 1903 or later)
- **Processor**: Intel Core i5 or AMD equivalent
- **Memory**: 16GB RAM
- **Storage**: SSD with 20GB+ free space
- **Graphics**: DirectX 11 compatible GPU with 2GB+ VRAM

#### Recommended Requirements
- **Operating System**: Windows 10/11 64-bit (latest version)
- **Processor**: Intel Core i7/i9 or AMD Ryzen 7/9
- **Memory**: 32GB+ RAM
- **Storage**: NVMe SSD with 50GB+ free space
- **Graphics**: NVIDIA RTX 3060 or AMD equivalent with 8GB+ VRAM

### Required Software

#### Core Development Tools
- **Visual Studio 2022**: Community, Professional, or Enterprise edition
  - C++ development workload
  - CMake tools for Visual Studio
  - Windows 10/11 SDK
  - .NET Desktop development

#### Build System
- **CMake**: Version 3.27 or higher
- **vcpkg**: C++ package manager
- **Git**: Version control system
- **Python**: 3.8+ for build scripts

#### Additional Tools
- **Git LFS**: Large file storage support
- **Visual Studio Code**: Optional, for general editing
- **7-Zip**: File compression utility
- **WiX Toolset**: For creating installers (optional)

### Optional but Recommended

#### GPU Development
- **NVIDIA CUDA Toolkit**: For CUDA development (if applicable)
- **AMD ROCm**: For AMD GPU development (if applicable)
- **Intel oneAPI**: For Intel GPU development (if applicable)

#### Performance Analysis
- **Visual Studio Profiler**: CPU performance analysis
- **NVIDIA Nsight**: GPU performance analysis
- **Intel VTune**: CPU/GPU performance analysis

#### Documentation
- **Doxygen**: API documentation generation
- **Markdown Editors**: VS Code with Markdown extensions
- **Graphviz**: For diagram generation

## Development Environment Setup

### Step 1: Install Visual Studio 2022

1. **Download Visual Studio Installer**
   ```bash
   # Download from official Microsoft website
   # Or use winget (Windows Package Manager)
   winget install Microsoft.VisualStudio.2022.Community
   ```

2. **Install Required Workloads**
   - **Desktop development with C++**
   - **.NET desktop development**
   - **Windows 10/11 SDK**
   - **CMake tools for Visual Studio**

3. **Configure Visual Studio**
   - Install any available updates
   - Set up your Microsoft account (if using Community edition)
   - Configure extensions and themes

### Step 2: Install Build Tools

#### Install CMake
```bash
# Download from official website or use winget
winget install Kitware.CMake

# Verify installation
cmake --version
```

#### Install Git
```bash
# Install Git for Windows
winget install Git.Git

# Configure Git
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"
git config --global core.autocrlf true
```

#### Install Python
```bash
# Install Python 3.8+
winget install Python.Python.3.11

# Add Python to PATH
# Verify installation
python --version
pip --version
```

### Step 3: Clone Repository

```bash
# Clone the repository
git clone https://github.com/turbosnail/turbosnail.git
cd turbosnail

# Initialize submodules
git submodule update --init --recursive

# Install Git LFS (if needed)
git lfs install
git lfs pull
```

### Step 4: Setup vcpkg

#### Install vcpkg
```bash
# Clone vcpkg
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg

# Run bootstrap script
.\bootstrap-vcpkg.bat

# Integrate with Visual Studio
.\vcpkg integrate install

# Return to project root
cd ..
```

#### Install Dependencies
```bash
# Install dependencies using vcpkg
.\vcpkg\vcpkg.exe install boost:x64-windows
.\vcpkg\vcpkg.exe install imgui:x64-windows
.\vcpkg\vcpkg.exe install assimp:x64-windows
.\vcpkg\vcpkg.exe install clipper2:x64-windows
.\vcpkg\vcpkg.exe install spdlog:x64-windows
.\vcpkg\vcpkg.exe install nlohmann-json:x64-windows
.\vcpkg\vcpkg.exe install fmt:x64-windows
.\vcpkg\vcpkg.exe install opencl:x64-windows
.\vcpkg\vcpkg.exe install gtest:x64-windows
.\vcpkg\vcpkg.exe install benchmark:x64-windows
```

### Step 5: Environment Configuration

#### Set Environment Variables
```bash
# Add to System Environment Variables
setx TURBOSNAIL_ROOT "%CD%"
setx VCPKG_ROOT "%CD%\vcpkg"
setx BOOST_ROOT "%CD%\vcpkg\installed\x64-windows"
setx OPENCL_ROOT "%CD%\vcpkg\installed\x64-windows"

# Add to PATH
setx PATH "%PATH%;%CD%\build\bin"
```

#### Create Development Scripts
Create `dev_setup.bat`:
```batch
@echo off
set TURBOSNAIL_ROOT=%CD%
set VCPKG_ROOT=%CD%\vcpkg
set BOOST_ROOT=%CD%\vcpkg\installed\x64-windows
set OPENCL_ROOT=%CD%\vcpkg\installed\x64-windows

echo Development environment configured!
echo TurboSnail Root: %TURBOSNAIL_ROOT%
echo vcpkg Root: %VCPKG_ROOT%
echo Boost Root: %BOOST_ROOT%
echo OpenCL Root: %OPENCL_ROOT%
```

## Building TurboSnail

### Step 1: Configure CMake

#### Using Command Line
```bash
# Create build directory
mkdir build
cd build

# Configure CMake
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DVCPKG_TARGET_TRIPLET=x64-windows ^
    -DTURBOSNAIL_ENABLE_TESTS=ON ^
    -DTURBOSNAIL_ENABLE_BENCHMARKS=ON ^
    -DTURBOSNAIL_ENABLE_EXAMPLES=ON ^
    -DTURBOSNAIL_ENABLE_DOCS=ON
```

#### Using Visual Studio
1. Open Visual Studio 2022
2. File → Open → CMake...
3. Navigate to project root and select `CMakeLists.txt`
4. Wait for CMake to configure the project
5. Select build configuration (Release/Debug)

### Step 2: Build the Project

#### Using Command Line
```bash
# Build all targets
cmake --build . --config Release

# Build specific target
cmake --build . --config Release --target TurboSnail

# Build with parallel jobs
cmake --build . --config Release --parallel 8
```

#### Using Visual Studio
1. Select build configuration (Release/Debug)
2. Build → Build Solution (Ctrl+Shift+B)
3. Or build specific targets from Solution Explorer

### Step 3: Run Tests

#### Using CTest
```bash
# Run all tests
ctest -C Release --output-on-failure

# Run specific test suite
ctest -C Release -R "unit_tests" --output-on-failure

# Run tests with verbose output
ctest -C Release --verbose --output-on-failure
```

#### Using Visual Studio Test Explorer
1. Test → Test Explorer
2. Wait for tests to discover
3. Run all tests or select specific tests
4. View test results and output

### Step 4: Build Configurations

#### Debug Configuration
```bash
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DTURBOSNAIL_ENABLE_TESTS=ON ^
    -DTURBOSNAIL_ENABLE_DEBUG_SYMBOLS=ON
```

#### Release Configuration
```bash
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DTURBOSNAIL_ENABLE_TESTS=ON ^
    -DTURBOSNAIL_ENABLE_OPTIMIZATIONS=ON
```

#### RelWithDebInfo Configuration
```bash
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=RelWithDebInfo ^
    -DTURBOSNAIL_ENABLE_TESTS=ON ^
    -DTURBOSNAIL_ENABLE_DEBUG_SYMBOLS=ON
```

## Testing Framework

### Unit Tests

#### Google Test Integration
TurboSnail uses Google Test for unit testing:

```cpp
#include <gtest/gtest.h>
#include "turbo_snail/slice_engine.hpp"

class SliceEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        engine = std::make_unique<turbo_snail::SliceEngine>();
    }

    void TearDown() override {
        engine.reset();
    }

    std::unique_ptr<turbo_snail::SliceEngine> engine;
};

TEST_F(SliceEngineTest, Initialization) {
    EXPECT_TRUE(engine->initialize());
    EXPECT_TRUE(engine->isInitialized());
}

TEST_F(SliceEngineTest, ModelLoading) {
    ASSERT_TRUE(engine->loadModel("test_cube.stl"));
    EXPECT_TRUE(engine->isModelLoaded());
}
```

#### Running Tests
```bash
# Build tests
cmake --build . --config Release --target build_all_tests

# Run unit tests
.\bin\Release\unit_tests.exe

# Run with GTest filters
.\bin\Release\unit_tests.exe --gtest_filter="SliceEngineTest.*"
```

### Integration Tests

#### Test Structure
Integration tests verify component interaction:

```cpp
#include "turbo_snail/integration_test.hpp"

class IntegrationTest : public turbo_snail::IntegrationTest {
protected:
    void SetUp() override {
        // Setup test environment
        setupTestEnvironment();
    }

    void TearDown() override {
        // Cleanup test environment
        cleanupTestEnvironment();
    }
};

TEST_F(IntegrationTest, FullSlicingPipeline) {
    // Test complete slicing pipeline
    testFullPipeline();
}
```

#### Running Integration Tests
```bash
# Build integration tests
cmake --build . --config Release --target integration_tests

# Run integration tests
.\bin\Release\integration_tests.exe
```

### Performance Tests

#### Benchmark Integration
TurboSnail uses Google Benchmark for performance testing:

```cpp
#include <benchmark/benchmark.h>
#include "turbo_snail/slice_engine.hpp"

static void BM_SliceBenchmark(benchmark::State& state) {
    turbo_snail::SliceEngine engine;
    engine.initialize();
    engine.loadModel("benchmark_model.stl");

    for (auto _ : state) {
        turbo_snail::SliceData result;
        engine.sliceModel(result);
    }
}
BENCHMARK(BM_SliceBenchmark);

BENCHMARK_MAIN();
```

#### Running Benchmarks
```bash
# Build benchmarks
cmake --build . --config Release --target benchmarks

# Run benchmarks
.\bin\Release\benchmarks.exe

# Run with specific filter
.\bin\Release\benchmarks.exe --benchmark_filter="SliceBenchmark"
```

### Test Coverage

#### Code Coverage Tools
- **OpenCppCoverage**: C++ code coverage analysis
- **Visual Studio Coverage**: Built-in coverage tools

#### Generating Coverage Reports
```bash
# Install OpenCppCoverage
.\vcpkg\vcpkg.exe install opencppcoverage:x64-windows

# Run coverage analysis
OpenCppCoverage.exe --sources ./src -- ./bin/Release/unit_tests.exe

# Generate HTML report
OpenCppCoverage.exe --sources ./src --export_type=html:coverage_report -- ./bin/Release/unit_tests.exe
```

## Debugging Setup

### Visual Studio Debugging

#### Configuration
1. **Debug Configuration**: Set up Debug build with debug symbols
2. **Working Directory**: Set to project root
3. **Environment Variables**: Configure development environment
4. **Symbol Loading**: Enable Microsoft symbol servers

#### Breakpoints and Debugging
```cpp
#include "turbo_snail/slice_engine.hpp"

void debugSliceEngine() {
    turbo_snail::SliceEngine engine;
    engine.initialize();

    // Set breakpoint here
    engine.loadModel("debug_model.stl");

    // Step through code
    turbo_snail::SliceData result;
    engine.sliceModel(result);
}
```

#### Debugging Tips
- **Conditional Breakpoints**: Set conditions for breakpoint activation
- **Data Breakpoints**: Break when memory changes
- **Call Stack**: Examine function call hierarchy
- **Watch Window**: Monitor variable values
- **Memory Window**: Inspect raw memory
- **Disassembly**: View assembly code

### GPU Debugging

#### OpenCL Debugging
```cpp
#include "turbo_snail/gpu/gpu_acceleration.hpp"

void debugGpuAcceleration() {
    turbo_snail::GPUAccelerator gpu;

    // Enable GPU debugging
    gpu.enableDebugMode(true);
    gpu.enableValidation(true);

    // Execute GPU code
    gpu.executeKernel("slice_kernel", parameters);

    // Check for errors
    auto error = gpu.getLastError();
    if (error != turbo_snail::GPUError::NONE) {
        std::cerr << "GPU Error: " << gpu.getErrorMessage() << std::endl;
    }
}
```

#### GPU Profiling
```cpp
void profileGpuOperations() {
    turbo_snail::GPUProfiler profiler;

    // Start profiling
    profiler.start();

    // Execute GPU operations
    gpu.executeKernel("slice_kernel", parameters);

    // Stop profiling and get results
    profiler.stop();
    auto results = profiler.getResults();

    std::cout << "GPU Execution Time: " << results.execution_time << " ms" << std::endl;
    std::cout << "Memory Usage: " << results.memory_usage << " MB" << std::endl;
}
```

### Memory Debugging

#### Memory Leak Detection
```cpp
#define _CRTDBG_MAP_ALLOC
#include <stdlib.h>
#include <crtdbg.h>

void detectMemoryLeaks() {
    // Enable memory leak detection
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    // Allocate and deallocate memory
    int* leak = new int[100];
    // Forgot to delete - will be detected as leak

    // At program exit, leaks will be reported
}
```

#### Address Sanitizer (ASan)
```bash
# Configure CMake with ASan
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DTURBOSNAIL_ENABLE_ASAN=ON

# Build with ASan
cmake --build . --config Debug

# Run with ASan
.\bin\Debug\turbo_snail.exe
```

## IDE Integration

### Visual Studio Integration

#### Project Structure
1. **Solution Explorer**: Navigate source files
2. **Class View**: View class hierarchy
3. **Test Explorer**: Run and debug tests
4. **Performance Profiler**: Analyze performance
5. **Code Analysis**: Static analysis and warnings

#### Keyboard Shortcuts
- **F5**: Start debugging
- **Ctrl+F5**: Start without debugging
- **F9**: Toggle breakpoint
- **F10**: Step over
- **F11**: Step into
- **Shift+F11**: Step out
- **Ctrl+K, Ctrl+F**: Format document
- **Ctrl+Shift+B**: Build solution

#### Extensions and Tools
- **CMake Tools**: CMake integration
- **Visual C++ Tools for CMake**: Enhanced C++ support
- **Image Watch**: Image debugging
- **Memory Usage**: Memory profiling
- **Performance Profiler**: Performance analysis

### VS Code Integration

#### VS Code Setup
1. **Install VS Code**: Download from official website
2. **Install Extensions**:
   - C/C++
   - CMake
   - CMake Tools
   - C++ Intellisense
   - GitLens
   - Debugger for C++

#### Configuration Files
Create `.vscode/c_cpp_properties.json`:
```json
{
    "configurations": [
        {
            "name": "Win32",
            "includePath": [
                "${workspaceFolder}/**",
                "${workspaceFolder}/vcpkg/installed/x64-windows/include"
            ],
            "defines": [
                "_DEBUG",
                "UNICODE",
                "_UNICODE"
            ],
            "compilerPath": "cl.exe",
            "cStandard": "c17",
            "cppStandard": "c++17",
            "intelliSenseMode": "windows-msvc-x64"
        }
    ],
    "version": 4
}
```

Create `.vscode/launch.json`:
```json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "TurboSnail Debug",
            "type": "cppvsdbg",
            "request": "launch",
            "program": "${workspaceFolder}/build/bin/Debug/turbo_snail.exe",
            "args": [],
            "stopAtEntry": false,
            "cwd": "${workspaceFolder}",
            "environment": [],
            "console": "externalTerminal"
        }
    ]
}
```

### Clang/LLVM Integration

#### Clang Setup
```bash
# Install LLVM via winget
winget install LLVM.LLVM

# Add LLVM to PATH
setx PATH "%PATH%;C:\Program Files\LLVM\bin"

# Verify installation
clang --version
clang++ --version
```

#### CMake Configuration for Clang
```bash
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_C_COMPILER=clang-cl.exe ^
    -DCMAKE_CXX_COMPILER=clang-cl.exe ^
    -DCMAKE_BUILD_TYPE=Release
```

## Contribution Guidelines

### Code of Conduct

#### Community Guidelines
- **Be Respectful**: Treat all contributors with respect
- **Be Constructive**: Provide helpful feedback
- **Be Inclusive**: Welcome contributors from all backgrounds
- **Be Professional**: Maintain professional standards

#### Reporting Issues
1. **Search Existing Issues**: Check if your issue already exists
2. **Create New Issue**: Use appropriate issue template
3. **Provide Details**: Include steps to reproduce, expected behavior, actual behavior
4. **Include Environment**: OS, version, hardware information

### Pull Request Process

#### Branch Strategy
```bash
# Create feature branch
git checkout -b feature/your-feature-name

# Make changes and commit
git add .
git commit -m "feat: add new feature"

# Push to remote
git push origin feature/your-feature-name

# Create pull request
```

#### Pull Request Template
```markdown
## Description
Brief description of changes made

## Type of Change
- [ ] Bug fix (non-breaking change which fixes an issue)
- [ ] New feature (non-breaking change which adds functionality)
- [ ] Breaking change (fix or feature that would cause existing functionality to not work as expected)
- [ ] Documentation update
- [ ] Performance improvement

## Testing
- [ ] Unit tests pass
- [ ] Integration tests pass
- [ ] Performance tests pass
- [ ] Manual testing completed

## Checklist
- [ ] Code follows project style guidelines
- [ ] Self-review of code completed
- [ ] Documentation updated if necessary
- [ ] No breaking changes (or breaking changes documented)
```

#### Code Review Process
1. **Submit PR**: Create pull request with clear description
2. **Automated Checks**: CI/CD pipeline runs automatically
3. **Peer Review**: At least one developer must approve
4. **Changes Addressed**: Respond to review comments
5. **Final Approval**: Merge after all requirements met

### Version Control Best Practices

#### Commit Messages
```bash
# Format: <type>(<scope>): <description>
# Types: feat, fix, docs, style, refactor, test, chore

feat(slicing): add adaptive layer height algorithm
fix(gui): resolve memory leak in settings panel
docs(api): update documentation for plugin system
style(format): apply consistent code formatting
refactor(engine): optimize mesh processing pipeline
test(unit): add tests for new slicing algorithm
chore(build): update CMake configuration
```

#### Branch Naming
```bash
feature/your-feature-name
bugfix/issue-number-description
docs/documentation-update
perf/performance-improvement
test/test-enhancement
build/build-system-update
```

#### Git Workflow
```bash
# Sync with main branch
git fetch origin
git checkout main
git pull origin main

# Create feature branch
git checkout -b feature/new-feature

# Work on feature
git add .
git commit -m "feat: add new feature"

# Rebase on main if needed
git fetch origin
git rebase origin/main

# Push and create PR
git push origin feature/new-feature
```

## Code Style and Standards

### C++ Coding Standards

#### General Guidelines
- **C++17 Standard**: Use modern C++ features
- **RAII**: Resource Acquisition Is Initialization pattern
- **Smart Pointers**: Use `std::unique_ptr`, `std::shared_ptr`, `std::weak_ptr`
- **Const Correctness**: Use `const` wherever possible
- **Exception Safety**: Write exception-safe code

#### Naming Conventions
```cpp
// Classes and structs: PascalCase
class SliceEngine;
struct Triangle;

// Functions and methods: camelCase
void loadModel(const std::string& filename);
bool isInitialized() const;

// Variables: camelCase
std::string modelName;
bool isLoaded;

// Constants: UPPER_SNAKE_CASE
const double PI = 3.14159265359;
const int MAX_THREADS = 16;

// Member variables: m_camelCase
class MyClass {
private:
    std::string m_name;
    bool m_initialized;
};

// File names: snake_case.cpp/.hpp
slice_engine.hpp
model_loader.cpp
```

#### Code Organization
```cpp
// Header guards: #pragma once or traditional include guards
#pragma once

// Include order: system headers, project headers, local headers
#include <memory>
#include <vector>
#include <string>

#include "turbo_snail/types.hpp"
#include "turbo_snail/slice_engine.hpp"

#include "mesh_loader.hpp"

// Namespace: turbo_snail
namespace turbo_snail {

// Class declaration
class MyClass {
public:
    // Public interface
    MyClass();
    ~MyClass();

    // Methods
    void initialize();
    void process();

private:
    // Private implementation
    void internalProcess();
    std::string m_name;
};

} // namespace turbo_snail
```

#### Code Style Examples
```cpp
// Good: Modern C++ with smart pointers
auto mesh = std::make_shared<Mesh>();
auto loader = std::unique_ptr<MeshLoader>(new MeshLoader());

// Bad: Raw pointers without clear ownership
Mesh* mesh = new Mesh();
MeshLoader* loader = new MeshLoader();

// Good: Range-based for loops
for (const auto& triangle : mesh->triangles) {
    processTriangle(triangle);
}

// Bad: Traditional for loops with index
for (size_t i = 0; i < mesh->triangles.size(); ++i) {
    processTriangle(mesh->triangles[i]);
}

// Good: Const references for large objects
void processMesh(const Mesh& mesh);

// Bad: Pass by value for large objects
void processMesh(Mesh mesh);
```

### Documentation Standards

#### Header Documentation
```cpp
/**
 * @file slice_engine.hpp
 * @brief Core slicing engine for TurboSnail
 * @author TurboSnail Team
 * @version 1.0.0
 * @date 2024-09-24
 */

#pragma once

namespace turbo_snail {

/**
 * @class SliceEngine
 * @brief Core slicing engine that transforms 3D models into G-code
 *
 * The SliceEngine provides the main functionality for converting 3D models
 * into printable G-code. It supports multiple file formats, various slicing
 * algorithms, and GPU acceleration.
 *
 * @note This class is thread-safe for concurrent operations
 * @warning Ensure proper initialization before use
 * @see GCodeGenerator, MeshLoader
 */
class SliceEngine {
public:
    /**
     * @brief Construct a new Slice Engine object
     * @throws std::runtime_error if initialization fails
     */
    SliceEngine();

    /**
     * @brief Destroy the Slice Engine object
     */
    ~SliceEngine();

    /**
     * @brief Initialize the slicing engine
     * @return true if initialization successful
     * @return false if initialization failed
     * @note Call getLastError() for error details
     */
    bool initialize();

    /**
     * @brief Load a 3D model from file
     * @param filename Path to the model file
     * @return true if model loaded successfully
     * @return false if model loading failed
     * @throws std::invalid_argument if filename is empty
     * @see getSupportedFormats()
     */
    bool loadModel(const std::string& filename);

    // ... other methods
};

} // namespace turbo_snail
```

#### Inline Documentation
```cpp
class SliceEngine {
public:
    bool loadModel(const std::string& filename) {
        // Validate input parameters
        if (filename.empty()) {
            m_last_error = "Filename cannot be empty";
            return false;
        }

        try {
            // Load the model using appropriate loader
            auto loader = createLoader(filename);
            m_mesh = loader->load(filename);

            // Validate loaded mesh
            if (!validateMesh(m_mesh)) {
                m_last_error = "Invalid mesh data";
                return false;
            }

            return true;
        } catch (const std::exception& e) {
            m_last_error = std::string("Failed to load model: ") + e.what();
            return false;
        }
    }

private:
    std::shared_ptr<Mesh> m_mesh;           ///< Current loaded mesh
    std::string m_last_error;               ///< Last error message
    bool m_initialized = false;             ///< Engine initialization status
};
```

### Testing Standards

#### Unit Test Structure
```cpp
#include <gtest/gtest.h>
#include "turbo_snail/slice_engine.hpp"

namespace turbo_snail::tests {

class SliceEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup test environment
        engine = std::make_unique<SliceEngine>();
        ASSERT_TRUE(engine->initialize());
    }

    void TearDown() override {
        // Cleanup test environment
        engine.reset();
    }

    std::unique_ptr<SliceEngine> engine;
};

TEST_F(SliceEngineTest, Initialization) {
    EXPECT_TRUE(engine->isInitialized());
    EXPECT_EQ(engine->getStatus(), "Ready");
}

TEST_F(SliceEngineTest, ModelLoading) {
    // Test successful loading
    EXPECT_TRUE(engine->loadModel("test_cube.stl"));
    EXPECT_TRUE(engine->isModelLoaded());

    // Test loading invalid file
    EXPECT_FALSE(engine->loadModel("nonexistent.stl"));
    EXPECT_FALSE(engine->isModelLoaded());
    EXPECT_NE(engine->getLastError().find("Failed to load"), std::string::npos);
}

TEST_F(SliceEngineTest, Slicing) {
    // Load test model
    ASSERT_TRUE(engine->loadModel("test_cube.stl"));

    // Configure settings
    SliceSettings settings;
    settings.layer_height = 0.2;
    settings.infill_density = 20;

    // Slice model
    SliceData result;
    EXPECT_TRUE(engine->sliceModel(settings, result));

    // Validate results
    EXPECT_GT(result.layers.size(), 0);
    EXPECT_GT(result.total_time, 0);
}

} // namespace turbo_snail::tests
```

#### Benchmark Structure
```cpp
#include <benchmark/benchmark.h>
#include "turbo_snail/slice_engine.hpp"

namespace turbo_snail::benchmarks {

static void BM_ModelLoading(benchmark::State& state) {
    SliceEngine engine;
    engine.initialize();

    for (auto _ : state) {
        bool result = engine.loadModel("benchmark_model.stl");
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_ModelLoading);

static void BM_Slicing(benchmark::State& state) {
    SliceEngine engine;
    engine.initialize();
    engine.loadModel("benchmark_model.stl");

    SliceSettings settings;
    settings.layer_height = 0.2;
    settings.infill_density = 20;

    for (auto _ : state) {
        SliceData result;
        bool success = engine.sliceModel(settings, result);
        benchmark::DoNotOptimize(success);
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_Slicing);

} // namespace turbo_snail::benchmarks
```

---

## Development Checklist

□ [ ] Install Visual Studio 2022 with required workloads
□ [ ] Install CMake, Git, and Python
□ [ ] Clone repository and initialize submodules
□ [ ] Setup vcpkg and install dependencies
□ [ ] Configure build environment
□ [ ] Build project successfully
□ [ ] Run all tests and ensure they pass
□ [ ] Setup debugging environment
□ [ ] Configure IDE integration
□ [ ] Learn coding standards and guidelines
□ [ ] Set up code formatting tools
□ [ ] Create first test or contribution

## Getting Help

- **Documentation**: [docs.turbosnail.com](https://docs.turbosnail.com)
- **Developer Forum**: [dev.turbosnail.com](https://dev.turbosnail.com)
- **GitHub Issues**: [github.com/turbosnail/turbosnail/issues](https://github.com/turbosnail/turbosnail/issues)
- **Discord**: [discord.gg/turbosnail](https://discord.gg/turbosnail)

---

**Setup Guide Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024