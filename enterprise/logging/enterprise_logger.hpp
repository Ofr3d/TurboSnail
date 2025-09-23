#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <optional>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <queue>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <fstream>
#include <functional>
#include <variant>
#include <json/json.h>

namespace turbo_snail {
namespace enterprise {
namespace logging {

// Log levels with enterprise-grade classification
enum class LogLevel {
    TRACE = 0,    // Most detailed logging, for debugging complex issues
    DEBUG = 1,    // Debug information for developers
    INFO = 2,     // General information about system operation
    WARN = 3,     // Warning conditions that might need attention
    ERROR = 4,    // Error conditions that should be investigated
    CRITICAL = 5, // Critical errors that require immediate attention
    FATAL = 6,    // Fatal errors that will cause system shutdown
    AUDIT = 7     // Audit trail entries for compliance
};

// Log categories for better organization
enum class LogCategory {
    SYSTEM,        // System-level operations
    SECURITY,      // Security-related events
    PERFORMANCE,   // Performance metrics and monitoring
    USER_ACTION,   // User-initiated actions
    DATA_ACCESS,   // Data access and modification
    NETWORK,       // Network operations
    DATABASE,      // Database operations
    BUSINESS_LOGIC,// Business logic events
    COMPLIANCE,    // Compliance and regulatory events
    ENTERPRISE,    // Enterprise-specific operations
    APPLICATION,   // Application-specific events
    EXTERNAL_API,  // External API interactions
    FILE_IO,       // File input/output operations
    MEMORY,        // Memory management events
    THREADING,     // Threading and concurrency events
    GPU,           // GPU-related operations
    PRINTING,      // 3D printing operations
    SLICING,       // Slicing engine operations
    RENDERING,     // UI rendering operations
    CONFIGURATION, // Configuration management
    PLUGINS        // Plugin system events
};

// Structured log entry
struct LogEntry {
    std::string id;
    std::chrono::system_clock::time_point timestamp;
    LogLevel level;
    LogCategory category;
    std::string message;
    std::string logger_name;
    std::string thread_id;
    std::string source_file;
    int source_line;
    std::string function_name;
    std::map<std::string, std::string> metadata;
    std::string user_id;
    std::string session_id;
    std::string tenant_id;
    std::string trace_id;
    std::string span_id;
    std::map<std::string, double> metrics;
    std::map<std::string, std::string> tags;
    std::map<std::string, std::string> user_context;
    std::string ip_address;
    std::string user_agent;
    std::string request_id;
    std::string correlation_id;
    double duration_ms = 0.0;
    std::string exception_type;
    std::string exception_message;
    std::string stack_trace;
    bool is_sensitive = false;
    std::string data_classification;
};

// Log destination interface
class LogDestination {
public:
    virtual ~LogDestination() = default;
    virtual bool write(const LogEntry& entry) = 0;
    virtual bool flush() = 0;
    virtual bool rotate() = 0;
    virtual std::string get_destination_info() const = 0;
    virtual bool is_available() const = 0;
    virtual bool configure(const Json::Value& config) = 0;
};

// Console log destination
class ConsoleDestination : public LogDestination {
public:
    ConsoleDestination();
    bool write(const LogEntry& entry) override;
    bool flush() override;
    bool rotate() override;
    std::string get_destination_info() const override;
    bool is_available() const override;
    bool configure(const Json::Value& config) override;

private:
    bool enable_colors_;
    bool enable_timestamps_;
    bool enable_thread_id_;
    bool enable_category_;
    std::mutex console_mutex_;
    std::string format_message(const LogEntry& entry) const;
    std::string get_color_code(LogLevel level) const;
    std::string reset_color_code() const;
};

// File log destination
class FileDestination : public LogDestination {
public:
    FileDestination(const std::string& filename);
    bool write(const LogEntry& entry) override;
    bool flush() override;
    bool rotate() override;
    std::string get_destination_info() const override;
    bool is_available() const override;
    bool configure(const Json::Value& config) override;

    // File-specific configuration
    void set_max_file_size(size_t max_size_mb);
    void set_max_file_count(int max_count);
    void set_rotation_policy(const std::string& policy);
    void set_compression_enabled(bool enabled);
    void set_retention_days(int days);

private:
    std::string filename_;
    std::ofstream file_stream_;
    std::mutex file_mutex_;
    size_t max_file_size_;
    int max_file_count_;
    std::string rotation_policy_;
    bool compression_enabled_;
    int retention_days_;
    std::chrono::system_clock::time_point last_rotation_;

    bool ensure_file_open();
    bool should_rotate() const;
    bool perform_rotation();
    std::string generate_filename_pattern(int sequence) const;
    bool compress_file(const std::string& filename);
    void cleanup_old_files();
};

// Syslog destination
class SyslogDestination : public LogDestination {
public:
    SyslogDestination(const std::string& host, int port = 514);
    bool write(const LogEntry& entry) override;
    bool flush() override;
    bool rotate() override;
    std::string get_destination_info() const override;
    bool is_available() const override;
    bool configure(const Json::Value& config) override;

private:
    std::string host_;
    int port_;
    int socket_fd_;
    std::mutex socket_mutex_;
    bool connected_;

    bool connect();
    void disconnect();
    int convert_log_level(LogLevel level) const;
    std::string format_syslog_message(const LogEntry& entry) const;
};

// JSON log destination
class JsonDestination : public LogDestination {
public:
    JsonDestination(const std::string& output_path);
    bool write(const LogEntry& entry) override;
    bool flush() override;
    bool rotate() override;
    std::string get_destination_info() const override;
    bool is_available() const override;
    bool configure(const Json::Value& config) override;

private:
    std::string output_path_;
    std::ofstream json_file_;
    std::mutex json_mutex_;
    bool pretty_print_;
    bool include_metadata_;

    bool ensure_file_open();
    Json::Value convert_log_entry_to_json(const LogEntry& entry) const;
};

// Remote log destination (ELK/Splunk/etc.)
class RemoteDestination : public LogDestination {
public:
    RemoteDestination(const std::string& endpoint_url, const std::string& api_key = "");
    bool write(const LogEntry& entry) override;
    bool flush() override;
    bool rotate() override;
    std::string get_destination_info() const override;
    bool is_available() const override;
    bool configure(const Json::Value& config) override;

private:
    std::string endpoint_url_;
    std::string api_key_;
    std::string auth_token_;
    int timeout_seconds_;
    bool use_compression_;
    std::string content_type_;
    std::mutex http_mutex_;

    bool send_to_remote(const std::string& log_data);
    std::string format_for_remote(const LogEntry& entry) const;
    bool authenticate_request();
};

// Log filter interface
class LogFilter {
public:
    virtual ~LogFilter() = default;
    virtual bool should_log(const LogEntry& entry) const = 0;
    virtual std::string get_filter_info() const = 0;
};

// Level filter
class LevelFilter : public LogFilter {
public:
    LevelFilter(LogLevel min_level, LogLevel max_level = LogLevel::FATAL);
    bool should_log(const LogEntry& entry) const override;
    std::string get_filter_info() const override;

private:
    LogLevel min_level_;
    LogLevel max_level_;
};

// Category filter
class CategoryFilter : public LogFilter {
public:
    CategoryFilter(const std::set<LogCategory>& allowed_categories);
    bool should_log(const LogEntry& entry) const override;
    std::string get_filter_info() const override;

private:
    std::set<LogCategory> allowed_categories_;
};

// Metadata filter
class MetadataFilter : public LogFilter {
public:
    MetadataFilter(const std::map<std::string, std::string>& required_metadata);
    bool should_log(const LogEntry& entry) const override;
    std::string get_filter_info() const override;

private:
    std::map<std::string, std::string> required_metadata_;
};

// Custom filter
class CustomFilter : public LogFilter {
public:
    using FilterFunction = std::function<bool(const LogEntry&)>;

    CustomFilter(FilterFunction filter_func, const std::string& description);
    bool should_log(const LogEntry& entry) const override;
    std::string get_filter_info() const override;

private:
    FilterFunction filter_func_;
    std::string description_;
};

// Log formatter interface
class LogFormatter {
public:
    virtual ~LogFormatter() = default;
    virtual std::string format(const LogEntry& entry) const = 0;
    virtual std::string get_formatter_info() const = 0;
};

// Plain text formatter
class PlainTextFormatter : public LogFormatter {
public:
    PlainTextFormatter(const std::string& pattern = "[%timestamp%] [%level%] [%category%] %message%");
    std::string format(const LogEntry& entry) const override;
    std::string get_formatter_info() const override;

private:
    std::string pattern_;
    std::string format_with_pattern(const LogEntry& entry) const;
    std::string replace_placeholders(const std::string& pattern, const LogEntry& entry) const;
};

// JSON formatter
class JsonFormatter : public LogFormatter {
public:
    JsonFormatter(bool pretty_print = false, bool include_metadata = true);
    std::string format(const LogEntry& entry) const override;
    std::string get_formatter_info() const override;

private:
    bool pretty_print_;
    bool include_metadata_;
};

// CSV formatter
class CsvFormatter : public LogFormatter {
public:
    CsvFormatter(const std::vector<std::string>& columns = {
        "timestamp", "level", "category", "message", "logger_name", "thread_id"
    });
    std::string format(const LogEntry& entry) const override;
    std::string get_formatter_info() const override;

private:
    std::vector<std::string> columns_;
    std::string escape_csv_field(const std::string& field) const;
};

// Enterprise logger
class EnterpriseLogger {
public:
    EnterpriseLogger(const std::string& name);
    ~EnterpriseLogger();

    // Basic logging
    void log(LogLevel level, LogCategory category, const std::string& message);
    void trace(const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    void fatal(const std::string& message);
    void audit(const std::string& message);

    // Logging with source location
    void log_with_location(LogLevel level, LogCategory category, const std::string& message,
                         const std::string& file, int line, const std::string& function);

    // Logging with metadata
    void log_with_metadata(LogLevel level, LogCategory category, const std::string& message,
                          const std::map<std::string, std::string>& metadata);

    // Logging with metrics
    void log_with_metrics(LogLevel level, LogCategory category, const std::string& message,
                         const std::map<std::string, double>& metrics);

    // Logging with exception info
    void log_exception(LogLevel level, LogCategory category, const std::string& message,
                      const std::string& exception_type, const std::string& exception_message,
                      const std::string& stack_trace = "");

    // Logging with user context
    void log_with_context(LogLevel level, LogCategory category, const std::string& message,
                         const std::string& user_id, const std::string& session_id,
                         const std::string& tenant_id);

    // Performance logging
    void log_performance(const std::string& operation, double duration_ms,
                       const std::map<std::string, double>& additional_metrics = {});

    // Audit logging
    void log_audit(const std::string& action, const std::string& resource,
                  const std::string& user_id, bool success = true,
                  const std::map<std::string, std::string>& details = {});

    // Security logging
    void log_security(const std::string& event, const std::string& user_id,
                     const std::string& ip_address, bool success = true,
                     const std::map<std::string, std::string>& details = {});

    // Configuration
    void set_level(LogLevel level);
    void add_destination(std::shared_ptr<LogDestination> destination);
    void remove_destination(const std::string& destination_info);
    void add_filter(std::shared_ptr<LogFilter> filter);
    void set_formatter(std::shared_ptr<LogFormatter> formatter);
    void enable_async_logging(bool enable);
    void set_async_queue_size(int size);
    void set_flush_interval(std::chrono::seconds interval);

    // Context management
    void set_user_context(const std::string& user_id, const std::string& session_id, const std::string& tenant_id);
    void set_trace_context(const std::string& trace_id, const std::string& span_id);
    void set_request_context(const std::string& request_id, const std::string& correlation_id);
    void clear_context();

    // Batch operations
    void flush();
    void rotate_logs();
    void shutdown();

    // Query operations
    std::vector<LogEntry> query_logs(const std::string& query_filter, int limit = 100);
    std::vector<LogEntry> get_recent_logs(LogLevel min_level, int count = 100);
    std::vector<LogEntry> get_logs_by_category(LogCategory category, int limit = 100);

    // Statistics
    std::map<LogLevel, int> get_log_level_counts() const;
    std::map<LogCategory, int> get_log_category_counts() const;
    int get_total_log_count() const;
    std::chrono::system_clock::time_point get_first_log_time() const;
    std::chrono::system_clock::time_point get_last_log_time() const;

private:
    std::string name_;
    LogLevel current_level_;
    std::vector<std::shared_ptr<LogDestination>> destinations_;
    std::vector<std::shared_ptr<LogFilter>> filters_;
    std::shared_ptr<LogFormatter> formatter_;

    // Context information
    std::string user_id_;
    std::string session_id_;
    std::string tenant_id_;
    std::string trace_id_;
    std::string span_id_;
    std::string request_id_;
    std::string correlation_id_;
    std::string ip_address_;
    std::string user_agent_;

    // Async logging
    bool async_logging_enabled_;
    int async_queue_size_;
    std::chrono::seconds flush_interval_;
    std::queue<LogEntry> log_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    std::atomic<bool> shutdown_requested_;
    std::thread async_thread_;

    // Statistics
    mutable std::mutex stats_mutex_;
    std::map<LogLevel, int> level_counts_;
    std::map<LogCategory, int> category_counts_;
    std::chrono::system_clock::time_point first_log_time_;
    std::chrono::system_clock::time_point last_log_time_;
    int total_log_count_;

    // Internal methods
    LogEntry create_log_entry(LogLevel level, LogCategory category, const std::string& message);
    void process_log_entry(const LogEntry& entry);
    void async_logging_loop();
    void write_to_destinations(const LogEntry& entry);
    bool passes_filters(const LogEntry& entry) const;
    void update_statistics(const LogEntry& entry);
    std::string generate_log_id() const;
    std::string get_thread_id() const;
    std::string get_current_timestamp() const;

    // Static initialization
    static std::mutex logger_registry_mutex_;
    static std::map<std::string, std::weak_ptr<EnterpriseLogger>> logger_registry_;
};

// Logger factory and manager
class LoggerManager {
public:
    static LoggerManager& instance();

    std::shared_ptr<EnterpriseLogger> get_logger(const std::string& name);
    std::shared_ptr<EnterpriseLogger> create_logger(const std::string& name);
    void remove_logger(const std::string& name);
    std::vector<std::string> get_logger_names() const;

    // Global configuration
    void set_default_level(LogLevel level);
    void add_global_destination(std::shared_ptr<LogDestination> destination);
    void add_global_filter(std::shared_ptr<LogFilter> filter);
    void set_global_formatter(std::shared_ptr<LogFormatter> formatter);
    void configure_from_file(const std::string& config_file);
    void configure_from_json(const Json::Value& config);

    // Global operations
    void flush_all_loggers();
    void rotate_all_logs();
    void shutdown_all_loggers();

    // Monitoring and health
    bool is_healthy() const;
    std::map<std::string, std::map<std::string, int>> get_logger_statistics() const;
    std::string get_system_status() const;

private:
    LoggerManager();
    ~LoggerManager();

    std::map<std::string, std::shared_ptr<EnterpriseLogger>> loggers_;
    LogLevel default_level_;
    std::vector<std::shared_ptr<LogDestination>> global_destinations_;
    std::vector<std::shared_ptr<LogFilter>> global_filters_;
    std::shared_ptr<LogFormatter> global_formatter_;
    mutable std::mutex manager_mutex_;
};

// Convenience macros for logging
#define TURBOSNAIL_LOG_TRACE(logger, message) \
    logger->trace_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_DEBUG(logger, message) \
    logger->debug_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_INFO(logger, message) \
    logger->info_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_WARN(logger, message) \
    logger->warn_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_ERROR(logger, message) \
    logger->error_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_CRITICAL(logger, message) \
    logger->critical_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

#define TURBOSNAIL_LOG_FATAL(logger, message) \
    logger->fatal_with_location(LogCategory::APPLICATION, message, __FILE__, __LINE__, __func__)

// Performance measurement macros
#define TURBOSNAIL_LOG_PERFORMANCE(logger, operation) \
    auto start_time = std::chrono::high_resolution_clock::now(); \
    auto end_time = std::chrono::high_resolution_clock::now(); \
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count(); \
    logger->log_performance(operation, static_cast<double>(duration))

// Exception logging macro
#define TURBOSNAIL_LOG_EXCEPTION(logger, message, exception) \
    logger->log_exception(LogLevel::ERROR, LogCategory::APPLICATION, message, \
                         typeid(exception).name(), exception.what(), \
                         get_stack_trace())

// Get current stack trace
std::string get_stack_trace(int skip_frames = 1);

} // namespace logging
} // namespace enterprise
} // namespace turbo_snail