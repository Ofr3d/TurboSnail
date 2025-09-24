#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <variant>

namespace TurboSnail::Infrastructure {

/**
 * @enum BuildStatus
 * @brief Status codes for build operations
 */
enum class BuildStatus {
    SUCCESS,
    FAILED,
    CANCELLED,
    TIMEOUT,
    SKIPPED,
    PENDING,
    RUNNING
};

/**
 * @enum DeploymentEnvironment
 * @brief Target deployment environments
 */
enum class DeploymentEnvironment {
    DEVELOPMENT,
    STAGING,
    PRODUCTION,
    TESTING,
    DEMO
};

/**
 * @struct BuildConfiguration
 * @brief Configuration for build operations
 */
struct BuildConfiguration {
    std::string build_type = "Release";
    std::string target_triple;
    std::vector<std::string> additional_flags;
    bool enable_tests = true;
    bool enable_coverage = false;
    bool enable_sanitizers = false;
    int parallel_jobs = 4;
    std::string toolchain_file;
    std::map<std::string, std::string> environment_variables;
};

/**
 * @struct TestResults
 * @brief Results from test execution
 */
struct TestResults {
    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;
    int skipped_tests = 0;
    double execution_time_seconds = 0.0;
    std::vector<std::string> test_suites;
    std::map<std::string, std::string> metrics;
    std::string output_log;
    std::string error_log;
};

/**
 * @struct PerformanceMetrics
 * @brief Performance benchmarking results
 */
struct PerformanceMetrics {
    double build_time_seconds = 0.0;
    double test_execution_time_seconds = 0.0;
    double memory_usage_mb = 0.0;
    double cpu_usage_percent = 0.0;
    std::map<std::string, double> benchmark_results;
    std::map<std::string, std::string> system_metrics;
};

/**
 * @struct DeploymentResult
 * @brief Results from deployment operations
 */
struct DeploymentResult {
    bool success = false;
    std::string deployment_id;
    std::string environment;
    std::string version;
    std::string url;
    std::chrono::system_clock::time_point deployment_time;
    std::vector<std::string> deployed_artifacts;
    std::map<std::string, std::string> metadata;
};

/**
 * @class CICDOrchestrator
 * @brief Complete CI/CD pipeline orchestration system
 */
class CICDOrchestrator {
public:
    /**
     * @brief Constructor for CI/CD Orchestrator
     * @param config_path Path to configuration file
     */
    explicit CICDOrchestrator(const std::string& config_path = "");

    /**
     * @brief Destructor
     */
    virtual ~CICDOrchestrator() = default;

    /**
     * @brief Execute full CI/CD pipeline
     * @param config Build configuration
     * @return Build status
     */
    virtual BuildStatus executePipeline(const BuildConfiguration& config = BuildConfiguration{});

    /**
     * @brief Build project for specific platform
     * @param platform Target platform (windows, linux, macos)
     * @param config Build configuration
     * @return Build status
     */
    virtual BuildStatus buildPlatform(const std::string& platform, const BuildConfiguration& config = BuildConfiguration{});

    /**
     * @brief Run test suite
     * @param test_type Type of tests (unit, integration, performance)
     * @return Test results
     */
    virtual TestResults runTests(const std::string& test_type = "all");

    /**
     * @brief Execute performance benchmarks
     * @return Performance metrics
     */
    virtual PerformanceMetrics runBenchmarks();

    /**
     * @brief Package build artifacts
     * @param package_type Type of package (installer, portable, docker)
     * @return List of package paths
     */
    virtual std::vector<std::string> packageArtifacts(const std::string& package_type = "all");

    /**
     * @brief Deploy to target environment
     * @param environment Target deployment environment
     * @param artifacts List of artifacts to deploy
     * @return Deployment result
     */
    virtual DeploymentResult deployToEnvironment(
        DeploymentEnvironment environment,
        const std::vector<std::string>& artifacts = {}
    );

    /**
     * @brief Monitor deployment health
     * @param deployment_id Deployment identifier
     * @return Health status and metrics
     */
    virtual std::map<std::string, std::string> monitorDeployment(const std::string& deployment_id);

    /**
     * @brief Rollback deployment
     * @param deployment_id Deployment to rollback
     * @return Rollback success status
     */
    virtual bool rollbackDeployment(const std::string& deployment_id);

    /**
     * @brief Get pipeline status
     * @return Current pipeline status
     */
    virtual std::map<std::string, std::variant<std::string, int, bool>> getPipelineStatus();

    /**
     * @brief Set progress callback
     * @param callback Progress reporting function
     */
    void setProgressCallback(std::function<void(const std::string&, int)> callback);

    /**
     * @brief Set error callback
     * @param callback Error reporting function
     */
    void setErrorCallback(std::function<void(const std::string&, const std::string&)> callback);

protected:
    /**
     * @brief Initialize pipeline components
     */
    virtual void initialize();

    /**
     * @brief Clean up resources
     */
    virtual void cleanup();

    /**
     * @brief Load configuration from file
     * @param config_path Path to configuration file
     */
    virtual void loadConfiguration(const std::string& config_path);

    /**
     * @brief Save configuration to file
     * @param config_path Path to configuration file
     */
    virtual void saveConfiguration(const std::string& config_path);

    /**
     * @brief Validate build environment
     * @return Validation status
     */
    virtual bool validateEnvironment();

    /**
     * @brief Execute shell command with timeout
     * @param command Command to execute
     * @param timeout_seconds Timeout in seconds
     * @return Command output and exit code
     */
    virtual std::pair<std::string, int> executeCommand(
        const std::string& command,
        int timeout_seconds = 300
    );

    /**
     * @brief Log progress message
     * @param message Progress message
     * @param percentage Completion percentage
     */
    virtual void logProgress(const std::string& message, int percentage = 0);

    /**
     * @brief Log error message
     * @param context Error context
     * @param message Error message
     */
    virtual void logError(const std::string& context, const std::string& message);

private:
    std::string config_path_;
    std::map<std::string, std::string> configuration_;
    std::function<void(const std::string&, int)> progress_callback_;
    std::function<void(const std::string&, const std::string&)> error_callback_;
    std::map<std::string, BuildStatus> build_status_;
    std::map<std::string, PerformanceMetrics> performance_cache_;
    std::vector<std::string> deployment_history_;

    /**
     * @brief Setup build environment
     * @param platform Target platform
     */
    void setupBuildEnvironment(const std::string& platform);

    /**
     * @brief Install build dependencies
     * @param platform Target platform
     */
    void installDependencies(const std::string& platform);

    /**
     * @brief Configure build system
     * @param config Build configuration
     * @param platform Target platform
     */
    void configureBuild(const BuildConfiguration& config, const std::string& platform);

    /**
     * @brief Execute actual build
     * @param config Build configuration
     * @return Build status
     */
    BuildStatus executeBuild(const BuildConfiguration& config);

    /**
     * @brief Run specific test suite
     * @param suite_name Test suite name
     * @return Test results
     */
    TestResults runTestSuite(const std::string& suite_name);

    /**
     * @brief Generate test reports
     * @param results Test results
     */
    void generateTestReports(const TestResults& results);

    /**
     * @brief Collect performance metrics
     * @return Performance metrics
     */
    PerformanceMetrics collectPerformanceMetrics();

    /**
     * @brief Create deployment package
     * @param package_type Package type
     * @return Package paths
     */
    std::vector<std::string> createPackage(const std::string& package_type);

    /**
     * @brief Deploy to cloud platform
     * @param environment Target environment
     * @param artifacts Artifacts to deploy
     * @return Deployment result
     */
    DeploymentResult deployToCloud(
        DeploymentEnvironment environment,
        const std::vector<std::string>& artifacts
    );

    /**
     * @brief Setup monitoring and alerting
     * @param deployment_id Deployment identifier
     */
    void setupMonitoring(const std::string& deployment_id);
};

} // namespace TurboSnail::Infrastructure