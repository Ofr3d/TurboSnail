# AI Genetic Optimizer Module
add_library(mako_genetic_optimizer
    genetic_optimizer.cpp
)

target_link_libraries(mako_genetic_optimizer
    PRIVATE
        mako_utils
        mako_geometry
)

target_include_directories(mako_genetic_optimizer
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../../
)