cmake_minimum_required(VERSION 3.15)

project(MakoSlicer
    VERSION 1.0.0
    DESCRIPTION "Intelligent 3D printing slicer with AI optimization"
    LANGUAGES CXX)

# Set C++17 standard (C++20 for production features)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build configuration options
option(MAKO_ENABLE_AI "Enable AI/ML components" OFF)
option(MAKO_ENABLE_TESTS "Build tests" ON)
option(MAKO_ENABLE_TOOLS "Build development tools" ON)
option(MAKO_USE_SYSTEM_LIBS "Use system libraries instead of bundled" OFF)
option(MAKO_MINIMAL_BUILD "Build without heavy dependencies for initial testing" ON)

# Set default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler-specific options
if(MSVC)
    add_compile_options(/W4 /permissive- /bigobj)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /DNDEBUG)
        # Remove runtime checks in release mode
        string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -DNDEBUG)
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -O0)
    endif()
endif()

# ============================================================================
# PRODUCTION-GRADE LIBRARY DEPENDENCIES
# ============================================================================

# Core system libraries
find_package(Threads REQUIRED)

# Production geometry and file processing libraries
option(MAKO_USE_VCPKG "Use vcpkg for package management" ON)
option(MAKO_USE_SYSTEM_LIBS "Use system libraries instead of bundled" OFF)

# Set up library search paths and options
if(MAKO_USE_VCPKG AND DEFINED CMAKE_TOOLCHAIN_FILE)
    message(STATUS "Using vcpkg toolchain: ${CMAKE_TOOLCHAIN_FILE}")
endif()

# =============================================================================
# INDUSTRIAL-STRENGTH GEOMETRY LIBRARIES
# =============================================================================

if(NOT MAKO_MINIMAL_BUILD)
    # CGAL - Computational Geometry Algorithms Library (used by AutoCAD, SolidWorks)
    find_package(CGAL REQUIRED COMPONENTS Core)
    if(CGAL_FOUND)
        message(STATUS "Found CGAL version: ${CGAL_VERSION}")
        add_definitions(-DMAKO_HAS_CGAL)
    else()
        message(FATAL_ERROR "CGAL is required for production-grade geometry processing")
    endif()

    # OpenCASCADE - CAD kernel for STEP/IGES support (used by FreeCAD, Blender)
    find_package(OpenCASCADE REQUIRED)
    if(OpenCASCADE_FOUND)
        message(STATUS "Found OpenCASCADE version: ${OpenCASCADE_VERSION}")
        add_definitions(-DMAKO_HAS_OPENCASCADE)
    else()
        message(FATAL_ERROR "OpenCASCADE is required for STEP/CAD file support")
    endif()
else()
    message(STATUS "Minimal build mode - skipping CGAL and OpenCASCADE")
    message(STATUS "Using fallback geometric algorithms")
endif()

# =============================================================================
# FILE FORMAT AND PROCESSING LIBRARIES  
# =============================================================================

if(NOT MAKO_MINIMAL_BUILD)
    # Assimp - Multi-format 3D model loading (STL, OBJ, 3MF, etc.)
    find_package(assimp REQUIRED)
    if(assimp_FOUND)
        message(STATUS "Found Assimp version: ${assimp_VERSION}")
        add_definitions(-DMAKO_HAS_ASSIMP)
    else()
        message(FATAL_ERROR "Assimp is required for multi-format file support")
    endif()
else()
    message(STATUS "Minimal build mode - using basic STL file reader only")
endif()

# lib3mf - 3D Manufacturing Format support
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(LIB3MF QUIET lib3mf)
    if(LIB3MF_FOUND)
        message(STATUS "Found lib3mf via pkg-config")
        add_definitions(-DMAKO_HAS_LIB3MF)
    endif()
endif()

# =============================================================================
# PERFORMANCE AND OPTIMIZATION LIBRARIES
# =============================================================================

if(NOT MAKO_MINIMAL_BUILD)
    # Intel TBB - Threading Building Blocks for parallel processing
    find_package(TBB REQUIRED)
    if(TBB_FOUND)
        message(STATUS "Found Intel TBB version: ${TBB_VERSION}")
        add_definitions(-DMAKO_HAS_TBB)
    else()
        message(FATAL_ERROR "Intel TBB is required for multi-threaded performance")
    endif()
else()
    message(STATUS "Minimal build mode - using standard threading")
endif()

# Intel Embree - High-performance ray tracing (optional but recommended)
find_package(embree 3.0 QUIET)
if(embree_FOUND)
    message(STATUS "Found Intel Embree version: ${embree_VERSION}")
    add_definitions(-DMAKO_HAS_EMBREE)
else()
    message(WARNING "Intel Embree not found - ray-tracing optimizations disabled")
endif()

if(NOT MAKO_MINIMAL_BUILD)
    # Eigen3 - Linear algebra library for mathematical computations
    find_package(Eigen3 REQUIRED)
    if(Eigen3_FOUND)
        message(STATUS "Found Eigen3 version: ${Eigen3_VERSION}")
        add_definitions(-DMAKO_HAS_EIGEN3)
    else()
        message(FATAL_ERROR "Eigen3 is required for mathematical computations")
    endif()
else()
    message(STATUS "Minimal build mode - using basic math libraries")
endif()

# =============================================================================
# AI/ML LIBRARIES (Optional but recommended for production)
# =============================================================================

if(MAKO_ENABLE_AI)
    # ONNX Runtime - Cross-platform ML inference
    find_package(onnxruntime QUIET)
    if(onnxruntime_FOUND)
        message(STATUS "Found ONNX Runtime for ML inference")
        add_definitions(-DMAKO_HAS_ONNX)
    else()
        message(STATUS "ONNX Runtime not found - AI features will be limited")
    endif()
    
    # OpenCV - Computer vision (for print monitoring, failure detection)
    find_package(OpenCV QUIET COMPONENTS core imgproc imgcodecs)
    if(OpenCV_FOUND)
        message(STATUS "Found OpenCV version: ${OpenCV_VERSION}")
        add_definitions(-DMAKO_HAS_OPENCV)
    else()
        message(STATUS "OpenCV not found - vision features disabled")
    endif()
endif()

# Qt6 for professional GUI (when ready)
# find_package(Qt6 QUIET COMPONENTS Core Widgets OpenGL OpenGLWidgets Multimedia MultimediaWidgets Network Charts)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Add subdirectories for each component
add_subdirectory(src/core/config)  # Only config, skip geometry due to MSVC issues

# Add minimal core library for basic functionality
add_library(mako_core
    src/core/mako_slicer.cpp
    src/core/io/file_reader.cpp
    src/core/geometry/geometry_types.cpp
)
# add_subdirectory(src/algorithms)  # Depends on geometry
add_subdirectory(src/utils)

# if(MAKO_ENABLE_AI)
#     add_subdirectory(src/ai)  # Temporarily disabled due to missing geometry dependencies
# endif()

if(MAKO_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(MAKO_ENABLE_TOOLS)
    add_subdirectory(tools)
endif()

# Main executable (actual CLI slicer with parameter validation)
add_executable(mako-slicer src/main.cpp)

# Simple working demo (standalone, no complex dependencies)
add_executable(simple-slicer-demo simple_test.cpp)

# GUI Demo executable (console-based demonstration)
add_executable(mako-gui-demo src/mako_gui_simple.cpp)

# Native Windows GUI executable (real graphical interface)  
add_executable(mako-native-gui WIN32 src/mako_native_gui.cpp)
target_link_libraries(mako-native-gui comctl32 msimg32)

# Working GUI executable (actually functional)
add_executable(mako-working-gui WIN32 src/mako_working_gui.cpp)
target_link_libraries(mako-working-gui comctl32)

# Professional GUI executable (comprehensive interface) - Disabled until Qt6 is available
# set(GUI_SOURCES
#     src/mako_professional_gui.cpp
#     src/gui/integrated_main_window.cpp
#     src/gui/modern_ui/mako_main_window.cpp
#     src/gui/parameter_panels/parameter_panel_system.cpp
#     src/gui/viewport/advanced_3d_viewport.cpp
#     src/gui/camera/camera_feed_widget.cpp
#     src/gui/printer_management/printer_connection_panel.cpp
#     src/gui/calibration/calibration_interface.cpp
#     src/gui/support_painting/support_painter.cpp
#     src/gui/printer_config/printer_config_widget.cpp
#     src/parameters/print_parameters.cpp
#     src/materials/filament_database.cpp
#     src/bridging/bridge_detector.cpp
#     src/calibration/flow_calibrator.cpp
#     src/sequencing/print_sequencer.cpp
#     src/sequencing/wipe_tower.cpp
#     src/post_processing/gcode_processor.cpp
#     src/post_processing/advanced_calibration.cpp
# )

# set(GUI_HEADERS
#     src/gui/integrated_main_window.hpp
#     src/gui/modern_ui/mako_main_window.hpp
#     src/gui/parameter_panels/parameter_panel_system.hpp
#     src/gui/viewport/advanced_3d_viewport.hpp
#     src/gui/camera/camera_feed_widget.hpp
#     src/gui/printer_management/printer_connection_panel.hpp
#     src/gui/calibration/calibration_interface.hpp
#     src/gui/support_painting/support_painter.hpp
#     src/gui/printer_config/printer_config_widget.hpp
# )

# qt6_wrap_cpp(GUI_MOC_SOURCES ${GUI_HEADERS})

# add_executable(mako-gui ${GUI_SOURCES} ${GUI_MOC_SOURCES})

# =============================================================================
# PRODUCTION EXECUTABLE WITH ALL LIBRARIES LINKED
# =============================================================================

target_link_libraries(mako-slicer
    # Core Mako libraries
    mako_core
    mako_config
    mako_utils
    
    # System libraries
    Threads::Threads
)

# Add production libraries conditionally
if(NOT MAKO_MINIMAL_BUILD)
    target_link_libraries(mako-slicer
        # Production geometry libraries
        CGAL::CGAL
        CGAL::CGAL_Core
        ${OpenCASCADE_LIBRARIES}
        
        # File format libraries
        assimp::assimp
        
        # Performance libraries
        TBB::TBB
        Eigen3::Eigen
    )
else()
    message(STATUS "Minimal build - linking basic libraries only")
endif()

# Add lib3mf if available
if(LIB3MF_FOUND)
    target_link_libraries(mako-slicer ${LIB3MF_LIBRARIES})
    target_include_directories(mako-slicer PRIVATE ${LIB3MF_INCLUDE_DIRS})
endif()

# Add Embree if available
if(embree_FOUND)
    target_link_libraries(mako-slicer embree)
endif()

# Add AI libraries if enabled and available
if(MAKO_ENABLE_AI)
    if(onnxruntime_FOUND)
        target_link_libraries(mako-slicer onnxruntime::onnxruntime)
    endif()
    
    if(OpenCV_FOUND)
        target_link_libraries(mako-slicer ${OpenCV_LIBS})
    endif()
endif()

# Add OpenCASCADE include directories
if(OpenCASCADE_FOUND)
    target_include_directories(mako-slicer PRIVATE ${OpenCASCADE_INCLUDE_DIR})
endif()

# target_link_libraries(mako-gui
#     mako_config
#     mako_utils
#     Threads::Threads
#     Qt6::Core
#     Qt6::Widgets
#     Qt6::OpenGL
#     Qt6::OpenGLWidgets
#     Qt6::Multimedia
#     Qt6::MultimediaWidgets
#     Qt6::Network
#     Qt6::Charts
# )

# if(MAKO_ENABLE_AI)
#     target_link_libraries(mako-slicer mako_ai)  # Disabled
# endif()

# Installation
install(TARGETS mako-slicer
    RUNTIME DESTINATION bin)

install(DIRECTORY config/
    DESTINATION share/mako/config)

# CPack configuration for packaging
set(CPACK_PACKAGE_NAME "MakoSlicer")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY ${PROJECT_DESCRIPTION})
set(CPACK_PACKAGE_VENDOR "Mako Development Team")

include(CPack)