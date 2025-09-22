/**
 * @file test_main.cpp
 * @brief Main test runner for TurboSnail comprehensive test suite
 */

#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>

// Test environment setup
class TurboSnailTestEnvironment : public ::testing::Environment {
public:
    void SetUp() override {
        std::cout << "\n=== TURBOSNAIL TEST SUITE INITIALIZATION ===\n";
        std::cout << "Initializing test environment...\n";

        // Set up test directories
        setup_test_directories();

        // Initialize logging for tests
        setup_test_logging();

        std::cout << "Test environment initialized successfully\n";
        std::cout << "=============================================\n\n";
    }

    void TearDown() override {
        std::cout << "\n=== TURBOSNAIL TEST SUITE CLEANUP ===\n";
        std::cout << "Cleaning up test environment...\n";

        // Clean up test artifacts
        cleanup_test_artifacts();

        std::cout << "Test environment cleanup completed\n";
        std::cout << "=======================================\n\n";
    }

private:
    void setup_test_directories() {
        // Create necessary test directories
        const char* test_dirs[] = {
            "test_output",
            "test_output/unit_tests",
            "test_output/integration_tests",
            "test_output/performance_tests",
            "test_output/coverage"
        };

        for (const char* dir : test_dirs) {
            std::filesystem::create_directories(dir);
        }
    }

    void setup_test_logging() {
        // Configure logging for tests
        std::cout << "Test logging configured\n";
    }

    void cleanup_test_artifacts() {
        // Clean up temporary test files
        try {
            std::filesystem::remove_all("test_output");
        } catch (const std::exception& e) {
            std::cout << "Warning: Could not clean up test artifacts: " << e.what() << "\n";
        }
    }
};

// Custom test event listener for better output
class TurboSnailTestListener : public ::testing::EmptyTestEventListener {
public:
    void OnTestProgramStart(const ::testing::UnitTest& unit_test) override {
        start_time_ = std::chrono::high_resolution_clock::now();

        std::cout << "\n" << std::string(80, '=') << "\n";
        std::cout << "TURBOSNAIL COMPREHENSIVE TEST SUITE\n";
        std::cout << std::string(80, '=') << "\n";
        std::cout << "Total tests: " << unit_test.total_test_count() << "\n";

        int test_suites = 0;
        for (int i = 0; i < unit_test.total_test_suite_count(); ++i) {
            const auto* suite = unit_test.GetTestSuite(i);
            if (suite->total_test_count() > 0) {
                test_suites++;
            }
        }
        std::cout << "Test suites: " << test_suites << "\n";
        std::cout << std::string(80, '=') << "\n\n";
    }

    void OnTestSuiteStart(const ::testing::TestSuite& test_suite) override {
        std::cout << "\n" << std::string(60, '-') << "\n";
        std::cout << "RUNNING SUITE: " << test_suite.name() << "\n";
        std::cout << "Tests: " << test_suite.total_test_count() << "\n";
        std::cout << std::string(60, '-') << "\n";
        suite_start_time_ = std::chrono::high_resolution_clock::now();
    }

    void OnTestSuiteEnd(const ::testing::TestSuite& test_suite) override {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - suite_start_time_).count();

        std::cout << std::string(60, '-') << "\n";
        std::cout << "SUITE COMPLETED: " << test_suite.name() << " ("
                  << std::fixed << std::setprecision(3) << duration << "s)\n";

        if (test_suite.failed_test_count() > 0) {
            std::cout << "FAILED: " << test_suite.failed_test_count() << "/"
                      << test_suite.total_test_count() << "\n";
        } else {
            std::cout << "PASSED: " << test_suite.successful_test_count() << "/"
                      << test_suite.total_test_count() << "\n";
        }
        std::cout << std::string(60, '-') << "\n";
    }

    void OnTestStart(const ::testing::TestInfo& test_info) override {
        std::cout << "[ RUN      ] " << test_info.test_suite_name() << "."
                  << test_info.name() << "\n";
        test_start_time_ = std::chrono::high_resolution_clock::now();
    }

    void OnTestEnd(const ::testing::TestInfo& test_info) override {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double, std::milli>(end_time - test_start_time_).count();

        if (test_info.result()->Passed()) {
            std::cout << "[       OK ] " << test_info.test_suite_name() << "."
                      << test_info.name() << " (" << std::fixed << std::setprecision(1)
                      << duration << "ms)\n";
        } else {
            std::cout << "[  FAILED  ] " << test_info.test_suite_name() << "."
                      << test_info.name() << " (" << std::fixed << std::setprecision(1)
                      << duration << "ms)\n";
        }
    }

    void OnTestProgramEnd(const ::testing::UnitTest& unit_test) override {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_duration = std::chrono::duration<double>(end_time - start_time_).count();

        std::cout << "\n" << std::string(80, '=') << "\n";
        std::cout << "TURBOSNAIL TEST SUITE RESULTS\n";
        std::cout << std::string(80, '=') << "\n";
        std::cout << "Total time: " << std::fixed << std::setprecision(3) << total_duration << " seconds\n";
        std::cout << "Tests run: " << unit_test.total_test_count() << "\n";
        std::cout << "Tests passed: " << unit_test.successful_test_count() << "\n";
        std::cout << "Tests failed: " << unit_test.failed_test_count() << "\n";
        std::cout << "Tests skipped: " << unit_test.skipped_test_count() << "\n";

        if (unit_test.failed_test_count() > 0) {
            std::cout << "\nFAILED TESTS:\n";
            std::cout << std::string(80, '-') << "\n";
            for (int i = 0; i < unit_test.total_test_suite_count(); ++i) {
                const auto* suite = unit_test.GetTestSuite(i);
                for (int j = 0; j < suite->total_test_count(); ++j) {
                    const auto* test_info = suite->GetTestInfo(j);
                    if (test_info->result()->Failed()) {
                        std::cout << "  - " << suite->name() << "." << test_info->name() << "\n";
                    }
                }
            }
        }

        double success_rate = unit_test.successful_test_count() * 100.0 /
                            std::max(unit_test.total_test_count() - unit_test.skipped_test_count(), 1);
        std::cout << "\nSuccess rate: " << std::fixed << std::setprecision(1) << success_rate << "%\n";

        if (unit_test.failed_test_count() == 0) {
            std::cout << "\n🎉 ALL TESTS PASSED! 🎉\n";
        } else {
            std::cout << "\n❌ " << unit_test.failed_test_count() << " TESTS FAILED ❌\n";
        }

        std::cout << std::string(80, '=') << "\n";
    }

private:
    std::chrono::high_resolution_clock::time_point start_time_;
    std::chrono::high_resolution_clock::time_point suite_start_time_;
    std::chrono::high_resolution_clock::time_point test_start_time_;
};

int main(int argc, char** argv) {
    // Parse command line arguments
    bool enable_verbose = false;
    bool enable_coverage = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--verbose" || arg == "-v") {
            enable_verbose = true;
        } else if (arg == "--coverage") {
            enable_coverage = true;
        }
    }

    // Initialize Google Test
    ::testing::InitGoogleTest(&argc, argv);

    // Set up custom test environment
    ::testing::AddGlobalTestEnvironment(new TurboSnailTestEnvironment());

    // Add custom listener for better output
    ::testing::UnitTest::GetInstance()->listeners().Append(new TurboSnailTestListener());

    // Remove the default listener to avoid duplicate output
    auto& listeners = ::testing::UnitTest::GetInstance()->listeners();
    if (listeners.default_result_printer() != nullptr) {
        delete listeners.Release(listeners.default_result_printer());
    }

    // Set Google Test flags
    if (enable_verbose) {
        ::testing::GTEST_FLAG(print_time) = true;
        ::testing::GTEST_FLAG(color) = "yes";
    } else {
        ::testing::GTEST_FLAG(print_time) = false;
    }

    // Run all tests
    return RUN_ALL_TESTS();
}