#pragma once

#include "../enterprise_core.hpp"
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <openssl/rand.h>
#include <curl/curl.h>
#include <jwt-cpp/jwt.h>
#include <ldap.h>

namespace turbo_snail {
namespace enterprise {

// Security event types
enum class SecurityEventType {
    AUTHENTICATION_SUCCESS,
    AUTHENTICATION_FAILURE,
    AUTHORIZATION_SUCCESS,
    AUTHORIZATION_FAILURE,
    DATA_ACCESS,
    DATA_MODIFICATION,
    CONFIGURATION_CHANGE,
    SECURITY_ALERT,
    BREACH_DETECTED,
    POLICY_VIOLATION,
    AUDIT_LOG_ACCESS
};

// Security alert levels
enum class SecurityAlertLevel {
    LOW,
    MEDIUM,
    HIGH,
    CRITICAL,
    EMERGENCY
};

// Authentication methods
enum class AuthMethod {
    PASSWORD,
    MFA,
    LDAP,
    SAML,
    OAUTH,
    JWT,
    API_KEY,
    CERTIFICATE,
    BIOMETRIC
};

// Encryption algorithms
enum class EncryptionAlgorithm {
    AES_256_GCM,
    AES_256_CBC,
    RSA_2048,
    RSA_4096,
    ECC_P256,
    CHACHA20_POLY1305
};

// Security policy types
enum class SecurityPolicyType {
    PASSWORD_POLICY,
    ACCESS_POLICY,
    DATA_POLICY,
    NETWORK_POLICY,
    ENCRYPTION_POLICY,
    AUDIT_POLICY,
    COMPLIANCE_POLICY
};

// Security audit entry
struct SecurityAuditEntry {
    AuditLogID audit_id;
    std::chrono::system_clock::time_point timestamp;
    SecurityEventType event_type;
    SecurityAlertLevel alert_level;
    UserID user_id;
    TenantID tenant_id;
    std::string source_ip;
    std::string user_agent;
    std::string resource;
    std::string action;
    bool success;
    std::string description;
    std::map<std::string, std::string> metadata;
    AuthMethod auth_method;
};

// Security policy
struct SecurityPolicy {
    std::string policy_id;
    std::string name;
    std::string description;
    SecurityPolicyType policy_type;
    bool enabled;
    json rules;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::vector<std::string> affected_resources;
};

// Encryption key
struct EncryptionKey {
    std::string key_id;
    EncryptionAlgorithm algorithm;
    std::vector<unsigned char> key_data;
    std::vector<unsigned char> iv_data;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_active;
    std::string description;
};

// Security alert
struct SecurityAlert {
    std::string alert_id;
    SecurityAlertLevel level;
    std::string title;
    std::string description;
    std::chrono::system_clock::time_point timestamp;
    UserID user_id;
    TenantID tenant_id;
    std::string source_system;
    std::vector<std::string> affected_resources;
    std::map<std::string, std::string> metadata;
    bool acknowledged;
    UserID acknowledged_by;
    std::chrono::system_clock::time_point acknowledged_at;
    std::string resolution_notes;
};

// Rate limit entry
struct RateLimitEntry {
    std::string key;
    int count;
    std::chrono::system_clock::time_point reset_time;
    int max_requests;
    std::chrono::seconds window_size;
};

// LDAP configuration
struct LDAPConfig {
    std::string server_url;
    int port = 389;
    bool use_ssl = false;
    bool use_tls = true;
    std::string bind_dn;
    std::string bind_password;
    std::string search_base;
    std::string search_filter;
    std::vector<std::string> user_attributes;
    int timeout_seconds = 30;
};

// SAML configuration
struct SAMLConfig {
    std::string idp_entity_id;
    std::string idp_sso_url;
    std::string idp_cert;
    std::string sp_entity_id;
    std::string sp_acs_url;
    std::string sp_slo_url;
    std::string sp_cert;
    std::string sp_key;
    std::string attribute_mapping;
};

// OAuth configuration
struct OAuthConfig {
    std::string provider;
    std::string client_id;
    std::string client_secret;
    std::string auth_url;
    std::string token_url;
    std::string user_info_url;
    std::string redirect_uri;
    std::vector<std::string> scopes;
};

// Security manager interface
class SecurityManager {
public:
    virtual ~SecurityManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // Authentication
    virtual std::optional<std::string> authenticate_password(const std::string& username, const std::string& password) = 0;
    virtual std::optional<std::string> authenticate_mfa(const std::string& username, const std::string& password, const std::string& mfa_code) = 0;
    virtual std::optional<std::string> authenticate_ldap(const std::string& username, const std::string& password) = 0;
    virtual std::optional<std::string> authenticate_saml(const std::string& saml_response) = 0;
    virtual std::optional<std::string> authenticate_oauth(const std::string& provider, const std::string& auth_code) = 0;
    virtual std::optional<std::string> authenticate_jwt(const std::string& jwt_token) = 0;
    virtual bool validate_token(const std::string& token) = 0;
    virtual void revoke_token(const std::string& token) = 0;

    // Authorization
    virtual bool check_permission(const EnterpriseContext& context, const std::string& resource, const std::string& action) = 0;
    virtual bool enforce_policy(const EnterpriseContext& context, const std::string& policy_id) = 0;
    virtual std::vector<std::string> get_user_permissions(const UserID& user_id) = 0;
    virtual std::vector<std::string> get_user_roles(const UserID& user_id) = 0;

    // Encryption/Decryption
    virtual std::string encrypt_data(const std::string& data, const std::string& key_id = "default") = 0;
    virtual std::string decrypt_data(const std::string& encrypted_data, const std::string& key_id = "default") = 0;
    virtual std::string generate_encryption_key(EncryptionAlgorithm algorithm = EncryptionAlgorithm::AES_256_GCM) = 0;
    virtual bool rotate_encryption_key(const std::string& key_id) = 0;
    virtual std::vector<EncryptionKey> get_encryption_keys() = 0;
    virtual bool delete_encryption_key(const std::string& key_id) = 0;

    // Digital signatures
    virtual std::string sign_data(const std::string& data, const std::string& key_id = "default") = 0;
    virtual bool verify_signature(const std::string& data, const std::string& signature, const std::string& key_id = "default") = 0;
    virtual std::string generate_key_pair(EncryptionAlgorithm algorithm = EncryptionAlgorithm::RSA_2048) = 0;

    // Security policies
    virtual bool create_security_policy(const SecurityPolicy& policy) = 0;
    virtual bool update_security_policy(const std::string& policy_id, const SecurityPolicy& policy) = 0;
    virtual bool delete_security_policy(const std::string& policy_id) = 0;
    virtual std::optional<SecurityPolicy> get_security_policy(const std::string& policy_id) = 0;
    virtual std::vector<SecurityPolicy> get_security_policies() = 0;
    virtual bool evaluate_policy(const EnterpriseContext& context, const std::string& policy_id) = 0;

    // Audit logging
    virtual void log_security_event(const SecurityAuditEntry& entry) = 0;
    virtual std::vector<SecurityAuditEntry> get_audit_log(const std::string& user_id = "",
                                                         const std::chrono::system_clock::time_point& start_time = {},
                                                         const std::chrono::system_clock::time_point& end_time = {},
                                                         int limit = 100) = 0;
    virtual std::vector<SecurityAuditEntry> get_security_events(SecurityEventType event_type, int limit = 100) = 0;

    // Security alerts
    virtual std::string create_security_alert(const SecurityAlert& alert) = 0;
    virtual bool acknowledge_security_alert(const std::string& alert_id, const UserID& acknowledged_by) = 0;
    virtual std::vector<SecurityAlert> get_security_alerts(SecurityAlertLevel min_level = SecurityAlertLevel::LOW,
                                                           bool unacknowledged_only = false) = 0;
    virtual std::vector<SecurityAlert> get_user_security_alerts(const UserID& user_id) = 0;

    // Rate limiting
    virtual bool check_rate_limit(const std::string& key, const std::chrono::seconds& window, int max_requests) = 0;
    virtual void reset_rate_limit(const std::string& key) = 0;
    virtual std::map<std::string, RateLimitEntry> get_rate_limits() = 0;

    // Session management
    virtual bool create_session(const std::string& session_id, const UserID& user_id, const std::chrono::seconds& duration) = 0;
    virtual bool validate_session(const std::string& session_id) = 0;
    virtual bool terminate_session(const std::string& session_id) = 0;
    virtual std::vector<std::string> get_user_sessions(const UserID& user_id) = 0;

    // Configuration management
    virtual bool configure_ldap(const LDAPConfig& config) = 0;
    virtual bool configure_saml(const SAMLConfig& config) = 0;
    virtual bool configure_oauth(const std::string& provider, const OAuthConfig& config) = 0;
    virtual bool test_ldap_connection() = 0;
    virtual bool test_saml_configuration() = 0;
    virtual bool test_oauth_configuration(const std::string& provider) = 0;

    // Security monitoring
    virtual bool detect_intrusion(const std::string& source_ip, const std::string& user_agent) = 0;
    virtual bool detect_brute_force(const std::string& username, const std::string& source_ip) = 0;
    virtual bool detect_data_breach(const std::string& resource, const UserID& user_id) = 0;
    virtual bool analyze_security_patterns() = 0;

    // Compliance and reporting
    virtual bool generate_security_report(const std::string& report_type, const std::string& output_path) = 0;
    virtual bool perform_security_assessment() = 0;
    virtual std::map<std::string, int> get_security_metrics() = 0;
    virtual bool export_audit_logs(const std::string& output_path,
                                  const std::chrono::system_clock::time_point& start_time = {},
                                  const std::chrono::system_clock::time_point& end_time = {}) = 0;

    // Key management
    virtual bool initialize_hsm(const std::string& hsm_config) = 0;
    virtual bool backup_keys(const std::string& backup_path) = 0;
    virtual bool restore_keys(const std::string& backup_path) = 0;
    virtual bool perform_key_rotation() = 0;

    // Threat intelligence
    virtual bool update_threat_intelligence() = 0;
    virtual bool is_ip_malicious(const std::string& ip_address) = 0;
    virtual bool is_domain_malicious(const std::string& domain) = 0;
    virtual std::vector<std::string> get_known_malicious_ips() = 0;
    virtual std::vector<std::string> get_known_malicious_domains() = 0;

    // Data privacy
    virtual bool anonymize_data(const std::string& data, const std::string& algorithm = "k_anonymity") = 0;
    virtual bool pseudonymize_data(const std::string& data, const std::string& key) = 0;
    virtual bool encrypt_data_at_rest(const std::string& data_path, const std::string& key_id = "default") = 0;
    virtual bool decrypt_data_at_rest(const std::string& data_path, const std::string& key_id = "default") = 0;
};

// Security manager factory
std::unique_ptr<SecurityManager> create_security_manager();

} // namespace enterprise
} // namespace turbo_snail