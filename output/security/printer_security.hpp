#pragma once

#include <string>
#include <memory>
#include <vector>
#include <map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <functional>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <nlohmann/json.hpp>

namespace turbo_snail::security {

// Security exception types
class SecurityException : public std::exception {
public:
    SecurityException(const std::string& message) : msg_(message) {}
    const char* what() const noexcept override { return msg_.c_str(); }
private:
    std::string msg_;
};

class AuthenticationException : public SecurityException {
public:
    AuthenticationException(const std::string& message) : SecurityException(message) {}
};

class EncryptionException : public SecurityException {
public:
    EncryptionException(const std::string& message) : SecurityException(message) {}
};

// Security levels
enum class SecurityLevel {
    NONE,       // No security (HTTP, no auth)
    BASIC,      // Basic authentication
    STANDARD,   // HTTPS with token auth
    HIGH,       // HTTPS with certificate validation
    MAXIMUM     // HTTPS with mutual TLS and advanced security
};

// Certificate validation result
enum class CertificateValidation {
    VALID,
    INVALID_CHAIN,
    EXPIRED,
    NOT_YET_VALID,
    HOSTNAME_MISMATCH,
    SELF_SIGNED,
    REVOKED,
    UNKNOWN
};

// Authentication token
struct AuthToken {
    std::string access_token;
    std::string refresh_token;
    std::string token_type = "Bearer";
    std::chrono::system_clock::time_point expires_at;
    std::chrono::system_clock::time_point refresh_expires_at;
    std::vector<std::string> scopes;

    bool is_expired() const {
        return std::chrono::system_clock::now() >= expires_at;
    }

    bool needs_refresh() const {
        auto now = std::chrono::system_clock::now();
        auto time_to_expiry = std::chrono::duration_cast<std::chrono::minutes>(expires_at - now);
        return time_to_expiry.count() < 5; // Refresh if less than 5 minutes left
    }
};

// Printer credentials with encryption
struct SecureCredentials {
    std::string username;
    std::string password;
    std::string access_code;
    std::string api_key;
    std::string certificate_path;
    std::string private_key_path;

    // Encryption metadata
    std::string encryption_key_id;
    std::string salt;
    std::string iv;

    // Security flags
    bool encrypted = false;
    bool use_certificate_auth = false;
    bool use_api_key = false;

    // Secure encryption
    bool encrypt(const std::string& master_key);
    bool decrypt(const std::string& master_key);
    nlohmann::json to_json() const;
    static SecureCredentials from_json(const nlohmann::json& json);
};

// Certificate store for validation
class CertificateStore {
public:
    static CertificateStore& instance();

    // Load trusted certificates
    bool load_trusted_certificates(const std::string& cert_path);
    bool load_system_certificates();

    // Certificate validation
    CertificateValidation validate_certificate(const std::string& cert_data);
    CertificateValidation validate_certificate(boost::asio::ssl::verify_context& ctx);

    // Certificate pinning
    bool pin_certificate(const std::string& hostname, const std::string& cert_hash);
    bool verify_pinned_certificate(const std::string& hostname, const std::string& cert_data);

    // Certificate revocation
    bool check_revocation(const std::string& cert_data);

private:
    CertificateStore() = default;

    std::map<std::string, std::string> pinned_certificates_;
    std::vector<std::string> trusted_certs_;
    std::mutex mutex_;
};

// Session management
class SessionManager {
public:
    struct Session {
        std::string session_id;
        std::string printer_id;
        std::string user_id;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point expires_at;
        std::string ip_address;
        std::string user_agent;
        std::map<std::string, std::string> metadata;

        bool is_expired() const {
            return std::chrono::system_clock::now() >= expires_at;
        }

        bool is_valid() const {
            return !is_expired() && !session_id.empty();
        }
    };

    static SessionManager& instance();

    // Session management
    std::string create_session(const std::string& printer_id, const std::string& user_id,
                              const std::string& ip_address, const std::chrono::seconds& duration = std::chrono::hours(24));

    bool validate_session(const std::string& session_id);
    bool extend_session(const std::string& session_id, const std::chrono::seconds& extension);
    bool terminate_session(const std::string& session_id);

    // Session queries
    Session get_session(const std::string& session_id);
    std::vector<Session> get_active_sessions(const std::string& printer_id);
    std::vector<Session> get_user_sessions(const std::string& user_id);

    // Cleanup
    void cleanup_expired_sessions();

private:
    SessionManager() = default;

    std::map<std::string, Session> sessions_;
    std::mutex mutex_;

    std::string generate_session_id();
};

// Authentication service
class AuthenticationService {
public:
    struct AuthConfig {
        SecurityLevel security_level = SecurityLevel::STANDARD;
        bool enforce_https = true;
        bool validate_certificates = true;
        int token_expiry_minutes = 60;
        int refresh_token_expiry_hours = 24;
        int max_login_attempts = 5;
        std::chrono::seconds lockout_duration = std::chrono::minutes(15);
    };

    static AuthenticationService& instance();

    // Configuration
    void configure(const AuthConfig& config);
    const AuthConfig& get_config() const;

    // Authentication methods
    AuthToken authenticate_basic(const std::string& username, const std::string& password);
    AuthToken authenticate_api_key(const std::string& api_key);
    AuthToken authenticate_certificate(const std::string& cert_data);
    AuthToken refresh_token(const std::string& refresh_token);

    // Token validation
    bool validate_token(const std::string& token);
    AuthToken parse_token(const std::string& token);
    std::string generate_token(const std::map<std::string, std::string>& claims);

    // Security checks
    bool check_rate_limit(const std::string& client_ip);
    void record_failed_attempt(const std::string& client_ip);
    void reset_failed_attempts(const std::string& client_ip);
    bool is_rate_limited(const std::string& client_ip);

    // Token management
    void revoke_token(const std::string& token);
    void revoke_all_tokens(const std::string& user_id);
    std::vector<std::string> get_active_tokens(const std::string& user_id);

private:
    AuthenticationService() = default;

    AuthConfig config_;
    std::map<std::string, AuthToken> active_tokens_;
    std::map<std::string, int> failed_attempts_;
    std::map<std::string, std::chrono::system_clock::time_point> last_attempt_;
    std::mutex mutex_;

    // Helper methods
    std::string hash_password(const std::string& password, const std::string& salt);
    std::string generate_salt();
    std::string sign_token(const std::string& payload);
    bool verify_token_signature(const std::string& token);
};

// SSL/TLS context manager
class SSLContextManager {
public:
    static SSLContextManager& instance();

    // Context creation
    std::shared_ptr<boost::asio::ssl::context> create_client_context(SecurityLevel level = SecurityLevel::STANDARD);
    std::shared_ptr<boost::asio::ssl::context> create_server_context(SecurityLevel level = SecurityLevel::STANDARD);

    // Configuration
    void set_certificate_file(const std::string& cert_path);
    void set_private_key_file(const std::string& key_path);
    void set_ca_bundle(const std::string& ca_path);
    void enable_certificate_verification(bool enable);

    // Protocol configuration
    void set_min_protocol_version(int version);
    void set_cipher_list(const std::string& ciphers);
    void enable_strong_ciphers_only(bool enable);

    // Security features
    void enable_session_resumption(bool enable);
    void enable_ocsp_stapling(bool enable);
    void enable_certificate_transparency(bool enable);

private:
    SSLContextManager() = default;

    std::string cert_file_;
    std::string key_file_;
    std::string ca_bundle_;
    bool verify_certificates_ = true;
    int min_protocol_version_ = TLS1_2_VERSION;
    std::string cipher_list_;
    std::mutex mutex_;

    void configure_context(boost::asio::ssl::context& ctx, SecurityLevel level);
};

// Request signing for API security
class RequestSigner {
public:
    enum class SigningMethod {
        HMAC_SHA256,
        HMAC_SHA512,
        RSA_SHA256,
        RSA_SHA512,
        ED25519
    };

    static RequestSigner& instance();

    // Request signing
    std::string sign_request(const std::string& method, const std::string& url,
                            const std::map<std::string, std::string>& headers,
                            const std::string& body, const std::string& secret_key);

    // Request verification
    bool verify_request(const std::string& method, const std::string& url,
                       const std::map<std::string, std::string>& headers,
                       const std::string& body, const std::string& signature,
                       const std::string& secret_key);

    // Configuration
    void set_signing_method(SigningMethod method);
    void set_secret_key(const std::string& key);
    void add_required_headers(const std::vector<std::string>& headers);

private:
    RequestSigner() = default;

    SigningMethod signing_method_ = SigningMethod::HMAC_SHA256;
    std::string secret_key_;
    std::vector<std::string> required_headers_ = {"date", "host"};

    std::string create_canonical_request(const std::string& method, const std::string& url,
                                       const std::map<std::string, std::string>& headers,
                                       const std::string& body);
    std::string hmac_sha256(const std::string& data, const std::string& key);
    std::string hmac_sha512(const std::string& data, const std::string& key);
};

// Input validation and sanitization
class InputValidator {
public:
    static InputValidator& instance();

    // String validation
    bool is_valid_string(const std::string& input, const std::string& pattern);
    bool is_safe_string(const std::string& input);
    bool is_valid_email(const std::string& email);
    bool is_valid_url(const std::string& url);
    bool is_valid_ip_address(const std::string& ip);

    // Numeric validation
    bool is_valid_port(int port);
    bool is_valid_percentage(float value);
    bool is_valid_temperature(float temp);

    // File path validation
    bool is_safe_file_path(const std::string& path);
    bool is_allowed_file_extension(const std::string& filename, const std::vector<std::string>& allowed);

    // Sanitization
    std::string sanitize_string(const std::string& input);
    std::string sanitize_html(const std::string& input);
    std::string sanitize_filename(const std::string& filename);

    // Schema validation
    bool validate_json(const nlohmann::json& data, const nlohmann::json& schema);

    // Custom validation rules
    void add_validation_rule(const std::string& name, std::function<bool(const std::string&)> validator);
    bool validate_custom(const std::string& name, const std::string& input);

private:
    InputValidator() = default;

    std::map<std::string, std::function<bool(const std::string&)>> custom_validators_;
    std::mutex mutex_;
};

// Security audit logging
class SecurityAuditLogger {
public:
    enum class EventType {
        AUTHENTICATION_SUCCESS,
        AUTHENTICATION_FAILURE,
        TOKEN_ISSUED,
        TOKEN_REFRESHED,
        TOKEN_REVOKED,
        CERTIFICATE_VALIDATION,
        SECURITY_VIOLATION,
        RATE_LIMIT_EXCEEDED,
        SESSION_CREATED,
        SESSION_TERMINATED,
        ACCESS_GRANTED,
        ACCESS_DENIED
    };

    struct SecurityEvent {
        EventType type;
        std::string event_id;
        std::chrono::system_clock::time_point timestamp;
        std::string user_id;
        std::string printer_id;
        std::string session_id;
        std::string ip_address;
        std::string user_agent;
        std::string description;
        std::map<std::string, std::string> metadata;
        bool success;
    };

    static SecurityAuditLogger& instance();

    // Event logging
    void log_event(const SecurityEvent& event);
    void log_authentication_success(const std::string& user_id, const std::string& ip_address);
    void log_authentication_failure(const std::string& user_id, const std::string& ip_address, const std::string& reason);
    void log_token_issued(const std::string& user_id, const std::string& token_id);
    void log_security_violation(const std::string& user_id, const std::string& ip_address, const std::string& violation);

    // Query events
    std::vector<SecurityEvent> get_events(const std::chrono::system_clock::time_point& start,
                                         const std::chrono::system_clock::time_point& end);
    std::vector<SecurityEvent> get_user_events(const std::string& user_id);
    std::vector<SecurityEvent> get_printer_events(const std::string& printer_id);

    // Security analytics
    std::map<std::string, int> get_failed_login_attempts(const std::chrono::hours& duration);
    std::vector<std::string> get_suspicious_ips(const std::chrono::hours& duration);

    // Configuration
    void set_log_file(const std::string& file_path);
    void enable_console_logging(bool enable);
    void set_retention_period(const std::chrono::hours& period);

private:
    SecurityAuditLogger() = default;

    std::string log_file_;
    bool console_logging_ = true;
    std::chrono::hours retention_period_ = std::chrono::hours(24 * 30); // 30 days
    std::mutex mutex_;

    std::string generate_event_id();
    std::string event_type_to_string(EventType type);
    void write_event_to_file(const SecurityEvent& event);
};

} // namespace turbo_snail::security