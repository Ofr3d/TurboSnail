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
 * @enum CloudProvider
 * @brief Supported cloud providers
 */
enum class CloudProvider {
    AWS,
    AZURE,
    GCP,
    DIGITAL_OCEAN,
    LINODE,
    VULTR,
    ORACLE_CLOUD,
    IBM_CLOUD,
    ALIBABA_CLOUD,
    ON_PREMISE
};

/**
 * @enum ResourceType
 * @brief Infrastructure resource types
 */
enum class ResourceType {
    VIRTUAL_MACHINE,
    CONTAINER,
    LOAD_BALANCER,
    DATABASE,
    STORAGE,
    NETWORK,
    SECURITY_GROUP,
    DNS,
    MONITORING,
    BACKUP
};

/**
 * @enum InfrastructureState
 * @brief Infrastructure deployment states
 */
enum class InfrastructureState {
    PROVISIONING,
    PROVISIONED,
    CONFIGURING,
    RUNNING,
    STOPPED,
    TERMINATED,
    ERROR,
    UPDATING,
    SCALING
};

/**
 * @struct CloudCredentials
 * @brief Cloud provider authentication credentials
 */
struct CloudCredentials {
    std::string provider;
    std::string access_key_id;
    std::string secret_access_key;
    std::string region;
    std::string project_id;
    std::string subscription_id;
    std::string tenant_id;
    std::string client_id;
    std::string client_secret;
    std::map<std::string, std::string> additional_config;
};

/**
 * @struct InfrastructureResource
 * @brief Generic infrastructure resource configuration
 */
struct InfrastructureResource {
    std::string name;
    ResourceType type;
    std::string provider;
    std::string region;
    std::string zone;
    std::map<std::string, std::variant<std::string, int, bool>> configuration;
    std::map<std::string, std::string> tags;
    std::vector<std::string> dependencies;
    bool auto_scaling = false;
    bool backup_enabled = false;
    bool monitoring_enabled = true;
    double cost_budget = 0.0;
};

/**
 * @struct ScalingPolicy
 * @brief Auto-scaling configuration
 */
struct ScalingPolicy {
    bool enabled = false;
    int min_instances = 1;
    int max_instances = 10;
    double target_cpu_utilization = 70.0;
    double target_memory_utilization = 80.0;
    int scale_up_cooldown_seconds = 300;
    int scale_down_cooldown_seconds = 300;
    std::vector<std::string> scale_up_metrics;
    std::vector<std::string> scale_down_metrics;
};

/**
 * @struct BackupPolicy
 * @brief Backup and recovery configuration
 */
struct BackupPolicy {
    bool enabled = false;
    std::string schedule;  // cron expression
    int retention_days = 30;
    std::string storage_class = "standard";
    bool encryption_enabled = true;
    bool cross_region_replication = false;
    std::string target_region;
    std::vector<std::string> notification_emails;
};

/**
 * @struct MonitoringPolicy
 * @brief Monitoring and alerting configuration
 */
struct MonitoringPolicy {
    bool enabled = true;
    std::vector<std::string> metrics_to_collect;
    std::vector<std::string> alert_rules;
    int data_retention_days = 90;
    std::string log_level = "INFO";
    std::vector<std::string> notification_channels;
    std::map<std::string, double> thresholds;
};

/**
 * @struct InfrastructureTemplate
 * @brief Infrastructure as Code template
 */
struct InfrastructureTemplate {
    std::string name;
    std::string description;
    std::string version;
    CloudProvider provider;
    std::vector<InfrastructureResource> resources;
    ScalingPolicy scaling_policy;
    BackupPolicy backup_policy;
    MonitoringPolicy monitoring_policy;
    std::map<std::string, std::string> variables;
    std::map<std::string, std::string> outputs;
    std::string template_format;  // terraform, cloudformation, ansible, etc.
};

/**
 * @struct ProvisionResult
 * @brief Results from infrastructure provisioning
 */
struct ProvisionResult {
    bool success = false;
    InfrastructureState state = InfrastructureState::ERROR;
    std::string deployment_id;
    std::vector<std::string> provisioned_resources;
    std::map<std::string, std::string> resource_endpoints;
    double total_cost_estimate = 0.0;
    double provisioning_time_seconds = 0.0;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

/**
 * @class InfrastructureAutomationSystem
 * @brief Complete Infrastructure as Code (IaC) automation system
 */
class InfrastructureAutomationSystem {
public:
    /**
     * @brief Constructor for infrastructure automation system
     * @param provider Cloud provider
     * @param credentials Cloud credentials
     */
    explicit InfrastructureAutomationSystem(
        CloudProvider provider,
        const CloudCredentials& credentials
    );

    /**
     * @brief Destructor
     */
    virtual ~InfrastructureAutomationSystem() = default;

    /**
     * @brief Provision infrastructure from template
     * @param template_config Infrastructure template
     * @return Provision result
     */
    virtual ProvisionResult provisionInfrastructure(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Update existing infrastructure
     * @param deployment_id Deployment identifier
     * @param updated_template Updated template configuration
     * @return Update result
     */
    virtual ProvisionResult updateInfrastructure(
        const std::string& deployment_id,
        const InfrastructureTemplate& updated_template
    );

    /**
     * @brief Destroy infrastructure
     * @param deployment_id Deployment identifier
     * @return Destroy success status
     */
    virtual bool destroyInfrastructure(const std::string& deployment_id);

    /**
     * @brief Get infrastructure status
     * @param deployment_id Deployment identifier
     * @return Infrastructure status and metrics
     */
    virtual std::map<std::string, std::variant<std::string, int, bool, double>> getInfrastructureStatus(
        const std::string& deployment_id
    );

    /**
     * @brief Scale infrastructure
     * @param deployment_id Deployment identifier
     * @param resource_name Resource name
     * @param target_size Target size/capacity
     * @return Scale result
     */
    virtual bool scaleInfrastructure(
        const std::string& deployment_id,
        const std::string& resource_name,
        int target_size
    );

    /**
     * @brief Create infrastructure backup
     * @param deployment_id Deployment identifier
     * @param backup_name Backup name
     * @return Backup success status
     */
    virtual bool createBackup(
        const std::string& deployment_id,
        const std::string& backup_name
    );

    /**
     * @brief Restore from backup
     * @param deployment_id Deployment identifier
     * @param backup_name Backup name
     * @return Restore success status
     */
    virtual bool restoreFromBackup(
        const std::string& deployment_id,
        const std::string& backup_name
    );

    /**
     * @brief Generate cost report
     * @param deployment_id Deployment identifier
     * @param period_days Time period in days
     * @return Cost report
     */
    virtual std::map<std::string, double> generateCostReport(
        const std::string& deployment_id,
        int period_days = 30
    );

    /**
     * @brief Generate Terraform configuration
     * @param template_config Infrastructure template
     * @return Terraform configuration files
     */
    virtual std::map<std::string, std::string> generateTerraformConfig(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Generate CloudFormation template
     * @param template_config Infrastructure template
     * @return CloudFormation template
     */
    virtual std::string generateCloudFormationTemplate(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Generate Ansible playbook
     * @param template_config Infrastructure template
     * @return Ansible playbook
     */
    virtual std::string generateAnsiblePlaybook(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Validate infrastructure template
     * @param template_config Infrastructure template
     * @return Validation result and errors
     */
    virtual std::pair<bool, std::vector<std::string>> validateTemplate(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Estimate infrastructure costs
     * @param template_config Infrastructure template
     * @param period_days Time period in days
     * @return Cost estimate
     */
    virtual double estimateCosts(
        const InfrastructureTemplate& template_config,
        int period_days = 30
    );

    /**
     * @brief Set progress callback
     * @param callback Progress reporting function
     */
    void setProgressCallback(std::function<void(const std::string&, int)> callback);

    /**
     * @brief Set log callback
     * @param callback Log reporting function
     */
    void setLogCallback(std::function<void(const std::string&)> callback);

protected:
    CloudProvider provider_;
    CloudCredentials credentials_;
    std::function<void(const std::string&, int)> progress_callback_;
    std::function<void(const std::string&)> log_callback_;
    std::map<std::string, InfrastructureTemplate> active_deployments_;
    std::map<std::string, InfrastructureState> deployment_states_;

    /**
     * @brief Initialize cloud provider connection
     */
    virtual void initializeProvider();

    /**
     * @brief Validate cloud credentials
     * @return Validation status
     */
    virtual bool validateCredentials();

    /**
     * @brief Execute cloud provider API call
     * @param service Service name
     * @param action Action name
     * @param parameters Request parameters
     * @return API response
     */
    virtual std::map<std::string, std::variant<std::string, int, bool>> executeApiCall(
        const std::string& service,
        const std::string& action,
        const std::map<std::string, std::variant<std::string, int, bool>>& parameters
    );

    /**
     * @brief Deploy AWS infrastructure
     * @param template_config Infrastructure template
     * @return Provision result
     */
    virtual ProvisionResult deployAWSInfrastructure(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Deploy Azure infrastructure
     * @param template_config Infrastructure template
     * @return Provision result
     */
    virtual ProvisionResult deployAzureInfrastructure(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Deploy GCP infrastructure
     * @param template_config Infrastructure template
     * @return Provision result
     */
    virtual ProvisionResult deployGCPInfrastructure(
        const InfrastructureTemplate& template_config
    );

    /**
     * @brief Setup networking components
     * @param resources Network resources
     * @return Network configuration
     */
    virtual std::map<std::string, std::string> setupNetworking(
        const std::vector<InfrastructureResource>& resources
    );

    /**
     * @brief Setup security components
     * @param resources Security resources
     * @return Security configuration
     */
    virtual std::map<std::string, std::string> setupSecurity(
        const std::vector<InfrastructureResource>& resources
    );

    /**
     * @brief Setup monitoring components
     * @param monitoring_policy Monitoring configuration
     * @return Monitoring endpoints
     */
    virtual std::map<std::string, std::string> setupMonitoring(
        const MonitoringPolicy& monitoring_policy
    );

    /**
     * @brief Setup backup components
     * @param backup_policy Backup configuration
     * @return Backup configuration
     */
    virtual std::map<std::string, std::string> setupBackups(
        const BackupPolicy& backup_policy
    );

    /**
     * @brief Configure auto-scaling
     * @param scaling_policy Scaling configuration
     * @param resources Resources to scale
     * @return Scaling configuration
     */
    virtual std::map<std::string, std::string> configureScaling(
        const ScalingPolicy& scaling_policy,
        const std::vector<InfrastructureResource>& resources
    );

private:
    std::map<std::string, std::string> provider_config_;
    std::map<std::string, std::string> deployment_cache_;

    /**
     * @brief Provision single resource
     * @param resource Resource configuration
     * @param deployment_id Deployment identifier
     * @return Resource provision result
     */
    std::map<std::string, std::string> provisionResource(
        const InfrastructureResource& resource,
        const std::string& deployment_id
    );

    /**
     * @brief Configure resource dependencies
     * @param resources List of resources
     * @return Dependency graph
     */
    std::map<std::string, std::vector<std::string>> configureDependencies(
        const std::vector<InfrastructureResource>& resources
    );

    /**
     * @brief Monitor resource health
     * @param resource_name Resource name
     * @param deployment_id Deployment identifier
     * @return Health status
     */
    std::map<std::string, std::variant<std::string, int, bool>> monitorResourceHealth(
        const std::string& resource_name,
        const std::string& deployment_id
    );

    /**
     * @brief Optimize resource costs
     * @param deployment_id Deployment identifier
     * @return Optimization recommendations
     */
    std::vector<std::string> optimizeResourceCosts(
        const std::string& deployment_id
    );

    /**
     * @brief Generate infrastructure documentation
     * @param template_config Infrastructure template
     * @return Documentation content
     */
    std::string generateInfrastructureDocumentation(
        const InfrastructureTemplate& template_config
    );
};

} // namespace TurboSnail::Infrastructure