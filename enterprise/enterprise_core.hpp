#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <optional>
#include <functional>

namespace turbo_snail {
namespace enterprise {

// Forward declarations
class SecurityManager;
class ComplianceManager;
class IntegrationManager;
class AnalyticsManager;
class AdministrationManager;

// Core enterprise types
using UserID = std::string;
using RoleID = std::string;
using PermissionID = std::string;
using TenantID = std::string;
using SessionID = std::string;
using AuditLogID = std::string;
using ComplianceStandardID = std::string;
using IntegrationID = std::string;

// Enterprise status enums
enum class EnterpriseStatus {
    ACTIVE,
    INACTIVE,
    SUSPENDED,
    PENDING_ACTIVATION,
    EXPIRED
};

enum class SecurityLevel {
    BASIC,
    STANDARD,
    HIGH,
    CRITICAL,
    RESTRICTED
};

enum class ComplianceStatus {
    COMPLIANT,
    NON_COMPLIANT,
    PENDING_REVIEW,
    EXEMPTED,
    GRACE_PERIOD
};

// Enterprise configuration
struct EnterpriseConfig {
    bool multi_tenant_enabled = true;
    bool audit_logging_enabled = true;
    bool encryption_at_rest_enabled = true;
    bool encryption_in_transit_enabled = true;
    bool compliance_monitoring_enabled = true;
    SecurityLevel default_security_level = SecurityLevel::STANDARD;
    int session_timeout_minutes = 30;
    int password_policy_min_length = 12;
    bool password_policy_require_special_chars = true;
    bool password_policy_require_numbers = true;
    bool password_policy_require_uppercase = true;
    bool mfa_required = false;
    int max_login_attempts = 5;
    int lockout_duration_minutes = 15;
};

// Enterprise manager interface
class EnterpriseManager {
public:
    virtual ~EnterpriseManager() = default;

    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;
    virtual EnterpriseStatus get_status() const = 0;

    // Core enterprise functionality
    virtual SecurityManager& get_security_manager() = 0;
    virtual ComplianceManager& get_compliance_manager() = 0;
    virtual IntegrationManager& get_integration_manager() = 0;
    virtual AnalyticsManager& get_analytics_manager() = 0;
    virtual AdministrationManager& get_administration_manager() = 0;

    // Enterprise-wide operations
    virtual bool perform_health_check() = 0;
    virtual bool generate_enterprise_report() = 0;
    virtual bool backup_enterprise_data() = 0;
    virtual bool restore_enterprise_data(const std::string& backup_path) = 0;
};

// Factory for creating enterprise components
class EnterpriseFactory {
public:
    static std::unique_ptr<EnterpriseManager> create_enterprise_manager();
    static std::unique_ptr<SecurityManager> create_security_manager();
    static std::unique_ptr<ComplianceManager> create_compliance_manager();
    static std::unique_ptr<IntegrationManager> create_integration_manager();
    static std::unique_ptr<AnalyticsManager> create_analytics_manager();
    static std::unique_ptr<AdministrationManager> create_administration_manager();
};

// Enterprise event system
struct EnterpriseEvent {
    std::string event_type;
    std::string event_id;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> metadata;
    UserID user_id;
    TenantID tenant_id;
    std::string source_system;
    SecurityLevel security_level;
};

// Event handler interface
class EnterpriseEventHandler {
public:
    virtual ~EnterpriseEventHandler() = default;
    virtual bool handle_event(const EnterpriseEvent& event) = 0;
    virtual bool can_handle(const std::string& event_type) const = 0;
};

// Enterprise context for operations
struct EnterpriseContext {
    UserID user_id;
    TenantID tenant_id;
    SessionID session_id;
    std::vector<RoleID> roles;
    std::vector<PermissionID> permissions;
    std::map<std::string, std::string> metadata;
    SecurityLevel security_level;

    bool has_permission(const PermissionID& permission) const;
    bool has_role(const RoleID& role) const;
    bool is_authorized(const PermissionID& required_permission) const;
};

} // namespace enterprise
} // namespace turbo_snail