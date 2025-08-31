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