# Test Configuration
if(MAKO_ENABLE_TESTS)
    enable_testing()

    # Basic test framework
    add_executable(basic_tests
        basic_tests.cpp
    )

    target_link_libraries(basic_tests
        PRIVATE
            mako_utils
            mako_core
            mako_config
    )

    add_test(NAME basic_tests COMMAND basic_tests)
endif()

# Turbo Snail comprehensive test suite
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