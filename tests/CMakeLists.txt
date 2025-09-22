# Comprehensive Test Suite for TurboSnail
cmake_minimum_required(VERSION 3.27)

# Find Google Test
find_package(GTest REQUIRED)
find_package(Benchmark REQUIRED)

# Enable testing
enable_testing()

# Test coverage options
option(ENABLE_TEST_COVERAGE "Enable test coverage reporting" OFF)
option(ENABLE_MEMORY_SANITIZER "Enable memory sanitizer for tests" OFF)
option(ENABLE_ADDRESS_SANITIZER "Enable address sanitizer for tests" OFF)

# Coverage flags
if(ENABLE_TEST_COVERAGE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
endif()

# Sanitizer flags
if(ENABLE_MEMORY_SANITIZER)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=memory")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=memory")
endif()

if(ENABLE_ADDRESS_SANITIZER)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fsanitize=undefined")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address -fsanitize=undefined")
endif()

# Test source directories
set(TEST_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(TEST_FIXTURES_DIR ${TEST_SOURCE_DIR}/fixtures)
set(UNIT_TESTS_DIR ${TEST_SOURCE_DIR}/unit_tests)
set(INTEGRATION_TESTS_DIR ${TEST_SOURCE_DIR}/integration_tests)
set(PERFORMANCE_TESTS_DIR ${TEST_SOURCE_DIR}/performance_tests)
set(PROPERTY_TESTS_DIR ${TEST_SOURCE_DIR}/property_tests)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR}/input)
include_directories(${CMAKE_SOURCE_DIR}/engine)
include_directories(${CMAKE_SOURCE_DIR}/output)
include_directories(${CMAKE_SOURCE_DIR}/utils)
include_directories(${CMAKE_SOURCE_DIR}/config)

# Test helper library
add_library(test_helpers STATIC
    test_helpers/test_helpers.cpp
    test_helpers/mesh_generator.cpp
    test_helpers/gcode_validator.cpp
    test_helpers/performance_timer.cpp
    test_helpers/test_macros.hpp
)

target_link_libraries(test_helpers
    PUBLIC
        GTest::gtest
        GTest::gtest_main
        Benchmark::benchmark
)

target_include_directories(test_helpers
    PUBLIC ${TEST_SOURCE_DIR}/test_helpers
)

# ========== UNIT TESTS ==========

# Input module tests
add_executable(input_tests
    unit_tests/input/test_multi_format_loader.cpp
    unit_tests/input/test_mesh_processing.cpp
    unit_tests/input/test_file_validators.cpp
)

target_link_libraries(input_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# Engine module tests
add_executable(engine_tests
    unit_tests/engine/test_geometry_operations.cpp
    unit_tests/engine/test_mesh_slicing.cpp
    unit_tests/engine/test_algorithms.cpp
    unit_tests/engine/test_spatial_acceleration.cpp
    unit_tests/engine/test_gpu_slicing.cpp
)

target_link_libraries(engine_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# Output module tests
add_executable(output_tests
    unit_tests/output/test_gcode_generation.cpp
    unit_tests/output/test_printer_connectivity.cpp
    unit_tests/output/test_multi_material.cpp
)

target_link_libraries(output_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# Utils module tests
add_executable(utils_tests
    unit_tests/utils/test_logging.cpp
    unit_tests/utils/test_math_utils.cpp
    unit_tests/utils/test_memory_pool.cpp
    unit_tests/utils/test_performance_timer.cpp
    unit_tests/utils/test_error_handling.cpp
)

target_link_libraries(utils_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# Config module tests
add_executable(config_tests
    unit_tests/config/test_quality_presets.cpp
    unit_tests/config/test_material_profiles.cpp
    unit_tests/config/test_printer_profiles.cpp
    unit_tests/config/test_settings_validation.cpp
)

target_link_libraries(config_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# ========== INTEGRATION TESTS ==========

add_executable(integration_tests
    integration_tests/test_end_to_end_pipeline.cpp
    integration_tests/test_file_format_compatibility.cpp
    integration_tests/test_gpu_cpu_consistency.cpp
    integration_tests/test_settings_persistence.cpp
)

target_link_libraries(integration_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# ========== PERFORMANCE TESTS ==========

add_executable(performance_tests
    performance_tests/test_slicing_performance.cpp
    performance_tests/test_memory_usage.cpp
    performance_tests/test_large_model_performance.cpp
    performance_tests/test_concurrent_operations.cpp
)

target_link_libraries(performance_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Benchmark::benchmark
)

# ========== PROPERTY-BASED TESTS ==========

add_executable(property_tests
    property_tests/test_geometry_properties.cpp
    property_tests/test_mesh_properties.cpp
    property_tests/test_gcode_properties.cpp
)

target_link_libraries(property_tests
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# ========== LEGACY TEST SUITE (Keep for compatibility) ==========

add_executable(turbo-snail-test-suite
    run_test_suite.cpp
    turbo_snail_test_suite.cpp
)

target_link_libraries(turbo-snail-test-suite
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# ========== TEST REGISTRATION ==========

# Register all tests with CTest
add_test(NAME input_tests COMMAND input_tests)
add_test(NAME engine_tests COMMAND engine_tests)
add_test(NAME output_tests COMMAND output_tests)
add_test(NAME utils_tests COMMAND utils_tests)
add_test(NAME config_tests COMMAND config_tests)
add_test(NAME integration_tests COMMAND integration_tests)
add_test(NAME performance_tests COMMAND performance_tests)
add_test(NAME property_tests COMMAND property_tests)
add_test(NAME legacy_tests COMMAND turbo-snail-test-suite)

# Test properties
set_tests_properties(input_tests PROPERTIES
    LABELS "unit;input"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(engine_tests PROPERTIES
    LABELS "unit;engine"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(output_tests PROPERTIES
    LABELS "unit;output"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(utils_tests PROPERTIES
    LABELS "unit;utils"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(config_tests PROPERTIES
    LABELS "unit;config"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(integration_tests PROPERTIES
    LABELS "integration"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(performance_tests PROPERTIES
    LABELS "performance"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

set_tests_properties(property_tests PROPERTIES
    LABELS "property"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ========== TEST SUITE EXECUTABLE ==========

# Main test runner
add_executable(test_runner
    test_main.cpp
)

target_link_libraries(test_runner
    PRIVATE
        test_helpers
        GTest::gtest
        GTest::gtest_main
)

# Test discovery and execution
add_custom_target(run_tests
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS input_tests engine_tests output_tests utils_tests config_tests
             integration_tests performance_tests property_tests turbo-snail-test-suite
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Coverage reporting
if(ENABLE_TEST_COVERAGE)
    find_program(LCOV lcov)
    find_program(GENHTML genhtml)

    if(LCOV AND GENHTML)
        add_custom_target(coverage
            COMMAND ${LCOV} --directory . --capture --output-file coverage.info
            COMMAND ${LCOV} --remove coverage.info '/usr/*' '*/vcpkg/*' '*/tests/*' --output-file coverage.info.filtered
            COMMAND ${GENHTML} coverage.info.filtered --output-directory coverage_report
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        )
    endif()
endif()

# ========== INSTALLATION ==========

install(TARGETS
    input_tests engine_tests output_tests utils_tests config_tests
    integration_tests performance_tests property_tests test_runner
    turbo-snail-test-suite
    DESTINATION lib/tests
)

# ========== CONFIGURATION SUMMARY ==========

message(STATUS "=== TurboSnail Test Configuration ===")
message(STATUS "Test coverage: ${ENABLE_TEST_COVERAGE}")
message(STATUS "Memory sanitizer: ${ENABLE_MEMORY_SANITIZER}")
message(STATUS "Address sanitizer: ${ENABLE_ADDRESS_SANITIZER}")
message(STATUS "Test executables will be built in: ${CMAKE_CURRENT_BINARY_DIR}")
message(STATUS "Run tests with: make run_tests")
message(STATUS "Run individual tests with: ctest --output-on-failure")