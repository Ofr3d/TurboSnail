#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

namespace TurboSnail {
namespace Containers {

/**
 * Container Deployment System
 *
 * Provides modern deployment options including Docker containers, Kubernetes orchestration,
 * and cloud deployment templates for enterprise-scale deployments.
 */
class ContainerSystem {
public:
    struct DockerConfig {
        std::string imageName = "turbosnail/slicer:latest";
        std::string containerName = "turbosnail-app";
        std::map<std::string, std::string> environmentVars;
        std::vector<std::string> volumeMounts;
        std::vector<int> portMappings;
        std::vector<std::string> networkConfig;
        std::map<std::string, std::string> labels;
        int memoryLimitMB = 4096;
        int cpuLimit = 2;
        bool autoRestart = true;
        std::string healthCheckPath = "/health";
        int healthCheckInterval = 30;
    };

    struct KubernetesConfig {
        std::string namespaceName = "turbosnail";
        std::string deploymentName = "turbosnail-deployment";
        std::string serviceName = "turbosnail-service";
        int replicas = 3;
        std::map<std::string, std::string> annotations;
        std::map<std::string, std::string> nodeSelector;
        std::vector<std::map<std::string, std::string>> tolerations;
        std::map<std::string, std::string> resources;
        std::map<std::string, std::string> autoscaling;
        std::map<std::string, std::string> affinity;
        std::vector<std::map<std::string, std::string>> initContainers;
    };

    struct CloudDeployment {
        std::string provider; // aws, azure, gcp, digitalo
        std::string region;
        std::string instanceType;
        int instanceCount;
        std::map<std::string, std::string> tags;
        bool enableMonitoring = true;
        bool enableLogging = true;
        bool enableBackup = true;
        std::string storageSize = "100Gi";
        std::string databaseType = "postgresql";
        bool enableCDN = false;
        bool enableSSL = true;
    };

    using ProgressCallback = std::function<void(int, const std::string&)>;
    using CompletionCallback = std::function<void(bool, const std::string&)>;

    ContainerSystem();
    ~ContainerSystem();

    // Docker Operations
    bool buildDockerImage(const std::string& dockerfilePath = "Dockerfile", const std::string& contextPath = ".", ProgressCallback progress = nullptr);
    bool pushDockerImage(const std::string& registry = "docker.io", ProgressCallback progress = nullptr);
    bool pullDockerImage(const std::string& imageName, ProgressCallback progress = nullptr);
    bool runDockerContainer(const DockerConfig& config, ProgressCallback progress = nullptr);
    bool stopDockerContainer(const std::string& containerName);
    bool removeDockerContainer(const std::string& containerName);
    std::vector<std::map<std::string, std::string>> listDockerContainers() const;
    std::map<std::string, std::string> getContainerLogs(const std::string& containerName, int lines = 100) const;
    bool execInContainer(const std::string& containerName, const std::string& command);

    // Kubernetes Operations
    bool createKubernetesNamespace(const std::string& namespaceName);
    bool applyKubernetesManifest(const std::string& manifestPath);
    bool deployToKubernetes(const KubernetesConfig& config, ProgressCallback progress = nullptr);
    bool scaleKubernetesDeployment(const std::string& deploymentName, int replicas);
    bool rollbackKubernetesDeployment(const std::string& deploymentName, int revision);
    std::vector<std::map<std::string, std::string>> getKubernetesPods(const std::string& namespaceName = "") const;
    std::map<std::string, std::string> getKubernetesServices(const std::string& namespaceName = "") const;
    bool createKubernetesIngress(const std::string& ingressConfig);

    // Cloud Deployment
    bool deployToCloud(const CloudDeployment& config, ProgressCallback progress = nullptr);
    bool configureCloudProvider(const std::string& provider, const std::map<std::string, std::string>& credentials);
    bool deployToAWS(const CloudDeployment& config, ProgressCallback progress = nullptr);
    bool deployToAzure(const CloudDeployment& config, ProgressCallback progress = nullptr);
    bool deployToGCP(const CloudDeployment& config, ProgressCallback progress = nullptr);
    bool setupCloudMonitoring(const std::string& provider);
    bool setupCloudLogging(const std::string& provider);
    bool setupCloudBackup(const std::string& provider);

    // Container Orchestration
    bool setupDockerCompose(const std::string& composeFilePath);
    bool startDockerCompose(const std::string& serviceName = "");
    bool stopDockerCompose(const std::string& serviceName = "");
    bool restartDockerCompose(const std::string& serviceName = "");
    std::map<std::string, std::string> getComposeStatus() const;

    // Microservices Setup
    bool generateMicroservicesConfig();
    bool deployMicroservices(const std::map<std::string, std::string>& services);
    bool configureServiceMesh(const std::string& meshType = "istio");
    bool setupAPIGateway(const std::string& gatewayConfig);
    bool configureLoadBalancer(const std::string& balancerConfig);

    // Monitoring and Logging
    bool setupPrometheusMonitoring();
    bool setupGrafanaDashboard(const std::string& dashboardConfig);
    bool setupELKStack(); // Elasticsearch, Logstash, Kibana
    bool configureHealthChecks(const std::map<std::string, std::string>& healthConfig);
    bool setupAlerting(const std::map<std::string, std::string>& alertRules);

    // Security
    bool generateContainerSecurityScan();
    bool configureContainerRuntimeSecurity();
    bool setupNetworkPolicies(const std::string& policiesConfig);
    bool configureRBAC(const std::string& rbacConfig);
    bool setupSecretsManagement(const std::map<std::string, std::string>& secrets);

    // Configuration Management
    bool generateDockerfile(const std::string& outputPath = "Dockerfile");
    bool generateDockerCompose(const std::string& outputPath = "docker-compose.yml");
    bool generateKubernetesManifests(const std::string& outputDir = "k8s");
    bool generateHelmChart(const std::string& chartName = "turbosnail");
    bool generateTerraformConfig(const std::string& provider, const std::string& outputDir = "terraform");

    // Development Environment
    bool createDevContainer();
    bool startDevEnvironment(const std::map<std::string, std::string>& config);
    bool setupLocalKubernetes(const std::string& tool = "minikube");
    bool configureHotReload(const std::string& config);

    // Testing and Validation
    bool runContainerTests();
    bool validateContainerImage(const std::string& imageName);
    bool testKubernetesDeployment(const std::string& namespaceName);
    bool benchmarkContainerPerformance(const std::string& containerName);

    // Cleanup and Maintenance
    bool cleanupDockerImages();
    bool cleanupKubernetesResources(const std::string& namespaceName);
    bool pruneDockerSystem();
    bool backupContainerData(const std::string& backupPath);
    bool restoreContainerData(const std::string& backupPath);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

    // Internal helpers
    std::string executeCommand(const std::string& command, const std::vector<std::string>& args = {});
    bool validateDockerInstallation();
    bool validateKubernetesInstallation();
    std::string generateImageTag() const;
    std::map<std::string, std::string> parseContainerOutput(const std::string& output) const;
};

// Helm Chart Manager
class HelmChartManager {
public:
    HelmChartManager();
    ~HelmChartManager();

    bool createChart(const std::string& chartName, const std::string& version = "1.0.0");
    bool addDependency(const std::string& dependencyName, const std::string& version);
    bool generateChartTemplates(const std::map<std::string, std::string>& config);
    bool packageChart(const std::string& outputPath = ".");
    bool publishChart(const std::string& repository, const std::string& username, const std::string& password);
    bool installChart(const std::string& chartName, const std::string& releaseName, const std::map<std::string, std::string>& values = {});
    bool upgradeChart(const std::string& releaseName, const std::string& chartName, const std::map<std::string, std::string>& values = {});
    bool uninstallChart(const std::string& releaseName);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Terraform Infrastructure Manager
class TerraformManager {
public:
    struct InfrastructureConfig {
        std::string provider;
        std::string region;
        std::map<std::string, std::string> variables;
        std::map<std::string, std::string> outputs;
        bool enableStateManagement = true;
        std::string stateBackend = "s3";
        bool enableRemoteState = true;
    };

    TerraformManager();
    ~TerraformManager();

    bool init(const InfrastructureConfig& config);
    bool plan(const std::string& planOutput = "tfplan");
    bool apply(const std::string& planFile = "tfplan");
    bool destroy(const std::map<std::string, std::string>& targets = {});
    bool validateConfiguration();
    std::map<std::string, std::string> getOutputs() const;
    bool importResource(const std::string& resourceType, const std::string& resourceId);
    bool generateModule(const std::string& moduleName, const std::map<std::string, std::string>& config);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Container Security Scanner
class ContainerSecurityScanner {
public:
    struct SecurityIssue {
        std::string severity; // critical, high, medium, low
        std::string title;
        std::string description;
        std::string packageName;
        std::string installedVersion;
        std::string fixedVersion;
        std::string cveId;
        std::vector<std::string> references;
    };

    ContainerSecurityScanner();
    ~ContainerSecurityScanner();

    std::vector<SecurityIssue> scanImage(const std::string& imageName);
    std::vector<SecurityIssue> scanRunningContainer(const std::string& containerName);
    bool generateSecurityReport(const std::string& outputPath, const std::string& format = "json");
    bool checkCompliance(const std::map<std::string, std::string>& standards);
    bool fixVulnerabilities(const std::vector<SecurityIssue>& issues);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Container Monitoring System
class ContainerMonitoring {
public:
    struct ContainerMetrics {
        std::string containerName;
        double cpuUsage;
        double memoryUsage;
        double diskUsage;
        double networkIn;
        double networkOut;
        int uptimeSeconds;
        int restartCount;
        std::string status;
    };

    ContainerMonitoring();
    ~ContainerMonitoring();

    bool startMonitoring(const std::string& containerName);
    void stopMonitoring(const std::string& containerName);
    ContainerMetrics getMetrics(const std::string& containerName) const;
    std::vector<ContainerMetrics> getAllMetrics() const;
    bool setAlertThreshold(const std::string& metric, double threshold);
    bool exportMetrics(const std::string& format = "prometheus") const;
    bool setupDashboard(const std::string& dashboardConfig);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace Containers
} // namespace TurboSnail