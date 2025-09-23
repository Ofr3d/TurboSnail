#pragma once

#include "../enterprise_core.hpp"
#include "../logging/enterprise_logger.hpp"
#include "../monitoring/enterprise_monitor.hpp"
#include "../compliance/compliance_framework.hpp"
#include "../security/security_manager.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>
#include <json/json.h>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace turbo_snail {
namespace enterprise {
namespace deployment {

// Deployment environments
enum class DeploymentEnvironment {
    DEVELOPMENT,
    TESTING,
    STAGING,
    PRODUCTION,
    DISASTER_RECOVERY,
    CLOUD,
    ON_PREMISES,
    HYBRID
};

// Deployment strategies
enum class DeploymentStrategy {
    BLUE_GREEN,
    ROLLING,
    CANARY,
    IMMUTABLE,
    RECREATE,
    A_B_TESTING,
    SHADOW
};

// Deployment status
enum class DeploymentStatus {
    PENDING,
    PREPARING,
    DEPLOYING,
    VERIFYING,
    COMPLETED,
    FAILED,
    ROLLED_BACK,
    PAUSED,
    CANCELLED
};

// Health check status
enum class HealthCheckStatus {
    HEALTHY,
    DEGRADED,
    UNHEALTHY,
    UNKNOWN
};

// Deployment artifact types
enum class ArtifactType {
    BINARY,
    DOCKER_IMAGE,
    KUBERNETES_MANIFEST,
    CONFIGURATION,
    DATABASE_SCRIPT,
    DOCUMENTATION
};

// Deployment target types
enum class TargetType {
    SERVER,
    CONTAINER,
    KUBERNETES_CLUSTER,
    CLOUD_SERVICE,
    LOAD_BALANCER,
    DATABASE,
    CACHE
};

// Rollback strategy
enum class RollbackStrategy {
    AUTOMATIC,
    MANUAL,
    VERSIONED,
    BLUE_GREEN_ROLLBACK,
    SNAPSHOT
};

// Deployment artifact
struct DeploymentArtifact {
    std::string artifact_id;
    std::string name;
    std::string version;
    ArtifactType type;
    std::string checksum;
    uint64_t size_bytes;
    std::string storage_location;
    std::vector<std::string> dependencies;
    std::map<std::string, std::string> metadata;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_modified;
    bool is_active;
    std::string build_id;

    DeploymentArtifact() : size_bytes(0), is_active(true) {}
};

// Deployment target
struct DeploymentTarget {
    std::string target_id;
    std::string name;
    TargetType type;
    std::string address;
    int port;
    std::map<std::string, std::string> configuration;
    std::vector<std::string> tags;
    DeploymentEnvironment environment;
    std::string region;
    std::string availability_zone;
    HealthCheckStatus health_status;
    std::chrono::system_clock::time_point last_health_check;
    bool is_active;
    std::map<std::string, std::string> capacity;

    DeploymentTarget() : port(0), health_status(HealthCheckStatus::UNKNOWN), is_active(true) {}
};

// Deployment configuration
struct DeploymentConfig {
    std::string config_id;
    std::string name;
    std::string version;
    Json::Value parameters;
    std::map<std::string, std::string> environment_variables;
    std::vector<std::string> feature_flags;
    std::vector<std::string> required_resources;
    std::vector<std::string> excluded_resources;
    std::chrono::system_clock::time_point created_at;
    bool is_active;

    DeploymentConfig() : is_active(true) {}
};

// Deployment plan
struct DeploymentPlan {
    std::string plan_id;
    std::string name;
    std::string description;
    DeploymentStrategy strategy;
    DeploymentEnvironment environment;
    std::vector<std::string> artifact_ids;
    std::vector<std::string> target_ids;
    std::string config_id;
    std::vector<std::string> pre_deployment_checks;
    std::vector<std::string> post_deployment_checks;
    RollbackStrategy rollback_strategy;
    std::chrono::seconds timeout;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> notification_channels;
    bool auto_rollback_on_failure;
    std::chrono::system_clock::time_point created_at;
    bool is_active;

    DeploymentPlan() : strategy(DeploymentStrategy::ROLLING), timeout(std::chrono::minutes(30)),
                       auto_rollback_on_failure(true), is_active(true) {}
};

// Deployment execution
struct DeploymentExecution {
    std::string execution_id;
    std::string plan_id;
    std::string triggered_by;
    std::string triggered_by_role;
    DeploymentStatus status;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
    std::chrono::milliseconds duration;
    std::vector<std::string> deployed_artifacts;
    std::vector<std::string> deployed_targets;
    std::vector<std::string> success_messages;
    std::vector<std::string> error_messages;
    std::vector<std::string> warning_messages;
    Json::Value metrics;
    std::string rollback_execution_id;
    bool requires_manual_intervention;
    std::map<std::string, std::string> execution_context;

    DeploymentExecution() : status(DeploymentStatus::PENDING), requires_manual_intervention(false) {}
};

// Health check definition
struct HealthCheckDefinition {
    std::string check_id;
    std::string name;
    std::string description;
    std::string endpoint;
    int timeout_seconds;
    int interval_seconds;
    int retry_count;
    std::map<std::string, std::string> expected_response;
    std::vector<std::string> success_criteria;
    bool enabled;
    std::chrono::system_clock::time_point created_at;

    HealthCheckDefinition() : timeout_seconds(30), interval_seconds(60), retry_count(3), enabled(true) {}
};

// Deployment template
struct DeploymentTemplate {
    std::string template_id;
    std::string name;
    std::string description;
    DeploymentStrategy strategy;
    Json::Value default_config;
    std::vector<std::string> required_parameters;
    std::vector<std::string> optional_parameters;
    std::vector<std::string> supported_environments;
    std::vector<std::string> artifact_types;
    std::vector<std::string> pre_deployment_steps;
    std::vector<std::string> post_deployment_steps;
    std::chrono::system_clock::time_point created_at;
    bool is_active;

    DeploymentTemplate() : strategy(DeploymentStrategy::ROLLING), is_active(true) {}
};

// Resource usage metrics
struct ResourceUsage {
    std::string resource_id;
    std::string resource_type;
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    double network_io_mbps;
    uint64_t active_connections;
    uint64_t thread_count;
    uint64_t process_count;
    std::chrono::system_clock::time_point timestamp;

    ResourceUsage() : cpu_usage_percent(0.0), memory_usage_percent(0.0),
                     disk_usage_percent(0.0), network_io_mbps(0.0),
                     active_connections(0), thread_count(0), process_count(0) {}
};

// Deployment analytics
struct DeploymentAnalytics {
    int total_deployments;
    int successful_deployments;
    int failed_deployments;
    int rolled_back_deployments;
    double average_deployment_time_seconds;
    double success_rate_percent;
    std::map<std::string, int> deployments_by_environment;
    std::map<std::string, int> deployments_by_strategy;
    std::map<std::string, double> average_deployment_time_by_strategy;
    std::vector<std::string> common_failure_reasons;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    DeploymentAnalytics() : total_deployments(0), successful_deployments(0),
                           failed_deployments(0), rolled_back_deployments(0),
                           average_deployment_time_seconds(0.0), success_rate_percent(0.0) {
        start_time = std::chrono::system_clock::now();
        end_time = std::chrono::system_clock::now();
    }
};

// Deployment Manager interface
class DeploymentManager {
public:
    virtual ~DeploymentManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;

    // Artifact management
    virtual void upload_artifact(const DeploymentArtifact& artifact) = 0;
    virtual void update_artifact(const std::string& artifact_id, const DeploymentArtifact& artifact) = 0;
    virtual void delete_artifact(const std::string& artifact_id) = 0;
    virtual std::vector<DeploymentArtifact> get_artifacts() const = 0;
    virtual DeploymentArtifact get_artifact(const std::string& artifact_id) const = 0;
    virtual bool validate_artifact(const std::string& artifact_id) = 0;
    virtual std::string download_artifact(const std::string& artifact_id, const std::string& destination_path) = 0;

    // Target management
    virtual void register_target(const DeploymentTarget& target) = 0;
    virtual void update_target(const std::string& target_id, const DeploymentTarget& target) = 0;
    virtual void unregister_target(const std::string& target_id) = 0;
    virtual std::vector<DeploymentTarget> get_targets() const = 0;
    virtual DeploymentTarget get_target(const std::string& target_id) const = 0;
    virtual std::vector<DeploymentTarget> get_targets_by_environment(DeploymentEnvironment env) const = 0;
    virtual HealthCheckStatus check_target_health(const std::string& target_id) = 0;

    // Configuration management
    virtual void create_config(const DeploymentConfig& config) = 0;
    virtual void update_config(const std::string& config_id, const DeploymentConfig& config) = 0;
    virtual void delete_config(const std::string& config_id) = 0;
    virtual std::vector<DeploymentConfig> get_configs() const = 0;
    virtual DeploymentConfig get_config(const std::string& config_id) const = 0;
    virtual Json::Value merge_config_with_defaults(const std::string& config_id, const Json::Value& defaults) = 0;

    // Plan management
    virtual void create_plan(const DeploymentPlan& plan) = 0;
    virtual void update_plan(const std::string& plan_id, const DeploymentPlan& plan) = 0;
    virtual void delete_plan(const std::string& plan_id) = 0;
    virtual std::vector<DeploymentPlan> get_plans() const = 0;
    virtual DeploymentPlan get_plan(const std::string& plan_id) const = 0;
    virtual bool validate_plan(const std::string& plan_id) = 0;

    // Deployment execution
    virtual std::string execute_deployment(const std::string& plan_id, const std::string& triggered_by) = 0;
    virtual void cancel_deployment(const std::string& execution_id) = 0;
    virtual void pause_deployment(const std::string& execution_id) = 0;
    virtual void resume_deployment(const std::string& execution_id) = 0;
    virtual void rollback_deployment(const std::string& execution_id, const std::string& reason) = 0;
    virtual std::vector<DeploymentExecution> get_executions() const = 0;
    virtual DeploymentExecution get_execution(const std::string& execution_id) const = 0;
    virtual DeploymentStatus get_deployment_status(const std::string& execution_id) const = 0;

    // Health monitoring
    virtual void add_health_check(const HealthCheckDefinition& check) = 0;
    virtual void remove_health_check(const std::string& check_id) = 0;
    virtual void start_health_monitoring() = 0;
    virtual void stop_health_monitoring() = 0;
    virtual std::map<std::string, HealthCheckStatus> get_health_status() = 0;
    virtual void register_health_callback(std::function<void(const std::string&, HealthCheckStatus)> callback) = 0;

    // Resource monitoring
    virtual void start_resource_monitoring() = 0;
    virtual void stop_resource_monitoring() = 0;
    virtual ResourceUsage get_resource_usage(const std::string& target_id) = 0;
    virtual std::map<std::string, ResourceUsage> get_all_resource_usage() = 0;
    virtual void set_resource_alert_thresholds(const std::string& target_id, const std::map<std::string, double>& thresholds) = 0;

    // Template management
    virtual void create_template(const DeploymentTemplate& template_def) = 0;
    virtual void update_template(const std::string& template_id, const DeploymentTemplate& template_def) = 0;
    virtual void delete_template(const std::string& template_id) = 0;
    virtual std::vector<DeploymentTemplate> get_templates() const = 0;
    virtual DeploymentPlan create_plan_from_template(const std::string& template_id, const std::map<std::string, std::string>& parameters) = 0;

    // Analytics and reporting
    virtual DeploymentAnalytics get_deployment_analytics(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) = 0;
    virtual std::string generate_deployment_report(const std::string& format) = 0;
    virtual std::vector<std::string> get_deployment_insights() = 0;
    virtual std::map<std::string, std::string> get_performance_metrics() = 0;

    // Automation and scheduling
    virtual void schedule_deployment(const std::string& plan_id, const std::chrono::system_clock::time_point& scheduled_time) = 0;
    virtual void cancel_scheduled_deployment(const std::string& schedule_id) = 0;
    virtual std::vector<std::string> get_scheduled_deployments() = 0;
    virtual void enable_auto_deployment(const std::string& plan_id, const std::string& trigger_condition) = 0;
    virtual void disable_auto_deployment(const std::string& plan_id) = 0;

    // Security and compliance
    virtual void validate_deployment_compliance(const std::string& execution_id) = 0;
    virtual std::map<std::string, bool> get_compliance_status() = 0;
    virtual void enforce_deployment_policies(const std::string& execution_id) = 0;
    virtual void scan_artifacts_for_vulnerabilities(const std::string& artifact_id) = 0;

    // Integration with other systems
    virtual void integrate_with_logging(std::shared_ptr<logging::EnterpriseLogger> logger) = 0;
    virtual void integrate_with_monitoring(std::shared_ptr<monitoring::EnterpriseMonitor> monitor) = 0;
    virtual void integrate_with_compliance(std::shared_ptr<compliance::ComplianceFramework> compliance) = 0;
    virtual void integrate_with_security(std::shared_ptr<security::SecurityManager> security) = 0;

    // Configuration management
    virtual void set_deployment_config(const Json::Value& config) = 0;
    virtual Json::Value get_deployment_config() const = 0;
    virtual void export_deployment_config(const std::string& format, const std::string& output_path) = 0;
    virtual void import_deployment_config(const std::string& format, const std::string& input_path) = 0;

    // Disaster recovery
    virtual void create_deployment_snapshot(const std::string& snapshot_name) = 0;
    virtual void restore_deployment_snapshot(const std::string& snapshot_name) = 0;
    virtual std::vector<std::string> get_available_snapshots() = 0;
    virtual void test_disaster_recovery() = 0;

    // Multi-cloud support
    virtual void register_cloud_provider(const std::string& provider_name, const Json::Value& config) = 0;
    virtual void unregister_cloud_provider(const std::string& provider_name) = 0;
    virtual std::vector<std::string> get_registered_cloud_providers() const = 0;
    virtual bool validate_cloud_provider_config(const std::string& provider_name) = 0;
};

// Factory function
std::unique_ptr<DeploymentManager> create_deployment_manager();

// Convenience functions for common deployment scenarios
void deploy_with_rollback_protection(const std::string& plan_id,
                                    std::function<void()> deployment_func,
                                    std::function<void()> rollback_func,
                                    const std::shared_ptr<DeploymentManager>& manager);

void monitor_deployment_health(const std::string& execution_id,
                             std::shared_ptr<DeploymentManager> manager,
                             std::chrono::seconds interval);

void validate_deployment_artifacts(const std::vector<std::string>& artifact_ids,
                                 const std::shared_ptr<DeploymentManager>& manager);

// Deployment status macros
#define TURBOSNAIL_DEPLOY_SUCCESS(manager, plan_id, triggered_by) \
    manager->execute_deployment(plan_id, triggered_by)

#define TURBOSNAIL_DEPLOY_ROLLBACK(manager, execution_id, reason) \
    manager->rollback_deployment(execution_id, reason)

#define TURBOSNAIL_DEPLOY_HEALTH_CHECK(manager, target_id) \
    manager->check_target_health(target_id)

} // namespace deployment
} // namespace enterprise
} // namespace turbo_snail