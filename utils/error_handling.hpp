/**
 * @file error_handling.hpp
 * @brief Production-Grade Error Handling System
 * 
 * Comprehensive error handling infrastructure for TurboSnail with:
 * - Structured error types and codes
 * - User-friendly error reporting
 * - Recovery mechanisms and fallback strategies
 * - Crash reporting and diagnostics
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <exception>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace utils {

/**
 * @brief Error categories for different subsystems
 */
enum class ErrorCategory {
    FILE_IO = 0,           // File loading, saving, access errors
    GRAPHICS_GPU,          // GPU, rendering, graphics errors
    SLICING_ENGINE,        // Mesh processing, slicing algorithm errors  
    PRINTER_COMMUNICATION, // Printer connection, command errors
    MEMORY_SYSTEM,         // Memory allocation, out-of-memory errors
    CONFIGURATION,         // Settings, profile, configuration errors
    USER_INPUT,            // Invalid user input, parameter errors
    SYSTEM_RESOURCE,       // System-level resource errors
    NETWORK,               // Network communication errors
    UNKNOWN                // Unclassified errors
};

/**
 * @brief Error severity levels for prioritization
 */
enum class ErrorSeverity {
    INFO = 0,          // Informational, no action needed
    WARNING,           // Warning, operation can continue
    ERROR_RECOVERABLE, // Error, but recovery possible
    ERROR_FATAL,       // Fatal error, operation must stop
    CRASH              // System crash, application termination
};

/**
 * @brief Structured error information
 */
struct ErrorInfo {
    ErrorCategory category;
    ErrorSeverity severity;
    int error_code;                    // Numeric error code for programmatic handling
    std::string error_message;         // Technical error message
    std::string user_message;          // User-friendly explanation
    std::string suggested_action;      // What user should do to fix it
    std::string context;               // Where/when error occurred
    std::string stack_trace;           // Stack trace if available
    std::chrono::system_clock::time_point timestamp;
    
    // Additional metadata
    std::map<std::string, std::string> metadata;
    
    ErrorInfo() : timestamp(std::chrono::system_clock::now()) {}
};

/**
 * @brief Recovery action callback type
 */
using RecoveryAction = std::function<bool()>;

/**
 * @brief Recovery strategy with multiple fallback options
 */
struct RecoveryStrategy {
    std::string description;
    std::vector<std::pair<std::string, RecoveryAction>> actions;
    bool auto_execute = false;  // Execute automatically without user confirmation
};

/**
 * @brief Exception class for TurboSnail errors
 */
class TurboSnailException : public std::exception {
public:
    explicit TurboSnailException(const ErrorInfo& error_info) 
        : error_info_(error_info) {}
    
    const char* what() const noexcept override {
        return error_info_.error_message.c_str();
    }
    
    const ErrorInfo& get_error_info() const { return error_info_; }
    
private:
    ErrorInfo error_info_;
};

/**
 * @brief Main Error Handler with comprehensive reporting and recovery
 */
class ErrorHandler {
public:
    /**
     * @brief Get singleton instance
     */
    static ErrorHandler& instance();
    
    /**
     * @brief Report error with automatic categorization and user notification
     * @param error_info Structured error information
     * @param recovery Optional recovery strategy
     * @return True if error was handled/recovered successfully
     */
    bool report_error(const ErrorInfo& error_info, 
                     const RecoveryStrategy& recovery = RecoveryStrategy{});
    
    /**
     * @brief Quick error reporting with automatic fields
     * @param category Error category
     * @param severity Error severity
     * @param user_message User-friendly message
     * @param technical_message Technical details
     * @param context Where error occurred
     * @return True if handled successfully
     */
    bool report_error(ErrorCategory category, ErrorSeverity severity,
                     const std::string& user_message,
                     const std::string& technical_message = "",
                     const std::string& context = "");
    
    /**
     * @brief Handle exceptions with automatic error info extraction
     * @param e Exception to handle
     * @param context Additional context information
     * @return True if recovered successfully
     */
    bool handle_exception(const std::exception& e, const std::string& context = "");
    
    /**
     * @brief Set error dialog callback for GUI integration
     * @param callback Function to show error dialogs to user
     */
    void set_error_dialog_callback(std::function<void(const ErrorInfo&, const RecoveryStrategy&)> callback);
    
    /**
     * @brief Set crash handler callback
     * @param callback Function called on fatal errors before termination
     */
    void set_crash_handler(std::function<void(const ErrorInfo&)> callback);
    
    /**
     * @brief Enable/disable automatic crash reporting
     * @param enable Enable crash reporting to file
     * @param crash_log_path Path to crash log file
     */
    void enable_crash_reporting(bool enable, const std::string& crash_log_path = "turbo_snail_crashes.log");
    
    /**
     * @brief Get error statistics for diagnostics
     * @return Map of error categories to count
     */
    std::map<ErrorCategory, int> get_error_statistics() const;
    
    /**
     * @brief Get recent errors for troubleshooting
     * @param max_count Maximum number of recent errors
     * @return Vector of recent error info
     */
    std::vector<ErrorInfo> get_recent_errors(int max_count = 10) const;
    
    /**
     * @brief Clear error history
     */
    void clear_error_history();
    
private:
    ErrorHandler() = default;
    ~ErrorHandler() = default;
    ErrorHandler(const ErrorHandler&) = delete;
    ErrorHandler& operator=(const ErrorHandler&) = delete;
    
    // Error reporting callbacks
    std::function<void(const ErrorInfo&, const RecoveryStrategy&)> error_dialog_callback_;
    std::function<void(const ErrorInfo&)> crash_handler_callback_;
    
    // Error tracking
    std::vector<ErrorInfo> error_history_;
    std::map<ErrorCategory, int> error_counts_;
    
    // Crash reporting
    bool crash_reporting_enabled_ = false;
    std::string crash_log_path_;
    
    // Internal helpers
    void log_error(const ErrorInfo& error_info);
    void write_crash_report(const ErrorInfo& error_info);
    std::string generate_stack_trace();
    ErrorInfo create_error_from_exception(const std::exception& e, const std::string& context);
};

/**
 * @brief Predefined error builders for common error types
 */
namespace error_builders {

/**
 * @brief File loading error
 */
ErrorInfo file_loading_error(const std::string& filename, const std::string& technical_reason);

/**
 * @brief GPU initialization error
 */
ErrorInfo gpu_initialization_error(const std::string& gpu_info, const std::string& technical_reason);

/**
 * @brief Slicing algorithm error  
 */
ErrorInfo slicing_error(const std::string& model_info, const std::string& technical_reason);

/**
 * @brief Printer communication error
 */
ErrorInfo printer_communication_error(const std::string& printer_info, const std::string& technical_reason);

/**
 * @brief Memory allocation error
 */
ErrorInfo memory_error(size_t requested_size, const std::string& context);

/**
 * @brief Configuration error
 */
ErrorInfo config_error(const std::string& config_item, const std::string& issue);

/**
 * @brief User input validation error
 */
ErrorInfo user_input_error(const std::string& input_field, const std::string& validation_issue);

} // namespace error_builders

/**
 * @brief Recovery strategies for common error scenarios
 */
namespace recovery_strategies {

/**
 * @brief File loading fallback strategy
 */
RecoveryStrategy file_loading_fallback(const std::string& original_file);

/**
 * @brief GPU fallback to CPU strategy
 */
RecoveryStrategy gpu_fallback_to_cpu();

/**
 * @brief Memory cleanup and retry strategy
 */
RecoveryStrategy memory_cleanup_retry(std::function<bool()> retry_operation);

/**
 * @brief Printer reconnection strategy
 */
RecoveryStrategy printer_reconnection(const std::string& printer_ip);

/**
 * @brief Configuration reset strategy
 */
RecoveryStrategy config_reset_to_defaults();

} // namespace recovery_strategies

/**
 * @brief Helper functions for error handling
 */
std::string category_to_string(ErrorCategory category);
std::string severity_to_string(ErrorSeverity severity);

/**
 * @brief Utility macros for error handling
 */
#define TURBO_HANDLE_ERROR(category, severity, user_msg, tech_msg) \
    turbo_snail::utils::ErrorHandler::instance().report_error(category, severity, user_msg, tech_msg, __FUNCTION__)

#define TURBO_HANDLE_EXCEPTION(e) \
    turbo_snail::utils::ErrorHandler::instance().handle_exception(e, __FUNCTION__)

#define TURBO_TRY_CATCH_REPORT(code, category, user_msg) \
    try { \
        code \
    } catch (const std::exception& e) { \
        turbo_snail::utils::ErrorHandler::instance().report_error(category, \
            turbo_snail::utils::ErrorSeverity::ERROR_RECOVERABLE, user_msg, e.what(), __FUNCTION__); \
    }

} // namespace utils
} // namespace turbo_snail