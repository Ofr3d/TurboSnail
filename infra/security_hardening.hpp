#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>
#include <variant>

namespace TurboSnail::Infrastructure {

/**
 * @enum SecurityLevel
 * @brief Security compliance levels
 */
enum class SecurityLevel {
    BASIC,
    STANDARD,
    HIGH,
    CRITICAL,
    MILITARY
};

/**
 * @enum ComplianceStandard
 * @brief Security compliance standards
 */
enum class ComplianceStandard {
    NONE,
    SOC2,
    ISO27001,
    GDPR,
    HIPAA,
    PCI_DSS,
    FEDRAMP,
    NIST_800_53,
    CIS,
    OWASP_TOP_10
};

/**
 * @enum ThreatType
 * @brief Types of security threats
 */
enum class ThreatType {
    MALWARE,
    PHISHING,
    SQL_INJECTION,
    XSS,
    CSRF,
    DDOS,
    BRUTE_FORCE,
    ZERO_DAY,
    INSIDER_THREAT,
    DATA_BREACH,
    MISCONFIGURATION,
    WEAK_CRYPTO
};

/**
 * @struct SecurityPolicy
 * @brief Security policy configuration
 */
struct SecurityPolicy {
    SecurityLevel level = SecurityLevel::STANDARD;
    std::vector<ComplianceStandard> compliance_standards;
    std::map<std::string, std::string> password_policy;
    std::map<std::string, bool> encryption_requirements;
    std::map<std::string, int> session_settings;
    std::vector<std::string> allowed_ip_ranges;
    std::vector<std::string> blocked_countries;
    bool multi_factor_auth = true;
    bool rate_limiting = true;
    bool input_validation = true;
    bool output_encoding = true;
    bool secure_headers = true;
    int max_login_attempts = 5;
    int session_timeout_minutes = 30;
    std::vector<std::string> required_headers;
};

/**
 * @struct Vulnerability
 * @brief Security vulnerability information
 */
struct Vulnerability {
    std::string id;
    std::string title;
    std::string description;
    ThreatType type;
    std::string severity;  // CVSS score
    std::vector<std::string> affected_components;
    std::string cve_id;
    std::string published_date;
    std::string last_modified;
    std::vector<std::string> references;
    std::map<std::string, std::string> remediation;
    bool fixed = false;
    std::string fix_version;
};

/**
 * @struct SecurityScanResult
 * @brief Results from security scanning
 */
struct SecurityScanResult {
    bool success = true;
    std::chrono::system_clock::time_point scan_time;
    std::vector<Vulnerability> vulnerabilities;
    std::vector<std::string> security_warnings;
    std::vector<std::string> compliance_violations;
    std::map<std::string, int> risk_scores;
    std::map<std::string, std::string> recommendations;
    int overall_score = 100;  // 0-100 security score
};

/**
 * @struct SecurityIncident
 * @brief Security incident report
 */
struct SecurityIncident {
    std::string id;
    std::string title;
    std::string description;
    ThreatType type;
    std::chrono::system_clock::time_point detection_time;
    std::chrono::system_clock::time_point occurrence_time;
    std::string severity;
    std::vector<std::string> affected_systems;
    std::vector<std::string> affected_users;
    std::map<std::string, std::string> impact_assessment;
    std::map<std::string, std::string> mitigation_actions;
    std::string status;  // open, investigating, contained, resolved
    std::string assigned_to;
    std::vector<std::string> evidence;
};

/**
 * @struct AuditLog
 * @brief Security audit log entry
 */
struct AuditLog {
    std::string id;
    std::chrono::system_clock::time_point timestamp;
    std::string user_id;
    std::string action;
    std::string resource;
    std::string ip_address;
    std::string user_agent;
    std::string result;  // success, failure, error
    std::map<std::string, std::variant<std::string, int, bool>> details;
    std::string session_id;
    std::string correlation_id;
};

/**
 * @struct SecurityConfig
 * @brief Complete security configuration
 */
struct SecurityConfig {
    SecurityPolicy policy;
    std::map<std::string, std::string> encryption_keys;
    std::map<std::string, std::string> certificates;
    std::vector<std::string> security_headers;
    std::vector<std::string> allowed_ciphers;
    std::vector<std::string> blocked_ports;
    std::map<std::string, std::string> waf_rules;
    std::map<std::string, std::string> firewall_rules;
    std::vector<std::string> monitoring_rules;
    std::vector<std::string> backup_locations;
    std::vector<std::string> notification_channels;
    int data_retention_days = 365;
    bool audit_logging = true;
    bool intrusion_detection = true;
    bool vulnerability_scanning = true;
    bool compliance_monitoring = true;
};

/**
 * @class SecurityHardeningSystem
 * @brief Complete security hardening and compliance framework
 */
class SecurityHardeningSystem {
public:
    /**
     * @brief Constructor for security hardening system
     * @param config Security configuration
     */
    explicit SecurityHardeningSystem(const SecurityConfig& config = SecurityConfig{});

    /**
     * @brief Destructor
     */
    virtual ~SecurityHardeningSystem() = default;

    /**
     * @brief Initialize security system
     * @return Initialization success status
     */
    virtual bool initialize();

    /**
     * @brief Perform comprehensive security audit
     * @return Security audit results
     */
    virtual SecurityScanResult performSecurityAudit();

    /**
     * @brief Scan for vulnerabilities
     * @param target Target to scan (system, application, network)
     * @return Vulnerability scan results
     */
    virtual SecurityScanResult scanVulnerabilities(const std::string& target = "system");

    /**
     * @brief Check compliance with standards
     * @param standards Compliance standards to check
     * @return Compliance check results
     */
    virtual std::map<ComplianceStandard, std::pair<bool, std::vector<std::string>>> checkCompliance(
        const std::vector<ComplianceStandard>& standards = {}
    );

    /**
     * @brief Harden system configuration
     * @return Hardening success status
     */
    virtual bool hardenSystem();

    /**
     * @brief Apply security patches
     * @param patch_level Target patch level
     * @return Patch application result
     */
    virtual std::pair<bool, std::vector<std::string>> applySecurityPatches(
        const std::string& patch_level = "latest"
    );

    /**
     * @brief Generate security report
     * @param report_type Type of report (summary, detailed, compliance)
     * @return Security report content
     */
    virtual std::string generateSecurityReport(const std::string& report_type = "summary");

    /**
     * @brief Monitor for security threats
     * @param duration_minutes Monitoring duration
     * @return Detected threats
     */
    virtual std::vector<SecurityIncident> monitorThreats(int duration_minutes = 60);

    /**
     * @brief Respond to security incident
     * @param incident Security incident details
     * @return Response result
     */
    virtual bool respondToIncident(const SecurityIncident& incident);

    /**
     * @brief Encrypt sensitive data
     * @param data Data to encrypt
     * @param key_id Encryption key identifier
     * @return Encrypted data
     */
    virtual std::string encryptData(const std::string& data, const std::string& key_id = "");

    /**
     * @brief Decrypt sensitive data
     * @param encrypted_data Data to decrypt
     * @param key_id Encryption key identifier
     * @return Decrypted data
     */
    virtual std::string decryptData(const std::string& encrypted_data, const std::string& key_id = "");

    /**
     * @brief Validate input against security threats
     * @param input Input to validate
     * @param input_type Type of input (email, url, text, etc.)
     * @return Validation result and sanitization status
     */
    virtual std::pair<bool, std::string> validateInput(
        const std::string& input,
        const std::string& input_type = "text"
    );

    /**
     * @brief Generate secure random token
     * @param length Token length
     * @return Secure random token
     */
    virtual std::string generateSecureToken(int length = 32);

    /**
     * @brief Rotate encryption keys
     * @param key_type Type of keys to rotate
     * @return Key rotation result
     */
    virtual bool rotateEncryptionKeys(const std::string& key_type = "all");

    /**
     * @brief Audit user permissions
     * @param user_id User ID to audit (empty for all users)
     * @return Audit results
     */
    virtual std::map<std::string, std::vector<std::string>> auditPermissions(
        const std::string& user_id = ""
    );

    /**
     * @brief Get security metrics
     * @return Security metrics summary
     */
    virtual std::map<std::string, std::variant<int, double, std::string>> getSecurityMetrics();

    /**
     * @brief Set alert callback
     * @param callback Alert notification function
     */
    void setAlertCallback(std::function<void(const SecurityIncident&)> callback);

    /**
     * @brief Set log callback
     * @param callback Log function
     */
    void setLogCallback(std::function<void(const AuditLog&)> callback);

protected:
    SecurityConfig config_;
    std::function<void(const SecurityIncident&)> alert_callback_;
    std::function<void(const AuditLog&)> log_callback_;
    std::map<std::string, Vulnerability> vulnerability_database_;
    std::vector<AuditLog> audit_logs_;
    std::vector<SecurityIncident> active_incidents_;

    /**
     * @brief Initialize security components
     */
    virtual void initializeSecurity();

    /**
     * @brief Setup encryption system
     */
    virtual void setupEncryption();

    /**
     * @brief Setup audit logging
     */
    virtual void setupAuditLogging();

    /**
     * @brief Setup intrusion detection
     */
    virtual void setupIntrusionDetection();

    /**
     * @brief Setup firewall rules
     */
    virtual void setupFirewall();

    /**
     * @brief Setup Web Application Firewall
     */
    virtual void setupWAF();

    /**
     * @brief Configure secure headers
     */
    virtual void configureSecureHeaders();

    /**
     * @brief Configure secure protocols
     */
    virtual void configureSecureProtocols();

    /**
     * @brief Perform network security scan
     * @return Network security scan results
     */
    virtual SecurityScanResult scanNetworkSecurity();

    /**
     * @brief Perform application security scan
     * @return Application security scan results
     */
    virtual SecurityScanResult scanApplicationSecurity();

    /**
     * @brief Perform system security scan
     * @return System security scan results
     */
    virtual SecurityScanResult scanSystemSecurity();

    /**
     * @brief Detect anomalous behavior
     * @return Detected anomalies
     */
    virtual std::vector<SecurityIncident> detectAnomalies();

    /**
     * @brief Block malicious IP addresses
     * @param ip_addresses IP addresses to block
     * @return Block success status
     */
    virtual bool blockIPAddresses(const std::vector<std::string>& ip_addresses);

    /**
     * @brief Validate SSL/TLS certificates
     * @return Certificate validation results
     */
    virtual std::map<std::string, bool> validateCertificates();

    /**
     * @brief Implement rate limiting
     * @param ip_address IP address
     * @param endpoint API endpoint
     * @return Rate limit status
     */
    virtual bool checkRateLimit(const std::string& ip_address, const std::string& endpoint);

    /**
     * @brief Sanitize user input
     * @param input Input to sanitize
     * @param input_type Type of input
     * @return Sanitized input
     */
    virtual std::string sanitizeInput(const std::string& input, const std::string& input_type);

private:
    std::map<std::string, std::string> encryption_keys_;
    std::map<std::string, std::chrono::system_clock::time_point> rate_limits_;
    std::vector<std::string> blocked_ips_;
    std::map<std::string, int> failed_login_attempts_;

    /**
     * @brief Load vulnerability database
     */
    void loadVulnerabilityDatabase();

    /**
     * @brief Update vulnerability database
     */
    void updateVulnerabilityDatabase();

    /**
     * @brief Check for known vulnerabilities
     * @param component Component to check
     * @param version Component version
     * @return Known vulnerabilities
     */
    std::vector<Vulnerability> checkKnownVulnerabilities(
        const std::string& component,
        const std::string& version
    );

    /**
     * @brief Generate incident response plan
     * @param incident_type Type of incident
     * @return Response plan steps
     */
    std::vector<std::string> generateResponsePlan(ThreatType incident_type);

    /**
     * @brief Escalate security incident
     * @param incident Security incident
     * @return Escalation result
     */
    bool escalateIncident(const SecurityIncident& incident);

    /**
     * @brief Create security backup
     * @return Backup identifier
     */
    std::string createSecurityBackup();

    /**
     * @brief Restore from security backup
     * @param backup_id Backup identifier
     * @return Restore success status
     */
    bool restoreSecurityBackup(const std::string& backup_id);

    /**
     * @brief Generate compliance documentation
     * @param standard Compliance standard
     * @return Compliance documentation
     */
    std::string generateComplianceDocumentation(ComplianceStandard standard);

    /**
     * @brief Implement zero-trust architecture
     */
    void implementZeroTrust();

    /**
     * @brief Monitor data access patterns
     * @return Suspicious access patterns
     */
    std::vector<SecurityIncident> monitorDataAccess();
};

} // namespace TurboSnail::Infrastructure