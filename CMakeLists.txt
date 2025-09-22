cmake_minimum_required(VERSION 3.27)
project(TurboSnailWorking VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Vcpkg integration
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake
    CACHE STRING "Vcpkg toolchain file")

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/x64-windows/include)
link_directories(${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/installed/x64-windows/lib)

# Source files
set(TURBOSNAIL_WORKING_SOURCES
    turbo_snail_working.cpp
)

# Main executable
add_executable(turbo_snail_working ${TURBOSNAIL_WORKING_SOURCES})

# Link libraries
target_link_libraries(turbo_snail_working
    d3d11.lib
    d3dcompiler.lib
    dxgi.lib
    imgui.lib
    ole32.lib
    shell32.lib
    gdi32.lib
)

# Windows-specific settings
if(WIN32)
    target_compile_definitions(turbo_snail_working PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_compile_options(turbo_snail_working PRIVATE /W4)
    set_target_properties(turbo_snail_working PROPERTIES WIN32_EXECUTABLE TRUE)
endif()