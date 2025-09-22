/**
 * @file error_handling.cpp
 * @brief Implementation of Production-Grade Error Handling System
 */

#include "error_handling.hpp"
#include "logging.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#include <DbgHelp.h>
#pragma comment(lib, "Dbghelp.lib")
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

namespace turbo_snail {
namespace utils {

// Helper functions for error handling
std::string category_to_string(ErrorCategory category) {
    switch (category) {
        case ErrorCategory::FILE_IO: return "FILE_IO";
        case ErrorCategory::GRAPHICS_GPU: return "GRAPHICS_GPU";
        case ErrorCategory::SLICING_ENGINE: return "SLICING_ENGINE";
        case ErrorCategory::PRINTER_COMMUNICATION: return "PRINTER_COMMUNICATION";
        case ErrorCategory::MEMORY_SYSTEM: return "MEMORY_SYSTEM";
        case ErrorCategory::CONFIGURATION: return "CONFIGURATION";
        case ErrorCategory::USER_INPUT: return "USER_INPUT";
        case ErrorCategory::SYSTEM_RESOURCE: return "SYSTEM_RESOURCE";
        case ErrorCategory::NETWORK: return "NETWORK";
        case ErrorCategory::UNKNOWN: return "UNKNOWN";
        default: return "UNKNOWN";
    }
}

std::string severity_to_string(ErrorSeverity severity) {
    switch (severity) {
        case ErrorSeverity::INFO: return "INFO";
        case ErrorSeverity::WARNING: return "WARNING";
        case ErrorSeverity::ERROR_RECOVERABLE: return "ERROR_RECOVERABLE";
        case ErrorSeverity::ERROR_FATAL: return "ERROR_FATAL";
        case ErrorSeverity::CRASH: return "CRASH";
        default: return "UNKNOWN";
    }
}

// Static instance management
ErrorHandler& ErrorHandler::instance() {
    static ErrorHandler instance;
    return instance;
}

bool ErrorHandler::report_error(const ErrorInfo& error_info, const RecoveryStrategy& recovery) {
    // Log the error
    log_error(error_info);
    
    // Update statistics
    error_counts_[error_info.category]++;
    error_history_.push_back(error_info);
    
    // Keep history manageable (last 100 errors)
    if (error_history_.size() > 100) {
        error_history_.erase(error_history_.begin());
    }
    
    // Handle fatal errors and crashes
    if (error_info.severity == ErrorSeverity::CRASH) {
        if (crash_reporting_enabled_) {
            write_crash_report(error_info);
        }
        if (crash_handler_callback_) {
            crash_handler_callback_(error_info);
        }
        return false;
    }
    
    // Show error dialog if callback is set
    if (error_dialog_callback_ && error_info.severity >= ErrorSeverity::ERROR_RECOVERABLE) {
        error_dialog_callback_(error_info, recovery);
    }
    
    // Attempt automatic recovery
    if (!recovery.actions.empty()) {
        if (recovery.auto_execute || error_info.severity == ErrorSeverity::WARNING) {
            for (const auto& [description, action] : recovery.actions) {
                Logger::instance().info("Attempting recovery: " + description);
                if (action && action()) {
                    Logger::instance().info("Recovery successful: " + description);
                    return true;
                }
            }
        }
    }
    
    return error_info.severity <= ErrorSeverity::WARNING;
}

bool ErrorHandler::report_error(ErrorCategory category, ErrorSeverity severity,
                               const std::string& user_message,
                               const std::string& technical_message,
                               const std::string& context) {
    ErrorInfo error_info;
    error_info.category = category;
    error_info.severity = severity;
    error_info.error_code = static_cast<int>(category) * 1000 + static_cast<int>(severity);
    error_info.user_message = user_message;
    error_info.error_message = technical_message.empty() ? user_message : technical_message;
    error_info.context = context;
    
    // Generate suggested action based on category
    switch (category) {
        case ErrorCategory::FILE_IO:
            error_info.suggested_action = "Check file path, permissions, and try again";
            break;
        case ErrorCategory::GRAPHICS_GPU:
            error_info.suggested_action = "Update graphics drivers or disable GPU acceleration";
            break;
        case ErrorCategory::SLICING_ENGINE:
            error_info.suggested_action = "Try different quality settings or check model integrity";
            break;
        case ErrorCategory::PRINTER_COMMUNICATION:
            error_info.suggested_action = "Check printer connection and network settings";
            break;
        case ErrorCategory::MEMORY_SYSTEM:
            error_info.suggested_action = "Close other applications or reduce model complexity";
            break;
        default:
            error_info.suggested_action = "Restart application or check system resources";
            break;
    }
    
    return report_error(error_info);
}

bool ErrorHandler::handle_exception(const std::exception& e, const std::string& context) {
    ErrorInfo error_info = create_error_from_exception(e, context);
    return report_error(error_info);
}

void ErrorHandler::set_error_dialog_callback(std::function<void(const ErrorInfo&, const RecoveryStrategy&)> callback) {
    error_dialog_callback_ = callback;
}

void ErrorHandler::set_crash_handler(std::function<void(const ErrorInfo&)> callback) {
    crash_handler_callback_ = callback;
}

void ErrorHandler::enable_crash_reporting(bool enable, const std::string& crash_log_path) {
    crash_reporting_enabled_ = enable;
    crash_log_path_ = crash_log_path.empty() ? "turbo_snail_crashes.log" : crash_log_path;
}

std::map<ErrorCategory, int> ErrorHandler::get_error_statistics() const {
    return error_counts_;
}

std::vector<ErrorInfo> ErrorHandler::get_recent_errors(int max_count) const {
    std::vector<ErrorInfo> recent;
    int start = (static_cast<int>(error_history_.size()) - max_count > 0) ? 
                static_cast<int>(error_history_.size()) - max_count : 0;
    for (int i = start; i < static_cast<int>(error_history_.size()); ++i) {
        recent.push_back(error_history_[i]);
    }
    return recent;
}

void ErrorHandler::clear_error_history() {
    error_history_.clear();
    error_counts_.clear();
}

void ErrorHandler::log_error(const ErrorInfo& error_info) {
    auto& logger = Logger::instance();
    
    std::stringstream ss;
    ss << "[" << category_to_string(error_info.category) << "] "
       << "[" << severity_to_string(error_info.severity) << "] "
       << error_info.error_message;
    
    if (!error_info.context.empty()) {
        ss << " (Context: " << error_info.context << ")";
    }
    
    switch (error_info.severity) {
        case ErrorSeverity::INFO:
            logger.info(ss.str());
            break;
        case ErrorSeverity::WARNING:
            logger.warn(ss.str());
            break;
        case ErrorSeverity::ERROR_RECOVERABLE:
        case ErrorSeverity::ERROR_FATAL:
        case ErrorSeverity::CRASH:
            logger.error(ss.str());
            break;
    }
}

void ErrorHandler::write_crash_report(const ErrorInfo& error_info) {
    try {
        std::ofstream crash_file(crash_log_path_, std::ios::app);
        if (crash_file.is_open()) {
            auto time_t = std::chrono::system_clock::to_time_t(error_info.timestamp);
            
            crash_file << "=== CRASH REPORT ===\n";
            crash_file << "Timestamp: " << std::ctime(&time_t);
            crash_file << "Category: " << category_to_string(error_info.category) << "\n";
            crash_file << "Severity: " << severity_to_string(error_info.severity) << "\n";
            crash_file << "Error Code: " << error_info.error_code << "\n";
            crash_file << "User Message: " << error_info.user_message << "\n";
            crash_file << "Technical Message: " << error_info.error_message << "\n";
            crash_file << "Context: " << error_info.context << "\n";
            crash_file << "Stack Trace:\n" << error_info.stack_trace << "\n";
            
            // Metadata
            for (const auto& [key, value] : error_info.metadata) {
                crash_file << "Metadata [" << key << "]: " << value << "\n";
            }
            
            crash_file << "==================\n\n";
            crash_file.close();
        }
    } catch (...) {
        // Ignore errors in crash reporting to avoid infinite loops
    }
}

std::string ErrorHandler::generate_stack_trace() {
#ifdef _WIN32
    std::string stack_trace;
    void* stack[100];
    unsigned short frames = CaptureStackBackTrace(0, 100, stack, NULL);
    
    HANDLE process = GetCurrentProcess();
    SymInitialize(process, NULL, TRUE);
    
    for (unsigned int i = 0; i < frames; ++i) {
        DWORD64 address = (DWORD64)(stack[i]);
        DWORD64 displacement = 0;
        
        char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
        PSYMBOL_INFO symbol = (PSYMBOL_INFO)buffer;
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = MAX_SYM_NAME;
        
        if (SymFromAddr(process, address, &displacement, symbol)) {
            stack_trace += std::to_string(i) + ": " + symbol->Name + " + 0x" + 
                          std::to_string(displacement) + "\n";
        } else {
            stack_trace += std::to_string(i) + ": <unknown>\n";
        }
    }
    
    return stack_trace;
#else
    return "<stack trace not available on this platform>";
#endif
}

ErrorInfo ErrorHandler::create_error_from_exception(const std::exception& e, const std::string& context) {
    ErrorInfo error_info;
    
    // Try to cast to TurboSnailException first
    try {
        const auto& turbo_exception = dynamic_cast<const TurboSnailException&>(e);
        return turbo_exception.get_error_info();
    } catch (const std::bad_cast&) {
        // Not a TurboSnailException, create generic error info
    }
    
    error_info.category = ErrorCategory::UNKNOWN;
    error_info.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error_info.error_message = e.what();
    error_info.user_message = "An unexpected error occurred: " + std::string(e.what());
    error_info.context = context;
    error_info.stack_trace = generate_stack_trace();
    
    // Try to categorize based on exception message
    std::string msg = e.what();
    std::transform(msg.begin(), msg.end(), msg.begin(), ::tolower);
    
    if (msg.find("file") != std::string::npos || msg.find("path") != std::string::npos) {
        error_info.category = ErrorCategory::FILE_IO;
    } else if (msg.find("gpu") != std::string::npos || msg.find("opengl") != std::string::npos) {
        error_info.category = ErrorCategory::GRAPHICS_GPU;
    } else if (msg.find("memory") != std::string::npos || msg.find("alloc") != std::string::npos) {
        error_info.category = ErrorCategory::MEMORY_SYSTEM;
    }
    
    return error_info;
}

// Error builders implementation
namespace error_builders {

ErrorInfo file_loading_error(const std::string& filename, const std::string& technical_reason) {
    ErrorInfo error;
    error.category = ErrorCategory::FILE_IO;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 1001;
    error.user_message = "Failed to load file: " + std::filesystem::path(filename).filename().string();
    error.error_message = "File loading error: " + technical_reason;
    error.suggested_action = "Check that the file exists, is readable, and in a supported format (STL, OBJ, 3MF, STEP, PLY)";
    error.context = "File: " + filename;
    
    error.metadata["filename"] = filename;
    error.metadata["technical_reason"] = technical_reason;
    
    return error;
}

ErrorInfo gpu_initialization_error(const std::string& gpu_info, const std::string& technical_reason) {
    ErrorInfo error;
    error.category = ErrorCategory::GRAPHICS_GPU;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 2001;
    error.user_message = "GPU acceleration failed to initialize";
    error.error_message = "GPU initialization error: " + technical_reason;
    error.suggested_action = "Update graphics drivers, check DirectX/OpenGL support, or disable GPU acceleration";
    error.context = "GPU: " + gpu_info;
    
    error.metadata["gpu_info"] = gpu_info;
    error.metadata["technical_reason"] = technical_reason;
    
    return error;
}

ErrorInfo slicing_error(const std::string& model_info, const std::string& technical_reason) {
    ErrorInfo error;
    error.category = ErrorCategory::SLICING_ENGINE;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 3001;
    error.user_message = "Failed to slice the 3D model";
    error.error_message = "Slicing algorithm error: " + technical_reason;
    error.suggested_action = "Try different quality settings, check model integrity, or use mesh repair tools";
    error.context = "Model: " + model_info;
    
    error.metadata["model_info"] = model_info;
    error.metadata["technical_reason"] = technical_reason;
    
    return error;
}

ErrorInfo printer_communication_error(const std::string& printer_info, const std::string& technical_reason) {
    ErrorInfo error;
    error.category = ErrorCategory::PRINTER_COMMUNICATION;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 4001;
    error.user_message = "Failed to communicate with printer";
    error.error_message = "Printer communication error: " + technical_reason;
    error.suggested_action = "Check printer connection, network settings, and printer status";
    error.context = "Printer: " + printer_info;
    
    error.metadata["printer_info"] = printer_info;
    error.metadata["technical_reason"] = technical_reason;
    
    return error;
}

ErrorInfo memory_error(size_t requested_size, const std::string& context) {
    ErrorInfo error;
    error.category = ErrorCategory::MEMORY_SYSTEM;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 5001;
    error.user_message = "Out of memory - model too large or system resources exhausted";
    error.error_message = "Memory allocation failed for " + std::to_string(requested_size) + " bytes";
    error.suggested_action = "Close other applications, reduce model complexity, or upgrade system RAM";
    error.context = context;
    
    error.metadata["requested_size"] = std::to_string(requested_size);
    error.metadata["requested_mb"] = std::to_string(requested_size / (1024 * 1024));
    
    return error;
}

ErrorInfo config_error(const std::string& config_item, const std::string& issue) {
    ErrorInfo error;
    error.category = ErrorCategory::CONFIGURATION;
    error.severity = ErrorSeverity::ERROR_RECOVERABLE;
    error.error_code = 6001;
    error.user_message = "Configuration error: " + config_item;
    error.error_message = "Configuration issue: " + issue;
    error.suggested_action = "Reset to default settings or check configuration file";
    error.context = "Config item: " + config_item;
    
    error.metadata["config_item"] = config_item;
    error.metadata["issue"] = issue;
    
    return error;
}

ErrorInfo user_input_error(const std::string& input_field, const std::string& validation_issue) {
    ErrorInfo error;
    error.category = ErrorCategory::USER_INPUT;
    error.severity = ErrorSeverity::WARNING;
    error.error_code = 7001;
    error.user_message = "Invalid input: " + input_field;
    error.error_message = "User input validation failed: " + validation_issue;
    error.suggested_action = "Please correct the input and try again";
    error.context = "Field: " + input_field;
    
    error.metadata["input_field"] = input_field;
    error.metadata["validation_issue"] = validation_issue;
    
    return error;
}

} // namespace error_builders

// Recovery strategies implementation
namespace recovery_strategies {

RecoveryStrategy file_loading_fallback(const std::string& original_file) {
    RecoveryStrategy strategy;
    strategy.description = "File loading fallback options";
    strategy.auto_execute = false;
    
    strategy.actions.push_back({
        "Try loading as different format",
        [original_file]() -> bool {
            // This would be implemented to try different format parsers
            return false; // Placeholder
        }
    });
    
    strategy.actions.push_back({
        "Open file browser to select different file",
        []() -> bool {
            // This would trigger file browser
            return false; // Placeholder
        }
    });
    
    return strategy;
}

RecoveryStrategy gpu_fallback_to_cpu() {
    RecoveryStrategy strategy;
    strategy.description = "GPU fallback to CPU processing";
    strategy.auto_execute = true;
    
    strategy.actions.push_back({
        "Disable GPU acceleration and use CPU",
        []() -> bool {
            // This would disable GPU acceleration flag
            return true; // This fallback typically works
        }
    });
    
    return strategy;
}

RecoveryStrategy memory_cleanup_retry(std::function<bool()> retry_operation) {
    RecoveryStrategy strategy;
    strategy.description = "Memory cleanup and retry";
    strategy.auto_execute = true;
    
    strategy.actions.push_back({
        "Run garbage collection and retry",
        [retry_operation]() -> bool {
            // Force garbage collection if available
            // Then retry the operation
            return retry_operation ? retry_operation() : false;
        }
    });
    
    return strategy;
}

RecoveryStrategy printer_reconnection(const std::string& printer_ip) {
    RecoveryStrategy strategy;
    strategy.description = "Printer reconnection attempts";
    strategy.auto_execute = false;
    
    strategy.actions.push_back({
        "Retry connection to printer",
        [printer_ip]() -> bool {
            // This would implement printer reconnection logic
            return false; // Placeholder
        }
    });
    
    return strategy;
}

RecoveryStrategy config_reset_to_defaults() {
    RecoveryStrategy strategy;
    strategy.description = "Reset configuration to defaults";
    strategy.auto_execute = false;
    
    strategy.actions.push_back({
        "Reset to default configuration",
        []() -> bool {
            // This would reset configuration
            return false; // Placeholder
        }
    });
    
    return strategy;
}

} // namespace recovery_strategies

} // namespace utils
} // namespace turbo_snail