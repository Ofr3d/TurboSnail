cmake_minimum_required(VERSION 3.15)

project(TurboSnail
    VERSION 1.0.0
    DESCRIPTION "The Intelligent Production Slicer for Makers"
    LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler-specific options
if(MSVC)
    add_compile_options(/W3)  # Reduced warning level
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /DNDEBUG)
    endif()
else()
    add_compile_options(-Wall -Wextra)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -DNDEBUG)
    endif()
endif()

# Find packages
find_package(Threads REQUIRED)

# Find vcpkg packages
find_package(clipper2 CONFIG QUIET)
if(clipper2_FOUND)
    message(STATUS "Found Clipper2: Advanced polygon operations available")
    add_definitions(-DHAVE_CLIPPER2)
else()
    message(STATUS "Clipper2 not found: Using basic polygon operations")
endif()

# Build utilities
add_library(turbo_snail_utils
    src/utils/logging.cpp
    src/utils/math_utils.cpp
    src/utils/performance_timer.cpp
    src/utils/memory_pool.cpp
)

# Build geometry types (core geometric primitives)
add_library(turbo_snail_geometry
    src/core/geometry/geometry_types.cpp
)

# Build I/O system
add_library(turbo_snail_io
    src/io/multi_format_loader.cpp
)

# Build advanced algorithms
add_library(turbo_snail_algorithms
    src/algorithms/geometry/advanced_polygon_ops.cpp
    src/algorithms/pathfinding/smart_width_distributor.cpp
    src/algorithms/toolpath/critical_zone_optimizer.cpp
    src/core/ai/orientation_optimizer.cpp
)

# Build basic slicing system (minimal dependencies)
add_library(turbo_snail_slicing
    src/core/geometry/mesh_plane_intersection.cpp
)

# Build performance systems
add_library(turbo_snail_performance
    src/core/performance/spatial_accelerator.cpp
)

# Build GPU acceleration system
add_library(turbo_snail_gpu
    src/gpu/gpu_slicer.cpp
)

# Build config system
add_library(turbo_snail_config
    src/core/config/material_profile.cpp
    src/core/config/print_config.cpp
    src/core/config/printer_profile.cpp
)

# Test STL loading specifically
add_executable(test-stl-loader
    tests/test_stl_loader.cpp
)

# Main slicer executable
add_executable(turbo-snail
    src/main_simple.cpp
)

# Link libraries  
target_link_libraries(turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_io turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_algorithms turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_slicing turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_performance turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_gpu turbo_snail_geometry turbo_snail_utils turbo_snail_slicing Threads::Threads)
target_link_libraries(turbo_snail_config turbo_snail_utils)
target_link_libraries(test-stl-loader turbo_snail_io turbo_snail_config)
target_link_libraries(turbo-snail turbo_snail_slicing turbo_snail_io turbo_snail_config turbo_snail_algorithms turbo_snail_performance turbo_snail_gpu)

# Link Clipper2 if available
if(clipper2_FOUND)
    target_link_libraries(turbo_snail_algorithms Clipper2::Clipper2)
endif()

# Include directories
target_include_directories(turbo_snail_utils PUBLIC src)
target_include_directories(turbo_snail_geometry PUBLIC src)  
target_include_directories(turbo_snail_io PUBLIC src)
target_include_directories(turbo_snail_algorithms PUBLIC src)
target_include_directories(turbo_snail_slicing PUBLIC src)
target_include_directories(turbo_snail_performance PUBLIC src)
target_include_directories(turbo_snail_gpu PUBLIC src)
target_include_directories(turbo_snail_config PUBLIC src)
target_include_directories(test-stl-loader PRIVATE src)
target_include_directories(turbo-snail PRIVATE src)

# Add tests subdirectory
add_subdirectory(tests)

# Optional GUI build
option(TURBO_SNAIL_BUILD_GUI "Build Turbo Snail GUI application" OFF)

if(TURBO_SNAIL_BUILD_GUI)
    # Find GUI dependencies
    find_package(glfw3 CONFIG QUIET)
    find_package(imgui CONFIG QUIET)
    find_package(OpenGL REQUIRED)
    
    if(glfw3_FOUND AND imgui_FOUND)
        message(STATUS "Building Turbo Snail GUI with ImGui")
        
        # GUI library
        add_library(turbo_snail_gui
            src/gui/turbo_snail_gui.cpp
        )
        
        target_include_directories(turbo_snail_gui PUBLIC src)
        
        target_link_libraries(turbo_snail_gui
            PUBLIC
                turbo_snail_utils
                turbo_snail_io
                turbo_snail_slicing
                turbo_snail_algorithms
                turbo_snail_gpu
                glfw
                imgui::imgui
                OpenGL::GL
        )
        
        # GUI executable
        add_executable(turbo-snail-gui
            src/turbo_snail_gui_main.cpp
        )
        
        target_link_libraries(turbo-snail-gui
            PRIVATE
                turbo_snail_gui
        )
        
    else()
        message(WARNING "GUI dependencies not found. Install via vcpkg: vcpkg install glfw3 imgui[glfw-binding,opengl3-binding]")
    endif()
else()
    message(STATUS "GUI build disabled. Use -DTURBO_SNAIL_BUILD_GUI=ON to enable")
endif()

# Always build console GUI (no external dependencies)
add_library(turbo_snail_console_gui
    src/gui/simple_console_gui.cpp
)

target_include_directories(turbo_snail_console_gui PUBLIC src)

target_link_libraries(turbo_snail_console_gui
    PUBLIC
        turbo_snail_utils
        turbo_snail_io
        turbo_snail_slicing
        turbo_snail_algorithms
        turbo_snail_gpu
)

# Console GUI executable
add_executable(turbo-snail-console-gui
    src/turbo_snail_console_gui.cpp
)

target_link_libraries(turbo-snail-console-gui
    PRIVATE
        turbo_snail_console_gui
)

# Windows Launcher (Windows only)
if(WIN32)
    # Simple test launcher
    add_executable(turbo-snail-launcher-simple
        src/gui/simple_windows_launcher.cpp
    )
    
    target_link_libraries(turbo-snail-launcher-simple
        PRIVATE
            user32
            kernel32
    )
    
    set_target_properties(turbo-snail-launcher-simple PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    
    # Full launcher
    add_executable(turbo-snail-launcher
        src/gui/windows_launcher.cpp
    )
    
    # Link Windows libraries
    target_link_libraries(turbo-snail-launcher
        PRIVATE
            user32
            kernel32
            shell32
            comctl32
            comdlg32
    )
    
    # Set as Windows application (not console)
    set_target_properties(turbo-snail-launcher PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    
    message(STATUS "Windows launcher will be built as turbo-snail-launcher.exe")
else()
    message(STATUS "Windows launcher skipped on non-Windows platform")
endif()