cmake_minimum_required(VERSION 3.27)
project(Simple3DTest VERSION 1.0.0 LANGUAGES CXX)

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
set(SIMPLE_3D_TEST_SOURCES
    simple_3d_test.cpp
    minimal_renderer3d.cpp
    imgui_impl_win32.cpp
    imgui_impl_dx11.cpp
)

# Main executable
add_executable(simple_3d_test ${SIMPLE_3D_TEST_SOURCES})

# Link libraries
target_link_libraries(simple_3d_test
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
    target_compile_definitions(simple_3d_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_compile_options(simple_3d_test PRIVATE /W4)
    set_target_properties(simple_3d_test PROPERTIES WIN32_EXECUTABLE TRUE)
endif()