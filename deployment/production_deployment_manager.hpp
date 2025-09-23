#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <atomic>

namespace turbo_snail {
namespace deployment {

/**
 * @brief Production deployment manager for TurboSnail
 *
 * This class manages the complete production deployment pipeline including
 * build automation, package creation, distribution, and monitoring.
 */
class ProductionDeploymentManager {
public:
    ProductionDeploymentManager();
    ~ProductionDeploymentManager();

    // Core deployment operations
    bool initialize_production_environment();
    bool execute_production_deployment();
    bool validate_deployment_readiness();
    bool monitor_deployment_health();

    // Build and package management
    bool trigger_production_build();
    bool create_deployment_packages();
    bool sign_packages();
    bool validate_package_integrity();

    // Multi-channel distribution
    bool deploy_to_website();
    bool deploy_to_github();
    bool deploy_to_steam();
    bool deploy_to_enterprise_portal();

    // Monitoring and analytics
    bool setup_production_monitoring();
    bool collect_deployment_metrics();
    bool generate_deployment_report();
    bool setup_alerting_system();

    // Rollback and recovery
    bool create_deployment_snapshot();
    bool rollback_deployment(const std::string& version);
    bool recover_from_failure();

    // Configuration management
    void load_deployment_config(const std::string& config_path);
    void update_deployment_config(const std::string& key, const std::string& value);
    std::string get_deployment_status() const;

    // Enterprise features
    bool generate_enterprise_packages();
    bool deploy_to_cdn();
    bool setup_enterprise_monitoring();

    // Accessors
    bool is_deployment_running() const { return deployment_running_.load(); }
    std::string get_current_version() const { return current_version_; }
    std::vector<std::string> get_deployment_history() const { return deployment_history_; }

private:
    // Core infrastructure
    std::atomic<bool> deployment_running_;
    std::atomic<bool> monitoring_active_;
    std::string current_version_;
    std::string deployment_id_;
    std::vector<std::string> deployment_history_;
    std::unordered_map<std::string, std::string> deployment_config_;

    // Build system
    std::filesystem::path build_directory_;
    std::filesystem::path output_directory_;
    std::filesystem::path config_directory_;

    // Deployment tracking
    std::chrono::system_clock::time_point deployment_start_time_;
    std::chrono::system_clock::time_point deployment_end_time_;
    std::unordered_map<std::string, bool> deployment_success_status_;

    // Monitoring and health
    std::thread monitoring_thread_;
    std::thread health_check_thread_;
    std::unordered_map<std::string, double> performance_metrics_;
    std::unordered_map<std::string, std::string> health_status_;

    // Enterprise features
    bool enterprise_mode_;
    std::string enterprise_config_path_;
    std::vector<std::string> enterprise_deployments_;

    // Helper methods
    bool validate_prerequisites();
    bool setup_build_environment();
    bool execute_build_pipeline();
    bool create_installer_packages();
    bool create_portable_packages();
    bool generate_checksums();
    bool create_release_notes();

    // Distribution helpers
    bool upload_to_cdn(const std::string& file_path);
    bool create_github_release();
    bool prepare_steam_build();
    bool update_enterprise_portal();

    // Monitoring helpers
    void monitoring_worker();
    void health_check_worker();
    bool collect_system_metrics();
    bool check_application_health();
    bool validate_network_connectivity();

    // Recovery helpers
    bool create_recovery_point();
    bool restore_from_recovery_point(const std::string& recovery_id);
    bool cleanup_failed_deployment();

    // Configuration helpers
    void load_default_config();
    void validate_config();
    void save_deployment_state();
    void load_deployment_state();

    // Utility methods
    std::string generate_deployment_id();
    std::string get_timestamp() const;
    void log_deployment_event(const std::string& event);
    bool check_disk_space(const std::filesystem::path& path, size_t required_mb);
    bool verify_network_connectivity(const std::string& url);

    // Security and validation
    bool perform_security_scan();
    bool validate_package_signatures();
    bool check_vulnerabilities();
    bool generate_security_report();

    // Performance optimization
    void optimize_build_process();
    void parallelize_package_creation();
    void cache_dependencies();
    void cleanup_temporary_files();
};

/**
 * @brief Deployment metrics collector
 */
class DeploymentMetrics {
public:
    DeploymentMetrics();

    void record_build_time(std::chrono::milliseconds duration);
    void record_package_size(const std::string& package_name, size_t size_bytes);
    void record_deployment_success(const std::string& channel);
    void record_deployment_failure(const std::string& channel, const std::string& error);
    void record_user_download(const std::string& version, const std::string& channel);

    std::unordered_map<std::string, double> get_metrics() const;
    std::string generate_metrics_report() const;

private:
    std::unordered_map<std::string, double> metrics_;
    std::vector<std::string> deployment_events_;
    std::mutex metrics_mutex_;

    void update_metric(const std::string& key, double value);
    void log_event(const std::string& event);
};

/**
 * @brief Configuration management for production deployment
 */
class DeploymentConfiguration {
public:
    struct Config {
        std::string version;
        std::string build_type;
        std::vector<std::string> target_platforms;
        std::vector<std::string> distribution_channels;
        bool enable_signing;
        bool enable_monitoring;
        bool enable_enterprise_features;
        std::string cdn_endpoint;
        std::string github_repository;
        std::string steam_app_id;
        std::unordered_map<std::string, std::string> custom_settings;
    };

    DeploymentConfiguration();
    ~DeploymentConfiguration();

    bool load_from_file(const std::string& config_path);
    bool save_to_file(const std::string& config_path) const;
    void set_config(const Config& config);
    Config get_config() const;
    void validate_config() const;

    // Convenience methods
    void set_version(const std::string& version);
    void add_distribution_channel(const std::string& channel);
    void remove_distribution_channel(const std::string& channel);
    void set_custom_setting(const std::string& key, const std::string& value);
    std::string get_custom_setting(const std::string& key) const;

private:
    Config config_;
    std::string config_path_;
    std::mutex config_mutex_;

    void create_default_config();
    bool validate_version_format(const std::string& version) const;
    bool validate_distribution_channels() const;
    bool validate_required_settings() const;
};

// Factory functions
std::unique_ptr<ProductionDeploymentManager> create_production_deployment_manager();
std::unique_ptr<DeploymentMetrics> create_deployment_metrics();
std::unique_ptr<DeploymentConfiguration> create_deployment_configuration();

} // namespace deployment
} // namespace turbo_snail