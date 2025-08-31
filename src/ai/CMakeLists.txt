# AI library CMakeLists.txt

# Add subdirectories
add_subdirectory(genetic_optimizer)
add_subdirectory(models)
add_subdirectory(learning)

# Main AI library (interface only)
add_library(mako_ai INTERFACE)

# Link subdirectory libraries
target_link_libraries(mako_ai
    INTERFACE
        mako_genetic_optimizer
        mako_ai_models
        mako_rl
)

target_include_directories(mako_ai
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(mako_ai INTERFACE cxx_std_17)