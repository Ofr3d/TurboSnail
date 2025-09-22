#pragma once

#include "enterprise_core.hpp"
#include "user_management.hpp"
#include "security/security_manager.hpp"
#include "compliance/compliance_framework.hpp"
#include "integration/erp_connector.hpp"
#include "analytics/business_intelligence.hpp"
#include "admin/central_admin.hpp"
#include "api/enterprise_api.hpp"

#include "../ui/panels/enterprise/enterprise_dashboard.hpp"

// Include existing TurboSnail components
#include "../config/settings.h"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace enterprise {

// Enterprise integration status
enum class EnterpriseIntegrationStatus {
    NOT_INITIALIZED,
    INITIALIZING,
    INITIALIZED,
    ERROR,
    RUNNING,
    STOPPED,
    UPDATING
};

// Enterprise configuration
struct EnterpriseIntegrationConfig {
    bool enable_user_management = true;
    bool enable_security_manager = true;
    bool enable_compliance_framework = true;
    bool enable_integration_manager = true;
    bool enable_analytics_manager = true;
    bool enable_central_admin = true;
    bool enable_enterprise_api = true;
    bool enable_enterprise_dashboard = true;

    std::string data_directory = "enterprise_data";
    std::string log_directory = "enterprise_logs";
    std::string backup_directory = "enterprise_backups";

    EnterpriseConfig enterprise_config;

    std::map<std::string, std::string> custom_settings;
};

// Enterprise integration manager
class EnterpriseIntegrationManager {
public:
    virtual ~EnterpriseIntegrationManager() = default;

    // Lifecycle management
    virtual bool initialize(const EnterpriseIntegrationConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;
    virtual EnterpriseIntegrationStatus get_status() const = 0;

    // Component access
    virtual UserManager* get_user_manager() = 0;
    virtual SecurityManager* get_security_manager() = 0;
    virtual ComplianceManager* get_compliance_manager() = 0;
    virtual IntegrationManager* get_integration_manager() = 0;
    virtual AnalyticsManager* get_analytics_manager() = 0;
    virtual CentralAdminManager* get_central_admin_manager() = 0;
    virtual EnterpriseAPI* get_enterprise_api() = 0;
    virtual ui::EnterpriseDashboardPanel* get_enterprise_dashboard() = 0;

    // Integration with existing TurboSnail
    virtual bool integrate_with_existing_core() = 0;
    virtual bool migrate_existing_data() = 0;
    virtual bool configure_enterprise_features() = 0;

    // Health checks
    virtual bool perform_enterprise_health_check() = 0;
    virtual std::map<std::string, bool> get_component_health_status() const = 0;
    virtual bool repair_enterprise_components() = 0;

    // Configuration management
    virtual bool save_enterprise_config(const std::string& config_path) const = 0;
    virtual bool load_enterprise_config(const std::string& config_path) = 0;
    virtual bool reset_enterprise_config() = 0;

    // Data synchronization
    virtual bool sync_with_turbosnail_core() = 0;
    virtual bool export_enterprise_data(const std::string& export_path) const = 0;
    virtual bool import_enterprise_data(const std::string& import_path) = 0;

    // User experience
    virtual bool enable_enterprise_features_for_user(const std::string& user_id) = 0;
    virtual bool disable_enterprise_features_for_user(const std::string& user_id) = 0;
    virtual std::vector<std::string> get_enterprise_feature_permissions() const = 0;

    // Performance optimization
    virtual bool optimize_enterprise_performance() = 0;
    virtual std::map<std::string, double> get_enterprise_performance_metrics() const = 0;
    virtual bool configure_enterprise_caching() = 0;

    // Backup and recovery
    virtual bool backup_enterprise_data(const std::string& backup_path) const = 0;
    virtual bool restore_enterprise_data(const std::string& backup_path) = 0;
    virtual std::vector<std::string> get_available_backups() const = 0;

    // Updates and maintenance
    virtual bool check_for_enterprise_updates() = 0;
    virtual bool install_enterprise_update(const std::string& update_id) = 0;
    virtual bool rollback_enterprise_update(const std::string& update_id) = 0;

    // Monitoring and alerting
    virtual void setup_enterprise_monitoring() = 0;
    virtual void handle_enterprise_alert(const std::string& alert_type, const std::map<std::string, std::string>& alert_data) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_enterprise_alerts() const = 0;

    // Security integration
    virtual bool integrate_with_existing_security() = 0;
    virtual bool migrate_security_settings() = 0;
    virtual bool configure_enterprise_security_policies() = 0;

    // Compliance integration
    virtual bool integrate_with_existing_compliance() = 0;
    virtual bool migrate_compliance_data() = 0;
    virtual bool configure_compliance_standards() = 0;

    // API integration
    virtual bool expose_enterprise_apis() = 0;
    virtual bool configure_api_access() = 0;
    virtual bool setup_api_documentation() = 0;

    // UI integration
    virtual bool integrate_with_existing_ui() = 0;
    virtual bool configure_enterprise_dashboard() = 0;
    virtual bool setup_enterprise_workflows() = 0;

    // Data migration
    virtual bool migrate_user_data() = 0;
    virtual bool migrate_configuration_data() = 0;
    virtual bool migrate_audit_logs() = 0;
    virtual bool migrate_system_logs() = 0;

    // Testing and validation
    virtual bool run_enterprise_integration_tests() = 0;
    virtual bool validate_enterprise_configuration() = 0;
    virtual std::map<std::string, bool> get_integration_test_results() const = 0;

    // Documentation and support
    virtual bool generate_enterprise_documentation(const std::string& output_path) const = 0;
    virtual bool setup_enterprise_support() = 0;
    virtual bool configure_enterprise_training() = 0;

    // Multi-tenant support
    virtual bool configure_multi_tenant_environment() = 0;
    virtual bool setup_tenant_isolation() = 0;
    virtual bool configure_tenant_specific_features() = 0;

    // Scalability and performance
    virtual bool configure_enterprise_scalability() = 0;
    virtual bool setup_load_balancing() = 0;
    virtual bool configure_high_availability() = 0;

    // Disaster recovery
    virtual bool setup_enterprise_disaster_recovery() = 0;
    virtual bool test_disaster_recovery_plan() = 0;
    virtual bool configure_failover_mechanisms() = 0;

    // Enterprise features enablement
    virtual bool enable_all_enterprise_features() = 0;
    virtual bool disable_all_enterprise_features() = 0;
    virtual std::map<std::string, bool> get_feature_status() const = 0;

    // Custom extensions
    virtual bool register_custom_enterprise_module(const std::string& module_name,
                                                 std::shared_ptr<void> module_instance) = 0;
    virtual bool configure_custom_enterprise_features(const std::map<std::string, std::string>& custom_config) = 0;
    virtual std::vector<std::string> get_custom_enterprise_modules() const = 0;
};

// Enterprise integration manager factory
std::unique_ptr<EnterpriseIntegrationManager> create_enterprise_integration_manager();

// Convenience functions for quick integration
bool initialize_enterprise_features(const EnterpriseIntegrationConfig& config);
void shutdown_enterprise_features();
bool is_enterprise_enabled();
UserManager* get_user_manager();
SecurityManager* get_security_manager();
ComplianceManager* get_compliance_manager();
IntegrationManager* get_integration_manager();
AnalyticsManager* get_analytics_manager();
CentralAdminManager* get_central_admin_manager();
EnterpriseAPI* get_enterprise_api();
ui::EnterpriseDashboardPanel* get_enterprise_dashboard();

// Enterprise context helpers
EnterpriseContext create_enterprise_context(const std::string& user_id,
                                           const std::string& tenant_id = "");
bool check_enterprise_permission(const EnterpriseContext& context,
                                const std::string& permission);
std::vector<std::string> get_user_enterprise_permissions(const std::string& user_id);

// Enterprise event system
void publish_enterprise_event(const std::string& event_type,
                            const std::map<std::string, std::string>& event_data);
bool subscribe_to_enterprise_events(const std::string& event_type,
                                   std::function<void(const std::map<std::string, std::string>&)> handler);

// Enterprise utilities
std::string generate_enterprise_id();
bool validate_enterprise_configuration(const EnterpriseIntegrationConfig& config);
std::map<std::string, std::string> get_enterprise_system_info();

} // namespace enterprise
} // namespace turbo_snail