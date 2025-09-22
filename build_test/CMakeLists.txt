cmake_minimum_required(VERSION 3.27)
project(Clean3DTest VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Vcpkg integration
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake
    CACHE STRING "Vcpkg toolchain file")

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
link_directories(${CMAKE_CURRENT_SOURCE_DIR}/lib)

# Source files - ONLY the working files
set(CLEAN_3D_SOURCES
    direct_3d_test.cpp
)

# Main executable
add_executable(clean_3d_test ${CLEAN_3D_SOURCES})

# Link libraries
target_link_libraries(clean_3d_test
    d3d11.lib
    d3dcompiler.lib
    dxgi.lib
    ole32.lib
    shell32.lib
    gdi32.lib
)

# Windows-specific settings
if(WIN32)
    target_compile_definitions(clean_3d_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_compile_options(clean_3d_test PRIVATE /W4)
    set_target_properties(clean_3d_test PROPERTIES WIN32_EXECUTABLE TRUE)
endif()