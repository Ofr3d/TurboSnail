# Algorithms library CMakeLists.txt

# Add subdirectories first
add_subdirectory(width_distribution)
add_subdirectory(toolpath)
add_subdirectory(orientation)
add_subdirectory(critical_zones)

# Create algorithms library that links all components
add_library(mako_algorithms INTERFACE)

# Link subdirectory libraries
target_link_libraries(mako_algorithms
    INTERFACE
        mako_width_distribution
        mako_toolpath
        mako_orientation
        mako_critical_zones
        mako_core
)

target_include_directories(mako_algorithms
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(mako_algorithms INTERFACE cxx_std_17)