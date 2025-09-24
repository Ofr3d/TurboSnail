#pragma once

#include <string>
#include <iostream>
#include <fstream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace utils {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERR = 3  // Renamed from ERROR to avoid Windows macro conflict
};

class Logger {
public:
    static Logger& instance() {
        static Logger instance;
        return instance;
    }
    
    void set_level(LogLevel level) {
        current_level_ = level;
    }
    
    void set_output_file(const std::string& filename) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (file_stream_.is_open()) {
            file_stream_.close();
        }
        file_stream_.open(filename, std::ios::app);
        use_file_ = file_stream_.is_open();
    }
    
    void debug(const std::string& message) {
        log(LogLevel::DEBUG, message);
    }
    
    void info(const std::string& message) {
        log(LogLevel::INFO, message);
    }
    
    void warn(const std::string& message) {
        log(LogLevel::WARN, message);
    }
    
    void error(const std::string& message) {
        log(LogLevel::ERR, message);
    }
    
private:
    Logger() = default;
    ~Logger() {
        if (file_stream_.is_open()) {
            file_stream_.close();
        }
    }
    
    // Disable copy constructor and assignment
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    void log(LogLevel level, const std::string& message) {
        if (level < current_level_) {
            return;
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream timestamp;
        timestamp << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        timestamp << "." << std::setfill('0') << std::setw(3) << ms.count();
        
        std::string level_str = level_to_string(level);
        std::string log_line = "[" + timestamp.str() + "] [" + level_str + "] " + message;
        
        // Output to console
        if (level >= LogLevel::ERR) {
            std::cerr << log_line << std::endl;
        } else {
            std::cout << log_line << std::endl;
        }
        
        // Output to file if configured
        if (use_file_ && file_stream_.is_open()) {
            file_stream_ << log_line << std::endl;
            file_stream_.flush();
        }
    }
    
    std::string level_to_string(LogLevel level) const {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO:  return "INFO ";
            case LogLevel::WARN:  return "WARN ";
            case LogLevel::ERR: return "ERROR";
            default: return "UNKNOWN";
        }
    }
    
    LogLevel current_level_ = LogLevel::INFO;
    bool use_file_ = false;
    std::ofstream file_stream_;
    std::mutex mutex_;
};

} // namespace utils
} // namespace turbo_snail

// Convenience macros for logging
#define log_debug(msg) turbo_snail::utils::Logger::instance().debug(msg)
#define log_info(msg) turbo_snail::utils::Logger::instance().info(msg)
#define log_warn(msg) turbo_snail::utils::Logger::instance().warn(msg)
#define log_error(msg) turbo_snail::utils::Logger::instance().error(msg)