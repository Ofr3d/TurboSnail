# Width distribution algorithm CMakeLists.txt

add_library(mako_width_distribution STATIC
    arachne_analyzer.cpp
    visibility_optimizer.cpp
    physics_validator.cpp
)

target_include_directories(mako_width_distribution
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_compile_features(mako_width_distribution PUBLIC cxx_std_17)

target_link_libraries(mako_width_distribution
    PUBLIC
        mako_core
        mako_utils
)