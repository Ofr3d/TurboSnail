cmake_minimum_required(VERSION 3.15)

project(TurboSnail
    VERSION 1.0.0
    DESCRIPTION "The Intelligent Production Slicer for Makers"
    LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Use default runtime linkage to match ImGui
# Removed explicit runtime library setting to avoid conflicts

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

# Use vcpkg toolchain
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake CACHE STRING "Vcpkg toolchain file")

# Find Dear ImGui (using proper vcpkg integration)
find_package(imgui CONFIG REQUIRED)
message(STATUS "Found Dear ImGui: Modern styled GUI available")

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
    src/core/slicing/mesh_plane_intersection.cpp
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
    src/core/config/quality_preset.cpp
)

# Build output system (G-code generation)
add_library(turbo_snail_output
    src/output/gcode_generator.cpp
)

# Main command-line executable
add_executable(turbo-snail
    src/main.cpp
)

# Link libraries  
target_link_libraries(turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_io turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_algorithms turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_slicing turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_performance turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_gpu turbo_snail_geometry turbo_snail_utils turbo_snail_slicing Threads::Threads)
target_link_libraries(turbo_snail_config turbo_snail_utils)
target_link_libraries(turbo_snail_output turbo_snail_geometry turbo_snail_algorithms turbo_snail_utils)

# Link main executable with all required libraries
target_link_libraries(turbo-snail
    turbo_snail_utils
    turbo_snail_geometry
    turbo_snail_io
    turbo_snail_algorithms
    turbo_snail_slicing
    turbo_snail_config
    turbo_snail_output
    Threads::Threads
)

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
target_include_directories(turbo_snail_output PUBLIC src)
target_include_directories(turbo-snail PRIVATE src)

# Add tests subdirectory
add_subdirectory(tests)

# Dear ImGui GUI application
if(WIN32)
    message(STATUS "Building Dear ImGui modern styled GUI")
    
    # Dear ImGui GUI application
    add_executable(turbo-snail-gui
        WIN32
        src/gui/imgui/orca_slicer_gui.cpp
    )
    
    target_link_libraries(turbo-snail-gui
        PRIVATE
            imgui::imgui
            turbo_snail_utils
            d3d11
            dxgi
    )
    
    # Set as Windows GUI application (not console)
    set_target_properties(turbo-snail-gui PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
else()
    message(STATUS "Dear ImGui GUI requires Windows platform")
endif()