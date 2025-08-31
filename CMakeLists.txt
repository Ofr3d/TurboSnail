cmake_minimum_required(VERSION 3.15)

project(MakoSlicer
    VERSION 1.0.0
    DESCRIPTION "Intelligent 3D printing slicer with AI optimization"
    LANGUAGES CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build configuration options
option(MAKO_ENABLE_AI "Enable AI/ML components" ON)
option(MAKO_ENABLE_TESTS "Build tests" ON)
option(MAKO_ENABLE_TOOLS "Build development tools" ON)
option(MAKO_USE_SYSTEM_LIBS "Use system libraries instead of bundled" OFF)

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

# Find required packages
find_package(Threads REQUIRED)

# Try to find system libraries if requested
if(MAKO_USE_SYSTEM_LIBS)
    find_package(CGAL QUIET)
    find_package(Eigen3 QUIET)
    find_package(embree 3.0 QUIET)
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Add subdirectories for each component
add_subdirectory(src/core/config)  # Only config, skip geometry due to MSVC issues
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

# Main executable (minimal working version)
add_executable(mako-slicer src/mako_minimal.cpp)

target_link_libraries(mako-slicer
    mako_config
    mako_utils
    Threads::Threads
)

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