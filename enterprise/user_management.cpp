#include "user_management.hpp"
#include "enterprise_core.hpp"
#include <sstream>
#include <random>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <jwt-cpp/jwt.h>
#include <bcrypt/BCrypt.hpp>
#include <base64.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace enterprise {

// Default system roles and permissions
namespace defaults {

const std::vector<Permission> SYSTEM_PERMISSIONS = {
    {"user.create", "Create Users", "Create new user accounts", "users", "create", {}},
    {"user.read", "Read Users", "View user information", "users", "read", {}},
    {"user.update", "Update Users", "Modify user accounts", "users", "update", {}},
    {"user.delete", "Delete Users", "Remove user accounts", "users", "delete", {}},
    {"role.create", "Create Roles", "Create new roles", "roles", "create", {}},
    {"role.read", "Read Roles", "View role information", "roles", "read", {}},
    {"role.update", "Update Roles", "Modify roles", "roles", "update", {}},
    {"role.delete", "Delete Roles", "Remove roles", "roles", "delete", {}},
    {"tenant.create", "Create Tenants", "Create new tenants", "tenants", "create", {}},
    {"tenant.read", "Read Tenants", "View tenant information", "tenants", "read", {}},
    {"tenant.update", "Update Tenants", "Modify tenants", "tenants", "update", {}},
    {"tenant.delete", "Delete Tenants", "Remove tenants", "tenants", "delete", {}},
    {"slicing.execute", "Execute Slicing", "Run slicing operations", "slicing", "execute", {}},
    {"scheduling.manage", "Manage Scheduling", "Manage print scheduling", "scheduling", "manage", {}},
    {"analytics.read", "Read Analytics", "View analytics data", "analytics", "read", {}},
    {"compliance.read", "Read Compliance", "View compliance information", "compliance", "read", {}},
    {"integration.manage", "Manage Integrations", "Manage system integrations", "integrations", "manage", {}},
    {"admin.system", "System Administration", "Full system administration", "system", "admin", {}}
};

const std::vector<Role> SYSTEM_ROLES = {
    {"super_admin", "Super Administrator", "Full system access with all permissions",
     {"user.create", "user.read", "user.update", "user.delete", "role.create", "role.read", "role.update", "role.delete",
      "tenant.create", "tenant.read", "tenant.update", "tenant.delete", "slicing.execute", "scheduling.manage",
      "analytics.read", "compliance.read", "integration.manage", "admin.system"}, true},

    {"tenant_admin", "Tenant Administrator", "Tenant-level administration with full tenant access",
     {"user.create", "user.read", "user.update", "role.read", "role.update", "tenant.read", "tenant.update",
      "slicing.execute", "scheduling.manage", "analytics.read", "compliance.read"}, true},

    {"user_manager", "User Manager", "Manage users within assigned tenant",
     {"user.create", "user.read", "user.update", "role.read", "tenant.read"}, true},

    {"operator", "Operator", "Daily operations and monitoring",
     {"slicing.execute", "scheduling.manage", "analytics.read", "tenant.read"}, true},

    {"viewer", "Viewer", "Read-only access to view data and reports",
     {"user.read", "role.read", "tenant.read", "analytics.read", "compliance.read"}, true}
};

} // namespace defaults

// Password policy checker
class PasswordPolicyChecker {
public:
    static bool validate_password(const std::string& password, const EnterpriseConfig& config) {
        if (password.length() < config.password_policy_min_length) {
            return false;
        }

        bool has_upper = false;
        bool has_lower = false;
        bool has_digit = false;
        bool has_special = false;

        for (char c : password) {
            if (std::isupper(c)) has_upper = true;
            else if (std::islower(c)) has_lower = true;
            else if (std::isdigit(c)) has_digit = true;
            else if (!std::isalnum(c)) has_special = true;
        }

        if (config.password_policy_require_uppercase && !has_upper) return false;
        if (config.password_policy_require_numbers && !has_digit) return false;
        if (config.password_policy_require_special_chars && !has_special) return false;

        return true;
    }

    static std::vector<std::string> get_policy_violations(const std::string& password, const EnterpriseConfig& config) {
        std::vector<std::string> violations;

        if (password.length() < config.password_policy_min_length) {
            violations.push_back("Password must be at least " + std::to_string(config.password_policy_min_length) + " characters");
        }

        bool has_upper = false;
        bool has_lower = false;
        bool has_digit = false;
        bool has_special = false;

        for (char c : password) {
            if (std::isupper(c)) has_upper = true;
            else if (std::islower(c)) has_lower = true;
            else if (std::isdigit(c)) has_digit = true;
            else if (!std::isalnum(c)) has_special = true;
        }

        if (config.password_policy_require_uppercase && !has_upper) {
            violations.push_back("Password must contain at least one uppercase letter");
        }
        if (config.password_policy_require_numbers && !has_digit) {
            violations.push_back("Password must contain at least one number");
        }
        if (config.password_policy_require_special_chars && !has_special) {
            violations.push_back("Password must contain at least one special character");
        }

        return violations;
    }
};

// JWT Token Manager
class JWTManager {
public:
    static std::string generate_token(const UserID& user_id, const TenantID& tenant_id, const std::vector<RoleID>& roles,
                                   const std::chrono::seconds& expiration) {
        auto token = jwt::create()
            .set_issuer("turbo-snail")
            .set_type("JWS")
            .set_payload_claim("user_id", jwt::claim(user_id))
            .set_payload_claim("tenant_id", jwt::claim(tenant_id))
            .set_payload_claim("roles", jwt::claim(json(roles).dump()))
            .set_issued_at(std::chrono::system_clock::now())
            .set_expires_at(std::chrono::system_clock::now() + expiration)
            .sign(jwt::algorithm::hs256{"turbo-snail-secret-key"});

        return token;
    }

    static std::optional<json> verify_token(const std::string& token) {
        try {
            auto decoded = jwt::decode(token);
            auto verifier = jwt::verify()
                .allow_algorithm(jwt::algorithm::hs256{"turbo-snail-secret-key"})
                .with_issuer("turbo-snail");

            verifier.verify(decoded);

            json payload;
            for (auto& claim : decoded.get_payload_claims()) {
                payload[claim.first] = claim.second.to_json();
            }

            return payload;
        } catch (const std::exception& e) {
            return std::nullopt;
        }
    }
};

// Database storage interface
class UserDatabase {
private:
    mutable std::shared_mutex mutex_;
    std::unordered_map<UserID, UserProfile> users_;
    std::unordered_map<UserID, UserCredentials> credentials_;
    std::unordered_map<RoleID, Role> roles_;
    std::unordered_map<PermissionID, Permission> permissions_;
    std::unordered_map<TenantID, Tenant> tenants_;
    std::unordered_map<SessionID, UserSession> sessions_;
    std::unordered_map<std::string, UserID> username_to_id_;
    std::unordered_map<UserID, std::set<RoleID>> user_roles_;
    std::unordered_map<UserID, std::set<TenantID>> user_tenants_;

public:
    bool save_user(const UserProfile& user) {
        std::unique_lock lock(mutex_);
        users_[user.user_id] = user;
        username_to_id_[user.username] = user.user_id;
        return true;
    }

    bool save_credentials(const UserCredentials& creds) {
        std::unique_lock lock(mutex_);
        credentials_[creds.user_id] = creds;
        return true;
    }

    std::optional<UserProfile> get_user(const UserID& user_id) const {
        std::shared_lock lock(mutex_);
        auto it = users_.find(user_id);
        if (it != users_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::optional<UserProfile> get_user_by_username(const std::string& username) const {
        std::shared_lock lock(mutex_);
        auto it = username_to_id_.find(username);
        if (it != username_to_id_.end()) {
            return get_user(it->second);
        }
        return std::nullopt;
    }

    std::optional<UserCredentials> get_credentials(const UserID& user_id) const {
        std::shared_lock lock(mutex_);
        auto it = credentials_.find(user_id);
        if (it != credentials_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    bool update_user(const UserProfile& user) {
        std::unique_lock lock(mutex_);
        users_[user.user_id] = user;
        return true;
    }

    bool update_credentials(const UserCredentials& creds) {
        std::unique_lock lock(mutex_);
        credentials_[creds.user_id] = creds;
        return true;
    }

    bool delete_user(const UserID& user_id) {
        std::unique_lock lock(mutex_);
        auto user_it = users_.find(user_id);
        if (user_it != users_.end()) {
            username_to_id_.erase(user_it->second.username);
            users_.erase(user_it);
            credentials_.erase(user_id);
            user_roles_.erase(user_id);
            user_tenants_.erase(user_id);
            return true;
        }
        return false;
    }

    // Role management
    bool save_role(const Role& role) {
        std::unique_lock lock(mutex_);
        roles_[role.role_id] = role;
        return true;
    }

    std::optional<Role> get_role(const RoleID& role_id) const {
        std::shared_lock lock(mutex_);
        auto it = roles_.find(role_id);
        if (it != roles_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::vector<Role> get_all_roles() const {
        std::shared_lock lock(mutex_);
        std::vector<Role> result;
        for (const auto& [_, role] : roles_) {
            result.push_back(role);
        }
        return result;
    }

    // Permission management
    bool save_permission(const Permission& permission) {
        std::unique_lock lock(mutex_);
        permissions_[permission.permission_id] = permission;
        return true;
    }

    std::optional<Permission> get_permission(const PermissionID& permission_id) const {
        std::shared_lock lock(mutex_);
        auto it = permissions_.find(permission_id);
        if (it != permissions_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::vector<Permission> get_all_permissions() const {
        std::shared_lock lock(mutex_);
        std::vector<Permission> result;
        for (const auto& [_, permission] : permissions_) {
            result.push_back(permission);
        }
        return result;
    }

    // User-role assignment
    bool assign_role(const UserID& user_id, const RoleID& role_id) {
        std::unique_lock lock(mutex_);
        user_roles_[user_id].insert(role_id);
        return true;
    }

    bool remove_role(const UserID& user_id, const RoleID& role_id) {
        std::unique_lock lock(mutex_);
        auto it = user_roles_.find(user_id);
        if (it != user_roles_.end()) {
            it->second.erase(role_id);
            return true;
        }
        return false;
    }

    std::vector<RoleID> get_user_roles(const UserID& user_id) const {
        std::shared_lock lock(mutex_);
        auto it = user_roles_.find(user_id);
        if (it != user_roles_.end()) {
            return std::vector<RoleID>(it->second.begin(), it->second.end());
        }
        return {};
    }

    // Session management
    bool save_session(const UserSession& session) {
        std::unique_lock lock(mutex_);
        sessions_[session.session_id] = session;
        return true;
    }

    std::optional<UserSession> get_session(const SessionID& session_id) const {
        std::shared_lock lock(mutex_);
        auto it = sessions_.find(session_id);
        if (it != sessions_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    bool delete_session(const SessionID& session_id) {
        std::unique_lock lock(mutex_);
        return sessions_.erase(session_id) > 0;
    }

    std::vector<UserSession> get_user_sessions(const UserID& user_id) const {
        std::shared_lock lock(mutex_);
        std::vector<UserSession> result;
        for (const auto& [_, session] : sessions_) {
            if (session.user_id == user_id && session.is_active) {
                result.push_back(session);
            }
        }
        return result;
    }

    // Tenant management
    bool save_tenant(const Tenant& tenant) {
        std::unique_lock lock(mutex_);
        tenants_[tenant.tenant_id] = tenant;
        return true;
    }

    std::optional<Tenant> get_tenant(const TenantID& tenant_id) const {
        std::shared_lock lock(mutex_);
        auto it = tenants_.find(tenant_id);
        if (it != tenants_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::vector<Tenant> get_all_tenants() const {
        std::shared_lock lock(mutex_);
        std::vector<Tenant> result;
        for (const auto& [_, tenant] : tenants_) {
            result.push_back(tenant);
        }
        return result;
    }

    // User-tenant assignment
    bool add_user_to_tenant(const UserID& user_id, const TenantID& tenant_id) {
        std::unique_lock lock(mutex_);
        user_tenants_[user_id].insert(tenant_id);
        return true;
    }

    bool remove_user_from_tenant(const UserID& user_id, const TenantID& tenant_id) {
        std::unique_lock lock(mutex_);
        auto it = user_tenants_.find(user_id);
        if (it != user_tenants_.end()) {
            it->second.erase(tenant_id);
            return true;
        }
        return false;
    }

    std::vector<TenantID> get_user_tenants(const UserID& user_id) const {
        std::shared_lock lock(mutex_);
        auto it = user_tenants_.find(user_id);
        if (it != user_tenants_.end()) {
            return std::vector<TenantID>(it->second.begin(), it->second.end());
        }
        return {};
    }

    // Data persistence
    bool save_to_file(const std::string& filename) const {
        std::unique_lock lock(mutex_);
        json data;

        // Users
        for (const auto& [id, user] : users_) {
            data["users"][id] = {
                {"user_id", user.user_id},
                {"username", user.username},
                {"email", user.email},
                {"full_name", user.full_name},
                {"department", user.department},
                {"job_title", user.job_title},
                {"phone_number", user.phone_number},
                {"location", user.location},
                {"employee_id", user.employee_id},
                {"created_at", std::chrono::system_clock::to_time_t(user.created_at)},
                {"last_login", std::chrono::system_clock::to_time_t(user.last_login)},
                {"status", static_cast<int>(user.status)},
                {"email_verified", user.email_verified},
                {"phone_verified", user.phone_verified},
                {"custom_attributes", user.custom_attributes}
            };
        }

        // Save to file
        std::ofstream file(filename);
        if (file.is_open()) {
            file << data.dump(4);
            return true;
        }
        return false;
    }

    bool load_from_file(const std::string& filename) {
        std::unique_lock lock(mutex_);
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        json data;
        try {
            file >> data;
        } catch (const json::exception& e) {
            return false;
        }

        // Load users
        if (data.contains("users")) {
            for (const auto& [id, user_data] : data["users"].items()) {
                UserProfile user;
                user.user_id = user_data["user_id"].get<std::string>();
                user.username = user_data["username"].get<std::string>();
                user.email = user_data["email"].get<std::string>();
                user.full_name = user_data["full_name"].get<std::string>();
                user.department = user_data["department"].get<std::string>();
                user.job_title = user_data["job_title"].get<std::string>();
                user.phone_number = user_data["phone_number"].get<std::string>();
                user.location = user_data["location"].get<std::string>();
                user.employee_id = user_data["employee_id"].get<std::string>();
                user.created_at = std::chrono::system_clock::from_time_t(user_data["created_at"].get<time_t>());
                user.last_login = std::chrono::system_clock::from_time_t(user_data["last_login"].get<time_t>());
                user.status = static_cast<UserStatus>(user_data["status"].get<int>());
                user.email_verified = user_data["email_verified"].get<bool>();
                user.phone_verified = user_data["phone_verified"].get<bool>();
                user.custom_attributes = user_data["custom_attributes"].get<std::map<std::string, std::string>>();

                users_[user.user_id] = user;
                username_to_id_[user.username] = user.user_id;
            }
        }

        return true;
    }
};

// Main User Manager implementation
class UserManagerImpl : public UserManager {
private:
    std::unique_ptr<UserDatabase> database_;
    EnterpriseConfig config_;
    bool initialized_ = false;
    std::string data_directory_;

public:
    bool initialize(const EnterpriseConfig& config) override {
        config_ = config;
        data_directory_ = "enterprise_data";

        // Create data directory if it doesn't exist
        std::filesystem::create_directories(data_directory_);

        database_ = std::make_unique<UserDatabase>();

        // Load existing data
        database_->load_from_file(data_directory_ + "/users.json");

        // Initialize system roles and permissions if they don't exist
        initialize_system_data();

        initialized_ = true;
        return true;
    }

    void shutdown() override {
        if (database_ && initialized_) {
            database_->save_to_file(data_directory_ + "/users.json");
        }
        initialized_ = false;
    }

    std::optional<UserID> create_user(const UserProfile& profile, const std::string& password) override {
        if (!initialized_) return std::nullopt;

        // Validate password
        if (!PasswordPolicyChecker::validate_password(password, config_)) {
            return std::nullopt;
        }

        // Generate user ID
        UserID user_id = generate_uuid();
        UserProfile new_user = profile;
        new_user.user_id = user_id;
        new_user.created_at = std::chrono::system_clock::now();
        new_user.status = UserStatus::PENDING_ACTIVATION;

        // Hash password
        std::string salt = generate_salt();
        std::string password_hash = hash_password(password, salt);

        UserCredentials creds;
        creds.user_id = user_id;
        creds.password_hash = password_hash;
        creds.salt = salt;
        creds.failed_login_attempts = 0;
        creds.password_expires = std::chrono::system_clock::now() + std::chrono::hours(24 * 90); // 90 days

        // Save to database
        if (database_->save_user(new_user) && database_->save_credentials(creds)) {
            log_user_action(user_id, "user.created", {{"username", profile.username}});
            return user_id;
        }

        return std::nullopt;
    }

    bool update_user(const UserID& user_id, const UserProfile& profile) override {
        if (!initialized_) return false;

        auto existing_user = database_->get_user(user_id);
        if (!existing_user) {
            return false;
        }

        UserProfile updated_user = profile;
        updated_user.user_id = user_id;
        updated_user.created_at = existing_user->created_at;
        updated_user.last_login = existing_user->last_login;

        if (database_->update_user(updated_user)) {
            log_user_action(user_id, "user.updated", {{"username", profile.username}});
            return true;
        }

        return false;
    }

    bool delete_user(const UserID& user_id) override {
        if (!initialized_) return false;

        auto user = database_->get_user(user_id);
        if (!user) {
            return false;
        }

        if (database_->delete_user(user_id)) {
            log_user_action(user_id, "user.deleted", {{"username", user->username}});
            return true;
        }

        return false;
    }

    std::optional<UserProfile> get_user(const UserID& user_id) const override {
        if (!initialized_) return std::nullopt;
        return database_->get_user(user_id);
    }

    std::vector<UserProfile> get_users_by_tenant(const TenantID& tenant_id) const override {
        std::vector<UserProfile> result;
        // Implementation would filter users by tenant
        return result;
    }

    bool change_password(const UserID& user_id, const std::string& old_password, const std::string& new_password) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        // Verify old password
        if (!verify_password(old_password, creds->password_hash, creds->salt)) {
            creds->failed_login_attempts++;
            database_->update_credentials(*creds);
            return false;
        }

        // Validate new password
        if (!PasswordPolicyChecker::validate_password(new_password, config_)) {
            return false;
        }

        // Update password
        std::string new_salt = generate_salt();
        creds->password_hash = hash_password(new_password, new_salt);
        creds->salt = new_salt;
        creds->failed_login_attempts = 0;
        creds->password_expires = std::chrono::system_clock::now() + std::chrono::hours(24 * 90);
        creds->force_password_change = false;

        if (database_->update_credentials(*creds)) {
            log_user_action(user_id, "password.changed", {});
            return true;
        }

        return false;
    }

    bool reset_password(const UserID& user_id, const std::string& new_password) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        // Validate new password
        if (!PasswordPolicyChecker::validate_password(new_password, config_)) {
            return false;
        }

        // Update password
        std::string new_salt = generate_salt();
        creds->password_hash = hash_password(new_password, new_salt);
        creds->salt = new_salt;
        creds->failed_login_attempts = 0;
        creds->password_expires = std::chrono::system_clock::now() + std::chrono::hours(24 * 90);
        creds->force_password_change = true;

        if (database_->update_credentials(*creds)) {
            log_user_action(user_id, "password.reset", {});
            return true;
        }

        return false;
    }

    bool force_password_change(const UserID& user_id) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        creds->force_password_change = true;
        return database_->update_credentials(*creds);
    }

    std::optional<SessionID> authenticate(const std::string& username, const std::string& password, const std::string& mfa_code) override {
        if (!initialized_) return std::nullopt;

        // Find user by username
        auto user = database_->get_user_by_username(username);
        if (!user) {
            return std::nullopt;
        }

        // Check account status
        if (user->status == UserStatus::LOCKED || user->status == UserStatus::SUSPENDED || user->status == UserStatus::INACTIVE) {
            return std::nullopt;
        }

        auto creds = database_->get_credentials(user->user_id);
        if (!creds) {
            return std::nullopt;
        }

        // Check if account is locked due to failed attempts
        if (creds->failed_login_attempts >= config_.max_login_attempts) {
            auto now = std::chrono::system_clock::now();
            if (now < creds->locked_until) {
                return std::nullopt;
            }
        }

        // Verify password
        if (!verify_password(password, creds->password_hash, creds->salt)) {
            creds->failed_login_attempts++;
            if (creds->failed_login_attempts >= config_.max_login_attempts) {
                creds->locked_until = std::chrono::system_clock::now() + std::chrono::minutes(config_.lockout_duration_minutes);
                user->status = UserStatus::LOCKED;
                database_->update_user(*user);
            }
            database_->update_credentials(*creds);
            log_user_action(user->user_id, "login.failed", {{"reason", "invalid_password"}});
            return std::nullopt;
        }

        // Verify MFA if enabled
        if (creds->mfa_type != MFAType::NONE && !mfa_code.empty()) {
            if (!verify_mfa_code(user->user_id, mfa_code)) {
                log_user_action(user->user_id, "login.failed", {{"reason", "invalid_mfa"}});
                return std::nullopt;
            }
        } else if (creds->mfa_type != MFAType::NONE) {
            log_user_action(user->user_id, "login.failed", {{"reason", "mfa_required"}});
            return std::nullopt;
        }

        // Check if password change is forced
        if (creds->force_password_change || is_password_expired(user->user_id)) {
            log_user_action(user->user_id, "login.password_change_required", {});
            return std::nullopt;
        }

        // Reset failed attempts
        creds->failed_login_attempts = 0;
        database_->update_credentials(*creds);

        // Update last login
        user->last_login = std::chrono::system_clock::now();
        database_->update_user(*user);

        // Get user roles
        auto roles = database_->get_user_roles(user->user_id);

        // Generate session token
        SessionID session_id = generate_uuid();
        auto expires_at = std::chrono::system_clock::now() + std::chrono::minutes(config_.session_timeout_minutes);

        UserSession session;
        session.session_id = session_id;
        session.user_id = user->user_id;
        session.tenant_id = ""; // Would be populated from user's tenant assignment
        session.created_at = std::chrono::system_clock::now();
        session.expires_at = expires_at;
        session.ip_address = ""; // Would be populated from request context
        session.user_agent = ""; // Would be populated from request context
        session.is_active = true;

        database_->save_session(session);

        log_user_action(user->user_id, "login.success", {{"session_id", session_id}});

        return session_id;
    }

    bool validate_session(const SessionID& session_id) override {
        if (!initialized_) return false;

        auto session = database_->get_session(session_id);
        if (!session || !session->is_active) {
            return false;
        }

        // Check if session is expired
        if (std::chrono::system_clock::now() > session->expires_at) {
            session->is_active = false;
            database_->save_session(*session);
            return false;
        }

        return true;
    }

    bool terminate_session(const SessionID& session_id) override {
        if (!initialized_) return false;

        auto session = database_->get_session(session_id);
        if (!session) {
            return false;
        }

        session->is_active = false;
        database_->save_session(*session);

        log_user_action(session->user_id, "session.terminated", {{"session_id", session_id}});
        return true;
    }

    std::optional<UserSession> get_session(const SessionID& session_id) const override {
        if (!initialized_) return std::nullopt;
        return database_->get_session(session_id);
    }

    std::vector<UserSession> get_user_sessions(const UserID& user_id) const override {
        if (!initialized_) return {};
        return database_->get_user_sessions(user_id);
    }

    bool assign_role(const UserID& user_id, const RoleID& role_id) override {
        if (!initialized_) return false;

        if (database_->assign_role(user_id, role_id)) {
            log_user_action(user_id, "role.assigned", {{"role_id", role_id}});
            return true;
        }

        return false;
    }

    bool remove_role(const UserID& user_id, const RoleID& role_id) override {
        if (!initialized_) return false;

        if (database_->remove_role(user_id, role_id)) {
            log_user_action(user_id, "role.removed", {{"role_id", role_id}});
            return true;
        }

        return false;
    }

    std::vector<RoleID> get_user_roles(const UserID& user_id) const override {
        if (!initialized_) return {};
        return database_->get_user_roles(user_id);
    }

    bool has_role(const UserID& user_id, const RoleID& role_id) const override {
        auto roles = get_user_roles(user_id);
        return std::find(roles.begin(), roles.end(), role_id) != roles.end();
    }

    std::vector<PermissionID> get_user_permissions(const UserID& user_id) const override {
        std::vector<PermissionID> permissions;
        auto roles = get_user_roles(user_id);

        for (const auto& role_id : roles) {
            auto role = database_->get_role(role_id);
            if (role) {
                permissions.insert(permissions.end(), role->permissions.begin(), role->permissions.end());
            }
        }

        // Remove duplicates
        std::sort(permissions.begin(), permissions.end());
        permissions.erase(std::unique(permissions.begin(), permissions.end()), permissions.end());

        return permissions;
    }

    bool has_permission(const UserID& user_id, const PermissionID& permission_id) const override {
        auto permissions = get_user_permissions(user_id);
        return std::find(permissions.begin(), permissions.end(), permission_id) != permissions.end();
    }

    bool check_permission(const EnterpriseContext& context, const PermissionID& permission_id) const override {
        return has_permission(context.user_id, permission_id);
    }

    bool create_role(const Role& role) override {
        if (!initialized_) return false;

        Role new_role = role;
        new_role.created_at = std::chrono::system_clock::now();
        new_role.modified_at = new_role.created_at;

        if (database_->save_role(new_role)) {
            log_user_action("", "role.created", {{"role_id", role.role_id}});
            return true;
        }

        return false;
    }

    bool update_role(const RoleID& role_id, const Role& role) override {
        if (!initialized_) return false;

        Role updated_role = role;
        updated_role.role_id = role_id;
        updated_role.modified_at = std::chrono::system_clock::now();

        if (database_->save_role(updated_role)) {
            log_user_action("", "role.updated", {{"role_id", role_id}});
            return true;
        }

        return false;
    }

    bool delete_role(const RoleID& role_id) override {
        if (!initialized_) return false;

        auto role = database_->get_role(role_id);
        if (!role || role->is_system_role) {
            return false;
        }

        // Implementation would remove role from database
        log_user_action("", "role.deleted", {{"role_id", role_id}});
        return true;
    }

    std::optional<Role> get_role(const RoleID& role_id) const override {
        if (!initialized_) return std::nullopt;
        return database_->get_role(role_id);
    }

    std::vector<Role> get_all_roles() const override {
        if (!initialized_) return {};
        return database_->get_all_roles();
    }

    bool add_permission_to_role(const RoleID& role_id, const PermissionID& permission_id) override {
        if (!initialized_) return false;

        auto role = database_->get_role(role_id);
        if (!role) {
            return false;
        }

        role->permissions.insert(permission_id);
        role->modified_at = std::chrono::system_clock::now();

        if (database_->save_role(*role)) {
            log_user_action("", "role.permission_added", {{"role_id", role_id}, {"permission_id", permission_id}});
            return true;
        }

        return false;
    }

    bool remove_permission_from_role(const RoleID& role_id, const PermissionID& permission_id) override {
        if (!initialized_) return false;

        auto role = database_->get_role(role_id);
        if (!role) {
            return false;
        }

        role->permissions.erase(permission_id);
        role->modified_at = std::chrono::system_clock::now();

        if (database_->save_role(*role)) {
            log_user_action("", "role.permission_removed", {{"role_id", role_id}, {"permission_id", permission_id}});
            return true;
        }

        return false;
    }

    bool create_permission(const Permission& permission) override {
        if (!initialized_) return false;

        Permission new_permission = permission;
        // Would save to database
        log_user_action("", "permission.created", {{"permission_id", permission.permission_id}});
        return true;
    }

    bool update_permission(const PermissionID& permission_id, const Permission& permission) override {
        if (!initialized_) return false;

        // Would update in database
        log_user_action("", "permission.updated", {{"permission_id", permission_id}});
        return true;
    }

    bool delete_permission(const PermissionID& permission_id) override {
        if (!initialized_) return false;

        // Would remove from database
        log_user_action("", "permission.deleted", {{"permission_id", permission_id}});
        return true;
    }

    std::optional<Permission> get_permission(const PermissionID& permission_id) const override {
        if (!initialized_) return std::nullopt;
        return database_->get_permission(permission_id);
    }

    std::vector<Permission> get_all_permissions() const override {
        if (!initialized_) return {};
        return database_->get_all_permissions();
    }

    bool create_tenant(const Tenant& tenant) override {
        if (!initialized_) return false;

        Tenant new_tenant = tenant;
        new_tenant.created_at = std::chrono::system_clock::now();

        if (database_->save_tenant(new_tenant)) {
            log_user_action("", "tenant.created", {{"tenant_id", tenant.tenant_id}});
            return true;
        }

        return false;
    }

    bool update_tenant(const TenantID& tenant_id, const Tenant& tenant) override {
        if (!initialized_) return false;

        Tenant updated_tenant = tenant;
        updated_tenant.tenant_id = tenant_id;

        if (database_->save_tenant(updated_tenant)) {
            log_user_action("", "tenant.updated", {{"tenant_id", tenant_id}});
            return true;
        }

        return false;
    }

    bool delete_tenant(const TenantID& tenant_id) override {
        if (!initialized_) return false;

        // Would remove from database
        log_user_action("", "tenant.deleted", {{"tenant_id", tenant_id}});
        return true;
    }

    std::optional<Tenant> get_tenant(const TenantID& tenant_id) const override {
        if (!initialized_) return std::nullopt;
        return database_->get_tenant(tenant_id);
    }

    std::vector<Tenant> get_all_tenants() const override {
        if (!initialized_) return {};
        return database_->get_all_tenants();
    }

    bool add_user_to_tenant(const UserID& user_id, const TenantID& tenant_id) override {
        if (!initialized_) return false;

        if (database_->add_user_to_tenant(user_id, tenant_id)) {
            log_user_action(user_id, "tenant.joined", {{"tenant_id", tenant_id}});
            return true;
        }

        return false;
    }

    bool remove_user_from_tenant(const UserID& user_id, const TenantID& tenant_id) override {
        if (!initialized_) return false;

        if (database_->remove_user_from_tenant(user_id, tenant_id)) {
            log_user_action(user_id, "tenant.left", {{"tenant_id", tenant_id}});
            return true;
        }

        return false;
    }

    std::vector<UserProfile> search_users(const std::string& query, const TenantID& tenant_id) const override {
        std::vector<UserProfile> results;
        // Implementation would search users by name, email, etc.
        return results;
    }

    std::vector<UserProfile> get_users_by_status(UserStatus status, const TenantID& tenant_id) const override {
        std::vector<UserProfile> results;
        // Implementation would filter users by status
        return results;
    }

    std::vector<UserProfile> get_users_by_department(const std::string& department, const TenantID& tenant_id) const override {
        std::vector<UserProfile> results;
        // Implementation would filter users by department
        return results;
    }

    bool activate_user(const UserID& user_id) override {
        return update_user_status(user_id, UserStatus::ACTIVE);
    }

    bool deactivate_user(const UserID& user_id) override {
        return update_user_status(user_id, UserStatus::INACTIVE);
    }

    bool suspend_user(const UserID& user_id, const std::string& reason) override {
        return update_user_status(user_id, UserStatus::SUSPENDED);
    }

    bool unsuspend_user(const UserID& user_id) override {
        return update_user_status(user_id, UserStatus::ACTIVE);
    }

    bool lock_user(const UserID& user_id, int duration_minutes) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        creds->locked_until = std::chrono::system_clock::now() + std::chrono::minutes(duration_minutes);
        database_->update_credentials(*creds);

        auto user = database_->get_user(user_id);
        if (user) {
            user->status = UserStatus::LOCKED;
            database_->update_user(*user);
        }

        log_user_action(user_id, "user.locked", {{"duration_minutes", std::to_string(duration_minutes)}});
        return true;
    }

    bool unlock_user(const UserID& user_id) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (creds) {
            creds->failed_login_attempts = 0;
            creds->locked_until = std::chrono::system_clock::time_point{};
            database_->update_credentials(*creds);
        }

        return update_user_status(user_id, UserStatus::ACTIVE);
    }

    bool enable_mfa(const UserID& user_id, MFAType mfa_type, const std::string& secret) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        creds->mfa_type = mfa_type;
        creds->mfa_secret = secret.empty() ? generate_totp_secret() : secret;

        if (database_->update_credentials(*creds)) {
            log_user_action(user_id, "mfa.enabled", {{"type", std::to_string(static_cast<int>(mfa_type))}});
            return true;
        }

        return false;
    }

    bool disable_mfa(const UserID& user_id) override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        creds->mfa_type = MFAType::NONE;
        creds->mfa_secret = "";

        if (database_->update_credentials(*creds)) {
            log_user_action(user_id, "mfa.disabled", {});
            return true;
        }

        return false;
    }

    bool verify_mfa_code(const UserID& user_id, const std::string& code) const override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds || creds->mfa_type == MFAType::NONE) {
            return false;
        }

        // Implementation would verify TOTP code
        // For now, accept any 6-digit code for demonstration
        return code.length() == 6 && std::all_of(code.begin(), code.end(), ::isdigit);
    }

    std::optional<std::string> generate_mfa_secret(const UserID& user_id) const override {
        if (!initialized_) return std::nullopt;

        return generate_totp_secret();
    }

    void log_user_action(const UserID& user_id, const std::string& action, const std::map<std::string, std::string>& metadata) override {
        // Implementation would log to audit system
        // For now, just create a log entry
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::system_clock::to_time_t(now);

        std::cout << "[AUDIT] " << std::put_time(std::localtime(&timestamp), "%Y-%m-%d %H:%M:%S")
                  << " User: " << user_id << " Action: " << action;

        if (!metadata.empty()) {
            std::cout << " Metadata: {";
            for (const auto& [key, value] : metadata) {
                std::cout << key << "=" << value << ",";
            }
            std::cout << "}";
        }
        std::cout << std::endl;
    }

    std::vector<std::map<std::string, std::string>> get_user_audit_log(const UserID& user_id, int limit) const override {
        // Implementation would retrieve from audit database
        return {};
    }

    bool enforce_password_policy(const std::string& password) const override {
        return PasswordPolicyChecker::validate_password(password, config_);
    }

    bool is_password_expired(const UserID& user_id) const override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        return std::chrono::system_clock::now() > creds->password_expires;
    }

    int get_failed_login_attempts(const UserID& user_id) const override {
        if (!initialized_) return 0;

        auto creds = database_->get_credentials(user_id);
        return creds ? creds->failed_login_attempts : 0;
    }

    bool is_account_locked(const UserID& user_id) const override {
        if (!initialized_) return false;

        auto creds = database_->get_credentials(user_id);
        if (!creds) {
            return false;
        }

        return creds->failed_login_attempts >= config_.max_login_attempts &&
               std::chrono::system_clock::now() < creds->locked_until;
    }

    int get_active_user_count(const TenantID& tenant_id) const override {
        return get_users_by_status(UserStatus::ACTIVE, tenant_id).size();
    }

    int get_total_user_count(const TenantID& tenant_id) const override {
        // Implementation would count all users
        return 0;
    }

    std::map<UserStatus, int> get_user_status_distribution(const TenantID& tenant_id) const override {
        std::map<UserStatus, int> distribution;
        // Implementation would count users by status
        return distribution;
    }

    std::map<std::string, int> get_department_statistics(const TenantID& tenant_id) const override {
        std::map<std::string, int> stats;
        // Implementation would count users by department
        return stats;
    }

private:
    void initialize_system_data() {
        // Create system permissions if they don't exist
        for (const auto& permission : defaults::SYSTEM_PERMISSIONS) {
            if (!database_->get_permission(permission.permission_id)) {
                database_->save_permission(permission);
            }
        }

        // Create system roles if they don't exist
        for (const auto& role : defaults::SYSTEM_ROLES) {
            if (!database_->get_role(role.role_id)) {
                database_->save_role(role);
            }
        }
    }

    bool update_user_status(const UserID& user_id, UserStatus status) {
        if (!initialized_) return false;

        auto user = database_->get_user(user_id);
        if (!user) {
            return false;
        }

        user->status = status;
        if (database_->update_user(*user)) {
            log_user_action(user_id, "status.changed", {{"new_status", std::to_string(static_cast<int>(status))}});
            return true;
        }

        return false;
    }

    std::string generate_uuid() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        static const char* hex_chars = "0123456789abcdef";

        std::string uuid;
        for (int i = 0; i < 36; ++i) {
            if (i == 8 || i == 13 || i == 18 || i == 23) {
                uuid += '-';
            } else {
                uuid += hex_chars[dis(gen)];
            }
        }
        return uuid;
    }

    std::string generate_salt() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 255);

        std::string salt;
        for (int i = 0; i < 32; ++i) {
            salt += static_cast<char>(dis(gen));
        }
        return salt;
    }

    std::string hash_password(const std::string& password, const std::string& salt) {
        // Use bcrypt for password hashing
        return bcrypt::generateHash(password + salt);
    }

    bool verify_password(const std::string& password, const std::string& hash, const std::string& salt) {
        return bcrypt::validatePassword(password + salt, hash);
    }

    std::string generate_totp_secret() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 31);
        static const char* base32_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

        std::string secret;
        for (int i = 0; i < 32; ++i) {
            secret += base32_chars[dis(gen)];
        }
        return secret;
    }
};

// Factory function
std::unique_ptr<UserManager> create_user_manager() {
    return std::make_unique<UserManagerImpl>();
}

} // namespace enterprise
} // namespace turbo_snail