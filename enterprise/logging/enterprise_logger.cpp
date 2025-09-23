#include "enterprise_logger.hpp"
#include <thread>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <curl/curl.h>
#include <zlib.h>
#include <random>
#include <algorithm>

namespace turbo_snail {
namespace enterprise {
namespace logging {

// Helper functions
std::string level_to_string(LogLevel level) {
    switch (level) {
        case LogLevel::TRACE:    return "TRACE";
        case LogLevel::DEBUG:    return "DEBUG";
        case LogLevel::INFO:     return "INFO";
        case LogLevel::WARN:     return "WARN";
        case LogLevel::ERROR:    return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        case LogLevel::FATAL:    return "FATAL";
        case LogLevel::AUDIT:    return "AUDIT";
        default:                 return "UNKNOWN";
    }
}

std::string category_to_string(LogCategory category) {
    switch (category) {
        case LogCategory::SYSTEM:        return "SYSTEM";
        case LogCategory::SECURITY:      return "SECURITY";
        case LogCategory::PERFORMANCE:   return "PERFORMANCE";
        case LogCategory::USER_ACTION:   return "USER_ACTION";
        case LogCategory::DATA_ACCESS:   return "DATA_ACCESS";
        case LogCategory::NETWORK:       return "NETWORK";
        case LogCategory::DATABASE:      return "DATABASE";
        case LogCategory::BUSINESS_LOGIC:return "BUSINESS_LOGIC";
        case LogCategory::COMPLIANCE:    return "COMPLIANCE";
        case LogCategory::ENTERPRISE:    return "ENTERPRISE";
        case LogCategory::APPLICATION:   return "APPLICATION";
        case LogCategory::EXTERNAL_API:  return "EXTERNAL_API";
        case LogCategory::FILE_IO:       return "FILE_IO";
        case LogCategory::MEMORY:        return "MEMORY";
        case LogCategory::THREADING:     return "THREADING";
        case LogCategory::GPU:           return "GPU";
        case LogCategory::PRINTING:      return "PRINTING";
        case LogCategory::SLICING:       return "SLICING";
        case LogCategory::RENDERING:     return "RENDERING";
        case LogCategory::CONFIGURATION: return "CONFIGURATION";
        case LogCategory::PLUGINS:       return "PLUGINS";
        default:                         return "UNKNOWN";
    }
}

// ConsoleDestination implementation
ConsoleDestination::ConsoleDestination()
    : enable_colors_(true), enable_timestamps_(true),
      enable_thread_id_(true), enable_category_(true) {}

bool ConsoleDestination::write(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(console_mutex_);

    std::string message = format_message(entry);

    if (entry.level >= LogLevel::ERROR) {
        std::cerr << message << std::endl;
    } else {
        std::cout << message << std::endl;
    }

    return true;
}

bool ConsoleDestination::flush() {
    std::cout.flush();
    std::cerr.flush();
    return true;
}

bool ConsoleDestination::rotate() {
    // Console doesn't need rotation
    return true;
}

std::string ConsoleDestination::get_destination_info() const {
    return "ConsoleDestination";
}

bool ConsoleDestination::is_available() const {
    return true;
}

bool ConsoleDestination::configure(const Json::Value& config) {
    if (config.isMember("enable_colors")) {
        enable_colors_ = config["enable_colors"].asBool();
    }
    if (config.isMember("enable_timestamps")) {
        enable_timestamps_ = config["enable_timestamps"].asBool();
    }
    if (config.isMember("enable_thread_id")) {
        enable_thread_id_ = config["enable_thread_id"].asBool();
    }
    if (config.isMember("enable_category")) {
        enable_category_ = config["enable_category"].asBool();
    }
    return true;
}

std::string ConsoleDestination::format_message(const LogEntry& entry) const {
    std::stringstream ss;

    if (enable_colors_) {
        ss << get_color_code(entry.level);
    }

    if (enable_timestamps_) {
        auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            entry.timestamp.time_since_epoch()) % 1000;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        ss << "." << std::setfill('0') << std::setw(3) << ms.count() << " ";
    }

    ss << "[" << level_to_string(entry.level) << "]";

    if (enable_category_) {
        ss << " [" << category_to_string(entry.category) << "]";
    }

    if (enable_thread_id_) {
        ss << " [" << entry.thread_id << "]";
    }

    ss << " " << entry.message;

    if (enable_colors_) {
        ss << reset_color_code();
    }

    return ss.str();
}

std::string ConsoleDestination::get_color_code(LogLevel level) const {
    switch (level) {
        case LogLevel::TRACE:    return "\033[90m";    // Gray
        case LogLevel::DEBUG:    return "\033[36m";    // Cyan
        case LogLevel::INFO:     return "\033[32m";    // Green
        case LogLevel::WARN:     return "\033[33m";    // Yellow
        case LogLevel::ERROR:    return "\033[31m";    // Red
        case LogLevel::CRITICAL: return "\033[91m";    // Bright Red
        case LogLevel::FATAL:    return "\033[97;41m"; // White on Red
        case LogLevel::AUDIT:    return "\033[35m";    // Magenta
        default:                 return "\033[0m";
    }
}

std::string ConsoleDestination::reset_color_code() const {
    return "\033[0m";
}

// FileDestination implementation
FileDestination::FileDestination(const std::string& filename)
    : filename_(filename), max_file_size_(100 * 1024 * 1024), max_file_count_(10),
      rotation_policy_("size"), compression_enabled_(true), retention_days_(30) {
    ensure_file_open();
}

bool FileDestination::write(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(file_mutex_);

    if (!ensure_file_open()) {
        return false;
    }

    if (should_rotate()) {
        perform_rotation();
    }

    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        entry.timestamp.time_since_epoch()) % 1000;

    file_stream_ << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    file_stream_ << "." << std::setfill('0') << std::setw(3) << ms.count();
    file_stream_ << " [" << level_to_string(entry.level) << "]";
    file_stream_ << " [" << category_to_string(entry.category) << "]";
    file_stream_ << " [" << entry.thread_id << "]";
    file_stream_ << " " << entry.message << std::endl;

    return true;
}

bool FileDestination::flush() {
    std::lock_guard<std::mutex> lock(file_mutex_);
    if (file_stream_.is_open()) {
        file_stream_.flush();
        return true;
    }
    return false;
}

bool FileDestination::rotate() {
    std::lock_guard<std::mutex> lock(file_mutex_);
    return perform_rotation();
}

std::string FileDestination::get_destination_info() const {
    return "FileDestination: " + filename_;
}

bool FileDestination::is_available() const {
    return file_stream_.is_open() || std::filesystem::exists(filename_);
}

bool FileDestination::configure(const Json::Value& config) {
    if (config.isMember("max_file_size_mb")) {
        max_file_size_ = config["max_file_size_mb"].asInt() * 1024 * 1024;
    }
    if (config.isMember("max_file_count")) {
        max_file_count_ = config["max_file_count"].asInt();
    }
    if (config.isMember("rotation_policy")) {
        rotation_policy_ = config["rotation_policy"].asString();
    }
    if (config.isMember("compression_enabled")) {
        compression_enabled_ = config["compression_enabled"].asBool();
    }
    if (config.isMember("retention_days")) {
        retention_days_ = config["retention_days"].asInt();
    }
    return true;
}

void FileDestination::set_max_file_size(size_t max_size_mb) {
    max_file_size_ = max_size_mb * 1024 * 1024;
}

void FileDestination::set_max_file_count(int max_count) {
    max_file_count_ = max_count;
}

void FileDestination::set_rotation_policy(const std::string& policy) {
    rotation_policy_ = policy;
}

void FileDestination::set_compression_enabled(bool enabled) {
    compression_enabled_ = enabled;
}

void FileDestination::set_retention_days(int days) {
    retention_days_ = days;
}

bool FileDestination::ensure_file_open() {
    if (!file_stream_.is_open()) {
        file_stream_.open(filename_, std::ios::app);
        if (!file_stream_.is_open()) {
            return false;
        }
    }
    return true;
}

bool FileDestination::should_rotate() const {
    if (rotation_policy_ == "size") {
        return file_stream_.tellp() >= static_cast<std::streampos>(max_file_size_);
    } else if (rotation_policy_ == "daily") {
        auto now = std::chrono::system_clock::now();
        auto days = std::chrono::duration_cast<std::chrono::hours>(now - last_rotation_).count() / 24;
        return days >= 1;
    }
    return false;
}

bool FileDestination::perform_rotation() {
    file_stream_.close();

    // Rename current file
    std::string rotated_file = generate_filename_pattern(1);
    std::filesystem::rename(filename_, rotated_file);

    // Compress if enabled
    if (compression_enabled_) {
        compress_file(rotated_file);
    }

    // Rotate older files
    for (int i = max_file_count_ - 1; i >= 1; i--) {
        std::string old_file = generate_filename_pattern(i);
        std::string new_file = generate_filename_pattern(i + 1);

        if (std::filesystem::exists(old_file)) {
            if (i == max_file_count_ - 1) {
                std::filesystem::remove(old_file);
            } else {
                std::filesystem::rename(old_file, new_file);
            }
        }
    }

    // Reopen file
    ensure_file_open();
    last_rotation_ = std::chrono::system_clock::now();

    // Cleanup old files
    cleanup_old_files();

    return true;
}

std::string FileDestination::generate_filename_pattern(int sequence) const {
    std::filesystem::path p(filename_);
    std::string stem = p.stem().string();
    std::string ext = p.extension().string();

    if (sequence == 1) {
        return stem + ".1" + ext;
    } else {
        return stem + "." + std::to_string(sequence) + ext;
    }
}

bool FileDestination::compress_file(const std::string& filename) {
    std::ifstream input_file(filename, std::ios::binary);
    if (!input_file.is_open()) {
        return false;
    }

    std::string compressed_filename = filename + ".gz";
    gzFile output_file = gzopen(compressed_filename.c_str(), "wb");
    if (!output_file) {
        return false;
    }

    char buffer[4096];
    while (input_file.read(buffer, sizeof(buffer))) {
        gzwrite(output_file, buffer, input_file.gcount());
    }

    // Write remaining bytes
    if (input_file.gcount() > 0) {
        gzwrite(output_file, buffer, input_file.gcount());
    }

    gzclose(output_file);
    input_file.close();
    std::filesystem::remove(filename);

    return true;
}

void FileDestination::cleanup_old_files() {
    auto now = std::chrono::system_clock::now();

    for (const auto& entry : std::filesystem::directory_iterator(
         std::filesystem::path(filename_).parent_path())) {
        if (entry.path().filename().string().find(
            std::filesystem::path(filename_).stem().string()) == 0) {

            auto file_time = std::chrono::system_clock::from_time_t(
                std::chrono::system_clock::to_time_t(
                    std::chrono::file_clock::to_sys(entry.last_write_time())));

            auto age = std::chrono::duration_cast<std::chrono::hours>(
                now - file_time).count() / 24;

            if (age > retention_days_) {
                std::filesystem::remove(entry.path());
            }
        }
    }
}

// SyslogDestination implementation
SyslogDestination::SyslogDestination(const std::string& host, int port)
    : host_(host), port_(port), socket_fd_(-1), connected_(false) {}

bool SyslogDestination::write(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(socket_mutex_);

    if (!connected_ && !connect()) {
        return false;
    }

    std::string message = format_syslog_message(entry);

    ssize_t bytes_sent = sendto(socket_fd_, message.c_str(), message.size(), 0,
                               nullptr, 0);

    if (bytes_sent < 0) {
        connected_ = false;
        return false;
    }

    return true;
}

bool SyslogDestination::flush() {
    // Syslog doesn't need explicit flushing
    return true;
}

bool SyslogDestination::rotate() {
    // Syslog doesn't need rotation
    return true;
}

std::string SyslogDestination::get_destination_info() const {
    return "SyslogDestination: " + host_ + ":" + std::to_string(port_);
}

bool SyslogDestination::is_available() const {
    return connected_ || connect();
}

bool SyslogDestination::configure(const Json::Value& config) {
    if (config.isMember("host")) {
        host_ = config["host"].asString();
    }
    if (config.isMember("port")) {
        port_ = config["port"].asInt();
    }
    return true;
}

bool SyslogDestination::connect() {
    socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd_ < 0) {
        return false;
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_);

    if (inet_pton(AF_INET, host_.c_str(), &server_addr.sin_addr) <= 0) {
        close(socket_fd_);
        socket_fd_ = -1;
        return false;
    }

    if (connect(socket_fd_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(socket_fd_);
        socket_fd_ = -1;
        return false;
    }

    connected_ = true;
    return true;
}

void SyslogDestination::disconnect() {
    if (socket_fd_ >= 0) {
        close(socket_fd_);
        socket_fd_ = -1;
    }
    connected_ = false;
}

int SyslogDestination::convert_log_level(LogLevel level) const {
    switch (level) {
        case LogLevel::TRACE:
        case LogLevel::DEBUG:    return 7; // Debug
        case LogLevel::INFO:     return 6; // Informational
        case LogLevel::WARN:     return 4; // Warning
        case LogLevel::ERROR:    return 3; // Error
        case LogLevel::CRITICAL: return 2; // Critical
        case LogLevel::FATAL:    return 1; // Alert
        case LogLevel::AUDIT:    return 5; // Notice
        default:                 return 6; // Informational
    }
}

std::string SyslogDestination::format_syslog_message(const LogEntry& entry) const {
    std::stringstream ss;

    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    ss << "<" << (convert_log_level(entry.level) * 8 + 1) << ">";
    ss << std::put_time(std::gmtime(&time_t), "%b %d %H:%M:%S");
    ss << " " << entry.logger_name;
    ss << " [" << category_to_string(entry.category) << "] ";
    ss << entry.message;

    return ss.str();
}

// JsonDestination implementation
JsonDestination::JsonDestination(const std::string& output_path)
    : output_path_(output_path), pretty_print_(false), include_metadata_(true) {}

bool JsonDestination::write(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(json_mutex_);

    if (!ensure_file_open()) {
        return false;
    }

    Json::Value json_entry = convert_log_entry_to_json(entry);

    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = pretty_print_ ? "  " : "";
    builder["enableYAMLCompatibility"] = false;
    builder["dropNullPlaceholders"] = false;
    builder["useSpecialFloats"] = false;
    builder["allowSingleQuotes"] = false;

    std::string json_string = Json::writeString(builder, json_entry);
    json_file_ << json_string << std::endl;

    return true;
}

bool JsonDestination::flush() {
    std::lock_guard<std::mutex> lock(json_mutex_);
    if (json_file_.is_open()) {
        json_file_.flush();
        return true;
    }
    return false;
}

bool JsonDestination::rotate() {
    // JSON destination uses file rotation handled by FileDestination
    return true;
}

std::string JsonDestination::get_destination_info() const {
    return "JsonDestination: " + output_path_;
}

bool JsonDestination::is_available() const {
    return json_file_.is_open() || std::filesystem::exists(output_path_);
}

bool JsonDestination::configure(const Json::Value& config) {
    if (config.isMember("pretty_print")) {
        pretty_print_ = config["pretty_print"].asBool();
    }
    if (config.isMember("include_metadata")) {
        include_metadata_ = config["include_metadata"].asBool();
    }
    return true;
}

bool JsonDestination::ensure_file_open() {
    if (!json_file_.is_open()) {
        json_file_.open(output_path_, std::ios::app);
        if (!json_file_.is_open()) {
            return false;
        }
    }
    return true;
}

Json::Value JsonDestination::convert_log_entry_to_json(const LogEntry& entry) const {
    Json::Value json_entry;

    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        entry.timestamp.time_since_epoch()) % 1000;

    json_entry["id"] = entry.id;
    json_entry["timestamp"] = static_cast<Json::Int64>(std::chrono::system_clock::to_time_t(entry.timestamp));
    json_entry["timestamp_ms"] = static_cast<int>(ms.count());
    json_entry["level"] = level_to_string(entry.level);
    json_entry["category"] = category_to_string(entry.category);
    json_entry["message"] = entry.message;
    json_entry["logger_name"] = entry.logger_name;
    json_entry["thread_id"] = entry.thread_id;
    json_entry["source_file"] = entry.source_file;
    json_entry["source_line"] = entry.source_line;
    json_entry["function_name"] = entry.function_name;

    if (include_metadata_ && !entry.metadata.empty()) {
        Json::Value metadata_obj;
        for (const auto& [key, value] : entry.metadata) {
            metadata_obj[key] = value;
        }
        json_entry["metadata"] = metadata_obj;
    }

    if (!entry.user_id.empty()) {
        json_entry["user_id"] = entry.user_id;
    }
    if (!entry.session_id.empty()) {
        json_entry["session_id"] = entry.session_id;
    }
    if (!entry.tenant_id.empty()) {
        json_entry["tenant_id"] = entry.tenant_id;
    }
    if (!entry.trace_id.empty()) {
        json_entry["trace_id"] = entry.trace_id;
    }
    if (!entry.span_id.empty()) {
        json_entry["span_id"] = entry.span_id;
    }

    if (entry.duration_ms > 0.0) {
        json_entry["duration_ms"] = entry.duration_ms;
    }

    if (!entry.exception_type.empty()) {
        json_entry["exception_type"] = entry.exception_type;
        json_entry["exception_message"] = entry.exception_message;
        if (!entry.stack_trace.empty()) {
            json_entry["stack_trace"] = entry.stack_trace;
        }
    }

    return json_entry;
}

// RemoteDestination implementation
RemoteDestination::RemoteDestination(const std::string& endpoint_url, const std::string& api_key)
    : endpoint_url_(endpoint_url), api_key_(api_key), timeout_seconds_(30),
      use_compression_(true), content_type_("application/json") {}

bool RemoteDestination::write(const LogEntry& entry) {
    std::string log_data = format_for_remote(entry);
    return send_to_remote(log_data);
}

bool RemoteDestination::flush() {
    // Remote logging doesn't need explicit flushing
    return true;
}

bool RemoteDestination::rotate() {
    // Remote logging doesn't need rotation
    return true;
}

std::string RemoteDestination::get_destination_info() const {
    return "RemoteDestination: " + endpoint_url_;
}

bool RemoteDestination::is_available() const {
    // Simple availability check - could be enhanced with proper health checks
    return !endpoint_url_.empty();
}

bool RemoteDestination::configure(const Json::Value& config) {
    if (config.isMember("endpoint_url")) {
        endpoint_url_ = config["endpoint_url"].asString();
    }
    if (config.isMember("api_key")) {
        api_key_ = config["api_key"].asString();
    }
    if (config.isMember("timeout_seconds")) {
        timeout_seconds_ = config["timeout_seconds"].asInt();
    }
    if (config.isMember("use_compression")) {
        use_compression_ = config["use_compression"].asBool();
    }
    if (config.isMember("content_type")) {
        content_type_ = config["content_type"].asString();
    }
    return true;
}

bool RemoteDestination::send_to_remote(const std::string& log_data) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return false;
    }

    std::string response_data;
    std::lock_guard<std::mutex> lock(http_mutex_);

    curl_easy_setopt(curl, CURLOPT_URL, endpoint_url_.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, log_data.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, log_data.size());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout_seconds_);

    // Set headers
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Content-Type: " + content_type_).c_str());

    if (!api_key_.empty()) {
        headers = curl_slist_append(headers, ("Authorization: Bearer " + api_key_).c_str());
    }

    if (use_compression_) {
        headers = curl_slist_append(headers, "Content-Encoding: gzip");
    }

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    // Set write callback
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, void* userp) -> size_t {
        size_t total_size = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), total_size);
        return total_size;
    });

    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

    CURLcode res = curl_easy_perform(curl);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    return res == CURLE_OK;
}

std::string RemoteDestination::format_for_remote(const LogEntry& entry) const {
    Json::Value json_entry;

    // Convert log entry to JSON
    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    json_entry["@timestamp"] = static_cast<Json::Int64>(std::chrono::system_clock::to_time_t(entry.timestamp));
    json_entry["level"] = level_to_string(entry.level);
    json_entry["category"] = category_to_string(entry.category);
    json_entry["message"] = entry.message;
    json_entry["logger"] = entry.logger_name;
    json_entry["thread_id"] = entry.thread_id;

    if (!entry.user_id.empty()) {
        json_entry["user_id"] = entry.user_id;
    }
    if (!entry.session_id.empty()) {
        json_entry["session_id"] = entry.session_id;
    }
    if (!entry.tenant_id.empty()) {
        json_entry["tenant_id"] = entry.tenant_id;
    }

    // Add additional fields
    json_entry["source_host"] = "localhost"; // Could be enhanced to get actual hostname
    json_entry["source_service"] = "turbo-snail";

    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = "";
    builder["enableYAMLCompatibility"] = false;
    builder["dropNullPlaceholders"] = false;
    builder["useSpecialFloats"] = false;
    builder["allowSingleQuotes"] = false;

    return Json::writeString(builder, json_entry);
}

bool RemoteDestination::authenticate_request() {
    // Enhanced authentication logic could be implemented here
    return true;
}

// Filter implementations
LevelFilter::LevelFilter(LogLevel min_level, LogLevel max_level)
    : min_level_(min_level), max_level_(max_level) {}

bool LevelFilter::should_log(const LogEntry& entry) const {
    return entry.level >= min_level_ && entry.level <= max_level_;
}

std::string LevelFilter::get_filter_info() const {
    return "LevelFilter: " + level_to_string(min_level_) + " - " + level_to_string(max_level_);
}

CategoryFilter::CategoryFilter(const std::set<LogCategory>& allowed_categories)
    : allowed_categories_(allowed_categories) {}

bool CategoryFilter::should_log(const LogEntry& entry) const {
    return allowed_categories_.count(entry.category) > 0;
}

std::string CategoryFilter::get_filter_info() const {
    std::string info = "CategoryFilter: ";
    for (const auto& category : allowed_categories_) {
        info += category_to_string(category) + ", ";
    }
    if (!allowed_categories_.empty()) {
        info.pop_back(); // Remove last comma
        info.pop_back(); // Remove last space
    }
    return info;
}

MetadataFilter::MetadataFilter(const std::map<std::string, std::string>& required_metadata)
    : required_metadata_(required_metadata) {}

bool MetadataFilter::should_log(const LogEntry& entry) const {
    for (const auto& [key, value] : required_metadata_) {
        auto it = entry.metadata.find(key);
        if (it == entry.metadata.end() || it->second != value) {
            return false;
        }
    }
    return true;
}

std::string MetadataFilter::get_filter_info() const {
    std::string info = "MetadataFilter: ";
    for (const auto& [key, value] : required_metadata_) {
        info += key + "=" + value + ", ";
    }
    if (!required_metadata_.empty()) {
        info.pop_back(); // Remove last comma
        info.pop_back(); // Remove last space
    }
    return info;
}

CustomFilter::CustomFilter(FilterFunction filter_func, const std::string& description)
    : filter_func_(filter_func), description_(description) {}

bool CustomFilter::should_log(const LogEntry& entry) const {
    return filter_func_(entry);
}

std::string CustomFilter::get_filter_info() const {
    return "CustomFilter: " + description_;
}

// Formatter implementations
PlainTextFormatter::PlainTextFormatter(const std::string& pattern)
    : pattern_(pattern) {}

std::string PlainTextFormatter::format(const LogEntry& entry) const {
    return format_with_pattern(entry);
}

std::string PlainTextFormatter::get_formatter_info() const {
    return "PlainTextFormatter: " + pattern_;
}

std::string PlainTextFormatter::format_with_pattern(const LogEntry& entry) const {
    return replace_placeholders(pattern_, entry);
}

std::string PlainTextFormatter::replace_placeholders(const std::string& pattern, const LogEntry& entry) const {
    std::string result = pattern;

    // Replace common placeholders
    auto replace = [&result](const std::string& placeholder, const std::string& value) {
        size_t pos = result.find(placeholder);
        while (pos != std::string::npos) {
            result.replace(pos, placeholder.length(), value);
            pos = result.find(placeholder, pos + value.length());
        }
    };

    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        entry.timestamp.time_since_epoch()) % 1000;

    std::stringstream timestamp_ss;
    timestamp_ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    timestamp_ss << "." << std::setfill('0') << std::setw(3) << ms.count();

    replace("%timestamp%", timestamp_ss.str());
    replace("%level%", level_to_string(entry.level));
    replace("%category%", category_to_string(entry.category));
    replace("%message%", entry.message);
    replace("%logger_name%", entry.logger_name);
    replace("%thread_id%", entry.thread_id);
    replace("%source_file%", entry.source_file);
    replace("%function_name%", entry.function_name);
    replace("%user_id%", entry.user_id);
    replace("%session_id%", entry.session_id);
    replace("%tenant_id%", entry.tenant_id);
    replace("%trace_id%", entry.trace_id);
    replace("%span_id%", entry.span_id);

    return result;
}

JsonFormatter::JsonFormatter(bool pretty_print, bool include_metadata)
    : pretty_print_(pretty_print), include_metadata_(include_metadata) {}

std::string JsonFormatter::format(const LogEntry& entry) const {
    Json::Value json_entry;

    auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        entry.timestamp.time_since_epoch()) % 1000;

    json_entry["id"] = entry.id;
    json_entry["timestamp"] = static_cast<Json::Int64>(std::chrono::system_clock::to_time_t(entry.timestamp));
    json_entry["timestamp_ms"] = static_cast<int>(ms.count());
    json_entry["level"] = level_to_string(entry.level);
    json_entry["category"] = category_to_string(entry.category);
    json_entry["message"] = entry.message;
    json_entry["logger_name"] = entry.logger_name;
    json_entry["thread_id"] = entry.thread_id;

    if (include_metadata_ && !entry.metadata.empty()) {
        Json::Value metadata_obj;
        for (const auto& [key, value] : entry.metadata) {
            metadata_obj[key] = value;
        }
        json_entry["metadata"] = metadata_obj;
    }

    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = pretty_print_ ? "  " : "";
    builder["enableYAMLCompatibility"] = false;
    builder["dropNullPlaceholders"] = false;
    builder["useSpecialFloats"] = false;
    builder["allowSingleQuotes"] = false;

    return Json::writeString(builder, json_entry);
}

std::string JsonFormatter::get_formatter_info() const {
    return "JsonFormatter: pretty_print=" + std::to_string(pretty_print_) +
           ", include_metadata=" + std::to_string(include_metadata_);
}

CsvFormatter::CsvFormatter(const std::vector<std::string>& columns)
    : columns_(columns) {}

std::string CsvFormatter::format(const LogEntry& entry) const {
    std::stringstream ss;

    bool first = true;
    for (const auto& column : columns_) {
        if (!first) {
            ss << ",";
        }
        first = false;

        if (column == "timestamp") {
            auto time_t = std::chrono::system_clock::to_time_t(entry.timestamp);
            ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        } else if (column == "level") {
            ss << level_to_string(entry.level);
        } else if (column == "category") {
            ss << category_to_string(entry.category);
        } else if (column == "message") {
            ss << escape_csv_field(entry.message);
        } else if (column == "logger_name") {
            ss << escape_csv_field(entry.logger_name);
        } else if (column == "thread_id") {
            ss << escape_csv_field(entry.thread_id);
        } else if (column == "user_id") {
            ss << escape_csv_field(entry.user_id);
        } else if (column == "session_id") {
            ss << escape_csv_field(entry.session_id);
        } else if (column == "tenant_id") {
            ss << escape_csv_field(entry.tenant_id);
        }
    }

    return ss.str();
}

std::string CsvFormatter::get_formatter_info() const {
    return "CsvFormatter: " + std::to_string(columns_.size()) + " columns";
}

std::string CsvFormatter::escape_csv_field(const std::string& field) const {
    bool needs_quotes = field.find(',') != std::string::npos ||
                        field.find('"') != std::string::npos ||
                        field.find('\n') != std::string::npos;

    if (needs_quotes) {
        std::string result = "\"";
        for (char c : field) {
            if (c == '"') {
                result += "\"\"";
            } else {
                result += c;
            }
        }
        result += "\"";
        return result;
    } else {
        return field;
    }
}

// EnterpriseLogger implementation
std::mutex EnterpriseLogger::logger_registry_mutex_;
std::map<std::string, std::weak_ptr<EnterpriseLogger>> EnterpriseLogger::logger_registry_;

EnterpriseLogger::EnterpriseLogger(const std::string& name)
    : name_(name), current_level_(LogLevel::INFO),
      async_logging_enabled_(true), async_queue_size_(10000),
      flush_interval_(std::chrono::seconds(5)),
      shutdown_requested_(false), total_log_count_(0) {

    // Set default formatter
    formatter_ = std::make_shared<PlainTextFormatter>();

    // Add default console destination
    add_destination(std::make_shared<ConsoleDestination>());

    // Start async logging thread
    if (async_logging_enabled_) {
        async_thread_ = std::thread(&EnterpriseLogger::async_logging_loop, this);
    }

    // Register logger
    std::lock_guard<std::mutex> lock(logger_registry_mutex_);
    logger_registry_[name_] = shared_from_this();
}

EnterpriseLogger::~EnterpriseLogger() {
    shutdown();

    // Unregister logger
    std::lock_guard<std::mutex> lock(logger_registry_mutex_);
    logger_registry_.erase(name_);
}

void EnterpriseLogger::log(LogLevel level, LogCategory category, const std::string& message) {
    LogEntry entry = create_log_entry(level, category, message);
    process_log_entry(entry);
}

void EnterpriseLogger::trace(const std::string& message) {
    log(LogLevel::TRACE, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::debug(const std::string& message) {
    log(LogLevel::DEBUG, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::info(const std::string& message) {
    log(LogLevel::INFO, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::warn(const std::string& message) {
    log(LogLevel::WARN, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::error(const std::string& message) {
    log(LogLevel::ERROR, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::critical(const std::string& message) {
    log(LogLevel::CRITICAL, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::fatal(const std::string& message) {
    log(LogLevel::FATAL, LogCategory::APPLICATION, message);
}

void EnterpriseLogger::audit(const std::string& message) {
    log(LogLevel::AUDIT, LogCategory::COMPLIANCE, message);
}

void EnterpriseLogger::log_with_location(LogLevel level, LogCategory category, const std::string& message,
                                       const std::string& file, int line, const std::string& function) {
    LogEntry entry = create_log_entry(level, category, message);
    entry.source_file = file;
    entry.source_line = line;
    entry.function_name = function;
    process_log_entry(entry);
}

void EnterpriseLogger::log_with_metadata(LogLevel level, LogCategory category, const std::string& message,
                                       const std::map<std::string, std::string>& metadata) {
    LogEntry entry = create_log_entry(level, category, message);
    entry.metadata = metadata;
    process_log_entry(entry);
}

void EnterpriseLogger::log_with_metrics(LogLevel level, LogCategory category, const std::string& message,
                                       const std::map<std::string, double>& metrics) {
    LogEntry entry = create_log_entry(level, category, message);
    entry.metrics = metrics;
    process_log_entry(entry);
}

void EnterpriseLogger::log_exception(LogLevel level, LogCategory category, const std::string& message,
                                   const std::string& exception_type, const std::string& exception_message,
                                   const std::string& stack_trace) {
    LogEntry entry = create_log_entry(level, category, message);
    entry.exception_type = exception_type;
    entry.exception_message = exception_message;
    entry.stack_trace = stack_trace;
    process_log_entry(entry);
}

void EnterpriseLogger::log_with_context(LogLevel level, LogCategory category, const std::string& message,
                                       const std::string& user_id, const std::string& session_id,
                                       const std::string& tenant_id) {
    LogEntry entry = create_log_entry(level, category, message);
    entry.user_id = user_id;
    entry.session_id = session_id;
    entry.tenant_id = tenant_id;
    process_log_entry(entry);
}

void EnterpriseLogger::log_performance(const std::string& operation, double duration_ms,
                                       const std::map<std::string, double>& additional_metrics) {
    LogEntry entry = create_log_entry(LogLevel::INFO, LogCategory::PERFORMANCE,
                                     "Performance: " + operation);
    entry.duration_ms = duration_ms;
    entry.metrics = additional_metrics;
    entry.metrics["duration_ms"] = duration_ms;
    process_log_entry(entry);
}

void EnterpriseLogger::log_audit(const std::string& action, const std::string& resource,
                               const std::string& user_id, bool success,
                               const std::map<std::string, std::string>& details) {
    LogEntry entry = create_log_entry(LogLevel::AUDIT, LogCategory::COMPLIANCE,
                                     "Audit: " + action + " on " + resource);
    entry.user_id = user_id;
    entry.metadata = details;
    entry.metadata["action"] = action;
    entry.metadata["resource"] = resource;
    entry.metadata["success"] = success ? "true" : "false";
    process_log_entry(entry);
}

void EnterpriseLogger::log_security(const std::string& event, const std::string& user_id,
                                   const std::string& ip_address, bool success,
                                   const std::map<std::string, std::string>& details) {
    LogEntry entry = create_log_entry(LogLevel::INFO, LogCategory::SECURITY,
                                     "Security: " + event);
    entry.user_id = user_id;
    entry.ip_address = ip_address;
    entry.metadata = details;
    entry.metadata["event"] = event;
    entry.metadata["success"] = success ? "true" : "false";
    process_log_entry(entry);
}

void EnterpriseLogger::set_level(LogLevel level) {
    current_level_ = level;
}

void EnterpriseLogger::add_destination(std::shared_ptr<LogDestination> destination) {
    destinations_.push_back(destination);
}

void EnterpriseLogger::remove_destination(const std::string& destination_info) {
    destinations_.erase(
        std::remove_if(destinations_.begin(), destinations_.end(),
                      [&destination_info](const std::shared_ptr<LogDestination>& dest) {
                          return dest->get_destination_info() == destination_info;
                      }),
        destinations_.end());
}

void EnterpriseLogger::add_filter(std::shared_ptr<LogFilter> filter) {
    filters_.push_back(filter);
}

void EnterpriseLogger::set_formatter(std::shared_ptr<LogFormatter> formatter) {
    formatter_ = formatter;
}

void EnterpriseLogger::enable_async_logging(bool enable) {
    async_logging_enabled_ = enable;
    if (enable && !async_thread_.joinable()) {
        async_thread_ = std::thread(&EnterpriseLogger::async_logging_loop, this);
    }
}

void EnterpriseLogger::set_async_queue_size(int size) {
    async_queue_size_ = size;
}

void EnterpriseLogger::set_flush_interval(std::chrono::seconds interval) {
    flush_interval_ = interval;
}

void EnterpriseLogger::set_user_context(const std::string& user_id, const std::string& session_id,
                                       const std::string& tenant_id) {
    user_id_ = user_id;
    session_id_ = session_id;
    tenant_id_ = tenant_id;
}

void EnterpriseLogger::set_trace_context(const std::string& trace_id, const std::string& span_id) {
    trace_id_ = trace_id;
    span_id_ = span_id;
}

void EnterpriseLogger::set_request_context(const std::string& request_id, const std::string& correlation_id) {
    request_id_ = request_id;
    correlation_id_ = correlation_id;
}

void EnterpriseLogger::clear_context() {
    user_id_.clear();
    session_id_.clear();
    tenant_id_.clear();
    trace_id_.clear();
    span_id_.clear();
    request_id_.clear();
    correlation_id_.clear();
    ip_address_.clear();
    user_agent_.clear();
}

void EnterpriseLogger::flush() {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    while (!log_queue_.empty()) {
        const LogEntry& entry = log_queue_.front();
        write_to_destinations(entry);
        log_queue_.pop();
    }

    for (const auto& destination : destinations_) {
        destination->flush();
    }
}

void EnterpriseLogger::rotate_logs() {
    for (const auto& destination : destinations_) {
        destination->rotate();
    }
}

void EnterpriseLogger::shutdown() {
    if (async_logging_enabled_ && async_thread_.joinable()) {
        shutdown_requested_ = true;
        queue_cv_.notify_all();
        async_thread_.join();
    }

    flush();
}

std::vector<LogEntry> EnterpriseLogger::query_logs(const std::string& query_filter, int limit) {
    // This is a simplified implementation - in a real enterprise system,
    // this would query a proper log storage backend
    std::vector<LogEntry> results;
    // Implementation would depend on the actual log storage backend
    return results;
}

std::vector<LogEntry> EnterpriseLogger::get_recent_logs(LogLevel min_level, int count) {
    std::vector<LogEntry> results;
    // Implementation would depend on the actual log storage backend
    return results;
}

std::vector<LogEntry> EnterpriseLogger::get_logs_by_category(LogCategory category, int limit) {
    std::vector<LogEntry> results;
    // Implementation would depend on the actual log storage backend
    return results;
}

std::map<LogLevel, int> EnterpriseLogger::get_log_level_counts() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return level_counts_;
}

std::map<LogCategory, int> EnterpriseLogger::get_log_category_counts() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return category_counts_;
}

int EnterpriseLogger::get_total_log_count() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return total_log_count_;
}

std::chrono::system_clock::time_point EnterpriseLogger::get_first_log_time() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return first_log_time_;
}

std::chrono::system_clock::time_point EnterpriseLogger::get_last_log_time() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return last_log_time_;
}

LogEntry EnterpriseLogger::create_log_entry(LogLevel level, LogCategory category, const std::string& message) {
    LogEntry entry;
    entry.id = generate_log_id();
    entry.timestamp = std::chrono::system_clock::now();
    entry.level = level;
    entry.category = category;
    entry.message = message;
    entry.logger_name = name_;
    entry.thread_id = get_thread_id();

    // Add context information
    entry.user_id = user_id_;
    entry.session_id = session_id_;
    entry.tenant_id = tenant_id_;
    entry.trace_id = trace_id_;
    entry.span_id = span_id_;
    entry.request_id = request_id_;
    entry.correlation_id = correlation_id_;
    entry.ip_address = ip_address_;
    entry.user_agent = user_agent_;

    return entry;
}

void EnterpriseLogger::process_log_entry(const LogEntry& entry) {
    if (entry.level < current_level_) {
        return;
    }

    if (!passes_filters(entry)) {
        return;
    }

    update_statistics(entry);

    if (async_logging_enabled_) {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (log_queue_.size() >= static_cast<size_t>(async_queue_size_)) {
            // Queue is full, drop the entry or write synchronously
            write_to_destinations(entry);
        } else {
            log_queue_.push(entry);
            queue_cv_.notify_one();
        }
    } else {
        write_to_destinations(entry);
    }
}

void EnterpriseLogger::async_logging_loop() {
    while (!shutdown_requested_) {
        std::unique_lock<std::mutex> lock(queue_mutex_);

        if (log_queue_.empty()) {
            queue_cv_.wait_for(lock, flush_interval_, [this] {
                return shutdown_requested_ || !log_queue_.empty();
            });
        }

        if (shutdown_requested_) {
            break;
        }

        if (!log_queue_.empty()) {
            const LogEntry& entry = log_queue_.front();
            write_to_destinations(entry);
            log_queue_.pop();
        }
    }

    // Process remaining entries
    flush();
}

void EnterpriseLogger::write_to_destinations(const LogEntry& entry) {
    for (const auto& destination : destinations_) {
        try {
            destination->write(entry);
        } catch (const std::exception& e) {
            std::cerr << "Failed to write to destination " << destination->get_destination_info()
                      << ": " << e.what() << std::endl;
        }
    }
}

bool EnterpriseLogger::passes_filters(const LogEntry& entry) const {
    for (const auto& filter : filters_) {
        if (!filter->should_log(entry)) {
            return false;
        }
    }
    return true;
}

void EnterpriseLogger::update_statistics(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    level_counts_[entry.level]++;
    category_counts_[entry.category]++;
    total_log_count_++;

    if (total_log_count_ == 1) {
        first_log_time_ = entry.timestamp;
    }
    last_log_time_ = entry.timestamp;
}

std::string EnterpriseLogger::generate_log_id() const {
    static std::atomic<uint64_t> counter{0};
    static std::string hostname = []() {
        char buffer[256];
        if (gethostname(buffer, sizeof(buffer)) == 0) {
            return std::string(buffer);
        }
        return "unknown";
    }();

    uint64_t count = counter++;
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << hostname << "-" << timestamp << "-" << std::hex << count;
    return ss.str();
}

std::string EnterpriseLogger::get_thread_id() const {
    std::stringstream ss;
    ss << std::this_thread::get_id();
    return ss.str();
}

std::string EnterpriseLogger::get_current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << "." << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

// LoggerManager implementation
LoggerManager& LoggerManager::instance() {
    static LoggerManager instance;
    return instance;
}

std::shared_ptr<EnterpriseLogger> LoggerManager::get_logger(const std::string& name) {
    std::lock_guard<std::mutex> lock(manager_mutex_);

    auto it = loggers_.find(name);
    if (it != loggers_.end()) {
        return it->second;
    }

    return create_logger(name);
}

std::shared_ptr<EnterpriseLogger> LoggerManager::create_logger(const std::string& name) {
    std::lock_guard<std::mutex> lock(manager_mutex_);

    auto logger = std::make_shared<EnterpriseLogger>(name);
    logger->set_level(default_level_);

    // Add global destinations
    for (const auto& destination : global_destinations_) {
        logger->add_destination(destination);
    }

    // Add global filters
    for (const auto& filter : global_filters_) {
        logger->add_filter(filter);
    }

    // Set global formatter if available
    if (global_formatter_) {
        logger->set_formatter(global_formatter_);
    }

    loggers_[name] = logger;
    return logger;
}

void LoggerManager::remove_logger(const std::string& name) {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    loggers_.erase(name);
}

std::vector<std::string> LoggerManager::get_logger_names() const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    std::vector<std::string> names;
    for (const auto& [name, logger] : loggers_) {
        names.push_back(name);
    }
    return names;
}

void LoggerManager::set_default_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    default_level_ = level;

    // Update existing loggers
    for (auto& [name, logger] : loggers_) {
        logger->set_level(level);
    }
}

void LoggerManager::add_global_destination(std::shared_ptr<LogDestination> destination) {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    global_destinations_.push_back(destination);

    // Add to existing loggers
    for (auto& [name, logger] : loggers_) {
        logger->add_destination(destination);
    }
}

void LoggerManager::add_global_filter(std::shared_ptr<LogFilter> filter) {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    global_filters_.push_back(filter);

    // Add to existing loggers
    for (auto& [name, logger] : loggers_) {
        logger->add_filter(filter);
    }
}

void LoggerManager::set_global_formatter(std::shared_ptr<LogFormatter> formatter) {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    global_formatter_ = formatter;

    // Set for existing loggers
    for (auto& [name, logger] : loggers_) {
        logger->set_formatter(formatter);
    }
}

void LoggerManager::configure_from_file(const std::string& config_file) {
    std::ifstream file(config_file);
    if (!file.is_open()) {
        std::cerr << "Failed to open logging configuration file: " << config_file << std::endl;
        return;
    }

    Json::Value config;
    Json::Reader reader;
    if (!reader.parse(file, config)) {
        std::cerr << "Failed to parse logging configuration file: " << config_file << std::endl;
        return;
    }

    configure_from_json(config);
}

void LoggerManager::configure_from_json(const Json::Value& config) {
    if (config.isMember("default_level")) {
        std::string level_str = config["default_level"].asString();
        if (level_str == "TRACE") set_default_level(LogLevel::TRACE);
        else if (level_str == "DEBUG") set_default_level(LogLevel::DEBUG);
        else if (level_str == "INFO") set_default_level(LogLevel::INFO);
        else if (level_str == "WARN") set_default_level(LogLevel::WARN);
        else if (level_str == "ERROR") set_default_level(LogLevel::ERROR);
        else if (level_str == "CRITICAL") set_default_level(LogLevel::CRITICAL);
        else if (level_str == "FATAL") set_default_level(LogLevel::FATAL);
        else if (level_str == "AUDIT") set_default_level(LogLevel::AUDIT);
    }

    if (config.isMember("destinations")) {
        for (const auto& dest_config : config["destinations"]) {
            std::string type = dest_config["type"].asString();
            std::shared_ptr<LogDestination> destination;

            if (type == "console") {
                destination = std::make_shared<ConsoleDestination>();
            } else if (type == "file") {
                destination = std::make_shared<FileDestination>(dest_config["filename"].asString());
            } else if (type == "syslog") {
                destination = std::make_shared<SyslogDestination>(
                    dest_config["host"].asString(), dest_config["port"].asInt());
            } else if (type == "json") {
                destination = std::make_shared<JsonDestination>(dest_config["output_path"].asString());
            } else if (type == "remote") {
                destination = std::make_shared<RemoteDestination>(
                    dest_config["endpoint_url"].asString(),
                    dest_config.get("api_key", "").asString());
            }

            if (destination) {
                destination->configure(dest_config);
                add_global_destination(destination);
            }
        }
    }

    if (config.isMember("filters")) {
        for (const auto& filter_config : config["filters"]) {
            std::string type = filter_config["type"].asString();
            std::shared_ptr<LogFilter> filter;

            if (type == "level") {
                std::string min_level = filter_config["min_level"].asString();
                std::string max_level = filter_config.get("max_level", "FATAL").asString();

                LogLevel min = LogLevel::INFO, max = LogLevel::FATAL;
                if (min_level == "TRACE") min = LogLevel::TRACE;
                else if (min_level == "DEBUG") min = LogLevel::DEBUG;
                else if (min_level == "INFO") min = LogLevel::INFO;
                else if (min_level == "WARN") min = LogLevel::WARN;
                else if (min_level == "ERROR") min = LogLevel::ERROR;
                else if (min_level == "CRITICAL") min = LogLevel::CRITICAL;
                else if (min_level == "FATAL") min = LogLevel::FATAL;
                else if (min_level == "AUDIT") min = LogLevel::AUDIT;

                if (max_level == "TRACE") max = LogLevel::TRACE;
                else if (max_level == "DEBUG") max = LogLevel::DEBUG;
                else if (max_level == "INFO") max = LogLevel::INFO;
                else if (max_level == "WARN") max = LogLevel::WARN;
                else if (max_level == "ERROR") max = LogLevel::ERROR;
                else if (max_level == "CRITICAL") max = LogLevel::CRITICAL;
                else if (max_level == "FATAL") max = LogLevel::FATAL;
                else if (max_level == "AUDIT") max = LogLevel::AUDIT;

                filter = std::make_shared<LevelFilter>(min, max);
            }

            if (filter) {
                add_global_filter(filter);
            }
        }
    }
}

void LoggerManager::flush_all_loggers() {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (auto& [name, logger] : loggers_) {
        logger->flush();
    }
}

void LoggerManager::rotate_all_logs() {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (auto& [name, logger] : loggers_) {
        logger->rotate_logs();
    }
}

void LoggerManager::shutdown_all_loggers() {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (auto& [name, logger] : loggers_) {
        logger->shutdown();
    }
}

bool LoggerManager::is_healthy() const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    return !loggers_.empty();
}

std::map<std::string, std::map<std::string, int>> LoggerManager::get_logger_statistics() const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    std::map<std::string, std::map<std::string, int>> stats;

    for (const auto& [name, logger] : loggers_) {
        std::map<std::string, int> logger_stats;

        auto level_counts = logger->get_log_level_counts();
        for (const auto& [level, count] : level_counts) {
            logger_stats["level_" + level_to_string(level)] = count;
        }

        auto category_counts = logger->get_log_category_counts();
        for (const auto& [category, count] : category_counts) {
            logger_stats["category_" + category_to_string(category)] = count;
        }

        logger_stats["total_count"] = logger->get_total_log_count();
        stats[name] = logger_stats;
    }

    return stats;
}

std::string LoggerManager::get_system_status() const {
    std::lock_guard<std::mutex> lock(manager_mutex_);

    Json::Value status;
    status["system"] = "turbo-snail-logging";
    status["version"] = "1.0.0";
    status["status"] = is_healthy() ? "healthy" : "unhealthy";
    status["logger_count"] = static_cast<int>(loggers_.size());
    status["destination_count"] = static_cast<int>(global_destinations_.size());
    status["filter_count"] = static_cast<int>(global_filters_.size());

    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = "  ";
    return Json::writeString(builder, status);
}

LoggerManager::LoggerManager()
    : default_level_(LogLevel::INFO), global_formatter_(std::make_shared<PlainTextFormatter>()) {}

LoggerManager::~LoggerManager() {
    shutdown_all_loggers();
}

// Stack trace implementation
std::string get_stack_trace(int skip_frames) {
#ifdef _WIN32
    // Windows stack trace implementation would go here
    return "Stack trace not implemented on Windows";
#else
    // Linux/Unix stack trace implementation
    void* callstack[128];
    int frames = backtrace(callstack, 128);
    char** strs = backtrace_symbols(callstack, frames);

    std::stringstream ss;
    for (int i = skip_frames; i < frames; ++i) {
        ss << strs[i] << std::endl;
    }

    free(strs);
    return ss.str();
#endif
}

} // namespace logging
} // namespace enterprise
} // namespace turbo_snail