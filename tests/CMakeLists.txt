# Minimal test suite
add_executable(turbo-snail-test-suite
    run_test_suite.cpp
    turbo_snail_test_suite.cpp
)

target_link_libraries(turbo-snail-test-suite
    PRIVATE
        turbo_snail_utils
        turbo_snail_io
        turbo_snail_geometry
        turbo_snail_algorithms
        turbo_snail_slicing
        turbo_snail_gpu
        turbo_snail_performance
        turbo_snail_config
)

target_include_directories(turbo-snail-test-suite
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src
)