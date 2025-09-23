cmake_minimum_required(VERSION 3.27)
project(TurboSnail VERSION 1.0.0 LANGUAGES CXX DESCRIPTION "Production-grade 3D slicer")

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type configurations
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Platform-specific configurations
if(WIN32)
    set(VCPKG_TRIPLET "x64-windows")
    add_definitions(-DWIN32_LEAN_AND_MEAN -DNOMINMAX -DUNICODE -D_UNICODE -D_CRT_SECURE_NO_WARNINGS)
    add_definitions(-D_SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING)
elseif(APPLE)
    set(VCPKG_TRIPLET "x64-osx")
    add_definitions(-DGL_SILENCE_DEPRECATION)
else()
    set(VCPKG_TRIPLET "x64-linux")
    add_definitions(-DLINUX -D_LINUX_)
endif()

# Cross-platform compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    # MSVC flags
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /RTC1 /Zi /MTd")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /Oi /Ot /GL /MT")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} /O2 /Zi /MT")
    add_compile_options(/W4 /permissive-)
else()
    # GCC/Clang flags
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -g -pthread")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG -pthread")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -O2 -g -pthread")

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_compile_options(-Wall -Wextra -Wpedantic)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-Wall -Wextra -Weverything)
    endif()
endif()

# Add our cmake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Manual vcpkg integration (fallback if toolchain doesn't work)
set(VCPKG_INSTALLED "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}")
set(VCPKG_INCLUDE_DIRS "${VCPKG_INSTALLED}/include")
set(VCPKG_LIB_DIRS "${VCPKG_INSTALLED}/lib")

# Add include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${VCPKG_INCLUDE_DIRS})
link_directories(${VCPKG_LIB_DIRS})

# Find required packages using CMake's find mechanism
find_package(OpenCL)
find_package(Threads REQUIRED)

# Core libraries (always required)
set(TURBOSNAIL_CORE_LIBRARIES
    # Core libraries
    optimized imgui.lib debug imguid.lib
    optimized assimp-vc143-mt.lib debug assimp-vc143-mtd.lib
    optimized Clipper2.lib debug Clipper2d.lib
    optimized spdlog.lib debug spdlogd.lib
    optimized fmt.lib debug fmtd.lib
    optimized nlohmann_json.lib debug nlohmann_json.lib

    # Boost libraries
    optimized boost_geometry-vc143-mt-x64-1_88.lib debug boost_geometry-vc143-mt-gd-x64-1_88.lib
    optimized boost_filesystem-vc143-mt-x64-1_88.lib debug boost_filesystem-vc143-mt-gd-x64-1_88.lib
    optimized boost_system-vc143-mt-x64-1_88.lib debug boost_system-vc143-mt-gd-x64-1_88.lib
    optimized boost_thread-vc143-mt-x64-1_88.lib debug boost_thread-vc143-mt-gd-x64-1_88.lib

    # System libraries
    Threads::Threads
)

# Optional libraries
set(TURBOSNAIL_OPTIONAL_LIBRARIES
    # Testing
    optimized gtest.lib debug gtestd.lib
    optimized gtest_main.lib debug gtest_maind.lib
    optimized benchmark.lib debug benchmarkd.lib
)

# Network libraries (optional)
set(TURBOSNAIL_NETWORK_LIBRARIES
    optimized libssl.lib debug libssld.lib
    optimized libcrypto.lib debug libcryptod.lib
    optimized libcurl.lib debug libcurld.lib
)

# Find system packages
if(WIN32)
    # Windows specific packages (optional)
    find_package(OpenSSL)
    find_package(CURL)
endif()

# Core library sources (static library for reusable components)
set(TURBOSNAIL_CORE_SOURCES
    # Core engine
    engine/slice_engine.cpp
    engine/layer_system.cpp
    engine/types.hpp

    # Geometry
    engine/geometry/geometry_types.cpp
    engine/geometry/geometric_utilities.cpp
    engine/geometry/connected_mesh.cpp
    engine/geometry/mesh_repair.cpp
    engine/geometry/advanced_polygon_ops.cpp
    engine/geometry/geometry_queries.cpp

    # Algorithms (only existing files)
    engine/algorithms/advanced_infill_generator.cpp
    engine/algorithms/professional_perimeter_generator.cpp
    engine/algorithms/adaptive_layer_generator.cpp
    engine/algorithms/advanced_layer_generator.cpp
    engine/algorithms/parallel_layer_generator.cpp
    engine/algorithms/tree_support_generator.cpp
    engine/algorithms/arc_welder.cpp
    engine/algorithms/industrial_gcode_optimizer.cpp
    engine/algorithms/industrial_support_generator.cpp

    # AI and optimization
    engine/ai/orientation_optimizer.cpp
    engine/pathfinding/smart_width_distributor.cpp
    engine/toolpath/critical_zone_optimizer.cpp
    engine/toolpath/support_generator.cpp

    # Threading and performance
    engine/threading/parallel_processing.cpp
    engine/performance/performance_profiler.cpp
    engine/performance/geometric_memory_pools.cpp
    engine/performance/mesh_cache_system.cpp
    engine/performance/spatial_accelerator.cpp

    # GPU integration
    engine/gpu_slicer.cpp
    engine/gpu_memory_manager.cpp
    engine/gpu_slice_engine_integration.cpp

    # Slicing
    engine/slicing/mesh_plane_intersection.cpp
    engine/slicing/mesh_plane_intersection_bvh.cpp

    # Multi-material
    engine/multimat/advanced_ams_system.cpp
    engine/multimat/enhanced_mmu_system.cpp
    engine/multimat/multi_material_mesh.cpp
    engine/multimat/tool_change_optimizer.cpp

    # Production
    engine/production/material_calculator.cpp
    engine/production/time_estimator.cpp
)

# Core headers
set(TURBOSNAIL_CORE_HEADERS
    engine/slice_engine.hpp
    engine/layer_system.hpp
    engine/geometry/geometry_types.hpp
    engine/geometry/geometric_utilities.hpp
    engine/geometry/connected_mesh.hpp
    engine/geometry/mesh_repair.hpp
    engine/geometry/advanced_polygon_ops.hpp
    engine/geometry/geometry_queries.hpp
    engine/algorithms/advanced_infill_generator.hpp
    engine/algorithms/professional_perimeter_generator.hpp
    engine/algorithms/adaptive_layer_generator.hpp
    engine/algorithms/advanced_layer_generator.hpp
    engine/algorithms/parallel_layer_generator.hpp
    engine/algorithms/tree_support_generator.hpp
    engine/algorithms/arc_welder.hpp
    engine/algorithms/industrial_gcode_optimizer.hpp
    engine/algorithms/industrial_support_generator.hpp
    engine/ai/orientation_optimizer.hpp
    engine/pathfinding/smart_width_distributor.hpp
    engine/toolpath/critical_zone_optimizer.hpp
    engine/toolpath/support_generator.hpp
    engine/threading/parallel_processing.hpp
    engine/performance/performance_profiler.hpp
    engine/performance/geometric_memory_pools.hpp
    engine/performance/mesh_cache_system.hpp
    engine/performance/spatial_accelerator.hpp
    engine/gpu_slicer.hpp
    engine/gpu_memory_manager.hpp
    engine/gpu_slice_engine_integration.hpp
    engine/slicing/mesh_plane_intersection.hpp
    engine/slicing/mesh_plane_intersection_bvh.hpp
    engine/multimat/advanced_ams_system.hpp
    engine/multimat/enhanced_mmu_system.hpp
    engine/multimat/multi_material_mesh.hpp
    engine/multimat/tool_change_optimizer.hpp
    engine/production/material_calculator.hpp
    engine/production/time_estimator.hpp
)

# Input/Output sources
set(TURBOSNAIL_IO_SOURCES
    input/multi_format_loader.cpp
    input/mesh_loader.cpp
    input/batch_loader.cpp
    output/gcode_generator.cpp
    output/multi_material_gcode_generator.cpp
    output/printer_connectivity.cpp
    output/enhanced_printer_connectivity.cpp
    output/bambu_printer.cpp
    output/printer_multi_material_integration.cpp
    output/validation/gcode_validator.cpp
    output/validation/data_validator.cpp
    # Removed non-existent optimization files
    # output/optimization/print_optimization.cpp
    # output/optimization/speed_optimizer.cpp
    # output/optimization/motion_planning_optimizer.cpp
)

# Input/Output headers
set(TURBOSNAIL_IO_HEADERS
    input/multi_format_loader.hpp
    input/mesh_loader.hpp
    input/batch_loader.hpp
    output/gcode_generator.hpp
    output/multi_material_gcode_generator.hpp
    output/printer_connectivity.hpp
    output/enhanced_printer_connectivity.hpp
    output/bambu_printer.hpp
    output/printer_multi_material_integration.hpp
    output/validation/gcode_validator.hpp
    output/validation/data_validator.hpp
    output/optimization/print_optimization.hpp
    output/optimization/speed_optimizer.hpp
    output/optimization/motion_planning_optimizer.hpp
)

# Configuration sources (only existing files)
set(TURBOSNAIL_CONFIG_SOURCES
    config/gcode/print_config.cpp
    config/gcode/macro_system.cpp
    config/gcode/turbo_snail_purge.cpp
    config/materials/material_profile.cpp
    config/printers/printer_profile.cpp
    config/presets/quality_preset.cpp
    config/presets/orcaslicer_preset_database.cpp
    config/validation/settings_validator.cpp
    config/validation/real_time_settings_validator.cpp
    # Removed non-existent calibration files
    # config/calibration/calibration_framework.cpp
    # config/calibration/calibration_manager.cpp
    # config/calibration/calibration_wizard.cpp
)

# Configuration headers (only existing files)
set(TURBOSNAIL_CONFIG_HEADERS
    config/gcode/print_config.hpp
    config/gcode/macro_system.hpp
    config/gcode/turbo_snail_purge.hpp
    config/materials/material_profile.hpp
    config/printers/printer_profile.hpp
    config/presets/quality_preset.hpp
    config/presets/orcaslicer_preset_database.hpp
    config/validation/settings_validator.hpp
    config/validation/real_time_settings_validator.hpp
    # Removed non-existent calibration headers
    # config/calibration/calibration_framework.hpp
    # config/calibration/calibration_manager.hpp
    # config/calibration/calibration_wizard.hpp
)

# Utility sources
set(TURBOSNAIL_UTILS_SOURCES
    utils/logging.cpp
    utils/utils.cpp
    utils/memory_pool.cpp
    utils/performance_timer.cpp
    utils/math_utils.cpp
    utils/error_handling.cpp
    utils/memory_leak_detector.cpp
    utils/memory_monitor.cpp
)

# Utility headers
set(TURBOSNAIL_UTILS_HEADERS
    utils/logging.hpp
    utils/utils.hpp
    utils/memory_pool.hpp
    utils/performance_timer.hpp
    utils/math_utils.hpp
    utils/error_handling.hpp
    utils/memory_leak_detector.hpp
    utils/memory_monitor.hpp
)

# Application sources
set(TURBOSNAIL_APP_SOURCES
    application/slicer_app.cpp
    application/thread_safe_slicer_app.cpp
    application/cli_application.cpp
    application/gui_application.cpp
    application/viewer_application.cpp
)

# Application headers
set(TURBOSNAIL_APP_HEADERS
    application/slicer_app.hpp
    application/thread_safe_slicer_app.hpp
    application/turbo_snail_app.hpp
    application/cli_application.hpp
    application/gui_application.hpp
    application/viewer_application.hpp
)

# UI sources
set(TURBOSNAIL_UI_SOURCES
    ui/imgui/d3d11_model_viewer.cpp
    ui/imgui/turbo_snail_settings_simple.cpp
    ui/imgui/advanced_metrics_panel.cpp
    ui/imgui/top_ribbon_system.cpp
    ui/imgui/complete_tabbed_settings.cpp
    ui/imgui/theme_manager.cpp
    ui/imgui/system_diagnostics.cpp
    ui/imgui/bambu_connection_panel.cpp
    ui/imgui/cloud_management_panel.cpp
    ui/imgui/user_workflow.cpp
    ui/imgui/file_dialog.cpp
    ui/imgui/filament_colors.cpp
    ui/imgui/gui_state.cpp
    ui/backend_integration.cpp
)

# UI headers
set(TURBOSNAIL_UI_HEADERS
    ui/imgui/d3d11_model_viewer.hpp
    ui/imgui/turbo_snail_settings_simple.hpp
    ui/imgui/advanced_metrics_panel.hpp
    ui/imgui/top_ribbon_system.hpp
    ui/imgui/complete_tabbed_settings.hpp
    ui/imgui/theme_manager.hpp
    ui/imgui/system_diagnostics.hpp
    ui/imgui/bambu_connection_panel.hpp
    ui/imgui/cloud_management_panel.hpp
    ui/imgui/user_workflow.hpp
    ui/imgui/file_dialog.hpp
    ui/imgui/filament_colors.hpp
    ui/imgui/gui_state.hpp
    ui/backend_integration.hpp
)

# Create core static library
add_library(turbo_snail_core STATIC
    ${TURBOSNAIL_CORE_SOURCES}
    ${TURBOSNAIL_CORE_HEADERS}
    ${TURBOSNAIL_IO_SOURCES}
    ${TURBOSNAIL_IO_HEADERS}
    ${TURBOSNAIL_CONFIG_SOURCES}
    ${TURBOSNAIL_CONFIG_HEADERS}
    ${TURBOSNAIL_UTILS_SOURCES}
    ${TURBOSNAIL_UTILS_HEADERS}
    ${TURBOSNAIL_APP_SOURCES}
    ${TURBOSNAIL_APP_HEADERS}
)

# Core library includes and definitions
target_include_directories(turbo_snail_core
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}> $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/include
)

target_compile_definitions(turbo_snail_core
    PRIVATE HAVE_CLIPPER2
    PRIVATE HAVE_ASSIMP
    PRIVATE HAVE_BOOST
)

# Add OpenCL libraries if found
if(OpenCL_FOUND)
    target_compile_definitions(turbo_snail_core PRIVATE HAVE_OPENCL)
    target_link_libraries(turbo_snail_core PRIVATE OpenCL::OpenCL)
endif()

target_link_libraries(turbo_snail_core
    PUBLIC ${TURBOSNAIL_CORE_LIBRARIES}
)

# Add optional network libraries if available
if(OpenSSL_FOUND AND CURL_FOUND)
    target_link_libraries(turbo_snail_core PUBLIC ${TURBOSNAIL_NETWORK_LIBRARIES})
    target_compile_definitions(turbo_snail_core PRIVATE HAVE_OPENSSL HAVE_CURL)
endif()

# Create GUI static library
add_library(turbo_snail_ui STATIC
    ${TURBOSNAIL_UI_SOURCES}
    ${TURBOSNAIL_UI_HEADERS}
)

# UI library includes and definitions
target_include_directories(turbo_snail_ui
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}> $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/include
)

target_link_libraries(turbo_snail_ui
    PUBLIC turbo_snail_core
)

# Platform-specific UI libraries
if(WIN32)
    target_link_libraries(turbo_snail_ui
        PUBLIC d3d11.lib
        PUBLIC d3dcompiler.lib
        PUBLIC dxgi.lib
    )
endif()

# Unified TurboSnail application (handles CLI, GUI, and Viewer modes)
add_executable(turbo_snail
    main.cpp
    imgui_impl_win32.cpp
    imgui_impl_dx11.cpp
)

target_link_libraries(turbo_snail
    PRIVATE turbo_snail_core
    PRIVATE turbo_snail_ui
)

# Test applications
# Memory leak test
add_executable(turbo_snail_memory_test
    tests/comprehensive_memory_leak_test.cpp
    utils/memory_leak_detector.cpp
)

target_link_libraries(turbo_snail_memory_test
    PRIVATE turbo_snail_core
)

# Simple memory test
add_executable(turbo_snail_simple_memory_test
    tests/simple_memory_test.cpp
)

target_link_libraries(turbo_snail_simple_memory_test
    PRIVATE turbo_snail_core
)

# Test runner
add_executable(turbo_snail_test_runner
    test_runner.cpp
    tests/test_main.cpp
    tests/testing_framework.cpp
)

target_link_libraries(turbo_snail_test_runner
    PRIVATE turbo_snail_core
    PRIVATE ${TURBOSNAIL_OPTIONAL_LIBRARIES}
)

# Performance test runner
add_executable(turbo_snail_perf_test
    performance_test_runner.cpp
)

target_link_libraries(turbo_snail_perf_test
    PRIVATE turbo_snail_core
    PRIVATE ${TURBOSNAIL_OPTIONAL_LIBRARIES}
)

# Apply common properties to all targets
foreach(target
    turbo_snail_core
    turbo_snail_ui
    turbo_snail
    turbo_snail_memory_test
    turbo_snail_simple_memory_test
    turbo_snail_test_runner
    turbo_snail_perf_test
)

    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )

    if(WIN32)
        set_target_properties(${target} PROPERTIES
            WIN32_EXECUTABLE $<STREQUAL:${target},turbo_snail>
        )
    endif()

    target_compile_definitions(${target} PRIVATE
        $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN;NOMINMAX;UNICODE;_UNICODE;_CRT_SECURE_NO_WARNINGS;_SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING>
        $<$<PLATFORM_ID:Darwin>:GL_SILENCE_DEPRECATION>
        $<$<PLATFORM_ID:Linux>:LINUX;_LINUX_>
    )
endforeach()

# Platform-specific link libraries
if(WIN32)
    target_link_libraries(turbo_snail
        PRIVATE ole32.lib
        PRIVATE shell32.lib
        PRIVATE gdi32.lib
        PRIVATE comctl32.lib
        PRIVATE user32.lib
    )
endif()

# Install configuration
install(TARGETS
    turbo_snail_core
    turbo_snail_ui
    turbo_snail
    EXPORT TurboSnailTargets
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Install headers
install(DIRECTORY
    engine/
    input/
    output/
    config/
    utils/
    application/
    core/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/TurboSnailConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

install(EXPORT TurboSnailTargets
    FILE TurboSnailTargets.cmake
    DESTINATION lib/cmake/TurboSnail
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/TurboSnailConfigVersion.cmake"
    DESTINATION lib/cmake/TurboSnail
)

# Feature summary
include(FeatureSummary)
feature_summary(WHAT ALL)

# Calibration System
add_subdirectory(calibration)

# Calibration Examples
if(TURBOSNAIL_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Calibration Tests
if(TURBOSNAIL_BUILD_TESTS)
    add_subdirectory(tests/calibration)
endif()