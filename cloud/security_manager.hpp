#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <optional>
#include <variant>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <thread>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace TurboSnail {
namespace Cloud {

/**
 * @brief Security compliance levels and frameworks
 */
enum class SecurityComplianceLevel {
    NONE,
    BASIC,
    STANDARD,
    HIGH,
    MILITARY,
    GOVERNMENT,
    FINANCIAL,
    HEALTHCARE
};

/**
 * @brief Encryption algorithms and standards
 */
enum class EncryptionAlgorithm {
    AES_256_GCM,
    AES_256_CBC,
    CHACHA20_POLY1305,
    RSA_4096,
    ECDSA_P384,
    ED25519,
    X25519,
    SHA3_512,
    SHA3_256,
    BCRYPT,
    ARGON2ID
};

/**
 * @brief Security event types
 */
enum class SecurityEventType {
    AUTHENTICATION_SUCCESS,
    AUTHENTICATION_FAILURE,
    AUTHORIZATION_GRANTED,
    AUTHORIZATION_DENIED,
    ENCRYPTION_SUCCESS,
    ENCRYPTION_FAILURE,
    DECRYPTION_SUCCESS,
    DECRYPTION_FAILURE,
    DATA_ACCESS,
    DATA_MODIFICATION,
    DATA_DELETION,
    SECURITY_BREACH_ATTEMPT,
    SUSPICIOUS_ACTIVITY,
    POLICY_VIOLATION,
    COMPLIANCE_CHECK,
    AUDIT_LOG_ACCESS,
    KEY_ROTATION,
    CERTIFICATE_EXPIRATION,
    NETWORK_CONNECTION,
    NETWORK_DISCONNECTION
};

/**
 * @brief Access control levels
 */
enum class AccessLevel {
    NONE,
    READ_ONLY,
    READ_WRITE,
    ADMIN,
    SUPER_ADMIN,
    SYSTEM
};

/**
 * @brief Security audit severity levels
 */
enum class SecuritySeverity {
    LOW,
    MEDIUM,
    HIGH,
    CRITICAL,
    EMERGENCY
};

/**
 * @brief User authentication methods
 */
enum class AuthMethod {
    PASSWORD,
    TWO_FACTOR,
    BIOMETRIC,
    HARDWARE_TOKEN,
    API_KEY,
    OAUTH,
    SAML,
    CERTIFICATE
};

/**
 * @brief Security threat types
 */
enum class ThreatType {
    BRUTE_FORCE,
    PHISHING,
    MALWARE,
    RANSOMWARE,
    DATA_BREACH,
    MAN_IN_MIDDLE,
    SQL_INJECTION,
    XSS,
    CSRF,
    DDOS,
    ZERO_DAY,
    INSIDER_THREAT,
    SOCIAL_ENGINEERING
};

/**
 * @brief Security policy types
 */
enum class PolicyType {
    PASSWORD_POLICY,
    ACCESS_CONTROL_POLICY,
    DATA_RETENTION_POLICY,
    ENCRYPTION_POLICY,
    NETWORK_POLICY,
    AUDIT_POLICY,
    COMPLIANCE_POLICY,
    INCIDENT_RESPONSE_POLICY,
    BUSINESS_CONTINUITY_POLICY,
    PRIVACY_POLICY
};

/**
 * @brief Security configuration structure
 */
struct SecurityConfig {
    bool enable_encryption = true;
    bool enable_authentication = true;
    bool enable_authorization = true;
    bool enable_audit_logging = true;
    bool enable_threat_detection = true;
    bool enable_compliance_monitoring = true;

    SecurityComplianceLevel compliance_level = SecurityComplianceLevel::STANDARD;
    EncryptionAlgorithm default_encryption = EncryptionAlgorithm::AES_256_GCM;

    int password_min_length = 12;
    bool password_require_special = true;
    bool password_require_numbers = true;
    bool password_require_uppercase = true;
    bool password_require_lowercase = true;

    int max_login_attempts = 5;
    int account_lockout_duration = 900; // 15 minutes
    int session_timeout = 3600; // 1 hour

    bool enable_two_factor = true;
    bool enable_biometric = true;
    bool enable_hardware_tokens = true;

    int key_rotation_days = 90;
    int certificate_renewal_days = 30;
    int audit_log_retention_days = 365;

    bool enable_rate_limiting = true;
    int max_requests_per_minute = 60;
    int max_requests_per_hour = 3600;

    std::vector<SecurityComplianceLevel> required_compliance_levels;
    std::vector<PolicyType> enforced_policies;

    struct NetworkSecurity {
        bool enable_firewall = true;
        bool enable_intrusion_detection = true;
        bool enable_vpn_required = false;
        bool enable_ip_whitelist = false;
        std::vector<std::string> allowed_ips;
        std::vector<std::string> blocked_ips;
    } network_security;

    struct DataSecurity {
        bool enable_data_classification = true;
        bool enable_data_masking = true;
        bool enable_data_loss_prevention = true;
        int data_retention_days = 180;
        bool enable_automatic_backup = true;
        int backup_retention_days = 30;
    } data_security;
};

/**
 * @brief Security event structure
 */
struct SecurityEvent {
    SecurityEventType type;
    SecuritySeverity severity;
    std::string event_id;
    std::string user_id;
    std::string session_id;
    std::string ip_address;
    std::string user_agent;
    std::string resource;
    std::string action;
    std::string description;
    std::map<std::string, std::string> metadata;
    std::chrono::system_clock::time_point timestamp;
    bool requires_investigation = false;
    bool was_successful = true;
};

/**
 * @brief Security threat intelligence
 */
struct ThreatIntelligence {
    ThreatType threat_type;
    std::string source_ip;
    std::string target_resource;
    std::string attack_pattern;
    std::string malware_signature;
    std::chrono::system_clock::time_point detected_at;
    bool is_active = true;
    double confidence_score = 0.0;
    std::vector<std::string> affected_systems;
    std::map<std::string, std::string> indicators;
};

/**
 * @brief Security policy structure
 */
struct SecurityPolicy {
    PolicyType type;
    std::string name;
    std::string description;
    bool is_enabled = true;
    bool is_mandatory = false;
    std::map<std::string, std::variant<std::string, int, bool, double>> rules;
    std::vector<std::string> applies_to_roles;
    std::vector<std::string> applies_to_resources;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::string last_updated_by;
};

/**
 * @brief Compliance framework structure
 */
struct ComplianceFramework {
    std::string name;
    std::string version;
    SecurityComplianceLevel level;
    std::vector<std::string> requirements;
    std::vector<std::string> controls;
    std::map<std::string, bool> compliance_status;
    std::chrono::system_clock::time_point last_assessment;
    std::string assessor;
    bool is_compliant = false;
    std::vector<std::string> non_compliant_items;
    std::vector<std::string> recommendations;
};

/**
 * @brief Security metrics structure
 */
struct SecurityMetrics {
    int total_events = 0;
    int security_incidents = 0;
    int authentication_failures = 0;
    int authorization_failures = 0;
    int threats_detected = 0;
    int policy_violations = 0;
    int compliance_failures = 0;
    double security_score = 100.0;
    std::map<SecurityEventType, int> event_counts;
    std::map<ThreatType, int> threat_counts;
    std::map<SecuritySeverity, int> severity_counts;
    std::chrono::system_clock::time_point calculated_at;
};

/**
 * @brief Security certificate structure
 */
struct SecurityCertificate {
    std::string id;
    std::string common_name;
    std::string issuer;
    std::chrono::system_clock::time_point issued_at;
    std::chrono::system_clock::time_point expires_at;
    std::string public_key;
    std::string signature_algorithm;
    std::vector<std::string> subject_alternative_names;
    bool is_valid = true;
    bool is_expired = false;
    int days_until_expiry = 0;
};

/**
 * @brief Security key structure
 */
struct SecurityKey {
    std::string id;
    std::string key_type;
    std::string algorithm;
    int key_size = 0;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_active = true;
    bool is_expired = false;
    std::map<std::string, std::string> metadata;
};

/**
 * @brief Security audit report structure
 */
struct SecurityAuditReport {
    std::string report_id;
    std::chrono::system_clock::time_point report_period_start;
    std::chrono::system_clock::time_point report_period_end;
    SecurityMetrics metrics;
    std::vector<SecurityEvent> critical_events;
    std::vector<ThreatIntelligence> active_threats;
    std::vector<SecurityPolicy> policy_violations;
    std::vector<ComplianceFramework> compliance_status;
    std::vector<std::string> recommendations;
    std::string generated_by;
    std::chrono::system_clock::time_point generated_at;
    bool requires_action = false;
};

/**
 * @brief Security incident response structure
 */
struct SecurityIncident {
    std::string incident_id;
    ThreatType threat_type;
    SecuritySeverity severity;
    std::string description;
    std::chrono::system_clock::time_point detected_at;
    std::chrono::system_clock::time_point response_started_at;
    std::chrono::system_clock::time_point resolved_at;
    bool is_resolved = false;
    bool is_contained = false;
    std::vector<std::string> affected_systems;
    std::vector<std::string> mitigation_actions;
    std::string assigned_to;
    std::string resolution_notes;
    std::map<std::string, std::string> forensic_data;
};

/**
 * @brief Security Manager for comprehensive security management
 *
 * Handles encryption, authentication, authorization, threat detection,
 * compliance monitoring, and security audit logging.
 */
class SecurityManager {
public:
    SecurityManager(const SecurityConfig& config = SecurityConfig());
    ~SecurityManager();

    // Core Security Operations
    bool initialize();
    void shutdown();

    // Encryption Operations
    std::string encryptData(const std::string& data, const std::string& key_id = "");
    std::string decryptData(const std::string& encrypted_data, const std::string& key_id = "");
    std::string generateKey(EncryptionAlgorithm algorithm = EncryptionAlgorithm::AES_256_GCM);
    bool rotateKey(const std::string& key_id);
    bool revokeKey(const std::string& key_id);

    // Authentication Operations
    bool authenticateUser(const std::string& username, const std::string& password,
                          const std::string& otp = "");
    bool validateSession(const std::string& session_id);
    bool invalidateSession(const std::string& session_id);
    bool refreshSession(const std::string& session_id);

    // Authorization Operations
    bool checkAccess(const std::string& user_id, const std::string& resource,
                     AccessLevel required_level);
    bool grantAccess(const std::string& user_id, const std::string& resource,
                     AccessLevel level);
    bool revokeAccess(const std::string& user_id, const std::string& resource);
    std::vector<std::string> getUserPermissions(const std::string& user_id);

    // Security Event Logging
    void logSecurityEvent(const SecurityEvent& event);
    std::vector<SecurityEvent> getSecurityEvents(
        std::chrono::system_clock::time_point start,
        std::chrono::system_clock::time_point end,
        std::optional<SecurityEventType> type = std::nullopt);

    // Threat Detection
    bool analyzeThreat(const ThreatIntelligence& threat);
    std::vector<ThreatIntelligence> getActiveThreats();
    bool mitigateThreat(const std::string& threat_id);
    bool blockIpAddress(const std::string& ip_address);
    bool unblockIpAddress(const std::string& ip_address);

    // Compliance Management
    bool checkCompliance(const std::string& framework_name);
    std::vector<ComplianceFramework> getComplianceStatus();
    bool generateComplianceReport(const std::string& framework_name);
    bool updateComplianceControls(const std::string& framework_name,
                                 const std::map<std::string, bool>& controls);

    // Security Policy Management
    bool createPolicy(const SecurityPolicy& policy);
    bool updatePolicy(const std::string& policy_id, const SecurityPolicy& policy);
    bool deletePolicy(const std::string& policy_id);
    bool enforcePolicy(const std::string& policy_id, const std::string& target);
    std::vector<SecurityPolicy> getPolicies();

    // Certificate Management
    bool generateCertificate(const std::string& common_name,
                           const std::vector<std::string>& sans = {});
    bool renewCertificate(const std::string& cert_id);
    bool revokeCertificate(const std::string& cert_id);
    std::vector<SecurityCertificate> getCertificates();
    std::vector<SecurityCertificate> getExpiringCertificates(int days_ahead = 30);

    // Security Metrics and Reporting
    SecurityMetrics getSecurityMetrics();
    SecurityAuditReport generateAuditReport(
        std::chrono::system_clock::time_point start,
        std::chrono::system_clock::time_point end);
    std::vector<std::string> getSecurityRecommendations();

    // Incident Response
    SecurityIncident createIncident(const ThreatType& threat_type,
                                  const SecuritySeverity& severity,
                                  const std::string& description);
    bool updateIncident(const std::string& incident_id,
                        const std::map<std::string, std::string>& updates);
    bool resolveIncident(const std::string& incident_id);
    std::vector<SecurityIncident> getActiveIncidents();

    // Security Configuration
    bool updateSecurityConfig(const SecurityConfig& config);
    SecurityConfig getSecurityConfig() const;
    bool validateSecurityConfig(const SecurityConfig& config);

    // Security Scanning
    bool performSecurityScan(const std::string& target);
    std::map<std::string, std::vector<std::string>> getSecurityVulnerabilities();
    bool patchVulnerability(const std::string& vulnerability_id);

    // Rate Limiting
    bool checkRateLimit(const std::string& client_id, const std::string& endpoint);
    void updateRateLimit(const std::string& client_id, const std::string& endpoint);
    void resetRateLimit(const std::string& client_id);

    // Data Protection
    bool classifyData(const std::string& data_id,
                     SecurityComplianceLevel classification);
    bool maskData(const std::string& data_id);
    bool enableDataLossPrevention(const std::string& policy_id);

    // Network Security
    bool configureFirewall(const std::map<std::string, std::string>& rules);
    bool enableIntrusionDetection(const std::string& config_id);
    bool enforceVpnRequirement(bool enforce);

    // Backup and Recovery
    bool createSecurityBackup(const std::string& backup_id);
    bool restoreSecurityBackup(const std::string& backup_id);
    std::vector<std::string> getAvailableBackups();

    // Access Control
    bool createRole(const std::string& role_name,
                   const std::vector<std::string>& permissions);
    bool assignRole(const std::string& user_id, const std::string& role_name);
    bool revokeRole(const std::string& user_id, const std::string& role_name);
    std::vector<std::string> getUserRoles(const std::string& user_id);

    // Security Monitoring
    void startSecurityMonitoring();
    void stopSecurityMonitoring();
    bool isSecurityMonitoringActive() const;
    void setSecurityAlertCallback(std::function<void(const SecurityEvent&)> callback);

    // Audit Trail
    std::vector<SecurityEvent> getAuditTrail(const std::string& user_id);
    bool exportAuditTrail(const std::string& filename,
                         std::chrono::system_clock::time_point start,
                         std::chrono::system_clock::time_point end);

private:
    SecurityConfig config_;
    std::atomic<bool> is_initialized_;
    std::atomic<bool> is_monitoring_;
    std::mutex security_mutex_;
    std::thread monitoring_thread_;

    // Storage for security data
    std::map<std::string, SecurityKey> security_keys_;
    std::map<std::string, SecurityCertificate> certificates_;
    std::map<std::string, SecurityPolicy> policies_;
    std::map<std::string, ComplianceFramework> compliance_frameworks_;
    std::map<std::string, SecurityIncident> incidents_;
    std::vector<SecurityEvent> security_events_;
    std::map<std::string, ThreatIntelligence> active_threats_;

    // Rate limiting
    std::map<std::string, std::map<std::string, std::pair<int, std::chrono::system_clock::time_point>>> rate_limits_;

    // Access control
    std::map<std::string, std::map<std::string, AccessLevel>> access_control_list_;
    std::map<std::string, std::vector<std::string>> user_roles_;
    std::map<std::string, std::vector<std::string>> role_permissions_;

    // Sessions
    std::map<std::string, std::pair<std::string, std::chrono::system_clock::time_point>> active_sessions_;

    // Callback functions
    std::function<void(const SecurityEvent&)> security_alert_callback_;

    // Internal methods
    void monitoringLoop();
    void processSecurityEvents();
    void checkCertificateExpiry();
    void performComplianceChecks();
    void analyzeThreatPatterns();
    void enforceSecurityPolicies();
    void cleanupExpiredSessions();
    void rotateKeysIfNeeded();

    bool validateSecurityEvent(const SecurityEvent& event);
    bool storeSecurityEvent(const SecurityEvent& event);
    bool triggerSecurityAlert(const SecurityEvent& event);

    std::string generateEventId();
    std::string generateIncidentId();
    std::string generateCertificateId();
    std::string generateKeyId();

    bool isIpAddressBlocked(const std::string& ip_address);
    bool isRateLimited(const std::string& client_id, const std::string& endpoint);

    SecuritySeverity calculateEventSeverity(const SecurityEvent& event);
    double calculateSecurityScore(const SecurityMetrics& metrics);

    std::vector<std::string> getComplianceRequirements(SecurityComplianceLevel level);
    bool validateComplianceRequirement(const std::string& requirement);

    // Utility methods
    std::string getCurrentTimestamp();
    std::string hashPassword(const std::string& password, const std::string& salt);
    bool verifyPassword(const std::string& password, const std::string& hash,
                       const std::string& salt);
    std::string generateSalt();
    std::string generateSecureToken();

    // Thread-safe operations
    template<typename T>
    void threadSafeStore(const std::string& key, const T& value,
                        std::map<std::string, T>& storage);

    template<typename T>
    std::optional<T> threadSafeRetrieve(const std::string& key,
                                       const std::map<std::string, T>& storage);

    template<typename T>
    bool threadSafeRemove(const std::string& key, std::map<std::string, T>& storage);
};

} // namespace Cloud
} // namespace TurboSnail