# TurboSnail Comprehensive Testing Framework CMake Configuration
# This file builds the complete testing suite for TurboSnail

cmake_minimum_required(VERSION 3.27.0)

# Project configuration
project(TurboSnailTests
    VERSION 1.0.0
    DESCRIPTION "Comprehensive testing framework for TurboSnail 3D slicer"
    LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific settings
if(MSVC)
    add_compile_options(/W4 /WX)
    add_definitions(-DUNICODE -D_UNICODE)
    add_definitions(-DNOMINMAX -DWIN32_LEAN_AND_MEAN)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Find required packages
find_package(GTest REQUIRED)
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/test_helpers)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# Add test helper library
add_library(test_helpers STATIC
    test_helpers/test_helpers.cpp
    test_helpers/mesh_generator.cpp
    test_helpers/gcode_validator.cpp
    test_helpers/performance_timer.cpp
    test_helpers/test_macros.hpp
)

target_link_libraries(test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Add core algorithm tests
add_library(core_algorithms_test STATIC
    comprehensive_core_algorithms_test.cpp
)

target_link_libraries(core_algorithms_test
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Add parameter validation tests
add_library(parameter_validation_test STATIC
    parameter_validation_test_framework.cpp
)

target_link_libraries(parameter_validation_test
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Main test executable
add_executable(comprehensive_test_runner
    comprehensive_test_runner.cpp
)

target_link_libraries(comprehensive_test_runner
    test_helpers
    core_algorithms_test
    parameter_validation_test
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Individual test suites
add_executable(core_algorithms_test_suite
    unit_tests/engine/test_slicing_algorithms.cpp
    unit_tests/engine/test_mesh_operations.cpp
    unit_tests/engine/test_geometry_operations.cpp
    unit_tests/engine/test_gpu_slicer.cpp
)

target_link_libraries(core_algorithms_test_suite
    test_helpers
    core_algorithms_test
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

add_executable(parameter_validation_test_suite
    unit_tests/config/test_parameter_validation.cpp
    unit_tests/config/test_physics_constraints.cpp
    unit_tests/config/test_material_properties.cpp
)

target_link_libraries(parameter_validation_test_suite
    test_helpers
    parameter_validation_test
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

add_executable(input_output_test_suite
    unit_tests/input/test_file_io_system.cpp
    unit_tests/input/test_multi_format_loader.cpp
    unit_tests/input/test_mesh_validation.cpp
    unit_tests/output/test_gcode_generator.cpp
    unit_tests/output/test_printer_connectivity.cpp
)

target_link_libraries(input_output_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

add_executable(performance_test_suite
    performance_tests/test_slicing_performance.cpp
    performance_tests/test_memory_benchmarks.cpp
    performance_tests/test_gpu_performance.cpp
    performance_tests/test_concurrent_processing.cpp
)

target_link_libraries(performance_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

add_executable(integration_test_suite
    integration_tests/test_end_to_end_pipeline.cpp
    integration_tests/test_gui_integration.cpp
    integration_tests/test_printer_communication.cpp
    integration_tests/test_material_handling.cpp
)

target_link_libraries(integration_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

add_executable(quality_assurance_test_suite
    quality_tests/test_geometric_accuracy.cpp
    quality_tests/test_print_quality.cpp
    quality_tests test_material_compatibility.cpp
    quality_tests/test_calibration_validation.cpp
)

target_link_libraries(quality_assurance_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Stress testing suite
add_executable(stress_test_suite
    stress_tests/test_large_mesh_handling.cpp
    stress_tests/test_memory_limits.cpp
    stress_tests/test_concurrent_load.cpp
    stress_tests/test_error_recovery.cpp
)

target_link_libraries(stress_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Security test suite
add_executable(security_test_suite
    security_tests/test_input_validation.cpp
    security_tests/test_file_security.cpp
    security_tests test_network_security.cpp
    security_tests/test_data_protection.cpp
)

target_link_libraries(security_test_suite
    test_helpers
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

# Custom test commands
add_custom_command(
    TARGET comprehensive_test_runner
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/test_data
    $<TARGET_FILE_DIR:comprehensive_test_runner>/test_data
)

# Test discovery and registration
enable_testing()

# Register individual test suites
gtest_discover_tests(core_algorithms_test_suite)
gtest_discover_tests(parameter_validation_test_suite)
gtest_discover_tests(input_output_test_suite)
gtest_discover_tests(performance_test_suite)
gtest_discover_tests(integration_test_suite)
gtest_discover_tests(quality_assurance_test_suite)
gtest_discover_tests(stress_test_suite)
gtest_discover_tests(security_test_suite)

# Comprehensive test runner
add_test(
    NAME ComprehensiveTestSuite
    COMMAND comprehensive_test_runner
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Test configuration
set(TEST_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/test_data")
set(TEST_OUTPUT_DIR "${CMAKE_BINARY_DIR}/test_output")

# Create test output directory
file(MAKE_DIRECTORY ${TEST_OUTPUT_DIR})

# Test-specific configurations
set_target_properties(test_helpers PROPERTIES
    FOLDER "Test Framework/Libraries"
)

set_target_properties(core_algorithms_test PROPERTIES
    FOLDER "Test Framework/Libraries"
)

set_target_properties(parameter_validation_test PROPERTIES
    FOLDER "Test Framework/Libraries"
)

set_target_properties(comprehensive_test_runner PROPERTIES
    FOLDER "Test Framework/Executables"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(core_algorithms_test_suite PROPERTIES
    FOLDER "Test Suites/Core"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(parameter_validation_test_suite PROPERTIES
    FOLDER "Test Suites/Validation"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(input_output_test_suite PROPERTIES
    FOLDER "Test Suites/IO"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(performance_test_suite PROPERTIES
    FOLDER "Test Suites/Performance"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(integration_test_suite PROPERTIES
    FOLDER "Test Suites/Integration"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(quality_assurance_test_suite PROPERTIES
    FOLDER "Test Suites/Quality"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(stress_test_suite PROPERTIES
    FOLDER "Test Suites/Stress"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(security_test_suite PROPERTIES
    FOLDER "Test Suites/Security"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Install targets
install(TARGETS comprehensive_test_runner
    RUNTIME DESTINATION bin
)

install(TARGETS core_algorithms_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS parameter_validation_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS input_output_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS performance_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS integration_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS quality_assurance_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS stress_test_suite
    RUNTIME DESTINATION bin
)

install(TARGETS security_test_suite
    RUNTIME DESTINATION bin
)

# Install test data and documentation
install(DIRECTORY ${TEST_DATA_DIR}
    DESTINATION share/turbo_snail/tests
)

install(FILES README.md
    DESTINATION share/turbo_snail/tests
)

# Package configuration
set(CPACK_PACKAGE_NAME "TurboSnail-Tests")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION "TurboSnail comprehensive testing framework")
set(CPACK_PACKAGE_VENDOR "TurboSnail Team")

include(CPack)

# Build configuration summary
message(STATUS "=== TurboSnail Testing Framework Configuration ===")
message(STATUS "CMake Version: ${CMAKE_VERSION}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Test Data Directory: ${TEST_DATA_DIR}")
message(STATUS "Test Output Directory: ${TEST_OUTPUT_DIR}")
message(STATUS "Test Suites:")
message(STATUS "  - Core Algorithms")
message(STATUS "  - Parameter Validation")
message(STATUS "  - Input/Output")
message(STATUS "  - Performance")
message(STATUS "  - Integration")
message(STATUS "  - Quality Assurance")
message(STATUS "  - Stress Testing")
message(STATUS "  - Security")
message(STATUS "==============================================")

# Define test macros for easier test creation
macro(TURBOSNAIL_ADD_TEST test_name test_source)
    add_executable(${test_name} ${test_source})
    target_link_libraries(${test_name}
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )
    gtest_discover_tests(${test_name})
    set_target_properties(${test_name} PROPERTIES
        FOLDER "Custom Tests"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endmacro()

# Performance test macro
macro(TURBOSNAIL_ADD_PERFORMANCE_TEST test_name test_source)
    add_executable(${test_name} ${test_source})
    target_link_libraries(${test_name}
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )
    target_compile_definitions(${test_name} PRIVATE TURBOSNAIL_PERFORMANCE_TESTING)
    gtest_discover_tests(${test_name})
    set_target_properties(${test_name} PROPERTIES
        FOLDER "Performance Tests"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endmacro()

# Integration test macro
macro(TURBOSNAIL_ADD_INTEGRATION_TEST test_name test_source)
    add_executable(${test_name} ${test_source})
    target_link_libraries(${test_name}
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )
    target_compile_definitions(${test_name} PRIVATE TURBOSNAIL_INTEGRATION_TESTING)
    gtest_discover_tests(${test_name})
    set_target_properties(${test_name} PROPERTIES
        FOLDER "Integration Tests"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endmacro()

# Quality test macro
macro(TURBOSNAIL_ADD_QUALITY_TEST test_name test_source)
    add_executable(${test_name} ${test_source})
    target_link_libraries(${test_name}
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )
    target_compile_definitions(${test_name} PRIVATE TURBOSNAIL_QUALITY_TESTING)
    gtest_discover_tests(${test_name})
    set_target_properties(${test_name} PROPERTIES
        FOLDER "Quality Tests"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endmacro()

# Security test macro
macro(TURBOSNAIL_ADD_SECURITY_TEST test_name test_source)
    add_executable(${test_name} ${test_source})
    target_link_libraries(${test_name}
        test_helpers
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )
    target_compile_definitions(${test_name} PRIVATE TURBOSNAIL_SECURITY_TESTING)
    gtest_discover_tests(${test_name})
    set_target_properties(${test_name} PROPERTIES
        FOLDER "Security Tests"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endmacro()

# Configure file for test settings
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/test_config.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/test_config.hpp
)

# Add test configuration to include directories
target_include_directories(test_helpers PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Memory leak detection (if available)
if(UNIX AND NOT APPLE)
    find_package(Valgrind)
    if(Valgrind_FOUND)
        add_test(NAME ValgrindMemoryCheck
            COMMAND valgrind --leak-check=full --show-leak-kinds=all
            $<TARGET_FILE:comprehensive_test_runner>
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        )
    endif()
endif()

# Code coverage (if available)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_program(LCOV lcov)
    find_program(GENHTML genhtml)

    if(LCOV AND GENHTML)
        add_custom_target(coverage
            COMMAND ${LCOV} --capture --directory . --output-file coverage.info
            COMMAND ${LCOV} --remove coverage.info '/usr/*' --output-file coverage.info.cleaned
            COMMAND ${GENHTML} coverage.info.cleaned --output-directory coverage_report
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Generating code coverage report"
        )
    endif()
endif()

# Benchmark testing
find_package(benchmark QUIET)
if(benchmark_FOUND)
    add_executable(benchmark_tests
        benchmarks/slicing_benchmark.cpp
        benchmarks/memory_benchmark.cpp
        benchmarks/concurrency_benchmark.cpp
    )

    target_link_libraries(benchmark_tests
        test_helpers
        benchmark::benchmark
        benchmark::benchmark_main
        Threads::Threads
    )

    set_target_properties(benchmark_tests PROPERTIES
        FOLDER "Benchmarks"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endif()

# Fuzz testing (if available)
find_package(LibFuzzing QUIET)
if(LibFuzzing_FOUND)
    add_executable(fuzz_tests
        fuzzing/fuzz_mesh_loader.cpp
        fuzzing/fuzz_gcode_generator.cpp
        fuzzing/fuzz_parameter_validation.cpp
    )

    target_link_libraries(fuzz_tests
        test_helpers
        LibFuzzing::Engine
        Threads::Threads
    )

    set_target_properties(fuzz_tests PROPERTIES
        FOLDER "Fuzzing"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    )
endif()

# Continuous integration configuration
if(DEFINED ENV{CI} OR DEFIN ENV{GITHUB_ACTIONS})
    # CI-specific settings
    add_definitions(-DTURBOSNAIL_CI_BUILD)

    # Enable more verbose output
    add_compile_options(-DTURBOSNAIL_VERBOSE_LOGGING)

    # Set test timeouts
    set(TEST_TIMEOUT 300 CACHE STRING "Test timeout in seconds")

    # Configure test output for CI
    set(CMAKE_TEST_OUTPUT_FILE_NAME "test_results.xml")
    set(CMAKE_TEST_OUTPUT_JUNIT ON)
endif()

# Development mode configuration
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DTURBOSNAIL_DEVELOPMENT_MODE)
    add_compile_options(-g3 -O0)

    # Enable additional checks
    if(MSVC)
        add_compile_options(/RTC1)
    else()
        add_compile_options(-fsanitize=address -fsanitize=undefined)
    endif()
endif()

# Release mode configuration
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_definitions(-DTURBOSNAIL_RELEASE_MODE)
    add_compile_options(-O3 -DNDEBUG)

    # Enable link-time optimization
    if(MSVC)
        add_link_options(/LTCG)
    else()
        add_link_options(-flto)
    endif()
endif()

# Final configuration summary
message(STATUS "Testing framework configuration complete!")
message(STATUS "Ready to build and run comprehensive tests!")