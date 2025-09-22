/**
 * @file test_helpers.hpp
 * @brief Header file for test helpers and utilities
 */

#ifndef TURBOSNAIL_TEST_HELPERS_HPP
#define TURBOSNAIL_TEST_HELPERS_HPP

#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <memory>

namespace turbo_snail {
namespace testing {

// Test status enumeration
enum class TestStatus {
    PASSED,
    FAILED,
    SKIPPED,
    TIMEOUT,
    ERROR
};

// Test result structure
struct TestResult {
    std::string test_name;
    TestStatus status;
    double execution_time_ms;
    std::string error_message;
    std::string model_file;
    std::string output_file;
    bool file_loads_successfully;
    bool generates_valid_gcode;
    bool meets_performance_target;
    bool gpu_acceleration_used;
    int gcode_lines;
    std::chrono::seconds::rep timestamp;

    TestResult();

    static TestResult pass(const std::string& test_name, double execution_time_ms = 0);
    static TestResult fail(const std::string& test_name, const std::string& error_message, double execution_time_ms = 0);
    static TestResult skip(const std::string& test_name, const std::string& reason);
};

// Test timer for performance measurement
class TestTimer {
public:
    TestTimer();
    ~TestTimer();

    double elapsed_ms() const;

private:
    std::chrono::high_resolution_clock::time_point start_time_;
};

// Temporary directory management
class TemporaryDirectory {
public:
    explicit TemporaryDirectory(const std::string& prefix = "test");
    ~TemporaryDirectory();

    const std::string& path() const;
    std::string create_file(const std::string& filename, const std::string& content = "");
    std::string get_path(const std::string& filename) const;
    bool exists(const std::string& filename) const;

    // Non-copyable
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

private:
    std::string path_;
};

// Test file generation utilities
std::string create_simple_cube_stl(const std::string& filename, double size = 10.0);
std::string create_simple_obj(const std::string& filename, double size = 10.0);
std::string create_test_gcode(const std::string& filename, int num_lines = 1000);

// Random test data generation
double random_double(double min, double max);
int random_int(int min, int max);
std::vector<double> generate_random_vector(size_t size, double min, double max);
std::string generate_random_string(size_t length);

// Test validation utilities
bool files_exist(const std::vector<std::string>& filenames);
uint64_t get_file_size(const std::string& filename);
bool compare_files(const std::string& file1, const std::string& file2);
std::vector<std::string> read_file_lines(const std::string& filename);
int count_file_lines(const std::string& filename);
bool file_contains(const std::string& filename, const std::string& substring);
bool is_valid_gcode_file(const std::string& filename);

// Test environment utilities
void ensure_test_directory(const std::string& path);
void cleanup_test_files(const std::vector<std::string>& patterns);
std::string get_test_data_path(const std::string& filename);
bool test_data_exists(const std::string& filename);

// Performance measurement utilities
void measure_execution_time(const std::function<void()>& func, const std::string& name);
bool meets_performance_requirement(double actual_time, double max_time, const std::string& test_name);

// Test assertions and macros
#define ASSERT_FILE_EXISTS(filename) \
    ASSERT_TRUE(std::filesystem::exists(filename)) << "File does not exist: " << filename

#define ASSERT_FILE_NOT_EXISTS(filename) \
    ASSERT_FALSE(std::filesystem::exists(filename)) << "File exists: " << filename

#define ASSERT_FILE_SIZE_GT(filename, size) \
    ASSERT_GT(turbo_snail::testing::get_file_size(filename), size) \
        << "File size of " << filename << " is not greater than " << size

#define ASSERT_VALID_GCODE(filename) \
    ASSERT_TRUE(turbo_snail::testing::is_valid_gcode_file(filename)) \
        << "File is not valid G-code: " << filename

#define ASSERT_FILE_CONTAINS(filename, substring) \
    ASSERT_TRUE(turbo_snail::testing::file_contains(filename, substring)) \
        << "File " << filename << " does not contain substring: " << substring

#define EXPECT_WITHIN_THRESHOLD(actual, expected, threshold, message) \
    EXPECT_NEAR(actual, expected, threshold) << message

#define ASSERT_WITHIN_THRESHOLD(actual, expected, threshold, message) \
    ASSERT_NEAR(actual, expected, threshold) << message

// Performance testing macros
#define ASSERT_EXECUTION_TIME_LE(max_time_ms) \
    ASSERT_LE(timer.elapsed_ms(), max_time_ms) \
        << "Execution time " << timer.elapsed_ms() << "ms exceeds limit " << max_time_ms << "ms"

#define EXPECT_EXECUTION_TIME_LE(max_time_ms) \
    EXPECT_LE(timer.elapsed_ms(), max_time_ms) \
        << "Execution time " << timer.elapsed_ms() << "ms exceeds limit " << max_time_ms << "ms"

// Test suite macros
#define TURBOSNAIL_TEST(test_suite, test_name) \
    TEST(test_suite, test_name)

#define TURBOSNAIL_TEST_F(test_fixture, test_name) \
    TEST_F(test_fixture, test_name)

#define TURBOSNAIL_TEST_P(test_suite, test_name) \
    TEST_P(test_suite, test_name)

// Performance test fixture
class PerformanceTest : public ::testing::Test {
protected:
    void SetUp() override {
        timer_ = std::make_unique<TestTimer>();
    }

    void TearDown() override {
        double execution_time = timer_->elapsed_ms();
        std::cout << "Performance test completed in " << execution_time << "ms\n";

        // Record performance metric if needed
        if (HasFailure()) {
            std::cout << "Performance test FAILED\n";
        } else {
            std::cout << "Performance test PASSED\n";
        }
    }

    std::unique_ptr<TestTimer> timer_;
};

// Scoped test timer
class ScopedTimer {
public:
    explicit ScopedTimer(const std::string& name) : name_(name) {
        start_time_ = std::chrono::high_resolution_clock::now();
    }

    ~ScopedTimer() {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double, std::milli>(end_time - start_time_).count();
        std::cout << name_ << " took " << std::fixed << std::setprecision(2) << duration << "ms\n";
    }

private:
    std::string name_;
    std::chrono::high_resolution_clock::time_point start_time_;
};

#define SCOPED_TIMER(name) \
    turbo_snail::testing::ScopedTimer timer_##__LINE__(name)

// File-based test fixture
class FileBasedTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("file_test");
    }

    void TearDown() override {
        temp_dir_.reset();
    }

    std::string create_test_file(const std::string& filename, const std::string& content = "") {
        return temp_dir_->create_file(filename, content);
    }

    std::string get_test_file_path(const std::string& filename) const {
        return temp_dir_->get_path(filename);
    }

    bool test_file_exists(const std::string& filename) const {
        return temp_dir_->exists(filename);
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
};

// Parameterized test utilities
template<typename T>
class ParameterizedTest : public ::testing::TestWithParam<T> {
protected:
    T GetParam() const {
        return ::testing::TestWithParam<T>::GetParam();
    }
};

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_TEST_HELPERS_HPP