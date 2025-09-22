#pragma once

#include "enterprise_core.hpp"
#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <regex>
#include <cryptopp/sha.h>
#include <cryptopp/aes.h>
#include <cryptopp/modes.h>
#include <cryptopp/filters.h>

namespace turbo_snail {
namespace enterprise {

// User account status
enum class UserStatus {
    ACTIVE,
    INACTIVE,
    SUSPENDED,
    LOCKED,
    PENDING_ACTIVATION,
    PASSWORD_EXPIRED,
    MFA_PENDING
};

// MFA types
enum class MFAType {
    NONE,
    TOTP,
    SMS,
    EMAIL,
    HARDWARE_TOKEN,
    BIOMETRIC
};

// User profile structure
struct UserProfile {
    UserID user_id;
    std::string username;
    std::string email;
    std::string full_name;
    std::string department;
    std::string job_title;
    std::string phone_number;
    std::string location;
    std::string employee_id;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_login;
    UserStatus status = UserStatus::PENDING_ACTIVATION;
    bool email_verified = false;
    bool phone_verified = false;
    std::map<std::string, std::string> custom_attributes;
};

// Authentication credentials
struct UserCredentials {
    UserID user_id;
    std::string password_hash;
    std::string salt;
    MFAType mfa_type = MFAType::NONE;
    std::string mfa_secret;
    int failed_login_attempts = 0;
    std::chrono::system_clock::time_point locked_until;
    std::chrono::system_clock::time_point password_expires;
    bool force_password_change = false;
};

// Role definition
struct Role {
    RoleID role_id;
    std::string name;
    std::string description;
    std::set<PermissionID> permissions;
    bool is_system_role = false;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

// Permission definition
struct Permission {
    PermissionID permission_id;
    std::string name;
    std::string description;
    std::string resource;
    std::string action;
    std::set<PermissionID> dependencies;
    bool is_system_permission = false;
};

// User session
struct UserSession {
    SessionID session_id;
    UserID user_id;
    TenantID tenant_id;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point expires_at;
    std::string ip_address;
    std::string user_agent;
    bool is_active = true;
    std::map<std::string, std::string> session_data;
};

// Tenant (multi-tenant support)
struct Tenant {
    TenantID tenant_id;
    std::string name;
    std::string domain;
    std::string admin_email;
    std::chrono::system_clock::time_point created_at;
    EnterpriseStatus status = EnterpriseStatus::PENDING_ACTIVATION;
    std::map<std::string, std::string> configuration;
    std::set<RoleID> custom_roles;
    int max_users = 0;
    int current_users = 0;
};

// User management interface
class UserManager {
public:
    virtual ~UserManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // User operations
    virtual std::optional<UserID> create_user(const UserProfile& profile, const std::string& password) = 0;
    virtual bool update_user(const UserID& user_id, const UserProfile& profile) = 0;
    virtual bool delete_user(const UserID& user_id) = 0;
    virtual std::optional<UserProfile> get_user(const UserID& user_id) const = 0;
    virtual std::vector<UserProfile> get_users_by_tenant(const TenantID& tenant_id) const = 0;
    virtual bool change_password(const UserID& user_id, const std::string& old_password, const std::string& new_password) = 0;
    virtual bool reset_password(const UserID& user_id, const std::string& new_password) = 0;
    virtual bool force_password_change(const UserID& user_id) = 0;

    // Authentication
    virtual std::optional<SessionID> authenticate(const std::string& username, const std::string& password, const std::string& mfa_code = "") = 0;
    virtual bool validate_session(const SessionID& session_id) = 0;
    virtual bool terminate_session(const SessionID& session_id) = 0;
    virtual std::optional<UserSession> get_session(const SessionID& session_id) const = 0;
    virtual std::vector<UserSession> get_user_sessions(const UserID& user_id) const = 0;

    // Role-based access control
    virtual bool assign_role(const UserID& user_id, const RoleID& role_id) = 0;
    virtual bool remove_role(const UserID& user_id, const RoleID& role_id) = 0;
    virtual std::vector<RoleID> get_user_roles(const UserID& user_id) const = 0;
    virtual bool has_role(const UserID& user_id, const RoleID& role_id) const = 0;

    // Permission management
    virtual std::vector<PermissionID> get_user_permissions(const UserID& user_id) const = 0;
    virtual bool has_permission(const UserID& user_id, const PermissionID& permission_id) const = 0;
    virtual bool check_permission(const EnterpriseContext& context, const PermissionID& permission_id) const = 0;

    // Role management
    virtual bool create_role(const Role& role) = 0;
    virtual bool update_role(const RoleID& role_id, const Role& role) = 0;
    virtual bool delete_role(const RoleID& role_id) = 0;
    virtual std::optional<Role> get_role(const RoleID& role_id) const = 0;
    virtual std::vector<Role> get_all_roles() const = 0;
    virtual bool add_permission_to_role(const RoleID& role_id, const PermissionID& permission_id) = 0;
    virtual bool remove_permission_from_role(const RoleID& role_id, const PermissionID& permission_id) = 0;

    // Permission management
    virtual bool create_permission(const Permission& permission) = 0;
    virtual bool update_permission(const PermissionID& permission_id, const Permission& permission) = 0;
    virtual bool delete_permission(const PermissionID& permission_id) = 0;
    virtual std::optional<Permission> get_permission(const PermissionID& permission_id) const = 0;
    virtual std::vector<Permission> get_all_permissions() const = 0;

    // Multi-tenant management
    virtual bool create_tenant(const Tenant& tenant) = 0;
    virtual bool update_tenant(const TenantID& tenant_id, const Tenant& tenant) = 0;
    virtual bool delete_tenant(const TenantID& tenant_id) = 0;
    virtual std::optional<Tenant> get_tenant(const TenantID& tenant_id) const = 0;
    virtual std::vector<Tenant> get_all_tenants() const = 0;
    virtual bool add_user_to_tenant(const UserID& user_id, const TenantID& tenant_id) = 0;
    virtual bool remove_user_from_tenant(const UserID& user_id, const TenantID& tenant_id) = 0;

    // User search and filtering
    virtual std::vector<UserProfile> search_users(const std::string& query, const TenantID& tenant_id = "") const = 0;
    virtual std::vector<UserProfile> get_users_by_status(UserStatus status, const TenantID& tenant_id = "") const = 0;
    virtual std::vector<UserProfile> get_users_by_department(const std::string& department, const TenantID& tenant_id = "") const = 0;

    // User lifecycle management
    virtual bool activate_user(const UserID& user_id) = 0;
    virtual bool deactivate_user(const UserID& user_id) = 0;
    virtual bool suspend_user(const UserID& user_id, const std::string& reason) = 0;
    virtual bool unsuspend_user(const UserID& user_id) = 0;
    virtual bool lock_user(const UserID& user_id, int duration_minutes = 15) = 0;
    virtual bool unlock_user(const UserID& user_id) = 0;

    // MFA management
    virtual bool enable_mfa(const UserID& user_id, MFAType mfa_type, const std::string& secret = "") = 0;
    virtual bool disable_mfa(const UserID& user_id) = 0;
    virtual bool verify_mfa_code(const UserID& user_id, const std::string& code) const = 0;
    virtual std::optional<std::string> generate_mfa_secret(const UserID& user_id) const = 0;

    // Audit and logging
    virtual void log_user_action(const UserID& user_id, const std::string& action, const std::map<std::string, std::string>& metadata = {}) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_user_audit_log(const UserID& user_id, int limit = 100) const = 0;

    // Security operations
    virtual bool enforce_password_policy(const std::string& password) const = 0;
    virtual bool is_password_expired(const UserID& user_id) const = 0;
    virtual int get_failed_login_attempts(const UserID& user_id) const = 0;
    virtual bool is_account_locked(const UserID& user_id) const = 0;

    // Statistics and reporting
    virtual int get_active_user_count(const TenantID& tenant_id = "") const = 0;
    virtual int get_total_user_count(const TenantID& tenant_id = "") const = 0;
    virtual std::map<UserStatus, int> get_user_status_distribution(const TenantID& tenant_id = "") const = 0;
    virtual std::map<std::string, int> get_department_statistics(const TenantID& tenant_id = "") const = 0;
};

// User manager factory
std::unique_ptr<UserManager> create_user_manager();

} // namespace enterprise
} // namespace turbo_snail