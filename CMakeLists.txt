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

# Find Boost.Geometry
find_package(Boost QUIET COMPONENTS system filesystem)
if(Boost_FOUND)
    message(STATUS "Found Boost: Advanced geometry algorithms available")
    add_definitions(-DHAVE_BOOST_GEOMETRY)
else()
    # Try header-only Boost
    find_path(BOOST_INCLUDE_DIR boost/geometry.hpp)
    if(BOOST_INCLUDE_DIR)
        message(STATUS "Found Boost headers: Advanced geometry algorithms available")
        add_definitions(-DHAVE_BOOST_GEOMETRY)
        include_directories(${BOOST_INCLUDE_DIR})
    else()
        message(STATUS "Boost not found: Using basic geometry operations")
    endif()
endif()

# Find Assimp 
find_package(assimp CONFIG QUIET)
if(assimp_FOUND)
    message(STATUS "Found Assimp: Multi-format 3D loading available")
    add_definitions(-DHAVE_ASSIMP)
else()
    message(STATUS "Assimp not found: Using basic format loaders")
endif()

# Use vcpkg toolchain
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake CACHE STRING "Vcpkg toolchain file")

# Find Dear ImGui (using proper vcpkg integration)
find_package(imgui CONFIG REQUIRED)
message(STATUS "Found Dear ImGui: Modern styled GUI available")

# Find OpenCL for GPU acceleration
find_package(OpenCL CONFIG QUIET)
if(OpenCL_FOUND)
    message(STATUS "Found OpenCL: GPU acceleration available")
    add_definitions(-DHAVE_OPENCL)
else()
    message(STATUS "OpenCL not found: GPU acceleration disabled")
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
    src/algorithms/toolpath/support_generator.cpp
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
    src/core/config/macro_system.cpp
    src/core/config/turbo_snail_purge.cpp
)

# Build output system (G-code generation)
add_library(turbo_snail_output
    src/output/gcode_generator.cpp
)

# Build printer communication system
add_library(turbo_snail_printer
    src/printer/bambu_printer.cpp
)

# Build interop library for WinUI integration - TEMPORARILY DISABLED
# add_library(turbo_snail_interop SHARED
#     src/interop/turbo_snail_interop.cpp
# )

# Main command-line executable
add_executable(turbo-snail
    src/main.cpp
)

# Link libraries  
target_link_libraries(turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_io turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_algorithms turbo_snail_geometry turbo_snail_utils turbo_snail_performance)
target_link_libraries(turbo_snail_slicing turbo_snail_geometry turbo_snail_utils)
target_link_libraries(turbo_snail_performance turbo_snail_geometry turbo_snail_utils Threads::Threads)
target_link_libraries(turbo_snail_gpu turbo_snail_geometry turbo_snail_utils turbo_snail_slicing Threads::Threads)
target_link_libraries(turbo_snail_config turbo_snail_utils)
target_link_libraries(turbo_snail_output turbo_snail_geometry turbo_snail_algorithms turbo_snail_utils)
target_link_libraries(turbo_snail_printer turbo_snail_utils Threads::Threads)
# target_link_libraries(turbo_snail_interop
#     turbo_snail_utils
#     turbo_snail_geometry
#     turbo_snail_io
#     turbo_snail_algorithms
#     turbo_snail_slicing
#     turbo_snail_output
#     Threads::Threads
# )

# Link main executable with all required libraries
target_link_libraries(turbo-snail
    turbo_snail_utils
    turbo_snail_geometry
    turbo_snail_io
    turbo_snail_algorithms
    turbo_snail_slicing
    turbo_snail_config
    turbo_snail_output
    turbo_snail_printer
    turbo_snail_gpu
    turbo_snail_performance
    Threads::Threads
)

# Link advanced libraries if available
if(clipper2_FOUND)
    target_link_libraries(turbo_snail_algorithms Clipper2::Clipper2)
endif()

if(Boost_FOUND)
    target_link_libraries(turbo_snail_geometry ${Boost_LIBRARIES})
    target_link_libraries(turbo_snail_algorithms ${Boost_LIBRARIES})
    target_link_libraries(turbo_snail_performance ${Boost_LIBRARIES})
endif()

if(assimp_FOUND)
    target_link_libraries(turbo_snail_io assimp::assimp)
endif()

if(OpenCL_FOUND)
    target_link_libraries(turbo_snail_gpu OpenCL::OpenCL)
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
target_include_directories(turbo_snail_printer PUBLIC src)
# target_include_directories(turbo_snail_interop PUBLIC src)
target_include_directories(turbo-snail PRIVATE src)

# Add tests subdirectory
add_subdirectory(tests)


# Dear ImGui GUI application
if(WIN32)
    message(STATUS "Building Dear ImGui modern styled GUI")
    
    # Modern Purple Dashboard GUI - TurboSnail Professional Interface
    add_executable(turbo-snail-modern-gui
        WIN32
        src/gui/imgui/modern_dashboard.cpp
        src/gui/imgui/file_dialog.cpp
        src/gui/imgui/gui_state.cpp
        src/gui/imgui/filament_colors.cpp
        src/gui/imgui/model_viewer_3d.cpp
        src/gui/imgui/d3d11_model_viewer.cpp
        src/gui/imgui/bambu_connection_panel.cpp
    )
    
    # Find OpenGL and gl3w
    find_package(OpenGL REQUIRED)
    find_package(gl3w CONFIG REQUIRED)
    
    target_link_libraries(turbo-snail-modern-gui
        PRIVATE
            imgui::imgui
            turbo_snail_utils
            turbo_snail_config
            turbo_snail_io
            turbo_snail_geometry
            turbo_snail_printer
            unofficial::gl3w::gl3w
            OpenGL::GL
            d3d11
            dxgi
            comdlg32
            shell32
            ole32
    )
    
    # Set as Windows GUI application (not console)
    set_target_properties(turbo-snail-modern-gui PROPERTIES
        WIN32_EXECUTABLE TRUE
    )

else()
    message(STATUS "Dear ImGui GUI requires Windows platform")
endif()
