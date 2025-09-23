cmake_minimum_required(VERSION 3.27)
project(TurboSnailWorking VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type configurations
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Cross-platform compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    # MSVC flags
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /RTC1 /Zi /MTd")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /Oi /Ot /GL /MT")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} /O2 /Zi /MT")
    add_compile_options(/W4 /permissive- /WX)
else()
    # GCC/Clang flags
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -g -pthread")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG -pthread")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -O2 -g -pthread")

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-Wall -Wextra -Weverything -Werror)
    endif()
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Vcpkg integration
if(DEFINED ENV{VCPKG_ROOT} AND EXISTS "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
endif()

# Add our cmake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Platform-specific configurations
if(WIN32)
    set(VCPKG_TRIPLET "x64-windows")
elseif(APPLE)
    set(VCPKG_TRIPLET "x64-osx")
else()
    set(VCPKG_TRIPLET "x64-linux")
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/include")
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/include)
    link_directories(${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/${VCPKG_TRIPLET}/lib)
endif()

# Source files for Streamlined GUI application
set(TURBOSNAIL_GUI_SOURCES
    turbo_snail_gui.cpp
    ui/model_viewer.cpp
    ui/settings_panel.cpp
    input/mesh_loader.cpp
    utils/utils.cpp
    engine/geometry/geometry_types.cpp
    cloud/cloud_sync_manager.cpp
    ui/imgui/cloud_management_panel.cpp
    output/data_collection/data_collector.cpp
    output/data_collection/privacy_controls.cpp
    plugin/plugin_manager.cpp
    plugin/sdk/plugin_sdk.cpp
    plugin/formats/file_format_plugin.cpp
    plugin/ui/plugin_management_ui.cpp
    plugin/examples/example_file_format_plugin.cpp
)

# Streamlined GUI application
add_executable(turbo_snail_gui ${TURBOSNAIL_GUI_SOURCES})

# Find Clipper2 library
find_package(Clipper2 REQUIRED)

# Find additional libraries for cloud functionality
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)

# Link libraries for Streamlined GUI application
target_link_libraries(turbo_snail_gui
    d3d11.lib
    d3dcompiler.lib
    dxgi.lib
    imgui.lib
    Clipper2::clipper2
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    nlohmann_json::nlohmann_json
    ole32.lib
    shell32.lib
    gdi32.lib
    comctl32.lib
    ws2_32.lib
    crypt32.lib
)

# Add Clipper2 compile definition
target_compile_definitions(turbo_snail_gui PRIVATE HAVE_CLIPPER2)

# Platform-specific settings
if(WIN32)
    # Common definitions for all targets
    set(COMMON_DEFINES
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
        _SILENCE_CXX17_C_HEADER_DEPRECATION_WARNING
    )

    # Apply to Streamlined GUI application
    target_compile_definitions(turbo_snail_gui PRIVATE ${COMMON_DEFINES})
    set_target_properties(turbo_snail_gui PROPERTIES
        WIN32_EXECUTABLE TRUE
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
elseif(APPLE)
    # macOS specific definitions
    target_compile_definitions(turbo_snail_gui PRIVATE
        GL_SILENCE_DEPRECATION
    )
    set_target_properties(turbo_snail_gui PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
else()
    # Linux specific definitions
    target_compile_definitions(turbo_snail_gui PRIVATE
        LINUX
        _LINUX_
    )
    set_target_properties(turbo_snail_gui PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
endif()

# Comprehensive memory leak test
set(COMPREHENSIVE_MEMORY_TEST_SOURCES
    tests/comprehensive_memory_leak_test.cpp
    utils/memory_leak_detector.cpp
)

add_executable(comprehensive_memory_test ${COMPREHENSIVE_MEMORY_TEST_SOURCES})

# Link libraries for memory test
target_link_libraries(comprehensive_memory_test
    Clipper2::clipper2
)

# Apply Windows-specific settings to memory test
if(WIN32)
    target_compile_definitions(comprehensive_memory_test PRIVATE ${COMMON_DEFINES})
    target_compile_options(comprehensive_memory_test PRIVATE ${COMMON_COMPILE_OPTIONS})
    set_target_properties(comprehensive_memory_test PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
endif()

# Simple memory leak test (no external dependencies)
add_executable(simple_memory_test tests/simple_memory_test.cpp)

# Apply Windows-specific settings to simple memory test
if(WIN32)
    target_compile_definitions(simple_memory_test PRIVATE ${COMMON_DEFINES})
    target_compile_options(simple_memory_test PRIVATE ${COMMON_COMPILE_OPTIONS})
    set_target_properties(simple_memory_test PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
endif()