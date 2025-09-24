#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <set>
#include <chrono>
#include <mutex>
#include <shared_mutex>

namespace turbo_snail {
namespace enterprise {

/**
 * Multi-tenant architecture for enterprise deployments
 * Supports role-based access control, resource isolation, and tenant management
 */
class MultiTenantSystem {
public:
    struct TenantConfig {
        std::string tenant_id;
        std::string tenant_name;
        std::string domain;
        std::string contact_email;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point subscription_expires;

        // Resource limits
        size_t max_users = 10;
        size_t max_printers = 5;
        size_t max_storage_gb = 10;
        size_t max_concurrent_jobs = 3;

        // Features
        bool enable_ai_features = true;
        bool enable_cloud_sync = true;
        bool enable_enterprise_reporting = true;
        bool enable_api_access = true;

        // Status
        bool is_active = true;
        bool is_trial = false;
        bool requires_setup = true;
    };

    struct User {
        enum class Role {
            ADMIN,
            MANAGER,
            OPERATOR,
            VIEWER,
            API_ONLY
        };

        std::string user_id;
        std::string username;
        std::string email;
        std::string hashed_password;
        Role role;
        std::string tenant_id;

        // Status
        bool is_active = true;
        bool is_verified = false;
        bool requires_password_change = false;
        std::chrono::system_clock::time_point last_login;
        std::chrono::system_clock::time_point created_at;

        // Permissions
        std::set<std::string> permissions;
    };

    struct ResourceQuota {
        size_t users_created = 0;
        size_t printers_registered = 0;
        size_t storage_used_gb = 0;
        size_t concurrent_jobs = 0;

        // Usage tracking
        std::chrono::system_clock::time_point last_updated;
        std::map<std::string, size_t> feature_usage;
    };

    struct AuditEvent {
        enum class Type {
            USER_LOGIN,
            USER_LOGOUT,
            PERMISSION_CHANGE,
            RESOURCE_ALLOCATION,
            CONFIG_MODIFICATION,
            DATA_ACCESS,
            SECURITY_VIOLATION,
            SYSTEM_EVENT
        };

        Type event_type;
        std::string tenant_id;
        std::string user_id;
        std::string description;
        std::map<std::string, std::string> metadata;
        std::chrono::system_clock::time_point timestamp;
        std::string ip_address;
        std::string user_agent;
    };

    struct Session {
        std::string session_id;
        std::string user_id;
        std::string tenant_id;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point expires_at;
        std::string ip_address;
        std::string user_agent;
        bool is_active = true;
    };

    MultiTenantSystem();
    ~MultiTenantSystem();

    // Tenant management
    bool create_tenant(const TenantConfig& config);
    bool update_tenant(const std::string& tenant_id, const TenantConfig& updates);
    bool delete_tenant(const std::string& tenant_id);
    TenantConfig get_tenant_config(const std::string& tenant_id) const;
    std::vector<TenantConfig> list_tenants() const;

    // User management
    std::string create_user(const User& user, const std::string& password);
    bool update_user(const std::string& user_id, const User& updates);
    bool delete_user(const std::string& user_id);
    User get_user(const std::string& user_id) const;
    std::vector<User> list_users(const std::string& tenant_id) const;

    // Authentication
    std::string authenticate_user(const std::string& username, const std::string& password,
                                const std::string& ip_address = "",
                                const std::string& user_agent = "");
    bool validate_session(const std::string& session_id);
    bool invalidate_session(const std::string& session_id);
    User get_user_from_session(const std::string& session_id) const;

    // Authorization
    bool check_permission(const std::string& user_id, const std::string& permission) const;
    bool check_tenant_access(const std::string& user_id, const std::string& tenant_id) const;
    std::vector<std::string> get_user_permissions(const std::string& user_id) const;
    bool grant_permission(const std::string& user_id, const std::string& permission);
    bool revoke_permission(const std::string& user_id, const std::string& permission);

    // Resource management
    bool check_resource_quota(const std::string& tenant_id, const std::string& resource_type) const;
    bool allocate_resource(const std::string& tenant_id, const std::string& resource_type);
    bool deallocate_resource(const std::string& tenant_id, const std::string& resource_type);
    ResourceQuota get_resource_usage(const std::string& tenant_id) const;

    // Audit logging
    void log_audit_event(const AuditEvent& event);
    std::vector<AuditEvent> get_audit_events(const std::string& tenant_id,
                                            std::chrono::system_clock::time_point start,
                                            std::chrono::system_clock::time_point end) const;

    // Configuration
    void set_session_timeout(std::chrono::minutes timeout);
    void set_password_policy(size_t min_length, bool require_special_chars);
    void set_default_tenant_config(const TenantConfig& config);

    // Maintenance
    void cleanup_expired_sessions();
    void cleanup_inactive_tenants();
    bool backup_tenant_data(const std::string& tenant_id, const std::string& backup_path);
    bool restore_tenant_data(const std::string& tenant_id, const std::string& backup_path);

    // Statistics
    struct SystemStatistics {
        size_t total_tenants = 0;
        size_t active_tenants = 0;
        size_t total_users = 0;
        size_t active_sessions = 0;
        size_t total_audit_events = 0;
        std::chrono::system_clock::time_point last_cleanup;
    };

    SystemStatistics get_system_statistics() const;

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    std::chrono::minutes session_timeout_ = std::chrono::minutes(30);
    size_t min_password_length_ = 8;
    bool require_special_chars_ = true;
    TenantConfig default_tenant_config_;

    // Data storage
    std::map<std::string, TenantConfig> tenants_;
    std::map<std::string, User> users_;
    std::map<std::string, Session> sessions_;
    std::map<std::string, ResourceQuota> resource_quotas_;
    std::vector<AuditEvent> audit_events_;

    // Synchronization
    mutable std::shared_mutex tenants_mutex_;
    mutable std::shared_mutex users_mutex_;
    mutable std::shared_mutex sessions_mutex_;
    mutable std::mutex quotas_mutex_;
    mutable std::mutex audit_mutex_;

    // Threading
    std::thread cleanup_thread_;
    std::atomic<bool> should_stop_;

    // Internal helper functions
    std::string hash_password(const std::string& password) const;
    bool verify_password(const std::string& password, const std::string& hash) const;
    std::string generate_session_id() const;
    std::vector<std::string> get_default_permissions(User::Role role) const;
    void cleanup_thread_func();
    void log_security_event(const std::string& event_type, const std::string& user_id,
                           const std::string& description, const std::string& ip_address = "");

    // Validation
    bool validate_tenant_config(const TenantConfig& config) const;
    bool validate_user_config(const User& user) const;
    bool validate_password_policy(const std::string& password) const;

    // Resource checking
    bool can_create_user(const std::string& tenant_id) const;
    bool can_register_printer(const std::string& tenant_id) const;
    bool can_use_storage(const std::string& tenant_id, size_t required_gb) const;
    bool can_start_job(const std::string& tenant_id) const;
};

// Helper functions
std::string role_to_string(MultiTenantSystem::User::Role role);
MultiTenantSystem::User::Role string_to_role(const std::string& str);
std::string event_type_to_string(MultiTenantSystem::AuditEvent::Type type);
MultiTenantSystem::AuditEvent::Type string_to_event_type(const std::string& str);

// Permission constants
namespace permissions {
    constexpr const char* USER_MANAGEMENT = "user:manage";
    constexpr const char* TENANT_MANAGEMENT = "tenant:manage";
    constexpr const char* PRINTER_MANAGEMENT = "printer:manage";
    constexpr const char* PRINT_JOB_MANAGEMENT = "print_job:manage";
    constexpr const char* VIEW_PRINTS = "print:view";
    constexpr const char* API_ACCESS = "api:access";
    constexpr const char* REPORTING = "reporting:access";
    constexpr const char* AI_FEATURES = "ai:features";
    constexpr const char* CLOUD_SYNC = "cloud:sync";
    constexpr const char* AUDIT_VIEW = "audit:view";
}

} // namespace enterprise
} // namespace turbo_snail