# Critical zones enhancement CMakeLists.txt

add_library(mako_critical_zones STATIC
    zone_detector.cpp
    adhesion_enhancer.cpp
)

target_include_directories(mako_critical_zones
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_compile_features(mako_critical_zones PUBLIC cxx_std_17)

target_link_libraries(mako_critical_zones
    PUBLIC
        mako_core
        mako_utils
)