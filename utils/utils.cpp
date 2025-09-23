/**
 * @file utils.cpp
 * @brief Unified Utilities Implementation
 */

#include "utils.hpp"
#include <iomanip>
#include <sstream>
#include <cassert>
#include <cmath>
#include <windows.h>

namespace turbo_snail {
namespace utils {

// Logger implementation
Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::set_level(Level level) {
    m_current_level = level;
}

void Logger::debug(const std::string& message) {
    log(Level::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(Level::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(Level::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(Level::ERROR, message);
}

void Logger::log(Level level, const std::string& message) {
    if (level < m_current_level) return;

    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    std::ostringstream oss;
    oss << "[" << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << "] "
        << "[" << level_to_string(level) << "] " << message;

    std::cout << oss.str() << std::endl;

    // Also log to file if needed in the future
    // std::ofstream log_file("turbo_snail.log", std::ios::app);
    // if (log_file.is_open()) {
    //     log_file << oss.str() << std::endl;
    // }
}

std::string Logger::level_to_string(Level level) {
    switch (level) {
        case Level::DEBUG: return "DEBUG";
        case Level::INFO: return "INFO";
        case Level::WARNING: return "WARNING";
        case Level::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

// PerformanceTimer implementation
PerformanceTimer::PerformanceTimer() {
    start();
}

void PerformanceTimer::start() {
    m_start_time = std::chrono::high_resolution_clock::now();
    m_running = true;
}

double PerformanceTimer::elapsed_ms() const {
    if (!m_running) return 0.0;
    auto end_time = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end_time - m_start_time).count();
}

double PerformanceTimer::elapsed_seconds() const {
    return elapsed_ms() / 1000.0;
}

void PerformanceTimer::reset() {
    start();
}

// ErrorHandling implementation
void ErrorHandling::log_error(const std::string& context, const std::string& error) {
    Logger::instance().error("[" + context + "] " + error);
}

void ErrorHandling::log_warning(const std::string& context, const std::string& warning) {
    Logger::instance().warning("[" + context + "] " + warning);
}

bool ErrorHandling::check_file_exists(const std::string& filename) {
    std::ifstream file(filename);
    bool exists = file.good();
    if (!exists) {
        log_error("FileCheck", "File does not exist: " + filename);
    }
    return exists;
}

bool ErrorHandling::check_directory_exists(const std::string& directory) {
    DWORD attributes = GetFileAttributesA(directory.c_str());
    bool exists = (attributes != INVALID_FILE_ATTRIBUTES &&
                   (attributes & FILE_ATTRIBUTE_DIRECTORY));
    if (!exists) {
        log_error("DirectoryCheck", "Directory does not exist: " + directory);
    }
    return exists;
}

std::string ErrorHandling::get_last_error_message() {
    DWORD error_code = GetLastError();
    if (error_code == 0) return "No error";

    LPSTR message_buffer = nullptr;
    size_t size = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error_code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPSTR)&message_buffer,
        0,
        nullptr
    );

    std::string message(message_buffer, size);
    LocalFree(message_buffer);
    return message;
}

// MathUtils implementation
float MathUtils::deg_to_rad(float degrees) {
    return degrees * 3.14159265358979323846f / 180.0f;
}

float MathUtils::rad_to_deg(float radians) {
    return radians * 180.0f / 3.14159265358979323846f;
}

bool MathUtils::is_approximately_equal(float a, float b, float epsilon) {
    return std::abs(a - b) < epsilon;
}

float MathUtils::smooth_step(float edge0, float edge1, float x) {
    // Scale, bias and saturate x to 0..1 range
    x = clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    // Evaluate polynomial
    return x * x * (3.0f - 2.0f * x);
}

} // namespace utils
} // namespace turbo_snail