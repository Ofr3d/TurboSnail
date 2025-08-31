# Utils library CMakeLists.txt

add_library(mako_utils STATIC
    math_utils.cpp
    performance_timer.cpp
    logging.cpp
    memory_pool.cpp
    benchmark_suite.cpp
)

target_include_directories(mako_utils
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(mako_utils PUBLIC cxx_std_17)

# Link threading library for performance timer
target_link_libraries(mako_utils
    PUBLIC
        Threads::Threads
)