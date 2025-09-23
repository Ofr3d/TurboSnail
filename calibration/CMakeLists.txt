# Calibration System CMakeLists.txt

cmake_minimum_required(VERSION 3.27)

# Calibration System Core Library
set(TURBOSNAIL_CALIBRATION_SOURCES
    calibration_system.cpp
    calibration_integration.cpp
)

set(TURBOSNAIL_CALIBRATION_HEADERS
    calibration_system.hpp
)

# Calibration Modules
set(TURBOSNAIL_CALIBRATION_MODULES_SOURCES
    modules/bed_leveling_calibration.cpp
    modules/extruder_calibration.cpp
)

set(TURBOSNAIL_CALIBRATION_MODULES_HEADERS
    modules/bed_leveling_calibration.hpp
    modules/extruder_calibration.hpp
)

# Storage System
set(TURBOSNAIL_CALIBRATION_STORAGE_SOURCES
    storage/calibration_storage.cpp
)

set(TURBOSNAIL_CALIBRATION_STORAGE_HEADERS
    storage/calibration_storage.hpp
)

# Optimization System
set(TURBOSNAIL_CALIBRATION_OPTIMIZATION_SOURCES
    optimization/ml_optimizer.cpp
)

set(TURBOSNAIL_CALIBRATION_OPTIMIZATION_HEADERS
    optimization/ml_optimizer.hpp
)

# UI Components
set(TURBOSNAIL_CALIBRATION_UI_SOURCES
    ui/calibration_gui.cpp
)

set(TURBOSNAIL_CALIBRATION_UI_HEADERS
    ui/calibration_gui.hpp
)

# Integration System
set(TURBOSNAIL_CALIBRATION_INTEGRATION_SOURCES
    integration/system_integration.cpp
)

set(TURBOSNAIL_CALIBRATION_INTEGRATION_HEADERS
    integration/system_integration.hpp
)

# Templates
set(TURBOSNAIL_CALIBRATION_TEMPLATES_SOURCES
    templates/calibration_templates.cpp
)

set(TURBOSNAIL_CALIBRATION_TEMPLATES_HEADERS
    templates/calibration_templates.hpp
)

# Create calibration static library
add_library(turbo_snail_calibration STATIC
    ${TURBOSNAIL_CALIBRATION_SOURCES}
    ${TURBOSNAIL_CALIBRATION_HEADERS}
    ${TURBOSNAIL_CALIBRATION_MODULES_SOURCES}
    ${TURBOSNAIL_CALIBRATION_MODULES_HEADERS}
    ${TURBOSNAIL_CALIBRATION_STORAGE_SOURCES}
    ${TURBOSNAIL_CALIBRATION_STORAGE_HEADERS}
    ${TURBOSNAIL_CALIBRATION_OPTIMIZATION_SOURCES}
    ${TURBOSNAIL_CALIBRATION_OPTIMIZATION_HEADERS}
    ${TURBOSNAIL_CALIBRATION_UI_SOURCES}
    ${TURBOSNAIL_CALIBRATION_UI_HEADERS}
    ${TURBOSNAIL_CALIBRATION_INTEGRATION_SOURCES}
    ${TURBOSNAIL_CALIBRATION_INTEGRATION_HEADERS}
    ${TURBOSNAIL_CALIBRATION_TEMPLATES_SOURCES}
    ${TURBOSNAIL_CALIBRATION_TEMPLATES_HEADERS}
)

# Include directories
target_include_directories(turbo_snail_calibration
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/include
)

# Link with core library
target_link_libraries(turbo_snail_calibration
    PUBLIC turbo_snail_core
    PUBLIC ${TURBOSNAIL_CORE_LIBRARIES}
)

# Platform-specific libraries
if(WIN32)
    target_link_libraries(turbo_snail_calibration
        PRIVATE d3d11.lib
        PRIVATE d3dcompiler.lib
        PRIVATE dxgi.lib
    )
endif()

# Apply common properties
set_target_properties(turbo_snail_calibration PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Platform-specific compile definitions
target_compile_definitions(turbo_snail_calibration PRIVATE
    $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN;NOMINMAX;UNICODE;_UNICODE;_CRT_SECURE_NO_WARNINGS;_SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING>
    $<$<PLATFORM_ID:Darwin>:GL_SILENCE_DEPRECATION>
    $<$<PLATFORM_ID:Linux>:LINUX;_LINUX_>
)

# Install calibration library
install(TARGETS turbo_snail_calibration
    EXPORT TurboSnailTargets
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Install calibration headers
install(DIRECTORY
    ${CMAKE_CURRENT_SOURCE_DIR}/
    DESTINATION include/calibration
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)