# Slicing library CMakeLists.txt

add_library(mako_slicing STATIC
    layer_generator.cpp
    layer_utils.cpp
    infill_generator.cpp
    perimeter_generator.cpp
    support_generator.cpp
)

target_include_directories(mako_slicing
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(mako_slicing PUBLIC cxx_std_17)

# Link with geometry and utils
target_link_libraries(mako_slicing
    PUBLIC
        mako_geometry
        mako_utils
)