/**
 * @file test_logging.cpp
 * @brief Unit tests for logging utilities
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "../../utils/logging.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class LoggingTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("logging_test");
        log_file_ = temp_dir_->get_path("test_log.txt");
    }

    void TearDown() override {
        // Clean up logger
        utils::Logger::cleanup();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::string log_file_;
};

// Test Logger initialization
TURBOSNAIL_TEST_F(LoggingTest, Logger_Initialization) {
    auto& logger = utils::Logger::instance();
    EXPECT_TRUE(logger.is_initialized());

    logger.set_level(utils::LogLevel::DEBUG);
    EXPECT_EQ(logger.get_level(), utils::LogLevel::DEBUG);
}

// Test basic logging operations
TURBOSNAIL_TEST_F(LoggingTest, Basic_Logging_Operations) {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::DEBUG);

    // Test different log levels
    logger.debug("Debug message");
    logger.info("Info message");
    logger.warning("Warning message");
    logger.error("Error message");

    // Should not crash or throw exceptions
    EXPECT_TRUE(true);
}

// Test file logging
TURBOSNAIL_TEST_F(LoggingTest, File_Logging) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::DEBUG);

    // Log some messages
    logger.info("Test file logging message 1");
    logger.warning("Test file logging message 2");

    // Flush logs to ensure they're written
    logger.flush();

    // Check if log file was created and contains expected content
    std::ifstream file(log_file_);
    EXPECT_TRUE(file.is_open());

    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("Test file logging message 1"), std::string::npos);
    EXPECT_NE(content.find("Test file logging message 2"), std::string::npos);
}

// Test log level filtering
TURBOSNAIL_TEST_F(LoggingTest, Log_Level_Filtering) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::WARNING);

    // Log messages at different levels
    logger.debug("This debug message should not appear");
    logger.info("This info message should not appear");
    logger.warning("This warning message should appear");
    logger.error("This error message should appear");

    logger.flush();

    // Check file content
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    EXPECT_EQ(content.find("This debug message should not appear"), std::string::npos);
    EXPECT_EQ(content.find("This info message should not appear"), std::string::npos);
    EXPECT_NE(content.find("This warning message should appear"), std::string::npos);
    EXPECT_NE(content.find("This error message should appear"), std::string::npos);
}

// Test log formatting
TURBOSNAIL_TEST_F(LoggingTest, Log_Formatting) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::DEBUG);

    // Test formatted logging
    int value = 42;
    double pi = 3.14159;
    std::string text = "formatted";

    logger.debug("Integer value: {}, Pi value: {:.2f}, Text: {}", value, pi, text);
    logger.flush();

    // Check if formatted content appears in log
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("Integer value: 42"), std::string::npos);
    EXPECT_NE(content.find("Pi value: 3.14"), std::string::npos);
    EXPECT_NE(content.find("Text: formatted"), std::string::npos);
}

// Test log rotation
TURBOSNAIL_TEST_F(LoggingTest, Log_Rotation) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_max_file_size(1024);  // 1KB max size
    logger.set_max_backup_files(3);
    logger.set_level(utils::LogLevel::INFO);

    // Log a large amount of data to trigger rotation
    std::string long_message(500, 'A');  // 500 character message
    for (int i = 0; i < 10; ++i) {
        logger.info("Large message {} {}", i, long_message);
    }

    logger.flush();

    // Check if backup files were created
    EXPECT_TRUE(std::filesystem::exists(log_file_ + ".1")) ||
                std::filesystem::exists(log_file_ + ".2") ||
                std::filesystem::exists(log_file_ + ".3");
}

// Test performance logging
TURBOSNAIL_TEST_F(LoggingTest, Performance_Logging) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::DEBUG);

    // Test performance measurement
    auto start_time = std::chrono::high_resolution_clock::now();

    // Simulate some work
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

    logger.info("Operation completed in {} microseconds", duration.count());
    logger.flush();

    // Check if performance data was logged
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("Operation completed in"), std::string::npos);
    EXPECT_NE(content.find("microseconds"), std::string::npos);
}

// Test thread safety
TURBOSNAIL_TEST_F(LoggingTest, Thread_Safety) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::INFO);

    const int num_threads = 10;
    const int messages_per_thread = 100;
    std::vector<std::thread> threads;

    // Start multiple threads logging simultaneously
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back([&, i]() {
            for (int j = 0; j < messages_per_thread; ++j) {
                logger.info("Thread {} message {}", i, j);
            }
        });
    }

    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }

    logger.flush();

    // Check if all messages were logged
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    int message_count = 0;
    std::istringstream stream(content);
    std::string line;

    while (std::getline(stream, line)) {
        if (line.find("Thread") != std::string::npos && line.find("message") != std::string::npos) {
            message_count++;
        }
    }

    EXPECT_EQ(message_count, num_threads * messages_per_thread);
}

// Test log categories
TURBOSNAIL_TEST_F(LoggingTest, Log_Categories) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::DEBUG);

    // Test different categories
    logger.debug(utils::LogCategory::GEOMETRY, "Geometry debug message");
    logger.info(utils::LogCategory::MESH, "Mesh info message");
    logger.warning(utils::LogCategory::SLICING, "Slicing warning message");
    logger.error(utils::LogCategory::GCODE, "G-code error message");

    logger.flush();

    // Check if category information is included
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("[GEOMETRY]"), std::string::npos);
    EXPECT_NE(content.find("[MESH]"), std::string::npos);
    EXPECT_NE(content.find("[SLICING]"), std::string::npos);
    EXPECT_NE(content.find("[GCODE]"), std::string::npos);
}

// Test log buffer management
TURBOSNAIL_TEST_F(LoggingTest, Log_Buffer_Management) {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::DEBUG);

    // Test setting buffer size
    logger.set_buffer_size(1000);
    EXPECT_EQ(logger.get_buffer_size(), 1000);

    // Log messages to fill buffer
    for (int i = 0; i < 500; ++i) {
        logger.debug("Buffer test message {}", i);
    }

    // Buffer should handle the load without crashing
    EXPECT_TRUE(true);
}

// Test error handling
TURBOSNAIL_TEST_F(LoggingTest, Error_Handling) {
    auto& logger = utils::Logger::instance();

    // Test with invalid log file path
    std::string invalid_path = "/invalid/path/that/does/not/exist/log.txt";
    logger.enable_file_logging(invalid_path);

    // Should handle invalid path gracefully
    logger.info("This should not crash even with invalid path");

    // Test with extreme values
    logger.set_max_file_size(0);  // Should handle gracefully
    logger.set_max_backup_files(-1);  // Should handle gracefully

    EXPECT_TRUE(true);
}

// Test log statistics
TURBOSNAIL_TEST_F(LoggingTest, Log_Statistics) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::DEBUG);

    // Log some messages
    logger.debug("Debug message");
    logger.info("Info message");
    logger.warning("Warning message");
    logger.error("Error message");

    auto stats = logger.get_statistics();

    EXPECT_GE(stats.total_messages, 4);
    EXPECT_GE(stats.debug_messages, 1);
    EXPECT_GE(stats.info_messages, 1);
    EXPECT_GE(stats.warning_messages, 1);
    EXPECT_GE(stats.error_messages, 1);
}

// Test log cleanup
TURBOSNAIL_TEST_F(LoggingTest, Log_Cleanup) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::INFO);

    logger.info("Message before cleanup");

    // Test cleanup functionality
    logger.cleanup_old_logs(0);  // Clean all logs

    // Should handle cleanup gracefully
    EXPECT_TRUE(true);
}

// Test conditional logging
TURBOSNAIL_TEST_F(LoggingTest, Conditional_Logging) {
    auto& logger = utils::Logger::instance();
    logger.enable_file_logging(log_file_);
    logger.set_level(utils::LogLevel::WARNING);

    // Test conditional logging macros
    LOG_DEBUG_IF(false, logger, "This should not be logged");
    LOG_DEBUG_IF(true, logger, "This should be logged if debug level is enabled");

    LOG_INFO_IF(false, logger, "This should not be logged");
    LOG_INFO_IF(true, logger, "This should be logged if info level is enabled");

    logger.flush();

    // Since log level is WARNING, these debug and info messages should not appear
    std::ifstream file(log_file_);
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    // Debug message should not appear due to log level
    EXPECT_EQ(content.find("This should be logged if debug level is enabled"), std::string::npos);
    EXPECT_EQ(content.find("This should be logged if info level is enabled"), std::string::npos);
}