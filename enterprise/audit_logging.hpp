#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <fstream>
#include <map>
#include <set>
#include <mutex>
#include <condition_variable>
#include <thread>

namespace turbo_snail {
namespace enterprise {

/**
 * Comprehensive audit logging system for compliance and security
 * Supports GDPR, SOC2, and other regulatory requirements
 */
class AuditLoggingSystem {
public:
    struct AuditConfig {
        // Log retention
        std::chrono::days retention_period = std::chrono::days(365);
        size_t max_log_size_mb = 1024; // 1GB

        // Compliance settings
        bool enable_gdpr_compliance = true;
        bool enable_soc2_compliance = true;
        bool enable_hipaa_compliance = false;
        bool enable_iso27001_compliance = true;

        // Log format
        bool include_timestamps = true;
        bool include_user_context = true;
        bool include_tenant_context = true;
        bool include_ip_address = true;
        bool include_session_info = true;

        // Security
        bool log_sensitive_data = false;
        bool enable_data_anonymization = true;
        std::vector<std::string> sensitive_fields = {"password", "credit_card", "ssn"};

        // Performance
        size_t flush_interval_seconds = 5;
        size_t max_queue_size = 10000;
        bool enable_async_logging = true;
    };

    struct AuditLogEntry {
        enum class Level {
            DEBUG,
            INFO,
            WARNING,
            ERROR,
            CRITICAL,
            SECURITY
        };

        enum class Category {
            AUTHENTICATION,
            AUTHORIZATION,
            DATA_ACCESS,
            CONFIGURATION,
            SECURITY,
            PERFORMANCE,
            COMPLIANCE,
            USER_ACTIVITY,
            SYSTEM,
            API
        };

        std::string entry_id;
        Level level;
        Category category;
        std::string message;
        std::string tenant_id;
        std::string user_id;
        std::string session_id;
        std::string ip_address;
        std::string user_agent;
        std::chrono::system_clock::time_point timestamp;
        std::chrono::system_clock::time_point received_at;

        // Additional context
        std::map<std::string, std::string> metadata;
        std::map<std::string, double> metrics;
        std::string request_id;
        std::string correlation_id;

        // Compliance fields
        bool is_pii_data = false;
        std::string data_retention_policy;
        std::string legal_basis; // GDPR legal basis
        std::string data_subject_id; // GDPR data subject identifier
    };

    struct ComplianceReport {
        enum class Standard {
            GDPR,
            SOC2,
            HIPAA,
            ISO27001,
            PCI_DSS,
            CUSTOM
        };

        Standard standard;
        std::string report_id;
        std::chrono::system_clock::time_point report_period_start;
        std::chrono::system_clock::time_point report_period_end;
        bool is_compliant = true;
        std::vector<std::string> violations;
        std::vector<std::string> recommendations;
        std::map<std::string, size_t> violation_counts;
        std::map<std::string, std::string> evidence;

        // Statistics
        size_t total_entries_analyzed = 0;
        size_t critical_violations = 0;
        size_t warning_violations = 0;
        double compliance_score = 100.0;
    };

    struct DataSubjectRequest {
        enum class Type {
            ACCESS_REQUEST,
            ERASURE_REQUEST,
            RECTIFICATION_REQUEST,
            PORTABILITY_REQUEST,
            OBJECTION_REQUEST
        };

        std::string request_id;
        Type request_type;
        std::string subject_id;
        std::string tenant_id;
        std::string requested_by;
        std::chrono::system_clock::time_point requested_at;
        std::chrono::system_clock::time_point deadline;
        std::string status; // PENDING, PROCESSING, COMPLETED, REJECTED
        std::string rejection_reason;
        std::vector<AuditLogEntry> related_data;
        std::string response_data;
    };

    AuditLoggingSystem(const AuditConfig& config = AuditConfig());
    ~AuditLoggingSystem();

    // Core logging functions
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Log entry creation
    void log_audit_event(const AuditLogEntry& entry);
    void log_event(Level level, Category category, const std::string& message,
                  const std::string& tenant_id = "", const std::string& user_id = "",
                  const std::map<std::string, std::string>& metadata = {});

    // Convenience methods
    void log_authentication(const std::string& username, bool success,
                           const std::string& ip_address = "",
                           const std::string& session_id = "");
    void log_authorization(const std::string& user_id, const std::string& permission,
                          bool granted, const std::string& resource = "");
    void log_data_access(const std::string& user_id, const std::string& data_type,
                         const std::string& action, const std::string& tenant_id = "");
    void log_security_event(const std::string& event_type, const std::string& description,
                           const std::string& severity, const std::string& tenant_id = "");

    // GDPR compliance
    std::string create_data_subject_request(DataSubjectRequest::Type type,
                                           const std::string& subject_id,
                                           const std::string& tenant_id,
                                           const std::string& requested_by);
    std::vector<AuditLogEntry> get_subject_data(const std::string& subject_id) const;
    bool anonymize_subject_data(const std::string& subject_id);
    bool delete_subject_data(const std::string& subject_id, const std::string& legal_basis);

    // Compliance reporting
    ComplianceReport generate_compliance_report(ComplianceReport::Standard standard,
                                              std::chrono::system_clock::time_point start,
                                              std::chrono::system_clock::time_point end);
    std::vector<ComplianceReport> generate_all_compliance_reports(
        std::chrono::system_clock::time_point start,
        std::chrono::system_clock::time_point end);

    // Query and search
    std::vector<AuditLogEntry> query_logs(const std::string& query,
                                          std::chrono::system_clock::time_point start,
                                          std::chrono::system_clock::time_point end) const;
    std::vector<AuditLogEntry> get_logs_by_category(Category category,
                                                   std::chrono::system_clock::time_point start,
                                                   std::chrono::system_clock::time_point end) const;
    std::vector<AuditLogEntry> get_logs_by_level(Level level,
                                                 std::chrono::system_clock::time_point start,
                                                 std::chrono::system_clock::time_point end) const;
    std::vector<AuditLogEntry> get_logs_by_tenant(const std::string& tenant_id,
                                                   std::chrono::system_clock::time_point start,
                                                   std::chrono::system_clock::time_point end) const;

    // Data management
    bool export_logs(const std::string& filepath,
                    std::chrono::system_clock::time_point start,
                    std::chrono::system_clock::time_point end,
                    const std::string& format = "json");
    bool import_logs(const std::string& filepath);
    bool cleanup_old_logs();
    bool backup_logs(const std::string& backup_path);
    bool restore_logs(const std::string& backup_path);

    // Configuration
    void update_config(const AuditConfig& config);
    AuditConfig get_config() const;

    // Statistics and monitoring
    struct LogStatistics {
        size_t total_entries = 0;
        size_t entries_by_level[6] = {0}; // Index by Level
        size_t entries_by_category[10] = {0}; // Index by Category
        std::chrono::system_clock::time_point oldest_entry;
        std::chrono::system_clock::time_point newest_entry;
        size_t storage_used_mb = 0;
        size_t cleanup_runs = 0;
        std::chrono::system_clock::time_point last_cleanup;
    };

    LogStatistics get_statistics() const;
    std::vector<DataSubjectRequest> get_pending_requests() const;

    // Alert system
    void set_security_alert_callback(std::function<void(const AuditLogEntry&)> callback);
    void set_compliance_alert_callback(std::function<void(const ComplianceReport&)> callback);

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    AuditConfig config_;
    bool initialized_ = false;

    // Data storage
    std::vector<AuditLogEntry> log_entries_;
    std::map<std::string, DataSubjectRequest> subject_requests_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread flush_thread_;
    std::thread cleanup_thread_;

    // Synchronization
    mutable std::mutex logs_mutex_;
    mutable std::mutex requests_mutex_;
    mutable std::mutex flush_mutex_;
    std::condition_variable flush_cv_;

    // Callbacks
    std::function<void(const AuditLogEntry&)> security_alert_callback_;
    std::function<void(const ComplianceReport&)> compliance_alert_callback_;

    // Internal helper functions
    void flush_thread_func();
    void cleanup_thread_func();
    void async_flush_logs();
    void process_log_entry(AuditLogEntry& entry);
    void anonymize_pii_data(AuditLogEntry& entry) const;
    bool is_sensitive_field(const std::string& field_name) const;
    std::string generate_entry_id() const;

    // Compliance validation
    void validate_gdpr_compliance(ComplianceReport& report,
                                std::chrono::system_clock::time_point start,
                                std::chrono::system_clock::time_point end);
    void validate_soc2_compliance(ComplianceReport& report,
                                std::chrono::system_clock::time_point start,
                                std::chrono::system_clock::time_point end);
    void validate_general_compliance(ComplianceReport& report,
                                   std::chrono::system_clock::time_point start,
                                   std::chrono::system_clock::time_point end);

    // Storage management
    std::string get_log_file_path(std::chrono::system_clock::time_point timestamp) const;
    bool write_logs_to_file(const std::vector<AuditLogEntry>& entries,
                           const std::string& filepath) const;
    std::vector<AuditLogEntry> read_logs_from_file(const std::string& filepath) const;
    bool rotate_log_file();

    // Alert generation
    void check_security_violations(const AuditLogEntry& entry);
    void check_compliance_violations();
    void trigger_security_alert(const AuditLogEntry& entry);
    void trigger_compliance_alert(const ComplianceReport& report);
};

// Helper functions
std::string level_to_string(AuditLoggingSystem::AuditLogEntry::Level level);
AuditLoggingSystem::AuditLogEntry::Level string_to_level(const std::string& str);
std::string category_to_string(AuditLoggingSystem::AuditLogEntry::Category category);
AuditLoggingSystem::AuditLogEntry::Category string_to_category(const std::string& str);
std::string standard_to_string(AuditLoggingSystem::ComplianceReport::Standard standard);
AuditLoggingSystem::ComplianceReport::Standard string_to_standard(const std::string& str);
std::string request_type_to_string(AuditLoggingSystem::DataSubjectRequest::Type type);
AuditLoggingSystem::DataSubjectRequest::Type string_to_request_type(const std::string& str);

// GDPR helper functions
std::string generate_legal_basis(const std::string& purpose);
bool is_gdpr_applicable(const std::string& country_code);
std::string anonymize_data(const std::string& data, const std::string& method = "hash");

// Serialization helpers
std::ostream& operator<<(std::ostream& os, const AuditLoggingSystem::AuditLogEntry& entry);
std::istream& operator>>(std::istream& is, AuditLoggingSystem::AuditLogEntry& entry);
std::ostream& operator<<(std::ostream& os, const AuditLoggingSystem::ComplianceReport& report);
std::istream& operator>>(std::istream& is, AuditLoggingSystem::ComplianceReport& report);

} // namespace enterprise
} // namespace turbo_snail