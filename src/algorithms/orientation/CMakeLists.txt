# Orientation optimization CMakeLists.txt

add_library(mako_orientation STATIC
    feature_extractor.cpp
    multi_objective.cpp
    ml_predictor.cpp
    printer_aware.cpp
)

target_include_directories(mako_orientation
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_compile_features(mako_orientation PUBLIC cxx_std_17)

target_link_libraries(mako_orientation
    PUBLIC
        mako_core
        mako_utils
)