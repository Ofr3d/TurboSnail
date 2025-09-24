/**
 * @file test_runner.cpp
 * @brief Test Runner for Core Slicing Algorithms
 *
 * Main test runner that executes all unit tests for the slicing algorithms.
 */

#include "core_slicing_tests.hpp"
#include <gtest/gtest.h>
#include <iostream>
#include <string>

// Memory monitoring for tests
namespace {
    size_t get_current_memory_usage() {
        // Simplified memory usage estimation
        // In a real implementation, this would use platform-specific APIs
        return 0;
    }
}

int main(int argc, char** argv) {
    std::cout << "================================================" << std::endl;
    std::cout << "  TurboSnail Core Slicing Algorithms Test Suite" << std::endl;
    std::cout << "================================================" << std::endl;
    std::cout << std::endl;

    std::cout << "Running tests with Google Test framework..." << std::endl;
    std::cout << std::endl;

    // Initialize Google Test
    ::testing::InitGoogleTest(&argc, argv);

    // Add custom test environment if needed
    // ::testing::AddGlobalTestEnvironment(new TestEnvironment);

    // Run all tests
    int result = RUN_ALL_TESTS();

    std::cout << std::endl;
    std::cout << "================================================" << std::endl;

    if (result == 0) {
        std::cout << "  ✅ ALL TESTS PASSED!" << std::endl;
        std::cout << "  Core slicing algorithms are working correctly." << std::endl;
    } else {
        std::cout << "  ❌ SOME TESTS FAILED!" << std::endl;
        std::cout << "  Please review the test output above." << std::endl;
    }

    std::cout << "================================================" << std::endl;

    return result;
}