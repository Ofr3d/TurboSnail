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