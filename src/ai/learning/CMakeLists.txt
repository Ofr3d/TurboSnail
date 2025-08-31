# Reinforcement Learning module
cmake_minimum_required(VERSION 3.10)

# Create the reinforcement learning library
add_library(mako_rl STATIC
    reinforcement_optimizer.cpp
    rl_environments.cpp
    rl_utils.cpp
)

target_include_directories(mako_rl PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(mako_rl
    mako_utils
    mako_config
)

# Reinforcement Learning test executable
add_executable(rl_test
    rl_test.cpp
)

target_link_libraries(rl_test
    mako_rl
    mako_utils
    mako_config
)

# Add test
add_test(NAME rl_tests COMMAND rl_test)