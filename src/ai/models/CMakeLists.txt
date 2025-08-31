# AI Models Module  
add_library(mako_ai_models
    neural_network.cpp
    path_predictor.cpp
)

target_link_libraries(mako_ai_models
    PRIVATE
        mako_utils
        mako_geometry
)

target_include_directories(mako_ai_models
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../../
)