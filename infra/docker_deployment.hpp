#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>

namespace TurboSnail::Infrastructure {

/**
 * @enum ContainerPlatform
 * @brief Supported container platforms
 */
enum class ContainerPlatform {
    DOCKER,
    PODMAN,
    KUBERNETES,
    OPENSHIFT,
    AWS_ECS,
    AZURE_CONTAINERS,
    GCP_CLOUD_RUN
};

/**
 * @enum ContainerArchitecture
 * @brief Supported container architectures
 */
enum class ContainerArchitecture {
    X86_64,
    ARM64,
    ARM32,
    PPC64LE,
    S390X
};

/**
 * @struct ContainerImage
 * @brief Container image configuration
 */
struct ContainerImage {
    std::string name;
    std::string tag = "latest";
    std::string base_image;
    std::vector<std::string> build_args;
    std::vector<std::string> environment_vars;
    std::map<std::string, std::string> labels;
    std::vector<std::string> ports;
    std::vector<std::string> volumes;
    std::vector<std::string> dependencies;
    bool multi_stage_build = false;
    bool security_scanning = true;
    int memory_limit_mb = 2048;
    int cpu_limit = 2;
};

/**
 * @struct ContainerService
 * @brief Container service configuration
 */
struct ContainerService {
    std::string name;
    ContainerImage image;
    int replicas = 1;
    std::map<std::string, std::string> environment;
    std::map<int, int> port_mappings;
    std::vector<std::string> volume_mounts;
    std::vector<std::string> health_check_commands;
    std::vector<std::string> startup_commands;
    std::map<std::string, std::string> resource_limits;
    std::map<std::string, std::string> resource_requests;
    bool auto_scaling = false;
    int min_replicas = 1;
    int max_replicas = 10;
    double cpu_target = 80.0;
    double memory_target = 80.0;
};

/**
 * @struct ContainerNetwork
 * @brief Container network configuration
 */
struct ContainerNetwork {
    std::string name;
    std::string driver = "bridge";
    std::string subnet;
    std::map<std::string, std::string> options;
    bool enable_encryption = false;
    bool ipv6_enabled = false;
};

/**
 * @struct DeploymentStrategy
 * @brief Container deployment strategy
 */
struct DeploymentStrategy {
    std::string type = "rolling_update";
    int max_unavailable = 1;
    int max_surge = 1;
    int deployment_timeout_seconds = 600;
    int health_check_interval_seconds = 10;
    int health_check_timeout_seconds = 5;
    int health_check_retries = 3;
    bool rollback_on_failure = true;
};

/**
 * @struct ContainerBuildResult
 * @brief Results from container build operations
 */
struct ContainerBuildResult {
    bool success = false;
    std::string image_id;
    std::string image_digest;
    double build_time_seconds = 0.0;
    std::string image_size;
    std::vector<std::string> security_warnings;
    std::vector<std::string> vulnerabilities;
    std::map<std::string, std::string> metadata;
};

/**
 * @struct ContainerDeployResult
 * @brief Results from container deployment operations
 */
struct ContainerDeployResult {
    bool success = false;
    std::string deployment_id;
    std::string service_name;
    std::vector<std::string> container_ids;
    std::string external_url;
    std::chrono::system_clock::time_point deployment_time;
    std::map<std::string, std::string> service_status;
    std::vector<std::string> health_check_results;
};

/**
 * @class DockerDeploymentSystem
 * @brief Complete containerized deployment system
 */
class DockerDeploymentSystem {
public:
    /**
     * @brief Constructor for Docker deployment system
     * @param platform Container platform
     */
    explicit DockerDeploymentSystem(ContainerPlatform platform = ContainerPlatform::DOCKER);

    /**
     * @brief Destructor
     */
    virtual ~DockerDeploymentSystem() = default;

    /**
     * @brief Build container image
     * @param image Container image configuration
     * @param dockerfile_path Path to Dockerfile
     * @param context_path Build context path
     * @return Build result
     */
    virtual ContainerBuildResult buildImage(
        const ContainerImage& image,
        const std::string& dockerfile_path,
        const std::string& context_path = "."
    );

    /**
     * @brief Push image to registry
     * @param image Container image configuration
     * @param registry_url Registry URL
     * @return Push success status
     */
    virtual bool pushImage(
        const ContainerImage& image,
        const std::string& registry_url = ""
    );

    /**
     * @brief Pull image from registry
     * @param image_name Image name with tag
     * @param registry_url Registry URL
     * @return Pull success status
     */
    virtual bool pullImage(
        const std::string& image_name,
        const std::string& registry_url = ""
    );

    /**
     * @brief Deploy container service
     * @param service Container service configuration
     * @param strategy Deployment strategy
     * @return Deployment result
     */
    virtual ContainerDeployResult deployService(
        const ContainerService& service,
        const DeploymentStrategy& strategy = DeploymentStrategy{}
    );

    /**
     * @brief Update running service
     * @param service_name Service name
     * @param new_image New image to deploy
     * @param strategy Deployment strategy
     * @return Update result
     */
    virtual ContainerDeployResult updateService(
        const std::string& service_name,
        const ContainerImage& new_image,
        const DeploymentStrategy& strategy = DeploymentStrategy{}
    );

    /**
     * @brief Scale service
     * @param service_name Service name
     * @param replicas Number of replicas
     * @return Scale success status
     */
    virtual bool scaleService(const std::string& service_name, int replicas);

    /**
     * @brief Stop service
     * @param service_name Service name
     * @return Stop success status
     */
    virtual bool stopService(const std::string& service_name);

    /**
     * @brief Start service
     * @param service_name Service name
     * @return Start success status
     */
    virtual bool startService(const std::string& service_name);

    /**
     * @brief Remove service
     * @param service_name Service name
     * @return Remove success status
     */
    virtual bool removeService(const std::string& service_name);

    /**
     * @brief Get service status
     * @param service_name Service name
     * @return Service status information
     */
    virtual std::map<std::string, std::variant<std::string, int, bool>> getServiceStatus(
        const std::string& service_name
    );

    /**
     * @brief Get service logs
     * @param service_name Service name
     * @param lines Number of lines to retrieve
     * @return Service logs
     */
    virtual std::vector<std::string> getServiceLogs(
        const std::string& service_name,
        int lines = 100
    );

    /**
     * @brief Execute command in container
     * @param service_name Service name
     * @param command Command to execute
     * @return Command output
     */
    virtual std::pair<std::string, int> executeInContainer(
        const std::string& service_name,
        const std::string& command
    );

    /**
     * @brief Create container network
     * @param network Network configuration
     * @return Network creation success
     */
    virtual bool createNetwork(const ContainerNetwork& network);

    /**
     * @brief Create multi-container application
     * @param services List of services
     * @param networks List of networks
     * @return Application deployment result
     */
    virtual std::vector<ContainerDeployResult> deployApplication(
        const std::vector<ContainerService>& services,
        const std::vector<ContainerNetwork>& networks = {}
    );

    /**
     * @brief Generate Kubernetes manifests
     * @param services List of services
     * @return Kubernetes YAML manifests
     */
    virtual std::string generateKubernetesManifests(
        const std::vector<ContainerService>& services
    );

    /**
     * @brief Generate Docker Compose file
     * @param services List of services
     * @param networks List of networks
     * @return Docker Compose YAML
     */
    virtual std::string generateDockerCompose(
        const std::vector<ContainerService>& services,
        const std::vector<ContainerNetwork>& networks = {}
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
    ContainerPlatform platform_;
    std::function<void(const std::string&, int)> progress_callback_;
    std::function<void(const std::string&)> log_callback_;
    std::map<std::string, ContainerService> active_services_;
    std::map<std::string, ContainerNetwork> active_networks_;

    /**
     * @brief Initialize container platform
     */
    virtual void initializePlatform();

    /**
     * @brief Validate Docker installation
     * @return Validation status
     */
    virtual bool validateInstallation();

    /**
     * @brief Execute Docker command
     * @param command Docker command
     * @param timeout_seconds Timeout in seconds
     * @return Command output and exit code
     */
    virtual std::pair<std::string, int> executeDockerCommand(
        const std::string& command,
        int timeout_seconds = 300
    );

    /**
     * @brief Parse Docker command output
     * @param output Raw command output
     * @param format Output format (json, table)
     * @return Parsed data
     */
    virtual std::map<std::string, std::string> parseDockerOutput(
        const std::string& output,
        const std::string& format = "table"
    );

    /**
     * @brief Generate Dockerfile
     * @param image Container image configuration
     * @return Dockerfile content
     */
    virtual std::string generateDockerfile(const ContainerImage& image);

    /**
     * @brief Perform security scan
     * @param image_id Container image ID
     * @return Security scan results
     */
    virtual std::map<std::string, std::vector<std::string>> performSecurityScan(
        const std::string& image_id
    );

    /**
     * @brief Monitor container health
     * @param service_name Service name
     * @return Health status
     */
    virtual std::map<std::string, std::string> monitorContainerHealth(
        const std::string& service_name
    );

    /**
     * @brief Setup container networking
     * @param networks Network configurations
     */
    virtual void setupNetworking(const std::vector<ContainerNetwork>& networks);

    /**
     * @brief Setup container volumes
     * @param volumes Volume configurations
     */
    virtual void setupVolumes(const std::vector<std::string>& volumes);

    /**
     * @brief Setup resource limits
     * @param service Service configuration
     */
    virtual void setupResourceLimits(const ContainerService& service);

    /**
     * @brief Setup environment variables
     * @param service Service configuration
     */
    virtual void setupEnvironment(const ContainerService& service);

    /**
     * @brief Setup health checks
     * @param service Service configuration
     */
    virtual void setupHealthChecks(const ContainerService& service);

private:
    std::string docker_engine_path_;
    std::map<std::string, std::string> platform_config_;

    /**
     * @brief Build multi-stage Docker image
     * @param image Container image configuration
     * @param dockerfile_path Path to Dockerfile
     * @param context_path Build context path
     * @return Build result
     */
    ContainerBuildResult buildMultiStageImage(
        const ContainerImage& image,
        const std::string& dockerfile_path,
        const std::string& context_path
    );

    /**
     * @brief Optimize image size
     * @param image_id Image ID
     * @return Optimization results
     */
    std::map<std::string, std::string> optimizeImageSize(const std::string& image_id);

    /**
     * @brief Configure container logging
     * @param service Service configuration
     */
    void configureLogging(const ContainerService& service);

    /**
     * @brief Configure container security
     * @param service Service configuration
     */
    void configureSecurity(const ContainerService& service);
};

} // namespace TurboSnail::Infrastructure