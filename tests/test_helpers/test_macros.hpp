/**
 * @file test_macros.hpp
 * @file TurboSnail-specific test macros and utilities
 */

#ifndef TURBOSNAIL_TEST_MACROS_HPP
#define TURBOSNAIL_TEST_MACROS_HPP

#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "performance_timer.hpp"

// General test macros
#define TURBOSNAIL_ASSERT_OK(expression) \
    ASSERT_EQ((expression), 0) << "Expected success (0) but got error"

#define TURBOSNAIL_ASSERT_SUCCESS(expression) \
    ASSERT_TRUE((expression)) << "Expected success (true) but got failure"

#define TURBOSNAIL_ASSERT_FAILS(expression) \
    ASSERT_FALSE((expression)) << "Expected failure (false) but got success"

#define TURBOSNAIL_EXPECT_OK(expression) \
    EXPECT_EQ((expression), 0) << "Expected success (0) but got error"

#define TURBOSNAIL_EXPECT_SUCCESS(expression) \
    EXPECT_TRUE((expression)) << "Expected success (true) but got failure"

#define TURBOSNAIL_EXPECT_FAILS(expression) \
    EXPECT_FALSE((expression)) << "Expected failure (false) but got success"

// File-based test macros
#define TURBOSNAIL_ASSERT_FILE_EXISTS(filename) \
    ASSERT_TRUE(std::filesystem::exists(filename)) << "File does not exist: " << filename

#define TURBOSNAIL_ASSERT_FILE_NOT_EXISTS(filename) \
    ASSERT_FALSE(std::filesystem::exists(filename)) << "File should not exist: " << filename

#define TURBOSNAIL_ASSERT_FILE_SIZE_GT(filename, size) \
    ASSERT_GT(turbo_snail::testing::get_file_size(filename), static_cast<uint64_t>(size)) \
        << "File size of " << filename << " is not greater than " << size

#define TURBOSNAIL_ASSERT_FILE_SIZE_LT(filename, size) \
    ASSERT_LT(turbo_snail::testing::get_file_size(filename), static_cast<uint64_t>(size)) \
        << "File size of " << filename << " is not less than " << size

// G-code test macros
#define TURBOSNAIL_ASSERT_VALID_GCODE(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        ASSERT_TRUE(result.is_valid) << "G-code file is not valid: " << filename \
            << "\nErrors:\n" << (result.errors.empty() ? "None" : result.errors[0]); \
    } while(0)

#define TURBOSNAIL_ASSERT_GCODE_HAS_MOVEMENT(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        ASSERT_TRUE(result.has_movement) << "G-code file has no movement commands: " << filename; \
    } while(0)

#define TURBOSNAIL_ASSERT_GCODE_HAS_EXTRUSION(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        ASSERT_TRUE(result.has_extrusion) << "G-code file has no extrusion commands: " << filename; \
    } while(0)

#define TURBOSNAIL_ASSERT_GCODE_HAS_TEMPERATURE(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        ASSERT_TRUE(result.has_temperature_control) << "G-code file has no temperature commands: " << filename; \
    } while(0)

#define TURBOSNAIL_ASSERT_GCODE_LINE_COUNT(filename, expected_lines, tolerance_percent) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        int tolerance = static_cast<int>(expected_lines * tolerance_percent / 100.0); \
        ASSERT_NEAR(result.total_lines, expected_lines, tolerance) \
            << "G-code file line count mismatch: expected " << expected_lines \
            << "±" << tolerance << ", got " << result.total_lines; \
    } while(0)

// Mesh test macros
#define TURBOSNAIL_ASSERT_VALID_MESH(filename) \
    do { \
        auto result = turbo_snail::testing::validate_mesh_stl(filename); \
        ASSERT_TRUE(result.is_valid) << "Mesh file is not valid: " << filename \
            << "\nError: " << (result.error_message.empty() ? "Unknown error" : result.error_message); \
    } while(0)

#define TURBOSNAIL_ASSERT_MESH_TRIANGLE_COUNT(filename, expected_count, tolerance_percent) \
    do { \
        auto result = turbo_snail::testing::validate_mesh_stl(filename); \
        int tolerance = static_cast<int>(expected_count * tolerance_percent / 100.0); \
        ASSERT_NEAR(static_cast<int>(result.triangle_count), expected_count, tolerance) \
            << "Mesh triangle count mismatch: expected " << expected_count \
            << "±" << tolerance << ", got " << result.triangle_count; \
    } while(0)

// Performance test macros
#define TURBOSNAIL_ASSERT_PERFORMANCE_LE(test_name, actual_time, max_time) \
    ASSERT_LE(actual_time, max_time) \
        << "Performance assertion failed for " << test_name << ": " \
        << "Execution time " << actual_time << "ms exceeds limit " << max_time << "ms"

#define TURBOSNAIL_EXPECT_PERFORMANCE_LE(test_name, actual_time, max_time) \
    EXPECT_LE(actual_time, max_time) \
        << "Performance warning for " << test_name << ": " \
        << "Execution time " << actual_time << "ms exceeds limit " << max_time << "ms"

#define TURBOSNAIL_ASSERT_PERFORMANCE_IMPROVEMENT(test_name, new_time, old_time, min_improvement_percent) \
    do { \
        double improvement_percent = (old_time - new_time) / old_time * 100.0; \
        ASSERT_GE(improvement_percent, min_improvement_percent) \
            << "Performance improvement assertion failed for " << test_name << ": " \
            << "Improvement of " << improvement_percent << "% is below required " << min_improvement_percent << "%"; \
    } while(0)

// Memory usage test macros
#define TURBOSNAIL_ASSERT_MEMORY_USAGE_LE(actual_mb, max_mb) \
    ASSERT_LE(actual_mb, max_mb) \
        << "Memory usage " << actual_mb << "MB exceeds limit " << max_mb << "MB"

#define TURBOSNAIL_EXPECT_MEMORY_USAGE_LE(actual_mb, max_mb) \
    EXPECT_LE(actual_mb, max_mb) \
        << "Memory usage warning: " << actual_mb << "MB exceeds limit " << max_mb << "MB"

// Test fixture macros
#define TURBOSNAIL_TEST_F(test_fixture, test_name) \
    TEST_F(test_fixture, test_name)

#define TURBOSNAIL_TEST_P(test_fixture, test_name) \
    TEST_P(test_fixture, test_name)

#define TURBOSNAIL_INSTANTIATE_TEST_SUITE_P(prefix, test_fixture, ...) \
    INSTANTIATE_TEST_SUITE_P(prefix, test_fixture, __VA_ARGS__)

// Parameterized test macros
#define TURBOSNAIL_TEST_WITH_PARAM(test_suite, test_name, param) \
    TEST_P(test_suite, test_name)

#define TURBOSNAIL_TEST_WITH_PARAM_F(test_fixture, test_name, param) \
    TEST_P(test_fixture, test_name)

// Disabled test macros
#define TURBOSNAIL_TEST_DISABLED(test_suite, test_name) \
    TEST(test_suite, DISABLED_##test_name)

#define TURBOSNAIL_TEST_F_DISABLED(test_fixture, test_name) \
    TEST_F(test_fixture, DISABLED_##test_name)

// Stress test macros
#define TURBOSNAIL_STRESS_TEST(test_suite, test_name) \
    TEST(test_suite, test_name##_Stress)

#define TURBOSNAIL_STRESS_TEST_F(test_fixture, test_name) \
    TEST_F(test_fixture, test_name##_Stress)

// Performance test macros
#define TURBOSNAIL_PERFORMANCE_TEST(test_suite, test_name, max_time_ms) \
    TEST(test_suite, test_name) { \
        turbo_snail::testing::PerformanceTimer timer; \
        test_name##_Body(); \
        double elapsed = timer.elapsed_ms(); \
        TURBOSNAIL_ASSERT_PERFORMANCE_LE(#test_name, elapsed, max_time_ms); \
    }

#define TURBOSNAIL_PERFORMANCE_TEST_F(test_fixture, test_name, max_time_ms) \
    TEST_F(test_fixture, test_name) { \
        turbo_snail::testing::PerformanceTimer timer; \
        test_name##_Body(); \
        double elapsed = timer.elapsed_ms(); \
        TURBOSNAIL_ASSERT_PERFORMANCE_LE(#test_name, elapsed, max_time_ms); \
    }

// Integration test macros
#define TURBOSNAIL_INTEGRATION_TEST(test_suite, test_name) \
    TEST(test_suite, test_name##_Integration)

#define TURBOSNAIL_INTEGRATION_TEST_F(test_fixture, test_name) \
    TEST_F(test_fixture, test_name##_Integration)

// Regression test macros
#define TURBOSNAIL_REGRESSION_TEST(test_suite, test_name, bug_id) \
    TEST(test_suite, test_name##_Regression_##bug_id)

#define TURBOSNAIL_REGRESSION_TEST_F(test_fixture, test_name, bug_id) \
    TEST_F(test_fixture, test_name##_Regression_##bug_id)

// Concurrency test macros
#define TURBOSNAIL_CONCURRENCY_TEST(test_suite, test_name) \
    TEST(test_suite, test_name##_Concurrency)

#define TURBOSNAIL_CONCURRENCY_TEST_F(test_fixture, test_name) \
    TEST_F(test_fixture, test_name##_Concurrency)

// Scoped test utilities
#define TURBOSNAIL_SCOPED_TIMER(name) \
    turbo_snail::testing::ScopedPerformanceTimer timer_##__LINE__(name)

#define TURBOSNAIL_SCOPED_TEMP_DIR(prefix) \
    turbo_snail::testing::TemporaryDirectory temp_dir_##__LINE__(prefix)

// Test data generation macros
#define TURBOSNAIL_CREATE_TEST_CUBE_STL(path, size) \
    turbo_snail::testing::create_test_cube_stl(path, size)

#define TURBOSNAIL_CREATE_TEST_SPHERE_STL(path, radius) \
    turbo_snail::testing::create_test_sphere_stl(path, radius)

#define TURBOSNAIL_CREATE_TEST_COMPLEX_STL(path) \
    turbo_snail::testing::create_test_complex_stl(path)

// Test assertion helpers
#define TURBOSNAIL_ASSERT_VECTOR_EQ(v1, v2, tolerance) \
    do { \
        ASSERT_EQ(v1.size(), v2.size()) << "Vectors have different sizes"; \
        for (size_t i = 0; i < v1.size(); ++i) { \
            ASSERT_NEAR(v1[i], v2[i], tolerance) << "Vectors differ at index " << i; \
        } \
    } while(0)

#define TURBOSNAIL_EXPECT_VECTOR_EQ(v1, v2, tolerance) \
    do { \
        EXPECT_EQ(v1.size(), v2.size()) << "Vectors have different sizes"; \
        for (size_t i = 0; i < v1.size(); ++i) { \
            EXPECT_NEAR(v1[i], v2[i], tolerance) << "Vectors differ at index " << i; \
        } \
    } while(0)

// Logging in tests
#define TURBOSNAIL_TEST_LOG(message) \
    std::cout << "[TEST LOG] " << message << std::endl

#define TURBOSNAIL_TEST_INFO(message) \
    std::cout << "[TEST INFO] " << message << std::endl

#define TURBOSNAIL_TEST_WARN(message) \
    std::cout << "[TEST WARN] " << message << std::endl

#define TURBOSNAIL_TEST_ERROR(message) \
    std::cout << "[TEST ERROR] " << message << std::endl

// Common test constants
namespace turbo_snail {
namespace testing {
namespace constants {
    // File size limits
    const uint64_t SMALL_FILE_SIZE = 1024;        // 1KB
    const uint64_t MEDIUM_FILE_SIZE = 1024 * 1024; // 1MB
    const uint64_t LARGE_FILE_SIZE = 10 * 1024 * 1024; // 10MB

    // Performance limits (milliseconds)
    const double FAST_OPERATION = 1.0;
    const double NORMAL_OPERATION = 10.0;
    const double SLOW_OPERATION = 100.0;
    const double VERY_SLOW_OPERATION = 1000.0;

    // Memory limits (MB)
    const double SMALL_MEMORY_USAGE = 1.0;
    const double MEDIUM_MEMORY_USAGE = 10.0;
    const double LARGE_MEMORY_USAGE = 100.0;

    // Tolerance percentages
    const double STRICT_TOLERANCE = 1.0;   // 1%
    const double NORMAL_TOLERANCE = 5.0;   // 5%
    const double LOOSE_TOLERANCE = 10.0;   // 10%
    const double VERY_LOOSE_TOLERANCE = 20.0; // 20%

    // Model sizes
    const double SMALL_MODEL_SIZE = 10.0;    // 10mm
    const double MEDIUM_MODEL_SIZE = 50.0;   // 50mm
    const double LARGE_MODEL_SIZE = 100.0;   // 100mm

    // Triangle counts
    const size_t LOW_POLY_COUNT = 100;
    const size_t MEDIUM_POLY_COUNT = 1000;
    const size_t HIGH_POLY_COUNT = 10000;
    const size_t VERY_HIGH_POLY_COUNT = 100000;
}

// Test categories
namespace categories {
    const std::string UNIT = "unit";
    const std::string INTEGRATION = "integration";
    const std::string PERFORMANCE = "performance";
    const std::string STRESS = "stress";
    const std::string REGRESSION = "regression";
    const std::string SMOKE = "smoke";
}

// Test priorities
namespace priorities {
    const int CRITICAL = 0;
    const int HIGH = 1;
    const int MEDIUM = 2;
    const int LOW = 3;
}

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_TEST_MACROS_HPP