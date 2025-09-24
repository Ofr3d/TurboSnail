#include "multi_tenant.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <random>
#include <regex>
#include <chrono>
#include <thread>

namespace turbo_snail {
namespace enterprise {

// Utility functions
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

    std::string hash_password(const std::string& password) {
        // Simple SHA-256 simulation for demo
        // In production, use proper cryptographic hashing
        std::hash<std::string> hasher;
        return std::to_string(hasher(password));
    }

    bool validate_email(const std::string& email) {
        const std::regex email_pattern(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
        return std::regex_match(email, email_pattern);
    }

    std::vector<std::string> get_default_permissions(MultiTenantSystem::User::Role role) {
        switch (role) {
            case MultiTenantSystem::User::Role::ADMIN:
                return {
                    permissions::USER_MANAGEMENT,
                    permissions::TENANT_MANAGEMENT,
                    permissions::PRINTER_MANAGEMENT,
                    permissions::PRINT_JOB_MANAGEMENT,
                    permissions::VIEW_PRINTS,
                    permissions::API_ACCESS,
                    permissions::REPORTING,
                    permissions::AI_FEATURES,
                    permissions::CLOUD_SYNC,
                    permissions::AUDIT_VIEW
                };
            case MultiTenantSystem::User::Role::MANAGER:
                return {
                    permissions::PRINTER_MANAGEMENT,
                    permissions::PRINT_JOB_MANAGEMENT,
                    permissions::VIEW_PRINTS,
                    permissions::API_ACCESS,
                    permissions::REPORTING,
                    permissions::AI_FEATURES
                };
            case MultiTenantSystem::User::Role::OPERATOR:
                return {
                    permissions::PRINT_JOB_MANAGEMENT,
                    permissions::VIEW_PRINTS,
                    permissions::API_ACCESS
                };
            case MultiTenantSystem::User::Role::VIEWER:
                return {
                    permissions::VIEW_PRINTS
                };
            case MultiTenantSystem::User::Role::API_ONLY:
                return {
                    permissions::API_ACCESS,
                    permissions::VIEW_PRINTS
                };
            default:
                return {};
        }
    }
}

// MultiTenantSystem implementation
struct MultiTenantSystem::Impl {
    std::map<std::string, TenantConfig> tenants;
    std::map<std::string, User> users;
    std::map<std::string, Session> sessions;
    std::map<std::string, ResourceQuota> quotas;
    std::vector<AuditEvent> audit_events;

    std::shared_mutex tenants_mutex;
    std::shared_mutex users_mutex;
    std::shared_mutex sessions_mutex;
    std::mutex quotas_mutex;
    std::mutex audit_mutex;

    std::thread cleanup_thread;
    std::atomic<bool> should_stop{false};

    std::chrono::minutes session_timeout{30};
    size_t min_password_length{8};
    bool require_special_chars{true};
    TenantConfig default_tenant_config;
};

MultiTenantSystem::MultiTenantSystem() : pimpl_(std::make_unique<Impl>()) {
    // Initialize default tenant config
    pimpl_->default_tenant_config = {
        "default",
        "Default Organization",
        "example.com",
        "admin@example.com",
        std::chrono::system_clock::now(),
        std::chrono::system_clock::time_point{} + std::chrono::hours(24 * 365), // 1 year
        10, 5, 10, 3, // max_users, max_printers, max_storage_gb, max_concurrent_jobs
        true, true, true, true, // enable_ai_features, enable_cloud_sync, enable_enterprise_reporting, enable_api_access
        true, false, true // is_active, is_trial, requires_setup
    };

    // Start cleanup thread
    pimpl_->cleanup_thread = std::thread(&MultiTenantSystem::cleanup_thread_func, this);
}

MultiTenantSystem::~MultiTenantSystem() {
    pimpl_->should_stop = true;
    if (pimpl_->cleanup_thread.joinable()) {
        pimpl_->cleanup_thread.join();
    }
}

// Tenant management
bool MultiTenantSystem::create_tenant(const TenantConfig& config) {
    if (!validate_tenant_config(config)) {
        return false;
    }

    std::lock_guard<std::shared_mutex> lock(pimpl_->tenants_mutex);

    if (pimpl_->tenants.find(config.tenant_id) != pimpl_->tenants.end()) {
        return false; // Tenant already exists
    }

    pimpl_->tenants[config.tenant_id] = config;

    // Initialize resource quota
    ResourceQuota quota;
    quota.last_updated = std::chrono::system_clock::now();
    {
        std::lock_guard<std::mutex> quota_lock(pimpl_->quotas_mutex);
        pimpl_->quotas[config.tenant_id] = quota;
    }

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::RESOURCE_ALLOCATION,
        config.tenant_id,
        "system",
        "Tenant created: " + config.tenant_name
    };
    log_audit_event(event);

    return true;
}

bool MultiTenantSystem::update_tenant(const std::string& tenant_id, const TenantConfig& updates) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->tenants_mutex);

    auto it = pimpl_->tenants.find(tenant_id);
    if (it == pimpl_->tenants.end()) {
        return false;
    }

    it->second = updates;

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::CONFIG_MODIFICATION,
        tenant_id,
        "system",
        "Tenant configuration updated"
    };
    log_audit_event(event);

    return true;
}

bool MultiTenantSystem::delete_tenant(const std::string& tenant_id) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->tenants_mutex);

    auto it = pimpl_->tenants.find(tenant_id);
    if (it == pimpl_->tenants.end()) {
        return false;
    }

    pimpl_->tenants.erase(it);

    // Clean up associated resources
    {
        std::lock_guard<std::mutex> quota_lock(pimpl_->quotas_mutex);
        pimpl_->quotas.erase(tenant_id);
    }

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::RESOURCE_ALLOCATION,
        tenant_id,
        "system",
        "Tenant deleted"
    };
    log_audit_event(event);

    return true;
}

MultiTenantSystem::TenantConfig MultiTenantSystem::get_tenant_config(const std::string& tenant_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);

    auto it = pimpl_->tenants.find(tenant_id);
    if (it != pimpl_->tenants.end()) {
        return it->second;
    }
    return {};
}

std::vector<MultiTenantSystem::TenantConfig> MultiTenantSystem::list_tenants() const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);

    std::vector<TenantConfig> result;
    for (const auto& [tenant_id, config] : pimpl_->tenants) {
        result.push_back(config);
    }
    return result;
}

// User management
std::string MultiTenantSystem::create_user(const User& user, const std::string& password) {
    if (!validate_user_config(user)) {
        return "";
    }

    if (!validate_password_policy(password)) {
        return "";
    }

    // Check tenant exists and has capacity
    {
        std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);
        auto tenant_it = pimpl_->tenants.find(user.tenant_id);
        if (tenant_it == pimpl_->tenants.end()) {
            return "";
        }

        if (!can_create_user(user.tenant_id)) {
            return "";
        }
    }

    std::lock_guard<std::shared_mutex> lock(pimpl_->users_mutex);

    // Check if username already exists
    for (const auto& [user_id, existing_user] : pimpl_->users) {
        if (existing_user.username == user.username) {
            return "";
        }
    }

    // Create user
    User new_user = user;
    new_user.user_id = generate_uuid();
    new_user.hashed_password = hash_password(password);
    new_user.created_at = std::chrono::system_clock::now();
    new_user.permissions = get_default_permissions(user.role);

    pimpl_->users[new_user.user_id] = new_user;

    // Update resource quota
    {
        std::lock_guard<std::mutex> quota_lock(pimpl_->quotas_mutex);
        auto& quota = pimpl_->quotas[user.tenant_id];
        quota.users_created++;
        quota.last_updated = std::chrono::system_clock::now();
    }

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::USER_LOGIN,
        user.tenant_id,
        "system",
        "User created: " + user.username
    };
    log_audit_event(event);

    return new_user.user_id;
}

bool MultiTenantSystem::update_user(const std::string& user_id, const User& updates) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    it->second = updates;
    it->second.user_id = user_id; // Preserve original ID

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::CONFIG_MODIFICATION,
        it->second.tenant_id,
        "system",
        "User updated: " + it->second.username
    };
    log_audit_event(event);

    return true;
}

bool MultiTenantSystem::delete_user(const std::string& user_id) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    std::string tenant_id = it->second.tenant_id;
    std::string username = it->second.username;

    pimpl_->users.erase(it);

    // Update resource quota
    {
        std::lock_guard<std::mutex> quota_lock(pimpl_->quotas_mutex);
        auto& quota = pimpl_->quotas[tenant_id];
        if (quota.users_created > 0) {
            quota.users_created--;
        }
        quota.last_updated = std::chrono::system_clock::now();
    }

    // Log audit event
    AuditEvent event{
        AuditEvent::Type::USER_LOGOUT,
        tenant_id,
        "system",
        "User deleted: " + username
    };
    log_audit_event(event);

    return true;
}

MultiTenantSystem::User MultiTenantSystem::get_user(const std::string& user_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it != pimpl_->users.end()) {
        return it->second;
    }
    return {};
}

std::vector<MultiTenantSystem::User> MultiTenantSystem::list_users(const std::string& tenant_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    std::vector<User> result;
    for (const auto& [user_id, user] : pimpl_->users) {
        if (user.tenant_id == tenant_id) {
            result.push_back(user);
        }
    }
    return result;
}

// Authentication
std::string MultiTenantSystem::authenticate_user(const std::string& username, const std::string& password,
                                                 const std::string& ip_address, const std::string& user_agent) {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    // Find user by username
    User user;
    std::string user_id;
    for (const auto& [id, u] : pimpl_->users) {
        if (u.username == username) {
            user = u;
            user_id = id;
            break;
        }
    }

    if (user_id.empty() || !verify_password(password, user.hashed_password)) {
        // Log failed authentication
        AuditEvent event{
            AuditEvent::Type::SECURITY_VIOLATION,
            user.tenant_id,
            "unknown",
            "Failed authentication attempt for username: " + username,
            {},
            std::chrono::system_clock::now(),
            ip_address,
            user_agent
        };
        log_audit_event(event);
        return "";
    }

    if (!user.is_active) {
        return "";
    }

    // Create session
    Session session{
        generate_uuid(),
        user_id,
        user.tenant_id,
        std::chrono::system_clock::now(),
        std::chrono::system_clock::now() + pimpl_->session_timeout,
        ip_address,
        user_agent,
        true
    };

    {
        std::lock_guard<std::shared_mutex> session_lock(pimpl_->sessions_mutex);
        pimpl_->sessions[session.session_id] = session;
    }

    // Update user's last login
    {
        std::lock_guard<std::shared_mutex> user_lock(pimpl_->users_mutex);
        auto& user_ref = pimpl_->users[user_id];
        user_ref.last_login = std::chrono::system_clock::now();
    }

    // Log successful authentication
    AuditEvent event{
        AuditEvent::Type::USER_LOGIN,
        user.tenant_id,
        user_id,
        "User authenticated: " + username,
        {},
        std::chrono::system_clock::now(),
        ip_address,
        user_agent
    };
    log_audit_event(event);

    return session.session_id;
}

bool MultiTenantSystem::validate_session(const std::string& session_id) {
    std::shared_lock<std::shared_mutex> lock(pimpl_->sessions_mutex);

    auto it = pimpl_->sessions.find(session_id);
    if (it == pimpl_->sessions.end()) {
        return false;
    }

    const Session& session = it->second;
    if (!session.is_active || session.expires_at < std::chrono::system_clock::now()) {
        return false;
    }

    return true;
}

bool MultiTenantSystem::invalidate_session(const std::string& session_id) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->sessions_mutex);

    auto it = pimpl_->sessions.find(session_id);
    if (it == pimpl_->sessions.end()) {
        return false;
    }

    it->second.is_active = false;

    // Log session invalidation
    AuditEvent event{
        AuditEvent::Type::USER_LOGOUT,
        it->second.tenant_id,
        it->second.user_id,
        "Session invalidated"
    };
    log_audit_event(event);

    return true;
}

MultiTenantSystem::User MultiTenantSystem::get_user_from_session(const std::string& session_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->sessions_mutex);

    auto session_it = pimpl_->sessions.find(session_id);
    if (session_it == pimpl_->sessions.end()) {
        return {};
    }

    const Session& session = session_it->second;
    if (!session.is_active || session.expires_at < std::chrono::system_clock::now()) {
        return {};
    }

    std::shared_lock<std::shared_mutex> user_lock(pimpl_->users_mutex);
    auto user_it = pimpl_->users.find(session.user_id);
    if (user_it != pimpl_->users.end()) {
        return user_it->second;
    }

    return {};
}

// Authorization
bool MultiTenantSystem::check_permission(const std::string& user_id, const std::string& permission) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    const User& user = it->second;
    if (!user.is_active) {
        return false;
    }

    return user.permissions.find(permission) != user.permissions.end();
}

bool MultiTenantSystem::check_tenant_access(const std::string& user_id, const std::string& tenant_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    return it->second.tenant_id == tenant_id && it->second.is_active;
}

std::vector<std::string> MultiTenantSystem::get_user_permissions(const std::string& user_id) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return {};
    }

    return std::vector<std::string>(it->second.permissions.begin(), it->second.permissions.end());
}

bool MultiTenantSystem::grant_permission(const std::string& user_id, const std::string& permission) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    it->second.permissions.insert(permission);

    // Log permission change
    AuditEvent event{
        AuditEvent::Type::PERMISSION_CHANGE,
        it->second.tenant_id,
        user_id,
        "Permission granted: " + permission
    };
    log_audit_event(event);

    return true;
}

bool MultiTenantSystem::revoke_permission(const std::string& user_id, const std::string& permission) {
    std::lock_guard<std::shared_mutex> lock(pimpl_->users_mutex);

    auto it = pimpl_->users.find(user_id);
    if (it == pimpl_->users.end()) {
        return false;
    }

    it->second.permissions.erase(permission);

    // Log permission change
    AuditEvent event{
        AuditEvent::Type::PERMISSION_CHANGE,
        it->second.tenant_id,
        user_id,
        "Permission revoked: " + permission
    };
    log_audit_event(event);

    return true;
}

// Resource management
bool MultiTenantSystem::check_resource_quota(const std::string& tenant_id, const std::string& resource_type) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);

    auto tenant_it = pimpl_->tenants.find(tenant_id);
    if (tenant_it == pimpl_->tenants.end()) {
        return false;
    }

    const TenantConfig& config = tenant_it->second;
    const ResourceQuota& quota = pimpl_->quotas.at(tenant_id);

    if (resource_type == "users") {
        return quota.users_created < config.max_users;
    } else if (resource_type == "printers") {
        return quota.printers_registered < config.max_printers;
    } else if (resource_type == "storage") {
        return quota.storage_used_gb < config.max_storage_gb;
    } else if (resource_type == "jobs") {
        return quota.concurrent_jobs < config.max_concurrent_jobs;
    }

    return false;
}

bool MultiTenantSystem::allocate_resource(const std::string& tenant_id, const std::string& resource_type) {
    if (!check_resource_quota(tenant_id, resource_type)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(pimpl_->quotas_mutex);

    auto& quota = pimpl_->quotas[tenant_id];
    if (resource_type == "users") {
        quota.users_created++;
    } else if (resource_type == "printers") {
        quota.printers_registered++;
    } else if (resource_type == "storage") {
        quota.storage_used_gb++;
    } else if (resource_type == "jobs") {
        quota.concurrent_jobs++;
    }

    quota.last_updated = std::chrono::system_clock::now();
    return true;
}

bool MultiTenantSystem::deallocate_resource(const std::string& tenant_id, const std::string& resource_type) {
    std::lock_guard<std::mutex> lock(pimpl_->quotas_mutex);

    auto it = pimpl_->quotas.find(tenant_id);
    if (it == pimpl_->quotas.end()) {
        return false;
    }

    ResourceQuota& quota = it->second;
    if (resource_type == "users" && quota.users_created > 0) {
        quota.users_created--;
    } else if (resource_type == "printers" && quota.printers_registered > 0) {
        quota.printers_registered--;
    } else if (resource_type == "storage" && quota.storage_used_gb > 0) {
        quota.storage_used_gb--;
    } else if (resource_type == "jobs" && quota.concurrent_jobs > 0) {
        quota.concurrent_jobs--;
    } else {
        return false;
    }

    quota.last_updated = std::chrono::system_clock::now();
    return true;
}

MultiTenantSystem::ResourceQuota MultiTenantSystem::get_resource_usage(const std::string& tenant_id) const {
    std::shared_lock<std::mutex> lock(pimpl_->quotas_mutex);

    auto it = pimpl_->quotas.find(tenant_id);
    if (it != pimpl_->quotas.end()) {
        return it->second;
    }
    return {};
}

// Audit logging
void MultiTenantSystem::log_audit_event(const AuditEvent& event) {
    std::lock_guard<std::mutex> lock(pimpl_->audit_mutex);

    pimpl_->audit_events.push_back(event);

    // Keep only last 10000 events to prevent memory issues
    if (pimpl_->audit_events.size() > 10000) {
        pimpl_->audit_events.erase(pimpl_->audit_events.begin());
    }
}

std::vector<MultiTenantSystem::AuditEvent> MultiTenantSystem::get_audit_events(
    const std::string& tenant_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::shared_lock<std::mutex> lock(pimpl_->audit_mutex);

    std::vector<AuditEvent> result;
    for (const auto& event : pimpl_->audit_events) {
        if (event.tenant_id == tenant_id &&
            event.timestamp >= start &&
            event.timestamp <= end) {
            result.push_back(event);
        }
    }

    return result;
}

// Configuration
void MultiTenantSystem::set_session_timeout(std::chrono::minutes timeout) {
    pimpl_->session_timeout = timeout;
}

void MultiTenantSystem::set_password_policy(size_t min_length, bool require_special_chars) {
    pimpl_->min_password_length = min_length;
    pimpl_->require_special_chars = require_special_chars;
}

void MultiTenantSystem::set_default_tenant_config(const TenantConfig& config) {
    pimpl_->default_tenant_config = config;
}

// Maintenance
void MultiTenantSystem::cleanup_expired_sessions() {
    std::lock_guard<std::shared_mutex> lock(pimpl_->sessions_mutex);

    auto now = std::chrono::system_clock::now();
    for (auto it = pimpl_->sessions.begin(); it != pimpl_->sessions.end(); ) {
        if (!it->second.is_active || it->second.expires_at < now) {
            it = pimpl_->sessions.erase(it);
        } else {
            ++it;
        }
    }
}

void MultiTenantSystem::cleanup_inactive_tenants() {
    // Implementation for cleaning up inactive tenants
    // This would involve checking last activity and subscription status
}

bool MultiTenantSystem::backup_tenant_data(const std::string& tenant_id, const std::string& backup_path) {
    // Implementation for tenant data backup
    // This would serialize tenant data to a file
    return true;
}

bool MultiTenantSystem::restore_tenant_data(const std::string& tenant_id, const std::string& backup_path) {
    // Implementation for tenant data restoration
    // This would deserialize tenant data from a file
    return true;
}

// Statistics
MultiTenantSystem::SystemStatistics MultiTenantSystem::get_system_statistics() const {
    SystemStatistics stats;

    {
        std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);
        stats.total_tenants = pimpl_->tenants.size();
        for (const auto& [tenant_id, config] : pimpl_->tenants) {
            if (config.is_active) {
                stats.active_tenants++;
            }
        }
    }

    {
        std::shared_lock<std::shared_mutex> lock(pimpl_->users_mutex);
        stats.total_users = pimpl_->users.size();
    }

    {
        std::shared_lock<std::shared_mutex> lock(pimpl_->sessions_mutex);
        for (const auto& [session_id, session] : pimpl_->sessions) {
            if (session.is_active) {
                stats.active_sessions++;
            }
        }
    }

    {
        std::shared_lock<std::mutex> lock(pimpl_->audit_mutex);
        stats.total_audit_events = pimpl_->audit_events.size();
    }

    return stats;
}

// Internal helper functions
std::string MultiTenantSystem::hash_password(const std::string& password) const {
    return ::turbo_snail::enterprise::hash_password(password);
}

bool MultiTenantSystem::verify_password(const std::string& password, const std::string& hash) const {
    return hash_password(password) == hash;
}

std::string MultiTenantSystem::generate_session_id() const {
    return generate_uuid();
}

void MultiTenantSystem::cleanup_thread_func() {
    while (!pimpl_->should_stop) {
        std::this_thread::sleep_for(std::chrono::minutes(5));
        cleanup_expired_sessions();
        cleanup_inactive_tenants();
    }
}

void MultiTenantSystem::log_security_event(const std::string& event_type, const std::string& user_id,
                                          const std::string& description, const std::string& ip_address) {
    AuditEvent event{
        AuditEvent::Type::SECURITY_VIOLATION,
        "", // tenant_id will be filled from user
        user_id,
        description,
        {},
        std::chrono::system_clock::now(),
        ip_address,
        ""
    };
    log_audit_event(event);
}

// Validation functions
bool MultiTenantSystem::validate_tenant_config(const TenantConfig& config) const {
    if (config.tenant_id.empty() || config.tenant_name.empty()) {
        return false;
    }

    if (!validate_email(config.contact_email)) {
        return false;
    }

    if (config.max_users == 0 || config.max_printers == 0 ||
        config.max_storage_gb == 0 || config.max_concurrent_jobs == 0) {
        return false;
    }

    return true;
}

bool MultiTenantSystem::validate_user_config(const User& user) const {
    if (user.username.empty() || user.email.empty()) {
        return false;
    }

    if (!validate_email(user.email)) {
        return false;
    }

    return true;
}

bool MultiTenantSystem::validate_password_policy(const std::string& password) const {
    if (password.length() < pimpl_->min_password_length) {
        return false;
    }

    if (pimpl_->require_special_chars) {
        bool has_special = false;
        for (char c : password) {
            if (!std::isalnum(c)) {
                has_special = true;
                break;
            }
        }
        if (!has_special) {
            return false;
        }
    }

    return true;
}

// Resource checking functions
bool MultiTenantSystem::can_create_user(const std::string& tenant_id) const {
    return check_resource_quota(tenant_id, "users");
}

bool MultiTenantSystem::can_register_printer(const std::string& tenant_id) const {
    return check_resource_quota(tenant_id, "printers");
}

bool MultiTenantSystem::can_use_storage(const std::string& tenant_id, size_t required_gb) const {
    std::shared_lock<std::shared_mutex> lock(pimpl_->tenants_mutex);

    auto tenant_it = pimpl_->tenants.find(tenant_id);
    if (tenant_it == pimpl_->tenants.end()) {
        return false;
    }

    const TenantConfig& config = tenant_it->second;
    const ResourceQuota& quota = pimpl_->quotas.at(tenant_id);

    return (quota.storage_used_gb + required_gb) <= config.max_storage_gb;
}

bool MultiTenantSystem::can_start_job(const std::string& tenant_id) const {
    return check_resource_quota(tenant_id, "jobs");
}

// Helper functions
std::string role_to_string(MultiTenantSystem::User::Role role) {
    switch (role) {
        case MultiTenantSystem::User::Role::ADMIN: return "ADMIN";
        case MultiTenantSystem::User::Role::MANAGER: return "MANAGER";
        case MultiTenantSystem::User::Role::OPERATOR: return "OPERATOR";
        case MultiTenantSystem::User::Role::VIEWER: return "VIEWER";
        case MultiTenantSystem::User::Role::API_ONLY: return "API_ONLY";
        default: return "UNKNOWN";
    }
}

MultiTenantSystem::User::Role string_to_role(const std::string& str) {
    if (str == "ADMIN") return MultiTenantSystem::User::Role::ADMIN;
    if (str == "MANAGER") return MultiTenantSystem::User::Role::MANAGER;
    if (str == "OPERATOR") return MultiTenantSystem::User::Role::OPERATOR;
    if (str == "VIEWER") return MultiTenantSystem::User::Role::VIEWER;
    if (str == "API_ONLY") return MultiTenantSystem::User::Role::API_ONLY;
    return MultiTenantSystem::User::Role::VIEWER;
}

std::string event_type_to_string(MultiTenantSystem::AuditEvent::Type type) {
    switch (type) {
        case MultiTenantSystem::AuditEvent::Type::USER_LOGIN: return "USER_LOGIN";
        case MultiTenantSystem::AuditEvent::Type::USER_LOGOUT: return "USER_LOGOUT";
        case MultiTenantSystem::AuditEvent::Type::PERMISSION_CHANGE: return "PERMISSION_CHANGE";
        case MultiTenantSystem::AuditEvent::Type::RESOURCE_ALLOCATION: return "RESOURCE_ALLOCATION";
        case MultiTenantSystem::AuditEvent::Type::CONFIG_MODIFICATION: return "CONFIG_MODIFICATION";
        case MultiTenantSystem::AuditEvent::Type::DATA_ACCESS: return "DATA_ACCESS";
        case MultiTenantSystem::AuditEvent::Type::SECURITY_VIOLATION: return "SECURITY_VIOLATION";
        case MultiTenantSystem::AuditEvent::Type::SYSTEM_EVENT: return "SYSTEM_EVENT";
        default: return "UNKNOWN";
    }
}

MultiTenantSystem::AuditEvent::Type string_to_event_type(const std::string& str) {
    if (str == "USER_LOGIN") return MultiTenantSystem::AuditEvent::Type::USER_LOGIN;
    if (str == "USER_LOGOUT") return MultiTenantSystem::AuditEvent::Type::USER_LOGOUT;
    if (str == "PERMISSION_CHANGE") return MultiTenantSystem::AuditEvent::Type::PERMISSION_CHANGE;
    if (str == "RESOURCE_ALLOCATION") return MultiTenantSystem::AuditEvent::Type::RESOURCE_ALLOCATION;
    if (str == "CONFIG_MODIFICATION") return MultiTenantSystem::AuditEvent::Type::CONFIG_MODIFICATION;
    if (str == "DATA_ACCESS") return MultiTenantSystem::AuditEvent::Type::DATA_ACCESS;
    if (str == "SECURITY_VIOLATION") return MultiTenantSystem::AuditEvent::Type::SECURITY_VIOLATION;
    if (str == "SYSTEM_EVENT") return MultiTenantSystem::AuditEvent::Type::SYSTEM_EVENT;
    return MultiTenantSystem::AuditEvent::Type::SYSTEM_EVENT;
}

} // namespace enterprise
} // namespace turbo_snail