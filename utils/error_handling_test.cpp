/**
 * @file error_handling_test.cpp
 * @brief Test suite for error handling system
 * 
 * Tests various error scenarios to ensure the error handling system works correctly:
 * - File loading errors
 * - GPU errors 
 * - Slicing errors
 * - Memory errors
 * - Recovery mechanisms
 */

#include "error_handling.hpp"
#include "logging.hpp"
#include <iostream>
#include <cassert>

using namespace turbo_snail::utils;

// Mock recovery functions for testing
bool mock_file_recovery() {
    std::cout << "Mock file recovery executed" << std::endl;
    return true;
}

bool mock_gpu_fallback() {
    std::cout << "Mock GPU fallback executed" << std::endl;  
    return true;
}

bool mock_failed_recovery() {
    std::cout << "Mock failed recovery attempted" << std::endl;
    return false;
}

/**
 * @brief Test basic error reporting
 */
void test_basic_error_reporting() {
    std::cout << "\n=== Testing Basic Error Reporting ===" << std::endl;
    
    auto& handler = ErrorHandler::instance();
    
    // Test simple error reporting
    bool result = handler.report_error(
        ErrorCategory::FILE_IO,
        ErrorSeverity::WARNING,
        "Test warning message",
        "Technical details about the warning",
        "test_function"
    );
    
    assert(result == true); // Warnings should be handled successfully
    
    // Test error reporting
    result = handler.report_error(
        ErrorCategory::MEMORY_SYSTEM,
        ErrorSeverity::ERROR_RECOVERABLE,
        "Test error message", 
        "Technical error details",
        "test_function"
    );
    
    assert(result == true); // Should handle recoverable errors
    
    std::cout << "✅ Basic error reporting tests passed" << std::endl;
}

/**
 * @brief Test error builders
 */
void test_error_builders() {
    std::cout << "\n=== Testing Error Builders ===" << std::endl;
    
    // Test file loading error builder
    auto file_error = error_builders::file_loading_error("test.stl", "File not found");
    assert(file_error.category == ErrorCategory::FILE_IO);
    assert(file_error.error_code == 1001);
    assert(!file_error.user_message.empty());
    assert(!file_error.suggested_action.empty());
    
    // Test GPU error builder
    auto gpu_error = error_builders::gpu_initialization_error("NVIDIA RTX 3080", "Driver outdated");
    assert(gpu_error.category == ErrorCategory::GRAPHICS_GPU);
    assert(gpu_error.error_code == 2001);
    
    // Test slicing error builder
    auto slice_error = error_builders::slicing_error("complex_model.stl", "Algorithm failed");
    assert(slice_error.category == ErrorCategory::SLICING_ENGINE);
    assert(slice_error.error_code == 3001);
    
    // Test memory error builder
    auto memory_error = error_builders::memory_error(1024 * 1024 * 1024, "mesh loading");
    assert(memory_error.category == ErrorCategory::MEMORY_SYSTEM);
    assert(memory_error.error_code == 5001);
    
    std::cout << "✅ Error builder tests passed" << std::endl;
}

/**
 * @brief Test recovery strategies
 */
void test_recovery_strategies() {
    std::cout << "\n=== Testing Recovery Strategies ===" << std::endl;
    
    // Test recovery strategy with successful action
    RecoveryStrategy strategy;
    strategy.description = "Test recovery strategy";
    strategy.auto_execute = true;
    strategy.actions.push_back({"Test recovery action", mock_file_recovery});
    
    auto error_info = error_builders::file_loading_error("test.stl", "Test error");
    
    auto& handler = ErrorHandler::instance();
    bool result = handler.report_error(error_info, strategy);
    
    assert(result == true); // Recovery should succeed
    
    // Test recovery strategy with failed action
    RecoveryStrategy failed_strategy;
    failed_strategy.description = "Test failed recovery";
    failed_strategy.auto_execute = true;
    failed_strategy.actions.push_back({"Failed recovery", mock_failed_recovery});
    
    result = handler.report_error(error_info, failed_strategy);
    // Result depends on error severity, but should not crash
    
    std::cout << "✅ Recovery strategy tests passed" << std::endl;
}

/**
 * @brief Test exception handling
 */
void test_exception_handling() {
    std::cout << "\n=== Testing Exception Handling ===" << std::endl;
    
    auto& handler = ErrorHandler::instance();
    
    try {
        throw std::runtime_error("Test exception message");
    } catch (const std::exception& e) {
        bool result = handler.handle_exception(e, "test_exception_handling");
        assert(result == true); // Should handle standard exceptions
    }
    
    // Test TurboSnailException
    try {
        auto error_info = error_builders::file_loading_error("test.stl", "Test exception");
        throw TurboSnailException(error_info);
    } catch (const std::exception& e) {
        bool result = handler.handle_exception(e, "test_turbosnail_exception");
        assert(result == true); // Should handle TurboSnailException
    }
    
    std::cout << "✅ Exception handling tests passed" << std::endl;
}

/**
 * @brief Test error statistics and history
 */
void test_error_statistics() {
    std::cout << "\n=== Testing Error Statistics ===" << std::endl;
    
    auto& handler = ErrorHandler::instance();
    
    // Clear history first
    handler.clear_error_history();
    
    // Generate some test errors
    handler.report_error(ErrorCategory::FILE_IO, ErrorSeverity::WARNING, "Test 1", "Details 1");
    handler.report_error(ErrorCategory::FILE_IO, ErrorSeverity::ERROR_RECOVERABLE, "Test 2", "Details 2");
    handler.report_error(ErrorCategory::GRAPHICS_GPU, ErrorSeverity::WARNING, "Test 3", "Details 3");
    
    // Check statistics
    auto stats = handler.get_error_statistics();
    assert(stats[ErrorCategory::FILE_IO] == 2);
    assert(stats[ErrorCategory::GRAPHICS_GPU] == 1);
    
    // Check recent errors
    auto recent = handler.get_recent_errors(5);
    assert(recent.size() == 3);
    assert(recent[0].user_message == "Test 1");
    assert(recent[2].user_message == "Test 3");
    
    std::cout << "✅ Error statistics tests passed" << std::endl;
}

/**
 * @brief Test crash reporting (without actual crash)
 */
void test_crash_reporting() {
    std::cout << "\n=== Testing Crash Reporting ===" << std::endl;
    
    auto& handler = ErrorHandler::instance();
    
    // Enable crash reporting to test file
    handler.enable_crash_reporting(true, "test_crash_log.txt");
    
    // Simulate a crash-level error (this won't actually crash, just log)
    auto crash_error = error_builders::file_loading_error("critical_file.stl", "System failure");
    crash_error.severity = ErrorSeverity::CRASH;
    
    // This should write to crash log but not terminate
    handler.report_error(crash_error);
    
    std::cout << "✅ Crash reporting test completed (check test_crash_log.txt)" << std::endl;
}

/**
 * @brief Main test runner
 */
int main() {
    std::cout << "🧪 TurboSnail Error Handling Test Suite" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // Initialize logging
    auto& logger = Logger::instance();
    logger.set_level(LogLevel::DEBUG);
    logger.info("Starting error handling tests");
    
    try {
        test_basic_error_reporting();
        test_error_builders();
        test_recovery_strategies();
        test_exception_handling();
        test_error_statistics();
        test_crash_reporting();
        
        std::cout << "\n🎉 All error handling tests passed!" << std::endl;
        std::cout << "Error handling system is working correctly." << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Test failed with unknown exception" << std::endl;
        return 1;
    }
}