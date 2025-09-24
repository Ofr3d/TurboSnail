#include "audit_logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <regex>
#include <chrono>
#include <thread>
#include <map>
#include <random>
#include <filesystem>

namespace turbo_snail {
namespace enterprise {

namespace {
    std::string generate_uuid() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        static const char* hex_chars = "0123456789abcdef";

        std::string uuid;
        for (int i = 0; i < 36; ++i) {
            if (i == 8 || i == 13 || i == 18 || i == 23) {
                uuid += "-";
            } else {
                uuid += hex_chars[dis(gen)];
            }
        }
        return uuid;
    }

    std::string get_timestamp_string(std::chrono::system_clock::time_point tp) {
        auto time_t = std::chrono::system_clock::to_time_t(tp);
        std::tm tm = *std::localtime(&time_t);
        std::ostringstream oss;
        oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    bool is_pii_field(const std::string& field_name) {
        static const std::vector<std::string> pii_fields = {
            "email", "password", "ssn", "credit_card", "phone", "address",
            "name", "username", "user_id", "personal", "private", "confidential"
        };

        std::string lower_field = field_name;
        std::transform(lower_field.begin(), lower_field.end(), lower_field.begin(), ::tolower);

        for (const auto& pii_field : pii_fields) {
            if (lower_field.find(pii_field) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    std::string anonymize_value(const std::string& value) {
        if (value.length() <= 4) {
            return "****";
        }
        return value.substr(0, 2) + std::string(value.length() - 4, '*') + value.substr(value.length() - 2);
    }
}

// AuditLoggingSystem implementation
struct AuditLoggingSystem::Impl {
    AuditConfig config;
    bool initialized = false;

    std::vector<AuditLogEntry> log_entries;
    std::map<std::string, DataSubjectRequest> subject_requests;

    std::atomic<bool> should_stop{false};
    std::thread flush_thread;
    std::thread cleanup_thread;

    mutable std::mutex logs_mutex;
    mutable std::mutex requests_mutex;
    mutable std::mutex flush_mutex;
    std::condition_variable flush_cv;

    std::function<void(const AuditLogEntry&)> security_alert_callback;
    std::function<void(const ComplianceReport&)> compliance_alert_callback;

    std::chrono::system_clock::time_point last_cleanup;
    size_t total_entries_processed = 0;
};

AuditLoggingSystem::AuditLoggingSystem(const AuditConfig& config)
    : pimpl_(std::make_unique<Impl>()) {
    pimpl_->config = config;
}

AuditLoggingSystem::~AuditLoggingSystem() {
    shutdown();
}

bool AuditLoggingSystem::initialize() {
    if (pimpl_->initialized) {
        return false;
    }

    // Create log directory if it doesn't exist
    std::filesystem::create_directories("audit_logs");

    // Start background threads
    pimpl_->should_stop = false;
    if (pimpl_->config.enable_async_logging) {
        pimpl_->flush_thread = std::thread(&AuditLoggingSystem::flush_thread_func, this);
    }
    pimpl_->cleanup_thread = std::thread(&AuditLoggingSystem::cleanup_thread_func, this);

    pimpl_->initialized = true;
    pimpl_->last_cleanup = std::chrono::system_clock::now();

    // Log system startup
    AuditLogEntry startup_entry;
    startup_entry.entry_id = generate_uuid();
    startup_entry.level = AuditLogEntry::Level::INFO;
    startup_entry.category = AuditLogEntry::Category::SYSTEM;
    startup_entry.message = "Audit logging system initialized";
    startup_entry.timestamp = std::chrono::system_clock::now();
    startup_entry.received_at = std::chrono::system_clock::now();

    log_audit_event(startup_entry);
    return true;
}

void AuditLoggingSystem::shutdown() {
    if (!pimpl_->initialized) {
        return;
    }

    pimpl_->should_stop = true;
    pimpl_->flush_cv.notify_all();

    if (pimpl_->flush_thread.joinable()) {
        pimpl_->flush_thread.join();
    }
    if (pimpl_->cleanup_thread.joinable()) {
        pimpl_->cleanup_thread.join();
    }

    // Flush remaining logs
    async_flush_logs();

    pimpl_->initialized = false;
}

bool AuditLoggingSystem::is_initialized() const {
    return pimpl_->initialized;
}

// Core logging functions
void AuditLoggingSystem::log_audit_event(const AuditLogEntry& entry) {
    if (!pimpl_->initialized) {
        return;
    }

    AuditLogEntry processed_entry = entry;
    processed_entry.received_at = std::chrono::system_clock::now();

    // Generate entry ID if not provided
    if (processed_entry.entry_id.empty()) {
        processed_entry.entry_id = generate_uuid();
    }

    // Process the entry (anonymization, validation)
    process_log_entry(processed_entry);

    // Add to logs
    {
        std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);
        pimpl_->log_entries.push_back(processed_entry);
        pimpl_->total_entries_processed++;

        // Check queue size and flush if needed
        if (pimpl_->log_entries.size() >= pimpl_->config.max_queue_size) {
            async_flush_logs();
        }
    }

    // Check for security violations
    check_security_violations(processed_entry);

    // Trigger async flush if enabled
    if (pimpl_->config.enable_async_logging) {
        pimpl_->flush_cv.notify_one();
    } else {
        async_flush_logs();
    }
}

void AuditLoggingSystem::log_event(Level level, Category category, const std::string& message,
                                  const std::string& tenant_id, const std::string& user_id,
                                  const std::map<std::string, std::string>& metadata) {
    AuditLogEntry entry;
    entry.level = level;
    entry.category = category;
    entry.message = message;
    entry.tenant_id = tenant_id;
    entry.user_id = user_id;
    entry.metadata = metadata;
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

// Convenience methods
void AuditLoggingSystem::log_authentication(const std::string& username, bool success,
                                           const std::string& ip_address, const std::string& session_id) {
    AuditLogEntry entry;
    entry.level = success ? AuditLogEntry::Level::INFO : AuditLogEntry::Level::WARNING;
    entry.category = AuditLogEntry::Category::AUTHENTICATION;
    entry.message = success ? "User authentication successful" : "User authentication failed";
    entry.metadata["username"] = username;
    entry.metadata["success"] = success ? "true" : "false";
    entry.ip_address = ip_address;
    entry.session_id = session_id;
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

void AuditLoggingSystem::log_authorization(const std::string& user_id, const std::string& permission,
                                          bool granted, const std::string& resource) {
    AuditLogEntry entry;
    entry.level = granted ? AuditLogEntry::Level::INFO : AuditLogEntry::Level::WARNING;
    entry.category = AuditLogEntry::Category::AUTHORIZATION;
    entry.message = granted ? "Permission granted" : "Permission denied";
    entry.user_id = user_id;
    entry.metadata["permission"] = permission;
    entry.metadata["granted"] = granted ? "true" : "false";
    if (!resource.empty()) {
        entry.metadata["resource"] = resource;
    }
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

void AuditLoggingSystem::log_data_access(const std::string& user_id, const std::string& data_type,
                                         const std::string& action, const std::string& tenant_id) {
    AuditLogEntry entry;
    entry.level = AuditLogEntry::Level::INFO;
    entry.category = AuditLogEntry::Category::DATA_ACCESS;
    entry.message = "Data access event";
    entry.user_id = user_id;
    entry.tenant_id = tenant_id;
    entry.metadata["data_type"] = data_type;
    entry.metadata["action"] = action;
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

void AuditLoggingSystem::log_security_event(const std::string& event_type, const std::string& description,
                                           const std::string& severity, const std::string& tenant_id) {
    AuditLogEntry entry;
    entry.level = (severity == "critical" || severity == "emergency") ?
                 AuditLogEntry::Level::CRITICAL : AuditLogEntry::Level::SECURITY;
    entry.category = AuditLogEntry::Category::SECURITY;
    entry.message = description;
    entry.tenant_id = tenant_id;
    entry.metadata["event_type"] = event_type;
    entry.metadata["severity"] = severity;
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

// GDPR compliance
std::string AuditLoggingSystem::create_data_subject_request(DataSubjectRequest::Type type,
                                                           const std::string& subject_id,
                                                           const std::string& tenant_id,
                                                           const std::string& requested_by) {
    DataSubjectRequest request;
    request.request_id = generate_uuid();
    request.request_type = type;
    request.subject_id = subject_id;
    request.tenant_id = tenant_id;
    request.requested_by = requested_by;
    request.requested_at = std::chrono::system_clock::now();
    request.status = "PENDING";

    // Set deadline (usually 30 days for GDPR)
    request.deadline = std::chrono::system_clock::now() + std::chrono::hours(24 * 30);

    {
        std::lock_guard<std::mutex> lock(pimpl_->requests_mutex);
        pimpl_->subject_requests[request.request_id] = request;
    }

    // Log the request
    AuditLogEntry entry;
    entry.level = AuditLogEntry::Level::INFO;
    entry.category = AuditLogEntry::Category::COMPLIANCE;
    entry.message = "Data subject request created";
    entry.tenant_id = tenant_id;
    entry.metadata["request_type"] = request_type_to_string(type);
    entry.metadata["subject_id"] = subject_id;
    entry.metadata["request_id"] = request.request_id;
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);

    return request.request_id;
}

std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::get_subject_data(const std::string& subject_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    std::vector<AuditLogEntry> result;
    for (const auto& entry : pimpl_->log_entries) {
        if (entry.user_id == subject_id || entry.metadata.find("subject_id") != entry.metadata.end()) {
            result.push_back(entry);
        }
    }

    return result;
}

bool AuditLoggingSystem::anonymize_subject_data(const std::string& subject_id) {
    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    bool found = false;
    for (auto& entry : pimpl_->log_entries) {
        if (entry.user_id == subject_id) {
            anonymize_pii_data(entry);
            found = true;
        }
    }

    if (found) {
        AuditLogEntry log_entry;
        log_entry.level = AuditLogEntry::Level::INFO;
        log_entry.category = AuditLogEntry::Category::COMPLIANCE;
        log_entry.message = "Subject data anonymized";
        log_entry.metadata["subject_id"] = subject_id;
        log_entry.timestamp = std::chrono::system_clock::now();

        log_audit_event(log_entry);
    }

    return found;
}

bool AuditLoggingSystem::delete_subject_data(const std::string& subject_id, const std::string& legal_basis) {
    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    size_t original_size = pimpl_->log_entries.size();
    pimpl_->log_entries.erase(
        std::remove_if(pimpl_->log_entries.begin(), pimpl_->log_entries.end(),
            [&subject_id](const AuditLogEntry& entry) {
                return entry.user_id == subject_id;
            }),
        pimpl_->log_entries.end());

    bool deleted = (pimpl_->log_entries.size() < original_size);

    if (deleted) {
        AuditLogEntry log_entry;
        log_entry.level = AuditLogEntry::Level::INFO;
        log_entry.category = AuditLogEntry::Category::COMPLIANCE;
        log_entry.message = "Subject data deleted";
        log_entry.metadata["subject_id"] = subject_id;
        log_entry.metadata["legal_basis"] = legal_basis;
        log_entry.timestamp = std::chrono::system_clock::now();

        log_audit_event(log_entry);
    }

    return deleted;
}

// Compliance reporting
AuditLoggingSystem::ComplianceReport AuditLoggingSystem::generate_compliance_report(
    ComplianceReport::Standard standard,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) {

    ComplianceReport report;
    report.standard = standard;
    report.report_id = generate_uuid();
    report.report_period_start = start;
    report.report_period_end = end;

    // Get relevant log entries for the period
    auto relevant_entries = query_logs("", start, end);
    report.total_entries_analyzed = relevant_entries.size();

    // Validate based on standard
    switch (standard) {
        case ComplianceReport::Standard::GDPR:
            validate_gdpr_compliance(report, start, end);
            break;
        case ComplianceReport::Standard::SOC2:
            validate_soc2_compliance(report, start, end);
            break;
        default:
            validate_general_compliance(report, start, end);
            break;
    }

    return report;
}

std::vector<AuditLoggingSystem::ComplianceReport> AuditLoggingSystem::generate_all_compliance_reports(
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) {

    std::vector<ComplianceReport> reports;

    // Generate reports for all enabled standards
    if (pimpl_->config.enable_gdpr_compliance) {
        reports.push_back(generate_compliance_report(ComplianceReport::Standard::GDPR, start, end));
    }
    if (pimpl_->config.enable_soc2_compliance) {
        reports.push_back(generate_compliance_report(ComplianceReport::Standard::SOC2, start, end));
    }
    if (pimpl_->config.enable_hipaa_compliance) {
        reports.push_back(generate_compliance_report(ComplianceReport::Standard::HIPAA, start, end));
    }
    if (pimpl_->config.enable_iso27001_compliance) {
        reports.push_back(generate_compliance_report(ComplianceReport::Standard::ISO27001, start, end));
    }

    return reports;
}

// Query and search
std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::query_logs(
    const std::string& query,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    std::vector<AuditLogEntry> result;
    for (const auto& entry : pimpl_->log_entries) {
        if (entry.timestamp >= start && entry.timestamp <= end) {
            if (query.empty() ||
                entry.message.find(query) != std::string::npos ||
                entry.user_id.find(query) != std::string::npos ||
                entry.tenant_id.find(query) != std::string::npos) {
                result.push_back(entry);
            }
        }
    }

    return result;
}

std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::get_logs_by_category(
    Category category,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    std::vector<AuditLogEntry> result;
    for (const auto& entry : pimpl_->log_entries) {
        if (entry.category == category && entry.timestamp >= start && entry.timestamp <= end) {
            result.push_back(entry);
        }
    }

    return result;
}

std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::get_logs_by_level(
    Level level,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    std::vector<AuditLogEntry> result;
    for (const auto& entry : pimpl_->log_entries) {
        if (entry.level == level && entry.timestamp >= start && entry.timestamp <= end) {
            result.push_back(entry);
        }
    }

    return result;
}

std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::get_logs_by_tenant(
    const std::string& tenant_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    std::vector<AuditLogEntry> result;
    for (const auto& entry : pimpl_->log_entries) {
        if (entry.tenant_id == tenant_id && entry.timestamp >= start && entry.timestamp <= end) {
            result.push_back(entry);
        }
    }

    return result;
}

// Data management
bool AuditLoggingSystem::export_logs(const std::string& filepath,
                                    std::chrono::system_clock::time_point start,
                                    std::chrono::system_clock::time_point end,
                                    const std::string& format) {
    auto entries = query_logs("", start, end);

    if (format == "json") {
        return write_logs_to_file(entries, filepath);
    } else if (format == "csv") {
        return write_logs_to_csv(entries, filepath);
    }

    return false;
}

bool AuditLoggingSystem::import_logs(const std::string& filepath) {
    auto entries = read_logs_from_file(filepath);

    {
        std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);
        pimpl_->log_entries.insert(pimpl_->log_entries.end(), entries.begin(), entries.end());
    }

    return true;
}

bool AuditLoggingSystem::cleanup_old_logs() {
    auto cutoff = std::chrono::system_clock::now() - pimpl_->config.retention_period;

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    size_t original_size = pimpl_->log_entries.size();
    pimpl_->log_entries.erase(
        std::remove_if(pimpl_->log_entries.begin(), pimpl_->log_entries.end(),
            [cutoff](const AuditLogEntry& entry) {
                return entry.timestamp < cutoff;
            }),
        pimpl_->log_entries.end());

    bool cleaned = (pimpl_->log_entries.size() < original_size);

    if (cleaned) {
        pimpl_->last_cleanup = std::chrono::system_clock::now();

        // Log the cleanup
        AuditLogEntry cleanup_entry;
        cleanup_entry.level = AuditLogEntry::Level::INFO;
        cleanup_entry.category = AuditLogEntry::Category::SYSTEM;
        cleanup_entry.message = "Old audit logs cleaned up";
        cleanup_entry.metadata["entries_removed"] = std::to_string(original_size - pimpl_->log_entries.size());
        cleanup_entry.timestamp = std::chrono::system_clock::now();

        log_audit_event(cleanup_entry);
    }

    return cleaned;
}

bool AuditLoggingSystem::backup_logs(const std::string& backup_path) {
    auto now = std::chrono::system_clock::now();
    std::string timestamp = get_timestamp_string(now);
    std::string filename = "audit_backup_" + timestamp + ".json";
    std::string full_path = backup_path + "/" + filename;

    return export_logs(full_path, std::chrono::system_clock::time_point{}, now);
}

bool AuditLoggingSystem::restore_logs(const std::string& backup_path) {
    return import_logs(backup_path);
}

// Configuration
void AuditLoggingSystem::update_config(const AuditConfig& config) {
    AuditConfig old_config = pimpl_->config;
    pimpl_->config = config;

    // Log configuration change
    AuditLogEntry entry;
    entry.level = AuditLogEntry::Level::INFO;
    entry.category = AuditLogEntry::Category::CONFIGURATION;
    entry.message = "Audit logging configuration updated";
    entry.timestamp = std::chrono::system_clock::now();

    log_audit_event(entry);
}

AuditLoggingSystem::AuditConfig AuditLoggingSystem::get_config() const {
    return pimpl_->config;
}

// Statistics and monitoring
AuditLoggingSystem::LogStatistics AuditLoggingSystem::get_statistics() const {
    LogStatistics stats;

    std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);

    stats.total_entries = pimpl_->log_entries.size();

    // Count by level
    for (const auto& entry : pimpl_->log_entries) {
        stats.entries_by_level[static_cast<int>(entry.level)]++;
        stats.entries_by_category[static_cast<int>(entry.category)]++;

        if (stats.oldest_entry == std::chrono::system_clock::time_point{} || entry.timestamp < stats.oldest_entry) {
            stats.oldest_entry = entry.timestamp;
        }
        if (stats.newest_entry == std::chrono::system_clock::time_point{} || entry.timestamp > stats.newest_entry) {
            stats.newest_entry = entry.timestamp;
        }
    }

    // Calculate storage usage (rough estimate)
    stats.storage_used_mb = (stats.total_entries * 1024) / (1024 * 1024); // Assume 1KB per entry
    stats.cleanup_runs = pimpl_->total_entries_processed / 1000; // Rough estimate
    stats.last_cleanup = pimpl_->last_cleanup;

    return stats;
}

std::vector<AuditLoggingSystem::DataSubjectRequest> AuditLoggingSystem::get_pending_requests() const {
    std::lock_guard<std::mutex> lock(pimpl_->requests_mutex);

    std::vector<DataSubjectRequest> result;
    for (const auto& [request_id, request] : pimpl_->subject_requests) {
        if (request.status == "PENDING") {
            result.push_back(request);
        }
    }

    return result;
}

// Alert system
void AuditLoggingSystem::set_security_alert_callback(std::function<void(const AuditLogEntry&)> callback) {
    pimpl_->security_alert_callback = callback;
}

void AuditLoggingSystem::set_compliance_alert_callback(std::function<void(const ComplianceReport&)> callback) {
    pimpl_->compliance_alert_callback = callback;
}

// Internal helper functions
void AuditLoggingSystem::flush_thread_func() {
    while (!pimpl_->should_stop) {
        std::unique_lock<std::mutex> lock(pimpl_->flush_mutex);
        pimpl_->flush_cv.wait_for(lock, std::chrono::seconds(pimpl_->config.flush_interval_seconds));

        if (!pimpl_->should_stop) {
            async_flush_logs();
        }
    }
}

void AuditLoggingSystem::cleanup_thread_func() {
    while (!pimpl_->should_stop) {
        std::this_thread::sleep_for(std::chrono::hours(1)); // Check every hour
        cleanup_old_logs();
        check_compliance_violations();
    }
}

void AuditLoggingSystem::async_flush_logs() {
    std::vector<AuditLogEntry> entries_to_flush;

    {
        std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);
        if (pimpl_->log_entries.empty()) {
            return;
        }

        entries_to_flush = pimpl_->log_entries;
        pimpl_->log_entries.clear();
    }

    // Write to file
    auto now = std::chrono::system_clock::now();
    std::string filename = get_log_file_path(now);

    if (!write_logs_to_file(entries_to_flush, filename)) {
        // If write fails, put entries back in the queue
        std::lock_guard<std::mutex> lock(pimpl_->logs_mutex);
        pimpl_->log_entries.insert(pimpl_->log_entries.begin(), entries_to_flush.begin(), entries_to_flush.end());
    }
}

void AuditLoggingSystem::process_log_entry(AuditLogEntry& entry) {
    // Anonymize PII data if enabled
    if (pimpl_->config.enable_data_anonymization) {
        anonymize_pii_data(entry);
    }

    // Check if this is PII data
    entry.is_pii_data = false;
    for (const auto& [key, value] : entry.metadata) {
        if (is_pii_field(key)) {
            entry.is_pii_data = true;
            break;
        }
    }

    if (entry.is_pii_data && pimpl_->config.enable_gdpr_compliance) {
        entry.legal_basis = "Legitimate Interest";
        entry.data_retention_policy = "Standard Retention";
    }
}

void AuditLoggingSystem::anonymize_pii_data(AuditLogEntry& entry) const {
    if (!pimpl_->config.log_sensitive_data) {
        // Anonymize user_id if it's PII
        if (!entry.user_id.empty()) {
            entry.user_id = anonymize_value(entry.user_id);
        }

        // Anonymize PII metadata
        for (auto& [key, value] : entry.metadata) {
            if (is_sensitive_field(key)) {
                entry.metadata[key] = "REDACTED";
            }
        }
    }
}

bool AuditLoggingSystem::is_sensitive_field(const std::string& field_name) const {
    return std::find(pimpl_->config.sensitive_fields.begin(), pimpl_->config.sensitive_fields.end(), field_name) !=
           pimpl_->config.sensitive_fields.end();
}

std::string AuditLoggingSystem::generate_entry_id() const {
    return generate_uuid();
}

// Compliance validation functions
void AuditLoggingSystem::validate_gdpr_compliance(ComplianceReport& report,
                                                 std::chrono::system_clock::time_point start,
                                                 std::chrono::system_clock::time_point end) {
    auto entries = query_logs("", start, end);

    // Check for data access logging
    bool has_data_access_logging = false;
    for (const auto& entry : entries) {
        if (entry.category == AuditLogEntry::Category::DATA_ACCESS) {
            has_data_access_logging = true;
            break;
        }
    }

    if (!has_data_access_logging) {
        report.violations.push_back("Missing data access logging");
        report.violation_counts["GDPR_DATA_ACCESS"]++;
    }

    // Check for consent logging
    bool has_consent_logging = false;
    for (const auto& entry : entries) {
        if (entry.metadata.find("consent") != entry.metadata.end()) {
            has_consent_logging = true;
            break;
        }
    }

    if (!has_consent_logging) {
        report.violations.push_back("Missing consent logging");
        report.violation_counts["GDPR_CONSENT"]++;
    }

    // Calculate compliance score
    if (report.violations.empty()) {
        report.compliance_score = 100.0;
    } else {
        report.compliance_score = std::max(0.0, 100.0 - (report.violations.size() * 10.0));
    }
}

void AuditLoggingSystem::validate_soc2_compliance(ComplianceReport& report,
                                                std::chrono::system_clock::time_point start,
                                                std::chrono::system_clock::time_point end) {
    auto entries = query_logs("", start, end);

    // Check for security event logging
    bool has_security_logging = false;
    for (const auto& entry : entries) {
        if (entry.category == AuditLogEntry::Category::SECURITY) {
            has_security_logging = true;
            break;
        }
    }

    if (!has_security_logging) {
        report.violations.push_back("Missing security event logging");
        report.violation_counts["SOC2_SECURITY"]++;
    }

    // Check for change logging
    bool has_change_logging = false;
    for (const auto& entry : entries) {
        if (entry.category == AuditLogEntry::Category::CONFIGURATION) {
            has_change_logging = true;
            break;
        }
    }

    if (!has_change_logging) {
        report.violations.push_back("Missing change logging");
        report.violation_counts["SOC2_CHANGE"]++;
    }

    // Calculate compliance score
    if (report.violations.empty()) {
        report.compliance_score = 100.0;
    } else {
        report.compliance_score = std::max(0.0, 100.0 - (report.violations.size() * 15.0));
    }
}

void AuditLoggingSystem::validate_general_compliance(ComplianceReport& report,
                                                   std::chrono::system_clock::time_point start,
                                                   std::chrono::system_clock::time_point end) {
    auto entries = query_logs("", start, end);

    // General validation checks
    if (entries.empty()) {
        report.violations.push_back("No audit logs found for period");
        report.violation_counts["NO_LOGS"]++;
    }

    // Check for critical events
    bool has_critical_events = false;
    for (const auto& entry : entries) {
        if (entry.level == AuditLogEntry::Level::CRITICAL) {
            has_critical_events = true;
            report.critical_violations++;
        }
    }

    if (has_critical_events) {
        report.violations.push_back("Critical events detected");
        report.violation_counts["CRITICAL_EVENTS"]++;
    }

    // Calculate compliance score
    if (report.violations.empty()) {
        report.compliance_score = 100.0;
    } else {
        report.compliance_score = std::max(0.0, 100.0 - (report.violations.size() * 5.0) - (report.critical_violations * 20.0));
    }
}

// Storage management functions
std::string AuditLoggingSystem::get_log_file_path(std::chrono::system_clock::time_point timestamp) const {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::localtime(&time_t);
    std::ostringstream oss;
    oss << "audit_logs/audit_" << std::put_time(&tm, "%Y%m%d_%H%M%S") << ".json";
    return oss.str();
}

bool AuditLoggingSystem::write_logs_to_file(const std::vector<AuditLogEntry>& entries,
                                          const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        file << "[\n";
        for (size_t i = 0; i < entries.size(); ++i) {
            if (i > 0) file << ",\n";
            file << "  " << entries[i];
        }
        file << "\n]";

        file.close();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool AuditLoggingSystem::write_logs_to_csv(const std::vector<AuditLogEntry>& entries,
                                          const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        // Write CSV header
        file << "Timestamp,Level,Category,Message,TenantID,UserID,IPAddress,SessionID\n";

        // Write entries
        for (const auto& entry : entries) {
            file << get_timestamp_string(entry.timestamp) << ","
                 << level_to_string(entry.level) << ","
                 << category_to_string(entry.category) << ","
                 << "\"" << entry.message << "\","
                 << entry.tenant_id << ","
                 << entry.user_id << ","
                 << entry.ip_address << ","
                 << entry.session_id << "\n";
        }

        file.close();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<AuditLoggingSystem::AuditLogEntry> AuditLoggingSystem::read_logs_from_file(const std::string& filepath) const {
    std::vector<AuditLogEntry> entries;

    try {
        std::ifstream file(filepath);
        if (!file.is_open()) {
            return entries;
        }

        // Simple JSON parsing (in production, use a proper JSON library)
        std::string line;
        while (std::getline(file, line)) {
            // Skip bracket lines
            if (line == "[" || line == "]") continue;

            // Remove leading/trailing whitespace and comma
            line.erase(0, line.find_first_not_of(" \t\n\r,"));
            line.erase(line.find_last_not_of(" \t\n\r,") + 1);

            if (!line.empty()) {
                // Parse the entry (simplified)
                AuditLogEntry entry;
                // In a real implementation, proper JSON parsing would be done here
                entry.entry_id = generate_uuid();
                entry.message = "Imported from file";
                entry.timestamp = std::chrono::system_clock::now();

                entries.push_back(entry);
            }
        }

        file.close();
    } catch (const std::exception&) {
        // Log error but continue
    }

    return entries;
}

bool AuditLoggingSystem::rotate_log_file() {
    // Simple log rotation logic
    return true;
}

// Alert generation functions
void AuditLoggingSystem::check_security_violations(const AuditLogEntry& entry) {
    // Check for repeated failed authentications
    if (entry.category == AuditLogEntry::Category::AUTHENTICATION &&
        entry.metadata.find("success") != entry.metadata.end() &&
        entry.metadata.at("success") == "false") {

        // Count recent failed attempts for this IP/user
        auto recent_failures = query_logs("", std::chrono::system_clock::now() - std::chrono::minutes(5), std::chrono::system_clock::now());

        int failed_count = 0;
        for (const auto& failure : recent_failures) {
            if (failure.category == AuditLogEntry::Category::AUTHENTICATION &&
                failure.metadata.find("success") != failure.metadata.end() &&
                failure.metadata.at("success") == "false") {
                failed_count++;
            }
        }

        if (failed_count >= 5) { // Threshold for suspicious activity
            trigger_security_alert(entry);
        }
    }

    // Check for unauthorized access attempts
    if (entry.category == AuditLogEntry::Category::AUTHORIZATION &&
        entry.metadata.find("granted") != entry.metadata.end() &&
        entry.metadata.at("granted") == "false") {

        trigger_security_alert(entry);
    }

    // Check for critical security events
    if (entry.level == AuditLogEntry::Level::CRITICAL &&
        entry.category == AuditLogEntry::Category::SECURITY) {

        trigger_security_alert(entry);
    }
}

void AuditLoggingSystem::check_compliance_violations() {
    // Generate periodic compliance reports
    auto now = std::chrono::system_clock::now();
    auto start = now - std::chrono::hours(24); // Check last 24 hours

    if (pimpl_->config.enable_gdpr_compliance) {
        auto report = generate_compliance_report(ComplianceReport::Standard::GDPR, start, now);
        if (report.compliance_score < 80.0) { // Below 80% compliance
            trigger_compliance_alert(report);
        }
    }

    if (pimpl_->config.enable_soc2_compliance) {
        auto report = generate_compliance_report(ComplianceReport::Standard::SOC2, start, now);
        if (report.compliance_score < 80.0) { // Below 80% compliance
            trigger_compliance_alert(report);
        }
    }
}

void AuditLoggingSystem::trigger_security_alert(const AuditLogEntry& entry) {
    if (pimpl_->security_alert_callback) {
        pimpl_->security_alert_callback(entry);
    }
}

void AuditLoggingSystem::trigger_compliance_alert(const ComplianceReport& report) {
    if (pimpl_->compliance_alert_callback) {
        pimpl_->compliance_alert_callback(report);
    }
}

// Helper function implementations
std::string level_to_string(AuditLoggingSystem::AuditLogEntry::Level level) {
    switch (level) {
        case AuditLoggingSystem::AuditLogEntry::Level::DEBUG: return "DEBUG";
        case AuditLoggingSystem::AuditLogEntry::Level::INFO: return "INFO";
        case AuditLoggingSystem::AuditLogEntry::Level::WARNING: return "WARNING";
        case AuditLoggingSystem::AuditLogEntry::Level::ERROR: return "ERROR";
        case AuditLoggingSystem::AuditLogEntry::Level::CRITICAL: return "CRITICAL";
        case AuditLoggingSystem::AuditLogEntry::Level::SECURITY: return "SECURITY";
        default: return "UNKNOWN";
    }
}

AuditLoggingSystem::AuditLogEntry::Level string_to_level(const std::string& str) {
    if (str == "DEBUG") return AuditLoggingSystem::AuditLogEntry::Level::DEBUG;
    if (str == "INFO") return AuditLoggingSystem::AuditLogEntry::Level::INFO;
    if (str == "WARNING") return AuditLoggingSystem::AuditLogEntry::Level::WARNING;
    if (str == "ERROR") return AuditLoggingSystem::AuditLogEntry::Level::ERROR;
    if (str == "CRITICAL") return AuditLoggingSystem::AuditLogEntry::Level::CRITICAL;
    if (str == "SECURITY") return AuditLoggingSystem::AuditLogEntry::Level::SECURITY;
    return AuditLoggingSystem::AuditLogEntry::Level::INFO;
}

std::string category_to_string(AuditLoggingSystem::AuditLogEntry::Category category) {
    switch (category) {
        case AuditLoggingSystem::AuditLogEntry::Category::AUTHENTICATION: return "AUTHENTICATION";
        case AuditLoggingSystem::AuditLogEntry::Category::AUTHORIZATION: return "AUTHORIZATION";
        case AuditLoggingSystem::AuditLogEntry::Category::DATA_ACCESS: return "DATA_ACCESS";
        case AuditLoggingSystem::AuditLogEntry::Category::CONFIGURATION: return "CONFIGURATION";
        case AuditLoggingSystem::AuditLogEntry::Category::SECURITY: return "SECURITY";
        case AuditLoggingSystem::AuditLogEntry::Category::PERFORMANCE: return "PERFORMANCE";
        case AuditLoggingSystem::AuditLogEntry::Category::COMPLIANCE: return "COMPLIANCE";
        case AuditLoggingSystem::AuditLogEntry::Category::USER_ACTIVITY: return "USER_ACTIVITY";
        case AuditLoggingSystem::AuditLogEntry::Category::SYSTEM: return "SYSTEM";
        case AuditLoggingSystem::AuditLogEntry::Category::API: return "API";
        default: return "UNKNOWN";
    }
}

AuditLoggingSystem::AuditLogEntry::Category string_to_category(const std::string& str) {
    if (str == "AUTHENTICATION") return AuditLoggingSystem::AuditLogEntry::Category::AUTHENTICATION;
    if (str == "AUTHORIZATION") return AuditLoggingSystem::AuditLogEntry::Category::AUTHORIZATION;
    if (str == "DATA_ACCESS") return AuditLoggingSystem::AuditLogEntry::Category::DATA_ACCESS;
    if (str == "CONFIGURATION") return AuditLoggingSystem::AuditLogEntry::Category::CONFIGURATION;
    if (str == "SECURITY") return AuditLoggingSystem::AuditLogEntry::Category::SECURITY;
    if (str == "PERFORMANCE") return AuditLoggingSystem::AuditLogEntry::Category::PERFORMANCE;
    if (str == "COMPLIANCE") return AuditLoggingSystem::AuditLogEntry::Category::COMPLIANCE;
    if (str == "USER_ACTIVITY") return AuditLoggingSystem::AuditLogEntry::Category::USER_ACTIVITY;
    if (str == "SYSTEM") return AuditLoggingSystem::AuditLogEntry::Category::SYSTEM;
    if (str == "API") return AuditLoggingSystem::AuditLogEntry::Category::API;
    return AuditLoggingSystem::AuditLogEntry::Category::SYSTEM;
}

std::string standard_to_string(AuditLoggingSystem::ComplianceReport::Standard standard) {
    switch (standard) {
        case AuditLoggingSystem::ComplianceReport::Standard::GDPR: return "GDPR";
        case AuditLoggingSystem::ComplianceReport::Standard::SOC2: return "SOC2";
        case AuditLoggingSystem::ComplianceReport::Standard::HIPAA: return "HIPAA";
        case AuditLoggingSystem::ComplianceReport::Standard::ISO27001: return "ISO27001";
        case AuditLoggingSystem::ComplianceReport::Standard::PCI_DSS: return "PCI_DSS";
        case AuditLoggingSystem::ComplianceReport::Standard::CUSTOM: return "CUSTOM";
        default: return "UNKNOWN";
    }
}

AuditLoggingSystem::ComplianceReport::Standard string_to_standard(const std::string& str) {
    if (str == "GDPR") return AuditLoggingSystem::ComplianceReport::Standard::GDPR;
    if (str == "SOC2") return AuditLoggingSystem::ComplianceReport::Standard::SOC2;
    if (str == "HIPAA") return AuditLoggingSystem::ComplianceReport::Standard::HIPAA;
    if (str == "ISO27001") return AuditLoggingSystem::ComplianceReport::Standard::ISO27001;
    if (str == "PCI_DSS") return AuditLoggingSystem::ComplianceReport::Standard::PCI_DSS;
    if (str == "CUSTOM") return AuditLoggingSystem::ComplianceReport::Standard::CUSTOM;
    return AuditLoggingSystem::ComplianceReport::Standard::CUSTOM;
}

std::string request_type_to_string(AuditLoggingSystem::DataSubjectRequest::Type type) {
    switch (type) {
        case AuditLoggingSystem::DataSubjectRequest::Type::ACCESS_REQUEST: return "ACCESS_REQUEST";
        case AuditLoggingSystem::DataSubjectRequest::Type::ERASURE_REQUEST: return "ERASURE_REQUEST";
        case AuditLoggingSystem::DataSubjectRequest::Type::RECTIFICATION_REQUEST: return "RECTIFICATION_REQUEST";
        case AuditLoggingSystem::DataSubjectRequest::Type::PORTABILITY_REQUEST: return "PORTABILITY_REQUEST";
        case AuditLoggingSystem::DataSubjectRequest::Type::OBJECTION_REQUEST: return "OBJECTION_REQUEST";
        default: return "UNKNOWN";
    }
}

AuditLoggingSystem::DataSubjectRequest::Type string_to_request_type(const std::string& str) {
    if (str == "ACCESS_REQUEST") return AuditLoggingSystem::DataSubjectRequest::Type::ACCESS_REQUEST;
    if (str == "ERASURE_REQUEST") return AuditLoggingSystem::DataSubjectRequest::Type::ERASURE_REQUEST;
    if (str == "RECTIFICATION_REQUEST") return AuditLoggingSystem::DataSubjectRequest::Type::RECTIFICATION_REQUEST;
    if (str == "PORTABILITY_REQUEST") return AuditLoggingSystem::DataSubjectRequest::Type::PORTABILITY_REQUEST;
    if (str == "OBJECTION_REQUEST") return AuditLoggingSystem::DataSubjectRequest::Type::OBJECTION_REQUEST;
    return AuditLoggingSystem::DataSubjectRequest::Type::ACCESS_REQUEST;
}

// GDPR helper functions
std::string generate_legal_basis(const std::string& purpose) {
    if (purpose == "user_account") return "Legitimate Interest";
    if (purpose == "marketing") return "Consent";
    if (purpose == "legal_compliance") return "Legal Obligation";
    if (purpose == "security") return "Legitimate Interest";
    return "Legitimate Interest";
}

bool is_gdpr_applicable(const std::string& country_code) {
    // EU/EEA countries
    static const std::vector<std::string> eu_countries = {
        "AT", "BE", "BG", "HR", "CY", "CZ", "DK", "EE", "FI", "FR",
        "DE", "GR", "HU", "IE", "IT", "LV", "LT", "LU", "MT", "NL",
        "PL", "PT", "RO", "SK", "SI", "ES", "SE", "IS", "LI", "NO"
    };

    return std::find(eu_countries.begin(), eu_countries.end(), country_code) != eu_countries.end();
}

std::string anonymize_data(const std::string& data, const std::string& method) {
    if (method == "hash") {
        std::hash<std::string> hasher;
        return std::to_string(hasher(data));
    } else if (method == "mask") {
        return anonymize_value(data);
    }
    return "ANONYMIZED";
}

// Serialization helpers (simplified)
std::ostream& operator<<(std::ostream& os, const AuditLoggingSystem::AuditLogEntry& entry) {
    os << "{";
    os << "\"entry_id\":\"" << entry.entry_id << "\",";
    os << "\"level\":\"" << level_to_string(entry.level) << "\",";
    os << "\"category\":\"" << category_to_string(entry.category) << "\",";
    os << "\"message\":\"" << entry.message << "\",";
    os << "\"tenant_id\":\"" << entry.tenant_id << "\",";
    os << "\"user_id\":\"" << entry.user_id << "\",";
    os << "\"timestamp\":\"" << get_timestamp_string(entry.timestamp) << "\"";
    os << "}";
    return os;
}

std::istream& operator>>(std::istream& is, AuditLoggingSystem::AuditLogEntry& entry) {
    // Simplified JSON parsing
    // In production, use a proper JSON library
    return is;
}

std::ostream& operator<<(std::ostream& os, const AuditLoggingSystem::ComplianceReport& report) {
    os << "{";
    os << "\"report_id\":\"" << report.report_id << "\",";
    os << "\"standard\":\"" << standard_to_string(report.standard) << "\",";
    os << "\"compliance_score\":" << report.compliance_score << ",";
    os << "\"is_compliant\":" << (report.is_compliant ? "true" : "false");
    os << "}";
    return os;
}

std::istream& operator>>(std::istream& is, AuditLoggingSystem::ComplianceReport& report) {
    // Simplified JSON parsing
    // In production, use a proper JSON library
    return is;
}

} // namespace enterprise
} // namespace turbo_snail