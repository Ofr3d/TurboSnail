#include "container_deployment_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <regex>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <numeric>

namespace turbo_snail {
namespace enterprise {

ContainerDeploymentSystem::ContainerDeploymentSystem()
    : initialized_(false) {
}

ContainerDeploymentSystem::~ContainerDeploymentSystem() {
    shutdown();
}

bool ContainerDeploymentSystem::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        utils::logging::get().info("Initializing Container Deployment System...");

        // Set default paths
        kube_config_path_ = std::getenv("KUBECONFIG") ? std::getenv("KUBECONFIG") : "~/.kube/config";
        docker_config_path_ = std::getenv("DOCKER_CONFIG") ? std::getenv("DOCKER_CONFIG") : "~/.docker/config.json";

        // Start background threads
        should_stop_ = false;
        monitoring_thread_ = std::thread(&ContainerDeploymentSystem::monitoring_thread_func, this);
        scaling_thread_ = std::thread(&ContainerDeploymentSystem::scaling_thread_func, this);
        health_check_thread_ = std::thread(&ContainerDeploymentSystem::health_check_thread_func, this);

        initialized_ = true;
        utils::logging::get().info("Container Deployment System initialized successfully");
        return true;

    } catch (const std::exception& e) {
        utils::logging::get().error("Failed to initialize Container Deployment System: " + std::string(e.what()));
        return false;
    }
}

void ContainerDeploymentSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    utils::logging::get().info("Shutting down Container Deployment System...");

    // Signal threads to stop
    should_stop_ = true;

    // Join threads
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    if (scaling_thread_.joinable()) {
        scaling_thread_.join();
    }
    if (health_check_thread_.joinable()) {
        health_check_thread_.join();
    }

    initialized_ = false;
    utils::logging::get().info("Container Deployment System shutdown complete");
}

bool ContainerDeploymentSystem::is_initialized() const {
    return initialized_;
}

// Docker operations
bool ContainerDeploymentSystem::build_docker_image(const std::string& dockerfile_path, const std::string& image_name, const std::string& image_tag) {
    if (!initialized_) {
        return false;
    }

    std::string full_image_name = image_name + ":" + image_tag;
    std::string command = "docker build -t " + full_image_name + " " + dockerfile_path;

    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to build Docker image: " + full_image_name);
        return false;
    }

    utils::logging::get().info("Built Docker image: " + full_image_name);
    return true;
}

bool ContainerDeploymentSystem::push_docker_image(const std::string& image_name, const std::string& registry_url) {
    std::string command = "docker push " + image_name;
    if (!registry_url.empty()) {
        command = "docker tag " + image_name + " " + registry_url + "/" + image_name;
        std::string output;
        if (!execute_docker_command(command, output)) {
            return false;
        }
        command = "docker push " + registry_url + "/" + image_name;
    }

    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to push Docker image: " + image_name);
        return false;
    }

    utils::logging::get().info("Pushed Docker image: " + image_name);
    return true;
}

bool ContainerDeploymentSystem::pull_docker_image(const std::string& image_name) {
    std::string command = "docker pull " + image_name;
    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to pull Docker image: " + image_name);
        return false;
    }

    utils::logging::get().info("Pulled Docker image: " + image_name);
    return true;
}

std::string ContainerDeploymentSystem::run_docker_container(const ContainerConfig& config) {
    if (!validate_docker_config(config)) {
        return "";
    }

    std::string command = generate_docker_run_command(config);
    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to run Docker container: " + config.container_name);
        return "";
    }

    // Extract container ID from output
    std::regex container_id_regex("([a-f0-9]{12})");
    std::smatch match;
    if (std::regex_search(output, match, container_id_regex)) {
        std::string container_id = match[1].str();
        utils::logging::get().info("Started Docker container: " + config.container_name + " (ID: " + container_id + ")");
        return container_id;
    }

    return "";
}

bool ContainerDeploymentSystem::stop_docker_container(const std::string& container_id) {
    std::string command = "docker stop " + container_id;
    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to stop Docker container: " + container_id);
        return false;
    }

    utils::logging::get().info("Stopped Docker container: " + container_id);
    return true;
}

bool ContainerDeploymentSystem::remove_docker_container(const std::string& container_id) {
    std::string command = "docker rm " + container_id;
    std::string output;
    if (!execute_docker_command(command, output)) {
        utils::logging::get().error("Failed to remove Docker container: " + container_id);
        return false;
    }

    utils::logging::get().info("Removed Docker container: " + container_id);
    return true;
}

std::vector<std::string> ContainerDeploymentSystem::list_docker_containers() const {
    std::string command = "docker ps -a --format \"{{.ID}}\\t{{.Names}}\\t{{.Status}}\\t{{.Image}}\"";
    std::string output;
    std::vector<std::string> containers;

    if (execute_docker_command(command, output)) {
        std::istringstream iss(output);
        std::string line;
        while (std::getline(iss, line)) {
            containers.push_back(line);
        }
    }

    return containers;
}

// Kubernetes operations
bool ContainerDeploymentSystem::deploy_to_kubernetes(const KubernetesConfig& config) {
    if (!validate_kubernetes_config(config)) {
        return false;
    }

    // Create namespace if it doesn't exist
    if (!config.namespace_name.empty() && config.namespace_name != "default") {
        create_namespace(config.namespace_name);
    }

    // Generate and apply deployment YAML
    std::string yaml_content = generate_kubernetes_yaml(config);

    // Write to temporary file
    std::string temp_file = "/tmp/turbosnail-deployment-" + generate_deployment_id() + ".yaml";
    std::ofstream file(temp_file);
    file << yaml_content;
    file.close();

    // Apply the deployment
    bool success = apply_kubernetes_manifest(temp_file);

    // Clean up temporary file
    std::filesystem::remove(temp_file);

    if (success) {
        utils::logging::get().info("Deployed to Kubernetes: " + config.deployment_name);
        if (deployment_callback_) {
            deployment_callback_(config.deployment_name, true);
        }
    }

    return success;
}

bool ContainerDeploymentSystem::update_kubernetes_deployment(const std::string& deployment_name, const KubernetesConfig& config) {
    std::string command = "kubectl apply -f -";
    std::string yaml_content = generate_kubernetes_yaml(config);

    std::string output;
    if (!execute_kubectl_command(command, output, yaml_content)) {
        utils::logging::get().error("Failed to update Kubernetes deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Updated Kubernetes deployment: " + deployment_name);
    return true;
}

bool ContainerDeploymentSystem::scale_kubernetes_deployment(const std::string& deployment_name, int replica_count) {
    std::string namespace_flag = "default";
    std::string command = "kubectl scale deployment " + deployment_name + " --replicas=" + std::to_string(replica_count) + " -n " + namespace_flag;

    std::string output;
    if (!execute_kubectl_command(command, output)) {
        utils::logging::get().error("Failed to scale Kubernetes deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Scaled Kubernetes deployment: " + deployment_name + " to " + std::to_string(replica_count) + " replicas");
    if (scaling_callback_) {
        scaling_callback_(deployment_name, replica_count);
    }
    return true;
}

bool ContainerDeploymentSystem::delete_kubernetes_deployment(const std::string& deployment_name) {
    std::string command = "kubectl delete deployment " + deployment_name;
    std::string output;
    if (!execute_kubectl_command(command, output)) {
        utils::logging::get().error("Failed to delete Kubernetes deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Deleted Kubernetes deployment: " + deployment_name);
    return true;
}

std::vector<std::string> ContainerDeploymentSystem::list_kubernetes_deployments() const {
    std::string command = "kubectl get deployments -o custom-columns=NAME:.metadata.name,REPLICAS:.spec.replicas,AVAILABLE:.status.availableReplicas -o no-headers";
    std::string output;
    std::vector<std::string> deployments;

    if (execute_kubectl_command(command, output)) {
        std::istringstream iss(output);
        std::string line;
        while (std::getline(iss, line)) {
            deployments.push_back(line);
        }
    }

    return deployments;
}

// Multi-tenant deployment
bool ContainerDeploymentSystem::deploy_tenant_isolated_stack(const std::string& tenant_id, const KubernetesConfig& config) {
    // Create tenant-specific namespace
    std::string namespace_name = generate_namespace_name(tenant_id);
    if (!create_namespace(namespace_name)) {
        return false;
    }

    // Update config with tenant-specific namespace
    KubernetesConfig tenant_config = config;
    tenant_config.namespace_name = namespace_name;
    tenant_config.deployment_name = config.deployment_name + "-" + tenant_id;

    // Add tenant labels
    tenant_config.labels["tenant"] = tenant_id;
    tenant_config.labels["app.kubernetes.io/tenant"] = tenant_id;

    // Deploy tenant stack
    return deploy_to_kubernetes(tenant_config);
}

bool ContainerDeploymentSystem::isolate_tenant_network(const std::string& tenant_id) {
    std::string namespace_name = generate_namespace_name(tenant_id);

    // Create network policy for tenant isolation
    std::string network_policy = R"(
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: tenant-isolation
  namespace: )" + namespace_name + R"(
spec:
  podSelector: {}
  policyTypes:
  - Ingress
  - Egress
  ingress:
  - from:
    - namespaceSelector:
        matchLabels:
          tenant: )" + tenant_id + R"(
  egress:
  - to:
    - namespaceSelector:
        matchLabels:
          tenant: )" + tenant_id + R"(
)";

    std::string command = "kubectl apply -f -";
    std::string output;
    if (!execute_kubectl_command(command, output, network_policy)) {
        utils::logging::get().error("Failed to create network policy for tenant: " + tenant_id);
        return false;
    }

    utils::logging::get().info("Created network isolation for tenant: " + tenant_id);
    return true;
}

// Deployment strategies
bool ContainerDeploymentSystem::execute_deployment_strategy(const std::string& deployment_name, const DeploymentStrategy& strategy) {
    switch (strategy.strategy_type) {
        case DeploymentStrategy::Type::ROLLING_UPDATE:
            return execute_rolling_update_strategy(deployment_name, strategy);
        case DeploymentStrategy::Type::BLUE_GREEN:
            return execute_blue_green_strategy(deployment_name, strategy);
        case DeploymentStrategy::Type::CANARY:
            return execute_canary_strategy(deployment_name, strategy, 0.1);
        case DeploymentStrategy::Type::RECREATE:
            return execute_recreate_strategy(deployment_name, strategy);
        default:
            return false;
    }
}

bool ContainerDeploymentSystem::perform_rolling_update(const std::string& deployment_name, const DeploymentStrategy& strategy) {
    std::string command = "kubectl rollout status deployment/" + deployment_name + " --timeout=" + std::to_string(strategy.rollout_duration) + "s";
    std::string output;
    if (!execute_kubectl_command(command, output)) {
        utils::logging::get().error("Rolling update failed for deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Rolling update completed for deployment: " + deployment_name);
    return true;
}

bool ContainerDeploymentSystem::perform_blue_green_deployment(const std::string& deployment_name, const DeploymentStrategy& strategy) {
    std::string green_deployment = deployment_name + "-green";

    // Scale up green deployment
    if (!scale_kubernetes_deployment(green_deployment, strategy.max_surge)) {
        return false;
    }

    // Wait for green deployment to be ready
    std::string command = "kubectl rollout status deployment/" + green_deployment + " --timeout=" + std::to_string(strategy.rollout_duration) + "s";
    std::string output;
    if (!execute_kubectl_command(command, output)) {
        return false;
    }

    // Switch traffic to green deployment
    // Update service selector to point to green deployment
    std::string service_update = "kubectl patch service " + deployment_name + " -p '{\"spec\":{\"selector\":{\"app\":\"" + green_deployment + "\"}}}'";
    if (!execute_kubectl_command(service_update, output)) {
        return false;
    }

    // Scale down blue deployment
    scale_kubernetes_deployment(deployment_name, 0);

    utils::logging::get().info("Blue-green deployment completed for: " + deployment_name);
    return true;
}

bool ContainerDeploymentSystem::perform_canary_deployment(const std::string& deployment_name, const DeploymentStrategy& strategy, double canary_ratio) {
    std::string canary_deployment = deployment_name + "-canary";

    // Deploy canary with specified ratio
    int canary_replicas = static_cast<int>(strategy.max_surge * canary_ratio);
    if (!scale_kubernetes_deployment(canary_deployment, canary_replicas)) {
        return false;
    }

    // Monitor canary deployment health
    std::this_thread::sleep_for(std::chrono::minutes(5)); // Monitor for 5 minutes

    // If canary is healthy, proceed with full rollout
    if (is_deployment_healthy(canary_deployment)) {
        return perform_rolling_update(deployment_name, strategy);
    } else {
        utils::logging::get().warning("Canary deployment failed, rolling back");
        return rollback_deployment(deployment_name, "previous");
    }
}

bool ContainerDeploymentSystem::rollback_deployment(const std::string& deployment_name, const std::string& rollback_version) {
    std::string command = "kubectl rollout undo deployment/" + deployment_name + " --to-revision=" + rollback_version;
    std::string output;
    if (!execute_kubectl_command(command, output)) {
        utils::logging::get().error("Rollback failed for deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Rollback completed for deployment: " + deployment_name);
    return true;
}

// Auto-scaling
bool ContainerDeploymentSystem::configure_auto_scaling(const std::string& deployment_name, const ScalingConfig& config) {
    // Create Horizontal Pod Autoscaler
    std::string hpa_yaml = R"(
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata:
  name: )" + deployment_name + R"(-hpa
spec:
  scaleTargetRef:
    apiVersion: apps/v1
    kind: Deployment
    name: )" + deployment_name + R"(
  minReplicas: )" + std::to_string(config.min_replicas) + R"(
  maxReplicas: )" + std::to_string(config.max_replicas) + R"(
  metrics:
  - type: Resource
    resource:
      name: cpu
      target:
        type: Utilization
        averageUtilization: )" + std::to_string(config.target_cpu_utilization) + R"(
  - type: Resource
    resource:
      name: memory
      target:
        type: Utilization
        averageUtilization: )" + std::to_string(config.target_memory_utilization) + R"(
)";

    std::string command = "kubectl apply -f -";
    std::string output;
    if (!execute_kubectl_command(command, output, hpa_yaml)) {
        utils::logging::get().error("Failed to configure auto-scaling for deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Configured auto-scaling for deployment: " + deployment_name);
    return true;
}

// Load balancing
bool ContainerDeploymentSystem::configure_load_balancer(const std::string& service_name, const std::map<std::string, std::string>& config) {
    std::string service_yaml = R"(
apiVersion: v1
kind: Service
metadata:
  name: )" + service_name + R"(
  annotations:
    service.beta.kubernetes.io/aws-load-balancer-type: nlb
spec:
  type: LoadBalancer
  selector:
    app: )" + config.at("app") + R"(
  ports:
  - protocol: TCP
    port: )" + config.at("port") + R"(
    targetPort: )" + config.at("targetPort") + R"(
)";

    std::string command = "kubectl apply -f -";
    std::string output;
    if (!execute_kubectl_command(command, output, service_yaml)) {
        utils::logging::get().error("Failed to configure load balancer for service: " + service_name);
        return false;
    }

    utils::logging::get().info("Configured load balancer for service: " + service_name);
    return true;
}

// Health monitoring
bool ContainerDeploymentSystem::configure_health_checks(const std::string& deployment_name, const std::vector<std::string>& health_checks) {
    // This would update the deployment with liveness and readiness probes
    std::string patch_command = R"(
kubectl patch deployment )" + deployment_name + R"( --type='json' -p='[{"op": "add", "path": "/spec/template/spec/containers/0/livenessProbe", "value": {"httpGet": {"path": "/health", "port": 8080}, "initialDelaySeconds": 30, "periodSeconds": 10}}]'
)";

    std::string output;
    if (!execute_kubectl_command(patch_command, output)) {
        utils::logging::get().error("Failed to configure health checks for deployment: " + deployment_name);
        return false;
    }

    utils::logging::get().info("Configured health checks for deployment: " + deployment_name);
    return true;
}

bool ContainerDeploymentSystem::is_deployment_healthy(const std::string& deployment_name) const {
    std::string command = "kubectl get deployment " + deployment_name + " -o jsonpath='{.status.readyReplicas}'";
    std::string output;
    if (!execute_kubectl_command(command, output)) {
        return false;
    }

    // Remove quotes from output
    output.erase(std::remove(output.begin(), output.end(), '\''), output.end());

    int ready_replicas = std::stoi(output);
    return ready_replicas > 0;
}

// Monitoring and logging
bool ContainerDeploymentSystem::setup_monitoring_stack(const MonitoringConfig& config) {
    // Deploy Prometheus
    std::string prometheus_deploy = "helm install prometheus prometheus-community/prometheus --namespace monitoring --create-namespace";
    std::string output;
    if (!execute_kubectl_command(prometheus_deploy, output)) {
        utils::logging::get().error("Failed to deploy Prometheus");
        return false;
    }

    // Deploy Grafana
    std::string grafana_deploy = "helm install grafana grafana/grafana --namespace monitoring";
    if (!execute_kubectl_command(grafana_deploy, output)) {
        utils::logging::get().error("Failed to deploy Grafana");
        return false;
    }

    utils::logging::get().info("Monitoring stack deployed successfully");
    return true;
}

// Thread functions
void ContainerDeploymentSystem::monitoring_thread_func() {
    while (!should_stop_) {
        try {
            collect_deployment_metrics();
            std::this_thread::sleep_for(std::chrono::minutes(1));
        } catch (const std::exception& e) {
            utils::logging::get().error("Monitoring thread error: " + std::string(e.what()));
        }
    }
}

void ContainerDeploymentSystem::scaling_thread_func() {
    while (!should_stop_) {
        try {
            process_scaling_events();
            std::this_thread::sleep_for(std::chrono::minutes(5));
        } catch (const std::exception& e) {
            utils::logging::get().error("Scaling thread error: " + std::string(e.what()));
        }
    }
}

void ContainerDeploymentSystem::health_check_thread_func() {
    while (!should_stop_) {
        try {
            perform_health_checks();
            std::this_thread::sleep_for(std::chrono::seconds(30));
        } catch (const std::exception& e) {
            utils::logging::get().error("Health check thread error: " + std::string(e.what()));
        }
    }
}

void ContainerDeploymentSystem::collect_deployment_metrics() {
    // Collect metrics from all deployments
    auto deployments = list_kubernetes_deployments();
    for (const auto& deployment : deployments) {
        analyze_deployment_performance(deployment);
    }
}

void ContainerDeploymentSystem::process_scaling_events() {
    // Process auto-scaling events
    // This would check HPA status and trigger scaling if needed
}

void ContainerDeploymentSystem::perform_health_checks() {
    // Perform health checks on all deployments
    auto deployments = list_kubernetes_deployments();
    for (const auto& deployment : deployments) {
        std::string deployment_name = deployment.substr(0, deployment.find('\t'));
        bool healthy = is_deployment_healthy(deployment_name);

        if (health_callback_) {
            health_callback_(deployment_name, healthy);
        }
    }
}

// Helper functions
bool ContainerDeploymentSystem::execute_docker_command(const std::string& command, std::string& output) {
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return false;
    }

    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }

    int result = pclose(pipe);
    return result == 0;
}

bool ContainerDeploymentSystem::execute_kubectl_command(const std::string& command, std::string& output, const std::string& input) {
    std::string full_command = command;
    if (!input.empty()) {
        full_command = "echo '" + input + "' | " + command;
    }

    FILE* pipe = popen(full_command.c_str(), "r");
    if (!pipe) {
        return false;
    }

    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }

    int result = pclose(pipe);
    return result == 0;
}

bool ContainerDeploymentSystem::validate_docker_config(const ContainerConfig& config) const {
    return !config.container_name.empty() && !config.image_name.empty();
}

bool ContainerDeploymentSystem::validate_kubernetes_config(const KubernetesConfig& config) const {
    return !config.deployment_name.empty() && !config.containers.empty();
}

std::string ContainerDeploymentSystem::generate_docker_run_command(const ContainerConfig& config) const {
    std::string command = "docker run -d --name " + config.container_name;

    // Add environment variables
    for (const auto& env : config.environment_vars) {
        command += " -e " + env.first + "=" + env.second;
    }

    // Add volume mounts
    for (const auto& volume : config.volume_mounts) {
        command += " -v " + volume.first + ":" + volume.second;
    }

    // Add port mappings
    for (const auto& port : config.port_mappings) {
        command += " -p " + port;
    }

    // Add restart policy
    command += " --restart " + std::to_string(config.restart_policy);

    // Add image
    command += " " + config.image_name + ":" + config.image_tag;

    return command;
}

std::string ContainerDeploymentSystem::generate_kubernetes_yaml(const KubernetesConfig& config) const {
    std::ostringstream yaml;

    yaml << "apiVersion: apps/v1\n";
    yaml << "kind: Deployment\n";
    yaml << "metadata:\n";
    yaml << "  name: " << config.deployment_name << "\n";
    yaml << "  namespace: " << config.namespace_name << "\n";
    yaml << "  labels:\n";
    for (const auto& label : config.labels) {
        yaml << "    " << label.first << ": " << label.second << "\n";
    }
    yaml << "spec:\n";
    yaml << "  replicas: " << config.replica_count << "\n";
    yaml << "  selector:\n";
    yaml << "    matchLabels:\n";
    yaml << "      app: " << config.deployment_name << "\n";
    yaml << "  template:\n";
    yaml << "    metadata:\n";
    yaml << "      labels:\n";
    yaml << "        app: " << config.deployment_name << "\n";
    for (const auto& label : config.labels) {
        yaml << "        " << label.first << ": " << label.second << "\n";
    }
    yaml << "    spec:\n";
    yaml << "      containers:\n";

    for (const auto& container : config.containers) {
        yaml << "      - name: " << container.container_name << "\n";
        yaml << "        image: " << container.image_name << ":" << container.image_tag << "\n";
        yaml << "        ports:\n";
        for (const auto& port : container.port_mappings) {
            yaml << "        - containerPort: " << port << "\n";
        }

        if (!container.environment_vars.empty()) {
            yaml << "        env:\n";
            for (const auto& env : container.environment_vars) {
                yaml << "        - name: " << env.first << "\n";
                yaml << "          value: " << env.second << "\n";
            }
        }

        if (!container.resource_limits.empty()) {
            yaml << "        resources:\n";
            yaml << "          limits:\n";
            for (const auto& limit : container.resource_limits) {
                yaml << "            " << limit.first << ": " << limit.second << "\n";
            }
        }
    }

    return yaml.str();
}

bool ContainerDeploymentSystem::apply_kubernetes_manifest(const std::string& manifest_path) {
    std::string command = "kubectl apply -f " + manifest_path;
    std::string output;
    return execute_kubectl_command(command, output);
}

bool ContainerDeploymentSystem::create_namespace(const std::string& namespace_name) {
    std::string command = "kubectl create namespace " + namespace_name;
    std::string output;
    if (execute_kubectl_command(command, output)) {
        utils::logging::get().info("Created namespace: " + namespace_name);
        return true;
    }

    // Namespace might already exist
    if (output.find("AlreadyExists") != std::string::npos) {
        utils::logging::get().info("Namespace already exists: " + namespace_name);
        return true;
    }

    return false;
}

// Utility functions
std::string ContainerDeploymentSystem::generate_deployment_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string uuid;
    for (int i = 0; i < 8; ++i) {
        uuid += hex_chars[dis(gen)];
    }
    return uuid;
}

std::string ContainerDeploymentSystem::generate_namespace_name(const std::string& tenant_id) const {
    return "tenant-" + tenant_id;
}

void ContainerDeploymentSystem::analyze_deployment_performance(const std::string& deployment_name) {
    // Analyze deployment performance metrics
    // This would collect CPU, memory, and other metrics from the deployment
}

std::map<std::string, double> ContainerDeploymentSystem::get_deployment_metrics(const std::string& deployment_name) const {
    std::map<std::string, double> metrics;

    // Get CPU usage
    std::string command = "kubectl top pods -l app=" + deployment_name + " --no-headers";
    std::string output;
    if (execute_kubectl_command(command, output)) {
        // Parse output to extract metrics
        std::istringstream iss(output);
        std::string line;
        double total_cpu = 0.0;
        double total_memory = 0.0;
        int pod_count = 0;

        while (std::getline(iss, line)) {
            std::istringstream line_iss(line);
            std::string name, cpu, memory;
            line_iss >> name >> cpu >> memory;

            // Parse CPU (e.g., "100m" -> 0.1)
            if (cpu.back() == 'm') {
                total_cpu += std::stod(cpu.substr(0, cpu.length() - 1)) / 1000.0;
            }

            // Parse Memory (e.g., "100Mi" -> 100)
            if (memory.back() == 'i') {
                total_memory += std::stod(memory.substr(0, memory.length() - 2));
            }

            pod_count++;
        }

        if (pod_count > 0) {
            metrics["cpu_usage"] = total_cpu;
            metrics["memory_usage"] = total_memory;
            metrics["pod_count"] = pod_count;
        }
    }

    return metrics;
}

// Helper functions
std::string cloud_provider_to_string(CloudProvider::Type type) {
    switch (type) {
        case CloudProvider::Type::AWS: return "aws";
        case CloudProvider::Type::AZURE: return "azure";
        case CloudProvider::Type::GCP: return "gcp";
        case CloudProvider::Type::PRIVATE_CLOUD: return "private";
        case CloudProvider::Type::HYBRID: return "hybrid";
        default: return "unknown";
    }
}

CloudProvider::Type string_to_cloud_provider(const std::string& str) {
    if (str == "aws") return CloudProvider::Type::AWS;
    if (str == "azure") return CloudProvider::Type::AZURE;
    if (str == "gcp") return CloudProvider::Type::GCP;
    if (str == "private") return CloudProvider::Type::PRIVATE_CLOUD;
    if (str == "hybrid") return CloudProvider::Type::HYBRID;
    return CloudProvider::Type::AWS;
}

std::string deployment_strategy_to_string(DeploymentStrategy::Type type) {
    switch (type) {
        case DeploymentStrategy::Type::ROLLING_UPDATE: return "rolling_update";
        case DeploymentStrategy::Type::BLUE_GREEN: return "blue_green";
        case DeploymentStrategy::Type::CANARY: return "canary";
        case DeploymentStrategy::Type::RECREATE: return "recreate";
        default: return "unknown";
    }
}

DeploymentStrategy::Type string_to_deployment_strategy(const std::string& str) {
    if (str == "rolling_update") return DeploymentStrategy::Type::ROLLING_UPDATE;
    if (str == "blue_green") return DeploymentStrategy::Type::BLUE_GREEN;
    if (str == "canary") return DeploymentStrategy::Type::CANARY;
    if (str == "recreate") return DeploymentStrategy::Type::RECREATE;
    return DeploymentStrategy::Type::ROLLING_UPDATE;
}

std::string format_resource_size(int64_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_index = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit_index < 4) {
        size /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unit_index];
    return oss.str();
}

std::string format_duration(const std::chrono::seconds& duration) {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration % std::chrono::hours(1));
    auto seconds = duration % std::chrono::minutes(1);

    std::ostringstream oss;
    if (hours.count() > 0) {
        oss << hours.count() << "h ";
    }
    if (minutes.count() > 0) {
        oss << minutes.count() << "m ";
    }
    oss << seconds.count() << "s";
    return oss.str();
}

} // namespace enterprise
} // namespace turbo_snail