# Core library CMakeLists.txt

# Add subdirectories first
add_subdirectory(geometry)
add_subdirectory(io)
add_subdirectory(slicing)
add_subdirectory(config)

# Create core library that links all components
add_library(mako_core INTERFACE)

# Link subdirectory libraries to core
target_link_libraries(mako_core
    INTERFACE
        mako_geometry
        mako_io
        mako_slicing
        mako_config
)

# Set include directories
target_include_directories(mako_core
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Compiler features
target_compile_features(mako_core INTERFACE cxx_std_17)

# MakoSlicer integrated pipeline library
add_library(mako_pipeline STATIC
    mako_pipeline.cpp
    integration_tests.cpp
)

target_include_directories(mako_pipeline PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(mako_pipeline
    mako_core
    mako_utils
    mako_algorithms_width
    mako_algorithms_toolpath
    mako_algorithms_critical_zones
    mako_algorithms_orientation
    mako_ai
)

# Integration test executable
add_executable(integration_tests
    integration_tests.cpp
)

target_link_libraries(integration_tests
    mako_pipeline
    mako_utils
)

# Add integration tests to CTest
add_test(NAME integration_tests COMMAND integration_tests)